// The tactics 256..1255 (src/extra_tactics.h, extra_tactic_places.h; traits1227-6): the rule of the slots and every place against the unpacked EXE.
//   extra_tactics_fixture <unpacked game exe>       every relay is run by itself, with all registers looked at, on the copy of the EXE in this process
//   extra_tactics_fixture emit <image> <where the relays run> <where the data stands>     lines "address bytes" for tools/extra_tactic_bench.py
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
#include "../src/extra_tactic_places.h"
using namespace extra_tactics;
static unsigned checks,failed;
static void check(bool ok,const char *what,unsigned a=0) {++checks;if(!ok) {++failed;printf("FAIL %s %X\n",what,a);}}
static void line(uint64_t at,const uint8_t *p,size_t n) {printf("%llX ",static_cast<unsigned long long>(at));for(size_t i=0;i<n;++i)printf("%02X",p[i]);printf("\n");}
#include "relay_harness.h"
static int emit(char **v) {
    const uint64_t image=strtoull(v[0],nullptr,16),cave=strtoull(v[1],nullptr,16),data=strtoull(v[2],nullptr,16);
    alignas(16) static uint8_t code[0x8000];Emit e{code,code+sizeof(code),cave-reinterpret_cast<uintptr_t>(code)};
    const auto jump=[&](uint64_t at,unsigned len,uint64_t to) {uint8_t b[32];memset(b,0x90,sizeof(b));b[0]=0xE9;const int32_t d=static_cast<int32_t>(to-(at+5));memcpy(b+1,&d,4);line(at,b,len);};
    bool ok=extra_tactics::make_places(e,image,data,[&](const Place &p) {if(p.after)line(image+p.rva,p.after,p.len);else jump(image+p.rva,p.len,p.relay);});
    // what is C++ in the package, as machine code: the next number of a loop is next_held(rows[officer],..), the answer of a call the base of it
    e.align();const uint64_t next=e.here();
    {   // ecx.. = officer, edx = from: walks the ten slots
        static const uint8_t a[]={0x53,0x56,0x57,0x44,0x0F,0xB7,0x51,NumberAt,0x33,0xC0,0x41,0x81,0xFA};e.hex(a);e.u32(People);uint8_t *none=e.far_if(0x83);   // push rbx,rsi,rdi; movzx r10d,[rcx+10h]; xor eax,eax
        static const uint8_t b[]={0x49,0xC1,0xE2,0x06};e.hex(b);e.rip64(0x03,10,data+offsetof(Data,rows));static const uint8_t c[]={0x33,0xDB};e.hex(c);                        // shl r10,6; add r10,[rows]; xor ebx,ebx
        const uint64_t top=e.here();
        static const uint8_t d[]={0x41,0x8B,0x34,0x9A,0x0F,0xB6,0xBC,0x19,0x30,0x01,0,0,0x66,0x3B,0xF7};e.hex(d);uint8_t *n1=e.far_if(0x85);                                    // mov esi,[r10+rbx*4]; movzx edi,byte [rcx+rbx+130h]; cmp si,di
        static const uint8_t f[]={0xC1,0xEE,0x10,0x3B,0xF2};e.hex(f);uint8_t *n2=e.far_if(0x82);limit(e,Rsi,First);uint8_t *n3=e.far_if(0x82);                                 // shr esi,16; cmp esi,edx; jb; cmp esi,256; jb
        static const uint8_t g[]={0x85,0xC0};e.hex(g);uint8_t *take=e.far_if(0x84);static const uint8_t h[]={0x3B,0xF0};e.hex(h);uint8_t *n4=e.far_if(0x83);e.to_here(take);rm(e,0x8B,Rax,Rsi);
        e.to_here(n1);e.to_here(n2);e.to_here(n3);e.to_here(n4);static const uint8_t i[]={0xFF,0xC3,0x83,0xFB,Slots,0x0F,0x82};e.hex(i);e.rel(top);                                 // inc ebx; cmp ebx,10; jb
        e.to_here(none);static const uint8_t j[]={0x5F,0x5E,0x5B,0xC3};e.hex(j);
    }
    for(const CallPlace &c:call_places) {
        const uint64_t site=image+GA(c.id)+c.at,to=image+GA(c.target);e.align();const uint64_t here=e.here();
        static const uint8_t a[]={0x48,0x83,0xEC,0x28,0xE8};e.hex(a);e.rel(to);static const uint8_t b[]={0x48,0x83,0xC4,0x28};e.hex(b);                                       // the original's answer
        limit(e,Rax,First);uint8_t *o=e.far_if(0x82);rm(e,0x8B,Rcx,Rax);e.rip64(0x8D,Rdx,data+offsetof(Data,base_of));static const uint8_t c2[]={0x0F,0xB7,0x04,0x4A};e.hex(c2);e.to_here(o);e.put(0xC3);
        uint8_t s[5]={0xE8};const int32_t d=static_cast<int32_t>(here-(site+5));memcpy(s+1,&d,4);line(site,s,5);
    }
    line(data+offsetof(Data,next),reinterpret_cast<const uint8_t *>(&next),8);
    ok=ok && e.ok;line(cave,code,static_cast<size_t>(e.at-code));return ok?0:1;
}
static uint32_t __fastcall next_of(uint8_t *officer,uint32_t from);
static Row rows[People];static ArmyRow armies[Armies];
static uint32_t __fastcall next_of(uint8_t *officer,uint32_t from) {const unsigned g=*reinterpret_cast<uint16_t *>(officer+NumberAt);return g<People?next_held(rows[g],officer+SlotAt,from):0u;}
static void relays_run(uint8_t *image) {
    const uint64_t base=reinterpret_cast<uint64_t>(image);DWORD was=0;
    check(VirtualProtect(image,0x1A00000,PAGE_EXECUTE_READWRITE,&was)!=0,"the copy of the EXE runs");
    near_code=near_room(image,0x20000);check(near_code!=nullptr,"room near the image");if(!near_code)return;
    make_catcher(near_code+0x8000);
    Data &data=*reinterpret_cast<Data *>(near_code+0x10000);static uint8_t objects[Count*ObjectSize],army[Armies*0x200];static uint64_t world[0x100000/8];static uint8_t table[201*ObjectSize];
    data.lo=reinterpret_cast<uint64_t>(objects);data.hi=data.lo+sizeof(objects);data.vbase=data.lo-First*ObjectSize;data.rows=reinterpret_cast<uint64_t>(rows);data.armies=reinterpret_cast<uint64_t>(armies);
    data.table=reinterpret_cast<uint64_t>(data.base_at);data.next=reinterpret_cast<uint64_t>(&next_of);
    set_base(data,256,1);set_base(data,300,200);set_base(data,301,44);set_base(data,512,31);set_base(data,1255,199);
    for(unsigned i=0;i<201;++i)world[0x774D0/8+i]=reinterpret_cast<uint64_t>(table)+i*ObjectSize;
    world[ArmyTable/8]=reinterpret_cast<uint64_t>(army);
    const uint64_t zero=world[0x774D0/8],w=reinterpret_cast<uint64_t>(world);memcpy(image+GA(GA_2780F60),&w,8);
    Emit e{near_code,near_code+0x7000,0};std::vector<Place> all;check(extra_tactics::make_places(e,base,reinterpret_cast<uint64_t>(&data),[&](const Place &p) {all.push_back(p);}),"relays near the image");
    size_t at=0;
    for(const Branch &b:branch_places) {
        const Place &p=all[at++];const uint64_t next=base+p.rva+p.len;
        for(uint32_t num:{201u,255u,256u,257u,300u,511u,512u,1000u,1254u,1255u,1256u,65535u,0x7FFFFFFFu,0xFFFFFFFFu}) {
            mark_regs();regs_in->r[b.num]=0xABCDEF0000000000ull|num;if(!b.anew && b.world!=b.num)regs_in->r[b.world]=w;
            if(!b.anew && b.world==b.num)check(false,"the world and the number in one register",p.rva);
            run_relay(p.relay,{next});const uint64_t want=ours(num)?data.lo+(num-First)*ObjectSize:zero;
            if(b.anew && b.world!=b.dst) {check(regs_out->r[b.world]==w,"the world's register",p.rva);expect("branch",p.rva,b.dst,want,next,1u<<b.world);}
            else expect("branch",p.rva,b.dst,want,next);
        }
    }
    for(const NumberPlace &n:number_places) {
        const Place &p=all[at++];const uint64_t next=base+p.rva+p.len;
        for(unsigned num:{0u,1u,31u,199u,200u,256u,300u,301u,512u,1254u,1255u}) {
            const uint64_t obj=num<First?zero+num*ObjectSize:data.lo+(num-First)*ObjectSize;mark_regs();regs_in->r[n.obj]=obj;regs_in->r[n.world]=w;run_relay(p.relay,{next});
            expect("number",p.rva,n.obj,uint64_t(n.base && num>=First?data.base_of[num]:num)*ObjectSize,next);
        }
        for(uint64_t obj:{data.hi,data.lo-ObjectSize}) {mark_regs();regs_in->r[n.obj]=obj;regs_in->r[n.world]=w;run_relay(p.relay,{next});expect("number beside ours",p.rva,n.obj,obj-zero,next);}
    }
    at+=many(limit_places);
    static uint8_t officer[0x200];const uint64_t o=reinterpret_cast<uint64_t>(officer);const auto person=[&](unsigned n) {*reinterpret_cast<uint16_t *>(officer+NumberAt)=static_cast<uint16_t>(n);};
    // ---- the ends of the loops: below the original's last number as before, then ours he has, in order, then out
    person(77);memset(officer+SlotAt,0,Slots);const uint8_t held[Slots]={1,44,44,200,0,5,199,31,7,1};memcpy(officer+SlotAt,held,Slots);
    rows[77]=Row();rows[77].slot[0]={1,256};rows[77].slot[1]={44,1000};rows[77].slot[2]={44,301};rows[77].slot[3]={200,300};rows[77].slot[5]={6,700};rows[77].slot[6]={199,1255};rows[77].slot[7]={31,0};rows[77].slot[9]={1,256};
    static uint8_t frame[0x400];
    for(const Loop &l:loop_places) {
        const Place &p=all[at++];const uint64_t next=base+p.rva+p.len,start=base+GA(l.id)+l.start;
        struct {unsigned n,then;} const t[]={{1,1},{l.top-1,l.top-1},{l.top,256},{201,256},{255,256},{256,256},{257,300},{301,301},{302,1000},{1001,1255},{1255,1255},{1256,0}};
        for(const auto &c:t)for(unsigned who:{77u,78u,People-1,People,0xFFFFu}) {
            person(who);mark_regs();unsigned loose=0;const uint32_t then=c.n<l.top?c.n:who==77?c.then:0;
            if(!l.where)regs_in->r[l.officer_reg]=o;else if(l.where==1)*on_stack=o;else {regs_in->r[RBP]=reinterpret_cast<uint64_t>(frame);memcpy(frame+l.officer_reg,&o,8);}
            regs_in->r[l.number]=c.n;if(l.second!=255) {regs_in->r[l.second]=c.n;}
            if(l.many)loose|=1u<<RDI;                                   // mov edi,70016h stands between the compare and the jump
            run_relay(p.relay,{next,start});const uint32_t left=then?then:c.n;
            if(l.second!=255) {check(regs_out->r[l.second]==left,"the second register",p.rva);loose|=1u<<l.second;}
            if(l.many)check(regs_out->r[RDI]==0x70016,"what stands between",p.rva);
            expect("loop",p.rva,l.number,left,then?start:next,loose);
        }
    }
    // ---- 22BDA3, 22BEB0: the slot of an officer
    rows[People-1].slot[9]={9,1255};
    struct {unsigned who,slot,holds,want;} const asks[]={{77,0,1,256},{77,1,44,1000},{77,2,44,301},{77,2,45,45},{77,2,0,0},{77,3,200,300},{77,4,0,0},{77,5,5,5},{77,7,31,31},{77,9,1,256},{78,1,44,44},{People-1,9,9,1255},{People,1,44,44},{0xFFFF,1,44,44},
        {77,3,255,255}};
    for(unsigned k:{SlotTest,SlotAnswer}) {
        const Place &p=all[at++];const uint64_t next=base+p.rva+p.len;const int who=k==SlotTest?RCX:RBP,out=k==SlotTest?R8:RAX;
        for(const auto &c:asks) {person(c.who);officer[SlotAt+c.slot]=static_cast<uint8_t>(c.holds);mark_regs();regs_in->r[who]=o;regs_in->r[R14]=c.slot;run_relay(p.relay,{next});expect("slot",p.rva,out,c.want,next,1u<<RDX);}
        officer[SlotAt+12]=33;person(77);mark_regs();regs_in->r[who]=o;regs_in->r[R14]=12;run_relay(p.relay,{next});expect("behind the last slot",p.rva,out,33,next,1u<<RDX);
    }
    const auto keep=[&](unsigned limit_reg) {
        const Place &p=all[at++];const uint64_t next=base+p.rva+p.len;
        for(uint32_t n:{0u,1u,199u,200u,201u,255u,256u,257u,1255u,1256u,70000u,0x7FFFFFFFu,0xFFFFFFFFu}) {
            mark_regs();regs_in->r[RAX]=n;regs_in->r[limit_reg]=200;run_relay(p.relay,{next});expect("the last number there can be",p.rva,RAX,ours(n)?n:static_cast<int32_t>(n)>200?200u:n,next);
        }
    };
    struct {unsigned n,byte;Cell cell;} const puts[]={{0,0,{0,0}},{1,1,{0,0}},{200,200,{0,0}},{255,255,{0,0}},{256,1,{1,256}},{300,200,{200,300}},{512,31,{31,512}},{1255,199,{199,1255}},{700,0,{0,700}}};
    keep(RBP);
    {   // 1F1BA2
        const Place &p=all[at++];const uint64_t next=base+p.rva+p.len;
        for(const auto &c:puts)for(unsigned who:{77u,People-1,People})for(unsigned k:{0u,9u}) {
            person(who);memset(officer+SlotAt,0xEE,Slots);static Row was_row;Row *r=who<People?&rows[who]:&was_row;for(Cell &x:r->slot)x={7,777};
            mark_regs();regs_in->r[RAX]=c.n;regs_in->r[RCX]=o;regs_in->r[RSI]=k;run_relay(p.relay,{next});check(caught==next,"learn",c.n);
            for(int i:{RCX,RBX,RBP,RSI,RDI,R10,R11,R12,R13,R14,R15})check(regs_out->r[i]==regs_in->r[i],"learn: another register changed",static_cast<unsigned>(i));
            for(unsigned j=0;j<Slots;++j)check(officer[SlotAt+j]==(j==k?c.byte:0xEE),"learn: the slot",c.n);
            for(unsigned j=0;j<RowCells;++j) {const Cell x=r->slot[j],want=j==k && who<People?c.cell:Cell{7,777};check(x.base==want.base && x.extra==want.extra,"learn: the cell",c.n);}
        }
    }
    keep(RBX);
    static const unsigned places_of[]={0,1,250,500};
    {   // 2D4F67
        const Place &p=all[at++];const uint64_t next=base+p.rva+p.len;
        for(const auto &c:puts)for(unsigned g:places_of)for(unsigned k=0;k<ArmySlots;++k) {
            for(ArmyRow &r:armies)for(Cell &x:r.slot)x={7,777};
            uint8_t *a=army+g*0x200;memset(a+ArmySlotAt,0xEE,4);mark_regs();regs_in->r[RAX]=c.n;regs_in->r[RSI]=reinterpret_cast<uint64_t>(a);regs_in->r[R15]=k;run_relay(p.relay,{next});
            check(caught==next,"army",c.n);for(int i=RCX;i<16;++i)if(i!=RSP)check(regs_out->r[i]==regs_in->r[i],"army: another register changed",static_cast<unsigned>(i));
            for(unsigned j=0;j<4;++j)check(a[ArmySlotAt+j]==(j==k?c.byte:0xEE),"army: the slot",c.n);
            for(unsigned q=0;q<Armies;++q)for(unsigned j=0;j<ArmyCells;++j) {const Cell x=armies[q].slot[j],want=q==g && j==k?c.cell:Cell{7,777};if(x.base!=want.base || x.extra!=want.extra)check(false,"army: the cell",c.n);}
        }
        // no army of the table: the byte is written, no cell
        for(ArmyRow &r:armies)for(Cell &x:r.slot)x={7,777};
        static uint8_t strange[0x40];mark_regs();regs_in->r[RAX]=300;regs_in->r[RSI]=reinterpret_cast<uint64_t>(strange);regs_in->r[R15]=1;run_relay(p.relay,{next});check(caught==next && strange[ArmySlotAt+1]==200,"no army of the table");
        for(const ArmyRow &r:armies)for(const Cell &x:r.slot)if(x.base!=7 || x.extra!=777)check(false,"no army of the table: a cell");
    }
    memset(static_cast<void *>(armies),0,sizeof armies);armies[0].slot[0]={5,256};armies[250].slot[1]={44,1000};armies[500].slot[2]={199,1255};armies[500].slot[1]={9,0};
    for(unsigned k:{ArmyList,ArmyWindow}) {
        const Place &p=all[at++];const uint64_t next=base+p.rva+p.len;const int who=k==ArmyList?R14:RAX,slot=k==ArmyList?RDI:RCX,out=k==ArmyList?RAX:RBX;
        struct {unsigned g,slot,holds,want;} const t[]={{0,0,5,256},{0,0,6,6},{0,1,5,5},{250,1,44,1000},{250,1,0,0},{251,1,44,44},{500,2,199,1255},{500,1,9,9},{500,2,200,200}};
        for(const auto &c:t) {uint8_t *a=army+c.g*0x200;a[ArmySlotAt+c.slot]=static_cast<uint8_t>(c.holds);mark_regs();regs_in->r[who]=reinterpret_cast<uint64_t>(a);regs_in->r[slot]=c.slot;run_relay(p.relay,{next});expect("army slot",p.rva,out,c.want,next);}
        static uint8_t strange[0x40];strange[ArmySlotAt]=5;mark_regs();regs_in->r[who]=reinterpret_cast<uint64_t>(strange);regs_in->r[slot]=0;run_relay(p.relay,{next});expect("no army of the table",p.rva,out,5,next);
    }
    check(at==all.size(),"every relay was run",static_cast<unsigned>(at));
}
int main(int n,char **v) {
    if(n==5 && !strcmp(v[1],"emit"))return emit(v+2);
    if(n<2) {printf("the unpacked EXE?\n");return 2;}
    // ---- the rule: a cell counts while the slot holds its base
    check(ours(256) && ours(1255) && !ours(255) && !ours(1256) && !ours(200) && !ours(0),"range");
    Row r{};r.slot[0]={5,300};r.slot[1]={5,300};r.slot[2]={7,256};r.slot[3]={0,900};r.slot[4]={9,1255};r.slot[9]={11,400};
    const uint8_t s[Slots]={5,5,7,0,9,0,0,0,0,12};
    const unsigned want[Slots]={300,300,256,900,1255,0,0,0,0,12};for(unsigned k=0;k<Slots;++k)check(slot_number(r,s,k)==want[k],"slot",k);
    {   // one after the other, each once, and out
        std::vector<unsigned> seen;for(unsigned n1=200;(n1=next_held(r,s,n1))!=0;++n1)seen.push_back(n1);check(seen==std::vector<unsigned>{256,300,900,1255},"those he has, in order");
        check(!next_held(Row{},s,0) && next_held(r,s,0)==256 && next_held(r,s,1255)==1255 && !next_held(r,s,1256),"the ends");
        Row full{};uint8_t fs[Slots];for(unsigned k=0;k<Slots;++k) {full.slot[k]={static_cast<uint16_t>(k+1),static_cast<uint16_t>(1255-k*111)};fs[k]=static_cast<uint8_t>(k+1);}
        unsigned count=0;for(unsigned n1=200;(n1=next_held(full,fs,n1))!=0;++n1)++count;check(count==Slots,"ten of them",count);
        for(unsigned k=0;k<Slots;++k) {full.slot[k]={5,777};fs[k]=5;}count=0;for(unsigned n1=200;(n1=next_held(full,fs,n1))!=0;++n1)++count;check(count==1,"ten equal ones",count);
    }
    static Data d;set_base(d,256,1);set_base(d,1255,200);check(d.base_of[256]==1 && d.base_at[0]==0x90 && d.base_at[8]==0x90 && !d.base_at[9] && d.base_at[Count*9-1]==200*0x90 && !d.base_at[Count*9-10],"the bases by address");
    // ---- the places
    uint8_t *const image=map_exe(v[1]);if(!image) {printf("the EXE?\n");return 2;}
    alignas(16) static uint8_t code[0x8000];unsigned places=0;std::set<unsigned> taken;
    Emit e{code,code+sizeof(code),0x141000000ull-reinterpret_cast<uintptr_t>(code)};
    check(extra_tactics::make_places(e,0x140000000ull,0x141008000ull,[&](const Place &p) {
        ++places;check(!memcmp(image+p.rva,p.before,p.len),"the original's bytes",p.rva);check(p.len>=5 && p.len<=32,"length",p.rva);
        for(unsigned i=0;i<p.len;++i)check(taken.insert(p.rva+i).second,"two of ours on one byte",p.rva);
        check((p.after!=nullptr)==(p.relay==0),"a relay or bytes",p.rva);if(p.after)check(memcmp(p.after,p.before,p.len)!=0,"new bytes",p.rva);
    }),"every place is known");
    check(places==kPlaces,"count",places);
    for(const CallPlace &c:call_places) {
        const unsigned site=GA(c.id)+c.at,to=GA(c.target);int32_t rel;memcpy(&rel,image+site+1,4);check(GA(c.id) && image[site]==0xE8 && site+5+rel==to,"a call of the number",site);
        for(unsigned i=0;i<5;++i)check(taken.insert(site+i).second,"a call in a place of ours",site);
    }
    Emit small{code,code+64,0};check(!extra_tactics::make_places(small,0x140000000ull,0x141008000ull,[](const Place &) {}),"a room that is too small says so");
    Emit far_off{code,code+sizeof(code),0x240000000ull-reinterpret_cast<uintptr_t>(code)};
    check(!extra_tactics::make_places(far_off,0x140000000ull,0x241008000ull,[](const Place &) {}),"out of reach says so");
    const unsigned relay_bytes=static_cast<unsigned>(e.at-code);relays_run(image);
    printf("{\"test\":\"extra_tactics_fixture\",\"status\":\"%s\",\"checks\":%u,\"failed\":%u,\"places\":%u,\"calls\":%u,\"relay_bytes\":%u}\n",failed?"failed":"passed",checks,failed,places,many(call_places),relay_bytes);
    return failed?1:0;
}
