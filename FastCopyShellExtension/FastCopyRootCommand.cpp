#include "FastCopyRootCommand.h"
#include <Shlwapi.h>
#include "ShellItemArray.h"
#include "CopyOperation.h"
#include <array>
#include <algorithm>
#include "DllIconFormatter.h"
#include "FastCopySubCommand.h"
#include "Recorder.h"
#include "PackageConfig.h"


void FastCopyRootCommand::ensureSubCommands()
{
	if (!m_subCommands.empty())
		return;

	m_subCommands.emplace_back(winrt::make<FastCopySubCommand>(CopyOperation::Copy, m_site));
	m_subCommands.emplace_back(winrt::make<FastCopySubCommand>(CopyOperation::Move, m_site));
	m_subCommands.emplace_back(winrt::make<FastCopySubCommand>(CopyOperation::Paste, m_site));
	m_subCommands.emplace_back(winrt::make<FastCopySubCommand>(CopyOperation::Delete, m_site));
}

STDMETHODIMP FastCopyRootCommand::SetSite(IUnknown* pUnkSite) noexcept
{
    m_site.copy_from(pUnkSite);
    for (auto const& subCommand : m_subCommands)
    {
        if (auto const withSite = subCommand.try_as<IObjectWithSite>())
            withSite->SetSite(pUnkSite);
    }
    return S_OK;
}

STDMETHODIMP FastCopyRootCommand::GetSite(REFIID riid, void** ppvSite) noexcept
{
	if (!ppvSite)
		return E_POINTER;

	*ppvSite = nullptr;
    if (!m_site)
        return E_FAIL;

    return m_site->QueryInterface(riid, ppvSite);
}

STDMETHODIMP FastCopyRootCommand::GetTitle(IShellItemArray*, PWSTR* name) noexcept
{
	if (!name)
		return E_POINTER;

	return SHStrDup(PackageConfig::PackageName, name);
}

STDMETHODIMP FastCopyRootCommand::GetIcon(IShellItemArray*, PWSTR* icon) noexcept
{
	if (!icon)
		return E_POINTER;

	return SHStrDup(DllIconFormatter::GetForRootCommand().data(), icon);
}

STDMETHODIMP FastCopyRootCommand::GetToolTip(IShellItemArray*, PWSTR* infoTip) noexcept
{
	if (infoTip)
		*infoTip = nullptr;
	return E_NOTIMPL;
}

STDMETHODIMP FastCopyRootCommand::GetCanonicalName(GUID* guidCommandName) noexcept
{
	if (guidCommandName)
		*guidCommandName = GUID_NULL; 
	return E_NOTIMPL;
}

STDMETHODIMP FastCopyRootCommand::GetState(IShellItemArray* selection, BOOL okToBeSlow, EXPCMDSTATE* cmdState) noexcept
{
	if (!cmdState)
		return E_POINTER;

	ensureSubCommands();
	*cmdState = ECS_ENABLED;
	return S_OK;
}

STDMETHODIMP FastCopyRootCommand::GetFlags(EXPCMDFLAGS* flags) noexcept
{
	if (!flags)
		return E_POINTER;

	*flags = ECF_HASSUBCOMMANDS;
	return S_OK;
}

STDMETHODIMP FastCopyRootCommand::Invoke(IShellItemArray* selection, IBindCtx*) noexcept
{
	return E_NOTIMPL;
}

STDMETHODIMP FastCopyRootCommand::EnumSubCommands(IEnumExplorerCommand** enumCommands) noexcept
{
	if (!enumCommands)
		return E_POINTER;

	ensureSubCommands();
	m_subCommandIter = m_subCommands.begin();

	// QueryInterface already adds the reference the caller will release.
	return QueryInterface(IID_PPV_ARGS(enumCommands));
}

STDMETHODIMP FastCopyRootCommand::Next(ULONG numItemsToFetch, IExplorerCommand** pUICommand, ULONG* numItemsFetched) noexcept
{
	if (!pUICommand)
		return E_POINTER;

	ULONG fetched = 0;

	for (
		ULONG i = 0;
		(i < numItemsToFetch) &&
		(this->m_subCommandIter != this->m_subCommands.cend());
		++i)
	{
		(*m_subCommandIter)->QueryInterface(IID_PPV_ARGS(&pUICommand[i]));
		++m_subCommandIter;
		++fetched;
	}

	if (numItemsFetched)
	{
		*numItemsFetched = fetched;
	}

	return (fetched == numItemsToFetch) ? S_OK : S_FALSE;
}

STDMETHODIMP FastCopyRootCommand::Skip(ULONG) noexcept
{
	return E_NOTIMPL;
}

STDMETHODIMP FastCopyRootCommand::Reset() noexcept
{
	m_subCommandIter = m_subCommands.begin();
	return S_OK;
}

STDMETHODIMP FastCopyRootCommand::Clone(IEnumExplorerCommand** ppenum) noexcept
{
	if (ppenum)
		*ppenum = nullptr;
	return E_NOTIMPL;
}
