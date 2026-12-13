#include "ClipboardFileTransfer.h"
#include "ClipboardFormat.h"
#include "AppFolders.h"
#include "FastCopyLauncher.h"
#include "LongPath.h"
#include "RecordFile.h"
#include <wil/resource.h>
#include <PathCch.h>
#include <algorithm>
#include <type_traits>
#include "ShellIdlList.h"
#include "HDrop.hpp"

static std::optional<DWORD> getPreferredDropEffect()
{
	static auto preferredDropEffectFormat = RegisterClipboardFormatW(CFSTR_PREFERREDDROPEFFECT);
    ClipboardFormat const effect{ preferredDropEffectFormat };
    if (!effect || effect.size() < sizeof(DWORD))
        return std::nullopt;

    return *reinterpret_cast<DWORD const*>(effect.data());
}


// Explorer's CF_HDROP synthesis fails with ERROR_INSUFFICIENT_BUFFER whenever any selected
// item exceeds MAX_PATH (or mangles names to 8.3). CFSTR_SHELLIDLIST carries the raw PIDLs
// directly and resolves paths up to PATHCCH_MAX_CCH.
static std::vector<std::wstring> readShellIdList(UINT shellIdListFormat)
{
    std::vector<std::wstring> paths;

    ClipboardFormat const idList{ shellIdListFormat };
    if (!idList || idList.size() < sizeof(CIDA))
        return paths;

    ShellIdlList const idlList{ idList.data() };
	auto const count = idlList.Count();
    if (count == 0)
        return paths;

    auto const& parentPidl = idlList.Parent();

    wchar_t pathBuffer[PATHCCH_MAX_CCH]{};
    paths.reserve(count);

    for (UINT i = 0; i < count; ++i)
    {
        auto const& childPidl = idlList[i];
        //we use std::remove_pointer_t here to silence unaligned warning
        wil::unique_cotaskmem_ptr<std::remove_pointer_t<PIDLIST_ABSOLUTE>> fullPidl{ ILCombine(&parentPidl, &childPidl) };
        if (!fullPidl || !SHGetPathFromIDListEx(
                fullPidl.get(),
                pathBuffer,
                static_cast<DWORD>(std::size(pathBuffer)),
                GPFIDL_DEFAULT))
        {
            //Non-filesystem items (e.g. MTP devices or virtual folders) cannot be handled
            paths.clear();
            return paths;
        }

        paths.push_back(LongPath::ToUnextended(pathBuffer));
    }

    return paths;
}

static std::vector<std::wstring> readDropFiles()
{
    std::vector<std::wstring> paths;

    ClipboardFormat const drop{ CF_HDROP };
    if (!drop)
        return paths;

	HDrop const dropData{ drop.data(), drop.size() };
	if (!dropData.IsValid())
		return paths;

    // A run of null-terminated paths ended by an extra null. Counting whole wchar_t from
    // the list start is the bounds validation DragQueryFileW used to do for us, and the
    // single forward walk is what it could not: it restarts from the head on every call,
    // which made reading N paths quadratic.
    auto const* cursor = dropData.Begin();
    auto const* const end = dropData.End();

    while (cursor < end && *cursor)
    {
        auto const* const terminator = std::find(cursor, end, L'\0');
        if (terminator == end)
        {
            // The last path runs to the end of the block with no terminator in sight.
            paths.clear();
            return paths;
        }
        paths.push_back(LongPath::ToLongName(std::wstring_view{ cursor, terminator }));
        cursor = terminator + 1;
    }

    return paths;
}

std::optional<ClipboardFileTransfer> ClipboardFileTransfer::Read()
{
    // Reading needs no owner window. Another process holding the clipboard open fails
    // this outright, which is why the paths are copied out of the locked blocks and into
    // the vector before the scope exit closes it again.
    if (!OpenClipboard(nullptr))
    {
        return std::nullopt;
    }
    auto const closeClipboard = wil::scope_exit([] { CloseClipboard(); });

    static UINT const shellIdListFormat = RegisterClipboardFormatW(CFSTR_SHELLIDLIST);
    auto paths = IsClipboardFormatAvailable(shellIdListFormat)
        ? readShellIdList(shellIdListFormat)
        : readDropFiles();
    if (paths.empty())
    {
        return std::nullopt;
    }

    ClipboardFileTransfer transfer{ .paths = std::move(paths) };
    if (auto const effect = getPreferredDropEffect())
    {
        auto const value = *effect;
        transfer.move = (value & DROPEFFECT_MOVE) && !(value & DROPEFFECT_COPY);
    }

    return std::move(transfer);
}

static std::filesystem::path WriteRecordFile(ClipboardFileTransfer const& transfer)
{
    // The hook writes into its own folder: Recorder::HasRecord scans the shell
    // extension's, and a record left behind there would keep the Paste entry showing.
    std::filesystem::path recordPath = AppFolders::ClipboardRecordsFolder(true) /
        MakeRecordFileName(transfer.move ? L'M' : L'C', L".bin");

    RecordFile record{ recordPath };
    for (auto const& source : transfer.paths)
    {
        record << source;
    }
    if (!record.Close())
    {
        std::error_code error;
        std::filesystem::remove(recordPath, error);
        recordPath.clear();
    }
    return recordPath;
}

bool ClipboardFileTransfer::Paste(std::filesystem::path const& destination) const
{
    auto record = WriteRecordFile(*this);
    if (record.empty())
        return false;

    if (LaunchFastCopy(destination.native(), record.native()))
        return true;

    std::error_code error;
    std::filesystem::remove(record, error);
    return false;
}
