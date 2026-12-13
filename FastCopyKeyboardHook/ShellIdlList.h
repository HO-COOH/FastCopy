#pragma once
#include <cstddef>
#include <ShlObj_core.h>

//https://learn.microsoft.com/en-us/windows/win32/shell/clipboard#cfstr_shellidlist
class ShellIdlList
{
	std::byte const* m_base;

	constexpr CIDA const* data() const
	{
		return reinterpret_cast<CIDA const*>(m_base);
	}
public:
	constexpr ShellIdlList(std::byte const* base) : m_base{ base }
	{
	}

	constexpr UINT Count() const noexcept
	{ 
		return data()->cidl;
	}

	constexpr ITEMIDLIST const& Parent() const noexcept
	{
		return *reinterpret_cast<ITEMIDLIST const*>(m_base + data()->aoffset[0]);
	}

	constexpr ITEMIDLIST const& operator[](UINT index) const noexcept
	{
		return *reinterpret_cast<ITEMIDLIST const*>(m_base + data()->aoffset[index + 1]);
	}
};

