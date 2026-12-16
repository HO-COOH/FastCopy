#pragma once
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <mutex>
#include <string>
#include <utility>
#include <vector>
#include "RobocopyArgs.h"
#include "RobocopyProcessStatus.h"

enum class ProcessState
{
	Running,
	Pause,
	Cancel,
	Failed
};

struct RobocopyWorkItem
{
	RobocopyArgsBuilder args;
	std::vector<std::wstring> filesInJob;
	std::filesystem::path sourceRootDir;
	std::filesystem::path destRootDir;
	std::filesystem::path displaySource;
	int32_t itemFileCount{};
	bool deleteDestRoot{};
};

class RobocopyProcessPool
{
public:
	constexpr static uint32_t k_MaxConcurrentProcesses = 8;

	void Preallocate(size_t count);

	[[nodiscard]] ProcessState GetState() const noexcept;
	void SetState(ProcessState status) noexcept;
	[[nodiscard]] bool WaitIfPaused() const noexcept;

	[[nodiscard]] bool AcquireSlot() noexcept;
	[[nodiscard]] bool OnProcessFinished() noexcept;

	template<typename Callbacks>
	void Launch(RobocopyWorkItem&& item, Callbacks&& callbacks)
	{
		auto const index = m_nextIndex++;
		auto& status = m_statuses[index];
		status.m_sourceRootDir = std::move(item.sourceRootDir);
		status.m_destRootDir = std::move(item.destRootDir);
		status.m_itemFileCount = item.itemFileCount;
		status.m_deleteDestRoot = item.deleteDestRoot;

		try
		{
			RobocopyJobFile jobFile;
			if (!item.filesInJob.empty())
			{
				jobFile = RobocopyJobFile{ item.filesInJob };
				item.args.JOB(jobFile.PathView());
			}

			auto& proc = status.m_process.emplace(
				item.args,
				std::move(jobFile),
				[&status, callbacks = std::forward<Callbacks>(callbacks)]<typename Event>(Event&& event) mutable
				{
					callbacks(status, std::forward<Event>(event));
				}
			);
			registerLaunchedProcess(index, proc);
		}
		catch (...)
		{
			status.m_hasError = true;
			(void)OnProcessFinished();
			throw;
		}
	}

	void Pause();
	void Resume();
	bool Cancel();
	void Fail();

	[[nodiscard]] uint64_t GetInFlightCopiedBytes() const noexcept;

private:
	constexpr static uint32_t k_SchedulerStopFlag = 1u << 31;

	void registerLaunchedProcess(size_t index, RobocopyProcess& process);
	void stopScheduling() noexcept;
	void suspendAll();
	void resumeAll();
	void terminateAll();

	std::mutex m_processMutex;
	std::vector<RobocopyProcessStatus> m_statuses;
	size_t m_nextIndex{};
	size_t m_launchedCount{};
	std::atomic_size_t m_statusCount{};
	std::atomic_uint32_t m_activeProcesses{};
	std::atomic<ProcessState> m_status{ ProcessState::Running };
	std::atomic_size_t m_remainingProcesses{};
};
