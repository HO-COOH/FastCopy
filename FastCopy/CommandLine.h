#pragma once
#include <filesystem>
#include <string>

struct Command
{
	std::filesystem::path m_destination;
	std::wstring m_recordFile;

	Command();
};
