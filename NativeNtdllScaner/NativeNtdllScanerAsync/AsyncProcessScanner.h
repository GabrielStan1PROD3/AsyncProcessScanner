#pragma once
#include "StringBuilder.h"
#include "NtStructs.h"
#include "LibraryLoader.h"
#include "NtRawBuffer.h"
#include <stdio.h>
using ProcessInfo = SYSTEM_PROCESS_INFORMATION;
struct alignas(64) WorkerThreadContext
{
	SYSTEM_PROCESS_INFORMATION **first;
	SYSTEM_PROCESS_INFORMATION **last;
	StringBuilder builder;
};


class AsyncProcessScanner
{
private:
	WorkerThreadContext* _thContext			  {   };
	SIZE_T _thNumber						  { 0 };
	ProcessInfo **_pSysArrayInfo		      {   };
	SIZE_T _sysArrayInfoSize				  { 0 };
	LibraryLoader _loader					  {	  };
	PTP_WORK* _workers					{ nullptr };
	NtRawBuffer   _buffer;

public:
	AsyncProcessScanner();
	BOOL InitScanner();
	~AsyncProcessScanner();
	BOOL StartThreading();
	
	AsyncProcessScanner(const AsyncProcessScanner& other) = delete;
	AsyncProcessScanner& operator =(const AsyncProcessScanner& other) = delete;
	AsyncProcessScanner( AsyncProcessScanner&& other)noexcept = delete;
	AsyncProcessScanner& operator =( AsyncProcessScanner&& other) noexcept = delete;
private:
	static const wchar_t* _stateEnumParser(ULONG stateEnumValue) noexcept;
	BOOL _partitionWork() noexcept;
	static VOID  CALLBACK _workerCallback(PTP_CALLBACK_INSTANCE instance, PVOID context, PTP_WORK work);
};

