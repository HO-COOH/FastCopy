#include "FastCopyLauncher.h"
#include "LongPath.h"
#include "ModulePath.h"
#include <Windows.h>
#include <wil/resource.h>
#include <filesystem>
#include <format>
#include <string>

extern "C" IMAGE_DOS_HEADER __ImageBase;

bool LaunchFastCopy(std::wstring_view destination, std::wstring_view recordFile)
{
    auto const modulePath = ModulePath(reinterpret_cast<HMODULE>(&__ImageBase));
    if (modulePath.empty())
    {
        return false;
    }

    auto const exeDir = std::filesystem::path{ modulePath }.parent_path();
    auto const exePath = exeDir / L"FastCopy.exe";

    std::wstring cmdLine;
    if (destination.empty())
    {
        cmdLine = std::format(LR"("{}" "{}")", exePath.native(), recordFile);
    }
    else
    {
        auto cleanDest = LongPath::ToUnextended(destination);
        size_t trailingBackslashes = 0;
        while (trailingBackslashes < cleanDest.size() &&
               cleanDest[cleanDest.size() - 1 - trailingBackslashes] == L'\\')
        {
            ++trailingBackslashes;
        }
        cleanDest.append(trailingBackslashes, L'\\');
        cmdLine = std::format(LR"("{}" "{}" "{}")", exePath.native(), recordFile, cleanDest);
    }

#if (defined _DEBUG) || (defined DEBUG)
    OutputDebugStringW(cmdLine.c_str());
#endif

    // Both callers are windowless or background: the hook has no foreground window worth
    // the name, and the shell extension runs inside dllhost.exe. Without this the main
    // window opens behind the window the user was looking at.
    AllowSetForegroundWindow(ASFW_ANY);

    STARTUPINFOW startupInfo{ sizeof(startupInfo) };
    wil::unique_process_information processInfo;
    if (!CreateProcessW(
            exePath.c_str(),
            cmdLine.data(),
            nullptr,
            nullptr,
            FALSE,
            0,
            nullptr,
            exeDir.c_str(),
            &startupInfo,
            processInfo.addressof()))
    {
        return false;
    }

    AllowSetForegroundWindow(processInfo.dwProcessId);
    return true;
}
