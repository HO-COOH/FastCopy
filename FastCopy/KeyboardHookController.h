#pragma once
#include <winrt/Windows.Foundation.h>

namespace KeyboardHookController
{
    [[nodiscard]] bool IsEnabled();
    winrt::Windows::Foundation::IAsyncAction SetEnabled(bool enabled);
    void Start();
}
