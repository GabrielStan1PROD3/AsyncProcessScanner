#include "LibraryLoader.h"

PVOID LibraryLoader::GetFunctionPointer(const char* functionName) const noexcept
{
	if (!_hLibrary || !functionName) return FALSE;
	return GetProcAddress(_hLibrary, functionName);
}

LibraryLoader::LibraryLoader(LibraryLoader&& other) noexcept :_hLibrary {other._hLibrary}
{
	other._hLibrary = nullptr;
}

LibraryLoader& LibraryLoader::operator=(LibraryLoader&& other) noexcept
{
	if(this != &other)
	{
		if (_hLibrary) ::FreeLibrary(_hLibrary);

		_hLibrary		= other._hLibrary;
		other._hLibrary = nullptr;
	}
	return *this;
}

