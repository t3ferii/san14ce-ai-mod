// audit1226-12: the switch test's process (tools/switch_image_test.py; design: development/audit_20261226/STRUCTURE.md 4). The process is a copy of
// the unpacked original image under build/ whose entry point calls run() here: the original's code and tables lie at their places, not one line of
// them is started. run() loads our real dinput8.dll, waits until the loader has published every hook, writes which places are no longer the
// original's and who took them, and ends the process. Never installed, never shipped.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
typedef unsigned char Byte;
static Byte *image;static std::wstring folder;static const char *crash_status="crash";
struct Part {unsigned rva,size;bool code,table;std::vector<Byte> was;};
static std::vector<Part> parts;
static std::string narrow(const wchar_t *w) {char b[512]={};WideCharToMultiByte(CP_UTF8,0,w,-1,b,sizeof(b)-1,nullptr,nullptr);return b;}
static std::string module_of(const void *p) {
    HMODULE m=nullptr;if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,static_cast<LPCWSTR>(p),&m))return {};
    if(reinterpret_cast<Byte *>(m)==image)return {};
    wchar_t path[MAX_PATH]={};GetModuleFileNameW(m,path,MAX_PATH);const wchar_t *s=wcsrchr(path,L'\\');return narrow(s?s+1:path);
}
static bool readable(const Byte *p,size_t n) {MEMORY_BASIC_INFORMATION i{};return VirtualQuery(p,&i,sizeof(i)) && i.State==MEM_COMMIT && !(i.Protect&(PAGE_NOACCESS|PAGE_GUARD)) && p+n<=static_cast<Byte *>(i.BaseAddress)+i.RegionSize;}
static const Byte *landed;   // where the last owner() ended: a function of one of our DLLs
static std::string owner(const Byte *p) {   // who a jump or a call leads to, through the small pieces of code between
    for(int hop=0;hop<8 && p;++hop) {
        const std::string m=module_of(p);if(!m.empty()) {landed=p;return m;}
        if(!readable(p,16))return {};
        int32_t d=0;
        if(*p==0xE9 || *p==0xE8) {memcpy(&d,p+1,4);p=p+5+d;continue;}
        if(p[0]==0xFF && (p[1]==0x25 || p[1]==0x15)) {memcpy(&d,p+2,4);const Byte *at=p+6+d;if(!readable(at,8))return {};memcpy(&p,at,8);continue;}
        if((p[0]==0x48 || p[0]==0x49) && p[1]>=0xB8 && p[1]<=0xBF) {memcpy(&p,p+2,8);continue;}
        return {};
    }
    return {};
}
struct Site {unsigned rva,part;std::string who;unsigned at;};   // at: the place in who (tools/check_hook_shapes.py names it by the .map)
static unsigned place_in(const Byte *p) {HMODULE m=nullptr;return p && GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(p),&m)?static_cast<unsigned>(p-reinterpret_cast<Byte *>(m)):0u;}
static std::vector<Site> diff() {
    std::vector<Site> out;
    for(unsigned n=0;n<parts.size();++n) {
        const Part &q=parts[n];const Byte *now=image+q.rva;unsigned last=~0u;
        for(unsigned page=0;page<q.size;page+=4096) {
            const unsigned end=std::min(q.size,page+4096);if(!memcmp(now+page,&q.was[page],end-page))continue;
            for(unsigned i=page;i<end;++i) {
                if(now[i]==q.was[i])continue;
                unsigned at=i;
                if(q.table)at&=~7u;   // a slot of a table: eight bytes
                else for(unsigned back=1;back<=4 && back<=i;++back)if(q.was[i-back]==now[i-back] && (now[i-back]==0xE8 || now[i-back]==0xE9)) {   // a call that leads elsewhere: its own place, not its first other byte
                    int32_t d=0;memcpy(&d,now+i-back+1,4);if(!owner(now+i-back+5+d).empty()) {at=i-back;break;}
                }
                if(last!=~0u && i-last<=(q.table?0u:6u) && !out.empty() && out.back().part==n) {last=i;continue;}
                if(q.table && !out.empty() && out.back().part==n && out.back().rva==q.rva+at) {last=i;continue;}
                const Byte *to=nullptr;if(q.table)memcpy(&to,now+at,8);
                landed=nullptr;std::string who=q.table?(to && readable(to,1)?owner(to):std::string()):owner(now+at);
                const unsigned place=who.empty()?0u:place_in(landed);out.push_back({q.rva+at,n,std::move(who),place});last=i;
            }
        }
    }
    return out;
}
static std::string text_of(const std::wstring &path) {
    HANDLE h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr);if(h==INVALID_HANDLE_VALUE)return {};
    std::string s(1u<<16,'\0');DWORD n=0;ReadFile(h,&s[0],static_cast<DWORD>(s.size()),&n,nullptr);CloseHandle(h);s.resize(n);return s;
}
static void finish(const char *status,const std::string &more,const std::vector<Site> &sites) {
    std::string o="{\"status\":\"";o+=status;o+="\","+more+"\"sites\":[";char b[160];
    for(size_t i=0;i<sites.size();++i) {_snprintf_s(b,sizeof(b),_TRUNCATE,"%s[%u,%u,\"%s\",%u]",i?",":"",sites[i].rva,sites[i].part,sites[i].who.c_str(),sites[i].at);o+=b;}
    o+="]}";const std::wstring path=folder+L"\\out.json";HANDLE h=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,0,nullptr);
    if(h!=INVALID_HANDLE_VALUE) {DWORD n=0;WriteFile(h,o.data(),static_cast<DWORD>(o.size()),&n,nullptr);CloseHandle(h);}
    TerminateProcess(GetCurrentProcess(),strcmp(status,"ok")?1u:0u);
}
static LONG WINAPI fell(EXCEPTION_POINTERS *e) {
    const std::string m=module_of(e->ExceptionRecord->ExceptionAddress);char b[240];HMODULE at=nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,static_cast<LPCWSTR>(e->ExceptionRecord->ExceptionAddress),&at);
    _snprintf_s(b,sizeof(b),_TRUNCATE,"\"code\":\"%08lX\",\"module\":\"%s\",\"offset\":\"%llX\",",e->ExceptionRecord->ExceptionCode,m.empty()?"image":m.c_str(),static_cast<unsigned long long>(static_cast<Byte *>(e->ExceptionRecord->ExceptionAddress)-reinterpret_cast<Byte *>(at)));
    finish(crash_status,b,{});return EXCEPTION_EXECUTE_HANDLER;
}
static void block_places() {   // block.txt: places another mod is said to have taken first: a jump to itself stands there
    const std::string s=text_of(folder+L"\\block.txt");const char *p=s.c_str();
    while(*p) {
        char *e=nullptr;const unsigned long v=strtoul(p,&e,16);if(e==p)break;
        p=e;while(*p=='\n' || *p=='\r' || *p==' ')++p;
        for(Part &q:parts)if(v>=q.rva && v+8<=q.rva+q.size) {   // it counts as the image's own from now on
            static Byte other[16]={0xE9,0,0,0,0,0x90,0x90,0x90};Byte put[8];if(q.table) {const Byte *o=other;memcpy(put,&o,8);} else memcpy(put,other,8);
            DWORD old=0;VirtualProtect(image+v,8,PAGE_EXECUTE_READWRITE,&old);memcpy(image+v,put,8);VirtualProtect(image+v,8,old,&old);memcpy(&q.was[v-q.rva],put,8);
        }
    }
}
#include "../src/host_api.h"
#include "original_bench_part.h"
extern "C" __declspec(dllexport) void run() {
    SetErrorMode(SEM_FAILCRITICALERRORS|SEM_NOGPFAULTERRORBOX|SEM_NOOPENFILEERRORBOX);SetUnhandledExceptionFilter(&fell);
    image=reinterpret_cast<Byte *>(GetModuleHandleW(nullptr));wchar_t path[MAX_PATH]={};GetModuleFileNameW(nullptr,path,MAX_PATH);*wcsrchr(path,L'\\')=0;folder=path;
    const auto *pe=reinterpret_cast<IMAGE_NT_HEADERS64 *>(image+reinterpret_cast<IMAGE_DOS_HEADER *>(image)->e_lfanew);const IMAGE_SECTION_HEADER *s=IMAGE_FIRST_SECTION(pe);
    for(unsigned i=0;i<pe->FileHeader.NumberOfSections;++i) {
        char name[9]={};memcpy(name,s[i].Name,8);const bool code=!strcmp(name,".text"),table=!strcmp(name,".rdata");if(!code && !table)continue;
        Part q{s[i].VirtualAddress,s[i].Misc.VirtualSize,code,table,{}};q.was.assign(image+q.rva,image+q.rva+q.size);parts.push_back(std::move(q));
    }
    block_places();const bool bench_run=bench::wanted();if(bench_run)bench::before_mod();
    if(bench_run && GetFileAttributesW((folder+L"\\dinput8.dll").c_str())==INVALID_FILE_ATTRIBUTES) {bench::start(0);return;}   // the original alone
    const DWORD begun=GetTickCount();if(!LoadLibraryW((folder+L"\\dinput8.dll").c_str())) {finish("no_loader","",{});return;}
    const std::wstring state=folder+L"\\AI_TacticsMod\\data\\start_state.txt";const char *status="timeout";size_t before=~size_t{0};unsigned calm=0;
    for(;GetTickCount()-begun<45000;Sleep(150)) {
        const std::string t=text_of(state);
        const auto has=[&t](const char *w){return t.find(w)!=std::string::npos;};
        // the last line of every way out of module_loader.cpp initialize_modules; "editor ready=0" alone is not one while the AI groups are on
        const bool done=has("hooks now") || has("ai=0 editor=0") || (has("layout loaded=") && !has("layout loaded=1 ready=1") && has("convenience started=")) ||
            (has("ai=0 editor=1") && has("editor ready=0")) || (has("stopped ") && has("editor ready=0"));
        if(!done)continue;
        const size_t n=diff().size();calm=n==before?calm+1:0;before=n;if(calm>=3) {status="ok";break;}   // no more change for almost half a second
    }
    if(bench_run && !strcmp(status,"ok")) {bench::start(GetTickCount()-begun);return;}
    char b[96];_snprintf_s(b,sizeof(b),_TRUNCATE,"\"ms\":%lu,",GetTickCount()-begun);finish(status,b,diff());
}
BOOL WINAPI DllMain(HINSTANCE,DWORD,LPVOID) {return TRUE;}
