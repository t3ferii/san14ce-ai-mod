// [scenario_editor] extra_tactics (user 2026-12-27 「원작 개성, 전법 리스트를 1000개 이상 확장」): tactics 256..1255 beside the original's 200. The table of the original stays as
// it is and no byte of the game holds a number of ours: extra_tactics.h has the rule and the relays, tools/extra_tactic_sites.py finds the places (extra_tactic_places.h).
// They go in together or not at all, and apart from the traits': a refused one here leaves the traits alone.
// Memory as in native_extra_traits.inl: the relays and what they read near the image, records and cells beside it, none of it ever freed.
// Who writes: the scenario editor through the service tactics.extra, on the game thread, and two places of the original (an officer learns, an army is made).
#include "extra_tactic_places.h"
namespace extra_tactics {
static const char *const Owner="extra_tactics";
constexpr unsigned kCode=0x8000,kTable=0x774D0,kCodes=0x70;
static_assert(sizeof(San14ExtraTacticCellV1)==sizeof(Cell),"the service hands the rows out");
static Obj block;                    // relays, Data behind them
static Data *data;
static uint8_t *objects;
static Row *rows;static ArmyRow *armies;
static volatile LONG installed;      // every place of ours is in
static int first_handle;
static void *next_number[many(call_places)];
static int __cdecl ready() {
    if(!mod_features.extra_tactics || !InterlockedCompareExchange(&installed,0,0))return 0;
    const San14LayoutApiV1 *api=layout_client::get();if(!api || !api->hook_state)return 0;
    const int s=api->hook_state(first_handle);return s==LAYOUT_STATE_INSTALLED || s==LAYOUT_STATE_CHAINED;
}
static uint8_t *object(unsigned n) {return objects+static_cast<size_t>(n-First)*ObjectSize;}
static bool heads() {                // the class and what its constructor leaves, as the original's records have them
    Obj like=world()?pointer(world(),kTable+8u):nullptr;if(!like || !pointer(like,0))return false;
    for(unsigned n=First;n<=Last;++n)memcpy(object(n),like,NumberAt);
    return true;
}
static void __cdecl clear() {
    if(!data)return;
    memset(rows,0,sizeof(Row)*People);memset(armies,0,sizeof(ArmyRow)*Armies);memset(objects,0,static_cast<size_t>(Count)*ObjectSize);
    memset(data->base_of,0,sizeof data->base_of);memset(data->base_at,0,sizeof data->base_at);heads();
}
// The original's records have their numbers twice: plain (+44h, +62h..+69h) and encoded in a vector (+70h) with the tactic's number as the key. Every reader takes the plain
// ones where there is no vector (22DEE0, 22BD60, 16E4C0..), so ours have none.
static int __cdecl make(uint32_t n,uint32_t base) {
    if(!data || !ours(n) || base>Original || !heads())return 0;
    uint8_t *o=object(n);memset(o+NumberAt,0,ObjectSize-NumberAt);set_base(*data,n,0);
    if(!base)return 1;
    Obj from=pointer(world(),kTable+base*8u);if(!valid(from))return 0;
    memcpy(o+NumberAt,from+NumberAt,ObjectSize-NumberAt);memset(o+kCodes,0,0x18);set_base(*data,n,base);
    return 1;
}
static uint32_t __fastcall next_of(Obj officer,uint32_t from) {
    const unsigned g=officer?word(officer,NumberAt):People;
    return g<People?next_held(rows[g],reinterpret_cast<const uint8_t *>(officer)+SlotAt,from):0u;
}
// CALL 22FB30(tactic) where the answer is compared with a number of the original's or picks its picture, CALL 22BD60(officer, slot) where it goes into a byte: ours answers
// with the one it was made after.
static uint32_t of_original(uint32_t n) {return ours(n)?data->base_of[n]:n;}
template<unsigned I> static uint32_t __fastcall base_number(Obj tactic,uint32_t slot) {   // 22FB30 has one argument and does not look at the second
    return of_original(reinterpret_cast<uint32_t(__fastcall *)(Obj,uint32_t)>(next_number[I])(tactic,slot));
}
template<size_t... I> static bool hook_calls(const San14LayoutApiV1 *api,std::index_sequence<I...>) {
    static void *const to[]={reinterpret_cast<void *>(&base_number<I>)...};
    for(unsigned i=0;i<many(call_places);++i) {
        const unsigned site=GA(call_places[i].id)+call_places[i].at,target=GA(call_places[i].target);next_number[i]=image+target;
        if(!GA(call_places[i].id) || layout_client::remember(api->hook_call(Owner,site,target,to[i],&next_number[i],LAYOUT_ALL_OR_NONE))<=0) {log_event("extra_tactics_call",site,i);return false;}
    }
    return true;
}
static const San14ExtraTacticsV1 *service() {
    static San14ExtraTacticsV1 t={sizeof(t),First,Last,People,RowCells,Armies,ArmyCells,ObjectSize,nullptr,nullptr,nullptr,nullptr,&ready,&clear,&make};
    t.objects=objects;t.rows=reinterpret_cast<San14ExtraTacticCellV1 *>(rows);t.army_rows=reinterpret_cast<San14ExtraTacticCellV1 *>(armies);t.bases=data?data->base_of:nullptr;return &t;
}
static bool memory() {
    if(data)return true;
    const size_t many_rows=sizeof(Row)*People,many_armies=(sizeof(ArmyRow)*Armies+63)&~size_t(63),all=static_cast<size_t>(Count)*ObjectSize;
    if(!rows) {
        rows=static_cast<Row *>(VirtualAlloc(nullptr,many_rows+many_armies+all,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));if(!rows)return false;
        armies=reinterpret_cast<ArmyRow *>(reinterpret_cast<uint8_t *>(rows)+many_rows);objects=reinterpret_cast<uint8_t *>(armies)+many_armies;
    }
    const uintptr_t base=reinterpret_cast<uintptr_t>(image);
    for(uintptr_t offset=uintptr_t(3)<<24;!block && offset<uintptr_t(7)<<28;offset+=uintptr_t(1)<<16)
        block=static_cast<Obj>(VirtualAlloc(reinterpret_cast<void *>((base+offset)&~uintptr_t(0xFFFF)),kCode+sizeof(Data),MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!block)return false;
    data=reinterpret_cast<Data *>(block+kCode);
    const uint64_t lo=reinterpret_cast<uint64_t>(objects);
    data->lo=lo;data->hi=lo+all;data->vbase=lo-static_cast<uint64_t>(First)*ObjectSize;data->rows=reinterpret_cast<uint64_t>(rows);data->armies=reinterpret_cast<uint64_t>(armies);
    data->table=reinterpret_cast<uint64_t>(data->base_at);data->next=reinterpret_cast<uint64_t>(&next_of);
    return true;
}
bool install() {
    const San14LayoutApiV1 *api=layout_client::get();
    if(!GA(GA_22FB30) || !GA(GA_22BD60) || !api || !api->hook_span || !api->hook_bytes || !api->hook_call || !memory()) {log_event("extra_tactics_rejected",2);return false;}
    static Place places[kPlaces];unsigned n=0,bad=0;
    Emit e{block,block+kCode,0};
    if(!extra_tactics::make_places(e,reinterpret_cast<uint64_t>(image),reinterpret_cast<uint64_t>(data),[&](const Place &p) {places[n++]=p;})) {log_event("extra_tactics_rejected",3,n);return false;}
    for(const Place &p:places)if(ga::mcmp_at(image,p.rva,p.before,p.len)) {if(!bad)log_event("extra_tactics_bytes",p.rva,p.len);++bad;}
    if(bad) {log_event("extra_tactics_rejected",4,bad);return false;}
    DWORD was=0;
    if(!VirtualProtect(block,kCode,PAGE_EXECUTE_READ,&was) || !FlushInstructionCache(GetCurrentProcess(),block,kCode))return false;
    const unsigned mark=layout_client::current_mark();unsigned in=0;
    for(const Place &p:places) {
        const int h=p.after?layout_client::bytes(Owner,p.rva,p.before,p.after,p.len,LAYOUT_ALL_OR_NONE):
            layout_client::span(Owner,p.rva,p.before,p.len,reinterpret_cast<void *>(p.relay),LAYOUT_ALL_OR_NONE);
        if(h<=0)break;
        if(!in++)first_handle=h;
    }
    if(in!=kPlaces || !hook_calls(api,std::make_index_sequence<many(call_places)>())) {layout_client::rollback_to(mark);log_event("extra_tactics_rejected",5,in);return false;}
    InterlockedExchange(&installed,1);log_event("extra_tactics_installed",in,static_cast<unsigned>(e.at-block));return true;
}
}
