#pragma once
#include "NtStructs.h"

class LibraryLoader
{
public:

	explicit LibraryLoader(const wchar_t* libraryName = L"ntdll.dll") : _hLibrary{libraryName ? ::LoadLibraryW(libraryName) : nullptr} {}
	~LibraryLoader()
	{
		if (_hLibrary) ::FreeLibrary(_hLibrary);
	}

	PVOID GetFunctionPointer(const char* functionName) const noexcept;
	LibraryLoader(LibraryLoader&& other)					 noexcept;
	LibraryLoader& operator=(LibraryLoader&& other)			 noexcept;
	
	explicit operator bool() const noexcept {return _hLibrary != nullptr;}
	
	LibraryLoader(const LibraryLoader& other)			 = delete;
	LibraryLoader& operator=(const LibraryLoader& other) = delete;
private:
	HMODULE _hLibrary{ nullptr };
};