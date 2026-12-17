#pragma once
// [hire_editor] of 기능설정.ini as a hire_model::Config, read again when a settings save moved the shared generation. Used by
// SAN14F_hire.dll (the rules, the editor) and by the 전선 고용 selection (native_ai_nodes.inl); each DLL keeps its own copy of the file.
#include <windows.h>
#include "hire_model.h"
#include "settings_live_signal.h"
namespace hire_settings {
inline constexpr wchar_t kSection[]=L"hire_editor";
inline SRWLOCK lock=SRWLOCK_INIT;
inline hire_model::Config current;
inline LONG seen=-1;
inline std::wstring value(const wchar_t *path,const wchar_t *key) {
    std::wstring s(32768,L'\0');
    s.resize(GetPrivateProfileStringW(kSection,key,L"",&s[0],static_cast<DWORD>(s.size()),path));
    return s;
}
inline hire_model::Config load(const wchar_t *path) {
    const hire_model::Text t{value(path,L"count"),value(path,L"traits_on"),value(path,L"traits_off"),value(path,L"traits_prob"),value(path,L"stats")};
    return hire_model::read(t,GetPrivateProfileIntW(kSection,L"resign",1,path)!=0);
}
inline bool save(const wchar_t *path,const hire_model::Config &c) {
    const hire_model::Text t=hire_model::write(c);
    const struct {const wchar_t *key;const wchar_t *text;} rows[]={{L"count",t.count.c_str()},{L"traits_on",t.on.c_str()},{L"traits_off",t.off.c_str()},
        {L"traits_prob",t.prob.c_str()},{L"stats",t.stats.c_str()},{L"resign",c.resign?L"1":L"0"}};
    bool ok=true;
    for(const auto &r:rows)ok=WritePrivateProfileStringW(kSection,r.key,r.text,path)!=0 && ok;
    return ok;
}
inline hire_model::Config get() {
    const LONG now=settings_live_signal::read();
    AcquireSRWLockExclusive(&lock);
    if(seen!=now) {
        wchar_t path[MAX_PATH];
        if(mod_ini_path(path,L"기능설정.ini"))current=load(path);
        seen=now;
    }
    const hire_model::Config c=current;
    ReleaseSRWLockExclusive(&lock);
    return c;
}
}
