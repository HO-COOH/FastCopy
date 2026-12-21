#include "pch.h"
#include "ImageUtils.h"
#pragma comment(lib, "Gdi32.lib")
#include <CommCtrl.h>
#include <commoncontrols.h>
#include <shellapi.h>
#include <ShObjIdl_core.h>
#include "PathUtils.h"
#include "GdiplusInitializer.h"

winrt::Microsoft::UI::Xaml::Media::Imaging::WriteableBitmap HBitmapToWriteableBitmap(HBITMAP hBitmap, HBITMAP hMask)
{
	// Get the screen DC
	HDC dc = GetDC(NULL);

	// Get icon size info
	BITMAP bm = { 0 };
	GetObject(hBitmap, sizeof(BITMAP), &bm);
	if (bm.bmWidth == 0 || bm.bmHeight == 0)
		return nullptr;

	// Set up BITMAPINFO
	BITMAPINFO bmi
	{
		.bmiHeader = BITMAPINFOHEADER
		{
			.biSize = sizeof(BITMAPINFOHEADER),
			.biWidth = bm.bmWidth,
			.biHeight = -bm.bmHeight,
			.biPlanes = 1,
			.biBitCount = 32,
			.biCompression = BI_RGB
		}
	};

	// Extract the color bitmap
	int nBits = bm.bmWidth * bm.bmHeight;
	auto colorBits = std::make_unique<int32_t[]>(nBits);
	GetDIBits(dc, hBitmap, 0, bm.bmHeight, colorBits.get(), &bmi, DIB_RGB_COLORS);

	// Check whether the color bitmap has an alpha channel.
	BOOL hasAlpha = FALSE;
	for (int i = 0; i < nBits; i++) {
		if ((colorBits[i] & 0xff000000) != 0) {
			hasAlpha = TRUE;
			break;
		}
	}

	// If no alpha values available, apply the mask bitmap
	if (!hasAlpha) {
		// Extract the mask bitmap
		int32_t* maskBits = new int32_t[nBits];
		GetDIBits(dc, hMask, 0, bm.bmHeight, maskBits, &bmi, DIB_RGB_COLORS);
		// Copy the mask alphas into the color bits
		for (int i = 0; i < nBits; i++) {
			if (maskBits[i] == 0) {
				colorBits[i] |= 0xff000000;
			}
		}
		delete[] maskBits;
	}

	// Release DC and GDI bitmaps
	ReleaseDC(NULL, dc);
	DeleteObject(hBitmap);
	if (hMask != NULL)
		DeleteObject(hMask);


	{
		winrt::Microsoft::UI::Xaml::Media::Imaging::WriteableBitmap bitmap{ bm.bmWidth, bm.bmHeight };
		auto buffer = bitmap.PixelBuffer();
		auto pBuffer = buffer.data();
		for (int i = 0; i < nBits; i++)
		{
			*pBuffer = colorBits[i] & 0xff; ++pBuffer;
			*pBuffer = (colorBits[i] >> 8) & 0xff; ++pBuffer;
			*pBuffer = (colorBits[i] >> 16) & 0xff; ++pBuffer;
			*pBuffer = (colorBits[i] >> 24) & 0xff;

			if (i != nBits - 1) ++pBuffer;
		}
		return bitmap;
	}
}


winrt::Microsoft::UI::Xaml::Media::ImageSource GetIconFromWin32Menu(HBITMAP menuItemInfoBitmap)
{
	static GdiplusInitializer s_gdiPlusInitializer;
	if (!menuItemInfoBitmap)
		return nullptr;

	auto pbitmap = Gdiplus::Bitmap::FromHBITMAP(menuItemInfoBitmap, NULL);
	INT const height = pbitmap->GetHeight();
	INT const width = pbitmap->GetWidth();

	Gdiplus::Color c{ Gdiplus::Color::MakeARGB(255, 0, 0, 0) };

	Gdiplus::Rect bmBounds{ 0, 0, (INT)width, (INT)height };
	Gdiplus::BitmapData data{};
	pbitmap->LockBits(&bmBounds, Gdiplus::ImageLockModeRead, PixelFormat32bppRGB, &data);

	Gdiplus::Bitmap tmp{ width, height, data.Stride, PixelFormat32bppARGB, (BYTE*)data.Scan0 };
	Gdiplus::Bitmap clone{ width, height, PixelFormat32bppARGB };

	Gdiplus::Graphics* gr = Gdiplus::Graphics::FromImage(&clone);
	gr->DrawImage(&tmp, bmBounds);

	HBITMAP hbitmap{};
	clone.GetHBITMAP(c, &hbitmap);
	return HBitmapToWriteableBitmap(hbitmap);
}
