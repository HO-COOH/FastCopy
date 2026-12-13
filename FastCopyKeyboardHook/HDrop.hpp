#pragma once
#include <cstddef>
#include <ShlObj_core.h>

class HDrop
{
	std::byte const* m_base;
	SIZE_T m_size;

	constexpr DROPFILES const& data() const noexcept
	{
		return *reinterpret_cast<DROPFILES const*>(m_base);
	}
public:
	constexpr HDrop(std::byte const* base, SIZE_T size) : m_base{ base }, m_size{ size }
	{
	}

	constexpr bool IsValid() const noexcept
	{
		if (m_size < sizeof(DROPFILES))
			return false;

		auto& header = data();
		return header.fWide &&
			header.pFiles >= sizeof(DROPFILES) &&
			header.pFiles < m_size &&
			header.pFiles % sizeof(wchar_t) == 0;
	}

	constexpr wchar_t const* Begin() const noexcept
	{
		return reinterpret_cast<wchar_t const*>(m_base + data().pFiles);
	}

	constexpr wchar_t const* End() const noexcept
	{
		return &Begin()[(m_size - data().pFiles) / sizeof(wchar_t)];
	}
};
