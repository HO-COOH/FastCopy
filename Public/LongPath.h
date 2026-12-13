#pragma once

#include <Windows.h>
#include <PathCch.h>
#include <wil/resource.h>
#include <algorithm>
#include <concepts>
#include <filesystem>
#include <string>
#include <string_view>
#include <type_traits>

#pragma comment(lib, "Pathcch.lib")

namespace LongPath
{
    template <typename T>
    concept PathInput =
        std::convertible_to<T const&, std::wstring_view> ||
        std::same_as<std::remove_cvref_t<T>, std::filesystem::path>;

    namespace Detail
    {
        [[nodiscard]] constexpr wchar_t toUpperAscii(wchar_t c) noexcept
        {
            return (c >= L'a' && c <= L'z') ? static_cast<wchar_t>(c - L'a' + L'A') : c;
        }

        [[nodiscard]] constexpr bool isAsciiDriveLetter(wchar_t c) noexcept
        {
            return (c >= L'A' && c <= L'Z') || (c >= L'a' && c <= L'z');
        }

        [[nodiscard]] constexpr bool startsWithIgnoreCase(std::wstring_view value, std::wstring_view prefix) noexcept
        {
            return value.size() >= prefix.size() &&
                std::ranges::equal(prefix, value.substr(0, prefix.size()), [](wchar_t a, wchar_t b)
                {
                    return toUpperAscii(a) == toUpperAscii(b);
                });
        }

        [[nodiscard]] constexpr bool isAbsoluteWin32Path(std::wstring_view backslashPath) noexcept
        {
            if (backslashPath.starts_with(LR"(\\)"))
            {
                return true;
            }
            return backslashPath.size() >= 3 &&
                isAsciiDriveLetter(backslashPath[0]) &&
                backslashPath[1] == L':' &&
                backslashPath[2] == L'\\';
        }

        template <PathInput Input>
        [[nodiscard]] constexpr std::wstring_view asStringView(Input const& input) noexcept
        {
            if constexpr (std::same_as<std::remove_cvref_t<Input>, std::filesystem::path>)
            {
                return input.native();
            }
            else
            {
                return std::wstring_view{ input };
            }
        }

        template <typename Result>
        [[nodiscard]] inline Result toResult(std::wstring&& value)
        {
            if constexpr (std::same_as<Result, std::wstring>)
            {
                return std::move(value);
            }
            else if constexpr (std::same_as<Result, std::filesystem::path>)
            {
                return std::filesystem::path{ std::move(value) };
            }
#ifdef WINRT_BASE_H
            else if constexpr (std::same_as<Result, winrt::hstring>)
            {
                return winrt::hstring{ value };
            }
#endif
            else
            {
                static_assert(false, "Unsupported Result type for LongPath conversion");
            }
        }
    }

    constexpr inline std::wstring_view uncPrefix = LR"(\\?\UNC\)";
	constexpr inline std::wstring_view extendedPrefix = LR"(\\?\)";

    /**
     * @brief Strips a leading extended-length prefix (`\\?\` or `\\?\UNC\`) in place without Win32 canonicalization.
     * @example
     *   "\\?\D:\Folder\file.txt"        -> "D:\Folder\file.txt"
     *   "\\?\UNC\Server\Share\file.txt" -> "\\Server\Share\file.txt"
     *   "D:\Folder\file.txt"            -> "D:\Folder\file.txt"
     */
    inline void ToUnextendedInplace(std::wstring& path)
    {
        if (Detail::startsWithIgnoreCase(path, uncPrefix))
        {
            path.erase(2, std::wstring_view{LR"(?\UNC\)"}.size());
            return;
        }

        if (path.starts_with(extendedPrefix) && path.size() >= 6 && path[5] == L':')
            path.erase(0, extendedPrefix.size());
    }

    /**
     * @brief Returns a copy of `path` with any leading extended-length prefix (`\\?\` or `\\?\UNC\`) stripped, without Win32 canonicalization.
     * @tparam Result Output type: `std::wstring` (default), `std::filesystem::path`, or `winrt::hstring`.
     * @example
     *   "\\?\D:\Folder\file.txt"        -> "D:\Folder\file.txt"
     *   "\\?\UNC\Server\Share\file.txt" -> "\\Server\Share\file.txt"
     *   "D:\Folder\file.txt"            -> "D:\Folder\file.txt"
     */
    template <typename Result = std::wstring, PathInput Input>
    [[nodiscard]] inline Result ToUnextended(Input const& path)
    {
        auto view = Detail::asStringView(path);
        if (Detail::startsWithIgnoreCase(view, uncPrefix))
        {
            auto const tail = view.substr(uncPrefix.size());
#ifdef WINRT_BASE_H
            if constexpr (std::same_as<Result, winrt::hstring>)
            {
                winrt::impl::hstring_builder builder{ static_cast<winrt::hstring::size_type>(2 + tail.size()) };
                auto* out = builder.data();
                out[0] = L'\\';
                out[1] = L'\\';
                std::ranges::copy(tail, out + 2);
                return builder.to_hstring();
            }
            else
#endif
            {
                std::wstring unc;
                unc.reserve(2 + tail.size());
                unc.append(LR"(\\)");
                unc.append(tail);
                return Detail::toResult<Result>(std::move(unc));
            }
        }

        if (view.starts_with(extendedPrefix) && view.size() >= 6 && view[5] == L':')
        {
            view.remove_prefix(extendedPrefix.size());
        }

        if constexpr (std::same_as<Result, std::wstring>)
        {
            return std::wstring{ view };
        }
        else if constexpr (std::same_as<Result, std::filesystem::path>)
        {
            return std::filesystem::path{ view };
        }
#ifdef WINRT_BASE_H
        else if constexpr (std::same_as<Result, winrt::hstring>)
        {
            return winrt::hstring{ view };
        }
#endif
        else
        {
            static_assert(false, "Unsupported Result type for LongPath::ToUnextended");
        }
    }

