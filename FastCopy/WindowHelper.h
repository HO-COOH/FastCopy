#pragma once
#include <Windows.h>
#include <winrt/Microsoft.UI.Windowing.h>
#include <winrt/Microsoft.UI.Xaml.h>

/**
 * Scale a value based on dpi
 * @param value To be scaled
 * @param dpi The monitor dpi
 * @return scaled value
 */
LONG ScaleForDpi(UINT value, UINT dpi);


namespace MonitorInfo
{
	MONITORINFO GetPrimary();
	MONITORINFO GetFromWindow(HWND hwnd);
};


/**
 * Move and resize window, with dpi scaled to primary monitor
 */
void MoveAndResizeWindow(winrt::Microsoft::UI::Xaml::Window window, winrt::Windows::Graphics::RectInt32 windowRect);

/**
 * Center and resize window, with dpi scaled to primary monitor
 */
void CenterWindow(winrt::Microsoft::UI::Xaml::Window window, winrt::Windows::Graphics::SizeInt32 size);
void CenterWindow(winrt::Microsoft::UI::Xaml::Window window);
void CenterWindow(HWND window, winrt::Windows::Graphics::SizeInt32 size);


void ResizeWindowForDpi(HWND hwnd, winrt::Windows::Graphics::SizeInt32 size, UINT dpi);

/**
 * Bring window to the foreground, or at least above other windows if foreground rights are denied
 */
void BringToForeground(HWND hwnd);

/**
 * Bring the window to the foreground once it is visible. WindowEx keeps a window hidden until its
 * first frames have rendered, and a hidden window can't be activated, so call this from a window's
 * initialization instead of BringToForeground.
 */
void BringToForegroundWhenVisible(HWND hwnd);

