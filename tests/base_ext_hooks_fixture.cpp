// Stage 1 hooks of the base number extension (src/native_base_ext.inl) on the game's own code: the analysis copy of the EXE is mapped from
// disk into private memory, the nine places are patched the way SAN14_Layout.dll writes a hook_span (E9 rel32 + NOP), and the mapped code
// runs on a fake world. Never the live game.
//   base_ext_hooks_fixture <unpacked game exe>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <psapi.h>
#include <stdarg.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <initializer_list>
#include <string>
#include <vector>
#include <deque>
#include <map>
#include "../src/game_addresses.h"
#include "../src/layout_api.h"
#include "../src/scenario_editor_model.h"   // the world table offsets
using Obj=uint8_t *;
static Obj image;
static const San14LayoutApiV1 *layout;
static std::vector<std::string> lines;
static void editor_log(const char *event,unsigned a=0,unsigned b=0) {char t[160];snprintf(t,sizeof(t),"%s %X %X",event,a,b);lines.push_back(t);}
namespace fail_note {static std::vector<std::string> notes;   // what the release build keeps for a report (src/fail_note.h), no file here
static void add(const char *what,const char *format,...) {char t[160];va_list l;va_start(l,format);vsnprintf(t,sizeof(t),format,l);va_end(l);notes.push_back(std::string(what)+" "+t);}}
static Obj pointer(Obj p,unsigned off) {return *reinterpret_cast<Obj *>(p+off);}
static std::wstring game_folder() {return L"Z:\\no such folder";}
static Obj world_root;
static sedit::World game_world() {return sedit::World{world_root,nullptr};}
static unsigned noted;
static void fixdefs_note(uint8_t *,uint8_t *,unsigned,unsigned) {++noted;}
// what the editor DLL has beside it: calls by RVA, the clock, the 3D objects and labels
template<class F> static F fn(unsigned id) {return reinterpret_cast<F>(image+GA(id));}
static unsigned long long now_ms() {return 0;}
static std::vector<std::string> shown;
namespace edit {static sedit::EditSet current;}   // the edit list of the running game
namespace models {
static bool ready() {return false;}
static unsigned label_call(unsigned at,unsigned slot,Obj) {shown.push_back("label "+std::to_string(at)+" "+std::to_string(slot));return 0;}
static void place(const sedit::World &,unsigned area) {shown.push_back("model "+std::to_string(area));}
static void labels(const sedit::World &,unsigned area) {shown.push_back("name "+std::to_string(area));}
}
namespace tribes {static unsigned moved;static bool settled(unsigned force) {return force && force==moved;}}   // map1224-16: the tribe the scenario set down elsewhere (the DLL: scenario_editor_dll.cpp)
// ships1226, troops1227: the index files of the game with our two banks in them, so the pool grows here as in the game; no_troops = the ships alone
static bool no_troops;
static unsigned dword(Obj p,unsigned off) {return *reinterpret_cast<unsigned *>(p+off);}
static bool read_file(const std::wstring &path,std::string &out) {
    const bool sets=path.find(L"KIDSSystemResource.rdb")!=std::wstring::npos;if(!sets && path.find(L"CharacterEditor.rdb")==std::wstring::npos)return false;
    out.assign(16,0);const uint32_t head=16;memcpy(&out[0],"_DRK0000",8);memcpy(&out[8],&head,4);
    for(unsigned k=0;k<(sets?1u:sedit::NewShips+(no_troops?0u:sedit::TroopShapes));++k) {
        char where[24];snprintf(where,sizeof(where),"1a0@%04x#%s",sets?sedit::ShipSetsRecord:0x3c04u,k<sedit::NewShips?"1e":"1f");const uint32_t text=static_cast<uint32_t>(strlen(where)+1),size=40+text,id=sets?sedit::ShipSetsKtid:k<sedit::NewShips?sedit::ship_g1m()[k]:sedit::troop_row(k-sedit::NewShips+1).g1m;
        const size_t at=out.size();out.resize(at+((size+3u)&~3u),0);memcpy(&out[at],"IDRK0000",8);memcpy(&out[at+8],&size,4);memcpy(&out[at+16],&text,4);memcpy(&out[at+36],&id,4);memcpy(&out[at+40],where,text);
    }
    return true;
}
#include "../src/scenario_editor_ship_models.inl"
#include "../src/native_base_ext.inl"
using namespace base_ext_hooks;
static int checks,fails;
static void check(bool ok,const char *what,unsigned a=0,unsigned b=0) {++checks;
#ifdef TRACE_CHECKS   // a crash: the last line is the check before it
    static const char *last;if(what!=last) {last=what;fprintf(stderr,"%s\n",what);}
#endif
    if(!ok){++fails;if(fails<40)printf("FAIL %s (%X %X)\n",what,a,b);}}
