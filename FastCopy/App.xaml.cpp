// Copyright (c) Microsoft Corporation. All rights reserved.
// Licensed under the MIT License. See LICENSE in the project root for license information.

#include "pch.h"

#include "App.xaml.h"
#include "CopyDialogWindow.xaml.h"
#include "SettingsWindow.xaml.h"
#include "WelcomeWindow.xaml.h"
#include "ConfirmDeleteFileWindow.xaml.h"
#include "ConfirmDeleteFolderWindow.xaml.h"
#include "ConfirmDeleteMultipleItemsWindow.xaml.h"
#include "CommandLine.h"
#include "DebugLogger.h"
#include <filesystem>
#include "RobocopyViewModel.h"
#include "SettingsViewModel.h"
#include "KeyboardHookController.h"
#include "LongPath.h"
#include "WindowHelper.h"
#include <winrt/Microsoft.UI.Xaml.Settings.h>

namespace winrt::FastCopy::implementation
{
    template<typename ImplementationType>
    winrt::Windows::Foundation::IAsyncOperation<bool> ShowConfirmWindowAsync(ImplementationType* impl)
    {
        winrt::handle completionEvent{ CreateEvent(nullptr, TRUE, FALSE, nullptr) };

        impl->Closed([event = completionEvent.get()](auto&&, auto&&) { SetEvent(event); });
        impl->Activate();

        co_await winrt::resume_on_signal(completionEvent.get());
        co_return impl->Result;
    }
    App::App(AppLaunchMode mode) : m_launchMode{ mode }
    {
        InitializeComponent();


#if defined _DEBUG && !defined DISABLE_XAML_GENERATED_BREAK_ON_UNHANDLED_EXCEPTION
        UnhandledException([this](winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::UnhandledExceptionEventArgs const& e)
            {
                if (IsDebuggerPresent())
                {
                    auto errorMessage = e.Message();
                    __debugbreak();
                }
            });
#endif
    }

    App::~App() = default;

    void App::OnLaunched(winrt::Microsoft::UI::Xaml::LaunchActivatedEventArgs const&)
    {
        try
        {
            KeyboardHookController::Start();
            m_settingsViewModel = winrt::make_self<SettingsViewModel>();
            m_windowEffectHelper.emplace(*m_settingsViewModel);
            m_launchMode == AppLaunchMode::LaunchSettings ? launchSettings() : normalLaunch();
        }
        catch (winrt::hresult_error const& e)
        {
            MessageBox(
                nullptr,
                e.message().data(),
                L"RoboCopyEx Error",
                MB_ICONEXCLAMATION
            );
        }
        catch (std::exception const& e)
        {
            MessageBoxA(
                nullptr,
                e.what(),
                "RoboCopyEx Error",
                MB_ICONEXCLAMATION
            );
        }
        catch (...)
        {
        }
    }

    void App::launchSettings()
    {
        m_settingsLock.emplace();
        Settings settings;
        if (settings.Get(Settings::IsFirstLaunch, true))
        {
            winrt::make_self<WelcomeWindow>(*m_windowEffectHelper, *m_settingsViewModel)->Activate();
            settings.Set(Settings::IsFirstLaunch, false);
        }
        else
        {
            winrt::make_self<SettingsWindow>(*m_windowEffectHelper, *m_settingsViewModel)->Activate();
        }
    }

    bool App::HasAnotherInstance()
    {
        FastcopySettingsSingleInstanceLock lock{ false };
        return !lock || !lock.acquire(nullptr, 0);
    }

    void App::ApplyXamlOptionalChanges()
    {
        winrt::Microsoft::UI::Xaml::Settings::XamlOptionalChanges::EnableChange(winrt::Microsoft::UI::Xaml::Settings::XamlChangeId::DefaultStyleOptimizations);
        winrt::Microsoft::UI::Xaml::Settings::XamlOptionalChanges::EnableChange(winrt::Microsoft::UI::Xaml::Settings::XamlChangeId::DeferContextFlyoutInit);
        winrt::Microsoft::UI::Xaml::Settings::XamlOptionalChanges::EnableChange(winrt::Microsoft::UI::Xaml::Settings::XamlChangeId::IconNoGridOptimization);
        winrt::Microsoft::UI::Xaml::Settings::XamlOptionalChanges::EnableChange(winrt::Microsoft::UI::Xaml::Settings::XamlChangeId::OptimizeApplyStyles);
    }

    void App::normalLaunch()
    {
        Command command;
        //destination could be empty if delete is invoked
        m_robocopyViewModel = winrt::make_self<RobocopyViewModel>(winrt::hstring{ command.m_recordFile }, std::move(command.m_destination));
#ifndef _DEBUG
        if (command.m_recordFile.empty())
            return;
#endif


        Settings settings;
        bool const shouldConfirm = settings.Get(Settings::ConfirmDelete, true) || settings.Get(Settings::IsFirstConfirm, true);
        if (m_robocopyViewModel->m_recordFile.GetOperation() == CopyOperation::Delete && shouldConfirm)
        {
            showConfirmDeleteWindowIfNeeded();
            return;
        }

        LOGI(L"App started, record file: {}", command.m_recordFile);

		winrt::make_self<CopyDialogWindow>(*m_windowEffectHelper, *m_robocopyViewModel)->Activate();
        m_robocopyViewModel->Start();
    }

    winrt::fire_and_forget App::showConfirmDeleteWindowIfNeeded()
    {
        auto& taskFile = m_robocopyViewModel->m_recordFile;
        auto const itemCount = taskFile.GetItemCount();
        
        if (itemCount == 0)
            co_return;

        if (itemCount > 1)
        {
            if (!co_await ShowConfirmWindowAsync(winrt::make_self<ConfirmDeleteMultipleItemsWindow>(*m_robocopyViewModel).get()))
                co_return;
        }
        else if (std::error_code ec; std::filesystem::is_directory(LongPath::ToExtended<std::filesystem::path>(taskFile.GetItemPath(0)), ec))
        {
            if (!co_await ShowConfirmWindowAsync(winrt::make_self<ConfirmDeleteFolderWindow>(*m_robocopyViewModel).get()))
                co_return;
        }
        else
        {
            if (!co_await ShowConfirmWindowAsync(winrt::make_self<ConfirmDeleteFileWindow>(*m_robocopyViewModel).get()))
                co_return;
        }

        LOGI(L"App started (after delete confirmation), record file: {}", taskFile.GetPath());
        
        winrt::make_self<CopyDialogWindow>(*m_windowEffectHelper, *m_robocopyViewModel)->Activate();
        m_robocopyViewModel->Start();
    }
}
