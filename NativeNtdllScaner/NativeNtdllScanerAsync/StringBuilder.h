#pragma once
#include "NtStructs.h"
constexpr size_t STACK_CAPACITY = 64 << 4;
constexpr size_t INITIAL_HEAP_CAPACITY = STACK_CAPACITY << 2;

class alignas(64) StringBuilder
{
private:
	wchar_t _stackBuffer[STACK_CAPACITY]		 = 		{	 };
	wchar_t *_heapBuffer						 = { nullptr };
	SIZE_T _capacity							 =      { 0  };
	SIZE_T _cursor								 =		{ 0  };
	BOOL _isHeapAllocated						 =	{ false  };
	
public:
	StringBuilder() = default;
   ~StringBuilder()
	{
	   if (_isHeapAllocated && _heapBuffer != nullptr) 
		   ::VirtualFree(_heapBuffer, 0, MEM_RELEASE);
	}
	const wchar_t* Flush();
	const SIZE_T GetSize() const noexcept;
	BOOL AppendRaw(const wchar_t* string,SIZE_T size) noexcept;
	void AppendOnStack(const wchar_t* string , SIZE_T size) noexcept;
private:
	BOOL _verifyStack(SIZE_T stringSize) const noexcept;
	BOOL _resetCursor();
	BOOL _moveCursor();
	BOOL _useHeap(SIZE_T stringSize) noexcept;
};