static bool map_exe(const char *path) {
    FILE *f=nullptr;if(fopen_s(&f,path,"rb") || !f)return false;
    fseek(f,0,SEEK_END);std::vector<uint8_t> file(static_cast<size_t>(ftell(f)));fseek(f,0,SEEK_SET);
    const bool read=fread(file.data(),1,file.size(),f)==file.size();fclose(f);if(!read)return false;
    auto nt=reinterpret_cast<IMAGE_NT_HEADERS64 *>(file.data()+reinterpret_cast<IMAGE_DOS_HEADER *>(file.data())->e_lfanew);
    image=static_cast<Obj>(VirtualAlloc(reinterpret_cast<void *>(nt->OptionalHeader.ImageBase),nt->OptionalHeader.SizeOfImage,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE));   // absolute pointers (vtables) work there
    if(!image)image=static_cast<Obj>(VirtualAlloc(nullptr,nt->OptionalHeader.SizeOfImage,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE));
    if(!image)return false;
    memcpy(image,file.data(),nt->OptionalHeader.SizeOfHeaders);
    auto s=IMAGE_FIRST_SECTION(nt);
    for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i)if(s[i].SizeOfRawData)
        memcpy(image+s[i].VirtualAddress,file.data()+s[i].PointerToRawData,std::min<size_t>(s[i].SizeOfRawData,file.size()-s[i].PointerToRawData));
    return true;
}
// ---- a stand-in for Layout: checks the expected bytes and writes E9 rel32 + NOP at once
static unsigned refuse=99,spans;static std::string first_owner;
static int span(const char *owner,uint32_t rva,const uint8_t *expect,uint32_t len,void *to,uint32_t flags) {
    if(first_owner.empty())first_owner=owner;
    if(spans++==refuse || memcmp(image+rva,expect,len) || flags!=LAYOUT_ALL_OR_NONE)return 0;
    check(rva/16==(rva+len-1)/16,"one 16-byte block (one atomic write)",rva);
    const long long rel=static_cast<Obj>(to)-(image+rva+5);check(rel==static_cast<int>(rel),"relay in E9 reach");
    const int r=static_cast<int>(rel);image[rva]=0xE9;memcpy(image+rva+1,&r,4);memset(image+rva+5,0x90,len-5);
    return static_cast<int>(spans);
}
static int state(int h) {return h>0?LAYOUT_STATE_INSTALLED:0;}
// ---- runs the mapped code from a place to the instruction after its division with every register known
enum {AX,CX,DX,BX,SP,BP,SI,DI,R8,R9,R10,R11,R12,R13,R14,R15};
struct Regs {uint64_t r[16];uint8_t xmm[6][16];};
static Regs in,regs_out;static uint64_t saved_rsp;static Obj thunks;
static void build_thunks() {
    thunks=static_cast<Obj>(VirtualAlloc(nullptr,4096,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE));
    Code c{thunks};   // enter(rcx = target)
    c.put({0x53,0x55,0x56,0x57,0x41,0x54,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x83,0xEC,0x48});
    c.put({0x48,0x89,0x0D});c.rip(thunks+1024,0);                       // target cell
    c.put({0x48,0xB8});c.u64(&saved_rsp);c.put({0x48,0x89,0x20});
    c.put({0x48,0xB8});c.u64(&in);
    for(unsigned i=0;i<6;++i)c.put({0x0F,0x10,static_cast<uint8_t>(0x80|i<<3)}),c.u32(128+16*i);
    for(unsigned i=1;i<16;++i)if(i!=SP)c.put({static_cast<uint8_t>(i<8?0x48:0x4C),0x8B,static_cast<uint8_t>(0x40|(i&7)<<3),static_cast<uint8_t>(8*i)});
    c.put({0x48,0x8B,0x00,0xFF,0x25});c.rip(thunks+1024,0);
    c.at=thunks+2048;        // capture
    c.put({0x48,0xA3});c.u64(&regs_out);c.put({0x48,0xB8});c.u64(&regs_out);
    for(unsigned i=1;i<16;++i)c.put({static_cast<uint8_t>(i<8?0x48:0x4C),0x89,static_cast<uint8_t>(0x40|(i&7)<<3),static_cast<uint8_t>(8*i)});
    for(unsigned i=0;i<6;++i)c.put({0x0F,0x11,static_cast<uint8_t>(0x80|i<<3)}),c.u32(128+16*i);
    c.put({0x48,0xB8});c.u64(&saved_rsp);c.put({0x48,0x8B,0x20,0x48,0x83,0xC4,0x48,0x41,0x5F,0x41,0x5E,0x41,0x5D,0x41,0x5C,0x5F,0x5E,0x5D,0x5B,0xC3});
    c.at=thunks+1536;c.put({0x41,0xBB});c.u32(0x5EC0);c.jump(thunks+2048);   // a second exit: r11d = 5EC0h, then the capture
}
static void run(unsigned rva) {memset(&regs_out,0,sizeof(regs_out));reinterpret_cast<void(__fastcall *)(void *)>(thunks)(image+rva);regs_out.r[SP]-=saved_rsp;}   // 0 = the stack is where it was
// ---- the fake world
static std::vector<uint8_t> root(0x80000),city(0x4960),gate(0x880),building(0x17760),ext_city(0x40+194*0x168),ext_gate(0x40+194*0xC0);
static uintptr_t cell;static uint64_t magic;
static uintptr_t base(std::vector<uint8_t> &v) {return reinterpret_cast<uintptr_t>(v.data())+8;}
static void set_world(bool on) {
    *reinterpret_cast<uintptr_t *>(root.data()+0xDD38)=base(city);*reinterpret_cast<uintptr_t *>(root.data()+0xDED8)=base(gate);
    *reinterpret_cast<uintptr_t *>(root.data()+0x6DA98)=base(building);
    *reinterpret_cast<Obj *>(image+GA(GA_2780F60))=on?root.data():nullptr;
}
static void prepare_site(unsigned site,uintptr_t p) {
    for(unsigned i=0;i<16;++i)in.r[i]=0x1111111111111111ull*(i+1)&0x7FFFFFFFFFFFFFFFull;
    for(unsigned i=0;i<6;++i)memset(in.xmm[i],0xA0+i,16);
    in.r[AX]=in.r[R8]=reinterpret_cast<uint64_t>(root.data());
    if(site==CityListed) {cell=p;in.r[CX]=reinterpret_cast<uint64_t>(&cell);in.r[R8]=base(city);in.r[R10]=magic;}
    else in.r[rows[site].in==RegCx?CX:DX]=p;
}
static uint64_t call(unsigned site,uintptr_t p) {
    const uint64_t v=reinterpret_cast<uint64_t(__fastcall *)(uintptr_t)>(image+GA(rows[site].id))(p);
    return site==BuildingCity || site==BuildingGate?static_cast<uint32_t>(v):v;
}
static std::vector<uintptr_t> objects(unsigned site) {
    std::vector<uintptr_t> v;
    const bool b=site==BuildingCity || site==BuildingGate,g=site==GateNumber || site==GateBind;
    const uintptr_t first=b?base(building):g?base(gate):base(city);const unsigned n=b?3001:g?11:52,stride=b?0x20:g?0xC0:0x168;
    for(unsigned i=0;i<n;++i)v.push_back(first+i*stride);
    v.push_back(first+stride/2);v.push_back(first-stride);v.push_back(0);   // not an object, before the block, null
    return v;
}
static bool same(const Regs &a,const Regs &b) {return !memcmp(a.r,b.r,sizeof(a.r)) && !memcmp(a.xmm,b.xmm,sizeof(a.xmm));}
static unsigned long long fnv(unsigned rva,unsigned size,bool restore) {
    unsigned long long h=0xcbf29ce484222325ull;
    for(unsigned i=0;i<size;++i)h=(h^(restore && i<7?base_ext_site::original_byte(rva,GA(GA_2780F60),i):image[rva+i]))*0x100000001b3ull;
    return h;
}
#include "base_create_hooks_part.h"
#ifdef TRACE_CHECKS
static LONG WINAPI crash(EXCEPTION_POINTERS *e) {
    fprintf(stderr,"CRASH code=%lX ip=%p game=%llX relay=%llX addr=%llX\n",e->ExceptionRecord->ExceptionCode,e->ExceptionRecord->ExceptionAddress,static_cast<unsigned long long>(static_cast<Obj>(e->ExceptionRecord->ExceptionAddress)-image),
        static_cast<unsigned long long>(static_cast<Obj>(e->ExceptionRecord->ExceptionAddress)-relay),static_cast<unsigned long long>(e->ExceptionRecord->ExceptionInformation[1]));
    const uint64_t *sp=reinterpret_cast<uint64_t *>(e->ContextRecord->Rsp);for(unsigned i=0;i<60;++i)if(sp[i]-reinterpret_cast<uint64_t>(image)<0x3000000)fprintf(stderr,"  stack+%X game %llX\n",i*8,static_cast<unsigned long long>(sp[i]-reinterpret_cast<uint64_t>(image)));
    fflush(stdout);return EXCEPTION_EXECUTE_HANDLER;
}
#endif
int main(int argc,char **argv) {
#ifdef TRACE_CHECKS
    SetUnhandledExceptionFilter(&crash);
#endif
    if(argc<2 || !map_exe(argv[1])) {printf("cannot map the EXE\n");return 1;}
    San14LayoutApiV1 api{};api.hook_span=&span;api.hook_state=&state;layout=&api;
    build_thunks();set_world(true);
    for(unsigned at=GA(GA_234B20);at<GA(GA_234B20)+0xF0;++at)if(image[at]==0x49 && image[at+1]==0xBA)memcpy(&magic,image+at+2,8);
    check(magic!=0,"234B20 loads its divisor before the loop");
    check(untouched()==0xF,"the four functions that stay hold the original bytes",untouched());
    std::vector<std::vector<uint8_t>> kept;
    for(const Row &r:rows)kept.emplace_back(image+GA(r.id),image+GA(r.id)+0x180);
    // The instruction after each division becomes a jump to the capture thunk (the test's own change, before and after the hooks alike).
    for(unsigned s=0;s<SiteCount;++s)if(rows[s].resume) {Code c{image+GA(rows[s].id)+rows[s].resume};c.jump(thunks+2048);}
    const unsigned long long h1=fnv(GA(GA_233FF0),0x27,false),h2=fnv(GA(GA_234570),0x1E,false);
    // original answers
    std::vector<uint64_t> heads[4];std::vector<Regs> inner[SiteCount];
    auto sweep=[&](auto visit) {for(unsigned s=0;s<SiteCount;++s) {unsigned k=0;for(uintptr_t p:objects(s))visit(s,k++,p);}};
    sweep([&](unsigned s,unsigned,uintptr_t p) {if(!rows[s].resume)heads[s].push_back(call(s,p));else {prepare_site(s,p);run(GA(rows[s].id)+rows[s].at);inner[s].push_back(regs_out);}});
    check(heads[CityNumber][51]==51 && heads[GateNumber][10]==10 && heads[BuildingCity][0x33]==1 && heads[BuildingCity][0x34]==0 && heads[BuildingGate][0x3D]==1 && heads[BuildingGate][0x3E]==0,"the mapped code answers as the library says");
    for(unsigned s=AreaBegin;s<SiteCount;++s)check(static_cast<uint32_t>(inner[s][7].r[DX])==7,"the division of each place leaves the number in EDX",s);
    // a changed place: nothing is registered
    const unsigned changed=GA(GA_2258C0)+0x13;image[changed]^=1;install();image[changed]^=1;
    check(spans==0 && !relay && lines.back()=="base_ext_rejected 7 2258C0","one changed place keeps every place original");
    check(fail_note::notes.size()==1 && fail_note::notes.back()=="editor.gates ext bad=7 at=2258C0","and a report can say which place");
    new_places_before();
    install();set_world(true);
    check(relay && spans==SiteCount+kMore && first_owner=="scenario_editor_base_ext" && std::find(lines.begin(),lines.end(),"base_ext_registered 1FF 9")!=lines.end(),"nine spans under one owner");
    for(unsigned s=0;s<SiteCount;++s)check(image[GA(rows[s].id)+rows[s].at]==0xE9,"patched",s);
    for(unsigned s=0;s+1<SiteCount;++s) {const Obj e=relay+(s+1)*kStub;bool room=true;for(Obj q=e-16;q<e;++q)room=room && !*q;check(room,"a relay stays inside its slot",s);}
    log_state();check(lines.back()=="base_ext_hooks 1FF F","state line");
    // no extension block: the same answer and the same registers everywhere
    for(unsigned round=0;round<3;++round)sweep([&](unsigned s,unsigned k,uintptr_t p) {
        if(!rows[s].resume)check(call(s,p)==heads[s][k],"no extension: entry answer",s,k);
        else {prepare_site(s,p);run(GA(rows[s].id)+rows[s].at);check(same(regs_out,inner[s][k]),"no extension: every register as the original",s,k);}
    });
#ifndef NO_RUNTIME_LOG
    check(samples>0 && mismatches==0,"sampled comparison runs and agrees",static_cast<unsigned>(samples),static_cast<unsigned>(mismatches));
    for(unsigned s=0;s<SiteCount;++s)check(data->calls[s]==3*objects(s).size(),"call counter",s,data->calls[s]);
    log_calls(1);check(lines.back()=="base_ext_when 1 1FF" && lines[lines.size()-2].rfind("base_ext_compare ",0)==0,"count lines");
#else
    check(samples==0 && data->calls[0]==0,"public build: no counters");
    {const size_t n=lines.size();log_calls(1);check(lines.size()==n && !game_folder().empty(),"public build: no count lines");}
#endif
    // path_fast's view of the two entries it hashes
    check(base_ext_site::ours(image,GA(GA_233FF0)) && base_ext_site::ours(image,GA(GA_234570)),"our entry patch is recognised");
    check(fnv(GA(GA_233FF0),0x27,true)==h1 && fnv(GA(GA_234570),0x1E,true)==h2 && fnv(GA(GA_233FF0),0x27,false)!=h1,"the original bytes are read back");
    check(!base_ext_site::ours(image,GA(GA_22F930)) && !base_ext_site::ours(image,0),"an original entry is not ours");
    {uint8_t save[7];memcpy(save,image+GA(GA_233FF0),7);
     auto foreign=static_cast<Obj>(VirtualAlloc(relay+0x100000,4096,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE));check(foreign!=nullptr,"foreign page");
     for(int where=0;where<2;++where) {
         const int rel=static_cast<int>((where?image+0x1000:foreign+64)-(image+GA(GA_233FF0)+5));memcpy(image+GA(GA_233FF0)+1,&rel,4);
         check(!base_ext_site::ours(image,GA(GA_233FF0)),"another owner's jump is not ours",where);
     }
     const int none=0x7FFF0000;memcpy(image+GA(GA_233FF0)+1,&none,4);
     check(!base_ext_site::ours(image,GA(GA_233FF0)),"a jump to unmapped memory is refused without a read");
     memcpy(image+GA(GA_233FF0),save,7);}
    // an extension block (made by this test only): model numbers for its objects, original numbers for every old object
    new_places_after();
    table.begin();check(table.add(62,base_ext::City) && table.add(63,base_ext::Gate) && table.add(255,base_ext::City),"three extension bases");
    ext_city_first=base(ext_city);ext_gate_first=base(ext_gate);data->live=1;
    sweep([&](unsigned s,unsigned k,uintptr_t p) {
        const bool bld=s==BuildingCity || s==BuildingGate;
        uint64_t want=!rows[s].resume?heads[s][k]:static_cast<uint32_t>(inner[s][k].r[DX]);
        if(bld && (k==62 || k==255))want=s==BuildingCity;
        if(bld && k==63)want=s==BuildingGate;
        if(!rows[s].resume)check(call(s,p)==want,"extension on: old object, entry",s,k);
        else {prepare_site(s,p);run(GA(rows[s].id)+rows[s].at);check(regs_out.r[DX]==want,"extension on: old object, inside",s,k);}
    });
    for(unsigned s=0;s<SiteCount;++s) {
        if(s==BuildingCity || s==BuildingGate)continue;
        const bool g=s==GateNumber || s==GateBind;
        for(unsigned n=62;n<=255;++n) {
            const uintptr_t p=g?ext_gate_first+(n-62)*0xC0:ext_city_first+(n-62)*0x168;const unsigned want=g?n-0x33:n;
            if(!rows[s].resume) {check(call(s,p)==want,"extension object, entry",s,n);continue;}
            prepare_site(s,p);run(GA(rows[s].id)+rows[s].at);check(regs_out.r[DX]==want,"extension object, inside",s,n);
            // every register the original keeps up to this point is kept by the relay too
            for(unsigned i=0;i<16;++i)if(i!=AX && i!=DX && i!=SP && inner[s][7].r[i]==in.r[i])check(regs_out.r[i]==in.r[i],"register kept",s,i);
            check(regs_out.r[SP]==0 && !memcmp(regs_out.xmm,in.xmm,sizeof(in.xmm)),"stack and xmm0-5 kept",s);
        }
    }
    // world pointer 0 (before 328390): the places that get the world in a register answer as the original even with a block
    set_world(false);
    for(unsigned s=AreaBegin;s<SiteCount;++s) {prepare_site(s,s==GateBind?base(gate)+3*0xC0:base(city)+3*0x168);run(GA(rows[s].id)+rows[s].at);check(same(regs_out,inner[s][3]),"no world: original instructions",s);}
    set_world(true);data->live=0;
    for(unsigned s=0;s<SiteCount;++s) {   // outside its own span and the test's capture jump nothing changed
        const Row &r=rows[s];bool clean=true;const Obj f=image+GA(r.id);
        for(unsigned i=0;i<0x180;++i)if(!(i>=r.at && i<r.at+r.len) && !(r.resume && i>=r.resume && i<r.resume+14)) {
            bool other=false;for(unsigned t=0;t<SiteCount;++t)if(t!=s) {const unsigned a=GA(rows[t].id),x=GA(r.id)+i;
                other=other || (x>=a+rows[t].at && x<a+rows[t].at+rows[t].len) || (rows[t].resume && x>=a+rows[t].resume && x<a+rows[t].resume+14);}
            clean=clean && (other || f[i]==kept[s][i]);
        }
        check(clean,"no byte outside the span changed",s);
    }
    printf("{\"fixture\":\"base_ext_hooks\",\"checks\":%d,\"fails\":%d}\n",checks,fails);
    return fails?1:0;
}
