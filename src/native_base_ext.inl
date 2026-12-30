// Base number extension 62..255, stage 1 hooks (user 2026-12-17, docs/BASE_EXT_PLAN.md 2 「1단계 확정 규칙」, docs/BASE_EXT_PC_CHECK.md 3).
// Sole owner SAN14_ScenarioEditor.dll (included by scenario_editor_dll.cpp). Any game thread calls the patched code.
//
// Nine places turn a city / gate / building pointer into a number by (p - table[0]) / size. Extension objects will live in blocks of their
// own, where that formula is wrong, so each place asks base_ext_model.h first once such a block exists. Nothing makes one yet (stage 1 only
// puts the hooks in): `live` stays 0 and every call runs the original instructions.
//  entries (7 bytes, mov rax,[q])            22F5B0 city -> number, 22F7D0 gate -> gate slot, 233FF0 building is city, 234570 building is gate
//  inside (the instruction(s) that subtract)  224C00+25 224DA0+25 225860+13 2258C0+13, 234B20+F0 (a loop head: exactly its 9 bytes)
// Not touched: 234950 2355E0 2359B0 (their answers stay right) and 22F930 (the building block never grows).
//
// The relay of a place: no block -> the covered instructions, then the game's own next instruction, so the numbers come from the original
// code. A block -> every volatile register is saved, slow() computes, the result goes into the register the original leaves it in and the
// original goes on after its division. slow() reads the world pointer on every call and answers "use the original" while it is 0: nothing
// of the world is read or kept when the hooks go in (they may be in before the world exists).
#include "base_ext_model.h"
#include "base_ext_site.h"
namespace base_ext_hooks {
static const char *const BaseExtOwner="scenario_editor_base_ext";
enum Site : unsigned {CityNumber,GateNumber,BuildingCity,BuildingGate,AreaBegin,AreaEnd,CityBind,GateBind,CityListed,SiteCount};
enum Reg : unsigned char {RegAx,RegCx,RegDx};
struct Frame {uint64_t r11,r10,r9,r8,rbx,rdx,rcx,rax;};   // as the relay pushes them, lowest address first
struct Row {unsigned id,at,len,resume;Reg in;bool indirect;Reg out;unsigned char bytes[9];};   // resume 0 = return to the caller
static const Row rows[SiteCount]={
    {GA_22F5B0,0,7,0,RegCx,false,RegAx,{0x48,0x8B,0x05}},   // bytes 3..6 = rel32 to the world pointer, filled in by expected()
    {GA_22F7D0,0,7,0,RegCx,false,RegAx,{0x48,0x8B,0x05}},
    {GA_233FF0,0,7,0,RegCx,false,RegAx,{0x48,0x8B,0x05}},
    {GA_234570,0,7,0,RegCx,false,RegAx,{0x48,0x8B,0x05}},
    {GA_224C00,0x25,7,0x47,RegCx,false,RegDx,{0x49,0x2B,0x88,0x38,0xDD,0,0}},                       // sub rcx,[r8+DD38]
    {GA_224DA0,0x25,7,0x47,RegCx,false,RegDx,{0x48,0x2B,0x88,0x38,0xDD,0,0}},                       // sub rcx,[rax+DD38]
    {GA_225860,0x13,7,0x35,RegDx,false,RegDx,{0x48,0x2B,0x90,0x38,0xDD,0,0}},                       // sub rdx,[rax+DD38]
    {GA_2258C0,0x13,7,0x35,RegDx,false,RegDx,{0x48,0x2B,0x90,0xD8,0xDE,0,0}},                       // sub rdx,[rax+DED8]
    {GA_234B20,0xF0,9,0x10A,RegCx,true,RegDx,{0x48,0x8B,0x11,0x49,0x2B,0xD0,0x49,0x8B,0xC2}}};      // mov rdx,[rcx]; sub rdx,r8; mov rax,r10
static const unsigned kStub=320,kCode=64*1024,kData=80*1024,kSampleMask=0x3F;
static_assert(SiteCount*kStub<=kCode,"relays fit their page");
// The data pages, apart from the code pages (writes next to running code are slow). live: nonzero while extension blocks exist. city / known /
// troop: what a number is for the compares of native_base_checks.inl, 0 = yes, 2 = no (a city; a base; an officer place that is a troop).
// style: the 3D shape of each city (1A235A0 and the new ones). work: 32D90's table of base pairs, 127 wide. district mark legion: native_base_side.inl.
struct Data {volatile uint64_t live,wide;uint64_t base[256];volatile uint32_t calls[SiteCount],searched;uint16_t per_base[256];uint8_t far_any,far_base[sedit::MaxBase+1];
    unsigned char city[256],known[256],troop[256];int style[128];unsigned work[128*128];int report[128][6];unsigned district[128],mark[128];uint64_t legion[128];};   // base: object of an extension number (native_base_create.inl), 0 = none
static_assert(sizeof(Data)<=kData && sizeof(Data::work)==64*1024,"the data fits its pages");
static Obj relay;
static Data *data;
static int handles[SiteCount];
static base_ext::Table table;                    // off: every number keeps its original meaning
static uintptr_t ext_city_first,ext_gate_first;  // object 62 of each extension block, 0 = none
static volatile LONG samples,mismatches;         // diagnostic builds: relay calls compared with the original formula
static unsigned logged_calls[SiteCount];
static uint64_t &reg(Frame *f,Reg r) {return r==RegAx?f->rax:r==RegCx?f->rcx:f->rdx;}
static uint64_t answer(unsigned site,const Row &r,Obj world,uintptr_t p,uintptr_t city,uintptr_t gate,const base_ext::Table &t) {
    switch(site) {
    case GateNumber:case GateBind: {
        const long long n=base_ext::gate_slot_of(reinterpret_cast<uintptr_t>(pointer(world,sedit::off::GateTable)),gate,p);
        return r.out==RegAx?static_cast<uint64_t>(n):static_cast<uint32_t>(n);
    }
    case BuildingCity:return base_ext::building_is_city(t,base_ext::building_slot_of(reinterpret_cast<uintptr_t>(pointer(world,sedit::off::BuildingTable)),p))?1u:0u;
    case BuildingGate:return base_ext::building_is_gate(t,base_ext::building_slot_of(reinterpret_cast<uintptr_t>(pointer(world,sedit::off::BuildingTable)),p))?1u:0u;
    default: {
        const long long n=base_ext::number_of_city(reinterpret_cast<uintptr_t>(pointer(world,sedit::off::CityTable)),city,p);
        return r.out==RegAx?static_cast<uint64_t>(n):static_cast<uint32_t>(n);
    }
    }
}
// true: the answer is in the frame. false: the relay runs the original instructions.
static int __fastcall slow(unsigned site,Frame *f) {
    const Row &r=rows[site];
    const Obj world=pointer(image,GA(GA_2780F60));
    if(!world)return false;
    uintptr_t p=static_cast<uintptr_t>(reg(f,r.in));
    if(r.indirect)p=*reinterpret_cast<const uintptr_t *>(p);
    if(!data->live) {
#ifndef NO_RUNTIME_LOG
        // Sampled only: the rules of base_ext_model.h with no extension must say what the original formula says. The original still runs.
        static const base_ext::Table off;
        const uint64_t mine=answer(site,r,world,p,0,0,off);
        const unsigned slot_at=site==BuildingCity || site==BuildingGate?sedit::off::BuildingTable:site==GateNumber || site==GateBind?sedit::off::GateTable:sedit::off::CityTable;
        const long long d=static_cast<long long>(p-reinterpret_cast<uintptr_t>(pointer(world,slot_at)));
        const unsigned slot=static_cast<unsigned>(d>>5);
        const uint64_t original=site==BuildingCity?(slot && slot<=0x33?1u:0u):site==BuildingGate?(slot-0x34u<=9u?1u:0u):
            r.out==RegAx?static_cast<uint64_t>(d/(slot_at==sedit::off::GateTable?0xC0:0x168)):static_cast<uint32_t>(d/(slot_at==sedit::off::GateTable?0xC0:0x168));
        InterlockedIncrement(&samples);
        if(mine!=original)InterlockedIncrement(&mismatches);
#endif
        return false;
    }
    reg(f,r.out)=answer(site,r,world,p,ext_city_first,ext_gate_first,table);
    return true;
}
struct Code {
    Obj at;
    void put(std::initializer_list<unsigned char> b) {for(unsigned char c:b)*at++=c;}
    void u32(uint32_t v) {memcpy(at,&v,4);at+=4;}
    void u64(const void *p) {const uint64_t v=reinterpret_cast<uint64_t>(p);memcpy(at,&v,8);at+=8;}
    void rip(const volatile void *to,unsigned after) {u32(static_cast<uint32_t>(reinterpret_cast<const volatile unsigned char *>(to)-(at+4+after)));}
    void jump(const void *to) {put({0xFF,0x25});u32(0);u64(to);}
};
static bool expected(const Row &r,unsigned rva,unsigned char out[9]) {
    memcpy(out,r.bytes,9);
    if(!r.at)for(unsigned i=3;i<7;++i)out[i]=base_ext_site::original_byte(rva,GA(GA_2780F60),i);
    return !memcmp(image+rva+r.at,out,r.len);
}
static void emit(unsigned site,Obj stub) {
    const Row &r=rows[site];const unsigned rva=GA(r.id);
    memcpy(stub,base_ext_site::kTag,base_ext_site::kTagBytes);
    Code c{stub+base_ext_site::kTagBytes};
#ifndef NO_RUNTIME_LOG
    c.put({0xFF,0x05});c.rip(&data->calls[site],0);                                  // inc dword [calls]  (not locked: an estimate)
    c.put({0xF7,0x05});c.rip(&data->calls[site],4);c.u32(kSampleMask);                // test dword [calls],3F
    c.put({0x0F,0x84});Obj sampled=c.at;c.u32(0);                                     // jz slow
#endif
    c.put({0x48,0x83,0x3D});c.rip(&data->live,1);c.put({0});                          // cmp qword [live],0
    c.put({0x0F,0x85});Obj wanted=c.at;c.u32(0);                                      // jnz slow
    const Obj original=c.at;
    if(r.at)for(unsigned i=0;i<r.len;++i)c.put({r.bytes[i]});                         // position independent
    else {c.put({0x48,0xA1});c.u64(image+GA(GA_2780F60));}                           // mov rax,[q]
    c.jump(image+rva+r.at+r.len);
    const Obj slow_at=c.at;
    auto patch=[&](Obj field) {const int rel=static_cast<int>(slow_at-(field+4));memcpy(field,&rel,4);};
    patch(wanted);
#ifndef NO_RUNTIME_LOG
    patch(sampled);
#endif
    c.put({0x50,0x51,0x52,0x53,0x41,0x50,0x41,0x51,0x41,0x52,0x41,0x53});             // push rax rcx rdx rbx r8 r9 r10 r11
    c.put({0x48,0x89,0xE3,0x48,0x83,0xE4,0xF0,0x48,0x81,0xEC,0x80,0,0,0});            // mov rbx,rsp; and rsp,-16; sub rsp,80h
    static const unsigned char xmm[6]={0x44,0x4C,0x54,0x5C,0x64,0x6C};
    for(unsigned i=0;i<6;++i)c.put({0x0F,0x29,xmm[i],0x24,static_cast<unsigned char>(0x20+16*i)});   // movaps [rsp+20h..],xmm0..5
    c.put({0xB9});c.u32(site);c.put({0x48,0x89,0xDA});                                // mov ecx,site; mov rdx,rbx
    c.put({0x48,0xB8});c.u64(reinterpret_cast<const void *>(&slow));c.put({0xFF,0xD0,0x84,0xC0});   // call slow; test al,al
    for(unsigned i=0;i<6;++i)c.put({0x0F,0x28,xmm[i],0x24,static_cast<unsigned char>(0x20+16*i)});   // nothing below changes the flags
    c.put({0x48,0x89,0xDC,0x41,0x5B,0x41,0x5A,0x41,0x59,0x41,0x58,0x5B,0x5A,0x59,0x58});
    c.put({0x0F,0x84});{const int rel=static_cast<int>(original-(c.at+4));c.u32(static_cast<uint32_t>(rel));}   // jz original
    if(r.resume)c.jump(image+rva+r.resume);
    else c.put({0xC3});
}
// Fills the relays and the data page. false: a place does not hold the original bytes (bad = its index) or there is no memory near the image.
static void emit_more_all();
static bool prepare(unsigned &bad) {
    for(bad=0;bad<SiteCount;++bad) {
        unsigned char want[9];const unsigned rva=GA(rows[bad].id);
        if(!rva || !expected(rows[bad],rva,want))return false;
    }
    if(!GA(GA_2780F60))return false;
    const uintptr_t base=reinterpret_cast<uintptr_t>(image);
    for(uintptr_t offset=uintptr_t(3)<<24;!relay && offset<uintptr_t(7)<<28;offset+=uintptr_t(1)<<16)   // E9 reaches +-2 GB
        relay=static_cast<Obj>(VirtualAlloc(reinterpret_cast<void *>((base+offset)&~uintptr_t(0xFFFF)),kCode+kData,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!relay)return false;
    data=reinterpret_cast<Data *>(relay+kCode);
    for(unsigned i=0;i<SiteCount;++i)emit(i,relay+i*kStub);
    emit_more_all();
    DWORD old=0;
    if(!VirtualProtect(relay,kCode,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),relay,kCode)) {
        VirtualFree(relay,0,MEM_RELEASE);relay=nullptr;data=nullptr;return false;
    }
    return true;
}
static Obj entry(unsigned site) {return relay+site*kStub+base_ext_site::kTagBytes;}
// The four functions that stay as they are: bit i set = its first instruction reads what the original reads (a check only, no hook).
static unsigned untouched() {
    static const struct {unsigned id,at;unsigned char bytes[7];} keep[4]={
        {GA_234950,0x6B,{0x48,0x2B,0x88,0x38,0xDD,0,0}},{GA_2355E0,0x1D,{0x48,0x2B,0x91,0x38,0xDD,0,0}},
        {GA_2359B0,0x1D,{0x48,0x2B,0x91,0xD8,0xDE,0,0}},{GA_22F930,0x07,{0x48,0x2B,0x88,0x98,0xDA,0x06,0}}};
    unsigned bits=0;
    for(unsigned i=0;i<4;++i)if(GA(keep[i].id) && !memcmp(image+GA(keep[i].id)+keep[i].at,keep[i].bytes,7))bits|=1u<<i;
    return bits;
}
static unsigned installed() {
    unsigned bits=0;
    for(unsigned i=0;i<SiteCount;++i)if(handles[i]>0 && layout->hook_state(handles[i])==LAYOUT_STATE_INSTALLED)bits|=1u<<i;
    return bits;
}
#include "native_base_create.inl"
static void emit_more_all() {for(unsigned i=0;i<MoreCount;++i)emit_more(i);emit_checks();emit_sides();}
static void install() {
    if(!layout || !layout->hook_span)return;
#ifndef NO_RUNTIME_LOG
    // [diagnostics] ai_trace_original=1 puts its own jumps on some of these entries and wants a game without mod hooks.
    if(GetPrivateProfileIntW(L"diagnostics",L"ai_trace_original",0,(game_folder()+L"\\AI_TacticsMod\\기능설정.ini").c_str())!=0) {
        editor_log("base_ext_skipped_trace");return;
    }
#endif
    unsigned bad=0;
    if(!prepare(bad)) {fail_note::add("editor.gates","ext bad=%u at=%X",bad,bad<SiteCount?GA(rows[bad].id):0u);editor_log("base_ext_rejected",bad,bad<SiteCount?GA(rows[bad].id):0u);return;}
    unsigned registered=0;
    for(unsigned i=0;i<SiteCount;++i) {
        unsigned char want[9];const unsigned rva=GA(rows[i].id);
        if(!expected(rows[i],rva,want))break;
        handles[i]=layout->hook_span(BaseExtOwner,rva+rows[i].at,want,rows[i].len,entry(i),LAYOUT_ALL_OR_NONE);
        if(handles[i]>0)registered|=1u<<i;
    }
    editor_log("base_ext_registered",registered,SiteCount);
    install_more();
}
static void log_state() {const unsigned hooks=installed(),kept=untouched();editor_log("base_ext_hooks",hooks,kept);}   // 1FF, F = all nine in, four originals in place
// Calls since the last line, one line per place, then the sampled comparison (diagnostic builds).
static void log_calls(unsigned when) {
#ifndef NO_RUNTIME_LOG
    if(!data)return;
    for(unsigned i=0;i<SiteCount;++i) {
        const unsigned now=data->calls[i],n=now-logged_calls[i];logged_calls[i]=now;
        editor_log("base_ext_calls",GA(rows[i].id),n);
    }
    const unsigned s=static_cast<unsigned>(samples),m=static_cast<unsigned>(mismatches);
    editor_log("base_ext_compare",s,m);editor_log("base_ext_when",when,installed());
#else
    (void)when;
#endif
}
}
