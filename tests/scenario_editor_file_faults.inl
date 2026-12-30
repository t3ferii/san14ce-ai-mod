// edui1227-35 (user 2026-12-27 「돌려 극한조건까지 전부 다」): the four calls that change a file, so that a check can let any one of them fail, or everything from one on
// (the program is gone in the middle). Included by scenario_editor_panel_harness.cpp before the editor's own code; the checks are in scenario_editor_storage_checks.inl.
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#include <wchar.h>
namespace file_faults {
enum How:unsigned {None=0,One,From};
static volatile LONG how,at,calls;static wchar_t unread[64];static volatile LONG refused_reads;   // unread: a part of a path that nobody can open now (another program holds it)
static bool fails() {const LONG n=InterlockedIncrement(&calls),h=how;return (h==One && n==at) || (h==From && n>=at);}
static HANDLE WINAPI create(LPCWSTR p,DWORD access,DWORD share,LPSECURITY_ATTRIBUTES s,DWORD d,DWORD f,HANDLE t) {
    if(access&GENERIC_WRITE) {if(fails()) {SetLastError(ERROR_WRITE_PROTECT);return INVALID_HANDLE_VALUE;}}
    else if(unread[0] && wcsstr(p,unread) && GetFileAttributesW(p)!=INVALID_FILE_ATTRIBUTES) {InterlockedIncrement(&refused_reads);SetLastError(ERROR_SHARING_VIOLATION);return INVALID_HANDLE_VALUE;}
    return CreateFileW(p,access,share,s,d,f,t);
}
static BOOL WINAPI write(HANDLE h,LPCVOID b,DWORD n,LPDWORD wrote,LPOVERLAPPED o) {
    if(fails()) {DWORD half=0;WriteFile(h,b,n/2,&half,o);if(wrote)*wrote=half;SetLastError(ERROR_DISK_FULL);return FALSE;}   // a full disk takes a part
    return WriteFile(h,b,n,wrote,o);
}
static BOOL WINAPI move(LPCWSTR a,LPCWSTR b,DWORD f) {if(fails()) {SetLastError(ERROR_WRITE_PROTECT);return FALSE;}return MoveFileExW(a,b,f);}
static BOOL WINAPI remove(LPCWSTR a) {if(GetFileAttributesW(a)!=INVALID_FILE_ATTRIBUTES && fails()) {SetLastError(ERROR_WRITE_PROTECT);return FALSE;}return DeleteFileW(a);}
static void set(unsigned h=None,unsigned n=0) {calls=0;at=static_cast<LONG>(n);how=static_cast<LONG>(h);}
}
#undef CreateFile
#undef MoveFileEx
#undef DeleteFile
#define CreateFileW file_faults::create
#define WriteFile file_faults::write
#define MoveFileExW file_faults::move
#define DeleteFileW file_faults::remove
