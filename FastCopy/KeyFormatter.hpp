#pragma once
#include <format>
#include <winrt/Windows.System.h>
#include <string_view>

template<>
struct std::formatter<winrt::Windows::System::VirtualKeyModifiers, wchar_t> : std::formatter<std::wstring_view, wchar_t>
{
	constexpr static auto modifierToText(winrt::Windows::System::VirtualKeyModifiers modifier)
	{
		switch (modifier)
		{
			case winrt::Windows::System::VirtualKeyModifiers::Control: return L"Ctrl";
			case winrt::Windows::System::VirtualKeyModifiers::Menu: return L"Alt";
			case winrt::Windows::System::VirtualKeyModifiers::Shift: return L"Shift";
			case winrt::Windows::System::VirtualKeyModifiers::Windows: return L"Win";
			default: return L"";
		}
	}

	auto format(winrt::Windows::System::VirtualKeyModifiers const& modifier, auto& ctx) const
	{
		return std::formatter<std::wstring_view, wchar_t>::format(modifierToText(modifier), ctx);
	}
};

template<>
struct std::formatter<winrt::Windows::System::VirtualKey, wchar_t> : std::formatter<std::wstring_view, wchar_t>
{
	constexpr static auto virtualKeyToText(winrt::Windows::System::VirtualKey key)
	{
		switch (key)
		{
			case winrt::Windows::System::VirtualKey::A: return L"A";
			case winrt::Windows::System::VirtualKey::B: return L"B";
			case winrt::Windows::System::VirtualKey::C: return L"C";
			case winrt::Windows::System::VirtualKey::D: return L"D";
			case winrt::Windows::System::VirtualKey::E: return L"E";
			case winrt::Windows::System::VirtualKey::F: return L"F";
			case winrt::Windows::System::VirtualKey::G: return L"G";
			case winrt::Windows::System::VirtualKey::H: return L"H";
			case winrt::Windows::System::VirtualKey::I: return L"I";
			case winrt::Windows::System::VirtualKey::J: return L"J";
			case winrt::Windows::System::VirtualKey::K: return L"K";
			case winrt::Windows::System::VirtualKey::L: return L"L";
			case winrt::Windows::System::VirtualKey::M: return L"M";
			case winrt::Windows::System::VirtualKey::N: return L"N";
			case winrt::Windows::System::VirtualKey::O: return L"O";
			case winrt::Windows::System::VirtualKey::P: return L"P";
			case winrt::Windows::System::VirtualKey::Q: return L"Q";
			case winrt::Windows::System::VirtualKey::R: return L"R";
			case winrt::Windows::System::VirtualKey::S: return L"S";
			case winrt::Windows::System::VirtualKey::T: return L"T";
			case winrt::Windows::System::VirtualKey::U: return L"U";
			case winrt::Windows::System::VirtualKey::V: return L"V";
			case winrt::Windows::System::VirtualKey::W: return L"W";
			case winrt::Windows::System::VirtualKey::X: return L"X";
			case winrt::Windows::System::VirtualKey::Y: return L"Y";
			case winrt::Windows::System::VirtualKey::Z: return L"Z";
			case winrt::Windows::System::VirtualKey::NumberPad0: return L"0";
			case winrt::Windows::System::VirtualKey::NumberPad1: return L"1";
			case winrt::Windows::System::VirtualKey::NumberPad2: return L"2";
			case winrt::Windows::System::VirtualKey::NumberPad3: return L"3";
			case winrt::Windows::System::VirtualKey::NumberPad4: return L"4";
			case winrt::Windows::System::VirtualKey::NumberPad5: return L"5";
			case winrt::Windows::System::VirtualKey::NumberPad6: return L"6";
			case winrt::Windows::System::VirtualKey::NumberPad7: return L"7";
			case winrt::Windows::System::VirtualKey::NumberPad8: return L"8";
			case winrt::Windows::System::VirtualKey::NumberPad9: return L"9";
			case winrt::Windows::System::VirtualKey::F1:
			case winrt::Windows::System::VirtualKey::F2:
			case winrt::Windows::System::VirtualKey::F3:
			case winrt::Windows::System::VirtualKey::F4:
			case winrt::Windows::System::VirtualKey::F5:
			case winrt::Windows::System::VirtualKey::F6:
			case winrt::Windows::System::VirtualKey::F7:
			case winrt::Windows::System::VirtualKey::F8:
			case winrt::Windows::System::VirtualKey::F9:
			case winrt::Windows::System::VirtualKey::F10:
			case winrt::Windows::System::VirtualKey::F11:
			case winrt::Windows::System::VirtualKey::F12:
			case winrt::Windows::System::VirtualKey::F13:
			case winrt::Windows::System::VirtualKey::F14:
			case winrt::Windows::System::VirtualKey::F15:
			case winrt::Windows::System::VirtualKey::F16:
			case winrt::Windows::System::VirtualKey::F17:
			case winrt::Windows::System::VirtualKey::F18:
			case winrt::Windows::System::VirtualKey::F19:
			case winrt::Windows::System::VirtualKey::F20:
			case winrt::Windows::System::VirtualKey::F21:
			case winrt::Windows::System::VirtualKey::F22:
			case winrt::Windows::System::VirtualKey::F23:
			case winrt::Windows::System::VirtualKey::F24:
			default:
				assert(false);
				return L"";
		}
	}

	auto format(winrt::Windows::System::VirtualKey const& key, auto& ctx) const
	{
		return std::formatter<std::wstring_view, wchar_t>::format(virtualKeyToText(key), ctx);
	}
};
