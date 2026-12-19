#include "AsyncProcessScanner.h"

AsyncProcessScanner::AsyncProcessScanner() :_thNumber{ 0 }, _pSysArrayInfo{ nullptr }, _thContext{ nullptr }, _sysArrayInfoSize{ 0 }, _loader{},
_buffer{ static_cast<NTSystemInformationQuery>(_loader.GetFunctionPointer("NtQuerySystemInformation")) }, _workers{ nullptr }
{
	SYSTEM_INFO info{};

	GetSystemInfo(&info);
	_thNumber = info.dwNumberOfProcessors > 1 ? info.dwNumberOfProcessors : 1;
	if (_buffer.InitBuffer() == TRUE)
	{
		SIZE_T counter = 0;
		ProcessInfo* pProcInfo = reinterpret_cast<ProcessInfo*>(_buffer.GetBuffer());
		++counter;
		while (pProcInfo->NextEntryOffset != 0)
		{
			++counter;
			pProcInfo = reinterpret_cast<ProcessInfo*>(
				reinterpret_cast<unsigned char*>(pProcInfo) + pProcInfo->NextEntryOffset
				);
		}
		_sysArrayInfoSize = counter;
	
	}
}

BOOL AsyncProcessScanner::InitScanner()
{
	if ( _sysArrayInfoSize == 0 || _thNumber == 0 || ! _buffer.GetBuffer() ) return FALSE;

	_pSysArrayInfo		   = new ProcessInfo*[_sysArrayInfoSize];
	_thContext			   = new WorkerThreadContext[_thNumber];
	ProcessInfo* pProcInfo = reinterpret_cast<ProcessInfo*>(_buffer.GetBuffer());
	
	for (SIZE_T i = 0  ; i < _sysArrayInfoSize ; ++i)
	{
		_pSysArrayInfo[i] = pProcInfo;
		pProcInfo = reinterpret_cast<ProcessInfo*>(
			reinterpret_cast<unsigned char*>(pProcInfo) + pProcInfo->NextEntryOffset
			);
	}
	return TRUE;
}

 const wchar_t* AsyncProcessScanner::_stateEnumParser(ULONG stateEnumValue) noexcept
{
	switch (stateEnumValue)
	{
	case 0:  return L"Initialized";
	case 1:  return L"Ready";
	case 2:  return L"Running";
	case 3:  return L"Standby";
	case 4:  return L"Terminated";
	case 5:  return L"Wait";
	case 6:  return L"Transition";
	case 7:  return L"DeferredReady";
	case 8:  return L"GateWaitObsolete";
	case 9:  return L"WaitingForProcessInSwap";
	default:  return L"Unknown";
	};
}