    /**
     * @brief Canonicalizes `path` in place into an extended-length Win32 path (`\\?\D:\...` or `\\?\UNC\...`),
     *        resolving relative paths and `.` / `..` segments for Win32 file APIs and `std::filesystem`.
     * @example
     *   "D:\Folder\Sub\..\file.txt"       -> "\\?\D:\Folder\file.txt"
     *   "\\Server\Share\Folder\file.txt"  -> "\\?\UNC\Server\Share\Folder\file.txt"
     */
    inline void ToExtendedInplace(std::wstring& path)
    {
        if (!Detail::isAbsoluteWin32Path(path))
        {
            if (DWORD const needed = GetFullPathNameW(path.c_str(), 0, nullptr, nullptr); needed > 0)
            {
                std::wstring full(needed - 1, L'\0');
                if (DWORD const written = GetFullPathNameW(path.c_str(), needed, full.data(), nullptr);
                    written > 0 && written < needed)
                {
                    full.resize(written);
                    path = std::move(full);
                }
            }
        }

        wil::unique_hlocal_string canonical;
        if (SUCCEEDED(PathAllocCanonicalize(
                path.c_str(),
                PATHCCH_ENSURE_IS_EXTENDED_LENGTH_PATH,
                wil::out_param(canonical))) && canonical)
        {
            path.assign(canonical.get());
        }
    }

    /**
     * @brief Returns a canonicalized extended-length path (`\\?\D:\...` or `\\?\UNC\...`),
     *        resolving relative paths and `.` / `..` segments for Win32 file APIs and `std::filesystem`.
     * @tparam Result Output type: `std::wstring` (default), `std::filesystem::path`, or `winrt::hstring`.
     * @example
     *   "D:\Folder\Sub\..\file.txt"       -> "\\?\D:\Folder\file.txt"
     *   "\\Server\Share\Folder\file.txt"  -> "\\?\UNC\Server\Share\Folder\file.txt"
     */
    template <typename Result = std::wstring, PathInput Input>
    [[nodiscard]] inline Result ToExtended(Input const& path)
    {
        std::wstring result{ Detail::asStringView(path) };
        ToExtendedInplace(result);
        return Detail::toResult<Result>(std::move(result));
    }

    /**
     * @brief Expands any 8.3 short name components (`~`) in `path` to their full long names in place
     *        (stripping any `\\?\` prefix).
     * @example
     *   "C:\PROGRA~1\WI3CF2~1\MpCmdRun.exe" -> "C:\Program Files\Windows Defender\MpCmdRun.exe"
     *   "\\?\D:\Folder\file.txt"            -> "D:\Folder\file.txt"
     */
    inline void ToLongNameInplace(std::wstring& path)
    {
        if (path.find(L'~') == std::wstring::npos)
        {
            ToUnextendedInplace(path);
            return;
        }

        ToExtendedInplace(path);
        auto const needed = GetLongPathNameW(path.c_str(), nullptr, 0);
        if (needed > 0)
        {
            std::wstring expanded(needed, L'\0');
            auto const written = GetLongPathNameW(path.c_str(), expanded.data(), needed);
            if (written > 0 && written < needed)
            {
                expanded.resize(written);
                path = std::move(expanded);
            }
        }
        ToUnextendedInplace(path);
    }

    /**
     * @brief Returns a standard Win32 path (without `\\?\`) with any 8.3 short name components (`~`)
     *        expanded to their full long names.
     * @tparam Result Output type: `std::wstring` (default), `std::filesystem::path`, or `winrt::hstring`.
     * @example
     *   "C:\PROGRA~1\WI3CF2~1\MpCmdRun.exe" -> "C:\Program Files\Windows Defender\MpCmdRun.exe"
     *   "\\?\D:\Folder\file.txt"            -> "D:\Folder\file.txt"
     */
    template <typename Result = std::wstring, PathInput Input>
    [[nodiscard]] inline Result ToLongName(Input const& path)
    {
        std::wstring result{ Detail::asStringView(path) };
        ToLongNameInplace(result);
        return Detail::toResult<Result>(std::move(result));
    }
}
