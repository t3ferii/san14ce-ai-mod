// src/ai_capture.h on the fixture's own image (local343): sites from .pdata (+ an extra for a leaf without one),
// INT3 + vectored handler (one record per site from several threads, day / capture id / caller / scope, byte put back,
// an unrun site stays armed), address-space clone + page store (pages as at clone time, all-zero runs, unchanged
// pages reused by the second capture, INT3 bytes put back in stored image pages).
// Usage: ai_capture_fixture.exe <work folder>   (writes <folder>\capfix, deleted on success)
#include "../src/ai_capture.h"

static int failures;
static void ok(bool c,const char *what){if(!c){++failures;printf("FAIL %s\n",what);}}

__declspec(noinline) int t_frame(int a){volatile int b[64];for(int i=0;i<64;++i)b[i]=a+i;int s=0;for(int i=0;i<64;++i)s+=b[i];return s;}
__declspec(noinline) int t_frame2(int a){volatile char b[300];b[a&255]=static_cast<char>(a);return b[a&255]+a*2+11;}
__declspec(noinline) int t_never(int a){volatile int b[32];b[0]=a;b[1]=a^0x55;return b[0]*7+b[1];}
__declspec(noinline) int t_leaf(int a){return a*3+12345;}
static int (*volatile p_frame)(int)=&t_frame;
static int (*volatile p_frame2)(int)=&t_frame2;
static int (*volatile p_leaf)(int)=&t_leaf;

static uintptr_t base;
static uint32_t rva_of(int (*f)(int)){return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(f)-base);}
static uint32_t allowed[4];
static bool filter(uint32_t rva){for(uint32_t a:allowed)if(a==rva)return true;return false;}
static uint8_t scope(){return ai_capture::kScopeTurnThread;}

static volatile LONG go,bad_results;
static DWORD WINAPI worker(void *) {
    while(!go)YieldProcessor();
    for(int i=0;i<2000;++i)if(p_frame2(7)!=7+14+11)InterlockedIncrement(&bad_results);
    return 0;
}

struct Cap {ai_capture::CapHeader h{};std::vector<ai_capture::CapRun> runs;};
static bool load(const wchar_t *path,Cap &c) {
    FILE *f=nullptr;if(_wfopen_s(&f,path,L"rb") || !f)return false;
    bool r=fread(&c.h,sizeof c.h,1,f)==1 && !memcmp(c.h.magic,"S14CAP1",8);
    if(r){c.runs.resize(c.h.runs);r=c.h.runs==0 || fread(c.runs.data(),sizeof(ai_capture::CapRun),c.h.runs,f)==c.h.runs;}
    fclose(f);return r;
}
static const uint32_t kMissing=0xFFFFFFFEu;
static uint32_t index_at(const Cap &c,uint64_t page) {
    for(auto &r:c.runs)if(page>=r.addr && page<r.addr+static_cast<uint64_t>(r.count)*0x1000)
        return r.first==ai_capture::kZero?ai_capture::kZero:r.first+static_cast<uint32_t>((page-r.addr)>>12);
    return kMissing;
}
static bool store_page(const wchar_t *store,uint32_t index,uint8_t *out) {
    FILE *f=nullptr;if(_wfopen_s(&f,store,L"rb") || !f)return false;
    bool r=_fseeki64(f,static_cast<long long>(index)*0x1000,SEEK_SET)==0 && fread(out,0x1000,1,f)==1;
    fclose(f);return r;
}
static bool all(const uint8_t *p,uint8_t v){for(unsigned i=0;i<0x1000;++i)if(p[i]!=v)return false;return true;}

