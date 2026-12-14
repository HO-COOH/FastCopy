#pragma once
#include <Unknwn.h>
#include <winrt/base.h>
#include <ShlObj_core.h>
#include "CopyOperation.h"
#include <string_view>

class FastCopySubCommand :
    public winrt::implements
    <
        FastCopySubCommand,
        IExplorerCommand,
        IObjectWithSite,
        winrt::non_agile,
        winrt::no_weak_ref
    >
{
    CopyOperation m_op;

    void recordFilesImpl(IShellItemArray* selection);
    static void callMainProgramImpl(std::wstring_view arg);
    winrt::com_ptr<IUnknown> m_site;
public:
    FastCopySubCommand(CopyOperation op, winrt::com_ptr<IUnknown> site) noexcept;

#pragma region IObjectWithSite
    STDMETHODIMP SetSite(IUnknown* pUnkSite) noexcept override;
    STDMETHODIMP GetSite(REFIID riid, void** ppvSite) noexcept override;
#pragma endregion

#pragma region IExplorerCommand
    STDMETHODIMP GetTitle(IShellItemArray* items, PWSTR* name) noexcept override;
    STDMETHODIMP GetIcon(IShellItemArray* items, PWSTR* icon) noexcept override;
    STDMETHODIMP GetToolTip(IShellItemArray* items, PWSTR* infoTip) noexcept override;
    STDMETHODIMP GetCanonicalName(GUID* guidCommandName) noexcept override;
    STDMETHODIMP GetState(IShellItemArray* selection, BOOL okToBeSlow, EXPCMDSTATE* cmdState) noexcept override;
    STDMETHODIMP Invoke(IShellItemArray* selection, IBindCtx* ctx) noexcept override;
    STDMETHODIMP GetFlags(EXPCMDFLAGS* flags) noexcept override;
    STDMETHODIMP EnumSubCommands(IEnumExplorerCommand** enumCommands) noexcept override;
#pragma endregion
};
