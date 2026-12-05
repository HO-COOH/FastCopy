#include "pch.h"
#include "ResourceHelper.h"
#include <winrt/Microsoft.Windows.ApplicationModel.Resources.h>
#include <format>

winrt::hstring GetStringResource(std::wstring_view key)
{
    static winrt::Microsoft::Windows::ApplicationModel::Resources::ResourceManager manager;
    return manager.MainResourceMap().GetValue(std::format(L"Resources/{}", key)).ValueAsString();
}
