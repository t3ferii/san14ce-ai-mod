#pragma once
// Feature package DLL names (refactor stage 1.5, 2026-12-14; docs/PACKAGE_RULES.md): SAN14F_<id>.dll. Code that trusts one of our DLLs by
// its file name (ai_trace's mod hooks, path_fast's caller ranges) takes a package only when it sits in the same folder as the module
// asking (a same-named DLL elsewhere stays foreign). Layout keeps its own copy (native_layout_core.inl is_package_dll): its whitelist
// rows stay with the three fixed names whatever this file says.
#include <windows.h>
#include <wchar.h>
namespace package_names {
inline bool is_package(const wchar_t *name) {
    const size_t n=name?wcslen(name):0;
    return n>11 && !_wcsnicmp(name,L"SAN14F_",7) && !_wcsicmp(name+n-4,L".dll");
}
// path: a module's full file name. True when its folder is the folder of `module`'s own file.
inline bool beside(const wchar_t *path,HMODULE module) {
    wchar_t own[MAX_PATH];
    const DWORD length=module?GetModuleFileNameW(module,own,MAX_PATH):0;
    if(!length || length>=MAX_PATH || !path)return false;
    const wchar_t *a=wcsrchr(own,L'\\'),*b=wcsrchr(path,L'\\');
    return a && b && a-own==b-path && !_wcsnicmp(own,path,static_cast<size_t>(a-own));
}
}
