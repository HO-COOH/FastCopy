#include "pch.h"
#include "RobocopyViewModel.h"
#if __has_include("RobocopyViewModel.g.cpp")
#include "RobocopyViewModel.g.cpp"
#endif
#include <concepts>
#include <filesystem>
#include <ranges>
#include <type_traits>
#include <unordered_map>
#include "ReadableUnitConverter.h"
#include "Global.h"
#include "RobocopyArgs.h"
#include "RobocopyProcess.h"
#include "RobocopyProcessStatus.h"
#include "Notification.h"
#include "Fallback.h"
#include "ShellCopy.h"
#include "ResourceHelper.h"
#include "FileCompareViewModel.h"
#include "FileInfoViewModel.h"
#include "RenameUtils.h"
#include "Settings.h"
#include "EmptyFolder.h"
#include "LongPath.h"
#include "PathUtils.h"

template<class... Ts>
struct overloaded : Ts... { using Ts::operator()...; };

static int clampRobocopyMT()
{
	static auto value = std::clamp<int>(std::thread::hardware_concurrency(), RobocopyArgsBuilder::MT_Min, RobocopyArgsBuilder::MT_Max);
	return value;
}

/*
	returns the file name of a file path, or the folder name of a folder
	C:\User\SomeFolder\myFile.txt -> myFile.txt
	C:\User\SomeFolder\  (regardless of how many trailing \) -> SomeFolder
*/
template<typename Char>
static constexpr std::basic_string_view<Char> extractFilename(std::basic_string_view<Char> path) noexcept
{
	while (!path.empty() && path.back() == Char{ '\\' })
		path.remove_suffix(1);
	auto const pos = path.find_last_of(Char{ '\\' });
	return pos == std::basic_string_view<Char>::npos ? path : path.substr(pos + 1);
}

struct CaseInsensitivePathHash
{
	[[nodiscard]] static size_t operator()(std::filesystem::path const& path) noexcept
	{
		std::wstring_view const str = path.native();
		if (str.empty())
			return std::hash<std::wstring_view>{}({});

		wchar_t buf[PATHCCH_MAX_CCH];
		auto const len = static_cast<int>((std::min)(str.size(), std::size(buf)));
		auto const written = LCMapStringEx(
			LOCALE_NAME_INVARIANT,
			LCMAP_UPPERCASE,
			str.data(),
			len,
			buf,
			static_cast<int>(std::size(buf)),
			nullptr,
			nullptr,
			0
		);
		return std::hash<std::wstring_view>{}(
			written > 0 ? std::wstring_view{ buf, static_cast<size_t>(written) } : str
		);
	}
};

struct CaseInsensitivePathEqual
{
	[[nodiscard]] static bool operator()(std::filesystem::path const& lhs, std::filesystem::path const& rhs) noexcept
	{
		auto const& a = lhs.native();
		auto const& b = rhs.native();
		return a.size() == b.size() &&
			CompareStringOrdinal(
				a.data(), static_cast<int>(a.size()),
				b.data(), static_cast<int>(b.size()),
				TRUE
			) == CSTR_EQUAL;
	}
};

namespace winrt::FastCopy::implementation
{
	RobocopyViewModel::RobocopyViewModel(winrt::hstring const& recordFile, std::filesystem::path destination) : 
		m_recordFile{ recordFile },
		m_destination{ std::move(destination) },
		m_countItemTask{ countItemsAsync() }
	{
	}

	RobocopyViewModel::~RobocopyViewModel() = default;

	wil::task<TaskFile::TaskCount> RobocopyViewModel::countItemsAsync()
	{
		co_await winrt::resume_background();
		co_return m_recordFile.ComputeCountAndSize();
	}

	winrt::hstring RobocopyViewModel::OperationString()
	{
		switch (m_recordFile.GetOperation())
		{
			case CopyOperation::Copy: return GetStringResource(L"CopyOperation");
			case CopyOperation::Move: return GetStringResource(L"MoveOperation");
			case CopyOperation::Delete: return GetStringResource(L"DeleteOperation");
			default: throw std::runtime_error{ "Invalid operation" };
		}
	}
	int RobocopyViewModel::ItemCount()
	{
		return m_taskCount.totalFiles;
	}
	int RobocopyViewModel::FinishedItemCount()
	{
		return m_finishedFiles.load(std::memory_order_relaxed);
	}
	winrt::hstring RobocopyViewModel::Source()
	{
		std::lock_guard lock{ m_sourceMutex };
		return m_source;
	}

