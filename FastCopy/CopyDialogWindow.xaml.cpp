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
#pragma comment(lib, "gdiplus.lib")


static auto backSlashToForwardSlash(std::wstring_view path)
{
	std::wstring transformed;
    transformed.reserve(path.size());
	std::ranges::transform(path, std::back_inserter(transformed), [](wchar_t c)
	{
		return c == L'\\' ? L'/' : c;
	});
	return transformed;
}

static winrt::Windows::Foundation::Uri pathToUri(std::wstring_view path)
{
	return winrt::Windows::Foundation::Uri{
		std::format(L"file:///{}", backSlashToForwardSlash(path))
	};
}

namespace winrt::FastCopy::implementation
{
	CopyDialogWindow::CopyDialogWindow(WindowEffectHelper& windowEffectHelper, RobocopyViewModel& robocopyViewModel) : 
		m_windowEffectHelper{ windowEffectHelper },
		m_viewModel{ robocopyViewModel }
    {
        //Don't touch Window()/Hwnd()/AppWindow()/SetTitleBar() here, they make us the window content.
        //Parsing the XAML while already in the window's namescope puts the x:Load stubs in that namescope instead of ours, and FindName can't find them
        Global::UIThread = DispatcherQueue();

        //The view model outlives this window, so its handlers hold it weakly. A strong ref would keep it alive past XAML shutdown
		m_viewModel.DuplicateFiles().VectorChanged(
            { get_weak(), [this](winrt::Windows::Foundation::Collections::IObservableVector<winrt::FastCopy::FileCompareViewModel> original, auto&&)
            {
				if (original.Size() == 0)
				{
					UnloadObject(DuplicateFileInfoGrid());
					UnloadObject(ContinueButton());
				}
				else
				{
					DispatcherQueue().TryEnqueue({ get_weak(), [this]
					{
						FindName(L"ContinueButton");
						FindName(L"DuplicateFileItems");
						FindName(L"DuplicateFileInfoGrid");
					} });
				}

				updateVisualStates();
            } }
        );
        Instance = this;
    }

    void CopyDialogWindow::InitializeComponent()
    {
		CopyDialogWindowT::InitializeComponent();
        CenterWindow(Window(), NormalSize);
		m_windowEffectHelper.SetTarget(*this, RootPanel());
		m_windowEffectHelper.SetListenThemeChange();
		BringToForeground(reinterpret_cast<HWND>(Hwnd()));
    }

    winrt::FastCopy::RobocopyViewModel CopyDialogWindow::ViewModel()
    {
		return m_viewModel;
    }

    void CopyDialogWindow::HyperlinkButton_Click(
        winrt::Windows::Foundation::IInspectable const&,
        winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
    {
        winrt::Windows::System::Launcher::LaunchUriAsync(pathToUri(m_viewModel.m_destination.native()));
    }

    void CopyDialogWindow::ShowGraphButton_Click(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
    {
        m_showSpeedGraph = !m_showSpeedGraph;
        updateVisualStates();
    }

    void CopyDialogWindow::updateVisualStates()
    {
        if (m_viewModel.State() == FastCopy::TaskbarState::Failed)
            return;

        //Matching Sizes[]
        constexpr wchar_t const* duplicateWindowSizeStates[]{ L"OneDuplicateWindowSize", L"TwoDuplicatesWindowSize", L"ManyDuplicatesWindowSize" };
        static_assert(std::size(duplicateWindowSizeStates) == std::size(Sizes));

        auto const duplicateCount = ViewModel().DuplicateFiles().Size();
		winrt::Microsoft::UI::Xaml::VisualStateManager::GoToState(VisualStateRoot(), duplicateCount == 0 ? L"HideDuplicateFiles" : L"ShowDuplicateFiles", false);

        //HideGraph targets SpeedGraph, which would realize its x:Load only to hide it
		auto const showGraph = m_showSpeedGraph && duplicateCount == 0;
        if (showGraph || SpeedGraph())
			winrt::Microsoft::UI::Xaml::VisualStateManager::GoToState(VisualStateRoot(), showGraph ? L"ShowGraph" : L"HideGraph", false);

		//window size states
        winrt::Microsoft::UI::Xaml::VisualStateManager::GoToState(
            VisualStateRoot(),
            duplicateCount != 0 ? duplicateWindowSizeStates[(std::min<size_t>)(duplicateCount, std::size(Sizes)) - 1] :
                showGraph ? L"GraphWindowSize" :
                L"NormalWindowSize",
            false
        );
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
}
