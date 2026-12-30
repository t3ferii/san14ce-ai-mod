// adjramp1226: src/adjacency_ramp.h (the charge of every region) and src/native_adjacency_ramp.inl (hooks, daily step, save file).
// Without arguments: rules, file format, 500 armies' cost. Mock data, not the game.
// With <unpacked game image> <world file>: the original's own machine code (2AAF30, 2B2A90, 430670) runs in this process on a recorded game,
// with our three CALLs published in it (docs/CHECKS.md: a recording check, not in-game verification).
#pragma warning(disable:4505)   // native_adjacency.inl: only its hook of 2B2A90 runs here
#define SPLIT_PACKAGE
#include "../src/native_core.inl"
#include "../src/package_core.h"
#include "../src/package_save.h"
#include "../src/native_adjacency_ramp.inl"
// The 숙련 설정 hook of 2B2A90 itself (SAN14_Convenience.dll compiles this text), to run it together with ours.
#include "../src/native_adjacency.inl"
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <cmath>
static __declspec(thread) unsigned char tls_block[256]={1};   // the original's static guards read [TLS block + 0x10]
static int checks,failures;
static void ok(bool v,const char *what) {++checks;if(!v) {++failures;std::printf("FAIL %s\n",what);}}
static ModFeatures features;
using namespace adjacency_ramp;
static List make(std::initializer_list<std::pair<unsigned,unsigned>> l) {List r;for(auto &p:l) {r.region[r.count]=static_cast<uint16_t>(p.first);r.percent[r.count++]=static_cast<uint16_t>(p.second);}return r;}
static void rules() {
    ok(days_of(0)==30 && days_of(1)==30 && days_of(2)==20 && days_of(3)==10 && days_of(4)==40,"days of the choices");
    for(unsigned c=1;c<=4;++c)ok(per_day(c)*days_of(c)==100*Unit,"a full region takes exactly the chosen days");
    const List seven=make({{10,100},{11,100},{12,100},{13,100},{14,100},{15,100},{16,100}});
    Record r;step(r,seven,0,false);
    ok(r.present && score(&r,seven,700)==0,"a new army starts at 0");
    for(int d=0;d<15;++d)step(r,seven,per_day(1),false);
    ok(score(&r,seven,700)==350,"15 days: half, all seven regions at the same time");
    // half of the regions change: the kept ones go on, the lost ones are gone, the new ones start at 0
    const List moved=make({{10,100},{11,100},{20,100},{21,100}});
    step(r,moved,0,false);
    ok(score(&r,moved,400)==100 && r.count==4,"moved: 2 x 50 of the kept, 0 of the new, nothing of the lost");
    step(r,seven,0,false);
    ok(score(&r,seven,700)==100,"back again: a region that was left starts at 0");
    const List low=make({{10,30},{11,100}});
    step(r,low,0,false);ok(r.charge[0]==30*Unit && score(&r,low,130)==80,"occupation down: cut to it at once");
    step(r,make({{10,100},{11,100}}),0,false);ok(r.charge[0]==30*Unit,"occupation up again: from where it was");
    for(int d=0;d<40;++d)step(r,seven,per_day(1),false);
    ok(score(&r,seven,700)==700,"never above the original");
    Record full_one;step(full_one,seven,0,true);ok(score(&full_one,seven,700)==700,"an older save: full");
    Record part;step(part,make({{10,40}}),9*per_day(1),false);ok(score(&part,make({{10,40}}),40)==30,"first seen nine days later: nine days");
    ok(score(nullptr,seven,700)==0 && score(&r,List(),500)==500 && score(&r,seven,0)==0,"no record = 0, no list = the original, 0 stays 0");
    ok(turn_start(3600,3599)==3600 && turn_start(3607,3600)==3600 && turn_start(3607,3603)==3603 && turn_start(3617,3603)==3610,"the day an army left");
}
static void file() {
    auto t=std::make_unique<Table>(),back=std::make_unique<Table>();
    Binding b={};b[0]=7;
    step((*t)[5],make({{1,50},{343,100}}),per_day(1)*3,false);step((*t)[6000],make({{9,1}}),0,true);step((*t)[77],List(),0,false);
    const auto bytes=encode(*t,12345,b);int day=0;
    ok(bytes.size()==Head+3*Row && decode(bytes.data(),bytes.size(),b,*back,day) && day==12345 && encode(*back,day,b)==bytes,"file and back");
    Binding other=b;other[1]=1;ok(!decode(bytes.data(),bytes.size(),other,*back,day),"another save's file is refused");
    unsigned bad=0;for(size_t n=0;n<bytes.size();++n)bad+=decode(bytes.data(),n,b,*back,day);
    ok(!bad,"every shorter file is refused");
    auto x=bytes;x[Head+2]=10;ok(!decode(x.data(),x.size(),b,*back,day),"too many regions");
    x=bytes;x[Head+6]=0xFF;x[Head+7]=0xFF;ok(!decode(x.data(),x.size(),b,*back,day),"charge out of range");
    x=bytes;x[Head+Row]=5;x[Head+Row+1]=0;ok(!decode(x.data(),x.size(),b,*back,day),"the same officer twice");
}
static void sidecar() {   // the save entry's own write and restore, through save_host, next to this program
    features.adjacency_ramp=true;self_module=GetModuleHandleW(nullptr);
    for(Record &r:live)r=Record();
    step(live[42],make({{5,80},{6,20}}),per_day(1)*7,false);last_day=999;
    const auto expected=encode(live,999,Binding{});
    save_host::Job job;job.name="adjramp_fixture.s14";job.binding={};job.binding[3]=9;
    save_host::Written w;snapshot();live[42]=Record();
    ok(sidecar_plugin.active() && write(job,w) && w.state==save_host::kWritten,"written with the save");
    ok(restore(&job) && last_day==999 && encode(live,last_day,Binding{})==expected,"read back with the save");
    save_host::Job other=job;other.binding[3]=8;
    ok(!restore(&other),"another save under the same name: refused");
    ok(!restore(nullptr),"a save without the file");
    wchar_t path[MAX_PATH];if(save_host::path(self_module,job,L"adjramp",path,MAX_PATH,false))DeleteFileW(path);
    for(Record &r:live)r=Record();live_world=nullptr;last_day=0;
}
// ---- when the count of the days begins (audit1226-3): one army in a region that is all its force's, in a world made here. The few original functions that are asked answer from it.
static void beginnings() {
    static Obj root,area,owner,army,tile,date;static uint64_t none[0x400];
    const auto code=[](unsigned at,std::initializer_list<unsigned char> b) {std::copy(b.begin(),b.end(),image+at);};
    code(GA(GA_331780),{0xB8,1,0,0,0,0xC3});code(GA(GA_32DD00),{0x8B,0x01,0xC3});code(GA(GA_22E690),{0xB8,7,0,0,0,0xC3});code(GA(GA_22DB30),{0x33,0xC0,0xC3});   // it stands; the day; force 7; no doctrine
    code(GA(GA_330B90),{0x33,0xC0,0xC3});   // no player (a line of the log)
    root=static_cast<Obj>(VirtualAlloc(nullptr,0x100000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
    const auto made=[&](size_t n) {return static_cast<Obj>(VirtualAlloc(nullptr,n,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));};
    area=made(0x200);owner=made(0x200);army=made(0x200);tile=made(0x200);date=made(0x2000);
    const auto at=[&](unsigned table_at,unsigned id,Obj to) {*reinterpret_cast<Obj *>(root+table_at+id*8)=to;};
    for(unsigned i=0;i<=500;++i)at(0x7E838,i,reinterpret_cast<Obj>(none));
    at(0x7E838,1,army);at(0x6CAF0,5,area);at(0xDF30,7,owner);at(0xE270,100,tile);*reinterpret_cast<Obj *>(root+0x871E8)=date;*reinterpret_cast<Obj *>(image+GA(GA_2780F60))=root;
    const auto put16=[](Obj o,unsigned where,unsigned v) {*reinterpret_cast<uint16_t *>(o+where)=static_cast<uint16_t>(v);};
    put16(army,0x12,33);put16(army,0x16,5000);put16(army,0x152,100);put16(tile,0x12,5);put16(area,0x68,40);put16(area,0x76,40);area[0x78]=7;
    const auto when=[&](int day,unsigned turn) {*reinterpret_cast<int *>(date+0x34)=day;*reinterpret_cast<unsigned *>(date+0x454)=turn;};
    const auto share=[&] {return score(&live[33],regions(tile,7),100);};
    const auto afresh=[&] {for(Record &r:live)r=Record();live_world=nullptr;last_day=0;last_turn=0;InterlockedExchange(&day_done,-1);};
    features.adjacency_ramp=true;features.adjacency_ramp_choice=1;
    afresh();when(3600,0);daily();ok(share()==0,"a new game: its first armies start at 0");
    when(3620,1);daily();ok(share()==0,"a gap in the first turns of a game: the same");   // cannot happen with the switch on
    for(int d=3621;d<=3635;++d) {when(d,2);daily();}ok(share()==50,"fifteen days: half");
    // the switch goes off, a month passes, the switch comes on
    when(3660,5);daily();ok(share()==100,"off for a month and on again: the army in the field is full");
    // loaded with the switch off (no file, full at that day), then on after 25 days
    afresh();when(3700,9);ok(!restore(nullptr) && share()==100,"loaded without a file: full");when(3725,11);daily();ok(share()==100,"and still full when the switch comes on 25 days later");
    // a new game begun with the switch off, on after 30 days: nothing of ours ran in it
    afresh();when(3630,3);daily();ok(share()==100,"the first step of a game that has gone on for a month: full");
    // the game after it stands in the same place of memory, a few days later: not the same armies
    for(int d=3631;d<3640;++d) {when(d,3);daily();}when(3640,0);daily();ok(share()==0,"a new game in the same process, days apart from the old one: 0");
    // one that leaves its city while the switch is on
    afresh();when(3800,12);put16(army,0x16,0);daily();put16(army,0x16,5000);daily(true);ok(share()==0,"an army that leaves later on: 0");when(3803,12);daily();ok(share()==10,"three days later: three days");
    afresh();*reinterpret_cast<Obj *>(image+GA(GA_2780F60))=nullptr;
}
// ---- the original's machine code on a recorded game ----
static std::vector<unsigned char> slurp(const char *p) {std::ifstream f(p,std::ios::binary);return {std::istreambuf_iterator<char>(f),{}};}
static bool map_image(const std::vector<unsigned char> &d) {
    const auto *nt=reinterpret_cast<const IMAGE_NT_HEADERS64 *>(d.data()+reinterpret_cast<const IMAGE_DOS_HEADER *>(d.data())->e_lfanew);
    image=static_cast<Obj>(VirtualAlloc(nullptr,nt->OptionalHeader.SizeOfImage,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE));
    if(!image)return false;
    memcpy(image,d.data(),nt->OptionalHeader.SizeOfHeaders);
    const auto *s=IMAGE_FIRST_SECTION(nt);
    for(unsigned i=0;i<nt->FileHeader.NumberOfSections;++i)if(s[i].PointerToRawData+static_cast<size_t>(s[i].SizeOfRawData)<=d.size())memcpy(image+s[i].VirtualAddress,d.data()+s[i].PointerToRawData,s[i].SizeOfRawData);
    const auto rel=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_BASERELOC];
    const intptr_t delta=reinterpret_cast<intptr_t>(image)-static_cast<intptr_t>(nt->OptionalHeader.ImageBase);
    unsigned moved=0;
    for(unsigned at=0;at+8<=rel.Size;) {
        const auto *b=reinterpret_cast<const IMAGE_BASE_RELOCATION *>(image+rel.VirtualAddress+at);if(b->SizeOfBlock<8)break;
        const auto *w=reinterpret_cast<const WORD *>(b+1);
        for(unsigned i=0;i<(b->SizeOfBlock-8)/2;++i)if(w[i]>>12==IMAGE_REL_BASED_DIR64) {*reinterpret_cast<intptr_t *>(image+b->VirtualAddress+(w[i]&0xFFF))+=delta;++moved;}
        at+=b->SizeOfBlock;
    }
    const auto pdata=nt->OptionalHeader.DataDirectory[IMAGE_DIRECTORY_ENTRY_EXCEPTION];   // __except works across the original's frames
    if(!RtlAddFunctionTable(reinterpret_cast<PRUNTIME_FUNCTION>(image+pdata.VirtualAddress),pdata.Size/sizeof(RUNTIME_FUNCTION),reinterpret_cast<DWORD64>(image)))return false;
    static const unsigned char eighty[]={0xB8,80,0,0,0,0xC3};memcpy(image+0x231770,eighty,sizeof eighty);   // an officer's ability (items, traits: not recorded): 80 for all
    static const unsigned char none[]={0x33,0xC0,0xC3};memcpy(image+0x2B1B10,none,sizeof none);
    image[0x33F140]=0xC3;image[0x2EE5B0]=0xC3;   // what the start of a 순 writes (areas, armies' tiles) is in the recording already; our CALL there runs
    // the count of linked armies (needs the game's list pools): none
    return moved!=0;
}
struct Kind {char name[12];unsigned offset,stride,count,daily;};
struct Recorded {
    std::vector<unsigned char> d;size_t at=0;uint64_t base=0;std::vector<Kind> kinds;std::vector<unsigned char *> rows;Obj root=nullptr;
    template<class T> T take() {T v;memcpy(&v,d.data()+at,sizeof v);at+=sizeof v;return v;}
    void fill(size_t k) {
        memcpy(rows[k],d.data()+at,static_cast<size_t>(kinds[k].stride)*kinds[k].count);at+=static_cast<size_t>(kinds[k].stride)*kinds[k].count;
        for(unsigned i=0;i<kinds[k].count;++i)*reinterpret_cast<uint64_t *>(rows[k]+static_cast<size_t>(i)*kinds[k].stride)+=reinterpret_cast<uint64_t>(image)-base;   // the recorded vtable, in our image
    }
    unsigned open(const char *p) {
        d=slurp(p);at=4;base=take<uint64_t>();const unsigned n=take<unsigned>();
        root=static_cast<Obj>(VirtualAlloc(nullptr,0x100000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
        for(unsigned k=0;k<n;++k) {
            kinds.push_back(take<Kind>());const Kind &q=kinds.back();
            rows.push_back(static_cast<unsigned char *>(VirtualAlloc(nullptr,static_cast<size_t>(q.stride)*q.count,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE)));
            for(unsigned i=0;i<q.count;++i)*reinterpret_cast<Obj *>(root+q.offset+i*8)=rows[k]+static_cast<size_t>(i)*q.stride;
            fill(k);
        }
        // all officers by number (world +0x158); the recording keeps the ones in use, each with its number at +0x10
        const Kind &who=kinds[index("person")];Obj first=rows[index("person")];
        for(unsigned i=0;i<=MaxPeople;++i)*reinterpret_cast<Obj *>(root+0x158+i*8)=first;
        for(unsigned i=1;i<who.count;++i)if(const unsigned id=word(first+static_cast<size_t>(i)*who.stride,0x10);id && id<=MaxPeople)*reinterpret_cast<Obj *>(root+0x158+id*8)=first+static_cast<size_t>(i)*who.stride;
        memcpy(image+0x1A49C90,d.data()+at,3840);at+=3840;
        *reinterpret_cast<unsigned *>(image+0x27879EC)=0x80000001u;   // the settings object is made already
        *reinterpret_cast<Obj *>(image+GA(GA_2780F60))=root;
        *reinterpret_cast<Obj *>(root+0x871E8)=static_cast<Obj>(VirtualAlloc(nullptr,0x2000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));
        return take<unsigned>();
    }
    size_t index(const char *n) const {for(size_t k=0;k<kinds.size();++k)if(!strncmp(kinds[k].name,n,12))return k;return 0;}
    unsigned day() {const unsigned n=take<unsigned>();memcpy(pointer(root,0x871E8)+0x34,d.data()+at,8);at+=8;for(size_t k=0;k<kinds.size();++k)if(kinds[k].daily)fill(k);return n;}
};
using Power=float(__fastcall *)(Obj,Obj,int,int);
static unsigned crashed;
static float power_of(unsigned army) {
    __try {return fn<Power>(GA(GA_2AAF30))(table(0x7E838,army,500),nullptr,1,1);} __except(EXCEPTION_EXECUTE_HANDLER) {++crashed;return -1;}
}
static bool raw_multiplier(Obj tile,int force,int &points,float &value) {
    __try {value=fn<Native>(kNative)(tile,force,&points);return true;} __except(EXCEPTION_EXECUTE_HANDLER) {++crashed;return false;}
}
// 16C830 (tactic chance), the original's own code: our CALL 16CBD7 in it. Its report line (369030) is where the chance in percent shows.
static double told;
static void __fastcall report(int,Obj text,Obj,Obj,double percent,Obj) {if(text==image+0x1397A98)told=percent;}
static Obj node[2],heads[1],list_object[2];static unsigned handle;
static void chance_ready() {
    *reinterpret_cast<uint64_t *>(image+0x27D4138)=1;*reinterpret_cast<Obj **>(image+0x27D4140)=heads;*reinterpret_cast<unsigned *>(image+0x27D4170)=1;
    heads[0]=reinterpret_cast<Obj>(node);list_object[1]=reinterpret_cast<Obj>(&handle);
    absolute_jump(image+0x369030,reinterpret_cast<void *>(&report));
    static const unsigned char no_luck[]={0xB8,0x0F,0x27,0,0,0xC3};memcpy(image+0x3FDAF0,no_luck,sizeof no_luck);   // the roll: 9999
    static const unsigned char no_name[]={0x33,0xC0,0xC3};memcpy(image+0x2305E0,no_name,sizeof no_name);   // the army's name in that report line
}
static double chance_of(Obj army,Obj tactic) {
    static uint64_t context[64];memset(context,0,sizeof context);context[0x98/8]=reinterpret_cast<uint64_t>(army);context[0xA8/8]=reinterpret_cast<uint64_t>(army);
    node[0]=tactic;node[1]=nullptr;told=-1;
    __try {fn<Obj(__fastcall *)(void *,void *)>(GA(GA_16C830))(context,list_object);} __except(EXCEPTION_EXECUTE_HANDLER) {++crashed;}
    return told;
}
static void expert(Obj tile,int force,Obj army) {
    // As native_split_install.inl lays it: the first five bytes of 2B2A90 (4053 55 4156) in a relay, the hook's jump in their place.
    unsigned char saved_bytes[14];memcpy(saved_bytes,image+kNative,14);
    Obj relay=allocate_near(image+kNative);memcpy(relay,image+kNative,5);absolute_jump(relay+5,image+kNative+5);
    original_adjacency=reinterpret_cast<Adjacency>(relay);absolute_jump(relay+64,reinterpret_cast<void *>(&contextual_adjacency));
    DWORD old;VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old);
    image[kNative]=0xE9;*reinterpret_cast<int *>(image+kNative+1)=static_cast<int>(relay+64-(image+kNative+5));
    unsigned char option_code[6];memcpy(option_code,image+GA(GA_3EC920),6);   // 2B2A90 asks through expert_native_adjacency_option in the game: 100 for a packed setting
    static const unsigned char hundred[]={0xB8,100,0,0,0,0xC3};memcpy(image+GA(GA_3EC920),hundred,6);
    BOOL on=TRUE;package_enabled=reinterpret_cast<decltype(package_enabled)>(&on);
    const List list=regions(tile,force);int p=0;
    const unsigned standard=dword(image,GA(GA_1A4AAE8));
    const unsigned key=static_cast<unsigned>(force)==player_force()?4:5;unsigned &option=*reinterpret_cast<unsigned *>(expert_option(image+GA(GA_1A49C98),key));const unsigned option_was=option;
    const int all=[&] {original_adjacency(tile,force,&p);return p;}(),now=score(&live[word(army,0x12)],list,all);
    ok(all>0 && now>0 && now<all,"an army that is partly charged");
    const auto near_to=[](float a,double b) {return std::fabs(a-b)<0.0005;};
    for(const bool cell:{true,false}) {   // false: the cell is empty (our package did not link it): our stub lowers the answer itself, once
        adjacency_ramp_bridge::score=cell?&score_cell:nullptr;
        for(const unsigned mode:{1u,0u}) {
            *reinterpret_cast<unsigned *>(image+GA(GA_1A4AAE8))=mode;option=mode?option_was:expert_combat::encode({100,10,0});
            features.adjacency_ramp=false;const float whole=power(tile,force,&p,army);
            features.adjacency_ramp=true;const float part=power(tile,force,&p,army);
            ok(p==all && near_to(part,1.0+(whole-1.0)*now/all),"expert hook on, no pair: the charged share, once");
            // inside a player battle with the expert screen's own rate
            combat_scope={static_cast<unsigned>(force),static_cast<unsigned>(force)%45+1,false,true,true,true};expert_unit_scope={army,true};
            features.adjacency_ramp=false;const float battle_whole=power(tile,force,&p,army);
            features.adjacency_ramp=true;const float battle=power(tile,force,&p,army);
            const double limit=mode?1.0+(battle_whole-1.0)*now/all:cell?battle:1.0+(battle_whole-1.0)*now/all;
            ok(near_to(battle,limit) && battle<battle_whole && battle>=1.0f,"player battle: lowered, never under 1");
            if(!mode && cell) {
                const double base=expert_combat::multiplier(expert_combat::decode(option),0);   // the part that is not regional stays whole
                ok(std::fabs((battle-base)*all-(battle_whole-base)*now)<0.02*all,"expert rate: only the regional part is lowered");
            }
            combat_scope={static_cast<unsigned>(force),static_cast<unsigned>(force)%45+1,true,false,true,true};   // computer against computer: 4 percent
            const float ai=power(tile,force,&p,army);ok(near_to(ai,1.0+4.0*now*0.0001),"computer against computer: 4 percent of the charged score");
            combat_scope={};expert_unit_scope={};
        }
    }
    adjacency_ramp_bridge::score=&score_cell;
    ok(contextual_adjacency(tile,force,&p)==original_adjacency(tile,force,&p) || dword(image,GA(GA_1A4AAE8))==0,"a castle's question (no army): the whole bonus");
    option=option_was;*reinterpret_cast<unsigned *>(image+GA(GA_1A4AAE8))=standard;memcpy(image+kNative,saved_bytes,14);memcpy(image+GA(GA_3EC920),option_code,6);
}
static void turn_call() {__try {fn<int(__fastcall *)()>(GA(GA_430670))();} __except(EXCEPTION_EXECUTE_HANDLER) {++crashed;}}
static void recorded(const char *exe,const char *file) {
    ok(map_image(slurp(exe)),"image mapped");
    static Recorded r;const unsigned days=r.open(file);
    features.adjacency_ramp=false;features.adjacency_ramp_choice=1;
    chance_ready();
    const std::vector<unsigned char> before(image+0x1000,image+0x1342000);
    ok(guards_match(),"the bytes around the CALLs are the ones expected");
    ok(install(),"installed");
    unsigned asked_n=0,same_list=0,off_same=0,low=0,full_n=0,above=0,bad=0,sorties=0,first_zero=0,cell_bad=0,silent=0,chances=0,chance_low=0,chance_bad=0;double us=0;std::map<unsigned,int> born;std::map<unsigned,double> sum_new,sum_old;
    for(unsigned n=0;n<days;++n) {
        const unsigned number=r.day();const int day=game_day();if(n<2)std::printf("  frame %u = game day %d\n",number,day);
        if(day%10==0) {features.adjacency_ramp=true;turn_call();}
        features.adjacency_ramp=true;daily();   // the day's first question may come from an army that asks for none (confusion)
        std::map<unsigned,int> here;
        for(unsigned a=1;a<=500;++a) {
            Obj army=table(0x7E838,a,500);if(!valid(army) || !word(army,0x16))continue;
            const unsigned who=word(army,0x12),force=army_force(army);if(!force || force>45 || !who || who>MaxPeople)continue;
            here[who]=born.count(who)?born[who]:(n?day-day%10:-1);
            Obj tile=tile_at(word(army,0x152));
            int points=0;float times=0;if(!raw_multiplier(tile,static_cast<int>(force),points,times))continue;
            ++asked_n;const List list=regions(tile,static_cast<int>(force));int total=0;for(unsigned i=0;i<list.count;++i)total+=list.percent[i];
            same_list+=total==points;
            features.adjacency_ramp=false;const float off=power_of(a);
            features.adjacency_ramp=true;const float on=power_of(a);
            // what the hook must do to the power: only the multiplier changes
            const int charged=points?score(&live[who],list,points):0;
            // the cell the 숙련 설정 hook asks inside 2B2A90 gives the same charged score, and only while a question of ours is open
            asked={army,tile,static_cast<int>(force),false};cell_bad+=points && (score_cell(points)!=charged || !asked.used);asked=Asked();cell_bad+=score_cell(points)!=points;
            const float want=points?1.0f+(times-1.0f)*static_cast<float>(charged)/static_cast<float>(points):times;
            // 2AAF30 asks for no regional multiplier while the officer is in confusion or the like: the power stays
            Obj chief=table(0x158,who,MaxPeople);const auto state=[&](unsigned at) {return fn<int(__fastcall *)(Obj,int)>(at)(chief,0)!=0;};
            if(state(0x233D70) || state(0x234520) || state(0x234AB0)) {++silent;bad+=on!=off;}
            else if(!(std::fabs(on*times-off*want)<=std::fabs(off*want)*0.002f+0.02f) && ++bad<=5)std::printf("  day %d army %u: power %g -> %g, multiplier %g -> %g, score %d -> %d\n",day,a,off,on,times,want,points,charged);
            {   // the tactic chance of the same army, where it stands now
                Obj here_tile=tile_at(word(army,0x2A));int p2=0;float t2=0;
                if(raw_multiplier(here_tile,static_cast<int>(force),p2,t2) && p2>0)for(unsigned id=1;id<=200;++id) {
                    Obj tactic=table(0x774D0,id,200);if(!valid(tactic))continue;
                    features.adjacency_ramp=false;const double c0=chance_of(army,tactic);if(!(c0>0))continue;
                    features.adjacency_ramp=true;const double c1=chance_of(army,tactic);
                    const int got=score(&live[who],regions(here_tile,static_cast<int>(force)),p2);
                    const double w2=state(0x233D70) || state(0x234520) || state(0x234AB0)?t2:1.0+(t2-1.0)*got/p2;
                    ++chances;chance_low+=c1<c0*0.9999;if(std::fabs(c1*t2-c0*w2)>std::fabs(c0*w2)*0.002 && ++chance_bad<=5)std::printf("  chance day %d army %u tactic %u: %g -> %g, multiplier %g -> %g\n",day,a,id,c0,c1,t2,w2);
                    break;
                }
                features.adjacency_ramp=true;
            }
            above+=on>off*1.0001f;low+=on<off*0.9999f;full_n+=charged==points;off_same+=off>0;
            if(here[who]>=0 && points>0) {const int out=day-here[who];if(out<10) {   // the first 순: every region has exactly the days since it left
                    ++sorties;bool exact=live[who].count==list.count;for(unsigned i=0;i<list.count;++i)exact=exact && live[who].charge[i]==(std::min)(full(list.percent[i]),out*per_day(1));first_zero+=exact;
                    if(!exact && sorties-first_zero<=6) {std::printf("  day %d army %u officer %u out %d regions %u/%u:",day,a,who,out,live[who].count,list.count);for(unsigned i=0;i<list.count;++i)std::printf(" %u=%u%%:%u",list.region[i],list.percent[i],live[who].charge[i]);std::printf("\n");}}
                
                sum_new[static_cast<unsigned>(out)/10]+=charged;sum_old[static_cast<unsigned>(out)/10]+=points;}
        }
        born=here;
    }
    std::printf("recorded: %u days, %u army-days, first-turn army-days %u, no multiplier asked %u, crashed %u\n",days,asked_n,sorties,silent,crashed);
    for(auto &p:sum_new)std::printf("  out %u0+ days: %.0f %% of the original's score\n",p.first,p.second*100/sum_old[p.first]);
    ok(!crashed,"no fault in the original's code");
    ok(asked_n>1000 && same_list==asked_n,"our region list adds up to the original's score for every army");
    ok(off_same==asked_n,"switch off: the original's power comes back");
    ok(!bad && !above && low>100,"switch on: the power changes by the charged share, never up");
    std::printf("tactic chance: %u army-days, lower with the switch %u\n",chances,chance_low);
    ok(chances>500 && chance_low>100 && !chance_bad,"the tactic chance changes by the charged share too");
    ok(!cell_bad,"the cell for the expert hook gives the same charged score");
    ok(sorties>100 && first_zero==sorties,"first turn: every region of every army has exactly the days since the army left");
    LARGE_INTEGER t0,t1,f;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&t0);
    for(int i=0;i<200;++i)daily(true);
    QueryPerformanceCounter(&t1);us=(t1.QuadPart-t0.QuadPart)*1e6/f.QuadPart/200;
    unsigned living=0;for(unsigned a=1;a<=500;++a)living+=valid(table(0x7E838,a,500));
    std::printf("cost: one day's step %.1f us for %u armies\n",us,living);
    // 500 armies: every slot used, each with another officer
    Obj one=nullptr;for(unsigned a=1;a<=500 && !one;++a)if(Obj x=table(0x7E838,a,500);valid(x) && army_force(x)-1u<45u && regions(tile_at(word(x,0x152)),static_cast<int>(army_force(x))).count)one=table(0x7E838,a,500);
    static unsigned char armies[501][0x200];memcpy(armies[1],one,0x200);
    unsigned filled=1;
    for(unsigned who=1;who<=MaxPeople && filled<500;++who) {   // officers of the recorded forces, each leading a copy of that army
        if(who==word(one,0x12) || !valid(table(0x158,who,MaxPeople)))continue;
        Obj copy=armies[filled+1];memcpy(copy,one,0x200);*reinterpret_cast<uint16_t *>(copy+0x12)=static_cast<uint16_t>(who);
        if(army_force(copy)-1u<45u)++filled;
    }
    for(unsigned a=1;a<=500;++a)*reinterpret_cast<Obj *>(r.root+0x7E838+a*8)=a<=filled?armies[a]:r.rows[r.index("army")];
    QueryPerformanceCounter(&t0);for(int i=0;i<200;++i)daily(true);QueryPerformanceCounter(&t1);
    std::printf("cost: one day's step %.1f us for %u armies\n",(t1.QuadPart-t0.QuadPart)*1e6/f.QuadPart/200,filled);
    ok(filled>=300,"300 armies or more");
    int p=0;Obj tile=tile_at(word(one,0x152));const int force=static_cast<int>(army_force(one));
    for(const bool on:{false,true}) {features.adjacency_ramp=on;daily();QueryPerformanceCounter(&t0);for(int i=0;i<200000;++i)power(tile,force,&p,one);QueryPerformanceCounter(&t1);
        std::printf("cost: one question %s %.3f us\n",on?"on ":"off",(t1.QuadPart-t0.QuadPart)*1e6/f.QuadPart/200000);}
    // Loads and new games. "field" is out, "late" leaves its city after the load and before anything was asked.
    features.adjacency_ramp=true;self_module=GetModuleHandleW(nullptr);
    Obj *const slot=reinterpret_cast<Obj *>(r.root+0x7E838+2*8),field=one;Obj late=nullptr;for(unsigned a=2;a<=filled && !late;++a)if(static_cast<int>(army_force(armies[a]))==force)late=armies[a];   // same force, so the same regions
    ok(late!=nullptr,"a second army of that force");if(!late)late=armies[2];
    for(unsigned a=2;a<=500;++a)*reinterpret_cast<Obj *>(r.root+0x7E838+a*8)=r.rows[r.index("army")];
    *slot=r.rows[r.index("army")];
    const auto share=[&](Obj army) {const List l=regions(tile_at(word(army,0x152)),static_cast<int>(army_force(army)));int s=0;for(unsigned i=0;i<l.count;++i)s+=l.percent[i];return s?score(&live[word(army,0x12)],l,s)*100/s:-1;};
    const int day_now=game_day(),out=day_now%10;auto *date=pointer(r.root,0x871E8)+0x37;*date=static_cast<unsigned char>(*date-out);   // the first day of the turn
    ok(!restore(nullptr) && share(field)==100,"a save without the file: the armies in the field are full at once");
    *slot=late;power(tile,force,&p,one);
    ok(share(field)==100 && share(late)==0,"an army that leaves after the load, before any question: 0");
    *slot=r.rows[r.index("army")];
    restore(nullptr);
    save_host::Job job;job.name="adjramp_fixture2.s14";job.binding={};save_host::Written w;
    snapshot();ok(write(job,w) && restore(&job) && share(field)==100,"loaded without the file and saved again before any question: still full");
    wchar_t path[MAX_PATH];if(save_host::path(self_module,job,L"adjramp",path,MAX_PATH,false))DeleteFileW(path);
    live_world=nullptr;power(tile,force,&p,one);ok(share(field)==0,"another world without a load (new game): 0");
    *date=static_cast<unsigned char>(*date+3);power(tile,force,&p,one);ok(share(field)>=10,"three days later: three days");
    features.adjacency_ramp=false;const float plain=power(tile,force,&p,one);features.adjacency_ramp=true;
    ok(plain==fn<Native>(kNative)(tile,force,&p),"off: the original's own answer");
    expert(tile,force,one);
    for(CallLink &l:links)call_restore(l);
    ok(!memcmp(before.data(),image+0x1000,before.size()),"taken out: every byte of the code as before");
}
// Where a fault happened (RVA in the mapped image), for the recorded run.
static LONG CALLBACK fault(EXCEPTION_POINTERS *e) {
    static int shown;
    if(e->ExceptionRecord->ExceptionCode==EXCEPTION_ACCESS_VIOLATION && shown++<4) {
        std::printf("fault rva %llX address %llX, return rva",static_cast<unsigned long long>(e->ContextRecord->Rip-reinterpret_cast<uint64_t>(image)),static_cast<unsigned long long>(e->ExceptionRecord->ExceptionInformation[1]));
        const auto *s=reinterpret_cast<const uint64_t *>(e->ContextRecord->Rsp);
        for(int i=0;i<60;++i) {const uint64_t v=s[i]-reinterpret_cast<uint64_t>(image);if(v>0x1000 && v<0x1342000)std::printf(" %llX",static_cast<unsigned long long>(v));}
        std::printf("\n");std::fflush(stdout);
    }
    return EXCEPTION_CONTINUE_SEARCH;
}
int main(int argc,char **argv) {
    AddVectoredExceptionHandler(1,&fault);
    package_features=&features;tls_block[1]=1;
    rules();file();
    image=static_cast<Obj>(VirtualAlloc(nullptr,0x3000000,MEM_RESERVE|MEM_COMMIT,PAGE_EXECUTE_READWRITE));sidecar();beginnings();image=nullptr;   // world() = null in sidecar()
    if(argc>2)recorded(argv[1],argv[2]);
    if(!failures)std::printf("{\"status\":\"adjacency_ramp_fixture_passed\",\"checks\":%d}\n",checks);
    return failures?1:0;
}
