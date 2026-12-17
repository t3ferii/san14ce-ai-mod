// AI_TacticsMod\load_list.ini fixture (리팩토링 2단계, 2026-12-14). Runs the real parser and start loop of src/load_list.h (the code
// module_loader.cpp calls) with stand-in packages: line rules, refusals, order, the skip path and one log line per listed package.
// Needs no Windows API, no DLL and no game image.
#ifndef _WIN32
#define __cdecl
#endif
#include "../src/load_list.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
static unsigned checks;
static void check(bool ok,const char *what) {
    ++checks;
    if(!ok) {printf("{\"status\":\"load_list_fixture_failed\",\"check\":%u,\"what\":\"%s\"}\n",checks,what);exit(1);}
}
// "a=1|b=0" -> double-NUL section buffer
static std::vector<wchar_t> section(const wchar_t *text) {
    std::vector<wchar_t> out;
    for(const wchar_t *p=text;*p;++p)out.push_back(*p==L'|'?L'\0':*p);
    out.push_back(0);out.push_back(0);
    return out;
}
struct Log {std::string name;int position,status;};
static const San14HostApiV1 *host_seen;
static std::vector<std::string> started;
static bool __cdecl start_ok(const San14HostApiV1 *h) {host_seen=h;started.push_back("ok");return true;}
static bool __cdecl start_no(const San14HostApiV1 *) {started.push_back("no");return false;}
static San14FeatureDescV1 desc_ok={sizeof(San14FeatureDescV1),san14_package_abi,"caravan-stay",&start_ok};
static San14FeatureDescV1 desc_no={sizeof(San14FeatureDescV1),san14_package_abi,"name-lookup",&start_no};
static San14FeatureDescV1 desc_small={8,san14_package_abi,"x",&start_ok};
static San14FeatureDescV1 desc_abi={sizeof(San14FeatureDescV1),san14_package_abi+1,"x",&start_ok};
static San14FeatureDescV1 desc_nostart={sizeof(San14FeatureDescV1),san14_package_abi,"x",nullptr};
static San14FeatureDescV1 desc_noid={sizeof(San14FeatureDescV1),san14_package_abi,nullptr,&start_ok};
static San14FeatureDescV1 desc_emptyid={sizeof(San14FeatureDescV1),san14_package_abi,"",&start_ok};
static San14FeatureDescV1 desc_longid={sizeof(San14FeatureDescV1),san14_package_abi,"abcdefghijklmnopqrstuvwxyz012345",&start_ok};
static San14FeatureDescV1 desc_ctlid={sizeof(San14FeatureDescV1),san14_package_abi,"a\tb",&start_ok};
static const San14FeatureDescV1 *__cdecl d_ok(uint32_t abi) {return abi==san14_package_abi?&desc_ok:nullptr;}
static const San14FeatureDescV1 *__cdecl d_no(uint32_t) {return &desc_no;}
static const San14FeatureDescV1 *__cdecl d_null(uint32_t) {return nullptr;}
static const San14FeatureDescV1 *__cdecl d_small(uint32_t) {return &desc_small;}
static const San14FeatureDescV1 *__cdecl d_abi(uint32_t) {return &desc_abi;}
static const San14FeatureDescV1 *__cdecl d_nostart(uint32_t) {return &desc_nostart;}
static const San14FeatureDescV1 *__cdecl d_noid(uint32_t) {return &desc_noid;}
static const San14FeatureDescV1 *__cdecl d_emptyid(uint32_t) {return &desc_emptyid;}
static const San14FeatureDescV1 *__cdecl d_longid(uint32_t) {return &desc_longid;}
static const San14FeatureDescV1 *__cdecl d_ctlid(uint32_t) {return &desc_ctlid;}
// stand-in packages by lower-case file name; "missing" ones do not load
struct Fake {const char *name;DescribeFeature describe;};
static const Fake fakes[]={
    {"san14f_a.dll",&d_ok},{"san14f_b.dll",&d_ok},{"san14f_c.dll",&d_ok},{"san14f_no.dll",&d_no},{"san14f_nodesc.dll",nullptr},
    {"san14f_null.dll",&d_null},{"san14f_small.dll",&d_small},{"san14f_abi.dll",&d_abi},{"san14f_nostart.dll",&d_nostart},
    {"san14f_noid.dll",&d_noid},{"san14f_emptyid.dll",&d_emptyid},{"san14f_longid.dll",&d_longid},{"san14f_ctlid.dll",&d_ctlid}};
