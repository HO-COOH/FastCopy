#pragma once
#include <filesystem>
#include <string>
#include <string_view>
#include <boost/container/small_vector.hpp>
class Command
{
	boost::container::small_vector<std::wstring, 3> m_args;
	constexpr static std::wstring_view protocol = L"fastcopy://";
public:
	Command(PWSTR cmd);

	std::filesystem::path GetDestination() const;
	std::wstring RecordFile();
};