	winrt::hstring RobocopyViewModel::Destination()
	{
		auto const leaf = m_destination.filename();
		return winrt::hstring{ (leaf.empty() ? m_destination.parent_path() : leaf).native() };
	}

	double RobocopyViewModel::Percent()
	{
		double percent{};
		if (m_taskCount.totalBytes)
		{
			percent = static_cast<double>(
				m_copiedBytes.load(std::memory_order_relaxed) + m_processPool.GetInFlightCopiedBytes()
			) / m_taskCount.totalBytes;
		}
		else if (auto const count = ItemCount())
		{
			//Sometimes all files are 0 bytes, we use file count as percent
			percent = static_cast<double>(m_finishedFiles.load(std::memory_order_relaxed)) / count;
		}

		return std::clamp(percent, 0.0, 1.0);
	}

	RobocopyWorkItem RobocopyViewModel::makeDirectoryWorkItem(std::filesystem::path&& sourcePath, int32_t itemFileCount)
	{
		RobocopyWorkItem item
		{
			.displaySource = sourcePath,
			.itemFileCount = itemFileCount
		};

		auto const operation = m_recordFile.GetOperation();
		if (operation == CopyOperation::Delete)
		{
			item.sourceRootDir = EmptyFolder::GetOrCreate();
			item.deleteDestRoot = true;

			item.args.Source(item.sourceRootDir.native())
				.Destination(sourcePath.native())
				.NJS()
				.NJH()
				.NP()
				.BYTES()
				.Unicode()
				.NOCOPY()
				.NODCOPY()
				.MIR()
				.R(0)
				.W(0)
				.MT(clampRobocopyMT());

			item.destRootDir = std::move(sourcePath);
		}
		else
		{
			auto const isMove = (operation == CopyOperation::Move);
			std::filesystem::path finalDestinationPath = m_destination / sourcePath.filename();

			static std::wstring const suffix{ Settings{}.Get<winrt::hstring>(Settings::RenameSuffix, L" - Copy") };
			Utils::AddDestinationSuffixIfNeededForDirectory(sourcePath, finalDestinationPath, suffix);

			item.args.Source(sourcePath.native())
				.Destination(finalDestinationPath.native())
				.V()
				.NJS()
				.NJH()
				.BYTES()
				.Unicode()
				.XC()
				.XN()
				.XO()
				.R(0)
				.W(0)
				.MT(clampRobocopyMT())
				.E();

			if (isMove)
				item.args.MOVE();

			item.sourceRootDir = std::move(sourcePath);
			item.destRootDir = std::move(finalDestinationPath);
		}

		return item;
	}

	template<typename Files>
	RobocopyWorkItem RobocopyViewModel::makeFileBatchWorkItem(
		std::filesystem::path parentDir,
		Files&& files)
	{
		constexpr bool isBatch = std::same_as<std::remove_cvref_t<Files>, std::vector<std::wstring>>;
		static_assert(isBatch || std::convertible_to<Files, std::wstring_view>);

		RobocopyWorkItem item;
		if constexpr (isBatch)
		{
			item.displaySource = parentDir / files.front();
			item.itemFileCount = static_cast<int32_t>(files.size());
		}
		else
		{
			item.displaySource = parentDir / std::wstring_view{ files };
			item.itemFileCount = 1;
		}

		auto const operation = m_recordFile.GetOperation();
		if (operation == CopyOperation::Delete)
		{
			item.sourceRootDir = EmptyFolder::GetOrCreate();

			item.args.Source(item.sourceRootDir.native())
				.Destination(parentDir.native())
				.NJS()
				.NJH()
				.NP()
				.BYTES()
				.Unicode()
				.NOCOPY()
				.NODCOPY()
				.PURGE()
				.R(0)
				.W(0)
				.MT(clampRobocopyMT());

			item.destRootDir = std::move(parentDir);
		}
		else
		{
			auto const isMove = (operation == CopyOperation::Move);

			item.destRootDir = m_destination;

			item.args.Source(parentDir.native())
				.Destination(m_destination.native())
				.V()
				.NJS()
				.NJH()
				.BYTES()
				.Unicode()
				.XC()
				.XN()
				.XO()
				.R(0)
				.W(0)
				.MT(clampRobocopyMT())
				//robocopy for top-level files defaults to /DCOPY:DA which copies the source folder
				//attribute to the destination folder (e.g. copying from a drive root hides the destination)
				.DCOPY(L"DT");

			// Use /MOV (files only) rather than /MOVE so moving all files out of parentDir never deletes parentDir itself
			if (isMove)
				item.args.MOV();

			item.sourceRootDir = std::move(parentDir);
		}

		if constexpr (isBatch)
		{
			item.filesInJob = std::forward<Files>(files);
		}
		else
		{
			std::array<std::wstring_view, 1> fileArg{ files };
			item.args.File(fileArg);
		}

		return item;
	}

