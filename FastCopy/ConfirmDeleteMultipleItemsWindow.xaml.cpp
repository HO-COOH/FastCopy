#include "pch.h"
#include "ConfirmDeleteMultipleItemsWindow.xaml.h"
#if __has_include("ConfirmDeleteMultipleItemsWindow.g.cpp")
#include "ConfirmDeleteMultipleItemsWindow.g.cpp"
#endif
#include "RobocopyViewModel.h"

namespace winrt::FastCopy::implementation
{
    ConfirmDeleteMultipleItemsWindow::ConfirmDeleteMultipleItemsWindow(RobocopyViewModel& viewModel) :
        m_itemCount{ static_cast<int>(viewModel.m_recordFile.GetItemCount()) }
    {
    }
}
