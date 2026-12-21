#pragma once
#include <winrt/base.h>
#include <winrt/Windows.Storage.h>
#include <winrt/Windows.Storage.FileProperties.h>
#include <winrt/Microsoft.UI.Xaml.Media.Imaging.h>

class IconBase
{
	winrt::hstring m_path;
	uint32_t m_requestId{};

	int getDecodePixelWidth(this auto& self, int defaultValue)
	{
		auto const width = self.Width();
		double const logicalWidth = !(std::isnan(width) || width <= 0) ? width : defaultValue;
		auto xamlRoot = self.XamlRoot();
		double const scale = xamlRoot
			? xamlRoot.RasterizationScale()
			: (GetDpiForSystem() / 96.0);
		return static_cast<int>(std::ceil(logicalWidth * scale));
	}
public:
	winrt::hstring Path()
	{
		return m_path;
	}

	template<typename Derived>
	winrt::fire_and_forget Path(this Derived& self, winrt::hstring value)
	{
		if (self.m_path == value)
			co_return;

		self.m_path = value;
		self.Icon().Source(nullptr);
		self.IsLoading(true);

		auto requestId = ++self.m_requestId;
		auto strongThis = self.get_strong();

		try
		{
			auto file = co_await Derived::getStorageItemFromPath(value);
			if (requestId != self.m_requestId)
				co_return;

			auto thumbnail = co_await file.GetThumbnailAsync(winrt::Windows::Storage::FileProperties::ThumbnailMode::SingleItem, 96);
			if (!thumbnail || requestId != self.m_requestId)
				co_return;

			winrt::Microsoft::UI::Xaml::Media::Imaging::BitmapImage bitmap;
			bitmap.DecodePixelType(winrt::Microsoft::UI::Xaml::Media::Imaging::DecodePixelType::Logical); //default is Physical
			bitmap.DecodePixelWidth(self.getDecodePixelWidth(48));
			co_await bitmap.SetSourceAsync(thumbnail);
			
			if (requestId != self.m_requestId)
				co_return;


			self.Icon().Source(bitmap);
		}
		catch (...)
		{

		}
		self.IsLoading(false);
	}
};