	std::vector<RobocopyWorkItem> RobocopyViewModel::buildWorkItems()
	{
		auto const operation = m_recordFile.GetOperation();

		bool destOriginallyEmpty = false;
		if (operation == CopyOperation::Copy || operation == CopyOperation::Move)
		{
			std::error_code ec;
			destOriginallyEmpty = std::filesystem::is_empty(LongPath::ToExtended<std::filesystem::path>(m_destination), ec) && !ec;
		}

		std::vector<RobocopyWorkItem> workItems;
		std::unordered_map<
			std::filesystem::path,
			std::vector<std::wstring>,
			CaseInsensitivePathHash,
			CaseInsensitivePathEqual
		> fileBatches;
		std::vector<winrt::com_ptr<FileCompareViewModel>> pendingDuplicates;

		auto const itemCount = m_recordFile.GetItemCount();
		for (size_t i = 0; i < itemCount; ++i)
		{
			if (!m_processPool.WaitIfPaused())
				return {};

			auto& itemPathStr = m_recordFile.GetItemPath(i);

			auto const itemFileCount = m_recordFile.GetNumFiles(i);

			if (operation == CopyOperation::Move && ShellCopy::IsInSameDiskPartition(itemPathStr, m_destination.native()))
			{
				//Same partition fast move, run immediately without robocopy
				updateCurrentSource(itemPathStr);
				ShellCopy::Move(itemPathStr, m_destination.native());
				destOriginallyEmpty = false;
				m_finishedFiles.fetch_add(itemFileCount, std::memory_order_relaxed);
				m_copiedBytes.fetch_add(m_recordFile.GetItemSize(i), std::memory_order_relaxed);
				raiseProgressChange();
				continue;
			}

			if (m_recordFile.IsDirectory(i))
			{
				//is a folder, translate to a work item directly
				workItems.push_back(makeDirectoryWorkItem(std::filesystem::path{ std::move(itemPathStr) }, itemFileCount));
				continue;
			}

			//Now, check for file duplicates in the destination
			auto const fileNameView = extractFilename(std::wstring_view{ itemPathStr });

			if (!destOriginallyEmpty && (operation == CopyOperation::Copy || operation == CopyOperation::Move))
			{
				std::error_code existsEc;
				if (auto const destFilePath = m_destination / fileNameView;
					std::filesystem::exists(LongPath::ToExtended<std::filesystem::path>(destFilePath), existsEc) && !existsEc)
				{
					pendingDuplicates.push_back(winrt::make_self<FileCompareViewModel>(itemPathStr, destFilePath.native(), *this));
					m_hasDuplicates.store(true, std::memory_order_seq_cst);
					continue;
				}
			}

			std::wstring fileName{ fileNameView };
			PathCchRemoveFileSpec(itemPathStr.data(), itemPathStr.size() + 1);
			itemPathStr.resize(std::char_traits<wchar_t>::length(itemPathStr.data()));
			std::filesystem::path parentDir{ std::move(itemPathStr) };

			if (!RobocopyJobFile::IsValidNameInJobFile(fileName))
			{
				//if the file name is invalid for a robocopy job file, make a work item for it
				workItems.push_back(makeFileBatchWorkItem(std::move(parentDir), std::wstring_view{ fileName }));
				continue;
			}

			fileBatches[std::move(parentDir)].push_back(std::move(fileName));
		}

		if (!pendingDuplicates.empty() && m_processPool.GetState() == ProcessState::Running)
		{
			Global::UIThread.TryEnqueue([this, duplicates = std::move(pendingDuplicates)]() mutable {
				auto& data = m_duplicateFiles->m_data;
				if (data.empty())
				{
					data = std::move(duplicates);
				}
				else
				{
					data.append_range(duplicates | std::views::as_rvalue);
				}
				m_duplicateFiles->raise_vector_changed(
					winrt::Windows::Foundation::Collections::CollectionChange::Reset,
					0
				);
			});
		}

		for (auto it = fileBatches.begin(); it != fileBatches.end(); )
		{
			if (m_processPool.GetState() != ProcessState::Running)
				return {};

			auto node = fileBatches.extract(it++);
			auto& parentDir = node.key();
			auto& fileNames = node.mapped();
			workItems.push_back(
				fileNames.size() == 1
					? makeFileBatchWorkItem(std::move(parentDir), std::wstring_view{ fileNames.front() })
					: makeFileBatchWorkItem(std::move(parentDir), std::move(fileNames))
			);
		}

		return workItems;
	}

