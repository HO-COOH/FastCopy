#pragma once
#include "FileInfoViewModel.g.h"
#include "WinRTFileInfo.h"
#include <include/PropertyChangeHelper.hpp>

namespace winrt::FastCopy::implementation
{
    struct RobocopyViewModel;

    struct FileInfoViewModel : FileInfoViewModelT<FileInfoViewModel>, WinRTFileInfo, MvvmHelper::PropertyChangeHelper<FileInfoViewModel>
    {
        FileInfoViewModel(std::wstring_view path, bool isSource, RobocopyViewModel& robocopyViewModel);

        winrt::hstring Path();
        winrt::hstring Filename();

        winrt::hstring Description();

        void Selected(bool value, bool raisePropertyChangeToOutterViewModel = true);
        constexpr bool Selected() const noexcept 
        { 
            return m_selected; 
        }

        winrt::Windows::Foundation::Collections::IVector<winrt::Windows::Foundation::IInspectable> tooltipInfo();
    private:
        winrt::hstring m_path;
        bool const m_isSource;
        bool m_selected = false;
        RobocopyViewModel& m_robocopyViewModel;
        winrt::Windows::Foundation::Collections::IVector<winrt::Windows::Foundation::IInspectable> m_tooltipInfo{ nullptr };
    };
}