int wmain(int argc,wchar_t **argv) {
    if(argc<2){printf("usage: ai_capture_fixture <work folder>\n");return 2;}
    base=reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
    // ---- sites + INT3 ----
    allowed[0]=rva_of(&t_frame);allowed[1]=rva_of(&t_frame2);allowed[2]=rva_of(&t_never);allowed[3]=rva_of(&t_leaf);
    const uint32_t extras[1]={rva_of(&t_leaf)};
    ok(ai_capture::build(base,extras,1,&filter),"build found no site");
    const ai_capture::Sites &s=ai_capture::g_sites;
    ok(s.n==4,"four test sites");
    ok(s.skipped_filter>20,"the fixture's other .pdata functions were listed (and filtered)");
    {bool any=false;for(uint32_t k=0;k<s.n;++k)if(s.kind[k]==ai_capture::kKindChained)any=true;ok(!any,"no chained .pdata entry is a site (it can start at a jump table)");}
    const int i_frame=ai_capture::find(allowed[0]),i_frame2=ai_capture::find(allowed[1]),i_never=ai_capture::find(allowed[2]),i_leaf=ai_capture::find(allowed[3]);
    ok(i_frame>=0 && i_frame2>=0 && i_never>=0 && i_leaf>=0,"every test function is a site");
    if(failures)return 1;
    ok(s.kind[i_frame]==ai_capture::kKindPrimary,"t_frame comes from .pdata");
    const uint8_t orig_frame=s.orig[i_frame],orig_never=s.orig[i_never];
    ai_capture::g_scope=&scope;
    ok(ai_capture::arm()==4,"four INT3 written");
    ok(*reinterpret_cast<volatile uint8_t *>(base+allowed[0])==0xCC,"INT3 in place");
    InterlockedExchange(&ai_capture::g_day,123);InterlockedExchange(&ai_capture::g_cap,7);
    ok(p_frame(5)==64*5+2016,"t_frame result unchanged");
    ok(p_frame(5)==64*5+2016,"t_frame second call");
    {   // t_leaf's page read-only again (as another patcher's VirtualProtect restore would leave it): the handler still restores
        DWORD old=0;ok(VirtualProtect(reinterpret_cast<void *>(base+allowed[3]),1,PAGE_EXECUTE_READ,&old)!=0,"t_leaf page read-only");
        HANDLE lt=CreateThread(nullptr,0,[](void *)->DWORD{return p_leaf(4)==12+12345?0u:1u;},nullptr,0,nullptr);
        if(WaitForSingleObject(lt,5000)!=WAIT_OBJECT_0){printf("FAIL t_leaf on a read-only page did not return (INT3 loop)\n");ExitProcess(1);}
        DWORD code=1;GetExitCodeThread(lt,&code);CloseHandle(lt);
        ok(code==0,"t_leaf result unchanged (read-only page)");
    }
    ok(*reinterpret_cast<volatile uint8_t *>(base+allowed[0])==orig_frame,"t_frame byte restored");
    ok(ai_capture::seen(i_frame) && ai_capture::seen(i_leaf),"hits recorded");
    const ai_capture::Hit &h=s.hit[i_frame];
    ok(h.day==123 && h.cap==7 && h.tid==GetCurrentThreadId(),"hit day / capture / thread");
    ok(h.caller>0 && !(h.flags&ai_capture::kScopeNoCaller) && (h.flags&ai_capture::kScopeTurnThread),"hit caller and scope");
    HANDLE th[4];for(auto &t:th)t=CreateThread(nullptr,0,&worker,nullptr,0,nullptr);
    InterlockedExchange(&go,1);
    WaitForMultipleObjects(4,th,TRUE,INFINITE);for(auto t:th)CloseHandle(t);
    ok(bad_results==0,"t_frame2 results unchanged on four threads");
    ok(s.hits==3,"one record per site (3 sites run)");
    bool published=true;for(LONG k=0;k<s.hits;++k)if(!s.order[k])published=false;
    ok(published,"hit order published");
    ok(!ai_capture::seen(i_never) && *reinterpret_cast<volatile uint8_t *>(base+allowed[2])==0xCC,"unrun site stays armed");
    ok(ai_capture::g_restore_fail==0,"no failed restore");

    // ---- clone + store ----
    wchar_t dir[MAX_PATH];swprintf_s(dir,L"%s\\capfix",argv[1]);
    ai_capture::Store store;
    ok(store.open(dir),"store open");
    store.min_free=0;
    uint8_t *buf=static_cast<uint8_t *>(VirtualAlloc(nullptr,0x4000,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    memset(buf,0x11,0x1000);memset(buf+0x2000,0x22,0x1000);for(unsigned k=0;k<0x1000;++k)buf[0x3000+k]=static_cast<uint8_t>(k*7+1);
    ai_capture::Clone c1,c2;DWORD err=0;
    ULONGLONG t0=GetTickCount64();
    ok(ai_capture::take_clone(c1,&err),"clone 1");
    const unsigned clone_ms=static_cast<unsigned>(GetTickCount64()-t0);
    memset(buf+0x2000,0x33,0x1000);   // after clone 1
    ai_capture::CapHeader head{};head.image_base=base;head.day=1;head.cap=1;
    ai_capture::Stats st1{},st2{};
    ok(store.write(c1.va,head,base,&s,st1)==ai_capture::kWritten,"capture 1 written");
    ai_capture::free_clone(c1);
    ok(ai_capture::take_clone(c2,&err),"clone 2");
    for(unsigned k=0;k<0x1000;++k)buf[0x3000+k]=0x44;   // after clone 2
    head.day=2;head.cap=2;
    ok(store.write(c2.va,head,base,&s,st2)==ai_capture::kWritten,"capture 2 written");
    ai_capture::free_clone(c2);
    CloseHandle(store.file);store.file=INVALID_HANDLE_VALUE;
    wchar_t p1[MAX_PATH],p2[MAX_PATH],ps[MAX_PATH],c1csv[MAX_PATH],c2csv[MAX_PATH];
    swprintf_s(p1,L"%s\\cap_00001_d1.idx",dir);swprintf_s(p2,L"%s\\cap_00002_d2.idx",dir);swprintf_s(ps,L"%s\\store.bin",dir);
    swprintf_s(c1csv,L"%s\\cap_00001_d1.csv",dir);swprintf_s(c2csv,L"%s\\cap_00002_d2.csv",dir);
    Cap a,b;
    ok(load(p1,a) && load(p2,b),"idx files read back");
    const uint64_t pb=reinterpret_cast<uintptr_t>(buf);
    uint8_t pg[0x1000];
    uint32_t ia=index_at(a,pb);
    ok(ia<kMissing-1 && store_page(ps,ia,pg) && all(pg,0x11),"capture 1 page 0");
    ok(index_at(a,pb+0x1000)==ai_capture::kZero,"capture 1 page 1 is a zero run");
    ia=index_at(a,pb+0x2000);
    ok(ia<kMissing-1 && store_page(ps,ia,pg) && all(pg,0x22),"capture 1 page 2 as at clone time");
    ia=index_at(a,pb+0x3000);
    ok(ia<kMissing-1 && store_page(ps,ia,pg) && pg[5]==static_cast<uint8_t>(5*7+1),"capture 1 page 3");
    ok(index_at(b,pb)==index_at(a,pb),"capture 2 reuses the unchanged page");
    ia=index_at(b,pb+0x2000);
    ok(ia<kMissing-1 && store_page(ps,ia,pg) && all(pg,0x33),"capture 2 page 2 changed");
    ia=index_at(b,pb+0x3000);
    ok(ia<kMissing-1 && store_page(ps,ia,pg) && pg[5]==static_cast<uint8_t>(5*7+1),"capture 2 page 3 as at clone 2");
    const uint64_t never_at=base+allowed[2];
    ia=index_at(a,never_at&~0xFFFull);
    ok(ia<kMissing-1 && store_page(ps,ia,pg) && pg[never_at&0xFFF]==orig_never,"stored image page has the original byte under the INT3");
    ok(st2.new_pages<st1.new_pages,"capture 2 stores fewer pages");
    ok(a.h.store_pages==st1.new_pages && b.h.store_pages==st1.new_pages+st2.new_pages,"store page counts");
    printf("{\"status\": \"%s\", \"sites_pdata_filtered\": %u, \"skipped_chained\": %u, \"clone_ms\": %u, \"cap1\": {\"pages\": %u, \"zero\": %u, \"new\": %u, \"runs\": %u, \"ms\": %u}, \"cap2\": {\"pages\": %u, \"new\": %u, \"reused\": %u, \"ms\": %u}}\n",
        failures?"capture_fixture_failed":"capture_fixture_ok",s.skipped_filter,s.skipped_chained,clone_ms,st1.pages,st1.zero_pages,st1.new_pages,st1.runs,st1.ms,st2.pages,st2.new_pages,st2.reused,st2.ms);
    if(!failures){DeleteFileW(p1);DeleteFileW(p2);DeleteFileW(ps);DeleteFileW(c1csv);DeleteFileW(c2csv);RemoveDirectoryW(dir);}
    return failures?1:0;
}
