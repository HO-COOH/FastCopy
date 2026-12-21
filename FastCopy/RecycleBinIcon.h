#pragma once
#include <winrt/Microsoft.UI.Xaml.Media.Imaging.h>
#include "WindowHelper.h"

struct RecycleBinIcon : winrt::Microsoft::UI::Xaml::Media::Imaging::WriteableBitmap
{
	explicit RecycleBinIcon(uint32_t pixelSize = static_cast<uint32_t>(ScaleForDpi(48, GetDpiForSystem())));
};

