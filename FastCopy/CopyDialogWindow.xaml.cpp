// Copyright (c) Microsoft Corporation and Contributors.
// Licensed under the MIT License.

#include "pch.h"
#include "CopyDialogWindow.xaml.h"
#if __has_include("CopyDialogWindow.g.cpp")
#include "CopyDialogWindow.g.cpp"
#endif

#include "WindowHelper.h"
#include "Global.h"
#include "Taskbar.h"
#include <include/HwndHelper.hpp>
#include "KeyFormatter.hpp"
#include "WindowEffectHelper.h"
#include "RobocopyViewModel.h"
#include <shellapi.h>
#pragma comment(lib, "gdiplus.lib")

namespace winrt::FastCopy::implementation
{
	CopyDialogWindow::CopyDialogWindow(WindowEffectHelper& windowEffectHelper, RobocopyViewModel& robocopyViewModel) : 
		m_windowEffectHelper{ windowEffectHelper },
		m_viewModel{ robocopyViewModel }
    {
        //Don't touch Window()/Hwnd()/AppWindow()/SetTitleBar() here, they make us the window content.
        //Parsing the XAML while already in the window's namescope puts the x:Load stubs in that namescope instead of ours, and FindName can't find them
        Global::UIThread = DispatcherQueue();
        Instance = this;
    }

    void CopyDialogWindow::InitializeComponent()
    {
		CopyDialogWindowT::InitializeComponent();
        CenterWindow(Window(), NormalSize);
		m_windowEffectHelper.SetTarget(*this, RootPanel());
		m_windowEffectHelper.SetListenThemeChange();
		BringToForegroundWhenVisible(reinterpret_cast<HWND>(Hwnd()));
        m_stateManager.SetRoot(VisualStateRoot());

        //The view model outlives this window, so its handlers hold it weakly. A strong ref would keep it alive past XAML shutdown
        m_viewModel.DuplicateFiles().VectorChanged({ get_weak(),
            [this](auto&&...)
            {
                updateVisualStates();
            }
        });
    }

    winrt::FastCopy::RobocopyViewModel CopyDialogWindow::ViewModel()
    {
		return m_viewModel;
    }

    void CopyDialogWindow::HyperlinkButton_Click(
        winrt::Windows::Foundation::IInspectable const&,
        winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
    {
        ShellExecuteW(
            nullptr,
            L"open",
            m_viewModel.m_destination.c_str(),
            nullptr,
            nullptr,
            SW_SHOWNORMAL
        );
    }

    void CopyDialogWindow::ShowGraphButton_Click(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
    {
        m_stateManager.ToggleShowGraph();
        updateVisualStates();
    }

    void CopyDialogWindow::updateVisualStates()
    {
        if (m_viewModel.State() == FastCopy::TaskbarState::Failed)
            return;

        m_stateManager.Update(m_viewModel.m_duplicateFiles->Size(), SpeedGraph() != nullptr);
    }

    void CopyDialogWindow::WindowEx_Closed(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::WindowEventArgs const&)
    {
        m_viewModel.Cancel();
    }

	winrt::hstring CopyDialogWindow::GetTextFromKeyboardAccelerators(winrt::Windows::Foundation::Collections::IVector<winrt::Microsoft::UI::Xaml::Input::KeyboardAccelerator> const& keys)
	{
		if (keys.Size() == 0)
			return {};

		auto key = *keys.First();
		auto const virtualKey = key.Key();
		auto const modifiers = key.Modifiers();
		if (modifiers == winrt::Windows::System::VirtualKeyModifiers::None)
			return std::formatter<winrt::Windows::System::VirtualKey, wchar_t>::virtualKeyToText(virtualKey);

		return winrt::hstring{ std::format(L"{}+{}", modifiers, virtualKey) };
	}

    winrt::hstring CopyDialogWindow::GetOperationIconForTheme(winrt::FastCopy::RobocopyViewModel const& viewModel, bool systemUseLightTheme)
    {
        switch (winrt::get_self<RobocopyViewModel>(viewModel)->m_recordFile.GetOperation())
        {
            case CopyOperation::Copy: return systemUseLightTheme ? L"copy-light-blue.ico" : L"copy-dark-blue.ico";
            case CopyOperation::Move: return systemUseLightTheme ? L"cut-light-blue.ico" : L"cut-dark-blue.ico";
            case CopyOperation::Delete: return systemUseLightTheme ? L"delete-light.ico" : L"delete-dark.ico";
            default: return L"Assets/Main.ico";
        }
    }

    void CopyDialogWindow::CheckBox_PointerEntered(winrt::Windows::Foundation::IInspectable const& sender, winrt::Microsoft::UI::Xaml::Input::PointerRoutedEventArgs const& e)
    {
        auto checkbox = sender.as<winrt::Microsoft::UI::Xaml::Controls::CheckBox>();
        auto tooltip = winrt::Microsoft::UI::Xaml::Controls::ToolTipService::GetToolTip(checkbox).as<winrt::Microsoft::UI::Xaml::Controls::ToolTip>();
        auto viewModel = checkbox.DataContext().as<winrt::FastCopy::FileInfoViewModel>();
        auto itemsControl = tooltip.Content().as<winrt::Microsoft::UI::Xaml::Controls::ItemsControl>();
        if (auto source = viewModel.tooltipInfo(); itemsControl.ItemsSource() != source)
            itemsControl.ItemsSource(source);
    }
}
