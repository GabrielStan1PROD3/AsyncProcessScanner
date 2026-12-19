#include "StringBuilder.h"

BOOL StringBuilder::_verifyStack(SIZE_T stringSize) const  noexcept
{
    return ((_cursor + (stringSize + 1) ) < STACK_CAPACITY) ? TRUE : FALSE;
}


BOOL StringBuilder::_useHeap(SIZE_T stringSize)  noexcept
{
    BOOL maxHeapCapacity = SIZE_MAX / 2;
    
    if (_cursor >= maxHeapCapacity || stringSize > maxHeapCapacity - _cursor - 1) return FALSE;



    const BOOL requiredCapacity = stringSize + _cursor + 1;
    if (_isHeapAllocated && _capacity >= requiredCapacity) return TRUE;


    BOOL newCapacity = _isHeapAllocated ? _capacity : INITIAL_HEAP_CAPACITY;
    while (newCapacity < requiredCapacity)
    {
        if (newCapacity > maxHeapCapacity / 2)
        {
            newCapacity = requiredCapacity;
            break;
        }
        newCapacity << 1;
    }
    wchar_t* newBuffer = static_cast<wchar_t*>(
        ::VirtualAlloc(nullptr, newCapacity * sizeof(wchar_t), MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)
        );
    if (!newBuffer) return FALSE;

    const wchar_t* source = _isHeapAllocated ? _heapBuffer : _stackBuffer;
    if (_cursor != 0)
        ::RtlCopyMemory(newBuffer, source, _cursor * sizeof(wchar_t));

    if (_isHeapAllocated)
        ::VirtualFree(_heapBuffer, 0, MEM_RELEASE);

    _capacity = newCapacity;
    _heapBuffer = newBuffer;
    _isHeapAllocated = TRUE;

    return TRUE;
}

const wchar_t* StringBuilder::Flush()
{
    wchar_t* data = _isHeapAllocated ? _heapBuffer : _stackBuffer;
    const SIZE_T used = _cursor;
    data[used] = L'\0';
    _cursor = 0;

    return data;
}

const SIZE_T StringBuilder::GetSize() const noexcept
{
    return _cursor;
}

BOOL StringBuilder::AppendRaw(const wchar_t* string, SIZE_T size) noexcept
{
    if (!string || size == 0) return FALSE;

    const bool onStack = !_isHeapAllocated && _verifyStack(size);
    if (!onStack && !_useHeap(size)) return FALSE;

    wchar_t* destination = onStack ? (_stackBuffer + _cursor) : (_heapBuffer + _cursor);
    ::RtlCopyMemory(destination, string, size * sizeof(wchar_t));
    _cursor += size;

    return TRUE;
}

