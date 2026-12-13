#include "ShellItem.h"
#include "LongPath.h"
#include <wil/resource.h>
#include <ShObjIdl_core.h>

ShellItem::ShellItem(wchar_t const* path)
{
    auto const normalized = LongPath::ToUnextended(path);
    THROW_IF_FAILED(SHCreateItemFromParsingName(normalized.c_str(), nullptr, IID_PPV_ARGS(m_ptr.put())));
}

wil::unique_cotaskmem_string ShellItem::GetDisplayName() const
{
    wil::unique_cotaskmem_string ret;
    m_ptr->GetDisplayName(SIGDN_FILESYSPATH, wil::out_param(ret));
    return ret;
}

ShellItem ShellItem::GetParent()
{
    IShellItem* parent{};
    m_ptr->GetParent(&parent);
    return ShellItem{ parent };
}
