#include "pch.h"
#include "WindowHelper.h"
#include <memory>
#include <microsoft.ui.xaml.window.h>
#include <winrt/Microsoft.UI.Interop.h>
#include "Global.h"
#include <include/HwndHelper.hpp>

LONG ScaleForDpi(UINT value, UINT dpi)
{
    return static_cast<LONG>(value * (dpi / 96.0));
}

void MoveAndResizeWindow(winrt::Microsoft::UI::Xaml::Window window, winrt::Windows::Graphics::RectInt32 windowRect)
{
    auto const dpi = GetDpiForWindow(GetHwnd(window));
    windowRect.Width = ScaleForDpi(windowRect.Width, dpi);
    windowRect.Height = ScaleForDpi(windowRect.Height, dpi);
    window.AppWindow().MoveAndResize(windowRect);
}

void CenterWindow(winrt::Microsoft::UI::Xaml::Window window, winrt::Windows::Graphics::SizeInt32 size)
{
    auto const monitorInfo = MonitorInfo::GetPrimary();
    auto const dpi = GetDpiForWindow(GetHwnd(window));
    MoveAndResizeWindow(window, 
    {
        .X = (monitorInfo.rcWork.right - monitorInfo.rcWork.left - ScaleForDpi(size.Width, dpi)) / 2,
        .Y = (monitorInfo.rcWork.bottom - monitorInfo.rcWork.top - ScaleForDpi(size.Height, dpi)) / 2,
        .Width = size.Width,
        .Height = size.Height
    });
}

void CenterWindow(winrt::Microsoft::UI::Xaml::Window window)
{
    auto const hwnd = GetHwnd(window);
    auto const monitorInfo = MonitorInfo::GetFromWindow(hwnd);
    RECT rect;
    GetWindowRect(hwnd, &rect);
    auto const windowWidth = rect.right - rect.left;
    auto const windowHeight = rect.bottom - rect.top;
    SetWindowPos(
        hwnd,
        nullptr,
        (monitorInfo.rcWork.right - monitorInfo.rcWork.left - windowWidth) / 2,
        (monitorInfo.rcWork.bottom - monitorInfo.rcWork.top - windowHeight) / 2,
        0, 0,
        SWP_NOACTIVATE | SWP_NOSIZE | SWP_NOZORDER
    );
}

void CenterWindow(HWND window, winrt::Windows::Graphics::SizeInt32 size)
{
    auto const monitorInfo = MonitorInfo::GetFromWindow(window);
    auto const dpi = GetDpiForWindow(window);
    auto const scaledWidth = ScaleForDpi(size.Width, dpi);
    auto const scaledHeight = ScaleForDpi(size.Height, dpi);
    SetWindowPos(
        window,
        nullptr,
        (monitorInfo.rcWork.right - monitorInfo.rcWork.left - scaledWidth) / 2,
        (monitorInfo.rcWork.bottom - monitorInfo.rcWork.top - scaledHeight) / 2,
        scaledWidth, scaledHeight,
        SWP_NOACTIVATE | SWP_NOZORDER
    );
}

void ResizeWindowForDpi(HWND hwnd, winrt::Windows::Graphics::SizeInt32 size, UINT dpi)
{
    size.Height = ScaleForDpi(size.Height, dpi);
    size.Width = ScaleForDpi(size.Width, dpi);
    SetWindowPos(
        hwnd,
        nullptr,
        0,
        0,
        size.Width,
        size.Height,
        SWP_NOMOVE | SWP_NOACTIVATE | SWP_NOZORDER
    );
}

void BringToForeground(HWND hwnd)
{
    //A hidden window can't be activated: SetForegroundWindow either fails or points the foreground at
    //a window the user can't see.
    if (!hwnd || !IsWindowVisible(hwnd))
        return;

    if (SetForegroundWindow(hwnd))
        return;

    //Denied - the process that launched us wasn't the foreground process, so AllowSetForegroundWindow
    //had nothing to grant. SetForegroundWindow only goes through for the foreground process or one
    //attached to its input queue, so attach for the duration of the call. A plain z-order bump would
    //leave the window in front but inactive.
    auto const foreground = GetForegroundWindow();
    auto const foregroundThread = foreground ? GetWindowThreadProcessId(foreground, nullptr) : 0;
    auto const currentThread = GetCurrentThreadId();
    bool const attached = foregroundThread && foregroundThread != currentThread &&
        AttachThreadInput(currentThread, foregroundThread, TRUE);

    BringWindowToTop(hwnd);
    bool const activated = SetForegroundWindow(hwnd) != FALSE;

    if (attached)
        AttachThreadInput(currentThread, foregroundThread, FALSE);

    if (activated)
        return;

    //Last resort that still activates without foreground rights
    SwitchToThisWindow(hwnd, TRUE);
    if (GetForegroundWindow() == hwnd)
        return;

    //Still denied - force z-order above other windows without requiring foreground rights.
    SetWindowPos(hwnd, HWND_TOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    SetWindowPos(hwnd, HWND_NOTOPMOST, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
}

void BringToForegroundWhenVisible(HWND hwnd)
{
    if (IsWindowVisible(hwnd))
    {
        BringToForeground(hwnd);
        return;
    }

    auto const revoker = std::make_shared<winrt::Microsoft::UI::Xaml::Media::CompositionTarget::Rendered_revoker>();
    *revoker = winrt::Microsoft::UI::Xaml::Media::CompositionTarget::Rendered(
        winrt::auto_revoke,
        [hwnd, revoker](auto&&, auto&&)
        {
            if (!IsWindow(hwnd))
            {
                revoker->revoke();
                return;
            }

            if (IsWindowVisible(hwnd))
            {
                BringToForeground(hwnd);
                revoker->revoke();
            }
        });
}

namespace MonitorInfo
{
    MONITORINFO GetPrimary()
    {
        MONITORINFO info
        {
            .cbSize = sizeof(info)
        };
        GetMonitorInfoW(MonitorFromPoint(POINT{}, MONITOR_DEFAULTTOPRIMARY), &info);
        return info;
    }

    MONITORINFO GetFromWindow(HWND hwnd)
    {
        MONITORINFO info
        {
            .cbSize = sizeof(info)
        };
        GetMonitorInfoW(MonitorFromWindow(hwnd, MONITOR_DEFAULTTONEAREST), &info);
        return info;
    }
}
