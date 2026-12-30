// Save host proof (docs/MODULARIZATION_PLAN.md F-09): atomic writer with failure injection at every step, path rule, manifest
// round trip and corruption cases, manifest published last, plugin order, load classification (absent_off, absent_failed, mismatch,
// manifest_stale, old save without manifest) and old-version logging. Real files next to the fixture executable; no game, no installed DLL.
#define SAVE_HOST_FIXTURE
#include <stdio.h>
#include <stdlib.h>
#include <string>
#include <vector>
#include <functional>
#include <algorithm>
#define HOST_SERVICES_TEST
#include "../src/save_host.h"
#include "../src/core_ext_save.h"   // s56c: the convenience side of core.save_plugin
#include "../src/package_save.h"    // and the package side
#define MODULE_TABLE_NAMES_ONLY
#include "../src/module_table_convenience.inl"   // registry rows of the sidecars service (position order)
using namespace save_host;
static unsigned checks;
static void check(bool ok,const std::string &label) {++checks;if(!ok){fprintf(stderr,"FAIL: %s\n",label.c_str());exit(1);}}
static HMODULE module() {return GetModuleHandleW(nullptr);}
static std::vector<std::string> events;
static void record(const char *kind,unsigned a,unsigned b,unsigned c) {events.push_back(std::string(kind)+":"+std::to_string(a)+","+std::to_string(b)+","+std::to_string(c));}
static bool has_event(const std::string &prefix) {for(auto &e:events)if(e.rfind(prefix,0)==0)return true;return false;}
static std::vector<uint8_t> read_file(const wchar_t *file) {
    std::vector<uint8_t> out;HANDLE h=CreateFileW(file,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return out;
    LARGE_INTEGER n={};GetFileSizeEx(h,&n);out.resize(static_cast<size_t>(n.QuadPart));DWORD got=0;ReadFile(h,out.data(),static_cast<DWORD>(out.size()),&got,nullptr);CloseHandle(h);return out;
}
static std::vector<uint8_t> bytes_of(const char *text) {return std::vector<uint8_t>(text,text+strlen(text));}
static Binding binding_of(unsigned seed) {Binding b={};for(unsigned i=0;i<32;++i)b[i]=static_cast<uint8_t>(seed*31+i);return b;}
// ---- fake plugins: each keeps a "live" string it writes and restores from its file
struct Fake {
    const char *label;std::wstring ext;std::string live;std::string restored;SidecarCache cache;
    bool active=true,throws=false,fail=false,snap_throws=false;unsigned writes=0,restores=0;
};
static Fake fakes[3];
static std::vector<std::string> calls;
template<unsigned I> static bool fake_write(const Job &job,Written &out) {
    Fake &f=fakes[I];calls.push_back(std::string("write:")+f.label);++f.writes;
    if(f.throws)throw 1;
    if(f.fail)fail_step=2;
    bool ok=store(module(),job,f.ext.c_str(),bytes_of(f.live.c_str()),f.cache,out);
    fail_step=0;return ok;
}
template<unsigned I> static bool fake_restore(const Job *job) {
    Fake &f=fakes[I];calls.push_back(std::string("restore:")+f.label);++f.restores;f.restored.clear();
    if(!job)return false;
    wchar_t file[MAX_PATH];
    if(!path(module(),*job,f.ext.c_str(),file,MAX_PATH,false))return false;
    auto bytes=read_file(file);if(bytes.empty())return false;
    std::string text(bytes.begin(),bytes.end());
    if(text.rfind("OK:",0)!=0)return false;   // the plugin's own validation
    f.restored=text;return true;
}
template<unsigned I> static bool fake_active() {return fakes[I].active;}
template<unsigned I> static void fake_snapshot() {calls.push_back(std::string("snapshot:")+fakes[I].label);if(fakes[I].snap_throws)throw std::bad_alloc();}
template<unsigned I> static void fake_begin() {calls.push_back(std::string("begin:")+fakes[I].label);}
#define FAKE(I,NAME,EXT) {NAME,EXT,1,"ok_" NAME,"fail_" NAME,&fake_active<I>,&fake_snapshot<I>,&fake_write<I>,&fake_begin<I>,&fake_restore<I>}
static const SidecarPlugin plugin_a=FAKE(0,"a",L"aaa"),plugin_b=FAKE(1,"b",L"bbb"),plugin_c=FAKE(2,"c",L"ccc");
static Plugins<4> list;
static constexpr SidecarPlugin plugin_k={"b",L"bbb",1,"ok_b","fail_b",&fake_active<1>,&fake_snapshot<1>,&fake_write<1>,&fake_begin<1>,&fake_restore<1>,true};   // hands its file on
static void reset_fakes() {
    for(auto &f:fakes) {f.live.clear();f.restored.clear();f.cache.clear();f.active=true;f.throws=false;f.fail=false;f.snap_throws=false;f.writes=0;f.restores=0;}
    fakes[0].label="a";fakes[0].ext=L"aaa";fakes[1].label="b";fakes[1].ext=L"bbb";fakes[2].label="c";fakes[2].ext=L"ccc";
    fakes[0].live="OK:a";fakes[1].live="OK:b";fakes[2].live="OK:c";
    calls.clear();events.clear();fail_step=0;
}
static void remove_all(const Job &job) {
    for(const wchar_t *ext:{L"aaa",L"bbb",L"ccc",L"sidecars"}) {wchar_t f[MAX_PATH];if(path(module(),job,ext,f,MAX_PATH,false))DeleteFileW(f);}
}
static unsigned outcome(unsigned plugin) {
    std::string prefix="sidecar_load:"+std::to_string(plugin)+",";
    for(auto &e:events)if(e.rfind(prefix,0)==0)return static_cast<unsigned>(atoi(e.c_str()+prefix.size()));
    return 99;
}
int main() {
    // sha256 known answer
    {Binding h={};check(sha256("abc",3,h) && h[0]==0xba && h[1]==0x78 && h[31]==0xad,"sha256 of abc");}
    // path rule
    {
        Job job{"slot1",binding_of(1)};wchar_t file[MAX_PATH];
        check(path(module(),job,L"tactics",file,MAX_PATH,true),"path builds");
        std::wstring text=file;check(text.find(L"\\AI_TacticsMod\\data\\merit\\slot1.")!=std::wstring::npos && text.substr(text.size()-8)==L".tactics","path ends <name>.<hex>.<ext>");
        check(text.size()>64+10 && text[text.size()-8-1-64]==L'.',"sha256 hex between name and extension");
        Job bad{"a\\b",binding_of(1)};check(!path(module(),bad,L"x",file,MAX_PATH,false),"invalid name refused");
        Job empty{"",binding_of(1)};check(!path(module(),empty,L"x",file,MAX_PATH,false),"empty name refused");
    }
    // write_atomic: failure injection at each step leaves the destination untouched and no temp file
    {
        Job job{"atomic",binding_of(2)};wchar_t file[MAX_PATH],temporary[MAX_PATH];
        check(path(module(),job,L"zzz",file,MAX_PATH,true),"atomic path");swprintf_s(temporary,L"%s.tmp",file);DeleteFileW(file);
        check(write_atomic(file,"old",3) && read_file(file)==bytes_of("old"),"plain write");
        for(unsigned step=1;step<=4;++step) {
            fail_step=step;bool ok=write_atomic(file,"new",3);fail_step=0;
            check(!ok,"step "+std::to_string(step)+" injected failure is reported");
            check(read_file(file)==bytes_of("old"),"step "+std::to_string(step)+" keeps the old destination");
            check(!exists(temporary),"step "+std::to_string(step)+" leaves no temp file");
        }
        check(write_atomic(file,"new",3) && read_file(file)==bytes_of("new"),"replace after injected failures");
        DeleteFileW(file);
    }
    // store(): cache rule and failure state
    {
        reset_fakes();Job job{"store",binding_of(3)};Written w;SidecarCache cache;
        check(store(module(),job,L"qqq",bytes_of("x"),cache,w) && w.state==kWritten && w.len==1,"store writes");
        fail_step=1;check(store(module(),job,L"qqq",bytes_of("x"),cache,w) && w.state==kWritten,"unchanged bytes already on disk are not rewritten");
        fail_step=1;check(!store(module(),job,L"qqq",bytes_of("y"),cache,w) && w.state==kFailed,"failed write reports kFailed");fail_step=0;
        check(!cache.matches(L"x",bytes_of("y")),"failed write is not remembered");
        wchar_t file[MAX_PATH];path(module(),job,L"qqq",file,MAX_PATH,false);check(read_file(file)==bytes_of("x"),"failed rewrite kept the previous sidecar");DeleteFileW(file);
    }
    // manifest round trip and corruption
    {
        Binding archive=binding_of(4);std::vector<Entry> entries(2),back;
        memset(&entries[0],0,sizeof(Entry));memset(&entries[1],0,sizeof(Entry));
        strcpy_s(entries[0].ext,"tactics");entries[0].version=2;entries[0].state=kWritten;entries[0].len=77;entries[0].hash=binding_of(9);
        strcpy_s(entries[1].ext,"terrain");entries[1].version=1;entries[1].state=kOff;
        auto bytes=encode_manifest(archive,entries);
        check(decode_manifest(bytes,archive,back) && back.size()==2 && !strcmp(back[0].ext,"tactics") && back[0].len==77 && back[0].hash==binding_of(9) && back[1].state==kOff,"manifest round trip");
        check(!decode_manifest(bytes,binding_of(5),back),"manifest of another archive is ignored");
        auto bad=bytes;bad[10]^=1;check(!decode_manifest(bad,archive,back),"crc catches a flipped bit");
        bad=bytes;bad.pop_back();check(!decode_manifest(bad,archive,back),"truncated manifest ignored");
        bad=bytes;bad.push_back(0);check(!decode_manifest(bad,archive,back),"manifest with trailing bytes ignored");
        check(!decode_manifest(std::vector<uint8_t>(),archive,back),"empty manifest ignored");
    }
    // plugin order is by position whatever the registration order
    {
        list.clear();check(list.add(&plugin_c,30) && list.add(&plugin_a,10) && list.add(&plugin_b,20),"register");
        check(list.rows[0]==&plugin_a && list.rows[1]==&plugin_b && list.rows[2]==&plugin_c,"plugins run in position order");
    }
    // the registry rows put the sidecars in the historical order for every registration order: terrain, tactic memory, merit, warehouse, auto commands (PW36e), ambush, ranges (local105), bands (local217), wall age (docs/NEUTRAL_WALL_AGE.md)
    {
        std::vector<const ModuleSubscription *> rows;
        for(const auto &s:kSubscriptions)if(!strcmp(s.service,"sidecars"))rows.push_back(&s);
        // s56d: auto_commands and multiplay join from SAN14F_quick.dll (core.save_plugin, src/package_quick.cpp saves[]) at their old positions
        // s62c: ambush joins from SAN14F_tactics.dll (src/package_tactics.cpp saves[]). merit, awards and tactic_priority, moved too, keep a
        // fixture row with the order their packages hand over.
        static const ModuleSubscription moved[]={{"sidecars","auto_commands",50,0},{"sidecars","ambush",60,0},{"sidecars","multiplay",100,0}};
        check(rows.size()==7,"seven sidecar plugins registered by the registry");
        for(const auto &s:moved)rows.push_back(&s);
        std::sort(rows.begin(),rows.end(),[](const ModuleSubscription *a,const ModuleSubscription *b) {return a->order<b->order;});
        static SidecarPlugin dummies[10];
        for(unsigned i=0;i<10;++i) {dummies[i]=plugin_a;dummies[i].name=rows[i]->owner;}
        std::vector<unsigned> permutation={0,1,2,3,4,5,6,7,8,9};unsigned cases=0;
        do {
            Plugins<12> registered;
            for(unsigned index:permutation)check(registered.add(&dummies[index],rows[index]->order),"register");
            check(std::string(registered.rows[0]->name)=="terrain_edit" && std::string(registered.rows[1]->name)=="tactic_priority" &&
                  std::string(registered.rows[2]->name)=="merit" && std::string(registered.rows[3]->name)=="awards" && std::string(registered.rows[4]->name)=="auto_commands" && std::string(registered.rows[5]->name)=="ambush" && std::string(registered.rows[6]->name)=="expert_links" && std::string(registered.rows[7]->name)=="ccz_bands" && std::string(registered.rows[8]->name)=="wall_age_save" && std::string(registered.rows[9]->name)=="multiplay","sidecar plugin order for permutation "+std::to_string(cases));
            ++cases;
        } while(std::next_permutation(permutation.begin(),permutation.end()));
    }
    // full save, manifest last, then every load classification
    reset_fakes();
    Job job{"cycle",binding_of(6)};remove_all(job);
    snapshot_all(list);
    check(calls==std::vector<std::string>({"snapshot:a","snapshot:b","snapshot:c"}),"snapshot order");
    calls.clear();
    save_all(list,module(),job,&record);
    check(calls==std::vector<std::string>({"write:a","write:b","write:c"}),"write order");
    {
        wchar_t manifest[MAX_PATH];check(path(module(),job,L"sidecars",manifest,MAX_PATH,false) && exists(manifest),"manifest published");
        std::vector<Entry> entries;check(read_manifest(module(),job,entries) && entries.size()==3 && entries[0].state==kWritten && !strcmp(entries[2].ext,"ccc"),"manifest lists every plugin");
        check(has_event("sidecar_manifest:1,3,0") && has_event("ok_a") && has_event("ok_c"),"write events and manifest event");
    }
    // load, everything present: all restored
    calls.clear();events.clear();begin_load_all(list);restore_all(list,module(),&job,&record);
    check(outcome(0)==kRestored && outcome(1)==kRestored && outcome(2)==kRestored && fakes[1].restored=="OK:b","round trip restores every sidecar");
    check(calls[0]=="begin:a" && calls[3]=="restore:a" && calls[5]=="restore:c","begin_load then restore in order");
    // plugin b inactive at save time -> OFF, load classifies absent_off
    reset_fakes();remove_all(job);fakes[1].active=false;
    save_all(list,module(),job,&record);
    check(fakes[1].writes==0,"inactive plugin is not written");
    events.clear();restore_all(list,module(),&job,&record);
    check(outcome(1)==kAbsentOff && outcome(0)==kRestored,"absent_off for a switched-off feature");
    // plugin c write fails -> FAILED entry, manifest still written (last), load says save_failed
    reset_fakes();remove_all(job);fakes[2].fail=true;
    save_all(list,module(),job,&record);
    check(has_event("fail_c") && has_event("sidecar_manifest:1,3,0"),"failed sidecar logged and the manifest is still published last");
    events.clear();restore_all(list,module(),&job,&record);
    check(outcome(2)==kSaveFailed && outcome(0)==kRestored,"save_failed when the manifest recorded a failed write");
    // exception in a plugin does not stop the others
    reset_fakes();remove_all(job);fakes[0].throws=true;
    save_all(list,module(),job,&record);
    check(fakes[1].writes==1 && fakes[2].writes==1 && has_event("fail_a"),"throwing plugin never stops the next one");
    // review CR-11: a throwing snapshot is isolated (the others still snapshot), that plugin is not written this save (FAILED)
    {
        reset_fakes();remove_all(job);fakes[1].snap_throws=true;
        bool escaped=false;unsigned failed=0;
        try {failed=snapshot_all(list);} catch(...) {escaped=true;}
        check(!escaped && failed==2u,"snapshot exception stays inside the host (bit of plugin b)");
        check(calls==std::vector<std::string>({"snapshot:a","snapshot:b","snapshot:c"}),"the plugins after a throwing snapshot still snapshot");
        calls.clear();save_all(list,module(),job,&record);
        check(fakes[1].writes==0 && fakes[0].writes==1 && fakes[2].writes==1,"the plugin whose snapshot failed is not written");
        std::vector<Entry> entries;check(read_manifest(module(),job,entries) && entries.size()==3 && entries[1].state==kFailed && entries[0].state==kWritten,"manifest records FAILED for it");
        check(has_event("sidecar_snapshot_failed:1,0,0") && has_event("fail_b"),"snapshot failure logged");
        reset_fakes();check(snapshot_all(list)==0 && snapshot_failed==0,"the next clean snapshot clears the failure");
    }
    // absent_failed: manifest says written, file gone
    reset_fakes();remove_all(job);save_all(list,module(),job,&record);
    {wchar_t f[MAX_PATH];path(module(),job,L"bbb",f,MAX_PATH,false);DeleteFileW(f);}
    events.clear();restore_all(list,module(),&job,&record);
    check(outcome(1)==kAbsentFailed,"absent_failed when a written sidecar vanished");
    // mismatch: manifest says written, file rejected by the plugin
    {wchar_t f[MAX_PATH];path(module(),job,L"ccc",f,MAX_PATH,false);write_atomic(f,"BAD",3);}
    events.clear();restore_all(list,module(),&job,&record);
    check(outcome(2)==kMismatch && fakes[2].restored.empty(),"mismatch when the file is rejected (plugin reset)");
    // manifest_stale: valid file that differs from the manifest hash is adopted
    {wchar_t f[MAX_PATH];path(module(),job,L"aaa",f,MAX_PATH,false);write_atomic(f,"OK:a-newer",10);}
    events.clear();restore_all(list,module(),&job,&record);
    check(outcome(0)==kManifestStale && fakes[0].restored=="OK:a-newer","manifest_stale adopts the valid file");
    // old save without manifest behaves as before
    {wchar_t f[MAX_PATH];path(module(),job,L"sidecars",f,MAX_PATH,false);DeleteFileW(f);}
    events.clear();restore_all(list,module(),&job,&record);
    check(outcome(0)==kRestored && fakes[0].restored=="OK:a-newer" && has_event("sidecar_manifest_load:0,0,0"),"no manifest: every plugin loads from its own file");
    // corrupt manifest is the same as none
    {wchar_t f[MAX_PATH];path(module(),job,L"sidecars",f,MAX_PATH,true);write_atomic(f,"garbage",7);}
    events.clear();restore_all(list,module(),&job,&record);
    check(outcome(0)==kRestored && has_event("sidecar_manifest_load:0,0,0"),"corrupt manifest ignored");
    // matching job null (no save): plugins reset
    events.clear();calls.clear();restore_all(list,module(),nullptr,&record);
    check(calls==std::vector<std::string>({"restore:a","restore:b","restore:c"}),"no matching save: every plugin still resets");
    // old versions: same save name, another archive version (expected after the slot is overwritten)
    {
        Job other{"cycle",binding_of(7)};save_all(list,module(),other,&record);
        events.clear();restore_all(list,module(),&job,&record);
        check(has_event("sidecar_old_versions:"),"files of another archive version are counted as old versions (log only)");
        check(exists([&]{static wchar_t f[MAX_PATH];path(module(),other,L"aaa",f,MAX_PATH,false);return f;}()),"old-version files are never deleted");
        remove_all(other);
    }
    remove_all(job);
    // s56c core.save_plugin: plugin b comes through a package entry (package_save.h -> contract -> core_ext_save.h). Every case below must
    // give the log lines, the call order, the sidecar bytes and the manifest bytes of the list with three built-in rows.
    {
        static const San14CoreSavePluginV1 entry_b=package_save::entry<&plugin_b>(20);
        static std::vector<const void *> offered;
        static San14HostApiV1 host={};
        host.size=sizeof(host);host.version=san14_host_abi;
        host.svc_get=[](const char *,uint32_t,uint32_t *) -> const void * {return nullptr;};
        host.svc_generation=[]() -> uint32_t {return 1;};
        host.ext_list=[](const char *point,uint32_t,const void **out,int max) -> int {
            if(strcmp(point,SAN14_EXT_CORE_SAVE_PLUGIN))return 0;
            int n=0;for(const void *p:offered)if(n<max)out[n++]=p;
            return static_cast<int>(offered.size());
        };
        Plugins<4> built,mixed;
        check(built.add(&plugin_c,30) && built.add(&plugin_a,10) && built.add(&plugin_b,20),"built-in list");
        const auto retake=[&] {mixed.clear();check(mixed.add(&plugin_c,30) && mixed.add(&plugin_a,10),"list without b");return core_ext_save::take(&host,mixed);};
        offered={&entry_b};
        core_ext_save::Taken t=retake();
        check(t.taken==1 && t.refused==0 && mixed.count==3 && !strcmp(mixed.rows[1]->name,"b") && mixed.order_hash()==built.order_hash(),"the entry takes b's place and the order hash is the same");
        check(core_ext_save::take(nullptr,mixed).taken==0 && mixed.count==3,"no broker: nothing taken");
        struct Result {std::vector<std::string> events,calls;std::vector<uint8_t> manifest,file;std::string restored;unsigned failed;};
        const Job same{"cycle.s14",binding_of(9)};
        const auto run=[&](const Plugins<4> &p,int what) {
            reset_fakes();remove_all(same);events.clear();calls.clear();
            fakes[0].live="OK:a";fakes[1].live=what==7?"":"OK:b";fakes[2].live="OK:c";
            fakes[1].active=what!=1;fakes[1].throws=what==2;fakes[1].fail=what==3;fakes[1].snap_throws=what==4;
            Result r;r.failed=snapshot_all(p);save_all(p,module(),same,&record);
            wchar_t f[MAX_PATH];
            path(module(),same,L"sidecars",f,MAX_PATH,false);r.manifest=read_file(f);
            path(module(),same,L"bbb",f,MAX_PATH,false);r.file=read_file(f);
            if(what==5)write_atomic(f,"garbage",7);
            begin_load_all(p);restore_all(p,module(),what==6?nullptr:&same,&record);
            r.restored=fakes[1].restored;r.events=events;r.calls=calls;snapshot_failed=0;return r;
        };
        static const char *const names[]={"plain","off","write throws","write fails","snapshot throws","file damaged","no matching save","empty file"};
        for(int what=0;what<8;++what) {
            const Result x=run(built,what),y=run(mixed,what);const std::string label=std::string("package entry = built-in row: ")+names[what];
            check(x.events==y.events,label+" (log)");check(x.calls==y.calls,label+" (calls)");check(x.manifest==y.manifest && !x.manifest.empty(),label+" (manifest)");
            check(x.file==y.file && x.restored==y.restored && x.failed==y.failed,label+" (file, restore, failed bits)");
        }
        // a package that is missing: no manifest entry, its file is not touched, and the package finds it again
        run(mixed,0);offered.clear();t=retake();check(t.taken==0 && t.refused==0 && mixed.count==2,"no package: the list without b");
        wchar_t f[MAX_PATH];path(module(),same,L"bbb",f,MAX_PATH,false);
        events.clear();save_all(mixed,module(),same,&record);
        check(has_event("sidecar_manifest:1,2,0") && read_file(f)==bytes_of("OK:b"),"no package: two manifest entries, b's file stays");
        offered={&entry_b};retake();events.clear();restore_all(mixed,module(),&same,&record);
        check(outcome(1)==kRestored && fakes[1].restored=="OK:b","the package is back: its file loads");
        // refused entries: a bad table never reaches the list
        San14CoreSavePluginV1 bad[5]={entry_b,entry_b,entry_b,entry_b,entry_b};
        bad[0].ext=L"..\\x";bad[1].write=nullptr;bad[2].owner="";bad[3].ext=L"abcdefghijkl";bad[4].size=8;
        offered={&bad[0],&bad[1],&bad[2],&bad[3],&bad[4]};t=retake();
        check(t.taken==0 && t.refused==4 && mixed.count==2,"bad entries are refused (the short table is not even listed)");
        offered={&entry_b,&entry_b,&entry_b};t=retake();
        check(t.taken==2 && t.refused==1 && mixed.count==4,"a full list refuses the rest");
        // not bound yet (no core.runtime): off, but the per-save state still resets
        package_save::ready=[]() {return false;};
        offered={&entry_b};retake();reset_fakes();fakes[1].live="OK:b";events.clear();save_all(mixed,module(),same,&record);
        check(has_event("sidecar_write:1,2,0") && fakes[1].writes==0,"an unbound package writes nothing (OFF)");
        package_save::ready=nullptr;
        remove_all(same);reset_fakes();
    }
    // audit1226-13 (S3): a save written with the switch off keeps the record of the feature. Built-in row and package entry alike.
    for(const bool package:{false,true}) {
        static const San14CoreSavePluginV1 entry_k=package_save::entry<&plugin_k>(20);
        static const void *offered[1]={&entry_k};
        San14HostApiV1 host={};host.size=sizeof(host);host.version=san14_host_abi;
        host.svc_get=[](const char *,uint32_t,uint32_t *) -> const void * {return nullptr;};host.svc_generation=[]() -> uint32_t {return 1;};
        host.ext_list=[](const char *point,uint32_t,const void **out,int max) -> int {if(strcmp(point,SAN14_EXT_CORE_SAVE_PLUGIN) || max<1)return 0;out[0]=offered[0];return 1;};
        Plugins<4> p;check(p.add(&plugin_c,30) && p.add(&plugin_a,10),"list");
        if(package)check(core_ext_save::take(&host,p).taken==1 && p.rows[1]->keep && !p.rows[0]->keep,"the entry's keep arrives");
        else check(p.add(&plugin_k,20),"built-in keep");
        const std::string tag=package?" (package)":" (built-in)";
        const Job on{"kept.s14",binding_of(1)},off{"kept.s14",binding_of(3)},later{"kept2.s14",binding_of(2)};
        for(const Job *j:{&on,&off,&later})remove_all(*j);
        const auto text=[](const Job &j) {return "OK:12345"+std::string(j.binding.begin(),j.binding.end())+"record";};
        const auto file=[](const Job &j) {wchar_t f[MAX_PATH];path(module(),j,L"bbb",f,MAX_PATH,false);const auto b=read_file(f);return std::string(b.begin(),b.end());};
        const auto save=[&](const Job &j,bool active) {fakes[1].active=active;events.clear();snapshot_all(p);save_all(p,module(),j,&record);};
        reset_fakes();begin_load_all(p);restore_all(p,module(),nullptr,&record);   // a new scenario
        save(off,false);check(file(off).empty() && !has_event("sidecar_kept"),"nothing yet to hand on"+tag);
        fakes[1].live=text(on);save(on,true);check(file(on)==text(on),"written while on"+tag);
        save(off,false);check(file(off)==text(off) && file(on)==text(on) && has_event("sidecar_kept:1,"),"off: the last file goes on with the new save's hash"+tag);
        {std::vector<Entry> e;check(read_manifest(module(),off,e) && e.size()==3 && e[1].state==kWritten && e[1].len==text(off).size(),"and the manifest knows it"+tag);}
        save(later,false);check(file(later)==text(later),"off for another save: from the handed-on file"+tag);
        // the game is started again with the switch off, saves twice, then on again
        reset_fakes();fakes[1].active=false;begin_load_all(p);restore_all(p,module(),&off,&record);
        remove_all(later);save(later,false);check(file(later)==text(later),"loaded and saved with the switch off"+tag);
        events.clear();fakes[1].active=true;begin_load_all(p);restore_all(p,module(),&later,&record);
        check(fakes[1].restored==text(later) && outcome(1)==kRestored,"on again: the record is back"+tag);
        // another game: nothing of the one before
        fakes[1].active=false;begin_load_all(p);restore_all(p,module(),nullptr,&record);remove_all(off);
        save(off,false);check(file(off).empty() && !has_event("sidecar_kept"),"a new scenario gets nothing of the game before"+tag);
        // a file without the hash in it goes on unchanged; a file that is gone or too long is not made up
        reset_fakes();fakes[1].live="OK:plain";save(on,true);save(off,false);check(file(off)=="OK:plain","a format without the hash"+tag);
        {wchar_t f[MAX_PATH];path(module(),off,L"bbb",f,MAX_PATH,false);DeleteFileW(f);}
        remove_all(later);save(later,false);check(file(later).empty(),"the file is gone: OFF as before"+tag);
        save(on,true);{wchar_t f[MAX_PATH];path(module(),on,L"bbb",f,MAX_PATH,false);const std::string big(kKeepMost+1,'x');write_atomic(f,big.data(),big.size());}
        save(later,false);check(file(later).empty(),"too long: not handed on"+tag);
        remove_all(later);fakes[0].active=false;save(later,true);{wchar_t f[MAX_PATH];path(module(),later,L"aaa",f,MAX_PATH,false);check(!exists(f),"a plugin without keep: not written while off"+tag);}
        for(const Job *j:{&on,&off,&later})remove_all(*j);
        begin_load_all(p);reset_fakes();
    }
    // classification table (pure)
    {
        Entry written={};written.state=kWritten;written.hash=binding_of(1);Entry off={};off.state=kOff;Entry failed={};failed.state=kFailed;
        check(classify(nullptr,false,false,Binding())==kAbsentNew && classify(nullptr,true,true,Binding())==kRestored,"classify: no entry");
        check(classify(&off,false,false,Binding())==kAbsentOff && classify(&off,true,true,Binding())==kManifestStale,"classify: off");
        check(classify(&written,false,false,Binding())==kAbsentFailed && classify(&written,true,false,Binding())==kMismatch &&
              classify(&written,true,true,binding_of(1))==kRestored && classify(&written,true,true,binding_of(2))==kManifestStale,"classify: written");
        check(classify(&failed,false,false,Binding())==kSaveFailed && classify(&failed,true,true,Binding())==kManifestStale,"classify: failed");
    }
    printf("{\"status\":\"save_host_fixture_passed\",\"checks\":%u,\"gameplay_verified\":false}\n",checks);
    return 0;
}
