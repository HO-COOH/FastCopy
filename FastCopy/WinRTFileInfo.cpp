#include "pch.h"
#include "WinRTFileInfo.h"
#include "LongPath.h"

WinRTFileInfo::WinRTFileInfo(std::wstring_view path) noexcept
{
	auto const extendedPath = LongPath::ToExtended(path);
	if (!GetFileAttributesExW(extendedPath.c_str(), GetFileExInfoStandard, &m_data))
		m_data = {};
}

winrt::Windows::Foundation::DateTime WinRTFileInfo::CreateTime() const noexcept
{
	return winrt::clock::from_FILETIME(m_data.ftCreationTime);
}

winrt::Windows::Foundation::DateTime WinRTFileInfo::LastAccessTime() const noexcept
{
	return winrt::clock::from_FILETIME(m_data.ftLastAccessTime);
}

winrt::Windows::Foundation::DateTime WinRTFileInfo::LastWriteTime() const noexcept
{
	return winrt::clock::from_FILETIME(m_data.ftLastWriteTime);
}
