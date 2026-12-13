#include "pch.h"
#include "CommandLine.h"
#include <filesystem>
#include <shellapi.h>
#include <wil/resource.h>
#pragma comment(lib, "Shell32.lib")

Command::Command()
{
    int argc{};
    wil::unique_hlocal_ptr<LPWSTR[]> argv{ CommandLineToArgvW(GetCommandLineW(), &argc) };
    if (!argv || argc < 2)
        return;

    m_recordFile = argv[1];
    if (argc >= 3 && argv[2][0] != L'\0')
    {
        m_destination = std::filesystem::path{ argv[2] };
    }
}
