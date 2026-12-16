#pragma once
#include <filesystem>
#include <span>
#include <string>
#include <string_view>

class RobocopyJobFile
{
	std::filesystem::path m_path;
public:
	RobocopyJobFile() = default;
	explicit RobocopyJobFile(std::span<std::wstring const> includeFiles);
	~RobocopyJobFile();

	RobocopyJobFile(RobocopyJobFile const&) = delete;
	RobocopyJobFile(RobocopyJobFile&&) noexcept = default;
	RobocopyJobFile& operator=(RobocopyJobFile const&) = delete;
	RobocopyJobFile& operator=(RobocopyJobFile&& other) noexcept;

	void RemoveFile() noexcept;

	[[nodiscard]] std::wstring_view PathView() const noexcept;

	[[nodiscard]] static constexpr bool IsValidNameInJobFile(std::wstring_view fileName) noexcept
	{
		if (fileName.empty())
			return false;

		// robocopy's .rcj line parser trims leading/trailing spaces and treats leading '-' as a switch
		auto const initial = fileName.front();
		return initial != L'-' && initial != L' ' && fileName.back() != L' ';
	}
};
