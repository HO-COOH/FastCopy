#include "pch.h"
#include "Console.h"
#include <cstdio>
#include <optional>
#include "Settings.h"

Console::Console()
{
	winrt::check_bool(AllocConsole());
    SetConsoleCP(65001);
    SetConsoleOutputCP(65001);

    // Use "w+" (GENERIC_READ | GENERIC_WRITE) so GetConsoleMode succeeds inside C++23 <print>
    // and activates its direct WriteConsoleW Unicode path.
    FILE* fDummy;
    freopen_s(&fDummy, "CONOUT$", "w+", stdout);
    freopen_s(&fDummy, "CONOUT$", "w+", stderr);
    freopen_s(&fDummy, "CONIN$", "r", stdin);

    HANDLE hConOut = CreateFile(L"CONOUT$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    HANDLE hConIn = CreateFile(L"CONIN$", GENERIC_READ | GENERIC_WRITE, FILE_SHARE_READ | FILE_SHARE_WRITE, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    SetStdHandle(STD_OUTPUT_HANDLE, hConOut);
    SetStdHandle(STD_ERROR_HANDLE, hConOut);
    SetStdHandle(STD_INPUT_HANDLE, hConIn);
}

Console::~Console()
{
	FreeConsole();
}

static std::optional<Console> s_console;

void Console::Create()
{
    if (Settings{}.Get(Settings::DevMode, false))
        s_console.emplace();
}

void Console::Destroy()
{
	s_console.reset();
}
