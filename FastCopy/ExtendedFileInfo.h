#pragma once

#include "ExtendedFileInfo.g.h"

namespace winrt::FastCopy::implementation
{
    struct ExtendedFileInfo : ExtendedFileInfoT<ExtendedFileInfo>
    {
        ExtendedFileInfo(winrt::hstring name, winrt::hstring value);

        winrt::hstring Name();
        winrt::hstring Value();

	private:
		winrt::hstring m_name;
		winrt::hstring m_value;
    };
}
