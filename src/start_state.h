#pragma once
// report1222-10 (user 2026-12-22 「훅이 걸리는지 안걸리는지 그것도 로그에 넣어서 제보할때 첨부하게하면 좋을거같아」): how far the mod came up in the last run, kept in the
// release build too. fail_notes.txt says only what failed and nothing when a DLL never loaded; this one is written at every start:
// <game>\AI_TacticsMod\data\start_state.txt, started over by the loader (begin), then a few lines from the loader (which DLLs came up),
// Layout (how many hooks are in, whose were refused and why) and Convenience (features taken out at the start, the title rows).
// The installer puts it into a bug report (installer/Report.cs StartState). Plain ASCII, no path, no name of a person, no state of the game.
#include "fail_note.h"
namespace start_state {
inline constexpr unsigned kLines=48;   // for each DLL
inline volatile LONG written=0;
inline bool put(const char *line,DWORD how) {
    AcquireSRWLockExclusive(&fail_note::state.lock);
    wchar_t path[MAX_PATH];bool ok=false;
    if(fail_note::folder_locked() && _snwprintf_s(path,MAX_PATH,_TRUNCATE,L"%s\\start_state.txt",fail_note::state.folder)>=0) {
        HANDLE f=CreateFileW(path,how==CREATE_ALWAYS?GENERIC_WRITE:FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,how,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f!=INVALID_HANDLE_VALUE) {DWORD done=0;ok=WriteFile(f,line,static_cast<DWORD>(strlen(line)),&done,nullptr)!=0;CloseHandle(f);}
    }
    ReleaseSRWLockExclusive(&fail_note::state.lock);
    return ok;
}
inline void begin() {   // the loader, once a run
    SYSTEMTIME t;GetLocalTime(&t);char line[80];
    _snprintf_s(line,sizeof(line),_TRUNCATE,"%04u-%02u-%02u %02u:%02u:%02u start\r\n",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond);
    put(line,CREATE_ALWAYS);
}
inline void add(const char *format,...) {
    if(InterlockedIncrement(&written)>static_cast<LONG>(kLines))return;
    char text[200];va_list list;va_start(list,format);_vsnprintf_s(text,sizeof(text),_TRUNCATE,format,list);va_end(list);
    for(char *p=text;*p;++p)if(*p<0x20 || *p>0x7E)*p='?';
    char line[204];_snprintf_s(line,sizeof(line),_TRUNCATE,"%s\r\n",text);
    put(line,OPEN_ALWAYS);
}
}
