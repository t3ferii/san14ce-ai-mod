// Loader order mocks (user exception 2026-11-05): harmless stand-ins for SAN14_Layout.dll and
// SAN14_Convenience.dll that append their call order to layout_order.log next to the DLL.
// MOCK_LAYOUT: SAN14LayoutInitialize / SAN14LayoutPublish. MOCK_LAYOUT_FAIL: Initialize returns false.
// MOCK_EDITOR / MOCK_EDITOR_FAIL (2026-12-02 user exception): SAN14_ScenarioEditor.dll stand-in, SAN14EditorInitialize
// and SAN14EditorAlone (edui1228-16: only without SAN14_Convenience.dll or its start function). MOCK_EDITOR_OLD: an editor before that export.
// MOCK_CONVENIENCE_FAIL: SAN14ConvenienceInitialize says false; MOCK_CONVENIENCE_NOSTART: the DLL has no such function.
// MOCK_HOST / MOCK_HOST_FAIL (2026-12-12): SAN14_Host.dll stand-in, SAN14HostInitialize.
// MOCK_PACKAGE / MOCK_PACKAGE_FAIL / MOCK_PACKAGE_NODESC (refactor stage 2, 2026-12-14): a SAN14F_*.dll feature package stand-in
// (src/package_api.h). start records "package:<own file name>" (FAIL: "package_fail:<name>" and returns false); NODESC exports nothing.
// default (convenience): SAN14ConvenienceInitialize + SAN14TestCalls (the shared loader fixture asks for it).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
static HMODULE self_module;
#ifndef MOCK_PACKAGE_NODESC   // NODESC exports nothing and records nothing; an unused static is C4505 under /W4 /WX (mock flags have no /wd4505)
static void record(const char *line) {
    wchar_t path[MAX_PATH];
    if(!GetModuleFileNameW(self_module,path,MAX_PATH))return;
    wchar_t *slash=wcsrchr(path,L'\\');if(!slash)return;
    if(wcscpy_s(slash+1,MAX_PATH-static_cast<size_t>(slash+1-path),L"layout_order.log"))return;
    HANDLE file=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return;
    DWORD written=0;WriteFile(file,line,static_cast<DWORD>(lstrlenA(line)),&written,nullptr);WriteFile(file,"\r\n",2,&written,nullptr);
    CloseHandle(file);
}
#endif
#if defined(MOCK_LAYOUT) || defined(MOCK_LAYOUT_FAIL)
extern "C" __declspec(dllexport) bool __cdecl SAN14LayoutInitialize(unsigned version) {
    record(version==1?"layout_init":"layout_init_bad_version");
#ifdef MOCK_LAYOUT_FAIL
    return false;
#else
    return version==1;
#endif
}
extern "C" __declspec(dllexport) void __cdecl SAN14LayoutPublish() {record("layout_publish");}
#elif defined(MOCK_EDITOR) || defined(MOCK_EDITOR_FAIL) || defined(MOCK_EDITOR_OLD)
#ifndef MOCK_EDITOR_OLD
extern "C" __declspec(dllexport) unsigned __cdecl SAN14EditorAlone(unsigned version) {record(version==1?"editor_alone":"editor_alone_bad_version");return 1;}
#endif
extern "C" __declspec(dllexport) bool __cdecl SAN14EditorInitialize(unsigned version) {
    record(version==1?"editor_init":"editor_init_bad_version");
#ifdef MOCK_EDITOR_FAIL
    return false;
#else
    return version==1;
#endif
}
#elif defined(MOCK_HOST) || defined(MOCK_HOST_FAIL)
extern "C" __declspec(dllexport) bool __cdecl SAN14HostInitialize(unsigned version) {
    record(version==1?"host_init":"host_init_bad_version");
#ifdef MOCK_HOST_FAIL
    return false;
#else
    return version==1;
#endif
}
#elif defined(MOCK_PACKAGE) || defined(MOCK_PACKAGE_FAIL) || defined(MOCK_PACKAGE_NODESC)
#include <string.h>
#include "../src/package_api.h"
#ifndef MOCK_PACKAGE_NODESC
static bool __cdecl package_start(const San14HostApiV1 *) {
    char line[MAX_PATH+16]="package:";
#ifdef MOCK_PACKAGE_FAIL
    lstrcpyA(line,"package_fail:");
#endif
    char path[MAX_PATH];
    const DWORD length=GetModuleFileNameA(self_module,path,MAX_PATH);
    if(length && length<MAX_PATH) {const char *slash=strrchr(path,'\\');lstrcatA(line,slash?slash+1:path);}
    record(line);
#ifdef MOCK_PACKAGE_FAIL
    return false;
#else
    return true;
#endif
}
static const San14FeatureDescV1 package_desc={sizeof(San14FeatureDescV1),san14_package_abi,"loader-mock",&package_start};
extern "C" __declspec(dllexport) const San14FeatureDescV1 *__cdecl SAN14FeatureDescribe(uint32_t abi) {
    return abi==san14_package_abi?&package_desc:nullptr;
}
#endif
#else
static volatile LONG calls;
#ifdef MOCK_CONVENIENCE_NOSTART
extern "C" __declspec(dllexport) void __cdecl SAN14TestNoStart() {record("no_start");}   // keeps record() used: nothing calls it
#else
extern "C" __declspec(dllexport) bool __cdecl SAN14ConvenienceInitialize(unsigned,const void *) {
    InterlockedIncrement(&calls);record("convenience");
#ifdef MOCK_CONVENIENCE_FAIL
    return false;
#else
    return true;
#endif
}
#endif
extern "C" __declspec(dllexport) unsigned __cdecl SAN14TestCalls() {return static_cast<unsigned>(calls);}
#endif
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)self_module=module;
    return TRUE;
}