	void RobocopyViewModel::launchWorkItem(RobocopyWorkItem&& item)
	{
		updateCurrentSource(item.displaySource.native());
		raiseProgressChange();

		try
		{
			m_processPool.Launch(
				std::move(item),
				overloaded
				{
					/*onInjectionFailed*/
					[this](RobocopyProcessStatus& status, RobocopyProcess::InjectionFailed&& failure)
					{
						status.m_hasError = true;
						abortWithError(failure.message);
					},
					/*onError*/
					[this](RobocopyProcessStatus& status, Error&& error)
					{
						if (m_processPool.GetState() == ProcessState::Failed)
							return;

						//A robocopy ERROR (e.g. access denied). Mark this process failed, collect the message
						//and turn the progress bar red. All errors are reported when the operation finishes.
						status.m_hasError = true;
						appendError(error.error);
						Global::UIThread.TryEnqueue([this] {
							if (m_state != TaskbarState::Failed)
							{
								m_state = TaskbarState::Error;
								raisePropertyChange(L"State");
							}
						});
					},
					/*onProgress*/
					[this](RobocopyProcessStatus& status, float progress)
					{
						status.m_copiedBytes.store(
							static_cast<uint64_t>(status.m_currentFile.bytes * progress / 100.f),
							std::memory_order_relaxed
						);
						raiseProgressChange();
					},
					/*onNewFile*/
					[this](RobocopyProcessStatus& status, NewFile&& newFile)
					{
						if (status.m_currentFile == newFile)
							return;

						auto const hasPreviousFile = static_cast<bool>(status.m_currentFile);
						auto const previousFileSize = status.m_copiedBytes.exchange(0, std::memory_order_relaxed);

						updateCurrentSource(newFile.name);
						status.m_currentFile = std::move(newFile);

#if (defined DEBUG) || (defined _DEBUG)
						status.DebugSize();
#endif

						if (hasPreviousFile)
						{
							++status.m_finishedFiles;
							m_finishedFiles.fetch_add(1, std::memory_order_relaxed);
							m_copiedBytes.fetch_add(previousFileSize, std::memory_order_relaxed);
						}
						raiseProgressChange();
					},
					/*onNewFolder*/
					[](RobocopyProcessStatus& status, NewDir&& newDir)
					{
						status.m_currentDir = std::move(newDir);
					},
					/*on same*/
					[this](RobocopyProcessStatus& status, Same&& sameFile)
					{
						++status.m_finishedFiles;
						m_finishedFiles.fetch_add(1, std::memory_order_relaxed);
						m_copiedBytes.fetch_add(sameFile.bytes, std::memory_order_relaxed);
						status.m_copiedBytes.store(0, std::memory_order_relaxed);
						raiseProgressChange();
					},
					/*on different*/
					[this](RobocopyProcessStatus const& status, Conflict&& conflict)
					{
						//Robocopy skipped it, its bytes are counted by ConfirmDuplicates() once it is actually copied
						auto conflictPath = Utf8ToPath(conflict.name);
						std::filesystem::path srcConflictPath;
						std::filesystem::path dstConflictPath;
						if (conflictPath.is_absolute())
						{
							srcConflictPath = conflictPath;
							std::error_code relEc;
							auto rel = std::filesystem::relative(
								LongPath::ToExtended<std::filesystem::path>(conflictPath),
								LongPath::ToExtended<std::filesystem::path>(status.m_sourceRootDir),
								relEc
							);
							dstConflictPath = (!relEc && !rel.empty()) ? (status.m_destRootDir / rel) : (status.m_destRootDir / conflictPath.filename());
						}
						else
						{
							srcConflictPath = status.m_sourceRootDir / conflictPath;
							auto const& currentDestDir = status.m_currentDir.fullPath;
							dstConflictPath = (currentDestDir.empty() ? status.m_destRootDir : Utf8ToPath(currentDestDir)) / conflictPath;
						}

						Global::UIThread.TryEnqueue([this, srcStr = srcConflictPath.wstring(), dstStr = dstConflictPath.wstring()]() mutable {
							m_duplicateFiles->Append(winrt::make_self<FileCompareViewModel>(srcStr, dstStr, *this));
						});
						m_hasDuplicates.store(true, std::memory_order_seq_cst);
					},
					/*onExistingDir*/
					[](RobocopyProcessStatus& status, ExistingDir&& existingDir)
					{
						status.m_currentDir.count = existingDir.count;

						std::filesystem::path currentSubfolderPath = Utf8ToPath(existingDir.path);
						std::error_code relEc;
						std::filesystem::path relativePath = std::filesystem::relative(
							LongPath::ToExtended<std::filesystem::path>(currentSubfolderPath),
							LongPath::ToExtended<std::filesystem::path>(status.m_sourceRootDir),
							relEc
						);
						std::filesystem::path destinationSubfolderPath = (!relEc && !relativePath.empty())
							? (status.m_destRootDir / relativePath).lexically_normal()
							: status.m_destRootDir;

						status.m_currentDir.fullPath = winrt::to_string(destinationSubfolderPath.wstring());
					},
					/*onProcessExit*/
					[this](RobocopyProcessStatus& status, RobocopyProcess::Exit)
					{
						status.m_jobFile.reset();

						if (status.m_currentFile)
						{
							++status.m_finishedFiles;
							m_finishedFiles.fetch_add(1, std::memory_order_relaxed);
						}
						m_copiedBytes.fetch_add(status.m_copiedBytes.exchange(0, std::memory_order_relaxed), std::memory_order_relaxed);

						// After robocopy /MIR finishes, the folder is empty but still exists - delete it
						if (status.m_deleteDestRoot &&
							!status.m_hasError &&
							m_processPool.GetState() == ProcessState::Running)
						{
							std::error_code ec;
							std::filesystem::remove_all(LongPath::ToExtended<std::filesystem::path>(status.m_destRootDir), ec);
							++status.m_finishedFiles;
							m_finishedFiles.fetch_add(1, std::memory_order_relaxed);
						}

						if (status.m_hasError && status.m_finishedFiles < status.m_itemFileCount)
						{
							auto const remaining = status.m_itemFileCount - status.m_finishedFiles;
							status.m_finishedFiles += remaining;
							m_finishedFiles.fetch_add(remaining, std::memory_order_relaxed);
						}

						if (m_processPool.OnProcessFinished())
						{
							completeRobocopyStage();
						}
					},
					[this](RobocopyProcessStatus& status, ExtraDir&&)
					{
						//A sub-folder removed by robocopy /MIR, include it in finished files
						++status.m_finishedFiles;
						m_finishedFiles.fetch_add(1, std::memory_order_relaxed);
						raiseProgressChange();
					},
					[this](RobocopyProcessStatus& status, ExtraFile&& deletedFile)
					{
						updateCurrentSource(deletedFile.name);
						++status.m_finishedFiles;
						m_finishedFiles.fetch_add(1, std::memory_order_relaxed);
						m_copiedBytes.fetch_add(deletedFile.bytes, std::memory_order_relaxed);
						raiseProgressChange();
					}
				}
			);
		}
		catch (winrt::hresult_error const& e)
		{
			abortWithError(std::format("Failed to create robocopy job file (0x{:08X}): {}", static_cast<uint32_t>(e.code()), winrt::to_string(e.message())));
		}
		catch (RobocopyProcess::InjectionFailed const& e)
		{
			abortWithError(e.message);
		}
		catch (std::exception const& e)
		{
			abortWithError(std::format("Failed to start robocopy.exe: {}", e.what()));
		}
	}

