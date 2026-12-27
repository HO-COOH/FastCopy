#include "pch.h"
#include "SettingsViewModel.h"
#if __has_include("SettingsViewModel.g.cpp")
#include "SettingsViewModel.g.cpp"
#endif
#include "Global.h"
#include "SettingsChangeListener.h"
#include "RenameUtils.h"
#include "KeyboardHookController.h"
#include <wil/result_macros.h>
#include "WindowEffectHelper.h"

namespace winrt::FastCopy::implementation
{
	bool SettingsViewModel::Notify()
	{
		return m_model.Get<bool>(Settings::Notify, true);
	}
	void SettingsViewModel::Notify(bool value)
	{
		m_model.Set(Settings::Notify, value);
	}
	bool SettingsViewModel::KeyboardIntegration()
	{
		return KeyboardHookController::IsEnabled();
	}
	winrt::fire_and_forget SettingsViewModel::KeyboardIntegration(bool value)
	{
		if (value == KeyboardIntegration())
			co_return;

		auto strongThis = get_strong();
		winrt::apartment_context uiThread;
		if (!value)
			canToggleKeyboardIntegration(false);

		try
		{
			co_await KeyboardHookController::SetEnabled(value);
		}
		catch (wil::ResultException const& e)
		{
			MessageBoxW(nullptr, winrt::to_hstring(e.what()).c_str(), L"RoboCopyEx", MB_OK | MB_ICONERROR);
		}
		catch (std::exception const& e)
		{
			MessageBoxW(nullptr, winrt::to_hstring(e.what()).c_str(), L"RoboCopyEx", MB_OK | MB_ICONERROR);
		}
		catch (...)
		{
		}

		if (!value)
		{
			co_await uiThread;
			canToggleKeyboardIntegration(true);
		}
	}
	void SettingsViewModel::canToggleKeyboardIntegration(bool value)
	{
		if (std::exchange(m_canToggleKeyboardIntegration, value) != value)
			raisePropertyChange(L"CanToggleKeyboardIntegration");
	}
	int SettingsViewModel::RenameBehavior()
	{
		return m_model.Get<int>(Settings::RenameBehavior, 1);
	}
	void SettingsViewModel::RenameBehavior(int value)
	{
		m_model.Set(Settings::RenameBehavior, value);
	}
	winrt::hstring SettingsViewModel::RenameSuffix()
	{
		auto value = m_model.Get<winrt::hstring>(Settings::RenameSuffix, L"");
		if(value != L"")
			return value;

		auto defaultValue = Utils::GetDefaultRenameSuffix();
		m_model.Set(Settings::RenameSuffix, defaultValue.data());
		return winrt::hstring{ std::move(defaultValue) };
	}
	void SettingsViewModel::RenameSuffix(winrt::hstring const& value)
	{
		Utils::IsRenameSuffixValid(value) ?
			m_model.Set(Settings::RenameSuffix, value) :
			raisePropertyChange(L"RenameSuffix");
	}
	int SettingsViewModel::MultipleWindowBehavior()
	{
		return m_model.Get<int>(Settings::MultipleWindowBehavior, 0);
	}
	void SettingsViewModel::MultipleWindowBehavior(int value)
	{
		m_model.Set(Settings::MultipleWindowBehavior, value);
	}
	int SettingsViewModel::ThemeSelection()
	{
		return m_model.Get<int>(Settings::ThemeSelection, 0);
	}
	void SettingsViewModel::ThemeSelection(int value)
	{
		m_model.Set(Settings::ThemeSelection, value);
		if (WindowEffectHelperPtr)
			WindowEffectHelperPtr->SetTheme(static_cast<winrt::Microsoft::UI::Xaml::ElementTheme>(value));
		SettingsChangeListener::GetInstance().BroadcastThemeChange();
	}
	int SettingsViewModel::BackgroundSelection()
	{
		return m_model.Get<int>(Settings::BackgroundSelection, 0);
	}
	void SettingsViewModel::BackgroundSelection(int value)
	{
		m_model.Set(Settings::BackgroundSelection, value);
		if (WindowEffectHelperPtr)
			WindowEffectHelperPtr->SetEffect(value);
		SettingsChangeListener::GetInstance().BroadcastThemeChange();
	}
	bool SettingsViewModel::DevMode()
	{
		return m_model.Get(Settings::DevMode, false);
	}
	void SettingsViewModel::DevMode(bool value)
	{
		m_model.Set(Settings::DevMode, value);
	}
	bool SettingsViewModel::ConfirmDelete()
	{
		return m_model.Get(Settings::ConfirmDelete, true);
	}
	void SettingsViewModel::ConfirmDelete(bool value)
	{
		m_model.Set(Settings::ConfirmDelete, value);
	}
	double SettingsViewModel::RenameSuffixErrorOpacity(winrt::hstring const& suffix)
	{
		return Utils::IsRenameSuffixValid(suffix) ? 0.0 : 1.0;
	}
	winrt::Microsoft::UI::Xaml::Visibility SettingsViewModel::RenameSuffixErrorVisibility(winrt::hstring const& suffix)
	{
		return Utils::IsRenameSuffixValid(suffix) ? winrt::Microsoft::UI::Xaml::Visibility::Collapsed : winrt::Microsoft::UI::Xaml::Visibility::Visible;
	}
}
