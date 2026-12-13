#pragma once
#include <wil/com.h>
#include <wil/resource.h>

struct IShellItem;

class ShellItem
{
	wil::com_ptr<IShellItem> m_ptr;
public:
	ShellItem(IShellItem* ptr = nullptr) :m_ptr{ ptr } {}
	ShellItem(wchar_t const* path);

	[[nodiscard]] wil::unique_cotaskmem_string GetDisplayName() const;
	ShellItem GetParent();

	IShellItem* Get() const { return m_ptr.get(); }
};