	void RobocopyViewModel::appendError(std::string_view error)
	{
		auto const wideError = winrt::to_hstring(error);
		std::lock_guard lock{ m_errorsMutex };
		if (m_errorText.empty())
			m_errorText = L"The operation finished with the following errors:\n\n";
		m_errorText += wideError;
		m_errorText += L'\n';
	}

	void RobocopyViewModel::abortWithError(std::string_view message)
	{
		appendError(message);
		m_processPool.Fail();

		Global::UIThread.TryEnqueue([this] {
			m_duplicateFiles->Clear();
		});

		onAllFinished();
	}

	void RobocopyViewModel::completeRobocopyStage()
	{
		auto const st = m_processPool.GetState();
		if (st == ProcessState::Cancel || st == ProcessState::Failed)
			return;

		m_robocopyStageFinished.store(true, std::memory_order_seq_cst);
		if (!m_hasDuplicates.load(std::memory_order_seq_cst) || m_duplicatesFinished.load(std::memory_order_seq_cst))
		{
			onAllFinished();
			return;
		}

		onNormalRobocopyFinished();
	}

	winrt::fire_and_forget RobocopyViewModel::runCopyLoopAsync()
	{
		//Wait for counting+sizing to finish before iterating: this guarantees ItemCount() is the
		//real total by the time any file is marked finished.
		auto const taskCount = co_await std::move(m_countItemTask);
		if (!Global::UIThread.m_queue || Global::UIThread.m_queue.HasThreadAccess())
		{
			m_taskCount = taskCount;
			raisePropertyChange(L"ItemCount");
			co_await winrt::resume_background();
		}
		else
		{
			Global::UIThread.TryEnqueue([this, taskCount] {
				m_taskCount = taskCount;
				raisePropertyChange(L"ItemCount");
			});
		}

		auto workItems = buildWorkItems();
		if (m_processPool.GetState() != ProcessState::Running)
			co_return;

		if (workItems.empty())
		{
			completeRobocopyStage();
			co_return;
		}

		m_processPool.Preallocate(workItems.size());

		for (auto& item : workItems)
		{
			if (!m_processPool.AcquireSlot())
				co_return;

			launchWorkItem(std::move(item));
		}
	}

