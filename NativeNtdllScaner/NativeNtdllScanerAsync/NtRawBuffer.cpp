#include "NtRawBuffer.h"


void NtRawBuffer::_makeDefault() noexcept
{
    _size          =       0;
    _capacity      =       0;
    _buffer        = nullptr;
}

BOOL NtRawBuffer::InitBuffer(SYSTEM_INFORMATION_CLASS enumClass)
{
    NTSTATUS status = 0;

    if (!_pFuncProcInfo) return FALSE;
   status = _pFuncProcInfo(enumClass, nullptr, 0, &_size);
    _capacity = _size + 2 * PAGE;
   
   if (status != sizeMissMatch && status != success) return FALSE;
   


   _buffer = static_cast<unsigned char*>(
       ::VirtualAlloc(nullptr, _capacity, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE)
       );
   if (!_buffer) return FALSE;
   status = _pFuncProcInfo(enumClass, _buffer, _capacity, &_size);
   
   if (status != success) 
   {
       ::VirtualFree(_buffer, 0, MEM_RELEASE);
       _makeDefault();
       return FALSE;
   };

   return TRUE;
}

NtRawBuffer::NtRawBuffer(NtRawBuffer&& other) noexcept :
_pFuncProcInfo{other._pFuncProcInfo}, _buffer{other._buffer},
_size{other._size},_capacity{other._capacity}
{
    other._makeDefault();
    other._pFuncProcInfo = nullptr;
}

NtRawBuffer& NtRawBuffer::operator=(NtRawBuffer&& other) noexcept
{
   if(this != &other)
   {
       if (_buffer) ::VirtualFree(_buffer, 0, MEM_RELEASE);
       _pFuncProcInfo = other._pFuncProcInfo;
       _buffer        = other._buffer;
       _size          = other._size;
       _capacity      = other._capacity;

       other._pFuncProcInfo = nullptr;
       other._makeDefault();
   }
   return *this;
}


