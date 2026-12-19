#include "pch.h"
#include "FileInfoViewModel.h"
#if __has_include("FileInfoViewModel.g.cpp")
#include "FileInfoViewModel.g.cpp"
#endif

#include "ImageUtils.h"
#include <filesystem>
#include <Propkey.h>   // PKEY_* constants
#include <shellapi.h>
#include <atlbase.h>
#include <ShlObj_core.h>
#include <wil/com.h>
#include "ShellItem2.h"
#include "PropertyDescription.h"
#include "RobocopyViewModel.h"
#include "ExtendedFileInfo.h"

namespace winrt::FastCopy::implementation
{
	FileInfoViewModel::FileInfoViewModel(std::wstring_view path, bool isSource, RobocopyViewModel& robocopyViewModel) :
		WinRTFileInfo{ path },
		m_path{ path }, 
		m_shellItem{ m_path.data() },
		m_isSource{ isSource },
		m_robocopyViewModel{ robocopyViewModel }
	{
	}

	winrt::hstring FileInfoViewModel::Path()
	{
		return m_path;
	}

	winrt::hstring FileInfoViewModel::Filename()
    {
		return std::filesystem::path{ m_path.data()}.filename().wstring().data();
    }

	winrt::hstring FileInfoViewModel::Description()
	{
		return m_shellItem.GetString(PKEY_ItemType).get();
	}

	void FileInfoViewModel::Selected(bool value)
	{
		if (std::exchange(m_selected, value) == value)
			return;

		raisePropertyChange(L"Selected");
		value ?
			(
				m_isSource ?
					m_robocopyViewModel.AddSource() :
					m_robocopyViewModel.AddDestination()
			) :
			(
				m_isSource ?
				m_robocopyViewModel.RemoveSource() :
				m_robocopyViewModel.RemoveDestination()
			);
	}

	winrt::Microsoft::UI::Xaml::Media::ImageSource FileInfoViewModel::Bitmap()
	{
		try 
		{
			if (auto icon = GetHBitmapFromFile(m_path.data()))
				return HBitmapToWriteableBitmap(icon);
		}
		catch (...) {}

		try 
		{
			if (auto icon = GetHIconFromFile(m_path.data()))				
				return HIconToWriteableBitmap(icon);
		}
		catch (...) {}

		winrt::Microsoft::UI::Xaml::Media::Imaging::BitmapImage image{ winrt::Windows::Foundation::Uri{L"ms-appx:///Assets/FileDefault.ico" } };
		return image;
	}

	winrt::Windows::Foundation::Collections::IVector<winrt::Windows::Foundation::IInspectable> FileInfoViewModel::tooltipInfo()
	{
		static std::array propertyDescription
		{
			std::pair{ PKEY_FileDescription, winrt::hstring{ PropertyDescription{ PKEY_FileDescription }.GetDisplayName().get() } },
			std::pair{ PKEY_Software_ProductName, winrt::hstring{ PropertyDescription{ PKEY_Software_ProductName }.GetDisplayName().get() } },
			std::pair{ PKEY_FileVersion, winrt::hstring{ PropertyDescription{ PKEY_FileVersion }.GetDisplayName().get() } },
			std::pair{ PKEY_Copyright, winrt::hstring{ PropertyDescription{ PKEY_Copyright }.GetDisplayName().get() } }
		};

		std::vector<winrt::Windows::Foundation::IInspectable> m_tooltipInfo;
		m_tooltipInfo.reserve(propertyDescription.size());
		for (auto const& [key, description] : propertyDescription)
		{
			auto value = m_shellItem.GetString(key);
			if (!value)
				continue;

			m_tooltipInfo.push_back(winrt::make<ExtendedFileInfo>( 
				description,
				value.get() 
			));
		}
		return winrt::single_threaded_vector(std::move(m_tooltipInfo));
	}
}
