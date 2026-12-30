// audit1226-4: src/native_save_limits.inl with the original's own machine code (31BDB0, 319000, 3FCBD0, 3FCC80, 32AA80) on tables made here.
// <unpacked game image>. A recording-free check, not in-game verification (docs/CHECKS.md).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>
#include "../src/fail_note.h"
#include "../src/layout_api.h"
using Obj=unsigned char *;
static Obj image;
static Obj pointer(Obj p,unsigned o) {return *reinterpret_cast<Obj *>(p+o);}
static unsigned dword(Obj p,unsigned o) {return *reinterpret_cast<unsigned *>(p+o);}
template<class T> static T fn(unsigned rva) {return reinterpret_cast<T>(image+rva);}
template<class T> static T next_pick(T next,unsigned rva) {return next?next:fn<T>(rva);}
static unsigned refusals;
static void log_event(const char *name,unsigned=0,unsigned=0,unsigned=0) {if(!strcmp(name,"save_limits_refused"))++refusals;}
#define COST_SCOPE(name) ((void)0)
static int editor_state=LAYOUT_STATE_INSTALLED;static HMODULE self_module;   // the scenario editor's own hooks at the load and the save
static int owner_state(const char *owner) {return strcmp(owner,"scenario_editor_play")?0:editor_state;}
namespace layout_client {static int call(unsigned,void *,void **) {return 1;}
static const San14LayoutApiV1 *get() {static San14LayoutApiV1 a;a.hook_owner_state=&owner_state;return &a;}}
#include "../src/native_save_limits.inl"
static int checks,failures;
static void ok(bool v,const char *what) {++checks;if(!v) {++failures;std::printf("FAIL %s\n",what);}}
static bool map_image(const char *path) {
    std::ifstream f(path,std::ios::binary);const std::vector<unsigned char> d{std::istreambuf_iterator<char>(f),{}};if(d.size()<4096)return false;
    const auto *nt=reinterpret_cast<const IMAGE_NT_HEADERS64 *>(d.data()+reinterpret_cast<const IMAGE_DOS_HEADER *>(d.data())->e_lfanew);
    image=static_cast<Obj>(VirtualAlloc(nullptr,nt->OptionalHeader.SizeOfImage,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE));if(!image)return false;
    memcpy(image,d.data(),nt->OptionalHeader.SizeOfHeaders);
    const auto *s=IMAGE_FIRST_SECTION(nt);
    for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i)if(s[i].PointerToRawData+static_cast<size_t>(s[i].SizeOfRawData)<=d.size())memcpy(image+s[i].VirtualAddress,d.data()+s[i].PointerToRawData,s[i].SizeOfRawData);
    const auto rel=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
    const intptr_t delta=reinterpret_cast<intptr_t>(image)-static_cast<intptr_t>(nt->OptionalHeader.ImageBase);
    for(unsigned at=0;at+8<=rel.Size;) {
        const auto *b=reinterpret_cast<const IMAGE_BASE_RELOCATION *>(image+rel.VirtualAddress+at);if(b->SizeOfBlock<8)break;
        const auto *w=reinterpret_cast<const WORD *>(b+1);
        for(unsigned i=0;i<(b->SizeOfBlock-8)/2;++i)if(w[i]>>12==IMAGE_REL_BASED_DIR64)*reinterpret_cast<intptr_t *>(image+b->VirtualAddress+(w[i]&0xFFF))+=delta;
        at+=b->SizeOfBlock;
    }
    return true;
}
// ---- a world of 2701 entries where the game has room for 1851: the ones behind belong to other tables
constexpr int kAll=2701,kOwn=1851;
struct Officer {void **vtable;int value,reads,writes;};
static Officer officers_made[kAll];static Obj table[kAll];
static void __fastcall officer_read(Obj self,Obj stream) {
    auto &o=*reinterpret_cast<Officer *>(self);
    if(dword(stream,0x20)==1) {++o.reads;fn<uint64_t(__fastcall *)(Obj,void *,unsigned)>(GA(GA_3FCBD0))(stream,&o.value,4);}
    else {++o.writes;}
}
static void *methods[8]={nullptr,nullptr,nullptr,nullptr,nullptr,reinterpret_cast<void *>(&officer_read)};
struct File {
    unsigned char stream[0x98]={};std::vector<unsigned char> bytes;
    explicit File(int count,int held=-1,int number=11) {
        const auto put=[&](int v) {const auto *p=reinterpret_cast<unsigned char *>(&v);bytes.insert(bytes.end(),p,p+4);};
        put(count);for(int i=0;i<(held<0?count:held);++i)put(100000+i);put(number);for(int i=0;i<64;++i)put(7);
        set();
    }
    void set() {*reinterpret_cast<unsigned *>(stream+0x20)=1;*reinterpret_cast<unsigned *>(stream+0x88)=0x66;
        *reinterpret_cast<unsigned char **>(stream+0x30)=bytes.data();*reinterpret_cast<unsigned char **>(stream+0x38)=bytes.data()+bytes.size();}
    size_t at() {return static_cast<size_t>(pointer(stream,0x30)-bytes.data());}
};
static void afresh() {for(int i=0;i<kAll;++i) {officers_made[i]={methods,-1,0,0};table[i]=reinterpret_cast<Obj>(&officers_made[i]);}refusals=0;save_limits::refused=0;}
static int touched(int from,int to) {int n=0;for(int i=from;i<to;++i)n+=officers_made[i].reads!=0;return n;}
static int written(int from,int to) {int n=0;for(int i=from;i<to;++i)n+=officers_made[i].value!=-1;return n;}
static int original(File &f) {return fn<int(__fastcall *)(Obj,Obj,int,Obj *)>(GA(GA_31BDB0))(nullptr,f.stream,11,table)&0xFF;}
static int ours(File &f) {return save_limits::officers(nullptr,f.stream,11,table)&0xFF;}
static int next_number(File &f) {int v=-1;fn<uint64_t(__fastcall *)(Obj,void *,unsigned)>(GA(GA_3FCBD0))(f.stream,&v,4);return v;}
static void loading() {
    afresh();{File f(kAll);ok(original(f)==1 && touched(kOwn,kAll)==kAll-kOwn,"the original alone: 850 objects of other tables are written over");}
    afresh();{File f(kAll);ok(ours(f)==0 && refusals==1 && touched(0,kAll)==0 && written(0,kAll)==0,"refused: no officer is touched");
        ok(dword(f.stream,0x50)==1 && f.at()==0,"the file counts one failure and stands still");
        ok(next_number(f)==0 && next_number(f)==0 && dword(f.stream,0x50)==1,"everything behind it reads as nothing");}
    for(const int n:{kOwn,1,0}) {
        afresh();File a(n),b(n);const int first=original(a),got=touched(0,kAll);afresh();
        ok(ours(b)==first && first==1 && touched(0,kAll)==got && got==n && a.at()==b.at() && !dword(b.stream,0x50) && !refusals,"a save the game has room for: as the original");
    }
    afresh();{File f(kOwn+1);ok(ours(f)==0 && refusals==1 && touched(0,kAll)==0,"one more than there is room for: refused");}
    afresh();{File f(kAll,3);f.stream[0x50]=1;ok(ours(f)==0 && refusals==0 && dword(f.stream,0x50)==1,"a file that failed before: left to the original");}
    afresh();{File f(kAll);*reinterpret_cast<unsigned char **>(f.stream+0x30)=f.bytes.data()+f.bytes.size()-2;save_limits::entries(f.stream);ok(save_limits::entries(f.stream)==-1,"two bytes left: not looked at");}
    // our room (or another mod's) is in: the number the game writes is not the original's any more
    afresh();{DWORD old;Obj at=image+GA(GA_317630)+0x17;unsigned char was[8];memcpy(was,at,8);VirtualProtect(at,8,PAGE_EXECUTE_READWRITE,&old);
        for(const int way:{0,1}) {
            if(way==0)at[0]=0xE9;else {const int more=kAll;memcpy(at+4,&more,4);}
            afresh();File f(kAll);ok(ours(f)==1 && touched(0,kAll)==kAll && !refusals,way?"another mod's larger number: let through":"the longer table is in: the save opens");
            memcpy(at,was,8);
        }}
    // the game writes through the same function: how many is in its own hands
    afresh();{File f(kAll);*reinterpret_cast<unsigned *>(f.stream+0x20)=0;ok(save_limits::entries(f.stream)==-1,"saving: not looked at");}
}
// ---- a save of a scenario with new cities: the editor's file beside it says so
struct Task {alignas(8) unsigned char bytes[0x90]={};std::string path;
    explicit Task(const char *p):path(p) {const char *s=path.c_str();memcpy(bytes+0x50,&s,8);*reinterpret_cast<uint64_t *>(bytes+0x60)=path.size();*reinterpret_cast<uint64_t *>(bytes+0x68)=path.size()<16?16:path.size();}};
