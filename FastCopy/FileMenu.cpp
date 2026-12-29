#include "pch.h"
#include "FileMenu.h"
#if __has_include("FileMenu.g.cpp")
#include "FileMenu.g.cpp"
#endif
#include "FileInfoViewModel.h"
#include <boost/algorithm/string.hpp>
#include <ShlGuid.h>
#include <ShlObj_core.h>
#include <wil/resource.h>
#include "ImageUtils.h"
#include "CopyDialogWindow.xaml.h"
#include "PathUtils.h"
#include <PackageConfig.h>

static winrt::Microsoft::UI::Xaml::Input::KeyboardAccelerator getKeyboardAccelerator(std::wstring& menuText)
{
	auto const index = menuText.rfind(L"&");
	if (index == std::wstring::npos)
		return nullptr;

	//auto const endIndex = menuText.find(L')', index + 1);
	if (/*endIndex == std::wstring::npos*/menuText[index + 2] != L')')
	{
		boost::replace_all(menuText, L"&", L"");
		return nullptr;
	}

	auto keyboardAcceleratorText = menuText.substr(index + 1, 1);
	assert(keyboardAcceleratorText.size() == 1);
	winrt::Microsoft::UI::Xaml::Input::KeyboardAccelerator result;
	result.Key(static_cast<winrt::Windows::System::VirtualKey>(keyboardAcceleratorText[0]));
	boost::replace_all(menuText, L"&", L"");
	menuText.erase(menuText.end() - 3, menuText.end());
	return result;
}


namespace winrt::FastCopy::implementation
{
	FileMenu::FileMenu()
	{
		Opening([this](auto&&...) { populate();});
	}

	winrt::FastCopy::FileInfoViewModel FileMenu::File()
	{
		return *m_fileInfoImpl;
	}

	void FileMenu::File(winrt::FastCopy::FileInfoViewModel const& value)
	{
		if (std::exchange(m_fileInfoImpl, value ? winrt::get_self<FileInfoViewModel>(value) : nullptr))
		{
			//m_fileInfoImpl was not null before, clean up items
			m_menu = nullptr;
			Items().Clear();
		}
	}

	void FileMenu::populate()
	{
		if (!m_fileInfoImpl)
			return;

		auto flyoutItems = Items();
		if (flyoutItems.Size() != 0)
			return;

		try
		{
			auto item = CreateItemFromParsingName(m_fileInfoImpl->Path().data());
			winrt::com_ptr<IShellItem> folderItem;
			winrt::check_hresult(item->GetParent(folderItem.put()));

			winrt::com_ptr<IShellFolder> folder;
			winrt::check_hresult(folderItem->BindToHandler(nullptr, BHID_SFObject, IID_PPV_ARGS(folder.put())));

			wil::unique_cotaskmem_ptr<ITEMIDLIST> child;
			winrt::check_hresult(SHGetIDListFromObject(item.get(), wil::out_param(child)));
			PCUITEMID_CHILD last = ILFindLastID(child.get());

			winrt::check_hresult(folder->GetUIObjectOf(nullptr, 1, &last, IID_IContextMenu, nullptr, m_menu.put_void()));

			wil::unique_hmenu hMenu{ CreatePopupMenu() };
			winrt::check_hresult(m_menu->QueryContextMenu(hMenu.get(), 0, 1, 0x7fff, CMF_NORMAL));
			flyoutItems.ReplaceAll(menuFlyoutFromHMenu(hMenu.get()));
		}
		catch (...)
		{
			m_menu = nullptr;
		}
	}

