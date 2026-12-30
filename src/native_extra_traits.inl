// [scenario_editor] extra_traits (user 2026-12-27 「원작 개성을 1000개 이상 확장」, 「원작 데이터셋은 유지한채로 추가 표를 모드로 거는 방법」, 「패키지로 진행해줘」): traits
// 356..1355 beside the original's 356. The table of the original stays as it is and no save holds a number of ours: extra_traits.h has the rule, the relays
// and what a save is given, tools/extra_trait_sites.py finds the places (112 table reads, 6 object -> number, 16 limits; extra_trait_places.h adds seven of a shape
// of their own). All places go in together or not at all (LAYOUT_ALL_OR_NONE).
// Memory: the relays and what they read (Data) in one block near the image, the records and the officers' cells in a second one. Neither is ever freed: a number the
// game still holds after the switch went off meets the original's own limits, and a relay a thread stands in stays.
// Who writes: the scenario editor alone, through the service traits.extra (service_contracts.h), on the game thread.
#include "extra_trait_places.h"
#include "host_services.h"
#include "service_contracts.h"
namespace extra_traits {
static const char *const Owner="extra_traits";
constexpr unsigned kCode=0x8000,kNewLike=256,kTable=0x7DD18,kSlot=0x118,kArmyTable=0x7E838,kArmySlot=0x64,kArmyGiver=0xAC,kArmyLeft=0xF4;
static_assert(sizeof(San14ExtraTraitCellV1)==sizeof(Cell),"the service hands the rows out");
static Obj block;                    // relays, Data behind them
static Data *data;
static uint8_t *objects;
static Row *rows;
static volatile LONG installed;      // every place of ours is in
static int first_handle;
static void *next_slots,*next_left; // 2209D0, 3FCC80
static int __cdecl ready() {
    if(!mod_features.extra_traits || !InterlockedCompareExchange(&installed,0,0))return 0;
    const San14LayoutApiV1 *api=layout_client::get();if(!api || !api->hook_state)return 0;
    const int s=api->hook_state(first_handle);return s==LAYOUT_STATE_INSTALLED || s==LAYOUT_STATE_CHAINED;
}
static uint8_t *object(unsigned n) {return objects+static_cast<size_t>(n-First)*ObjectSize;}
// The records' first 10h bytes (the class and what its constructor leaves) are those of a new trait of the original.
static bool heads() {
    // a new trait nobody made has no effect and is "dead" to the original (235C10): its class is asked, not whether it lives
    Obj like=world()?pointer(world(),kTable+kNewLike*8u):nullptr,one=world()?pointer(world(),kTable+8u):nullptr;
    if(!like || !one || !pointer(like,0) || pointer(like,0)!=pointer(one,0))return false;
    for(unsigned n=First;n<=Last;++n)memcpy(object(n),like,0x10);
    return true;
}
static void __cdecl clear() {
    if(!data)return;
    memset(rows,0,sizeof(Row)*People);memset(objects,0,static_cast<size_t>(Count)*ObjectSize);memset(data->base_of,0,sizeof data->base_of);
    heads();
}
// The flags of a trait of the original stand encoded in its vector (+C8h); the getter 1707A0(trait, bit) reads them out, ours have them plain in +BFh and no vector.
static int __cdecl make(uint32_t n,uint32_t base) {
    if(!data || !ours(n) || base>=kNewLike || !heads())return 0;
    uint8_t *o=object(n);memset(o+0x10,0,ObjectSize-0x10);data->base_of[n]=0;
    if(!base)return 1;
    Obj from=pointer(world(),kTable+base*8u);if(!valid(from))return 0;
    memcpy(o+0x10,from+0x10,ObjectSize-0x10);memset(o+0xC8,0,0x18);
    const auto flag=fn<uint64_t(__fastcall *)(Obj,unsigned)>(GA(GA_1707A0));unsigned bits=0;
    for(unsigned b=0;b<8;++b)bits|=(flag(from,b)&0xFF)?1u<<b:0u;
    o[0xBF]=static_cast<uint8_t>(bits);data->base_of[n]=static_cast<uint16_t>(base);
    return 1;
}
// 206860 for one record: what the original works out for its new traits 256..355 from effect and condition.
static void __cdecl settle(uint32_t n) {
    if(!data || !ours(n))return;
    uint8_t *o=object(n);if(!o[0xB6])return;
    const auto of=[&](unsigned id) {const auto f=fn<int(__fastcall *)(unsigned)>(id);return f(o[0xB6])!=0 || f(o[0xBA])!=0;};
    unsigned flags=o[0xBF];const unsigned when=o[0xA4];int16_t self;
    if(when==0x1E) {self=0xC;flags|=4u;}
    else {self=when?(when==0x27 || when==0x28?-1:0):of(GA(GA_55DD30))?-1:0;flags&=~4u;}
    flags=of(GA(GA_55DC30))?flags|2u:flags&~2u;flags=of(GA(GA_55DC70))?flags|8u:flags&~8u;
    o[0xBE]=5;memcpy(o+0xB4,&self,2);o[0xBF]=static_cast<uint8_t>(flags|0x10u);
}
static Obj person(unsigned number) {
    if(!number || number>=People)return nullptr;
    Obj p=number<=6000?pointer(world(),0x158+number*8u):nullptr;return valid(p) && word(p,0x10)==number?p:nullptr;
}
// The original fills its number -> officer table late in the rebuild after a load (331FE0): the editor says who has a number until then.
static uint32_t __cdecl loaded(void *(__cdecl *who)(uint32_t)) {
    if(!ready() || !world())return 0;
    static void *(__cdecl *find)(uint32_t);find=who;
    const auto person=[](unsigned g)->Obj {return find?g && g<People?static_cast<Obj>(find(g)):nullptr:extra_traits::person(g);};
    unsigned n=0;
    for(unsigned i=1;i<=500;++i) {
        Obj army=table(kArmyTable,i,500);if(!valid(army))continue;
        n+=army_from_file(reinterpret_cast<uint16_t *>(army+kArmySlot),reinterpret_cast<const uint16_t *>(army+kArmyGiver),reinterpret_cast<uint16_t *>(army+kArmyLeft),
                          [&](unsigned g) {return person(g)?&rows[g]:nullptr;},
                          [&](unsigned g) {Obj p=person(g);return p?reinterpret_cast<const uint16_t *>(p+kSlot):nullptr;});
    }
    if(n)log_event("extra_traits_loaded",n);
    return n;
}
// CALL 237BC0 -> 2209D0(archive, the army's 36 numbers) and CALL 237CED -> 3FCC80(archive, one of its 36 times left, 2), in the same function one after the other: what is
// written to a save is what extra_traits::to_file says, from copies. Reading goes through as it is.
static __declspec(thread) const uint16_t *saving;static __declspec(thread) uint16_t saved_left[ArmySlots];
static uint64_t __fastcall save_slots(Obj archive,uint16_t *numbers) {
    const auto next=reinterpret_cast<uint64_t(__fastcall *)(Obj,uint16_t *)>(next_slots);
    if(*reinterpret_cast<int *>(archive+0x20)==1) {saving=nullptr;return next(archive,numbers);}   // review1228: else the times of the troop saved last would be read into our copy
    const uint16_t *left=numbers+(kArmyLeft-kArmySlot)/2;uint16_t out[ArmySlots];
    to_file(*data,numbers,numbers+(kArmyGiver-kArmySlot)/2,left,out,saved_left,[](unsigned g) {return g<People?&rows[g]:nullptr;});saving=left;
    return next(archive,out);
}
static uint64_t __fastcall save_left(Obj archive,const uint16_t *value,uint64_t size) {
    const auto next=reinterpret_cast<uint64_t(__fastcall *)(Obj,const uint16_t *,uint64_t)>(next_left);
    const size_t i=saving?(reinterpret_cast<uintptr_t>(value)-reinterpret_cast<uintptr_t>(saving))/2:ArmySlots;
    return next(archive,i<ArmySlots?saved_left+i:value,size);
}
static const San14ExtraTraitsV1 *service() {
    static San14ExtraTraitsV1 t={sizeof(t),First,Last,People,RowCells,ObjectSize,nullptr,nullptr,nullptr,&ready,&clear,&make,&settle,&loaded};
    t.objects=objects;t.rows=reinterpret_cast<San14ExtraTraitCellV1 *>(rows);t.bases=data?data->base_of:nullptr;return &t;
}
static bool memory() {
    if(data)return true;
    const size_t many=sizeof(Row)*People,all=static_cast<size_t>(Count)*ObjectSize;
    if(!rows) {rows=static_cast<Row *>(VirtualAlloc(nullptr,many+all,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));if(!rows)return false;objects=reinterpret_cast<uint8_t *>(rows)+many;}
    const uintptr_t base=reinterpret_cast<uintptr_t>(image);
    for(uintptr_t offset=uintptr_t(3)<<24;!block && offset<uintptr_t(7)<<28;offset+=uintptr_t(1)<<16)
        block=static_cast<Obj>(VirtualAlloc(reinterpret_cast<void *>((base+offset)&~uintptr_t(0xFFFF)),kCode+sizeof(Data),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!block)return false;
    data=reinterpret_cast<Data *>(block+kCode);
    const uint64_t lo=reinterpret_cast<uint64_t>(objects);
    data->lo=lo;data->hi=lo+all;data->vbase=lo-static_cast<uint64_t>(First)*ObjectSize;data->rows=reinterpret_cast<uint64_t>(rows);
    return true;
}
bool install() {
    const San14LayoutApiV1 *api=layout_client::get();
    for(unsigned id:{GA_55DD30,GA_55DC30,GA_55DC70,GA_1707A0,GA_2209D0,GA_237520,GA_3FCC80})if(!GA(id)) {log_event("extra_traits_rejected",1,id);return false;}
    if(!api || !api->hook_span || !api->hook_bytes || !memory()) {log_event("extra_traits_rejected",2);return false;}
    static Place places[kPlaces];unsigned n=0,bad=0;
    Emit e{block,block+kCode,0};
    if(!make_places(e,reinterpret_cast<uint64_t>(image),reinterpret_cast<uint64_t>(data),[&](const Place &p) {places[n++]=p;})) {log_event("extra_traits_rejected",3,n);return false;}
    for(const Place &p:places)if(ga::mcmp_at(image,p.rva,p.before,p.len)) {if(!bad)log_event("extra_traits_bytes",p.rva,p.len);++bad;}
    if(bad) {log_event("extra_traits_rejected",4,bad);return false;}
    DWORD was=0;
    if(!VirtualProtect(block,kCode,PAGE_EXECUTE_READ,&was) || !FlushInstructionCache(GetCurrentProcess(),block,kCode))return false;
    const unsigned mark=layout_client::current_mark();unsigned in=0;
    for(const Place &p:places) {
        const int h=p.after?layout_client::bytes(Owner,p.rva,p.before,p.after,p.len,LAYOUT_ALL_OR_NONE):
            layout_client::span(Owner,p.rva,p.before,p.len,reinterpret_cast<void *>(p.relay),LAYOUT_ALL_OR_NONE);
        if(h<=0)break;
        if(!in++)first_handle=h;
    }
    const unsigned numbers=GA(GA_237520)+0x6A0,times=GA(GA_237520)+0x7CD,write_numbers=GA(GA_2209D0),write_time=GA(GA_3FCC80);next_slots=image+write_numbers;next_left=image+write_time;
    const bool save=in==kPlaces && layout_client::remember(api->hook_call(Owner,numbers,write_numbers,reinterpret_cast<void *>(&save_slots),&next_slots,LAYOUT_ALL_OR_NONE))>0 &&
        layout_client::remember(api->hook_call(Owner,times,write_time,reinterpret_cast<void *>(&save_left),&next_left,LAYOUT_ALL_OR_NONE))>0;
    if(!save) {layout_client::rollback_to(mark);log_event("extra_traits_rejected",5,in);return false;}
    InterlockedExchange(&installed,1);log_event("extra_traits_installed",in,static_cast<unsigned>(e.at-block));return true;
}
}
