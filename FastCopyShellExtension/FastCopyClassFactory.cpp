#include "FastCopyClassFactory.h"
#include "FastCopyRootCommand.h"

STDMETHODIMP FastCopyClassFactory::CreateInstance(IUnknown* pUnkOuter, REFIID riid, void** ppvObject) noexcept
{
    if (!ppvObject)
        return E_POINTER;

    *ppvObject = nullptr;
    if (pUnkOuter)
        return CLASS_E_NOAGGREGATION;

    return winrt::make_self<FastCopyRootCommand>()->QueryInterface(riid, ppvObject);
}

STDMETHODIMP FastCopyClassFactory::LockServer(BOOL fLock) noexcept
{
    fLock ? ++winrt::get_module_lock() : --winrt::get_module_lock();
    return S_OK;
}
