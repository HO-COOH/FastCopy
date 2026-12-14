//// dllmain.cpp : Defines the entry point for the DLL application.
#include "FastCopyClassFactory.h"
#include "FastCopyRootCommand.h"
#include <wil/cppwinrt.h>
#pragma comment(lib,"runtimeobject")
#pragma comment(lib, "Shlwapi.lib")

STDAPI DllCanUnloadNow()
{
    if (winrt::get_module_lock())
        return S_FALSE;

    winrt::clear_factory_cache();
    return S_OK;
}

STDAPI DllGetClassObject(_In_ REFCLSID rclsid, _In_ REFIID riid, _COM_Outptr_ void** instance)
{
    constinit static FastCopyClassFactory s_classFactory;
    if (rclsid == __uuidof(FastCopyRootCommand))
        return s_classFactory.QueryInterface(riid, instance);

    if (instance)
        *instance = nullptr;
    return CLASS_E_CLASSNOTAVAILABLE;
}

BOOL APIENTRY DllMain(
    HMODULE hModule,
    DWORD  ul_reason_for_call,
    LPVOID lpReserved
)
{
    return TRUE;
}
