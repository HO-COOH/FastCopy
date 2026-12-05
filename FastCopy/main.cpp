#include "pch.h"
#include "CommandLine.h"
#include "AppLaunchMode.h"
#include <string_view>
#include <shellapi.h>
#include "App.xaml.h"
#include "Console.h"
#include "COMInitializeHelper.h"

static AppLaunchMode getAppLaunchMode(std::wstring_view view)
{
	//A toast "Open" action re-launches us through the "fastcopy" protocol with an "open" authority.
	//Windows normalizes the URI (eg "fastcopy://open?x" is delivered as "fastcopy://open/?x"), so
	//match the "open" authority rather than an exact prefix, and check it before the generic copy
	//prefix (copy URIs look like fastcopy://"<dest>"|...) so we do not treat it as a copy job.
	if (view.starts_with(L"fastcopy://open"))
		return AppLaunchMode::OpenLocation;
	else if (view.starts_with(L"fastcopy://"))
		return AppLaunchMode::LaunchCopy;
	return AppLaunchMode::LaunchSettings;
}

static void handleToastActivation(std::wstring_view arguments)
{
	//arguments is the full protocol command line, eg "fastcopy://open/?E%3A%2Fdest"
	auto const queryStart = arguments.find(L'?');
	if (queryStart == std::wstring_view::npos)
		return;

	auto const path = winrt::Windows::Foundation::Uri::UnescapeComponent(
		arguments.substr(queryStart + 1) 
	);
	ShellExecuteW(
		nullptr,
		L"open",
		path.data(),
		nullptr,
		nullptr,
		SW_SHOWNORMAL
	);
}

int __stdcall wWinMain(
    _In_ HINSTANCE, 
    _In_opt_ HINSTANCE, 
    _In_ PWSTR cmd, 
    _In_ int)
{
	auto const appLaunchMode = getAppLaunchMode(cmd);
	switch (appLaunchMode)
	{
		case AppLaunchMode::LaunchSettings:
			if (winrt::FastCopy::implementation::App::HasAnotherInstance())
			{
				FastcopySettingsSingleInstanceLock::ActivateWindow();
				return 0;
			}

			[[fallthrough]];
		case AppLaunchMode::LaunchCopy:
		{
			Console::Create();
			winrt::init_apartment(winrt::apartment_type::single_threaded);
			winrt::Microsoft::UI::Xaml::Application::Start([=](auto&&)
			{
				Command command{ cmd };
				winrt::make<winrt::FastCopy::implementation::App>(appLaunchMode, command);
			});
			return 0;
		}
		case AppLaunchMode::OpenLocation:
		{
			COMInitializeHelper COMInit;
			handleToastActivation(cmd);
			return 0;
		}
	}

    return 0;
}