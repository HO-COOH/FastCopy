#pragma once
#include "RecycleBinIcon.h"
#include <include/HwndHelper.hpp>
#include "WindowHelper.h"
#include "Settings.h"

namespace winrt
{
	namespace Windows::Foundation
	{
		struct IInspectable;
	}

	namespace Microsoft::UI::Xaml
	{
		struct RoutedEventArgs;
	}
}

template<typename Derived>
struct ConfirmWindowBase
{
	bool Result{};

	ConfirmWindowBase()
	{
		auto& self = *static_cast<Derived*>(this);
		self.InitializeComponent();
		auto const hwnd = reinterpret_cast<HWND>(self.Hwnd());
		self.RecycleBinIcon().Source(::RecycleBinIcon{ static_cast<uint32_t>(ScaleForDpi(48, GetDpiForWindow(hwnd))) });
		CenterWindow(hwnd, Derived::Size);
		BringToForegroundWhenVisible(hwnd);
		Settings{}.Set(Settings::IsFirstConfirm, false);
	}

	void YesButton_Click(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
	{
		Result = true;
		static_cast<Derived*>(this)->Close();
	}

	void NoButton_Click(winrt::Windows::Foundation::IInspectable const&, winrt::Microsoft::UI::Xaml::RoutedEventArgs const&)
	{
		Result = false;
		static_cast<Derived*>(this)->Close();
	}
};
