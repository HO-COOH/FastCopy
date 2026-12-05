#pragma once
#include <filesystem>
#include <print>
#include <winrt/base.h>

template<typename Path> //Path can be std::wstring_view or std::filesystem::path
void DebugFileSize(Path&& path)
{
	std::filesystem::path const filePath{ std::forward<Path>(path) };
	std::println("{}: {}", winrt::to_string(filePath.native()), std::filesystem::file_size(filePath));
}