VOID CALLBACK AsyncProcessScanner::_workerCallback(
	PTP_CALLBACK_INSTANCE /*instance*/,
	PVOID                 context,
	PTP_WORK              /*work*/
)
{
	auto* ctx = static_cast<WorkerThreadContext*>(context);
	if (!ctx || !ctx->first || !ctx->last) return;

	static constexpr wchar_t SEPARATOR[] =
		L"==============================================================================================================================\n";
	static constexpr SIZE_T SEPARATOR_LEN = (sizeof(SEPARATOR) / sizeof(wchar_t)) - 1;

	wchar_t lineBuf[256];

	for (ProcessInfo** it = ctx->first; it < ctx->last; ++it)
	{
		ProcessInfo* proc = *it;
		if (!proc) continue;

		const bool hasName	= (proc->ImageName.Buffer && proc->ImageName.Length > 0);
		const wchar_t* name = hasName ? proc->ImageName.Buffer : L"System Idle Process";
		int nameLen			= hasName ? static_cast<int>(proc->ImageName.Length >> 1) : 19;
		if (nameLen > 38) nameLen = 38; 

		const ULONG  pid	= static_cast<ULONG>(reinterpret_cast<ULONG_PTR>(proc->UniqueProcessId));
		const SIZE_T ppc	= proc->PrivatePageCount >> 10; // KB
		const SIZE_T ws		= proc->WorkingSetSize >> 10; // KB
		const ULONG  thn	= proc->NumberOfThreads;
		const ULONG  hc		= proc->HandleCount;

		
		ctx->builder.AppendRaw(SEPARATOR, SEPARATOR_LEN);

		int len = _snwprintf_s(
			lineBuf, 256, _TRUNCATE,
			L"|PID : %-10lu |PN : %-38.*s |THN : %-5lu |PPC : %-10zuKb |WS : %-10zuKb |HC : %-5lu\n",
			pid, nameLen, name, thn, ppc, ws, hc
		);
		if (len > 0)      ctx->builder.AppendRaw(lineBuf, static_cast<SIZE_T>(len));
		else if (len < 0) ctx->builder.AppendRaw(lineBuf, 255);

		ctx->builder.AppendRaw(SEPARATOR, SEPARATOR_LEN);

		
		auto* threadArray = reinterpret_cast<SYSTEM_THREAD_INFORMATION*>(proc->Threads);
		for (ULONG i = 0; i < thn; ++i)
		{
			const unsigned long long userTime	= static_cast<unsigned long long>(threadArray[i].UserTime.QuadPart) / 10'000;
			const unsigned long long kernelTime = static_cast<unsigned long long>(threadArray[i].KernelTime.QuadPart) / 10'000;
			const unsigned long long threadId	= static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(threadArray[i].ClientId.UniqueThread));
			const wchar_t* thState = _stateEnumParser(threadArray[i].ThreadState);

			int thLen = _snwprintf_s(
				lineBuf, 256, _TRUNCATE,
				L"\t ---> |TNO : %-10lu |TID : %10llu |UTIME : %10llums |KTIME : %10llums |THSTATE : %-23ls\n",
				i + 1, threadId, userTime, kernelTime, thState
			);
			if (thLen > 0)      ctx->builder.AppendRaw(lineBuf, static_cast<SIZE_T>(thLen));
			else if (thLen < 0) ctx->builder.AppendRaw(lineBuf, 255);
		}

		ctx->builder.AppendRaw(L"\n", 1);
	}
}
AsyncProcessScanner::~AsyncProcessScanner()
{
    if (_workers)
    {
        for (SIZE_T i = 0; i < _thNumber; ++i)
        {
            if (_workers[i])
            {
                ::WaitForThreadpoolWorkCallbacks(_workers[i], TRUE);
                ::CloseThreadpoolWork(_workers[i]);
            }
        }
        delete[] _workers;
        _workers = nullptr;
    }

    delete[] _thContext;
    _thContext = nullptr;

    delete[] _pSysArrayInfo;
    _pSysArrayInfo = nullptr;
}

BOOL AsyncProcessScanner::_partitionWork() noexcept
{
    if (!_pSysArrayInfo || !_thContext || _thNumber == 0 || _sysArrayInfoSize == 0)
        return FALSE;

    const SIZE_T chunk = _sysArrayInfoSize / _thNumber;

    for (SIZE_T i = 0; i < _thNumber; ++i)
    {
        _thContext[i].first = _pSysArrayInfo + (chunk * i);
        _thContext[i].last  = (i == _thNumber - 1)
            ? (_pSysArrayInfo + _sysArrayInfoSize)
            : (_thContext[i].first + chunk);
    }

    return TRUE;
}

BOOL AsyncProcessScanner::StartThreading()
{
    if (!_partitionWork()) return FALSE;


    if (!_workers)
    {
        _workers = new PTP_WORK[_thNumber]{};
        for (SIZE_T i = 0; i < _thNumber; ++i)
        {
            _workers[i] = ::CreateThreadpoolWork(&_workerCallback, &_thContext[i], nullptr);
            if (!_workers[i]) return FALSE;
        }
    }

    for (SIZE_T i = 0; i < _thNumber; ++i)
    {
        ::SubmitThreadpoolWork(_workers[i]);
    }

    
    for (SIZE_T i = 0; i < _thNumber; ++i)
    {
        ::WaitForThreadpoolWorkCallbacks(_workers[i], FALSE);
    }

    HANDLE hOut = ::GetStdHandle(STD_OUTPUT_HANDLE);
    if (!hOut || hOut == INVALID_HANDLE_VALUE) return FALSE;

    constexpr SIZE_T MAX_CONSOLE_CHUNK = 16384;

    for (SIZE_T i = 0; i < _thNumber; ++i)
    {
        const SIZE_T   totalLen = _thContext[i].builder.GetSize(); 
        const wchar_t* text     = _thContext[i].builder.Flush();

        SIZE_T offset = 0;
        while (offset < totalLen)
        {
            const DWORD toWrite = static_cast<DWORD>(
                (totalLen - offset > MAX_CONSOLE_CHUNK) ? MAX_CONSOLE_CHUNK : (totalLen - offset)
            );
            DWORD written = 0;
            ::WriteConsoleW(hOut, text + offset, toWrite, &written, nullptr);
            offset += toWrite;
        }
    }

    return TRUE;
}