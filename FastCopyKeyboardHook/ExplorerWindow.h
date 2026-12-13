#pragma once

#include <Windows.h>

#include <filesystem>

[[nodiscard]] bool IsExplorerWindow(HWND window);
[[nodiscard]] std::filesystem::path GetExplorerFolder(HWND expectedForegroundWindow);