	winrt::Microsoft::UI::Xaml::Controls::MenuFlyoutItem FileMenu::makeMenuFlyout(MENUITEMINFO const& menuItemInfo)
	{
		std::wstring buf{ menuItemInfo.dwTypeData };
		
		winrt::Microsoft::UI::Xaml::Controls::MenuFlyoutItem item;
		if (auto keyboardAccelerator = getKeyboardAccelerator(buf))
			item.KeyboardAccelerators().Append(keyboardAccelerator);

		item.Text(std::move(buf)); //dwTypeData has additional '&' that needs to be removed, see Files ShellContextMenuHelper.cs LoadMenuFlyoutItem() function


		item.Click([this, menuId = menuItemInfo.wID - 1](auto self, ...) {
			CMINVOKECOMMANDINFOEX invokeInfo
			{
				.cbSize = sizeof(invokeInfo),
				.lpVerb = reinterpret_cast<decltype(invokeInfo.lpVerb)>(MAKEINTRESOURCEW(menuId)),
				.nShow = SW_SHOWNORMAL,
			};
			m_menu->InvokeCommand(reinterpret_cast<CMINVOKECOMMANDINFO*>(&invokeInfo));
		});

		if (auto source = GetIconFromWin32Menu(menuItemInfo.hbmpItem))
		{
			winrt::Microsoft::UI::Xaml::Controls::ImageIcon icon;
			icon.Source(source);
			item.Icon(icon);
		}
		return item;
	}

	std::vector<winrt::Microsoft::UI::Xaml::Controls::MenuFlyoutItemBase> FileMenu::menuFlyoutFromHMenu(HMENU menu)
	{
		auto const itemCount = GetMenuItemCount(menu);
		std::vector<winrt::Microsoft::UI::Xaml::Controls::MenuFlyoutItemBase> items;
		items.reserve(itemCount);

		MENUITEMINFO menuItemInfo
		{
			.cbSize = sizeof(menuItemInfo),
			.fMask = MIIM_BITMAP | MIIM_FTYPE | MIIM_STRING | MIIM_ID | MIIM_SUBMENU
		};

		bool hasSubItem = false;

		for (int i = 0; i < itemCount; ++i)
		{
			TCHAR buffer[500]{};
			menuItemInfo.dwTypeData = buffer;
			menuItemInfo.cch = std::size(buffer);
			GetMenuItemInfo(
				menu,	//hmenu
				i,				//item
				true,			//by position
				&menuItemInfo	//menuItemInfo
			);

			if (menuItemInfo.fType & MFT_SEPARATOR)
			{
				items.push_back(winrt::Microsoft::UI::Xaml::Controls::MenuFlyoutSeparator{});
				continue;
			}

			//Our own shell extension's root entry, its title is FastCopyRootCommand::GetTitle()
			if (std::wstring_view itemName{ buffer }; itemName.empty() || itemName == PackageConfig::PackageName)
				continue;

			if (menuItemInfo.hSubMenu)
			{
				hasSubItem = true;
				winrt::Microsoft::UI::Xaml::Controls::MenuFlyoutSubItem subItem;
				std::wstring subItemText{ buffer };
				if (auto keyboardAccelerator = getKeyboardAccelerator(subItemText))
					subItem.KeyboardAccelerators().Append(keyboardAccelerator);
				subItem.Text(std::move(subItemText));
				subItem.Items().ReplaceAll(menuFlyoutFromHMenu(menuItemInfo.hSubMenu));
				items.push_back(subItem);
				continue;
			}
			items.push_back(makeMenuFlyout(menuItemInfo));
		}

		//set style
		for (auto& flyoutItem : items)
		{
			if (auto normalItem = flyoutItem.try_as<winrt::Microsoft::UI::Xaml::Controls::MenuFlyoutItem>(); normalItem && normalItem.KeyboardAccelerators().Size() != 0)
				normalItem.Style(hasSubItem ? CopyDialogWindow::Instance->MyMenuFlyoutItemHasSubItemStyle() : CopyDialogWindow::Instance->MyMenuFlyoutItemNoSubItemStyle());
			else if (auto subItem = flyoutItem.try_as<winrt::Microsoft::UI::Xaml::Controls::MenuFlyoutSubItem>(); subItem && hasSubItem && subItem.KeyboardAccelerators().Size() != 0)
				subItem.Style(CopyDialogWindow::Instance->MyMenuFlyoutSubItemStyle());
		}

		return items;
	}
}
