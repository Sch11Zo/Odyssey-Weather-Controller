/* Minimal Win64 declarations for freestanding clang cross-build. */
#ifdef _WINDOWS_HEADERS_
#include <windows.h>
#else
typedef unsigned long DWORD; typedef int BOOL; typedef unsigned long long SIZE_T; typedef unsigned long long U64; typedef unsigned short WCHAR; typedef void *HANDLE; typedef void *HMODULE; typedef void *HWND; typedef long LONG; typedef unsigned short WORD;
#define WINAPI __stdcall
#define API __declspec(dllimport)
typedef struct { DWORD ExceptionCode,ExceptionFlags; void *ExceptionRecord,*ExceptionAddress; } EXCEPTION_RECORD;
typedef struct { unsigned char pad[248]; U64 Rip; } CONTEXT;
typedef struct { EXCEPTION_RECORD *ExceptionRecord; CONTEXT *ContextRecord; } EXCEPTION_POINTERS;
API HMODULE WINAPI GetModuleHandleW(const WCHAR*); API BOOL WINAPI GetModuleHandleExW(DWORD,const WCHAR*,HMODULE*); API DWORD WINAPI GetModuleFileNameW(HMODULE,WCHAR*,DWORD); API BOOL WINAPI DisableThreadLibraryCalls(HMODULE); API HANDLE WINAPI CreateThread(void*,SIZE_T,DWORD(WINAPI*)(void*),void*,DWORD,DWORD*); API BOOL WINAPI CloseHandle(HANDLE); API HANDLE WINAPI GetCurrentProcess(void); API DWORD WINAPI GetCurrentProcessId(void); API HWND WINAPI GetForegroundWindow(void); API DWORD WINAPI GetWindowThreadProcessId(HWND,DWORD*); API short WINAPI GetAsyncKeyState(int); API void WINAPI Sleep(DWORD); API U64 WINAPI GetTickCount64(void); API BOOL WINAPI ReadProcessMemory(HANDLE,const void*,void*,SIZE_T,SIZE_T*); API void* WINAPI VirtualAlloc(void*,SIZE_T,DWORD,DWORD); API BOOL WINAPI VirtualProtect(void*,SIZE_T,DWORD,DWORD*); API BOOL WINAPI FlushInstructionCache(HANDLE,const void*,SIZE_T); API void* WINAPI AddVectoredExceptionHandler(unsigned long,LONG(WINAPI*)(EXCEPTION_POINTERS*)); API HANDLE WINAPI CreateFileW(const WCHAR*,DWORD,DWORD,void*,DWORD,DWORD,HANDLE); API BOOL WINAPI ReadFile(HANDLE,void*,DWORD,DWORD*,void*); API BOOL WINAPI WriteFile(HANDLE,const void*,DWORD,DWORD*,void*);
#endif
