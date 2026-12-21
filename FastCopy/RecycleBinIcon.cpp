#include "pch.h"
#include "RecycleBinIcon.h"
#include <wil/resource.h>
#include <shellapi.h>
#include <CommCtrl.h>
#include <commoncontrols.h>
#include <wincodec.h>
#include <winrt/Windows.Storage.Streams.h>

#pragma comment(lib, "windowscodecs.lib")

RecycleBinIcon::RecycleBinIcon(uint32_t pixelSize)
	: WriteableBitmap(static_cast<int32_t>(pixelSize), static_cast<int32_t>(pixelSize))
{
	SHSTOCKICONINFO stockIconInfo{ .cbSize = sizeof(SHSTOCKICONINFO) };
	winrt::check_hresult(SHGetStockIconInfo(SIID_RECYCLERFULL, SHGSI_SYSICONINDEX, &stockIconInfo));

	winrt::com_ptr<IImageList> imageList;
	winrt::check_hresult(SHGetImageList(
		pixelSize > 48 ? SHIL_JUMBO : SHIL_EXTRALARGE,
		IID_PPV_ARGS(imageList.put())));

	wil::unique_hicon icon;
	winrt::check_hresult(imageList->GetIcon(stockIconInfo.iSysImageIndex, ILD_TRANSPARENT, icon.put()));

	auto wicFactory = winrt::create_instance<IWICImagingFactory>(CLSID_WICImagingFactory);
	winrt::com_ptr<IWICBitmap> bitmap;
	winrt::check_hresult(wicFactory->CreateBitmapFromHICON(icon.get(), bitmap.put()));

	winrt::com_ptr<IWICFormatConverter> converter;
	winrt::check_hresult(wicFactory->CreateFormatConverter(converter.put()));
	winrt::check_hresult(converter->Initialize(
		bitmap.get(),
		GUID_WICPixelFormat32bppPBGRA,
		WICBitmapDitherTypeNone,
		nullptr,
		0.0,
		WICBitmapPaletteTypeCustom));

	winrt::com_ptr<IWICBitmapSource> source = converter;
	UINT width{}, height{};
	winrt::check_hresult(bitmap->GetSize(&width, &height));
	if (width != pixelSize || height != pixelSize)
	{
		winrt::com_ptr<IWICBitmapScaler> scaler;
		winrt::check_hresult(wicFactory->CreateBitmapScaler(scaler.put()));
		winrt::check_hresult(scaler->Initialize(
			converter.get(),
			pixelSize,
			pixelSize,
			WICBitmapInterpolationModeFant));

		source = scaler;
	}

	auto buffer = PixelBuffer();
	winrt::check_hresult(source->CopyPixels(
		nullptr,
		pixelSize * 4,
		buffer.Length(),
		buffer.data()));
}
