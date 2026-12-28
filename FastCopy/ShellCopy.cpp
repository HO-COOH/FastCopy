#include "pch.h"
#include "ShellCopy.h"
#include <fileapi.h>
#include <ShObjIdl_core.h>
#include "PathUtils.h"
#include <shellapi.h>

namespace ShellCopy
{
	bool IsInSameDiskPartition(std::wstring_view source, std::wstring_view destination)
	{
		wchar_t path[2][MAX_PATH]{};
		return GetVolumePathNameW(source.data(), path[0], MAX_PATH) &&
			GetVolumePathNameW(destination.data(), path[1], MAX_PATH) &&
			memcmp(path[0], path[1], sizeof(path[0])) == 0;
	}

	HRESULT Move(std::wstring_view source, std::wstring_view destination)
	{
		try 
		{
			auto pfo = winrt::create_instance<IFileOperation>(CLSID_FileOperation);
			if (auto hr = pfo->SetOperationFlags(FOF_NO_UI); FAILED(hr))
				return hr;

			winrt::com_ptr<IShellItem> psiFrom = CreateItemFromParsingName(source.data()),
				psiDest = CreateItemFromParsingName(destination.data());

			if (auto const hr = pfo->MoveItem(psiFrom.get(), psiDest.get(), nullptr, nullptr); FAILED(hr))
				return hr;

			if (auto const hr = pfo->PerformOperations(); FAILED(hr))
				return hr;

			return S_OK;
		}
		catch (winrt::hresult_error const& e)
		{
			return e.code();
		}
	}
}
