#include "FastCopySubCommand.h"
#include "CopyOperationNames.h"
#include <Shlwapi.h>
#include "DllIconFormatter.h"
#include <format>
#include "ShellItemArray.h"
#include "Recorder.h"
#include <cassert>
#include "ShellWindows.h"
#include "ShellItem.h"
#include "ExplorerFolder.h"
#include "FastCopyLauncher.h"
#include <algorithm>
#include <utility>
#include "Registry.h"
#include <wil/resource.h>
#include <wil/com.h>

void FastCopySubCommand::recordFilesImpl(IShellItemArray* selection)
{
    Recorder recorder{ m_op };
    for (auto item : ShellItemArray{ selection })
    {
        if (item.Get())
            recorder << item;
    }
}

void FastCopySubCommand::callMainProgramImpl(std::wstring_view destination)
{
    // The launch result is dropped: the record is already written, and Invoke has no
    // channel to tell the user that launching FastCopy.exe failed.
    static_cast<void>(LaunchFastCopy(destination, Registry::Record()));
}

FastCopySubCommand::FastCopySubCommand(CopyOperation op, winrt::com_ptr<IUnknown> site) noexcept : m_op{op}, m_site{std::move(site)}
{
}

STDMETHODIMP FastCopySubCommand::SetSite(IUnknown* pUnkSite) noexcept
{
    m_site.copy_from(pUnkSite);
    return S_OK;
}

STDMETHODIMP FastCopySubCommand::GetSite(REFIID riid, void** ppvSite) noexcept
{
    if (!ppvSite)
        return E_POINTER;

    *ppvSite = nullptr;
    if (!m_site)
        return E_FAIL;

    return m_site->QueryInterface(riid, ppvSite);
}

STDMETHODIMP FastCopySubCommand::GetTitle(IShellItemArray*, PWSTR* name) noexcept
{
    if (!name)
        return E_POINTER;

    auto const& nameConstants = CopyOperationNames::GetInstance();
    switch (m_op)
    {
        case CopyOperation::Copy:   return SHStrDup(nameConstants.Copy.data(), name);
        case CopyOperation::Move:   return SHStrDup(nameConstants.Move.data(), name);
        case CopyOperation::Delete: return SHStrDup(nameConstants.Delete.data(), name);
        case CopyOperation::Paste:  return SHStrDup(nameConstants.Paste.data(), name);
    }
    std::unreachable();
}

STDMETHODIMP FastCopySubCommand::GetIcon(IShellItemArray*, PWSTR* icon) noexcept
{
    if (!icon)
        return E_POINTER;

    *icon = nullptr;
    try
    {
        return SHStrDup(DllIconFormatter::GetForSubCommand(m_op).data(), icon);
    }
    catch (...)
    {
        return winrt::to_hresult();
    }
}

STDMETHODIMP FastCopySubCommand::GetToolTip(IShellItemArray*, PWSTR* infoTip) noexcept
{
    if (infoTip)
        *infoTip = nullptr;
    return E_NOTIMPL;
}

STDMETHODIMP FastCopySubCommand::GetCanonicalName(GUID* guidCommandName) noexcept
{
    if (guidCommandName)
        *guidCommandName = GUID_NULL;  
    return E_NOTIMPL;
}

STDMETHODIMP FastCopySubCommand::GetState(IShellItemArray* selection, BOOL, EXPCMDSTATE* cmdState) noexcept
{
    if (!cmdState)
        return E_POINTER;

    *cmdState = ECS_HIDDEN;
    try
    {
        switch (m_op)
        {
            case CopyOperation::Copy: [[fallthrough]];
            case CopyOperation::Move:
                *cmdState = ShellItemArray{ selection }.size() == 0 ? ECS_DISABLED : ECS_ENABLED;
                break;
            case CopyOperation::Delete:
                *cmdState = ShellItemArray{ selection }.size() == 0 ? ECS_HIDDEN : ECS_ENABLED;
                break;
            case CopyOperation::Paste:
                *cmdState = (Recorder::HasRecord() && (!selection || ShellItemArray{ selection }.size() == 0)) ? 
                    ECS_ENABLED : 
                    ECS_HIDDEN;
                break;
        }
        return S_OK;
    }
    catch (...)
    {
        return winrt::to_hresult();
    }
}

STDMETHODIMP FastCopySubCommand::Invoke(IShellItemArray* selection, IBindCtx* ctx) noexcept
{
    /*
           if no files are selected, selection contains 1 element to the current invoked folder (Windows 11 only)
           On Windows 10, `selection` is `nullptr`
    */

    try
    {
        switch (m_op)
        {
            case CopyOperation::Copy: [[fallthrough]];
            case CopyOperation::Move: 
                recordFilesImpl(selection);
                break;
            case CopyOperation::Paste:
            {
                //On Windows 11, use selection directly
                if (ShellItemArray shellItemArray{ selection }; shellItemArray.size() != 0)
                {
                    ShellItem psi{ shellItemArray[0] };
                    if (auto const destination = psi.GetDisplayName(); destination)
                    {
                        callMainProgramImpl(destination.get());
                        return S_OK;
                    }
                }

                //On Windows 10, selection will be nullptr, so we ask the browser hosting the menu
                if (m_site)
                {
                    if (auto const folder = ExplorerFolder::FromSite(*m_site); !folder.empty())
                    {
                        callMainProgramImpl(folder.native());
                        return S_OK;
                    }
                }

                //Windows 10 fallback
                if (auto foregroundExplorer = ShellWindows::GetForegroundExplorer())
                {
                    if (auto const folder = ExplorerFolder::FromWebBrowser(*foregroundExplorer->Get()); !folder.empty())
                    {
                        callMainProgramImpl(folder.native());
                        return S_OK;
                    }
                }
                break;
            }
            case CopyOperation::Delete:
                recordFilesImpl(selection);
                callMainProgramImpl(L"");
                break;
        }
        return S_OK;
    }
    catch (...)
    {
        return winrt::to_hresult();
    }
}

STDMETHODIMP FastCopySubCommand::GetFlags(EXPCMDFLAGS* flags) noexcept
{
    if (!flags)
        return E_POINTER;

    *flags = ECF_DEFAULT; 
    return S_OK;
}

STDMETHODIMP FastCopySubCommand::EnumSubCommands(IEnumExplorerCommand** enumCommands) noexcept
{
    if (enumCommands)
        *enumCommands = nullptr; 
    return E_NOTIMPL;
}
