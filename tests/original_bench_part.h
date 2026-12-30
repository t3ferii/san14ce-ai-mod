// audit1226-15: the bench (docs/ORIGINAL_BENCH.md; tools/original_bench.py writes bench.txt and reads out.json). In the process of switch_image_host.cpp,
// after our real DLLs have published their hooks (or with none of them: the original), the state of a game is laid over the image and the original's own
// machine code runs on it: "call this function with these arguments". The answer and every byte that changed are written down, and the state is put back.
// One thread, no window, no file of the game: what the original asks of Windows is answered by the few functions below, the rest by 0 (counted).
#pragma once
#include <map>
extern "C" unsigned long _tls_index;
namespace bench {
struct Run {Byte *at;size_t size;std::vector<Byte> kept;bool watched;};   // a stretch of the game's memory: the image's data, the world file's pages
static std::vector<Run> runs;static std::vector<Byte> file_data;static unsigned data_rva,data_size;
static __declspec(thread) int tls_block[128]={1,0,0,0,static_cast<int>(0x80000000)};   // the statics' guards read [TLS block + 0x10]: nothing is made yet, the original makes it
struct Missing {std::string name;volatile LONG *count;};static std::vector<Missing> missing;static Byte *stubs;static size_t stub_used;
static bool ours(const void *p) {for(const Run &r:runs)if(p>=r.at && p<r.at+r.size)return true;return false;}
// ---- what the original asks of Windows
static LPVOID WINAPI heap_alloc(HANDLE,DWORD f,SIZE_T n) {return HeapAlloc(GetProcessHeap(),f&HEAP_ZERO_MEMORY,n);}
static BOOL WINAPI heap_free(HANDLE,DWORD,LPVOID p) {return !p || ours(p) || HeapFree(GetProcessHeap(),0,p);}
static LPVOID WINAPI heap_realloc(HANDLE,DWORD f,LPVOID p,SIZE_T n) {if(!p || ours(p)) {LPVOID q=HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,n);if(q && p)memcpy(q,p,n);return q;}return HeapReAlloc(GetProcessHeap(),f&HEAP_ZERO_MEMORY,p,n);}
static void *__cdecl crt_malloc(size_t n) {return HeapAlloc(GetProcessHeap(),0,n?n:1);}
static void *__cdecl crt_calloc(size_t a,size_t b) {return HeapAlloc(GetProcessHeap(),HEAP_ZERO_MEMORY,a*b?a*b:1);}
static void __cdecl crt_free(void *p) {heap_free(nullptr,0,p);}
static void *__cdecl crt_realloc(void *p,size_t n) {return heap_realloc(nullptr,0,p,n);}
static void WINAPI nothing(void *) {}
static BOOL WINAPI yes(void *) {return TRUE;}
static int __cdecl zero(void *) {return 0;}
static Byte *trap(const std::string &name) {
    Byte *p=stubs+stub_used;volatile LONG *n=reinterpret_cast<volatile LONG *>(p+24);stub_used+=32;
    static const Byte code[]={0x48,0xB8,0,0,0,0,0,0,0,0,0xFF,0x00,0x33,0xC0,0xC3};memcpy(p,code,sizeof(code));memcpy(p+2,&n,8);missing.push_back({name,n});return p;
}
static bool safe(const std::string &dll,const std::string &name) {
    static const char *const never[]={"open","remove","rename","unlink","system","exit","abort","terminate","exec","spawn","mkdir","rmdir","write","fput","File","Process","Thread","Library","Window","Message","Debug","Exception"};
    static const char *const kernel[]={"QueryPerformance","GetTickCount","GetSystemTime","GetLocalTime","GetCurrentThreadId","GetCurrentProcessId","MultiByteToWideChar","WideCharToMultiByte","TlsGetValue","TlsSetValue","SList","GetLastError","SetLastError","EncodePointer","DecodePointer","lstr","CompareString","LCMapString","Rtl","RaiseException","IsProcessorFeaturePresent"};
    if(dll=="kernel32.dll") {for(const char *k:kernel)if(name.find(k)!=std::string::npos)return true;return false;}
    if(dll.rfind("vcruntime140",0)==0)return true;
    if(dll.rfind("api-ms-win-crt-",0) && dll.rfind("msvcp140",0))return false;
    for(const char *n:never)if(name.find(n)!=std::string::npos)return false;
    return true;
}
static void imports() {   // imports.txt: "<rva of the slot> <dll> <name>" a line, read from the original's own import table
    static const std::map<std::string,void *> own={{"HeapAlloc",&heap_alloc},{"HeapFree",&heap_free},{"HeapReAlloc",&heap_realloc},{"malloc",&crt_malloc},{"calloc",&crt_calloc},{"free",&crt_free},{"realloc",&crt_realloc},
        {"EnterCriticalSection",&nothing},{"LeaveCriticalSection",&nothing},{"DeleteCriticalSection",&nothing},{"InitializeCriticalSection",&nothing},{"TryEnterCriticalSection",&yes},{"InitializeCriticalSectionAndSpinCount",&yes},
        {"AcquireSRWLockExclusive",&nothing},{"ReleaseSRWLockExclusive",&nothing},{"AcquireSRWLockShared",&nothing},{"ReleaseSRWLockShared",&nothing},{"Sleep",&nothing},{"SwitchToThread",&yes},
        {"_Mtx_lock",&zero},{"_Mtx_unlock",&zero},{"_Mtx_trylock",&zero},{"_Mtx_init_in_situ",&zero},{"_Mtx_destroy_in_situ",&zero},{"_Cnd_broadcast",&zero},{"_Cnd_signal",&zero}};
    std::string t;{HANDLE h=CreateFileW((folder+L"\\imports.txt").c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);if(h==INVALID_HANDLE_VALUE)return;t.assign(GetFileSize(h,nullptr),'\0');DWORD n=0;ReadFile(h,&t[0],static_cast<DWORD>(t.size()),&n,nullptr);CloseHandle(h);}
    stubs=static_cast<Byte *>(VirtualAlloc(nullptr,1u<<17,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE));
    for(size_t at=0;at<t.size();) {
        const size_t end=std::min(t.find('\n',at),t.size());char dll[128]={},name[512]={};unsigned slot=0;
        const int got=sscanf_s(t.substr(at,end-at).c_str(),"%x %127s %511s",&slot,dll,128u,name,512u);
        if(got==2 && !strcmp(dll,"tls")) {const unsigned long n=_tls_index;memcpy(image+slot,&n,4);}   // the original's thread data: our block
        else if(got==3) {
            void *to=nullptr;const auto o=own.find(name);if(o!=own.end())to=o->second;
            if(!to && safe(dll,name)) {wchar_t w[128]={};for(unsigned i=0;dll[i] && i<127;++i)w[i]=static_cast<unsigned char>(dll[i]);if(HMODULE m=LoadLibraryExW(w,nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32))to=reinterpret_cast<void *>(GetProcAddress(m,name));}
            if(!to && stub_used+32<=(1u<<17))to=trap(std::string(dll)+"!"+name);
            DWORD old=0;VirtualProtect(image+slot,8,PAGE_READWRITE,&old);memcpy(image+slot,&to,8);VirtualProtect(image+slot,8,old,&old);
        }
        at=end+1;
    }
}
// ---- the state of a game
static Byte *arena,*arena_kept;
static void *__fastcall arena_new(size_t n) {if(!arena)return nullptr;Byte *p=arena;arena+=(n+31)&~size_t{15};return arena<reinterpret_cast<Byte *>(0x610000000000ull)+0x1000000?p:nullptr;}
static void __fastcall arena_delete(void *) {}
static void before_mod() {   // the image's data as the file has it: a word our DLLs change is theirs, a word the world file changes is the game's
    const auto *pe=reinterpret_cast<IMAGE_NT_HEADERS64 *>(image+reinterpret_cast<IMAGE_DOS_HEADER *>(image)->e_lfanew);const IMAGE_SECTION_HEADER *s=IMAGE_FIRST_SECTION(pe);
    for(unsigned i=0;i<pe->FileHeader.NumberOfSections;++i)if(!strncmp(reinterpret_cast<const char *>(s[i].Name),".data",8)) {data_rva=s[i].VirtualAddress;data_size=s[i].Misc.VirtualSize;file_data.assign(image+data_rva,image+data_rva+data_size);}
}
static bool world(const std::string &path) {   // page number, 4096 bytes; the addresses of the original
    std::wstring w(MultiByteToWideChar(CP_UTF8,0,path.c_str(),-1,nullptr,0),L'\0');MultiByteToWideChar(CP_UTF8,0,path.c_str(),-1,&w[0],static_cast<int>(w.size()));
    HANDLE h=CreateFileW(w.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);if(h==INVALID_HANDLE_VALUE)return false;
    std::vector<Byte> d(GetFileSize(h,nullptr));DWORD n=0;const bool read=ReadFile(h,d.data(),static_cast<DWORD>(d.size()),&n,nullptr) && n==d.size();CloseHandle(h);if(!read)return false;
    const uint64_t base=reinterpret_cast<uint64_t>(image);std::vector<std::pair<uint64_t,const Byte *>> pages;
    for(size_t o=0;o+4104<=d.size();o+=4104) {uint64_t p;memcpy(&p,&d[o],8);pages.push_back({p<<12,&d[o+8]});}
    std::sort(pages.begin(),pages.end());
    std::vector<std::pair<uint64_t,uint64_t>> pieces;   // whole pieces of 64 KB, as Windows gives them; neighbours together
    for(const auto &p:pages) {
        if(p.first>=base && p.first<base+0x10000000) {
            const uint64_t rva=p.first-base;if(rva<data_rva || rva+4096>data_rva+data_size)continue;
            for(unsigned i=0;i<4096;i+=8)if(memcmp(p.second+i,&file_data[static_cast<size_t>(rva-data_rva)+i],8))memcpy(image+rva+i,p.second+i,8);
            continue;
        }
        const uint64_t begin=p.first&~0xFFFFull;
        if(pieces.empty() || begin>pieces.back().second)pieces.push_back({begin,begin+0x10000});else pieces.back().second=std::max(pieces.back().second,begin+0x10000);
    }
    for(const auto &p:pieces) {
        Byte *to=static_cast<Byte *>(VirtualAlloc(reinterpret_cast<void *>(p.first),static_cast<SIZE_T>(p.second-p.first),MEM_RESERVE|MEM_COMMIT|MEM_WRITE_WATCH,PAGE_READWRITE));if(!to)return false;
        runs.push_back({to,static_cast<size_t>(p.second-p.first),{},true});
    }
    if(Byte *to=static_cast<Byte *>(VirtualAlloc(reinterpret_cast<void *>(0x600000000000ull),0x10000,MEM_RESERVE|MEM_COMMIT|MEM_WRITE_WATCH,PAGE_READWRITE)))runs.push_back({to,0x10000,{},true});else return false;   // for the test's own objects
    arena=static_cast<Byte *>(VirtualAlloc(reinterpret_cast<void *>(0x610000000000ull),0x1000000,MEM_RESERVE|MEM_COMMIT|MEM_WRITE_WATCH,PAGE_READWRITE));if(!arena)return false;runs.push_back({arena,0x1000000,{},true});
    for(const auto &p:pages)if(p.first<base || p.first>=base+0x10000000)memcpy(reinterpret_cast<void *>(p.first),p.second,4096);
    return !runs.empty();
}
static void keep() {   // the state every call begins with
    if(runs.empty() || runs[0].at!=image+data_rva)runs.insert(runs.begin(),{image+data_rva,data_size,{},false});
    arena_kept=arena;
    for(Run &r:runs) {r.kept.assign(r.at,r.at+r.size);if(r.watched)ResetWriteWatch(r.at,r.size);}
}
struct Change {uint64_t at;uint64_t was,now;};
static std::vector<Change> back(bool restore) {   // what is different from it, eight bytes at a time
    std::vector<Change> out;static std::vector<void *> dirty;
    const auto page=[&](Run &r,size_t o) {
        const size_t n=std::min<size_t>(4096,r.size-o);Byte *now=r.at+o,*was=&r.kept[o];if(!memcmp(now,was,n))return;
        for(size_t i=0;i+8<=n;i+=8)if(memcmp(now+i,was+i,8)) {Change c;c.at=reinterpret_cast<uint64_t>(now+i);memcpy(&c.was,was+i,8);memcpy(&c.now,now+i,8);out.push_back(c);}
        if(restore)memcpy(now,was,n);
    };
    for(Run &r:runs) {
        if(!r.watched) {for(size_t o=0;o<r.size;o+=4096)page(r,o);continue;}
        dirty.resize(r.size/4096);ULONG_PTR n=dirty.size();ULONG each=0;if(GetWriteWatch(0,r.at,r.size,dirty.data(),&n,&each))continue;
        for(ULONG_PTR i=0;i<n;++i)page(r,static_cast<size_t>(static_cast<Byte *>(dirty[i])-r.at));
        if(restore)ResetWriteWatch(r.at,r.size);
    }
    return out;
}
// ---- a call: eight arguments, whole numbers and floats at their places, rax and xmm0 back
static Byte *thunk;
static void make_thunk() {
    static const Byte code[]={0x53,0x56,0x48,0x83,0xEC,0x48,0x4C,0x89,0xC3,0x48,0x89,0xC8,0x48,0x89,0xD6,0x4C,0x8B,0x56,0x20,0x4C,0x89,0x54,0x24,0x20,0x4C,0x8B,0x56,0x28,0x4C,0x89,0x54,0x24,0x28,
        0x4C,0x8B,0x56,0x30,0x4C,0x89,0x54,0x24,0x30,0x4C,0x8B,0x56,0x38,0x4C,0x89,0x54,0x24,0x38,0x48,0x8B,0x0E,0x48,0x8B,0x56,0x08,0x4C,0x8B,0x46,0x10,0x4C,0x8B,0x4E,0x18,
        0x66,0x48,0x0F,0x6E,0xC1,0x66,0x48,0x0F,0x6E,0xCA,0x66,0x49,0x0F,0x6E,0xD0,0x66,0x49,0x0F,0x6E,0xD9,0xFF,0xD0,0x48,0x89,0x03,0x66,0x0F,0xD6,0x43,0x08,0x48,0x83,0xC4,0x48,0x5E,0x5B,0xC3};
    static const Byte unwind[]={1,6,3,0,0x06,0x82,0x02,0x60,0x01,0x30,0,0};
    thunk=static_cast<Byte *>(VirtualAlloc(nullptr,4096,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE));memcpy(thunk,code,sizeof(code));memcpy(thunk+512,unwind,sizeof(unwind));
    auto *row=reinterpret_cast<RUNTIME_FUNCTION *>(thunk+1024);row->BeginAddress=0;row->EndAddress=sizeof(code);row->UnwindData=512;RtlAddFunctionTable(row,1,reinterpret_cast<DWORD64>(thunk));
}
struct Fault {DWORD code;uint64_t at,data;};static Fault fault;static CONTEXT home;static volatile bool fell_down;static volatile DWORD in_call;
static int seen(EXCEPTION_POINTERS *e) {const auto *r=e->ExceptionRecord;fault={r->ExceptionCode,reinterpret_cast<uint64_t>(r->ExceptionAddress),r->NumberParameters>1?static_cast<uint64_t>(r->ExceptionInformation[1]):0};return EXCEPTION_EXECUTE_HANDLER;}
#pragma optimize("",off)
// What the calls before it left on the stack below is wiped: the original copies whole records with holes in them it never fills, and what lay there differed now and then on a busy computer
// (facing_taken day_0, edui1228-33).
static __declspec(noinline) void wipe() {char below[0x30000];SecureZeroMemory(below,sizeof(below));}
static bool call(void *f,const uint64_t *args,uint64_t *out) {
    // A fault in the original's own code comes straight back here (first_seen): the handlers of its C runtime need a start-up that never ran.
    fault={};fell_down=false;RtlCaptureContext(&home);if(fell_down)return false;
    // The same place of the stack in every process: what the original leaves lying in its lists can then be compared.
    volatile char here=0;const size_t pad=reinterpret_cast<uintptr_t>(&here)&0x7FF0;volatile char *space=static_cast<volatile char *>(_alloca(pad+64));space[0]=here;wipe();
    in_call=GetCurrentThreadId();
    __try {reinterpret_cast<void(*)(void *,const uint64_t *,uint64_t *)>(thunk)(f,args,out);in_call=0;return true;} __except(seen(GetExceptionInformation())) {in_call=0;return false;}
}
#pragma optimize("",on)
static volatile LONG calling;static std::string running;
static LONG WINAPI first_seen(EXCEPTION_POINTERS *e) {   // every fault at the moment it happens, also one that ends the process before anybody can write it down
    static LONG n;const auto *r=e->ExceptionRecord;const Byte *at=static_cast<const Byte *>(r->ExceptionAddress);
    const bool original=in_call==GetCurrentThreadId() && at>=image && at<image+0x3000000;
    if(original && fault.code==0) {fault={r->ExceptionCode,reinterpret_cast<uint64_t>(at),r->NumberParameters>1?static_cast<uint64_t>(r->ExceptionInformation[1]):0};}
    if(InterlockedIncrement(&n)>40) {if(!original)return EXCEPTION_CONTINUE_SEARCH;fell_down=true;in_call=0;*e->ContextRecord=home;return EXCEPTION_CONTINUE_EXECUTION;}
    char b[320];const auto *c=e->ContextRecord;
    const int k=_snprintf_s(b,sizeof(b),_TRUNCATE,"%s %08lX at %llX data %llX rsp %llX caller %llX\n",running.c_str(),r->ExceptionCode,reinterpret_cast<uint64_t>(r->ExceptionAddress),r->NumberParameters>1?static_cast<uint64_t>(r->ExceptionInformation[1]):0ull,c->Rsp,readable(reinterpret_cast<Byte *>(c->Rsp),8)?*reinterpret_cast<uint64_t *>(c->Rsp):0ull);
    HANDLE h=CreateFileW((folder+L"\\faults.txt").c_str(),FILE_APPEND_DATA,FILE_SHARE_READ,nullptr,OPEN_ALWAYS,0,nullptr);if(h!=INVALID_HANDLE_VALUE) {DWORD w=0;WriteFile(h,b,static_cast<DWORD>(k),&w,nullptr);CloseHandle(h);}
    if(!original)return EXCEPTION_CONTINUE_SEARCH;
    fell_down=true;in_call=0;*e->ContextRecord=home;return EXCEPTION_CONTINUE_EXECUTION;
}
static DWORD WINAPI watchdog(void *) {for(LONG last=-1;;) {Sleep(8000);const LONG n=calling;if(n && n==last) {finish("bench_timeout","\"in\":\""+running+"\",",{});return 0;}last=n;}}
// traits1227: a table one of our DLLs offers on the Host broker ("service <name> <version>"). After it a number may be written "s+30" (a place in the table) or
// "*s+30+1A0" (what stands at that place, and 1A0 more). No such table (the original alone, the switch off) = the line is left out, a call answers 0.
static const Byte *service;
static bool number_of(const std::string &x,uint64_t &out) {
    const bool deep=!x.empty() && x[0]=='*';const char *p=x.c_str()+(deep?1:0);if(*p!='s') {out=_strtoui64(p,nullptr,16);return true;}
    if(!service)return false;
    char *end=nullptr;++p;const uint64_t a=*p=='+'?_strtoui64(p+1,&end,16):0,b=end && *end=='+'?_strtoui64(end+1,nullptr,16):0;
    out=deep?*reinterpret_cast<const uint64_t *>(service+a)+b:reinterpret_cast<uint64_t>(service)+a+b;return true;
}
static void find_service(const std::string &name,unsigned version) {
    service=nullptr;const HMODULE m=GetModuleHandleW(L"SAN14_Host.dll");if(!m)return;
    const auto get=reinterpret_cast<const San14HostApiV1 *(__cdecl *)(uint32_t)>(GetProcAddress(m,"SAN14HostGetApi"));const San14HostApiV1 *api=get?get(san14_host_abi):nullptr;uint32_t size=0;
    if(api && api->svc_get)service=static_cast<const Byte *>(api->svc_get(name.c_str(),version,&size));
}
static std::string perform(const std::string &t) {   // the lines of bench.txt
    std::string o;char b[256];LONG number=0;bool any=false;
    for(size_t at=0;at<t.size();) {
        const size_t end=std::min(t.find('\n',at),t.size());std::vector<std::string> w;
        for(size_t i=at;i<end;) {size_t j=t.find(' ',i);if(j>end)j=end;if(j>i)w.push_back(t.substr(i,j-i));i=j+1;}
        at=end+1;if(w.empty())continue;
        bool there=true;const auto hex=[&](size_t i) {uint64_t v=0;if(i<w.size() && !number_of(w[i],v))there=false;return v;};
        const auto row=[&](const std::string &x) {o+=(any?",":"")+x;any=true;};
        if(w[0]=="service")find_service(w.size()>1?w[1]:"",w.size()>2?strtoul(w[2].c_str(),nullptr,10):1u);
        else if(w[0]=="put") {   // put <address> <bytes>
            const uint64_t to=hex(1);if(!there)continue;DWORD old=0;const size_t n=w.size()>2?w[2].size()/2:0;VirtualProtect(reinterpret_cast<void *>(to),n,PAGE_EXECUTE_READWRITE,&old);
            for(size_t i=0;i<n;++i)reinterpret_cast<Byte *>(to)[i]=static_cast<Byte>(strtoul(w[2].substr(2*i,2).c_str(),nullptr,16));
            VirtualProtect(reinterpret_cast<void *>(to),n,old==PAGE_READWRITE?PAGE_READWRITE:PAGE_EXECUTE_READWRITE,&old);
        } else if(w[0]=="new" || w[0]=="delete") {   // the original's own operator new and delete: from a piece of memory at the same address in every process
            Byte *f=reinterpret_cast<Byte *>(hex(1));void *to=w[0]=="new"?reinterpret_cast<void *>(&arena_new):reinterpret_cast<void *>(&arena_delete);DWORD old=0;
            VirtualProtect(f,16,PAGE_EXECUTE_READWRITE,&old);const Byte jump[]={0xFF,0x25,0,0,0,0};memcpy(f,jump,6);memcpy(f+6,&to,8);
        } else if(w[0]=="keep")keep();
        else if(w[0]=="get") {   // get <name> <address> <length>
            hex(2);if(!there)continue;
            std::string x="{\"get\":\""+w[1]+"\",\"bytes\":\"";for(uint64_t i=0;i<hex(3);++i) {_snprintf_s(b,sizeof(b),_TRUNCATE,"%02x",reinterpret_cast<Byte *>(hex(2))[i]);x+=b;}row(x+"\"}");
        } else if(w[0]=="call" || w[0]=="go") {   // call <name> <address> <arguments>: the state is put back; go: what it did stays
            uint64_t args[8]={},out[2]={};for(size_t i=0;i<8;++i)args[i]=hex(i+3);
            const uint64_t to_call=hex(2);
            if(!there) {row("{\"call\":\""+w[1]+"\",\"rax\":\"0\",\"xmm0\":\"0\",\"count\":0,\"changes\":[]}");continue;}
            running=w[1];InterlockedExchange(&calling,++number);const bool ok=call(reinterpret_cast<void *>(to_call),args,out);InterlockedExchange(&calling,0);
            const auto changes=back(w[0]=="call");if(w[0]=="call")arena=arena_kept;if(w[0]=="go")keep();
            std::string x="{\"call\":\""+w[1]+"\",";
            if(!ok) {const std::string m=module_of(reinterpret_cast<void *>(fault.at));_snprintf_s(b,sizeof(b),_TRUNCATE,"\"fault\":\"%08lX\",\"in\":\"%s\",\"at\":\"%llX\",\"data\":\"%llX\",",fault.code,m.c_str(),fault.at,fault.data);x+=b;}
            _snprintf_s(b,sizeof(b),_TRUNCATE,"\"rax\":\"%llX\",\"xmm0\":\"%llX\",\"count\":%zu,\"changes\":[",out[0],out[1],changes.size());x+=b;
            for(size_t i=0;i<changes.size() && i<4000;++i) {_snprintf_s(b,sizeof(b),_TRUNCATE,"%s[\"%llX\",\"%llX\",\"%llX\"]",i?",":"",changes[i].at,changes[i].was,changes[i].now);x+=b;}
            row(x+"]}");
        }
    }
    return o;
}
static bool wanted() {return GetFileAttributesW((folder+L"\\bench.txt").c_str())!=INVALID_FILE_ATTRIBUTES;}
static void start(unsigned waited) {   // bench.txt: the first line is the world file
    std::string t;{HANDLE h=CreateFileW((folder+L"\\bench.txt").c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);if(h==INVALID_HANDLE_VALUE)return;t.assign(GetFileSize(h,nullptr),'\0');DWORD n=0;ReadFile(h,&t[0],static_cast<DWORD>(t.size()),&n,nullptr);CloseHandle(h);}
    const size_t line=std::min(t.find('\n'),t.size());const auto sites=diff();
    imports();make_thunk();tls_block[0]=1;
    if(!world(t.substr(0,line))) {finish("no_world","",sites);return;}
    DeleteFileW((folder+L"\\faults.txt").c_str());AddVectoredExceptionHandler(1,&first_seen);
    keep();CloseHandle(CreateThread(nullptr,0,&watchdog,nullptr,0,nullptr));
    const std::string rows=perform(t.substr(std::min(line+1,t.size())));
    std::string more;char b[96];_snprintf_s(b,sizeof(b),_TRUNCATE,"\"ms\":%u,\"rows\":[",waited);more=b;more+=rows+"],\"asked\":{";bool any=false;
    for(const Missing &m:missing)if(*m.count) {_snprintf_s(b,sizeof(b),_TRUNCATE,"\":%ld",*m.count);more+=std::string(any?",":"")+"\""+m.name+b;any=true;}
    finish("ok",more+"},",sites);
}
}
