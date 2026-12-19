
# AsyncProcessScanner

![Platform](https://img.shields.io/badge/Platform-Windows%20(x64)-0078D6?style=flat-square&logo=windows)
![Language](https://img.shields.io/badge/C%2B%2B-17%2B-00599C?style=flat-square&logo=cplusplus)
![API](https://img.shields.io/badge/API-Win32%20%2F%20NT%20Native-1f2937?style=flat-square)
![Status](https://img.shields.io/badge/Status-WIP%20(Functional)-eab308?style=flat-square)

A lightweight, lock-free, multithreaded Windows process and thread scanner written in modern C++ directly on top of the **NT Native API** and **Win32 Thread Pool**.

Designed for minimal overhead, zero external dependencies, deterministic output ordering, and maximum throughput without mutexes or STL container bloat.

> **Note:** This project is actively under development (**WIP**). The core scanning, multithreaded formatting, and console output pipeline is fully functional, with more features planned on the roadmap below.

---

## Highlights

- **Native NT Querying:** Dynamically resolves and invokes `NtQuerySystemInformation` (`SystemProcessInformation`) from `ntdll.dll`.
- **Lock-Free Fork-Join Concurrency:** Uses the native Win32 Thread Pool (`CreateThreadpoolWork` / `SubmitThreadpoolWork` / `WaitForThreadpoolWorkCallbacks`) with isolated per-thread buffers — **zero mutexes, zero lock contention**.
- **Cache-Friendly Design:** `alignas(64)` worker contexts to prevent CPU cache-line false sharing, plus contiguous pointer indexing (`SYSTEM_PROCESS_INFORMATION**`) with zero struct copying.
- **Custom Memory & String Primitives:**
  - Page-aligned raw buffer backed by `VirtualAlloc` / `VirtualFree`.
  - Custom `wchar_t` `StringBuilder` with **Small String Optimization (SSO)** on the stack and automatic migration to `VirtualAlloc` heap storage.
- **Fast Deterministic Output:** Worker buffers are flushed sequentially in chunks via `WriteConsoleW`, preserving exact process order while respecting Windows console write limits.
- **Minimal Footprint:** Clean RAII wrappers (Rule of 5), no third-party libraries, and a very small native executable.

---

## Architecture & Pipeline

```text
NtQuerySystemInformation (ntdll.dll)
        │
        ▼
  NtRawBuffer (VirtualAlloc, page-aligned raw bytes)
        │
        ▼
  Contiguous Pointer Index (SYSTEM_PROCESS_INFORMATION**)
        │
        ▼
  _partitionWork() ──► Splits [first, last) across N workers
        │
        ├──► Worker 0 (alignas(64)) ──► Private StringBuilder
        ├──► Worker 1 (alignas(64)) ──► Private StringBuilder
        ├──► ...
        └──► Worker N (alignas(64)) ──► Private StringBuilder
        │
        ▼  WaitForThreadpoolWorkCallbacks (Join)
        │
  Ordered Flush ──► Chunked WriteConsoleW (16K chars/call)
```

### Core Components

| Component | Responsibility |
| :--- | :--- |
| `LibraryLoader` | Lightweight RAII wrapper around `HMODULE` (`LoadLibraryW` / `GetProcAddress` / `FreeLibrary`). |
| `NtRawBuffer` | RAII raw byte buffer (`VirtualAlloc` / `VirtualFree`) handling size probing and allocation for `NtQuerySystemInformation`. |
| `StringBuilder` | Wide-character (`wchar_t`) builder featuring stack SSO (`1024` chars), dynamic `VirtualAlloc` growth, `RtlCopyMemory`, and buffer reuse after `Flush()`. |
| `AsyncProcessScanner` | Orchestrates indexing, work partitioning, Win32 Thread Pool dispatch, per-thread formatting, and ordered console flushing. |

---

## Sample Output

```text
==============================================================================================================================
|PID : 4216       |PN : explorer.exe                           |THN : 68    |PPC : 145210    Kb |WS : 182400    Kb |HC : 2140
==============================================================================================================================
	 ---> |TNO : 1          |TID :       4220 |UTIME :        120ms |KTIME :        340ms |THSTATE : Wait
	 ---> |TNO : 2          |TID :       4224 |UTIME :         45ms |KTIME :         80ms |THSTATE : Ready
```

**Columns:**
- **Process:** `PID` (Process ID), `PN` (Process Name), `THN` (Thread Count), `PPC` (Private Page Count in KB), `WS` (Working Set in KB), `HC` (Handle Count)
- **Threads:** `TNO` (Thread Index), `TID` (Thread ID), `UTIME` (User Time in ms), `KTIME` (Kernel Time in ms), `THSTATE` (Thread State)

---

## Building & Usage

### Requirements
- **OS:** Windows 10 / 11 (x64)
- **Compiler:** MSVC (Visual Studio 2019 / 2022) with **C++17** or later
- **SDK:** Windows SDK (`kernel32.lib`, dynamic resolution of `ntdll.dll`)

### Build & Run
1. Open the `.sln` file in Visual Studio.
2. Select **x64** (`Debug` or `Release`) and build (`Ctrl+Shift+B`).
3. Basic usage:
   ```cpp
   #include "AsyncProcessScanner.h"

   int main()
   {
       AsyncProcessScanner scanner;
       if (scanner.InitScanner())
       {
           scanner.StartThreading();
       }
       return 0;
   }
   ```

---

## Roadmap

- [x] Dynamic NT API loading (`LibraryLoader`)
- [x] Page-aligned raw buffer querying (`NtRawBuffer`)
- [x] Custom SSO + `VirtualAlloc` `StringBuilder`
- [x] Lock-free multithreaded process & thread formatting via Win32 Thread Pool
- [x] Ordered chunked console output (`WriteConsoleW`)
- [ ] Predicate-based filtering (by PID, process name, memory usage, thread count)
- [ ] CLI flags & configurable worker thread count
- [ ] Support for additional `SYSTEM_INFORMATION_CLASS` queries
- [ ] File output / redirection support & optional performance timing metrics
