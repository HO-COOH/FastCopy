#pragma once
#include <Unknwn.h>
#include <winrt/base.h>

struct FastCopyClassFactory final : public IClassFactory
{
    constexpr STDMETHODIMP QueryInterface(REFIID riid, void** ppvObject) noexcept override
    {
        if (!ppvObject)
            return E_POINTER;

        if (riid == __uuidof(IClassFactory) || riid == __uuidof(IUnknown))
        {
            *ppvObject = static_cast<IClassFactory*>(this);
            return S_OK;
        }

        *ppvObject = nullptr;
        return E_NOINTERFACE;
    }

    constexpr STDMETHODIMP_(ULONG) AddRef() noexcept override
    {
        return 2;
    }

    constexpr STDMETHODIMP_(ULONG) Release() noexcept override
    {
        return 1;
    }

    //https://learn.microsoft.com/en-us/windows/win32/api/unknwn/nf-unknwn-iclassfactory-createinstance
    STDMETHODIMP CreateInstance(IUnknown* pUnkOuter, REFIID riid, void** ppvObject) noexcept override;

    //https://learn.microsoft.com/en-us/windows/win32/api/unknwn/nf-unknwn-iclassfactory-lockserver
    STDMETHODIMP LockServer(BOOL fLock) noexcept override;
};