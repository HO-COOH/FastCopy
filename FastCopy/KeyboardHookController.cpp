#include "pch.h"
#include "KeyboardHookController.h"
#include "../Public/KeyboardHookSettings.h"
#include "../Public/ModulePath.h"
#include <wil/resource.h>
#include <wil/result_macros.h>
#include <chrono>
#include <filesystem>

static bool isRunning() noexcept
{
    wil::unique_mutex_nothrow keyboardHookSingleton;
    return 
        keyboardHookSingleton.try_open(KeyboardHookSettings::SingletonName, SYNCHRONIZE) ||
        GetLastError() == ERROR_ACCESS_DENIED;
}

static winrt::Windows::Foundation::IAsyncAction stop()
{
    auto const window = FindWindowExW(HWND_MESSAGE, nullptr, KeyboardHookSettings::WindowClassName, nullptr);
    if (!window)
        co_return;

    DWORD processId{};
    GetWindowThreadProcessId(window, &processId);

    wil::unique_handle const process{ processId ? OpenProcess(SYNCHRONIZE, FALSE, processId) : nullptr };
    if (PostMessageW(window, WM_CLOSE, 0, 0) && process)
        co_await winrt::resume_on_signal(process.get(), std::chrono::seconds{ 1 });
}

namespace KeyboardHookController
{

    bool IsEnabled()
    {
        return KeyboardHookSettings::IsEnabled();
    }

    winrt::Windows::Foundation::IAsyncAction SetEnabled(bool enabled)
    {
        if (!KeyboardHookSettings::SetEnabled(enabled))
            co_return;

        if (enabled)
            Start();
        else
            co_await stop();
    }

    void Start()
    {
        if (isRunning() || !IsEnabled())
            return;

        auto const modulePath = ModulePath();
        THROW_HR_IF(E_UNEXPECTED, modulePath.empty());

        std::filesystem::path hookPath{ modulePath };
        auto const workingDir = hookPath.parent_path();
        hookPath.replace_filename(L"FastCopyKeyboardHook.exe");

        STARTUPINFOW startupInfo{ sizeof(startupInfo) };
        wil::unique_process_information processInfo;
        THROW_IF_WIN32_BOOL_FALSE(CreateProcessW(
            hookPath.c_str(),
            nullptr,
            nullptr,
            nullptr,
            FALSE,
            CREATE_NO_WINDOW,
            nullptr,
            workingDir.c_str(),
            &startupInfo,
            processInfo.addressof()));
    }
}
