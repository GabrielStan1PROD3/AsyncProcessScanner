#pragma once
#include "NtStructs.h"

class NtRawBuffer
{
private:
    NTSystemInformationQuery _pFuncProcInfo { nullptr };
    DWORD  _size                                 { 0 };
    DWORD  _capacity                             { 0 };
    unsigned char* _buffer                  { nullptr };

    void _makeDefault() noexcept;

public:
 explicit NtRawBuffer(NTSystemInformationQuery pFunc) : _pFuncProcInfo{pFunc} {  }
   ~NtRawBuffer()
    {
        if(_buffer)
        {
            ::VirtualFree(_buffer, 0, MEM_RELEASE);
            _buffer = nullptr;
        }
    }
    BOOL InitBuffer(SYSTEM_INFORMATION_CLASS enumClass = SystemProcessInformation);
    unsigned char* GetBuffer()  noexcept{ return _buffer;}

    NtRawBuffer(NtRawBuffer&& other)              noexcept;
    NtRawBuffer& operator = (NtRawBuffer&& other) noexcept;


    NtRawBuffer(const NtRawBuffer& other)        = delete;
    NtRawBuffer& operator = (const NtRawBuffer&) = delete;
};