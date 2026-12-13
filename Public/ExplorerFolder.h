#pragma once
#include <wil/com.h>
#include <filesystem>

struct IUnknown;
struct IShellView;
struct IWebBrowser2;

//Get the paths from a explorer window
namespace ExplorerFolder
{
    // The view a browser or a command site is currently showing. A null argument is a
    // miss rather than a precondition, so callers need not check their site first.
    [[nodiscard]] wil::com_ptr<IShellView> ActiveView(IUnknown& browserOrSite);

    // IFolderView -> IPersistFolder2 -> pidl -> path. Misses on views that are not backed
    // by the filesystem, and on the newer views that no longer offer IFolderView.
    [[nodiscard]] std::filesystem::path FromShellView(IShellView& view);

    // The browser's location URL. Works where FromShellView does not, but it reports the
    // frame's folder, which on a tabbed window is not necessarily the active tab.
    [[nodiscard]] std::filesystem::path FromWebBrowser(IWebBrowser2& browser);

    // ActiveView followed by FromShellView.
    [[nodiscard]] std::filesystem::path FromSite(IUnknown& browserOrSite);
}
