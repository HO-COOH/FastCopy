#include "pch.h"
#include "ConfirmDeleteFolderWindow.xaml.h"
#if __has_include("ConfirmDeleteFolderWindow.g.cpp")
#include "ConfirmDeleteFolderWindow.g.cpp"
#endif

#include "ResourceHelper.h"
#include "RobocopyViewModel.h"
#include "LongPath.h"
#include <filesystem>

namespace winrt::FastCopy::implementation
{
    ConfirmDeleteFolderWindow::ConfirmDeleteFolderWindow(RobocopyViewModel& viewModel)
    {
        auto const& itemPath = viewModel.m_recordFile.GetItemPath(0);
        std::filesystem::path const folderPath{ itemPath };
        m_folderPath = winrt::hstring{ itemPath };
        m_folderName = winrt::hstring{ folderPath.filename().native() };
        
        WIN32_FILE_ATTRIBUTE_DATA fileAttrData{};
        auto const extendedPath = LongPath::ToExtended(itemPath);
        if (GetFileAttributesExW(extendedPath.c_str(), GetFileExInfoStandard, &fileAttrData))
        {
            m_dateCreated = winrt::clock::from_FILETIME(fileAttrData.ftCreationTime);
        }
    }

    winrt::hstring ConfirmDeleteFolderWindow::FolderName()
    {
        return m_folderName;
    }

    winrt::hstring ConfirmDeleteFolderWindow::FolderPath()
    {
        return m_folderPath;
    }

    winrt::Windows::Foundation::DateTime ConfirmDeleteFolderWindow::DateCreated()
    {
        return m_dateCreated;
    }
}

