#pragma once
#include <string_view>
#include <Windows.h>
#include <winrt/Microsoft.UI.Xaml.Media.Imaging.h>



/**
 * @brief HBITMAP -> winrt::Microsoft::UI::Xaml::Media::Imaging::WritableBitmap
 */
winrt::Microsoft::UI::Xaml::Media::Imaging::WriteableBitmap HBitmapToWriteableBitmap(
	HBITMAP hBitmap, 
	HBITMAP hMask = NULL);


winrt::Microsoft::UI::Xaml::Media::ImageSource GetIconFromWin32Menu(HBITMAP menuItemInfoBitmap);
