#pragma once
// report1220-13 (user 2026-12-20 「2번은 준비해줘. 다음 배포때 들어갈거야」): why something of ours failed, kept in the release build too. The public build has no
// log, so a failure on a player's PC left nothing to look at. One short line in <game>\AI_TacticsMod\data\fail_notes.txt, only when something
// failed; the installer puts the last lines into a bug report (installer/Report.cs FailNotes), where the player can read them first.
// No path, no name of a person, nothing of the game's state: feature, error code, how many times, module + offset of a fault.
// Never in a path that runs when all is well. Each text once a run, 12 lines a run for each DLL, the file starts over above 16 KB.
#include <windows.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
namespace fail_note {
inline constexpr unsigned kLines=12;inline constexpr LONGLONG kMaxFile=16*1024;
struct State {SRWLOCK lock=SRWLOCK_INIT;unsigned said=0;unsigned long long seen[kLines]={};wchar_t folder[MAX_PATH]={};bool looked=false;};
inline State state;
inline bool folder_locked() {   // beside the DLL this copy is in (every DLL of ours sits in the game folder); never makes AI_TacticsMod itself
    if(!state.looked) {
        state.looked=true;HMODULE self=nullptr;wchar_t path[MAX_PATH];
        if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<const wchar_t *>(&state),&self)) {
            const DWORD n=GetModuleFileNameW(self,path,MAX_PATH);
            wchar_t *slash=n && n<MAX_PATH?wcsrchr(path,L'\\'):nullptr;
            if(slash) {
                *slash=0;
                if(_snwprintf_s(state.folder,MAX_PATH,_TRUNCATE,L"%s\\AI_TacticsMod\\data",path)<0)state.folder[0]=0;
                else CreateDirectoryW(state.folder,nullptr);
            }
        }
    }
    return state.folder[0]!=0;
}
inline void add(const char *what,const char *format,...) {
    if(state.said>=kLines)return;
    char detail[160];va_list list;va_start(list,format);_vsnprintf_s(detail,sizeof(detail),_TRUNCATE,format,list);va_end(list);
    char text[256];_snprintf_s(text,sizeof(text),_TRUNCATE,"%s %s",what,detail);
    for(char *p=text;*p;++p)if(*p<0x20 || *p>0x7E)*p='?';
    unsigned long long h=14695981039346656037ull;for(const char *p=text;*p;++p)h=(h^static_cast<unsigned char>(*p))*1099511628211ull;
    AcquireSRWLockExclusive(&state.lock);
    bool fresh=state.said<kLines;
    for(unsigned i=0;i<state.said && fresh;++i)if(state.seen[i]==h)fresh=false;
    if(fresh && folder_locked()) {
        state.seen[state.said++]=h;
        wchar_t path[MAX_PATH];
        if(_snwprintf_s(path,MAX_PATH,_TRUNCATE,L"%s\\fail_notes.txt",state.folder)>=0) {
            WIN32_FILE_ATTRIBUTE_DATA now{};
            if(GetFileAttributesExW(path,GetFileExInfoStandard,&now) && (now.nFileSizeHigh || now.nFileSizeLow>kMaxFile))DeleteFileW(path);
            HANDLE f=CreateFileW(path,FILE_APPEND_DATA,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(f!=INVALID_HANDLE_VALUE) {
                SYSTEMTIME t;GetLocalTime(&t);char line[320];
                const int n=_snprintf_s(line,sizeof(line),_TRUNCATE,"%04u-%02u-%02u %02u:%02u:%02u %s\r\n",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,text);
                DWORD done=0;if(n>0)WriteFile(f,line,static_cast<DWORD>(n),&done,nullptr);
                CloseHandle(f);
            }
        }
    }
    ReleaseSRWLockExclusive(&state.lock);
}
// __except(fail_note::fault("where",GetExceptionInformation())): writes the code and the place (file name of the module + offset), then handles it.
inline int fault(const char *what,EXCEPTION_POINTERS *info) {
    const EXCEPTION_RECORD *r=info?info->ExceptionRecord:nullptr;
    if(!r || r->ExceptionCode==EXCEPTION_STACK_OVERFLOW)return EXCEPTION_EXECUTE_HANDLER;
    HMODULE at=nullptr;wchar_t path[MAX_PATH]={};const wchar_t *name=L"?";size_t offset=0;
    if(GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<const wchar_t *>(r->ExceptionAddress),&at) && at) {
        offset=static_cast<size_t>(static_cast<const char *>(r->ExceptionAddress)-reinterpret_cast<const char *>(at));
        const DWORD n=GetModuleFileNameW(at,path,MAX_PATH);
        if(n && n<MAX_PATH) {name=wcsrchr(path,L'\\');name=name?name+1:L"?";}
    }
    char file[64];unsigned k=0;for(;name[k] && k<sizeof(file)-1;++k)file[k]=name[k]>0x20 && name[k]<0x7F?static_cast<char>(name[k]):'?';
    file[k]=0;
    add(what,"fault=%08lX at=%s+%zX",r->ExceptionCode,file,offset);
    return EXCEPTION_EXECUTE_HANDLER;
}
}
