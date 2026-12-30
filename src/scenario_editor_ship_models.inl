// ships1226, troops1227: the 3D models of the four new ships and of the 32 부대 모양. The world map's model manager makes a pool for each of its 97 ids once, at the
// start of the process (1C67B0 -> 1C4230), and its loader 1C4CD0 fills every place of a pool from the archives (1C4F70). Pool 9 is 누선: it gets fifty more
// places for each new ship and TroopModels for each shape, filled with our sets instead (tools/motion/duelbind.py puts them into the archives as banks of our own).
// An instance is asked for by id (1CA380 -> 1C7390, the last ready one of the pool): 61h..64h are the ships, 65h.. the shapes, and 9 never gives one of ours.
// No bank, or a set that does not load: the place holds 누선; the ship is then 누선 and the troop the original's soldiers. Included by scenario_editor_dll.cpp; the pools
// and the call of 1C7390 are hooked in native_base_create.inl, which owned them before.
// The ready list of the original is one line of all 1018, and giving a piece back walks the whole of it (1CB0D0). So what is ready is taken out of it once and kept
// here by model; what comes back lies in the original's line until one of our lists is empty.
namespace ship_models {
constexpr unsigned Models=sedit::NewShips+sedit::TroopShapes,Slots=Models+1,Most=sedit::ShipPlaces+sedit::TroopPlaces;   // slot 0 = 누선, 1 + (model - 61h)
static volatile LONG grown,missing[Models],dry[sedit::TroopShapes+1];   // grown: how many places pool 9 has; missing: the set did not load; dry: until when (ticks) no troop asks for this shape
static unsigned slot_of(unsigned model) {return model>=sedit::ShipModelFirst && model<sedit::ShipModelFirst+Models?model-sedit::ShipModelFirst+1:0u;}
static int known=-1;   // what in_archives found, asked once
static unsigned in_archives() {   // 1 = the ships, 3 = the troops too
#ifdef SEDIT_HARNESS
    return 0;
#else
    if(known>=0)return static_cast<unsigned>(known);
    known=0;wchar_t path[MAX_PATH+40];const DWORD n=GetModuleFileNameW(nullptr,path,MAX_PATH);wchar_t *cut=n && n<MAX_PATH?wcsrchr(path,L'\\'):nullptr;if(!cut)return 0;
    std::string d;const auto open=[&](const wchar_t *file) {wcscpy_s(cut+1,40,file);d.clear();return read_file(path,d);};
    const auto bank=[&](uint32_t ktid,unsigned record) {return sedit::rdb_bank_of(reinterpret_cast<const uint8_t *>(d.data()),d.size(),ktid,record);};
    const bool sets=open(L"0002\\KIDSSystemResource.rdb") && bank(sedit::ShipSetsKtid,sedit::ShipSetsRecord)==sedit::ShipBank;
    unsigned ships=0,troops=0;
    if(open(L"0002\\CharacterEditor.rdb")) {
        for(unsigned k=0;k<sedit::NewShips;++k)ships+=bank(sedit::ship_g1m()[k],0)==sedit::ShipBank;
        for(unsigned k=1;k<=sedit::TroopShapes;++k)troops+=bank(sedit::troop_row(k).g1m,0)==sedit::TroopBank;
    }
    if(sets && ships==sedit::NewShips)known=troops==sedit::TroopShapes?3:1;
    editor_log("scenario_editor_ship_archives",(sets?1u:0u)|(ships<<8)|(troops<<16),static_cast<unsigned>(known));
    return static_cast<unsigned>(known);
#endif
}
static bool model_ready(unsigned model) {
    const unsigned slot=slot_of(model);const LONG places=InterlockedCompareExchange(&grown,0,0);
    return slot && places>=static_cast<LONG>(slot>sedit::NewShips?Most:sedit::ShipPlaces) && !InterlockedCompareExchange(&missing[slot-1],0,0);
}
[[maybe_unused]] static bool ready(unsigned ship) {return sedit::new_ship(ship) && model_ready(sedit::ship_model(ship));}
[[maybe_unused]] static bool shape_ready(unsigned shape) {return sedit::troop_shape(shape) && model_ready(sedit::troop_model(shape));}
[[maybe_unused]] static bool shape_dry(unsigned shape) {   // all of them were out a moment ago
    const LONG until=sedit::troop_shape(shape)?InterlockedCompareExchange(&dry[shape],0,0):0;return until && static_cast<LONG>(static_cast<DWORD>(until)-GetTickCount())>0;
}
static const char *const ModelOwner="scenario_editor_ship_models";
using LoadFn=int(__fastcall *)(Obj,Obj,unsigned,unsigned,unsigned,unsigned,Obj);
using TakeFn=Obj(__fastcall *)(Obj,unsigned,int);
static LoadFn next_load;static int handle;static SRWLOCK lock=SRWLOCK_INIT;static volatile LONG loaded[Models],filled,taken;static DWORD first_at;
static Obj waiting[Slots][sedit::ShipModels];static unsigned waits[Slots];static uint8_t waits_here[Most];   // under the lock
static unsigned memory_mb() {   // what the process has committed: the cost of the pieces
    PROCESS_MEMORY_COUNTERS_EX m{};m.cb=sizeof(m);
    return K32GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&m),sizeof(m))?static_cast<unsigned>(m.PrivateUsage>>20):0;
}
static unsigned set_of(unsigned slot) {return slot>sedit::NewShips?sedit::troop_row(slot-sedit::NewShips).set:sedit::ship_sets()[slot-1];}
static int note_filled(int r,unsigned piece) {   // one more of our places holds a model
    const LONG n=r?InterlockedIncrement(&filled):0;if(n==1) {first_at=GetTickCount();editor_log("scenario_editor_models_begin",piece,memory_mb());}
    if(n && n==InterlockedCompareExchange(&grown,0,0)-static_cast<LONG>(sedit::ShipModels))editor_log("scenario_editor_models_filled",static_cast<unsigned>(n)|((GetTickCount()-first_at)<<12),memory_mb());
    return r;
}
static int __fastcall hook_load(Obj place,Obj context,unsigned set,unsigned piece,unsigned id,unsigned kind,Obj heap) {   // 1C4CD0's call of 1C4F70; 0 = again in the next frame
    const unsigned slot=id==sedit::OriginalShipModel && InterlockedCompareExchange(&grown,0,0)?slot_of(sedit::piece_model(piece)):0u;
    if(!slot)return next_load(place,context,set,piece,id,kind,heap);
    const unsigned k=slot-1,all=slot>sedit::NewShips?sedit::TroopModels:sedit::ShipModels;
    if(!InterlockedCompareExchange(&missing[k],0,0)) {
        if(const int r=next_load(place,context,set_of(slot),piece,id,kind,heap)) {
            const LONG n=InterlockedIncrement(&loaded[k]);
            if(n==1)editor_log("scenario_editor_ship_loaded",k,piece);else if(n==static_cast<LONG>(all))editor_log("scenario_editor_ship_filled",k,piece);
            return note_filled(r,piece);
        }
    }
    const int r=next_load(place,context,set,piece,id,kind,heap);   // 누선 does not load either: nothing is ready yet, both again later
    if(r && !InterlockedExchange(&missing[k],1))editor_log("scenario_editor_ship_missing",k,piece);
    return note_filled(r,piece);
}
static unsigned more_places(unsigned id,bool troops) {   // the places to ask for; the troops' only as a whole
    if(id!=sedit::OriginalShipModel || handle<=0)return 0;
    const unsigned have=in_archives();return troops?have==3?Most-sedit::ShipModels:0u:have?sedit::ShipPlaces-sedit::ShipModels:0u;
}
static void grew(unsigned more) {
    AcquireSRWLockExclusive(&lock);memset(waits,0,sizeof(waits));memset(waits_here,0,sizeof(waits_here));ReleaseSRWLockExclusive(&lock);
    InterlockedExchange(&filled,0);InterlockedExchange(&grown,static_cast<LONG>(more+sedit::ShipModels));editor_log("scenario_editor_ship_places",more+sedit::ShipModels,0);
}
static Obj pop(TakeFn next,Obj manager,unsigned slot,int any) {   // under the lock
    if(!waits[slot])for(unsigned n=0;n<Most;++n) {
        Obj o=next(manager,sedit::OriginalShipModel,any);if(!o)break;
        const unsigned piece=dword(o,0xC);if(piece>=Most || waits_here[piece])continue;
        const unsigned s=slot_of(sedit::piece_model(piece));if(waits[s]>=sedit::ShipModels)continue;
        waits_here[piece]=1;waiting[s][waits[s]++]=o;
    }
    if(!waits[slot])return nullptr;
    Obj o=waiting[slot][--waits[slot]];waits_here[dword(o,0xC)]=0;return o;
}
static Obj take(TakeFn next,Obj manager,unsigned id,int any) {   // one ready instance for id
    const unsigned slot=slot_of(id);if((!slot && id!=sedit::OriginalShipModel) || !InterlockedCompareExchange(&grown,0,0))return slot?slot>sedit::NewShips?nullptr:next(manager,sedit::OriginalShipModel,any):next(manager,id,any);
    if(!dword(manager,0x14) && !any)return nullptr;   // as 1C7390: the loader has not filled them all
    const unsigned shape=sedit::model_shape(id);const bool there=!slot || model_ready(id);
    AcquireSRWLockExclusive(&lock);
    Obj got=there?pop(next,manager,slot,any):nullptr;
    if(!got && slot && !shape)got=pop(next,manager,0,any);   // a ship whose fifty are out: 누선
    ReleaseSRWLockExclusive(&lock);
    if(!got && shape) {const DWORD until=GetTickCount()+10000u;InterlockedExchange(&dry[shape],static_cast<LONG>(until?until:1u));}   // the troop goes back to the original's soldiers (scenario_editor_troop_hooks.inl)
    if(slot) {const LONG times=InterlockedIncrement(&taken);if(times<=12 || (!got && times<=200))editor_log(got?"scenario_editor_ship_taken":"scenario_editor_ship_none_left",slot-1,got?dword(got,0xC):0u);}
    return got;
}
static void install() {   // before the pools are made
    if(!layout || !GA(GA_1C4E9D) || !GA(GA_1C4F70) || !in_archives())return;
    next_load=fn<LoadFn>(GA_1C4F70);
    handle=layout->hook_call(ModelOwner,GA(GA_1C4E9D),GA(GA_1C4F70),reinterpret_cast<void *>(&hook_load),reinterpret_cast<void **>(&next_load),LAYOUT_ALL_OR_NONE);
    editor_log("scenario_editor_ship_models",handle>0?1u:0u,0);
}
}