static void new_cities() {
    const std::wstring folder=save_limits::saves_folder();
    ok(!folder.empty(),"the folder of the editor's files");
    for(size_t at=folder.find(L"\\AI_TacticsMod");at!=std::wstring::npos;at=folder.find(L'\\',at+1))CreateDirectoryW(folder.substr(0,at).c_str(),nullptr);
    Task task("C:\\saves\\auto_12.s14");
    ok(editor_mark::context_path(task.bytes)==task.path && editor_mark::file_name(task.path)==editor_mark::file_name("c:/SAVES/AUTO_12.S14").replace(0,11,L"auto_12.s14"),"the same save however it is written");
    const std::wstring name=folder+editor_mark::file_name(task.path);
    const auto put=[&](const std::string &text) {std::ofstream(name.c_str(),std::ios::binary)<<text;};
    const auto load=[&](File &f) {return save_limits::officers(task.bytes,f.stream,11,table)&0xFF;};
    const std::string head="san14-scenario-edit 2\nname a\nbase 7\n";
    struct Case {const char *lines;bool needs;} cases[]={{"",false},{"terrain 100 3\n",false},{"basecreate 65854 12 3\n",true},{"basefound 62 4 9\n",true},{"basefound 12 4 9\n",false},{"basefoundx 99 1\n",false}};   // 65854 = 1013Eh: number 62
    for(const Case &c:cases)for(const int state:{0,int(LAYOUT_STATE_REFUSED),int(LAYOUT_STATE_INSTALLED),int(LAYOUT_STATE_CHAINED)}) {
        put(head+c.lines);editor_state=state;afresh();File f(100);
        const bool out=c.needs && (state==0 || state==LAYOUT_STATE_REFUSED);const int r=load(f);
        ok(out?r==0 && refusals==1 && save_limits::refused==-1 && touched(0,kAll)==0 && dword(f.stream,0x50)==1:r==1 && !refusals && touched(0,kAll)==100,
           out?"new cities without the editor: refused":"nothing the editor has to bring, or the editor is there: as the original");
    }
    DeleteFileW(name.c_str());editor_state=0;
    afresh();{File f(100);ok(load(f)==1 && !refusals,"no file of the editor beside the save: as the original");}
    afresh();{File f(kAll);put(head+"basefound 62 4 9\n");ok(load(f)==0 && refusals==1 && save_limits::refused==kAll,"both: the officers are said");DeleteFileW(name.c_str());}
    afresh();{File f(100);ok((save_limits::officers(nullptr,f.stream,11,table)&0xFF)==1,"no task: not asked");}
    editor_state=LAYOUT_STATE_INSTALLED;
}
// ---- the text of the window: 32AA80 itself, with the game's text table and memory answered here
static void *__fastcall get_memory(size_t n) {return malloc(n);}
static void __fastcall give_back(void *p) {free(p);}
static void __fastcall ready(Obj) {}
static const wchar_t *__fastcall said(Obj,int number) {return number==0x272C?L"불러올 수 없습니다":L"?";}
static void to(unsigned rva,void *target) {Obj p=image+rva;const unsigned char head[6]={0xFF,0x25,0,0,0,0};memcpy(p,head,6);memcpy(p+6,&target,8);}
static std::wstring window(int code,int was_refused) {
    static std::vector<unsigned char> root;root.assign(0x87300,0);
    *reinterpret_cast<uint64_t *>(root.data()+0x87250)=7;   // an empty text: room for 7
    save_limits::refused=was_refused;
    save_limits::text(root.data(),code,nullptr,1);
    const uint64_t n=*reinterpret_cast<uint64_t *>(root.data()+0x87248),room=*reinterpret_cast<uint64_t *>(root.data()+0x87250);
    const wchar_t *p=room>7?*reinterpret_cast<wchar_t **>(root.data()+0x87238):reinterpret_cast<wchar_t *>(root.data()+0x87238);
    return std::wstring(p,static_cast<size_t>(n));
}
static void words() {
    to(0x3F90E0,reinterpret_cast<void *>(&get_memory));to(0x3F9170,reinterpret_cast<void *>(&give_back));to(0x30C380,reinterpret_cast<void *>(&ready));
    static void *texts[4]={nullptr,reinterpret_cast<void *>(&said)};*reinterpret_cast<void ***>(image+0x1A26440)=texts;
    const std::wstring plain=window(-222,0),more=window(-222,kAll),cities=window(-222,-1);
    ok(plain==L"불러올 수 없습니다","another failure: the original's text alone");
    ok(more==plain+save_limits::kReason && cities==plain+save_limits::kReasonBases,"refused here: one more line says why");
    ok(!save_limits::refused && window(-222,0)==plain,"and only that once");
    size_t widest=0,run=0;for(const wchar_t c:std::wstring(save_limits::kReason)+save_limits::kReasonBases) {run=c==L'\n'?0:run+1;widest=run>widest?run:widest;}
    ok(widest<=26,"every line is short enough for that window");
}
int main(int argc,char **argv) {
    if(argc<2 || !map_image(argv[1])) {std::puts("the unpacked game image is needed");return 2;}
    ok(save_limits::original_room(),"317647 says 1851 in this build");
    const auto call=[](unsigned at) {return image[at]==0xE8?at+5+*reinterpret_cast<int *>(image+at+1):0u;};
    ok(call(GA(GA_323593))==GA(GA_31BDB0) && call(GA(GA_32BC7E))==GA(GA_32AA80),"the two CALLs");
    loading();new_cities();words();
    std::printf("{\"status\":\"%s\",\"checks\":%d}\n",failures?"failed":"save_limits_fixture_passed",checks);
    return failures?1:0;
}
