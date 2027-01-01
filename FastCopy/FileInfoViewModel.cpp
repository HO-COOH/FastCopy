#include "pch.h"
#include "FileInfoViewModel.h"
#if __has_include("FileInfoViewModel.g.cpp")
#include "FileInfoViewModel.g.cpp"
#endif

#include <Propkey.h>   // PKEY_* constants
#include "ShellItem2.h"
#include "PropertyDescription.h"
#include "RobocopyViewModel.h"
#include "ExtendedFileInfo.h"

namespace winrt::FastCopy::implementation
{
	FileInfoViewModel::FileInfoViewModel(std::wstring_view path, bool isSource, RobocopyViewModel& robocopyViewModel) :
		WinRTFileInfo{ path },
		m_path{ path }, 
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
		//this is only used in confirm delete window, not in copy dialog, so we construct ShellItem2 lazily
		return ShellItem2{ m_path.data() }.GetString(PKEY_ItemTypeText).get();
	}

	void FileInfoViewModel::Selected(bool value, bool raisePropertyChangeToOutterViewModel)
	{
		if (std::exchange(m_selected, value) == value)
			return;

		raisePropertyChange(L"Selected");

		if(raisePropertyChangeToOutterViewModel)
		{ 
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
	}

	winrt::Windows::Foundation::Collections::IVector<winrt::Windows::Foundation::IInspectable> FileInfoViewModel::tooltipInfo()
	{
		if (m_tooltipInfo)
			return m_tooltipInfo;

		static std::array propertyDescription
		{
			std::pair{ PKEY_FileDescription, winrt::hstring{ PropertyDescription{ PKEY_FileDescription }.GetDisplayName().get() } },
			std::pair{ PKEY_Software_ProductName, winrt::hstring{ PropertyDescription{ PKEY_Software_ProductName }.GetDisplayName().get() } },
			std::pair{ PKEY_FileVersion, winrt::hstring{ PropertyDescription{ PKEY_FileVersion }.GetDisplayName().get() } },
			std::pair{ PKEY_Copyright, winrt::hstring{ PropertyDescription{ PKEY_Copyright }.GetDisplayName().get() } }
		};

		ShellItem2 shellItem{ m_path.data() };
		std::vector<winrt::Windows::Foundation::IInspectable> tooltipInfo;
		tooltipInfo.reserve(propertyDescription.size());
		for (auto const& [key, description] : propertyDescription)
		{
			auto value = shellItem.GetString(key);
			if (!value)
				continue;

			tooltipInfo.emplace_back(winrt::make<ExtendedFileInfo>(
				description,
				value.get() 
			));
		}
		m_tooltipInfo = winrt::single_threaded_vector(std::move(tooltipInfo));
		return m_tooltipInfo;
	}
}
