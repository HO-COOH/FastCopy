#include "pch.h"
#include "CommandLine.h"
#include <ranges>
#include <ShlObj_core.h>
#include <filesystem>
#include <shellapi.h>
#pragma comment(lib, "Shell32.lib")


Command::Command(PWSTR cmd)
{
    int argc{};
    auto argv = CommandLineToArgvW(cmd, &argc);
    if (std::wstring_view{ cmd }.starts_with(protocol))
    {
        m_args.push_back(std::wstring{ cmd });
        return;
    }

    std::copy(argv, argv + argc, std::back_inserter(m_args));
    if (m_args.size() > 1 && m_args[1].back() == L'/')
    {
        m_args[1] = m_args[1].substr(0, m_args[1].find_last_not_of(L"/\\\"") + 1);
    }
}

std::filesystem::path Command::GetDestination() const
{
    std::wstring_view destination{ m_args[0] };
    destination = destination.substr(protocol.size(), destination.find(L'|') - protocol.size());
    bool const isQuoted = destination.starts_with(L'"');
    assert(isQuoted && destination.ends_with(L'"'));
    if (isQuoted)
        destination = destination.substr(1, destination.size() - 2);
    std::filesystem::path path{ destination };
    path.make_preferred();
    return path;
}

std::wstring Command::RecordFile()
{
    auto result = m_args[0].substr(m_args[0].find(L"|") + 2);
    for (int i = 1; i < m_args.size(); ++i)
    {
        result += L" ";
        result += m_args[i];
    }
    return result.substr(0, result.find_last_not_of(L"/\\ \"") + 1);

}
