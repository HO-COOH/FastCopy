#pragma once
#include <Unknwn.h>
#include <winrt/base.h>
#include <ShObjIdl_core.h>
#include <boost/container/static_vector.hpp>

class __declspec(uuid("3282E233-C5D3-4533-9B25-44B8AAAFACFA")) FastCopyRootCommand :
    public winrt::implements
    <
        FastCopyRootCommand,
        IExplorerCommand,
        IEnumExplorerCommand,
        IObjectWithSite,
        winrt::non_agile,
        winrt::no_weak_ref
    >
{
    boost::container::static_vector<winrt::com_ptr<IExplorerCommand>, 4> m_subCommands{};
    winrt::com_ptr<IUnknown> m_site;

    decltype(m_subCommands.begin()) m_subCommandIter;

    void ensureSubCommands();
public:

    FastCopyRootCommand() = default;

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
    STDMETHODIMP GetFlags(EXPCMDFLAGS* flags) noexcept override;
    STDMETHODIMP Invoke(IShellItemArray* selection, IBindCtx*) noexcept override;
    STDMETHODIMP EnumSubCommands(IEnumExplorerCommand** enumCommands) noexcept override;
#pragma endregion

#pragma region IEnumExplorerCommand
    STDMETHODIMP Next(ULONG celt, IExplorerCommand** pUICommand, ULONG* pceltFetched) noexcept override;
    STDMETHODIMP Skip(ULONG) noexcept override;
    STDMETHODIMP Reset() noexcept override;
    STDMETHODIMP Clone(IEnumExplorerCommand** ppenum) noexcept override;
#pragma endregion
};
