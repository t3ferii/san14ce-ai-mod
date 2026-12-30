
// 능력치 상한 200 and the growth past 100, a part of the scenario editor's switch (own file and stage since edui1228-16, 2026-12-28; before that in
// native_modpack.inl). Evidence and source fingerprints: research/modpack_v16/INTEGRATION.md. The convenience module compiles the tables and
// stats200_guards_match only and calls the body through core.stage "stats200" (src/modpack_stage.h). The address guard fixture compiles all of it.
// F-03, docs/MODULARIZATION_PLAN.md section 6: the caps, the item-0x7B clamp relay and the growth relay are registered with the Layout hook manager
// as owner "stats200" in one all-or-none transaction; this unit writes no image bytes itself. Without the manager (the guard fixture builds this
// unit unrouted) the feature stays off.
#include "game_addresses.h"
#include "stat_growth.h"
struct ModpackBytes {unsigned rva,size;unsigned char before[16],after[16];};
#include "stats200_tables.h"
#if defined(SPLIT_PACKAGE) || defined(SPLIT_FIXTURE_MODPACK)
static void modpack_extended_growth(Obj person,unsigned ability) { COST_SCOPE("modpack_extended_growth");
    if(!person || ability>=5)return;
    unsigned current=person[0xEC+ability];if(current<100 || current>=200)return;
    Obj table=reinterpret_cast<Obj(__fastcall *)()>(image+GA(GA_337C40))();if(!table)return;
    Obj r99=pointer(table,0x60+99*8),r100=pointer(table,0x60+100*8);
    using Valid=int(__fastcall *)(Obj);
    auto valid=reinterpret_cast<Valid>(image+GA(GA_331750));
    if(!r99 || !r100 || !valid(r99) || !valid(r100))return;
    unsigned &experience=*reinterpret_cast<unsigned *>(person+0x104+ability*4);
    unsigned a=*reinterpret_cast<unsigned *>(r99+0x10+ability*4);
    unsigned b=*reinterpret_cast<unsigned *>(r100+0x10+ability*4);
    // s66 (refactor1214-42): the floor of the present value first, as 4C7E20 stores it for values up to 100; growth goes on from there.
    const unsigned had=experience,floor=statgrowth::floor_of(current,had,a,b,ability);
    if(floor!=had)experience=floor;
    const unsigned next=statgrowth::advance(current,floor,a,b,ability);
    person[0xEC+ability]=static_cast<unsigned char>(next);
#ifndef NO_RUNTIME_LOG
    // army = officer | ability << 16, value = old | new << 8 | 1 << 16 when the floor was stored, hex = experience now
    static volatile LONG lines;
    if((next!=current || floor!=had) && InterlockedIncrement(&lines)<=400)
        log_event("stats200_growth",*reinterpret_cast<unsigned short *>(person+0x10)|ability<<16,current|next<<8|(floor!=had?1u<<16:0u),floor);
#endif
}
static Obj modpack_relay;
// Item-0x7B clamp (stats200, 22FCE0/231770 "stat 4 with item 0x7B = 100"). Long form (previous build, removed at the 1a4a447d re-base): JE rel8 + 6-byte NOP, patched in
// place by the modpack_bytes row (raise to 100 only below 100). Short form (1a4a447d, local10): JE rel8 + 3-byte NOP whose next
// byte is the loop head (a jump target), so the row cannot fit; the JE target MOV ESI,100 (5 bytes, reached only from that JE)
// becomes an E9 to a relay doing the same "raise to 100 only below 100" and returning past the MOV.
static Obj modpack_clamp_relay;
static unsigned modpack_clamp_rva;                                      // the MOV ESI,100 the clamp relay replaces; 0 = not prepared
static unsigned char modpack_clamp_expect[5],modpack_growth_expect[5];  // image bytes under the two relay spans, copied once the guards passed
#endif
static unsigned modpack_clamp_short() {   // RVA of the MOV ESI,100 in the short form, else 0
    unsigned r=GA(GA_231AFB);const unsigned char nop3[]={0x0F,0x1F,0x00},mov[]={0xBE,0x64,0x00,0x00,0x00};
    if(!r || image[r]!=0x74 || ga::mcmp_at(image,r+2,nop3,3))return 0;
    unsigned t=r+2+static_cast<unsigned>(static_cast<int>(static_cast<signed char>(image[r+1])));
    return t>r+5 && t<r+0x80 && !ga::mcmp_at(image,t,mov,5)?t:0;
}
#if defined(SPLIT_PACKAGE) || defined(SPLIT_FIXTURE_MODPACK)
static bool prepare_modpack_clamp() {
    unsigned t=modpack_clamp_short();if(!t)return false;
    if(modpack_clamp_relay && modpack_clamp_rva==t)return true;   // made already (asked again without the growth): the page is read-only now
    if(!modpack_clamp_relay)modpack_clamp_relay=allocate_near(image+t);
    Obj p=modpack_clamp_relay;if(!p)return false;
    const unsigned char code[]={0x83,0xFE,0x64,0x7D,0x05,0xBE,0x64,0x00,0x00,0x00};   // CMP ESI,100; JGE +5; MOV ESI,100
    memcpy(p,code,sizeof(code));absolute_jump(p+sizeof(code),image+t+5);
    DWORD old=0;
    if(!VirtualProtect(p,4096,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),p,4096))return false;
    modpack_clamp_rva=t;memcpy(modpack_clamp_expect,image+t,sizeof(modpack_clamp_expect));
    return true;
}
static bool prepare_modpack_growth() {
    modpack_relay=allocate_near(image+GA(GA_2BC30A));if(!modpack_relay)return false;
    Obj p=modpack_relay;
    // Native RSP is aligned here. R13/R15/RSI/RDI remain native nonvolatile state.
    // 2026-11-18 fix: 2BC0D0 saves the caller's R14 at 2BC163 (mov [rsp+48h],r14) and restores it only at 2BC313
    // (mov r14,[rsp+48h]); the epilogue does not. The >=100 path below leaves for 2BC3C8, past that restore, so it
    // reloads R14 itself first (4C 8B 74 24 48). Same fix as the integrated patch's Stats200New GrowBridge (R43).
    const unsigned char code[]={0x41,0x83,0xFD,0x64,0x72,0x3A,   // cmp r13d,100; jb +3Ah (-> 64, native path)
        0x4C,0x8B,0x74,0x24,0x48,                                 // mov r14,[rsp+48h]
        0x48,0x83,0xEC,0x20,0x48,0x89,0xF1,0x89,0xFA,0x48,0xB8};  // sub rsp,20h; mov rcx,rsi; mov edx,edi; mov rax,imm64
    memcpy(p,code,sizeof(code));*reinterpret_cast<void **>(p+22)=reinterpret_cast<void *>(&modpack_extended_growth);
    const unsigned char done[]={0xFF,0xD0,0x48,0x83,0xC4,0x20};memcpy(p+30,done,sizeof(done));   // call rax; add rsp,20h
    absolute_jump(p+36,image+GA(GA_2BC3C8));   // ends at 50, before the native path at 64
    memcpy(p+64,image+GA(GA_2BC30A),4); // LEA EBX,[R13+1]
    p[68]=0xE8;*reinterpret_cast<int *>(p+69)=static_cast<int>((image+GA(GA_337C40))-(p+73));
    absolute_jump(p+73,image+GA(GA_2BC313));
    DWORD old=0;
    if(!VirtualProtect(p,4096,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),p,4096))return false;
    memcpy(modpack_growth_expect,image+GA(GA_2BC30A),sizeof(modpack_growth_expect));
    return true;
}
#endif
static bool stats200_guards_match(bool stats=true,bool growth=true) {
    if(stats && !modpack_clamp_short())return false;
    if(stats)for(const auto &p:modpack_bytes)if(ga::mcmp_at(image,p.rva,p.before,p.size))return false;
    if(stats)for(const auto &p:modpack_data_bytes)if(ga::mcmp_at(image,p.rva,p.before,p.size))return false;
    const unsigned char growth_bytes[]={0x41,0x8D,0x5D,0x01,0xE8,0x2D,0xB9,0x07,0x00};
    // growth: LEA EBX,[R13+1]; CALL rel32. The rel32 differs per build, so the CALL target (GA_337C40) is judged, not the displacement.
    auto growth_ok=[&]() {
        unsigned g=GA(GA_2BC30A),c=GA(GA_337C40);
        if(!g || !c || ga::mcmp(image,GA_2BC30A,0,growth_bytes,5))return false;
        int rel;memcpy(&rel,image+g+5,4);
        return static_cast<int64_t>(g)+9+rel==static_cast<int64_t>(c);
    };
    return !growth || growth_ok();
}
#if defined(SPLIT_PACKAGE) || defined(SPLIT_FIXTURE_MODPACK)
// Runtime copies of the stats200 byte rows (code rows and the data row): the manager compares `expect` literally, while the guards (ga::mcmp_at)
// judged the pristine bytes of the running build (a known build against its own original bytes, an unknown one with wildcards). So once the guards
// have passed, `before` is taken from the image (the same step as traits9_copy_before); `after` is unchanged.
static ModpackBytes modpack_rows[sizeof(modpack_bytes)/sizeof(modpack_bytes[0])];
static ModpackBytes modpack_data_rows[sizeof(modpack_data_bytes)/sizeof(modpack_data_bytes[0])];
static bool modpack_rows_ready;
static bool modpack_copy_row(const ModpackBytes &source,ModpackBytes &row) {
    row=source;
    if(!row.rva || row.size>sizeof(row.before))return false;
    memcpy(row.before,image+row.rva,row.size);return true;
}
static bool modpack_copy_before() {
    for(size_t n=0;n<sizeof(modpack_bytes)/sizeof(modpack_bytes[0]);++n)if(!modpack_copy_row(modpack_bytes[n],modpack_rows[n]))return false;
    for(size_t n=0;n<sizeof(modpack_data_bytes)/sizeof(modpack_data_bytes[0]);++n)if(!modpack_copy_row(modpack_data_bytes[n],modpack_data_rows[n]))return false;
    modpack_rows_ready=true;return true;
}
// Result: 1 = a piece could not be prepared, 3 = the guards no longer match (the caller then re-checks them).
// stats and growth are the feature flags: the caller owns them, this unit never reads mod_features.
static unsigned prepare_stats200(bool stats,bool growth) {
    unsigned failed=0;
    if(!stats200_guards_match(stats,growth))return 3;
    if(stats && !modpack_copy_before())failed|=1;
    if(growth && !prepare_modpack_growth())failed|=1;
    if(stats && !prepare_modpack_clamp())failed|=1;
    return failed;
}
#ifdef LAYOUT_ROUTED
// Stats200 hooks (F-03): owner "stats200" is ONE manager transaction, LF_Y = YIELD_IF_PEER|ALL_OR_NONE. The clamp relay span, the code rows, the data
// row and the growth relay span stand or fall together (a refused or yielded piece takes the others back, as the former hand-written publish did),
// and a same-function peer (R1 ModPack Stats200) makes the whole owner yield. The manager writes every covering 16-byte block with one CMPXCHG16B (a
// patch longer than a block is not atomic as a whole; safety rests on the single UI-thread registration before the patched paths run) and its
// unhook puts bytes back only while they are still ours.
static bool register_stats200_code() {
    for(const auto &p:modpack_rows)
        if(layout_client::bytes("stats200",p.rva,p.before,p.after,p.size,LF_Y)<=0)return false;
    return true;
}
static bool register_stats200_data() {
    for(const auto &p:modpack_data_rows)
        if(layout_client::bytes("stats200",p.rva,p.before,p.after,p.size,LF_Y)<=0)return false;
    return true;
}
static bool register_stats200(bool growth) {
    layout_client::Transaction transaction;
    if(!modpack_rows_ready || !modpack_clamp_rva || !modpack_clamp_relay)return false;
    if(layout_client::span("stats200",modpack_clamp_rva,modpack_clamp_expect,sizeof(modpack_clamp_expect),modpack_clamp_relay,LF_Y)<=0)return false;
    log_event("stats200_clamp_relay",1);
    if(!register_stats200_code() || !register_stats200_data())return false;
    // v12.8: natural growth past 100 is a separate (dependent) switch.
    if(growth && (!modpack_relay ||
        layout_client::span("stats200",GA(GA_2BC30A),modpack_growth_expect,sizeof(modpack_growth_expect),modpack_relay,LF_Y)<=0))return false;
    log_event("stats200_rows",static_cast<unsigned>(sizeof(modpack_rows)/sizeof(modpack_rows[0])),
        static_cast<unsigned>(sizeof(modpack_data_rows)/sizeof(modpack_data_rows[0])),growth?1u:0u);
    transaction.done=true;return true;
}
// Caps + clamp relay + growth gate (growth is its dependent switch). 1 = failed; its registrations are taken back by the transaction.
static unsigned publish_stats200(bool stats,bool growth) {return stats && !register_stats200(growth)?1u:0u;}
#else
// No Layout manager (only the address guard fixture builds this unit unrouted, and it never publishes): nothing is applied.
static unsigned publish_stats200(bool stats,bool) {return stats?1u:0u;}
#endif
#endif
