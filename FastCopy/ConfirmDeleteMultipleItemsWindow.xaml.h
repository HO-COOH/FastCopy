#pragma once

#include "ConfirmDeleteMultipleItemsWindow.g.h"
#include "ConfirmWindowBase.h"

namespace winrt::FastCopy::implementation
{
    struct RobocopyViewModel;

    struct ConfirmDeleteMultipleItemsWindow : ConfirmDeleteMultipleItemsWindowT<ConfirmDeleteMultipleItemsWindow>, ConfirmWindowBase<ConfirmDeleteMultipleItemsWindow>
    {
        ConfirmDeleteMultipleItemsWindow(RobocopyViewModel& viewModel);

        constexpr int ItemCount() const noexcept
        {
            return m_itemCount;
        }

        constexpr static winrt::Windows::Graphics::SizeInt32 Size{ 545, 152 };
    private:
        int m_itemCount;
    };
}