	void RobocopyViewModel::Start()
	{
		m_ioUpdater.Start(std::chrono::milliseconds{ 200 }, Global::UIThread.m_queue, [this](ProcessIoCounter::IOCounterDiff diff) { OnUpdateCopySpeed(diff); });
		m_processPool.SetState(ProcessState::Running);
		//Keep the machine awake for the whole operation. If the PC idle-sleeps mid-copy, on wake the
		//overlapped pipe read from robocopy can be aborted, which stalls robocopy (its stdout stops
		//being drained) while the UI stays responsive. ES_SYSTEM_REQUIRED only suppresses the idle
		//timeout - a deliberate sleep by the user still works.
		SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED);
		runCopyLoopAsync();
		if (m_processPool.GetState() == ProcessState::Running)
			m_state = TaskbarState::Normal;
		raisePropertyChange(L"State");
	}
	void RobocopyViewModel::TogglePause()
	{
		switch (m_processPool.GetState())
		{
			case ProcessState::Cancel:
			case ProcessState::Failed:
				return;
			case ProcessState::Running:
				m_processPool.Pause();
				m_state = TaskbarState::Paused;
				break;
			case ProcessState::Pause:
				m_processPool.Resume();
				m_state = TaskbarState::Normal;
				break;
		}
		raisePropertyChange(L"State");
	}
	void RobocopyViewModel::Cancel()
	{
		if (m_processPool.Cancel())
			SetThreadExecutionState(ES_CONTINUOUS); //cancelled - stop keeping the machine awake
	}
	void RobocopyViewModel::OnUpdateCopySpeed(ProcessIoCounter::IOCounterDiff diff)
	{
		m_bytesPerSec = ReadableUnitConverter::Speed::BytesPerSec(diff.write, diff.duration);
		raisePropertyChange(L"Speed");
	}
	winrt::Windows::Foundation::IReference<bool> RobocopyViewModel::UseSource()
	{
		if (m_useSourceCount == 0)
			return false;
		else if (m_useSourceCount < m_duplicateFiles->Size())
			return nullptr;
		else
			return true;
	}
	void RobocopyViewModel::UseSource(winrt::Windows::Foundation::IReference<bool> value)
	{
		if (!value) return;
		for (auto const selected = value.GetBoolean(); auto const& fileCompare : m_duplicateFiles->m_data)
			fileCompare->File1().Selected(selected);
	}
	winrt::Windows::Foundation::IReference<bool> RobocopyViewModel::UseDestination()
	{
		if (m_useDestinationCount == 0)
			return false;
		else if (m_useDestinationCount < m_duplicateFiles->Size())
			return nullptr;
		else
			return true;
	}
	void RobocopyViewModel::UseDestination(winrt::Windows::Foundation::IReference<bool> value)
	{
		if (!value) return;
		for (auto const selected = value.GetBoolean(); auto const& fileCompare : m_duplicateFiles->m_data)
			fileCompare->File2().Selected(selected);
	}

	void RobocopyViewModel::ConfirmDuplicates()
	{
		//Take the items out of the list, then Clear() raises Reset so the UI drops them. The items stay alive in `duplicates`
		auto duplicates = std::move(m_duplicateFiles->m_data);
		m_duplicateFiles->Clear();

		size_t handled = 0;
		while (handled < duplicates.size() && m_processPool.GetState() == ProcessState::Running)
		{
			auto const& duplicate = duplicates[handled];
			auto file1 = winrt::get_self<FileInfoViewModel>(duplicate->File1());
			auto file2 = winrt::get_self<FileInfoViewModel>(duplicate->File2());
			auto const file1Selected = file1->Selected();
			auto const file2Selected = file2->Selected();

			//Added to m_copiedBytes only after this item is done below, but read now, as a move removes the source
			//m_totalSize includes the source whatever is chosen, so keeping the destination counts as done too
			auto const extendedSource = LongPath::ToExtended<std::filesystem::path>(file1->Path());
			std::error_code ec;
			auto const sourceSize = std::filesystem::file_size(extendedSource, ec);

			if (file1Selected && file2Selected)
			{
				static std::wstring const suffix{ Settings{}.Get<winrt::hstring>(Settings::RenameSuffix, L" - Copy") };
				//rename
				Fallback::CopyAddSuffix(
					file1->Path().data(),
					std::filesystem::path{ file2->Path().data() },
					suffix,
					m_recordFile.GetOperation() == CopyOperation::Move
				);
			}
			else if (file1Selected)
			{
				//overwrite
				try 
				{
					std::filesystem::copy(
						extendedSource,
						LongPath::ToExtended<std::filesystem::path>(std::filesystem::path{ file2->Path().data() }.parent_path()),
						std::filesystem::copy_options::overwrite_existing
					);
				}
				catch (std::exception const& e)
				{
					MessageBox(
						NULL,
						std::format(L"Overwriting: {} -> {} failed: {}", file1->Path(), file2->Path(), winrt::to_hstring(e.what())).data(),
						L"RobocopyEx Error",
						NULL
					);
				}
			}
			m_finishedFiles.fetch_add(1, std::memory_order_relaxed);
			if (!ec)
				m_copiedBytes.fetch_add(sourceSize, std::memory_order_relaxed);
			++handled;
			raiseProgressChange();
		}
		if (handled == duplicates.size())
		{
			m_duplicatesFinished.store(true, std::memory_order_seq_cst);
			if (m_robocopyStageFinished.load(std::memory_order_seq_cst))
				onAllFinished();
		}
	}

	void RobocopyViewModel::onNormalRobocopyFinished()
	{
		if (m_hasDuplicates.load(std::memory_order_acquire))
		{
			Global::UIThread.TryEnqueue([this] {
				m_state = TaskbarState::Paused;
				raisePropertyChange(L"State");
				raisePropertyChange(L"Percent");
				raisePropertyChange(L"FinishedItemCount");
			});
		}
		else
		{
			raiseProgressChange();
			onAllFinished();
		}
	}

	void RobocopyViewModel::onAllFinished()
	{
		if (m_allFinished.exchange(true))
			return; //already finished

		//Clear the keep-awake requirement so the machine can idle-sleep again. It was set on the UI
		//thread in Start(), and an ES_CONTINUOUS requirement is tied to the setting thread, so clear it
		//on the UI thread too (onAllFinished often runs on the io-callback thread).
		Global::UIThread.TryEnqueue([] { SetThreadExecutionState(ES_CONTINUOUS); });

		bool hasErrors{};
		{
			std::lock_guard lock{ m_errorsMutex };
			hasErrors = !m_errorText.empty();
		}

		if (hasErrors)
		{
			//The operation finished but some items failed. Publish the joined error text (shown by CopyDialogWindow's ErrorText) and mark the operation failed.
			m_processPool.SetState(ProcessState::Failed);

			Global::UIThread.TryEnqueue([this] {
				m_state = TaskbarState::Failed;
				raisePropertyChange(L"ErrorText");
				raisePropertyChange(L"State");
			});

			m_ioUpdater.Stop();
			auto formatString = GetStringResource(L"CopyFailedNotificationFormatString");
			auto const& destinationStr = m_destination.native();
			Notification::SendFailed(
				std::vformat(std::wstring_view{ formatString }, std::make_wformat_args(destinationStr)),
				destinationStr
			);
			return; //keep the window open (do not auto-exit) so the user can see the red progress bar and the errors
		}

		auto formatString = GetStringResource(L"CopyFinishNotificationFormatString");
		auto operationString = OperationString();
		auto operationStringData = operationString.data();
		auto const finishedFilesCount = m_finishedFiles.load(std::memory_order_relaxed);
		auto const& destinationStr = m_destination.native();
		Notification::SendSuccess(
			std::vformat(std::wstring_view{ formatString }, std::make_wformat_args(operationStringData, finishedFilesCount, destinationStr)),
			destinationStr
		);
		m_ioUpdater.Stop();

		//Force one final progress update: raiseProgressChange() is throttled, so the last per-file
		//notification may have been dropped and the bar would stay short of 100%. Enqueued before the
		//exit below, so it is dispatched first.
		Global::UIThread.TryEnqueue([this] {
			raisePropertyChange(L"Source");
			raisePropertyChange(L"Percent");
			raisePropertyChange(L"FinishedItemCount");
		});

		if (!Settings{}.Get(Settings::DevMode, false))
		{
			Global::UIThread.TryEnqueue([] {
				winrt::Microsoft::UI::Xaml::Application::Current().Exit();
			});
		}
	}

	void RobocopyViewModel::updateCurrentSource(std::wstring_view path)
	{
		winrt::hstring source{ extractFilename(path) };
		std::lock_guard lock{ m_sourceMutex };
		m_source = std::move(source);
	}

	void RobocopyViewModel::updateCurrentSource(std::string_view utf8Path)
	{
		auto source = winrt::to_hstring(extractFilename(utf8Path));
		std::lock_guard lock{ m_sourceMutex };
		m_source = std::move(source);
	}

	void RobocopyViewModel::raiseProgressChange()
	{
		constexpr auto k_ProgressUpdateInterval = std::chrono::milliseconds{ 100 };
		auto const now = std::chrono::steady_clock::now();
		if (now - m_lastProgressUpdate.load(std::memory_order_relaxed) < k_ProgressUpdateInterval)
			return;
		m_lastProgressUpdate.store(now, std::memory_order_relaxed);

		Global::UIThread.TryEnqueue([this] 
		{ 
			raisePropertyChange(L"Source");
			raisePropertyChange(L"Percent");
			raisePropertyChange(L"FinishedItemCount");
		});
	}

	FastCopy::TaskbarState RobocopyViewModel::State()
	{
		return m_state;
	}

	winrt::hstring RobocopyViewModel::ErrorText()
	{
		std::lock_guard lock{ m_errorsMutex };
		return winrt::hstring{ m_errorText };
	}
}
