#include "pch.h"
#include "ExtendedFileInfo.h"
#if __has_include("ExtendedFileInfo.g.cpp")
#include "ExtendedFileInfo.g.cpp"
#endif

namespace winrt::FastCopy::implementation
{
	ExtendedFileInfo::ExtendedFileInfo(winrt::hstring name, winrt::hstring value)
		: m_name{ std::move(name) }
		, m_value{ std::move(value) }
	{
	}

	winrt::hstring ExtendedFileInfo::Name()
	{
		return m_name;
	}

	winrt::hstring ExtendedFileInfo::Value()
	{
		return m_value;
	}
}