struct Ops {
    std::vector<std::string> loads;
    std::vector<Log> logs;
    void *load(const char *name) {
        loads.push_back(name);
        for(const Fake &f:fakes)if(load_list::same_name(f.name,name))return const_cast<Fake *>(&f);
        return nullptr;
    }
    DescribeFeature describe(void *m) {return static_cast<const Fake *>(m)->describe;}
    void log(const char *name,int position,int status) {logs.push_back({name,position,status});}
};
struct Run {int count,too_many,started;load_list::Entry e[load_list::kMax];Ops ops;};
static Run *run(const wchar_t *text,bool go=true,const San14HostApiV1 *host=nullptr) {
    static Run r;
    r=Run();started.clear();host_seen=nullptr;
    std::vector<wchar_t> s=section(text);
    r.count=load_list::parse(s.data(),r.e,&r.too_many);
    r.started=load_list::start_all(r.e,r.count,r.too_many,host,go,r.ops);
    return &r;
}
static int status_of(const wchar_t *line) {load_list::Entry e;return load_list::parse_line(line,wcslen(line),e);}
int main() {
    using namespace load_list;
    // ===== no file / no section: nothing loads, nothing is logged (the loader acts exactly as before) =====
    {
        Entry e[kMax];int tm=-1;
        check(parse(nullptr,e,&tm)==0 && tm==0,"no section = no entries");
        static const wchar_t empty[2]={0,0};
        check(parse(empty,e,&tm)==0 && tm==0,"empty section = no entries");
        Ops ops;
        check(start_all(e,0,0,nullptr,true,ops)==0 && ops.loads.empty() && ops.logs.empty(),"no entries: no load, no log");
    }
    // ===== one line =====
    check(status_of(L"SAN14F_caravan_stay.dll=1")==0,"a plain on line");
    check(status_of(L"SAN14F_caravan_stay.dll=0")==Off,"a plain off line");
    check(status_of(L"san14f_Caravan_Stay.DLL=1")==0,"prefix and suffix compare without case");
    check(status_of(L"  SAN14F_x.dll \t=  1 ")==0,"spaces around name and value are ignored");
    check(status_of(L"SAN14F_abcdefghijklmnopqrst.dll=1")==0,"31 characters is the longest name");
    check(status_of(L"SAN14F_abcdefghijklmnopqrstu.dll=1")==BadName,"32 characters is refused");
    check(status_of(L"SAN14F_.dll=1")==BadName,"an empty id is refused");
    check(status_of(L"SAN14_Convenience.dll=1")==BadName,"a core DLL name is refused");
    check(status_of(L"SAN14F_a-b.dll=1")==BadName,"a dash is refused");
    check(status_of(L"SAN14F_a b.dll=1")==BadName,"a space inside the name is refused");
    check(status_of(L"..\\SAN14F_a.dll=1")==BadName,"a folder part is refused");
    check(status_of(L"C:\\x\\SAN14F_a.dll=1")==BadName,"a full path is refused");
    check(status_of(L"SAN14F_a/b.dll=1")==BadName,"a slash is refused");
    check(status_of(L"SAN14F_\u00e9.dll=1")==BadName,"a non-ASCII id is refused");
    check(status_of(L"SAN14F_a.dll.exe=1")==BadName,"another suffix is refused");
    check(status_of(L"SAN14F_a.dll")==BadValue,"no value is refused");
    check(status_of(L"SAN14F_a.dll=")==BadValue,"an empty value is refused");
    check(status_of(L"SAN14F_a.dll=2")==BadValue,"2 is refused");
    check(status_of(L"SAN14F_a.dll=11")==BadValue,"11 is refused");
    check(status_of(L"SAN14F_a.dll=yes")==BadValue,"yes is refused");
    check(status_of(L"SAN14F_a.dll=1 0")==BadValue,"two values are refused");
    {
        Entry e;parse_line(L"SAN14F_a\u00e9.dll=1",11,e);
        check(!strcmp(e.name,"SAN14F_a?.d"),"a refused name is still copied (non-ASCII as ?) for the log");
    }
    // ===== list order, off lines and duplicates =====
    {
        Run *r=run(L"SAN14F_b.dll=1|SAN14F_a.dll=1|SAN14F_c.dll=0|SAN14F_A.DLL=1|SAN14F_c.dll=1");
        check(r->count==5 && r->too_many==0,"every line becomes an entry");
        check(r->e[0].status==Started && r->e[1].status==Started && r->e[2].status==Off && r->e[3].status==Duplicate && r->e[4].status==Duplicate,
              "on lines start, off lines stay off, a repeated name (any case, on or off first) is refused");
        check(r->ops.loads.size()==2 && r->ops.loads[0]=="SAN14F_b.dll" && r->ops.loads[1]=="SAN14F_a.dll","packages load in file order, off and refused ones never load");
        check(r->started==2,"start_all counts the started packages");
        check(r->ops.logs.size()==5,"one log line per listed line");
        bool ordered=true;for(int i=0;i<5;++i)ordered=ordered && r->ops.logs[i].position==i+1 && r->ops.logs[i].status==r->e[i].status;
        check(ordered,"log lines follow the list with 1-based positions and the final status");
        check(r->ops.logs[3].name=="SAN14F_A.DLL","the log names the line as written");
    }
    // ===== the host pointer reaches start =====
    {
        const San14HostApiV1 *fake=reinterpret_cast<const San14HostApiV1 *>(&checks);
        run(L"SAN14F_a.dll=1",true,fake);
        check(host_seen==fake,"start receives the loader's Host API");
        run(L"SAN14F_a.dll=1",true,nullptr);
        check(started.size()==1 && host_seen==nullptr,"start still runs without Host (the package decides)");
    }
    // ===== load failures never stop the next package =====
    {
        Run *r=run(L"SAN14F_missing.dll=1|SAN14F_nodesc.dll=1|SAN14F_null.dll=1|SAN14F_small.dll=1|SAN14F_abi.dll=1|SAN14F_nostart.dll=1|"
                   L"SAN14F_noid.dll=1|SAN14F_emptyid.dll=1|SAN14F_longid.dll=1|SAN14F_ctlid.dll=1|SAN14F_no.dll=1|SAN14F_c.dll=1");
        const int want[]={LoadFailed,NoDescribe,NoDescribe,BadDesc,BadDesc,BadDesc,BadDesc,BadDesc,BadDesc,BadDesc,StartFailed,Started};
        bool ok=r->count==12;for(int i=0;ok && i<12;++i)ok=r->e[i].status==want[i];
        check(ok,"missing file, no export, null desc, short desc, other abi, no start, bad id and a false start are each refused");
        check(r->started==1 && r->e[11].status==Started,"the package after every failure still starts");
        check(started.size()==2 && started[0]=="no" && started[1]=="ok","start runs only for a valid description");
        check(r->ops.logs.size()==12 && r->ops.logs[11].status==Started,"every failure is logged");
    }
    // ===== Convenience will not start: nothing loads, every to-load line is logged as skipped =====
    {
        Run *r=run(L"SAN14F_a.dll=1|SAN14F_b.dll=0|SAN14F_x-y.dll=1",false);
        check(r->ops.loads.empty() && r->started==0,"run=false loads nothing");
        check(r->e[0].status==Skipped && r->e[1].status==Off && r->e[2].status==BadName,"to-load lines become skipped, others keep their status");
        check(r->ops.logs.size()==3,"skipped lines are logged too");
    }
    // ===== at most kMax lines =====
    {
        std::wstring text;
        for(int i=0;i<kMax+2;++i) {if(i)text+=L"|";text+=L"SAN14F_p"+std::to_wstring(i)+L".dll=0";}
        Run *r=run(text.c_str());
        check(r->count==kMax && r->too_many==2,"lines after kMax are counted, not read");
        check(r->ops.logs.size()==static_cast<size_t>(kMax)+1 && r->ops.logs.back().name=="load_list" && r->ops.logs.back().status==TooMany &&
              r->ops.logs.back().position==2,"one too_many line carries how many lines were dropped");
    }
    // ===== the description layout the loader reads =====
    check(offsetof(San14FeatureDescV1,size)==0 && offsetof(San14FeatureDescV1,abi)==4,"size and abi lead the description");
    printf("{\"status\":\"load_list_fixture_passed\",\"checks\":%u,\"gameplay_verified\":false}\n",checks);
    return 0;
}
