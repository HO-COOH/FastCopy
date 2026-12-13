#include "ExplorerFolder.h"
#include "LongPath.h"
#include <wil/resource.h>
#include <PathCch.h>
#include <ShlObj_core.h>
#include <Shlwapi.h>
#include <cwctype>

wil::com_ptr<IShellView> ExplorerFolder::ActiveView(IUnknown& browserOrSite)
{
    // IUnknown_QueryService asks for IServiceProvider on the way through, which is what
    // makes this work for a plain IWebBrowser2 as well as for a command site.
    wil::com_ptr<IShellBrowser> shellBrowser;
    if (FAILED(IUnknown_QueryService(&browserOrSite, SID_STopLevelBrowser, IID_PPV_ARGS(shellBrowser.put()))))
    {
        return {};
    }

    wil::com_ptr<IShellView> shellView;
    if (FAILED(shellBrowser->QueryActiveShellView(shellView.put())))
    {
        return {};
    }
    return shellView;
}

std::filesystem::path ExplorerFolder::FromShellView(IShellView& view)
{
    std::filesystem::path result;
    wil::com_ptr<IFolderView> folderView;
    if (FAILED(view.QueryInterface(folderView.put())))
        return result;

    if (wil::com_ptr<IPersistFolder2> persistFolder; SUCCEEDED(folderView->GetFolder(IID_PPV_ARGS(persistFolder.put()))))
    {
        if (wil::unique_cotaskmem_ptr<ITEMIDLIST> pidl; SUCCEEDED(persistFolder->GetCurFolder(wil::out_param(pidl))))
        {
            // Ex rather than SHGetPathFromIDListW: a folder can sit past MAX_PATH, and the
            // shorter form has nowhere to report that it truncated.
            wchar_t path[PATHCCH_MAX_CCH]{};
            if (SHGetPathFromIDListEx(pidl.get(), path, PATHCCH_MAX_CCH, GPFIDL_DEFAULT))
            {
                result = LongPath::ToUnextended<std::filesystem::path>(path);
                return result;
            }
        }
    }

    if (wil::com_ptr<IShellItem> folderItem; SUCCEEDED(folderView->GetFolder(IID_PPV_ARGS(folderItem.put()))))
    {
        wil::unique_cotaskmem_string displayName;
        if (SUCCEEDED(folderItem->GetDisplayName(SIGDN_FILESYSPATH, wil::out_param(displayName))) && displayName)
        {
            result = LongPath::ToUnextended<std::filesystem::path>(displayName.get());
        }
    }

    return result;
}

std::filesystem::path ExplorerFolder::FromWebBrowser(IWebBrowser2& browser)
{
    std::filesystem::path result;
    wil::unique_bstr location;
    if (FAILED(browser.get_LocationURL(location.put())) || !location)
        return result;

    // PathCreateFromUrlW unescapes and strips the scheme in one step, and fails outright
    // on a location that is no filesystem path at all - a search results view, say.
    wchar_t path[PATHCCH_MAX_CCH]{};
    auto length = static_cast<DWORD>(PATHCCH_MAX_CCH);
    if (SUCCEEDED(PathCreateFromUrlW(location.get(), path, &length, 0)))
    {
        result = LongPath::ToUnextended<std::filesystem::path>(std::wstring_view{ path, length });
        return result;
    }

    // When Explorer navigates into an extended-length folder (\\?\...), LocationURL may carry
    // the raw path instead of a file:// URL.
    std::wstring_view const rawLocation{ location.get(), SysStringLen(location.get()) };
    bool const looksLikeFilesystemPath =
        rawLocation.starts_with(LR"(\\?\)") ||
        (rawLocation.size() >= 3 && std::iswalpha(rawLocation[0]) && rawLocation[1] == L':' &&
            rawLocation[2] == L'\\');
    if (looksLikeFilesystemPath)
    {
        auto extended = LongPath::ToExtended(rawLocation);
        auto const attr = GetFileAttributesW(extended.c_str());
        if (attr != INVALID_FILE_ATTRIBUTES && (attr & FILE_ATTRIBUTE_DIRECTORY))
        {
            LongPath::ToUnextendedInplace(extended);
            result = std::move(extended);
        }
    }

    return result;
}

std::filesystem::path ExplorerFolder::FromSite(IUnknown& browserOrSite)
{
	auto activeView = ActiveView(browserOrSite);
    return activeView? FromShellView(*activeView) : std::filesystem::path{};
}
