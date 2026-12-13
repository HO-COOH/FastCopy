#pragma once

#include <string_view>

// Spawns sibling FastCopy.exe directly via CreateProcessW with the given record file
// and optional destination folder. Shared by both the shell extension and keyboard hook.
[[nodiscard]] bool LaunchFastCopy(std::wstring_view destination, std::wstring_view recordFile);
