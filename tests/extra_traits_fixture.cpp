// The traits 356..1355 (src/extra_traits.h, extra_trait_places.h; traits1227-5): the tables, what a save is given, every place against the unpacked EXE.
//   extra_traits_fixture <unpacked game exe>       every relay is run by itself, with all registers looked at, on the copy of the EXE in this process
//   extra_traits_fixture emit <image> <where the relays run> <where the data stands>     lines "address bytes" for tools/extra_trait_bench.py
// The original's functions run in the bench, not here. Never the live game.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <stdarg.h>
#include <stdlib.h>
#include <string>
#include <memory>
#include <vector>
#include <set>
#include "map_exe.h"
#include "../src/extra_trait_places.h"
using namespace extra_traits;
static unsigned checks,failed;
static void check(bool ok,const char *what,unsigned a=0) {++checks;if(!ok) {++failed;printf("FAIL %s %X\n",what,a);}}
static void line(uint64_t at,const uint8_t *p,size_t n) {printf("%llX ",static_cast<unsigned long long>(at));for(size_t i=0;i<n;++i)printf("%02X",p[i]);printf("\n");}
#include "relay_harness.h"
static int emit(char **v) {
    const uint64_t image=strtoull(v[0],nullptr,16),cave=strtoull(v[1],nullptr,16),data=strtoull(v[2],nullptr,16);
    alignas(16) static uint8_t code[0x8000];Emit e{code,code+sizeof(code),cave-reinterpret_cast<uintptr_t>(code)};
    const bool ok=make_places(e,image,data,[&](const Place &p) {
        uint8_t b[32];
        if(p.after)memcpy(b,p.after,p.len);
        else {memset(b,0x90,sizeof(b));b[0]=0xE9;const int32_t d=static_cast<int32_t>(p.relay-(image+p.rva+5));memcpy(b+1,&d,4);}
        line(image+p.rva,b,p.len);
    });
    line(cave,code,static_cast<size_t>(e.at-code));return ok?0:1;
}
static void relays_run(uint8_t *image) {
    const uint64_t base=reinterpret_cast<uint64_t>(image);DWORD was=0;
    check(VirtualProtect(image,0x1A00000,PAGE_EXECUTE_READWRITE,&was)!=0,"the copy of the EXE runs");
    near_code=near_room(image,0x20000);check(near_code!=nullptr,"room near the image");if(!near_code)return;
    make_catcher(near_code+0x8000);
    Data &data=*reinterpret_cast<Data *>(near_code+0x10000);static Row rows[People];static uint8_t objects[Count*ObjectSize];static uint64_t world[0x100000/8];
    static uint8_t table[356*ObjectSize];
    data.lo=reinterpret_cast<uint64_t>(objects);data.hi=data.lo+sizeof(objects);data.vbase=data.lo-First*ObjectSize;data.rows=reinterpret_cast<uint64_t>(rows);
    data.base_of[400]=0x9D;data.base_of[401]=0xA3;data.base_of[402]=0xCC;data.base_of[403]=0x97;data.base_of[404]=255;data.base_of[405]=256;
    for(unsigned i=0;i<356;++i)world[0x7DD18/8+i]=reinterpret_cast<uint64_t>(table)+i*ObjectSize;
    const uint64_t zero=world[0x7DD18/8],w=reinterpret_cast<uint64_t>(world);memcpy(image+GA(GA_2780F60),&w,8);
    Emit e{near_code,near_code+0x7000,0};std::vector<Place> all;check(make_places(e,base,reinterpret_cast<uint64_t>(&data),[&](const Place &p) {all.push_back(p);}),"relays near the image");
    size_t at=0;
    for(const Branch &b:branch_places) {
        const Place &p=all[at++];const uint64_t next=base+p.rva+p.len;
        for(uint32_t num:{356u,357u,1000u,1355u,1356u,0x7FFFFFFFu,0xFFFFFFFFu,0u,355u}) {
            if(num<First && b.anew!=2)continue;                     // never comes here
            if(num>Last && b.anew==2)continue;                      // an answer of 232030, never above ours
            mark_regs();regs_in->r[b.num]=b.anew==2?num:0xABCDEF0000000000ull|num;if(b.anew!=1 && b.world!=b.num)regs_in->r[b.world]=w;
            if(b.anew!=1 && b.world==b.num)check(false,"the world and the number in one register",p.rva);
            run_relay(p.relay,{next});
            const uint64_t want=ours(num)?data.lo+(num-First)*ObjectSize:b.anew==2?world[0x7DD18/8+num]:zero;
            if(b.anew==1 && b.world!=b.dst) {check(regs_out->r[b.world]==w,"the world's register",p.rva);expect("branch",p.rva,b.dst,want,next,1u<<b.world);}
            else expect("branch",p.rva,b.dst,want,next);
        }
    }
    for(const Number &n:number_places) {
        const Place &p=all[at++];const uint64_t next=base+p.rva+p.len;
        for(unsigned num:{0u,1u,355u,356u,400u,1355u}) {
            const uint64_t obj=num<First?zero+num*ObjectSize:data.lo+(num-First)*ObjectSize;mark_regs();regs_in->r[n.obj]=obj;regs_in->r[n.world]=w;run_relay(p.relay,{next});
            expect("number",p.rva,n.obj,uint64_t(num)*ObjectSize,next);
        }
        mark_regs();regs_in->r[n.obj]=data.hi;regs_in->r[n.world]=w;run_relay(p.relay,{next});expect("number behind the last",p.rva,n.obj,data.hi-zero,next);
    }
    at+=many(limit_places);
    static uint8_t officer[0x200];const uint64_t o=reinterpret_cast<uint64_t>(officer);const auto person=[&](unsigned n) {*reinterpret_cast<uint16_t *>(officer+0x10)=static_cast<uint16_t>(n);};
    const auto slot=[&](unsigned k,unsigned n) {*reinterpret_cast<uint16_t *>(officer+0x118+2*k)=static_cast<uint16_t>(n);};
    rows[77].slot[3]={21,500};rows[77].slot[4]={0,501};rows[77].slot[5]={22,0};rows[People-1].slot[8]={9,1355};
    {   // 2320AF
        const Place &p=all[at++];const uint64_t next=base+p.rva+p.len;struct {unsigned who,slot,holds,want;} const t[]={{77,3,21,500},{77,3,20,20},{77,3,0,0},{77,4,0,501},{77,4,7,7},{77,5,22,22},{77,0,0,0},{78,3,21,21},
            {People-1,8,9,1355},{People,3,21,21},{0xFFFF,3,21,21}};
        for(const auto &c:t) {person(c.who);slot(c.slot,c.holds);mark_regs();regs_in->r[RDI]=o;regs_in->r[RBX]=c.slot;run_relay(p.relay,{next});expect("slot",p.rva,RAX,c.want,next,1u<<RCX);}
    }
    {   // 234746
        const Place &p=all[at++];const uint64_t next=base+p.rva+p.len,found=base+GA(GA_2346A0)+0xD2;
        struct {unsigned who,slot,holds,asked;bool yes;} const t[]={{77,3,21,500,true},{77,3,21,501,false},{77,3,20,500,false},{77,4,0,501,true},{77,3,21,21,true},{77,3,21,22,false},{78,3,21,500,false},{People,3,21,500,false},
            {People-1,8,9,1355,true},{77,3,21,356,false}};
        for(const auto &c:t) {
            person(c.who);slot(c.slot,c.holds);mark_regs();regs_in->r[R14]=o;regs_in->r[RBX]=c.slot;regs_in->r[RDI]=o+0x118+2*c.slot;regs_in->r[RAX]=c.holds;regs_in->r[RBP]=c.asked;
            *target=0;   // the flags of cmp eax,ebp come first: a short piece in front of the relay
            uint8_t *f=near_code+0x7800;f[0]=0x3B;f[1]=0xC5;f[2]=0xE9;const int32_t d=static_cast<int32_t>(p.relay-reinterpret_cast<uint64_t>(f+7));memcpy(f+3,&d,4);
            run_relay(reinterpret_cast<uint64_t>(f),{next,found});check(caught==(c.yes?found:next),"holds",c.asked);
            if(!c.yes) {check(regs_out->r[RBX]==c.slot+1u && regs_out->r[RDI]==regs_in->r[RDI]+2,"the next slot",c.asked);}
            for(int i:{RAX,RBP,RSI,R8,R9,R10,R11,R12,R13,R14,R15})check(regs_out->r[i]==regs_in->r[i],"holds: another register changed",static_cast<unsigned>(i));
        }
    }
    {   // 22DE57
        const Place &p=all[at++];const uint64_t next=base+p.rva+p.len,off=base+GA(own_places[Radius].id)+own_places[Radius].out;
        for(uint32_t num:{0u,0x63u,0x64u,1355u-256,1356u-256,0xFFFFFFFFu,0xFFFFFF00u}) {
            mark_regs();regs_in->r[RDX]=num;run_relay(p.relay,{next,off});expect("new range",p.rva,RDX,num,num<=1355u-256?next:off);
        }
    }
    {   // 235C49: what was made after one of the original's is a trait without an effect too (400..404 have a base here)
        const Place &p=all[at++];const uint64_t next=base+p.rva+p.len,alive=base+GA(own_places[Alive].id)+own_places[Alive].out;
        struct {unsigned num;bool asks;} const t[]={{1,false},{255,false},{256,true},{355,true},{356,true},{400,false},{404,false},{406,true},{1355,true},{1356,false},{70000,false}};
        for(const auto &c:t) {mark_regs();regs_in->r[RDX]=c.num;regs_in->r[RAX]=static_cast<uint32_t>(c.num-256);run_relay(p.relay,{next,alive});expect("alive",p.rva,RDX,c.num,c.asks?next:alive,1u<<RAX);}
    }
    for(unsigned k:{KindA,KindB}) {
        const Place &p=all[at++];const uint64_t next=base+p.rva+p.len,take=base+GA(own_places[k].id)+own_places[k].out;
        struct {unsigned num,want;bool taken;} const t[]={{0x9D,0x9D,false},{20,20,false},{255,255,false},{256,256,true},{355,355,true},{356,356,true},{400,0x9D,false},{401,0xA3,false},{402,0xCC,false},{403,403,true},{404,404,true},{1355,1355,true}};
        for(const auto &c:t) {mark_regs();regs_in->r[RAX]=c.num;regs_in->r[RCX]=static_cast<uint32_t>(c.num-256);run_relay(p.relay,{next,take});expect("kind",p.rva,RAX,c.want,c.taken?take:next,1u<<RCX);}
    }
    {   // 2B4EFD
        const Place &p=all[at++];const uint64_t next=base+p.rva+p.len,after=base+GA(GA_2B4CA0)+0x269;
        struct {unsigned num;bool new_one;} const t[]={{256,true},{355,true},{356,true},{400,false},{404,false},{403,false},{405,true},{406,true},{1355,true},{1356,false}};
        for(const auto &c:t) {mark_regs();regs_in->r[RAX]=0xABCD00000000ull|c.num;run_relay(p.relay,{next,after});check(caught==(c.new_one?next:after),"troops",c.num);
            for(int i=RDX;i<16;++i)if(i!=RSP)check(regs_out->r[i]==regs_in->r[i],"troops: another register changed",static_cast<unsigned>(i));}
    }
    check(at==all.size(),"every relay was run",static_cast<unsigned>(at));
}
int main(int n,char **v) {
    if(n==5 && !strcmp(v[1],"emit"))return emit(v+2);
    if(n<2) {printf("the unpacked EXE?\n");return 2;}
    // ---- a save never holds a number of ours
    static Data d;d.base_of[400]=14;d.base_of[401]=0;d.base_of[1355]=355;
    uint16_t live[ArmySlots]={14,400,401,1355,0,355,356},file[ArmySlots],marks[ArmySlots];
    const uint16_t none[ArmySlots]={};const auto nobody=[](unsigned) {return static_cast<const Row *>(nullptr);};
    check(to_file(d,live,none,none,file,marks,nobody)==4,"numbers of ours in the army");
    const uint16_t want[7]={14,14,0,355,0,355,0};check(!memcmp(file,want,sizeof(want)) && !memcmp(marks,none,sizeof(none)),"an army in the save");
    for(unsigned i=0;i<ArmySlots;++i)check(file[i]<First,"no number of ours in the save",i);
    // ---- and back, by the giver's row: what stands in the file for one giver, 7, and what comes of it
    struct In {uint16_t number,left;bool operator==(const In &o) const {return number==o.number && left==o.left;}};using V=std::vector<In>;
    const auto back_of=[](const Row &row,const uint16_t *slots,V in) {
        uint16_t num[ArmySlots]={},who[ArmySlots]={},left[ArmySlots]={};for(size_t i=0;i<in.size();++i) {num[i]=in[i].number;who[i]=7;left[i]=in[i].left;}
        army_from_file(num,who,left,[&](unsigned) {return &row;},[&](unsigned) {return slots;});for(size_t i=0;i<in.size();++i)in[i]={num[i],left[i]};return in;
    };
    const auto mark=[](unsigned slot,unsigned left) {return static_cast<uint16_t>((slot+1)<<10|left);};
    Row r{};r.slot[0]={14,400};r.slot[1]={0,401};r.slot[2]={21,0};r.slot[3]={0,402};r.slot[4]={33,404};r.slot[8]={0,1355};
    const uint16_t held[Slots]={14,0,21,0,34,0,0,0,0};      // slot 4: another trait has come since, its cell counts no more
    check(back_of(r,held,{{14,5},{21,0},{15,720},{33,1},{34,2}})==V{{400,5},{21,0},{15,720},{33,1},{34,2}},"by the base");
    check(back_of(r,held,{{0,mark(3,0)}})==V{{402,0}} && back_of(r,held,{{0,mark(1,720)}})==V{{401,720}} && back_of(r,held,{{0,mark(8,720)}})==V{{1355,720}},"without a base, by the slot");
    check(back_of(r,held,{{0,mark(3,7)},{0,mark(1,12)}})==V{{402,7},{401,12}},"two of them, in any order");
    check(back_of(r,held,{{0,0},{0,720}})==V{{0,0},{0,720}},"no slot said: nothing is guessed");
    for(unsigned k=0;k<64;++k) {const bool one=k<2 || k==3 || k==8;const V out=back_of(r,held,{{0,mark(k,300)}});check(out[0].left==300 && (out[0].number!=0)==one,"every mark there can be",k);}      // slot 0 has a base since: his trait still
    check(back_of(r,held,{{403,mark(1,3)},{355,mark(1,3)}})==V{{403,mark(1,3)},{355,mark(1,3)}},"a mark counts in a free slot only");
    {   // 14 and two copies of it in one officer: his slots for the copies are 0, so 14 stands once in the save
        Row q{};q.slot[3]={0,400};q.slot[4]={0,403};d.base_of[403]=14;uint16_t who[ArmySlots]={7,7,7},in[ArmySlots]={14,403,400},time[ArmySlots]={720,0,12};const uint16_t both[Slots]={14};uint16_t out[ArmySlots],left[ArmySlots];
        const auto his=[&](unsigned g) {return g==7?&q:nullptr;};check(to_file(d,in,who,time,out,left,his)==2 && out[0]==14 && !out[1] && !out[2] && left[0]==720 && left[1]==mark(4,0) && left[2]==mark(3,12),"a trait and its copies in the save");
        check(army_from_file(out,who,left,his,[&](unsigned) {return both;})==2 && !memcmp(out,in,sizeof in) && !memcmp(left,time,sizeof time),"and back");
    }
    {   // whole armies: written, read by the original, given back. Of all nine slots of every officer any may work in the army, at any time left
        std::unique_ptr<Row[]> rows(new Row[64]());static uint16_t slots[64][Slots];unsigned seed=20261227;const auto roll=[&](unsigned below) {seed=seed*1103515245u+12345u;return (seed>>16)%below;};
        for(unsigned i=First;i<=Last;++i)d.base_of[i]=static_cast<uint16_t>(i&1?0:1+i%40);
        unsigned ours_seen=0,full=0;
        for(unsigned round=0;round<4000;++round) {
            for(unsigned g=1;g<64;++g) {
                rows[g]=Row();memset(slots[g],0,sizeof slots[g]);
                for(unsigned k=0;k<Slots;++k) {
                    const unsigned kind=roll(4);if(!kind)continue;
                    const unsigned x=kind==1?1+roll(40):First+roll(Count);if(ours(x) && holds(rows[g],x))continue;
                    uint16_t base=static_cast<uint16_t>(ours(x)?d.base_of[x]:x);for(unsigned j=0;j<k;++j)if(slots[g][j]==base)base=0;      // 226DB0: a number stands once
                    if(!ours(x) && !base)continue;
                    slots[g][k]=base;if(ours(x))rows[g].slot[k]={base,static_cast<uint16_t>(x)};
                }
            }
            uint16_t number[ArmySlots]={},giver[ArmySlots]={},left[ArmySlots]={},saved[ArmySlots],times[ArmySlots];unsigned many=0,in=0;
            const unsigned first=1+roll(56),share=1+roll(4);
            for(unsigned g=first;g<first+7;++g)for(unsigned k=0;k<Slots && in<ArmySlots;++k) {
                const unsigned x=rows[g].slot[k].extra?rows[g].slot[k].extra:slots[g][k];if(!x || roll(4)>=share)continue;
                unsigned at;do at=roll(ArmySlots);while(giver[at]);
                number[at]=static_cast<uint16_t>(x);giver[at]=static_cast<uint16_t>(g);left[at]=static_cast<uint16_t>(roll(3)?roll(721):720);many+=ours(x);++in;
            }
            full+=in==ArmySlots;
            const auto row=[&](unsigned g) {return &rows[g];};const auto his=[&](unsigned g) {return slots[g];};
            check(to_file(d,number,giver,left,saved,times,row)==many,"written",round);bool clean=true;for(uint16_t x:saved)clean=clean && x<First;check(clean,"the save has the original's numbers",round);
            uint16_t back[ArmySlots],time[ArmySlots];memcpy(back,saved,sizeof back);memcpy(time,times,sizeof time);
            check(army_from_file(back,giver,time,row,his)==many && !memcmp(back,number,sizeof back) && !memcmp(time,left,sizeof left),"given back, every slot as it was",round);ours_seen+=many;
            check(army_from_file(back,giver,time,row,his)==0 && !memcmp(back,number,sizeof back) && !memcmp(time,left,sizeof left),"a second time changes nothing",round);
            memcpy(back,saved,sizeof back);memcpy(time,times,sizeof time);
            check(army_from_file(back,giver,time,[](unsigned) {return static_cast<const Row *>(nullptr);},his)==0 && !memcmp(back,saved,sizeof back) && !memcmp(time,times,sizeof time),"nobody known: as the save says",round);
        }
        check(ours_seen>20000 && full>100,"enough of ours went through",full);
    }
    check(holds(r,402) && !holds(r,403) && !holds(r,14),"held");
    check(ours(356) && ours(1355) && !ours(355) && !ours(1356) && !ours(0),"range");
    // ---- the places
    uint8_t *const image=map_exe(v[1]);if(!image) {printf("the EXE?\n");return 2;}
    alignas(16) static uint8_t code[0x8000];unsigned places=0;std::set<unsigned> taken;
    Emit e{code,code+sizeof(code),0x141000000ull-reinterpret_cast<uintptr_t>(code)};
    check(make_places(e,0x140000000ull,0x141008000ull,[&](const Place &p) {
        ++places;check(!memcmp(image+p.rva,p.before,p.len),"the original's bytes",p.rva);check(p.len>=5 && p.len<=32,"length",p.rva);
        for(unsigned i=0;i<p.len;++i)check(taken.insert(p.rva+i).second,"two of ours on one byte",p.rva);
        check((p.after!=nullptr)==(p.relay==0),"a relay or bytes",p.rva);if(p.after)check(memcmp(p.after,p.before,p.len)!=0,"new bytes",p.rva);
    }),"every place is known");
    check(places==kPlaces,"count",places);
    Emit small{code,code+64,0};check(!make_places(small,0x140000000ull,0x141008000ull,[](const Place &) {}),"a room that is too small says so");
    Emit far_off{code,code+sizeof(code),0x240000000ull-reinterpret_cast<uintptr_t>(code)};
    check(!make_places(far_off,0x140000000ull,0x241008000ull,[](const Place &) {}),"out of reach says so");
    const unsigned relay_bytes=static_cast<unsigned>(e.at-code);relays_run(image);
    printf("{\"test\":\"extra_traits_fixture\",\"status\":\"%s\",\"checks\":%u,\"failed\":%u,\"places\":%u,\"relay_bytes\":%u}\n",failed?"failed":"passed",checks,failed,places,relay_bytes);
    return failed?1:0;
}
