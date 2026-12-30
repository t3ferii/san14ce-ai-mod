// 새 관문 만들기 (BaseCreate), first test 2026-12-18, docs/BASE_EXT_CREATE.md 3·4·6절. Included by native_base_ext.inl inside namespace
// base_ext_hooks. What only writes the log is under NO_RUNTIME_LOG. The objects live in a block of our own (one per process, never given back: a late reader of a pointer
// still reads a whole object); the original's constructor makes each once, and 228850 (the original's own field and list reset) makes it a
// dead base when the world is cleared. Never the destructor: the map's base labels (1A91A0) ask the old pointer once more after the clear, and
// the crash of 2026-12-18 (33178C) was that question to a zeroed object.
//   32E3B0 entry   number -> object: ext numbers from data table `base`, everything else the original code
//   333587         building -> base link: the chosen base for an ext building (the original falls back to gate 0)
//   2AEC32         61x61 distance table: a pair with an ext number takes the original "no table" path search
//   333B40 entry   the world is cleared (new game, load, title, end): the ext objects go after the original ran
//   22F4A0+7       troop -> number: the troop whose officer place is a new base's number is not used (native_base_wide.inl)
// baseid-42: new cities (127 down) in a second block, made by the game's city constructor. The edits name them (basefound), so their objects are there
// from the start of a new game / load / edit; basestand puts them on the map, +0x69 takes them out of use.
//   3329AA call    331FE0 -> 3332D0: the lists were just filled with the original bases; ours join them before cells and links are made
static const char *const BaseCreateOwner="scenario_editor_base_create",*const BaseModelOwner="scenario_editor_base_model";
enum More : unsigned {BaseOfNumber,BuildingLink,DistancePair,WorldClear,TroopNumber,MoreCount};
struct MoreRow {unsigned id,at,len;unsigned char bytes[9];};
static const MoreRow more_rows[MoreCount]={
    {GA_32E3B0,0,6,{0x44,0x8B,0xCA,0x4C,0x8B,0xD1}},                            // mov r9d,edx; mov r10,rcx
    {GA_333450,0x137,5,{0x45,0x85,0xE4,0x74,0x22}},                             // test r12d,r12d; je +22
    {GA_2AEC00,0x32,7,{0x0F,0xB7,0x42,0x4E,0x83,0xC0,0xC2}},                    // movzx eax,[rdx+4E]; add eax,-3E
    {GA_333B40,0,6,{0x40,0x57,0x41,0x56,0x41,0x57}},                            // push rdi; push r14; push r15
    {GA_22F4A0,7,7,{0x48,0x2B,0x88,0x38,0xE8,0x07,0}}};                         // sub rcx,[rax+7E838]
static const unsigned kMoreAt=SiteCount*kStub,kMoreStub=200;
static_assert(kMoreAt+MoreCount*kMoreStub<=4096,"the new relays fit the same page");
static int more_handles[MoreCount],register_handle,models_handle,model_handles[2];
using WorldStep=int(__fastcall *)(Obj,int);using WorldClearFn=void(__fastcall *)(Obj);
static WorldStep next_register;static WorldClearFn original_clear;
static Obj gate_block;                       // 194 gate objects, gate of base n at (n-62)*0xC0
struct Made {unsigned n;sedit::Op op;};
static std::vector<Made> made;
static bool state_due;static unsigned registered_n;
static Obj city_block;                       // city objects, city of base n at (n-62)*0x168
static bool city_made[256];                  // the edits of this game name the number as a new city (in use or not)
static Obj city_object(unsigned n) {return city_block+(n-base_ext::kFirstExt)*base_ext::kCityStride;}
static uint8_t *made_city(unsigned n) {return n>=sedit::FirstNewBase && n<=sedit::LastCity && city_made[n]?city_object(n):nullptr;}
static bool city_stands(const sedit::World &w,unsigned n) {
    uint8_t *c=made_city(n),*b=c?sedit::building_slot(w,n):nullptr;
    return b && !sedit::field<uint8_t>(c,sedit::BaseDead) && sedit::field<uint8_t>(b,sedit::off::BuildingType)==1;
}
static Obj gate_object(unsigned n) {return gate_block+(n-base_ext::kFirstExt)*base_ext::kGateStride;}
static void __fastcall clear_world(Obj world);
static Obj more_entry(unsigned i) {return relay+kMoreAt+i*kMoreStub+base_ext_site::kTagBytes;}
static void emit_more(unsigned which) {
    const MoreRow &r=more_rows[which];const Obj stub=relay+kMoreAt+which*kMoreStub,site=image+GA(r.id)+r.at;
    memcpy(stub,base_ext_site::kTag,base_ext_site::kTagBytes);
    Code c{stub+base_ext_site::kTagBytes};
    std::vector<Obj> out;                                          // rel32 fields that go to the second exit
    auto branch=[&](unsigned char cc) {c.put({0x0F,cc});out.push_back(c.at);c.u32(0);};
    auto second=[&] {for(Obj f:out) {const int rel=static_cast<int>(c.at-(f+4));memcpy(f,&rel,4);}};
    auto covered=[&] {for(unsigned i=0;i<r.len;++i)c.put({r.bytes[i]});};
    const unsigned char jz=0x84,jb=0x82,ja=0x87;
    switch(which) {
    case BaseOfNumber:
        c.put({0x48,0x83,0x3D});c.rip(&data->live,1);c.put({0});branch(jz);        // cmp qword [live],0
        c.put({0x81,0xFA});c.u32(base_ext::kLastExt);branch(ja);c.put({0x83,0xFA,base_ext::kFirstExt});branch(jb);
        c.put({0x8B,0xC2,0x4C,0x8D,0x0D});c.rip(data->base,0);                     // mov eax,edx; lea r9,[base]
        c.put({0x49,0x8B,0x04,0xC1,0x48,0x85,0xC0});branch(jz);c.put({0xC3});      // mov rax,[r9+rax*8]; test rax,rax; jz; ret
        second();covered();c.jump(site+r.len);break;
    case BuildingLink:                                                             // rax rcx free here, r14 = the base, r15 = the building
        c.put({0x48,0x83,0x3D});c.rip(&data->live,1);c.put({0});branch(jz);
        c.put({0x48,0xA1});c.u64(image+GA(GA_2780F60));c.put({0x49,0x8B,0xCF,0x48,0x2B,0x88});c.u32(sedit::off::BuildingTable);   // rcx = r15 - building 0
        c.put({0x48,0xC1,0xE9,0x05,0x81,0xF9});c.u32(base_ext::kLastExt);branch(ja);c.put({0x83,0xF9,base_ext::kFirstExt});branch(jb);
        c.put({0x48,0x8D,0x05});c.rip(data->base,0);c.put({0x48,0x8B,0x04,0xC8,0x48,0x85,0xC0});branch(jz);c.put({0x4C,0x8B,0xF0});
        second();c.put({0x45,0x85,0xE4,0x75,0x0E});c.jump(site+0x27);c.jump(site+r.len);break;   // test r12d; jnz over the first 14-byte jump
    case DistancePair:                                                             // ecx = from * 61, rdx = to
        c.put({0x0F,0xB7,0x42,0x4E,0x83,0xF8,base_ext::kGateLast});branch(ja);c.put({0x81,0xF9});c.u32(base_ext::kGateLast*61);branch(ja);
        // baseid-38: a city number that stands somewhere else now (far_base) is not in the table either. eax is free, the flags too.
        c.put({0x80,0x3D});c.rip(&data->far_any,1);c.put({0,0x74,0});              // cmp byte [far_any],0; jz over
        {const Obj over=c.at;
        c.put({0x51,0x52,0x8B,0xC1,0x33,0xD2,0xB9});c.u32(61);c.put({0xF7,0xF1,0x48,0x8D,0x0D});c.rip(data->far_base,0);   // push rcx; push rdx; eax = ecx / 61; rcx = far_base
        c.put({0x8A,0x04,0x01,0x48,0x8B,0x14,0x24,0x0F,0xB7,0x52,0x4E,0x0A,0x04,0x11,0x5A,0x59,0x84,0xC0});branch(0x85);   // al = far[from] | far[to]; pop rdx; pop rcx; jnz
        c.put({0x0F,0xB7,0x42,0x4E});over[-1]=static_cast<unsigned char>(c.at-over);}
        c.put({0x83,0xC0,0xC2});c.jump(site+r.len);
        second();c.put({0xFF,0x05});c.rip(&data->searched,0);c.jump(site+0x15);break;
    case TroopNumber:                                                              // the rest of the function: sar rcx,9; mov eax,ecx; ret
        covered();c.put({0x48,0xC1,0xF9,0x09,0x8B,0xC1,0xFF,0xC9,0x83,0xF9,0x41,0x77,0x11,0x52,0x48,0x8D,0x15});c.rip(data->troop+62,0);   // dec ecx; cmp ecx,41h; ja ret; push rdx; lea rdx,[troop+62]
        c.put({0x80,0x3C,0x0A,0x01,0x5A,0x72,0x02,0x33,0xC0,0xC3});break;                  // cmp byte [rdx+rcx],1; pop rdx; jb ret; xor eax,eax; ret
    default:                                                                        // WorldClear: entry -> clear_world; the second exit = the original
        c.jump(reinterpret_cast<const void *>(&clear_world));original_clear=reinterpret_cast<WorldClearFn>(c.at);covered();c.jump(site+r.len);break;
    }
}
// The bytes at every place and where its second exit lands.
static bool more_expected(unsigned &bad) {
    static const struct {unsigned id,at;unsigned char bytes[3];} lands[2]={{GA_333450,0x15E,{0x4D,0x85,0xF6}},{GA_2AEC00,0x47,{0x48,0x8D,0x05}}};
    for(bad=0;bad<MoreCount;++bad)if(!GA(more_rows[bad].id) || memcmp(image+GA(more_rows[bad].id)+more_rows[bad].at,more_rows[bad].bytes,more_rows[bad].len))return false;
    for(const auto &l:lands) {if(memcmp(image+GA(l.id)+l.at,l.bytes,3))return false;++bad;}
    for(unsigned id:{GA_3212B0,GA_321180,GA_3332D0,GA_3329AA,GA_222BB0,GA_228850,GA_222420,GA_228580,GA_321040,GA_22A320,GA_506ED0,GA_331710}) {if(!GA(id))return false;++bad;}
    return true;
}
static bool in_place(int h) {if(h<=0)return false;const int s=layout->hook_state(h);return s==LAYOUT_STATE_INSTALLED || s==LAYOUT_STATE_CHAINED;}
static unsigned more_installed() {
    unsigned bits=0;for(unsigned i=0;i<MoreCount;++i)if(in_place(more_handles[i]))bits|=1u<<i;
    return in_place(register_handle) && in_place(models_handle)?bits|1u<<MoreCount:bits;
}
static bool ready() {return data && installed()==(1u<<SiteCount)-1 && more_installed()==(2u<<MoreCount)-1;}
// ---- the game's lists: after the original bases, before 3332D0 / 332DB0 (cells) / 333450 (building links)
// baseid-38: a base the edits took out of use. The rebuild skips it in the city / gate / building lists by the alive test, but 321180 takes every
// base of the two tables into the list +0x78, which many functions walk without asking again: it goes out of that list here.
// baseid-46: a tribe the edits ended raids no more. The original asks only for its favour and its submission, never whether it is there (2AAC40, the
// raids by themselves 25E7D0; 1FC530, the plot that calls one), so armies of 46..50 would still come: both answers are the bandits' (33h) then, as
// the original gives them for an officer with 친오·친선·친강·친월·친만.
using RaidForce=unsigned(__fastcall *)(Obj);using RaidTrait=int(__fastcall *)(Obj,int,int);
constexpr unsigned kBandits=0x33,kTribeTrait=0x53;   // trait effects 53h..57h = the five tribes in order
static RaidForce next_raid_force;static RaidTrait next_raid_trait;static int raid_handles[2];
static volatile unsigned tribes_ended;
static bool tribe_ended(unsigned force) {return sedit::tribe_force_number(force) && (tribes_ended>>(force-sedit::FirstTribeForce)&1u) && !sedit::force_alive(game_world(),force);}
static unsigned __fastcall hook_raid_force(Obj area) {
    const unsigned f=next_raid_force(area);if(!tribe_ended(f) && !tribes::settled(f))return f;   // map1224-16: a tribe set down elsewhere raids no city of its old 주
    editor_log("scenario_editor_tribe_raid",f);return kBandits;   // the tribe whose raid became the bandits'
}
static int __fastcall hook_raid_trait(Obj city,int trait,int others) {
    return trait>=static_cast<int>(kTribeTrait) && (tribe_ended(static_cast<unsigned>(trait)-kTribeTrait+sedit::FirstTribeForce) || tribes::settled(static_cast<unsigned>(trait)-kTribeTrait+sedit::FirstTribeForce))?1:next_raid_trait(city,trait,others);
}
// baseid-131: the opening camera goes only to cities it can show (base_create_model.h).
using OpeningFn=void(__fastcall *)(Obj,Obj,Obj,Obj);static OpeningFn next_opening;static int opening_handle;static uint8_t city_heir[sedit::LastCity+1];
static void __fastcall hook_opening(Obj state,Obj home,Obj scene,Obj more) {
    const sedit::World w=game_world();const sedit::OpeningPair p=sedit::opening_pair(w,home,scene,city_heir);
    const auto number=[](Obj c) {return c?static_cast<unsigned>(*reinterpret_cast<const uint16_t *>(c+0x4E)):0u;};
    editor_log("scenario_editor_opening",number(home)|(number(scene)<<16),number(p.home)|(number(p.scene)<<16));
    next_opening(state,p.home?p.home:home,p.scene,more);
}
static void mark_resettled(const std::vector<sedit::Op> &ops) {
    tribes_ended=sedit::ended_tribes(ops);sedit::opening_heirs(ops,city_heir);
    if(!data)return;
    unsigned any=0;for(unsigned b=1;b<=sedit::MaxBase;++b) {const bool is=sedit::city_resettled(ops,b);data->far_base[b]=is;any+=is;}
    data->far_any=any!=0;
}
static void voids_out(const sedit::World &w) {
    const std::vector<sedit::Op> &ops=edit::current.ops;
    mark_resettled(ops);
    if(!sedit::has_voids(ops) || !GA(GA_21A350))return;
    unsigned n=0,stand=0;
    for(unsigned b=1;b<=sedit::MaxBase;++b) {
        Obj o=sedit::base_slot(w,b);if(!o)continue;
        if(!sedit::field<uint8_t>(o,sedit::BaseDead)) {stand+=sedit::city_resettled(ops,b);continue;}
        fn<void(__fastcall *)(Obj,Obj *)>(GA_21A350)(w.root+0x78,&o);++n;
    }
    editor_log("scenario_editor_base_void_lists",n,stand);
}
static int __fastcall hook_register(Obj world,int new_game) {
    voids_out(game_world());
    if(data->live) {
        registered_n=0;
        for(const Made &m:made) {
            Obj g=gate_object(m.n);
            const int in_gates=reinterpret_cast<int(__fastcall *)(Obj,Obj)>(image+GA(GA_3212B0))(world,g),in_bases=reinterpret_cast<int(__fastcall *)(Obj,Obj)>(image+GA(GA_321180))(world,g);
            editor_log("scenario_editor_base_listed",m.n|(static_cast<unsigned>(in_gates!=0)<<8)|(static_cast<unsigned>(in_bases!=0)<<9)|(static_cast<unsigned>(new_game!=0)<<10),GetCurrentThreadId());
            registered_n+=in_gates!=0 && in_bases!=0;
        }
        for(unsigned n=sedit::FirstNewBase;n<=sedit::LastCity;++n)if(city_stands(game_world(),n)) {
            Obj c=city_object(n);
            const int in_cities=reinterpret_cast<int(__fastcall *)(Obj,Obj)>(image+GA(GA_321040))(world,c),in_bases=reinterpret_cast<int(__fastcall *)(Obj,Obj)>(image+GA(GA_321180))(world,c);
            editor_log("scenario_editor_city_listed",n|(static_cast<unsigned>(in_cities!=0)<<8)|(static_cast<unsigned>(in_bases!=0)<<9)|(static_cast<unsigned>(new_game!=0)<<10),GetCurrentThreadId());
            registered_n+=in_cities!=0 && in_bases!=0;
        }
    }
    return next_register(world,new_game);
}
#include "native_base_wide.inl"
// report1222-2: a new gate or city was wanted and this run cannot make one (it stays so until the game is started again). The release build has no
// log, so the reason goes to the fail notes: which hooks are in, whether the wide places were taken, whether the world is the longer one.
static void note_not_ready() {
    fail_note::add("editor.gates","off hooks=%X more=%X listed=%u grown=%u world=%u",data?installed():0u,more_installed(),wide_listed?1u:0u,wide_world?1u:0u,
                   wide_world && wide_world==pointer(image,GA(GA_2780F60))?1u:0u);
}
// ---- baseid-42: the 3D shape of a new city (1A235A0: 0..2 three kinds of town, 3 and 4 the tribes'). It takes its home city's while that shape has
// models left: each pool got kMoreCities more (hook_model_pool).
constexpr unsigned kMoreCities=22,kShapes=3;
static_assert(kMoreCities*kShapes>=sedit::LastCity-sedit::FirstNewBase+1,"a model for every new city");
static signed char city_shape[256];
static void give_shape(unsigned n,unsigned home) {
    unsigned used[kShapes]={};for(unsigned i=sedit::FirstNewBase;i<=sedit::LastCity;++i)if(city_made[i] && i!=n && city_shape[i]>=0)++used[city_shape[i]];
    const int *original=reinterpret_cast<const int *>(image+GA(GA_1A235A0));
    int want=home<sedit::FirstGate?original[home]:home<256 && city_made[home]?city_shape[home]:0;
    if(want<0 || want>=static_cast<int>(kShapes))want=0;
    for(unsigned k=0;k<kShapes && used[want]>=kMoreCities;++k)want=(want+1)%kShapes;
    city_shape[n]=static_cast<signed char>(want);
}
// baseid-10: the same answer for our other DLLs (base_roster.h), offered by the editor as base.roster.
static unsigned char roster_kind[256];static uint32_t roster_last=base_ext::kFirstExt-1;
// What stands now -> the game's code, the tables and the answers of the hooks. 0, or why the new numbers are not in (wide_set).
static unsigned refresh(const sedit::World &w) {
    static Standing s;s=Standing{};
    for(const Made &m:made)if(m.n-sedit::FirstNewBase<kNewGates)s.gate[m.n-sedit::FirstNewBase]=gate_object(m.n);
    s.gates=static_cast<unsigned>(made.size());
    for(unsigned n=sedit::FirstNewBase;n<=sedit::LastCity;++n)if(city_stands(w,n)) {s.city[n]=city_object(n);++s.cities;}
    const bool any=s.gates || s.cities;
    if(!any && !data->live && !group_in[Bases] && !wide_hold)return 0;
    const int *original=reinterpret_cast<const int *>(image+GA(GA_1A235A0));
    for(unsigned n=0;n<128;++n)data->style[n]=n<sedit::FirstGate?original[n]:s.city[n]?city_shape[n]:-1;
    if(!any) {data->live=0;MemoryBarrier();}
    const unsigned why=wide_set(s);
    for(unsigned n=sedit::FirstNewBase;n<=sedit::LastCity;++n) {
        const Obj g=n<sedit::FirstNewBase+s.gates?s.gate[n-sedit::FirstNewBase]:nullptr,c=s.city[n];
        table.kind[n]=why?base_ext::None:c?base_ext::City:g?base_ext::Gate:base_ext::None;
        data->base[n]=why?0:reinterpret_cast<uint64_t>(c?c:g);
    }
    for(unsigned n=0;n<sedit::FirstNewBase;++n)table.kind[n]=base_ext::Table::original(n);
    table.on=any && !why;
    unsigned top=base_ext::kFirstExt-1;for(unsigned n=0;n<256;++n) {const auto k=table.of(n);roster_kind[n]=k==base_ext::City?5:k==base_ext::Gate?6:0;if(roster_kind[n] && n>top)top=n;}
    roster_last=top;   // the AI mod asks here (base.roster)
    ext_gate_first=s.gates && !why?reinterpret_cast<uintptr_t>(gate_block):0;ext_city_first=s.cities && !why?reinterpret_cast<uintptr_t>(city_block):0;
    MemoryBarrier();data->live=any && !why?1:0;   // last: from here the hooks answer for the new numbers
    return why;
}
// One city object: like the gates' (ready_gate). In use or not is +0x69; it is not in use until basestand, but a new game's structural ops want it.
static Obj ready_city(const sedit::World &w,unsigned n,unsigned home) {
    if(n<sedit::FirstNewBase || n>sedit::LastCity || !GA(GA_222420) || !GA(GA_1A235A0))return nullptr;
    if(!city_block)city_block=static_cast<Obj>(VirtualAlloc(nullptr,base_ext::kExtCount*base_ext::kCityStride,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!city_block)return nullptr;
    Obj c=city_object(n);
    if(!pointer(c,0))reinterpret_cast<Obj(__fastcall *)(Obj)>(image+GA(GA_222420))(c);
    sedit::extra_city=&made_city;
    if(!city_made[n]) {city_shape[n]=-1;city_made[n]=true;sedit::field<uint8_t>(c,sedit::BaseDead)=1;}
    if(city_shape[n]<0)give_shape(n,home);
    sedit::new_city_common(c,n,sedit::base_slot(w,home));
    return c;
}
// The edit session: the number is a new city's from now on (out of use until basestand); later the numbers the list no longer founds are free again.
static bool new_city(const sedit::World &w,unsigned n,unsigned home) {return ready() && wide_ready() && ready_city(w,n,home);}
static unsigned cities_now(const sedit::World &w,const std::vector<sedit::Op> &ops) {
    if(!data)return 0;
    const unsigned why=refresh(w);
    for(unsigned n=sedit::FirstNewBase;n<=sedit::LastCity;++n)if(city_made[n] && !city_stands(w,n) && !sedit::city_founded(ops,n)) {city_made[n]=false;city_shape[n]=-1;}
    return why;
}
// ---- baseid-48 (user 2026-12-18 「튕겼어..」, 1BF831 on the first frames of the far map, after 「이민족 성 모두 지우기」): a node of the area effect map
// (0x30 bytes, just handed out) had been written to zero by somebody who still used the memory's last owner. The game's heap (3FDDB0) always cuts
// from its largest free piece, and a freed neighbour joins that piece, so what an edit lets go is handed out again at once. While an edit session's
// world stands, blocks let go are kept back: those of an edit until the world ends, all others for a while (kWaiting bytes), and one that
// changed while nobody owned it is written to the log with its class and who let it go. The free is the heap class' slot +58h; a block's
// size stands negative at -18h (939BE0 / 939F90). Everything under the heap's own lock (+68h), as 3F9170 does.
namespace kept_blocks {
using FreeFn=void(__fastcall *)(Obj,Obj);
struct Block {Obj at;std::vector<uint8_t> was;void *from[6];bool edit;};
constexpr size_t kWaiting=4u<<20,kEdits=16u<<20,kLargest=0x4000;
static FreeFn next_free;static int handle;static Obj heap;
static bool on;static std::deque<Block> &waiting=*new std::deque<Block>,&edits=*new std::deque<Block>;static size_t waiting_bytes,edit_bytes,next_look;static unsigned late;
static thread_local int depth;   // inside an edit's own calls
static void edit_begin() {++depth;}
static void edit_end() {--depth;}
static size_t size_of(Obj p) {const int64_t n=-*reinterpret_cast<int64_t *>(p-0x18);return n>0 && n<=static_cast<int64_t>(kLargest)?static_cast<size_t>(n):0;}
static unsigned in_image(uint64_t v) {const uint64_t b=reinterpret_cast<uint64_t>(image);return v>=b && v-b<0x8000000?static_cast<unsigned>(v-b):0u;}
static void look([[maybe_unused]] Block &b) {
#ifndef NO_RUNTIME_LOG
    if(!memcmp(b.at,b.was.data(),b.was.size()))return;
    size_t i=0;while(b.at[i]==b.was[i])++i;
    i&=~size_t(7);uint64_t was=0,now=0,head=0;memcpy(&was,&b.was[i],std::min<size_t>(8,b.was.size()-i));memcpy(&now,b.at+i,std::min<size_t>(8,b.was.size()-i));
    if(b.was.size()>=8)memcpy(&head,b.was.data(),8);
    if(++late<=40) {
        editor_log("scenario_editor_late_write",static_cast<unsigned>(b.was.size())|(static_cast<unsigned>(i)<<16),in_image(head)|(b.edit?0x80000000u:0u));   // size | place << 16, class table
        editor_log("scenario_editor_late_value",static_cast<unsigned>(was),static_cast<unsigned>(now));
        for(unsigned k=0;k<6;k+=2)editor_log("scenario_editor_late_from",in_image(reinterpret_cast<uint64_t>(b.from[k])),in_image(reinterpret_cast<uint64_t>(b.from[k+1])));
    }
    memcpy(b.was.data(),b.at,b.was.size());
#endif
}
#ifndef NO_RUNTIME_LOG
struct Past {Obj at;size_t size;unsigned cls;void *from[6];bool edit;};
static std::deque<Past> &past=*new std::deque<Past>;   // the last blocks that really went back to the heap
#endif
static void let_go(std::deque<Block> &q,size_t &bytes) {
    Block b=std::move(q.front());q.pop_front();bytes-=b.was.size();look(b);
#ifndef NO_RUNTIME_LOG
    Past o;o.at=b.at;o.size=b.was.size();uint64_t head=0;if(o.size>=8)memcpy(&head,b.was.data(),8);o.cls=in_image(head);memcpy(o.from,b.from,sizeof(o.from));o.edit=b.edit;
    past.push_back(o);if(past.size()>20000)past.pop_front();
#endif
    next_free(heap,b.at);
}
static void __fastcall hook_free(Obj h,Obj p) {
    if(!on || h!=heap || !p) {next_free(h,p);return;}
    const size_t n=size_of(p);if(!n) {next_free(h,p);return;}
    const auto lock=reinterpret_cast<LPCRITICAL_SECTION>(h+0x68);EnterCriticalSection(lock);
    if(!on)next_free(h,p);
    else {
        Block b;b.at=p;b.was.assign(p,p+n);b.edit=depth>0;memset(b.from,0,sizeof(b.from));
#ifndef NO_RUNTIME_LOG
        CaptureStackBackTrace(1,6,b.from,nullptr);
#endif
        auto &q=b.edit?edits:waiting;size_t &bytes=b.edit?edit_bytes:waiting_bytes;bytes+=n;q.push_back(std::move(b));
        while(waiting_bytes>kWaiting)let_go(waiting,waiting_bytes);
        while(edit_bytes>kEdits)let_go(edits,edit_bytes);
    }
    LeaveCriticalSection(lock);
}
static void sweep() {   // once a frame of the editor: every block of the edits, a part of the others
#ifndef NO_RUNTIME_LOG
    if(!on)return;
    const auto lock=reinterpret_cast<LPCRITICAL_SECTION>(heap+0x68);EnterCriticalSection(lock);
    for(Block &b:edits)look(b);
    for(unsigned k=0;k<2000 && !waiting.empty();++k) {if(next_look>=waiting.size())next_look=0;look(waiting[next_look++]);if(next_look>=waiting.size())break;}
    LeaveCriticalSection(lock);
#endif
}
static void hold(bool want) {
    if(want==on)return;
    if(want) {
        if(!handle) {
            handle=-1;if(!GA(GA_3FDDB0) || !layout->hook_vtable) {editor_log("scenario_editor_kept_blocks",0,0xFFu);return;}
            heap=reinterpret_cast<Obj(__fastcall *)()>(image+GA(GA_3FDDB0))();
            const unsigned slots=heap?in_image(reinterpret_cast<uint64_t>(pointer(heap,0))):0u,old=slots?in_image(reinterpret_cast<uint64_t>(pointer(image,slots+0x58))):0u;
            if(old)next_free=reinterpret_cast<FreeFn>(image+old);
            if(old && *reinterpret_cast<uint64_t *>(heap+0x18)==0x20)handle=layout->hook_vtable("scenario_editor_kept_blocks",slots+0x58,old,reinterpret_cast<void *>(&hook_free),reinterpret_cast<void **>(&next_free),0);   // an owner of its own: a refusal here must not take the new-base hooks with it
        }
        const int state=handle>0?layout->hook_state(handle):-1;
        if((state!=LAYOUT_STATE_INSTALLED && state!=LAYOUT_STATE_CHAINED) || !next_free) {editor_log("scenario_editor_kept_blocks",0,static_cast<unsigned>(state));return;}
        late=0;on=true;editor_log("scenario_editor_kept_blocks",1,GetCurrentThreadId());return;
    }
    const auto lock=reinterpret_cast<LPCRITICAL_SECTION>(heap+0x68);EnterCriticalSection(lock);
    const unsigned held=static_cast<unsigned>(edits.size());on=false;
    while(!edits.empty())let_go(edits,edit_bytes);while(!waiting.empty())let_go(waiting,waiting_bytes);
    LeaveCriticalSection(lock);
    editor_log("scenario_editor_kept_blocks",2|(held<<8),late);   // the edits' blocks, writes found
}
}
// baseid-50 (the second 1BF831, again while asking for area 12): the area / army effect trees (object 2146268, +8 and +18h, node 30h bytes) are walked
// before and after the original's own update. A child of 0 (the original writes its head there) becomes the head again; a tree broken in any other way is
// left behind and begins empty. Both are told, with the node, what it holds and who had its memory before.
namespace effect_list {
using UpdateFn=void(__fastcall *)(Obj);
constexpr size_t kMost=4096;
static UpdateFn next_update;static int handle;static unsigned told;static DWORD last_thread;static unsigned threads;static bool seen;
static Obj heap_low,heap_high;
static uint32_t &part(Obj p,unsigned off) {return *reinterpret_cast<uint32_t *>(p+off);}
static bool inside(Obj p) {return p>=heap_low && p+0x30<=heap_high && !(reinterpret_cast<uintptr_t>(p)&7);}
static void tell(unsigned when,[[maybe_unused]] Obj node,unsigned count) {
    if(++told>12)return;
    editor_log("scenario_editor_effect_broken",when|(count<<8),GetCurrentThreadId());
#ifndef NO_RUNTIME_LOG
    if(!inside(node))return;
    for(unsigned k=0;k<0x30;k+=8)editor_log("scenario_editor_effect_node",part(node,k),part(node,k+4));
    EnterCriticalSection(reinterpret_cast<LPCRITICAL_SECTION>(kept_blocks::heap+0x68));
    unsigned left=3;
    for(auto i=kept_blocks::past.rbegin();i!=kept_blocks::past.rend() && left;++i)if(node>=i->at-0x20 && node<i->at+i->size) {
        --left;editor_log("scenario_editor_effect_owner",i->cls|(i->edit?0x80000000u:0u),static_cast<unsigned>(i->size)|(static_cast<unsigned>(node-i->at+0x20)<<16));   // class, size | (node's place in it + 20h) << 16
        for(unsigned k=0;k<6;k+=2)editor_log("scenario_editor_effect_from",kept_blocks::in_image(reinterpret_cast<uint64_t>(i->from[k])),kept_blocks::in_image(reinterpret_cast<uint64_t>(i->from[k+1])));
    }
    LeaveCriticalSection(reinterpret_cast<LPCRITICAL_SECTION>(kept_blocks::heap+0x68));
#endif
}
// when: 1 before / 2 after the update, +4 the army tree, +8 begun again
static void look(Obj tree,unsigned when) {
    Obj head=pointer(tree,0);if(!inside(head) || !head[0x19])return;
    static std::vector<Obj> &open=*new std::vector<Obj>;open.clear();
    unsigned count=0;bool lost=false;Obj bad=nullptr;
    const auto child=[&](Obj n,unsigned off) {
        Obj c=pointer(n,off);
        if(!c) {tell(when,n,count);*reinterpret_cast<Obj *>(n+off)=head;return;}
        if(c==head)return;
        if(!inside(c) || c[0x19] || pointer(c,8)!=n) {lost=true;bad=n;return;}
        open.push_back(c);
    };
    Obj root=pointer(head,8);
    if(root!=head) {if(!inside(root) || root[0x19] || pointer(root,8)!=head) {lost=true;bad=head;} else open.push_back(root);}
    while(!lost && !open.empty()) {
        Obj n=open.back();open.pop_back();if(++count>kMost) {lost=true;bad=n;break;}
        child(n,0);if(!lost)child(n,0x10);
    }
    if(!lost)return;
    tell(when|8,bad,count);
    for(unsigned off:{0u,8u,0x10u})*reinterpret_cast<Obj *>(head+off)=head;
    *reinterpret_cast<uint64_t *>(tree+8)=0;
}
static void __fastcall hook_update(Obj o) {
    const DWORD t=GetCurrentThreadId();
    if(t!=last_thread && threads<4) {++threads;last_thread=t;editor_log("scenario_editor_effect_thread",t,static_cast<unsigned>(part(o,0x10)));}
    look(o+8,1);look(o+0x18,5);
    next_update(o);
    look(o+8,2);look(o+0x18,6);
    if(!seen && part(o,0x10)) {seen=true;editor_log("scenario_editor_effect_list",part(o,0x10),t);}
}
[[maybe_unused]] static void install() {
    if(handle || !GA(GA_13A09C8) || !GA(GA_1BE3D0) || !GA(GA_3FDDB0))return;
    kept_blocks::heap=reinterpret_cast<Obj(__fastcall *)()>(image+GA(GA_3FDDB0))();
    if(!kept_blocks::heap)return;
    heap_low=pointer(kept_blocks::heap,0x28);heap_high=pointer(kept_blocks::heap,0x30);if(!heap_low || heap_high<=heap_low)return;
    next_update=reinterpret_cast<UpdateFn>(image+GA(GA_1BE3D0));
    handle=layout->hook_vtable("scenario_editor_effect_list",GA(GA_13A09C8)+0x18,GA(GA_1BE3D0),reinterpret_cast<void *>(&hook_update),reinterpret_cast<void **>(&next_update),LAYOUT_CHAIN_OK);
    editor_log("scenario_editor_effect_guard",static_cast<unsigned>(handle>0?layout->hook_state(handle):-1),0);
}
}
// ---- baseid-53 (user 2026-12-18 「우리가 새성 만든거 중규모인거 확인은 했는데 혹시 플레이어일때 이런일이 발생할 수 있는지 체크해주고 발생한다면 자동으로
// 업글되게해줘」): the size of a city (+B8h, 1..4). On the first of a month 2E2310 asks 27B4B0 about every city and 2A2A90 makes it grow. 27B4B0 always
// says no for a city of the player (235270): those grow through the 138 events of the event file, three for each of the cities 1..46. A new city has
// none, and neither have the tribes' (47..51), so in the player's hands they never grew. For these the same test is made here; the growth itself, its
// popularity and its message stay the original's. Cities 47..51 only in an edited game.
namespace growth {
static bool edited;
using AskFn=int(__fastcall *)(Obj);
static AskFn next_ask;static int handle;
static bool ours(unsigned n) {return (n>=sedit::FirstNewBase && n<=sedit::LastCity) || (edited && n>=47 && n<sedit::FirstGate);}
static bool enough(Obj city,unsigned size) {   // 27B4B0 from 27B512 on
    Obj area=reinterpret_cast<Obj(__fastcall *)(Obj)>(image+GA(GA_22B880))(city);
    if(!reinterpret_cast<int(__fastcall *)(Obj)>(image+GA(GA_331780))(area) || area[0x54]<90)return false;
    int sum=0;for(unsigned f:{GA(GA_22FD40),GA(GA_22E1A0),GA(GA_232BD0)})sum+=reinterpret_cast<int(__fastcall *)(Obj)>(image+f)(area);
    return sum>=*reinterpret_cast<const int *>(image+GA(GA_1A4CBF8)+(size-1)*12);
}
static int __fastcall hook_ask(Obj city) {
    const int said=next_ask(city);if(said || !city)return said;
    const unsigned n=sedit::field<uint16_t>(city,sedit::BaseNumber),size=city[0xB8];
    if(!ours(n) || size<1 || size>3 || !reinterpret_cast<int(__fastcall *)(Obj)>(image+GA(GA_235270))(city) || !enough(city,size))return said;
    editor_log("scenario_editor_city_grows",n,size+1);
    return 1;
}
static void install() {
    for(unsigned id:{GA_2E236A,GA_27B4B0,GA_22B880,GA_331780,GA_22FD40,GA_22E1A0,GA_232BD0,GA_1A4CBF8,GA_235270})if(!GA(id))return;
    handle=layout->hook_call("scenario_editor_city_growth",GA(GA_2E236A),GA(GA_27B4B0),reinterpret_cast<void *>(&hook_ask),reinterpret_cast<void **>(&next_ask),0);
    editor_log("scenario_editor_city_growth_hook",static_cast<unsigned>(handle),0);
}
}
// baseid-51, the cause of 1BF831: at the farthest map step (15910, 8E7310, 8E7C60) the original hangs the label of city 47 on a place, label +290h. It looks
// the label up once (1A0030: controller +A8h) and keeps the pointer. City 47 is a tribe's: its label goes with 「이민족 성 지우기」 and every later step wrote
// into the freed block. The label is looked up each time now; without one the three writes go to a block of ours (two of them do not ask for 0).
namespace far_label {
using GetFn=Obj(__fastcall *)(Obj);
static GetFn next_get[3];static int handles[3];static unsigned missing;
alignas(16) static uint8_t nobody[0x2A0];
template<unsigned K> static Obj __fastcall hook_get(Obj controller) {
    *reinterpret_cast<Obj *>(controller+0xA8)=nullptr;   // the original's own "not looked up yet"
    const Obj label=next_get[K](controller);
    if(label)return label;
    if(!missing++)editor_log("scenario_editor_far_label",K,GetCurrentThreadId());
    return nobody;
}
static void install() {
    if(!GA(GA_1A0030))return;
    const struct {unsigned at;void *fn;} calls[3]={{GA(GA_15910)?GA(GA_15910)+0x1BDu:0u,reinterpret_cast<void *>(&hook_get<0>)},{GA(GA_8E7310)?GA(GA_8E7310)+0xBAu:0u,reinterpret_cast<void *>(&hook_get<1>)},{GA(GA_8E7C60)?GA(GA_8E7C60)+0xB59u:0u,reinterpret_cast<void *>(&hook_get<2>)}};
    unsigned ok=0;
    for(unsigned k=0;k<3;++k)if(calls[k].at) {
        next_get[k]=reinterpret_cast<GetFn>(image+GA(GA_1A0030));
        handles[k]=layout->hook_call("scenario_editor_far_label",calls[k].at,GA(GA_1A0030),calls[k].fn,reinterpret_cast<void **>(&next_get[k]),LAYOUT_ALL_OR_NONE);
        if(handles[k]>0)ok|=1u<<k;
    }
    editor_log("scenario_editor_far_label_hooks",ok,0);
}
}
// The edit session begins (the new game it starts, before any screen of it) / its world is cleared.
static void hold_tables(const sedit::World &w,bool on) {
    if(!data || wide_hold==on || (on && (!ready() || !wide_ready())))return;
    wide_hold=on;const unsigned why=refresh(w);
    editor_log("scenario_editor_city_tables",(wide_hold?1u:0u)|(group_in[Cities]?2u:0u)|(why<<8),GetCurrentThreadId());
}
// The game's end deletes the 3D manager first, and the original asks for it before each of its own cities (333B40): without it only the pointer goes.
static void city_model_off(unsigned n) {
    Obj c=made_city(n);if(!c || !pointer(c,0x158))return;
    if(GA(GA_21462A8) && pointer(image,GA(GA_21462A8)))reinterpret_cast<void(__fastcall *)(Obj)>(image+GA(GA_22A320))(c);
    else *reinterpret_cast<Obj *>(c+0x158)=nullptr;
}
// The gates leave the game; the new cities stay as they are.
static void drop_gates(const sedit::World &w) {
    if(made.empty())return;
    const std::vector<Made> old=made;made.clear();refresh(w);
    for(const Made &m:old) {
        Obj g=gate_object(m.n);const bool model=pointer(g,0xB8)!=nullptr;
        reinterpret_cast<void(__fastcall *)(Obj)>(image+GA(GA_228850))(g);
        editor_log("scenario_editor_base_cleared",m.n|(model?1u<<8:0u),GetCurrentThreadId());
    }
}
// The world is cleared. 333B40 walks the city table itself for the models, so the new cities' go first (the gates' are in the list it walks).
static void __fastcall clear_world(Obj world) {
    growth::edited=false;
    if(data)for(unsigned n=sedit::FirstNewBase;n<=sedit::LastCity;++n)city_model_off(n);
    original_clear(world);
    kept_blocks::hold(false);
    if(!data)return;
    const sedit::World w=game_world();
    std::vector<unsigned> cities;for(unsigned n=sedit::FirstNewBase;n<=sedit::LastCity;++n)if(city_made[n]) {cities.push_back(n);sedit::field<uint8_t>(city_object(n),sedit::BaseDead)=1;}
    drop_gates(w);if(!cities.empty())refresh(w);
    hold_tables(w,false);
    for(unsigned n:cities) {reinterpret_cast<void(__fastcall *)(Obj)>(image+GA(GA_228580))(city_object(n));city_made[n]=false;city_shape[n]=-1;}
    if(!cities.empty())editor_log("scenario_editor_city_cleared",static_cast<unsigned>(cities.size()),GetCurrentThreadId());
    state_due=false;
}
// 331710: the 3D manager goes (506ED0); it lets every model go the same way.
using ModelsOffFn=void(__fastcall *)();static ModelsOffFn next_models_off;
static void __fastcall hook_models_off() {
    if(data)for(unsigned n=sedit::FirstNewBase;n<=sedit::LastCity;++n)city_model_off(n);
    next_models_off();
}
[[maybe_unused]] static unsigned new_gates() {return data && data->live?static_cast<unsigned>(data->wide):0u;}
// One gate object: the block is made at the first gate of the process, each object by the original's constructor once (later games and edits
// reuse the one 228850 reset).
static Obj ready_gate(unsigned n) {
    if(!gate_block)gate_block=static_cast<Obj>(VirtualAlloc(nullptr,base_ext::kExtCount*base_ext::kGateStride,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE));
    if(!gate_block)return nullptr;
    Obj g=gate_object(n);
    if(!pointer(g,0))reinterpret_cast<Obj(__fastcall *)(Obj)>(image+GA(GA_222BB0))(g);
    return g;
}
static void count_gate(const sedit::Op &o,Obj g) {
    const unsigned n=sedit::new_base(o);made.push_back({n,o});
    data->base[n]=reinterpret_cast<uint64_t>(g);   // the edits see it now, the game from refresh() on
}
// The gate belongs to its home city's owner and corps (edits may move the area to another city, or the city to another force).
// te1222: with gatefree 1 it is nobody's; fresh = it was just made, so it is as empty as a base nobody holds.
static void gate_owner(const sedit::World &w,const Made &m,const std::vector<sedit::Op> &ops,bool fresh=false) {
    const unsigned home=sedit::area_city(w,m.op.c);
    if(!sedit::city_number(home))return;
    uint8_t *city=sedit::base_at(w,home),*from=sedit::building_at(w,home),*b=sedit::building_slot(w,m.n);Obj g=gate_object(m.n);
    if(!city || !from || !b)return;
    g[sedit::BaseAdjacent]=static_cast<uint8_t>(home);g[sedit::off::BaseCorps]=city[sedit::off::BaseCorps];b[sedit::off::BuildingOwner]=from[sedit::off::BuildingOwner];
    if(sedit::gate_free(ops,m.n)) {g[sedit::off::BaseCorps]=0;b[sedit::off::BuildingOwner]=0;sedit::field<uint16_t>(g,sedit::off::BaseGovernor)=0;if(fresh)sedit::empty_base_values(g);}
}
static void gates_follow(const sedit::World &w) {unsigned n=0;if(data)for(const Made &m:made) {gate_owner(w,m,edit::current.ops);n+=sedit::settle_gate_people(w,m.n);}if(n)sedit::settle_world(w);}
static uint8_t *made_gate(unsigned n) {return data && n>=sedit::FirstNewBase && n<=sedit::LastNewBase && !sedit::new_city(n)?reinterpret_cast<uint8_t *>(data->base[n]):nullptr;}
// What the edits give a gate on top of its first values: the area's name until it has one of its own, then its numbers (병사, 내구 ...).
static void gate_edits(const sedit::World &w,const Made &m,const std::vector<sedit::Op> &ops,bool values) {
    for(const sedit::Op &o:ops)if(o.kind==sedit::OpKind::PlaceName && o.a==m.op.c)sedit::apply_place_name(w,sedit::Op{o.kind,sedit::PlaceBase|m.n,o.b,o.c});
    if(values)for(const sedit::Op &o:ops)if(o.kind==sedit::OpKind::BaseFieldSet && o.a==m.n)sedit::apply_base_field(w,o);
}
// te1222: a gate that stands is given to nobody or back to its city: owner, people and numbers as the new game makes them from the edits (make_one, finish).
static bool gate_values(const sedit::World &w,unsigned n,const std::vector<sedit::Op> &ops) {
    for(const Made &m:made)if(m.n==n) {
        Obj g=gate_object(n);
        sedit::empty_base_values(g);sedit::field<uint32_t>(g,sedit::off::BaseTroops)=sedit::NewGateTroops;sedit::field<uint8_t>(g,sedit::off::BaseMorale)=sedit::NewGateMorale;
        gate_owner(w,m,ops,true);
        for(const sedit::Op &o:ops)if(o.kind==sedit::OpKind::BaseFieldSet && o.a==n)sedit::apply_base_field(w,o);
        if(sedit::settle_gate_people(w,n))sedit::settle_world(w);
        return true;
    }
    return false;
}
// ---- baseid-31 (user 2026-12-18 「실시간으로 보여야 직관적이다라는게 내 의견이야」): the gates of the running edit session, taken down and put up again around an
// edit that changes which there are. The steps of the original's rebuild 331FE0 for one gate, and their reverse: the lists of bases 321180
// (world +0x78), gates 3212B0 (+0x98) and buildings 3214C0 (+0xD8), the building's number on its cells (333450), model and label. The gate's
// own list of wall cells (+0x78, 332DB0) is made at the next new game; nothing asks for it while the date stands still. UI thread.
static void gate_stamps(const sedit::World &w,unsigned n,unsigned area,bool on) {
    uint8_t *a=sedit::area_at(w,area);if(!a)return;
    const unsigned c=sedit::field<uint16_t>(a,sedit::off::AreaCenter),walls=sedit::ring_walls(w,area,c);
    auto put=[&](unsigned h){if(uint8_t *x=sedit::hex_at(w,h))sedit::field<uint16_t>(x,sedit::off::HexFacility)=static_cast<uint16_t>(on?n:0u);};
    put(c);for(unsigned k=0;k<6;++k)if(walls>>k&1u)put(sedit::hex_step(c,k));
}
// baseid-35: the officers' place is the gate's number, and the numbers may be others after the edit: while the gates are down each stays with his gate's area.
struct GatePerson {uint16_t *at;unsigned area;};
static std::vector<GatePerson> gate_persons;
#ifdef SEDIT_HARNESS
static void (*harness_gates_down)(const sedit::World &);static unsigned (*harness_gates_stand)(const sedit::World &,const std::vector<sedit::Op> &);   // the game's lists and maker are not there
#endif
static void people_down(const sedit::World &w) {
    gate_persons.clear();
    sedit::each_person(w,[&](unsigned,uint8_t *p) {
        for(const unsigned at:{sedit::off::PersonHome,sedit::off::PersonLocation}) {
            uint16_t &v=sedit::field<uint16_t>(p,at);
            for(const Made &m:made)if(m.n==v) {gate_persons.push_back({&v,m.op.c});break;}
        }
    });
}
[[maybe_unused]] static void people_known() {gate_persons.clear();}   // 되돌리기 wrote where the officers were, by the numbers its list has
static void people_up(const sedit::World &w) {   // an area without a gate now: its home city
    for(const GatePerson &g:gate_persons) {
        unsigned to=0;for(const Made &m:made)if(m.op.c==g.area)to=m.n;
        *g.at=static_cast<uint16_t>(to?to:sedit::area_city(w,g.area));
    }
    gate_persons.clear();
}
static void gates_down(const sedit::World &w) {
#ifdef SEDIT_HARNESS
    if(harness_gates_down) {people_down(w);harness_gates_down(w);return;}
#endif
    if(!data || made.empty() || !GA(GA_21A350))return;
    people_down(w);
    const unsigned n=static_cast<unsigned>(made.size());
    for(const Made &m:made) {
        Obj g=gate_object(m.n),b=sedit::building_slot(w,m.n);
        if(models::ready() && GA(GA_22A360))fn<void(__fastcall *)(Obj)>(GA_22A360)(g);
        models::label_call(8,0x150,g);
        for(const unsigned at:{0x78u,0x98u,0xD8u}) {Obj key=at==0xD8u?b:g;fn<void(__fastcall *)(Obj,Obj *)>(GA_21A350)(w.root+at,&key);}
        b[sedit::off::BuildingType]=0;
    }
    for(unsigned h=0;h<sedit::HexCount;++h)if(uint8_t *x=sedit::hex_at(w,h)) {uint16_t &f=sedit::field<uint16_t>(x,sedit::off::HexFacility);if(f>=sedit::FirstNewBase && f<sedit::FirstNewBase+n)f=0;}
    drop_gates(w);
}
static void gate_first(const sedit::World &w,const Made &m,const std::vector<sedit::Op> &ops) {   // a gate just made: owner, values and names of the edits
    gate_owner(w,m,ops,true);gate_edits(w,m,ops,true);
    for(const sedit::Op &p:ops)if(p.kind==sedit::OpKind::PlaceName && p.a==(sedit::PlaceBase|m.n))sedit::apply_place_name(w,p);
}
static unsigned gates_stand(const sedit::World &w,const std::vector<sedit::Op> &ops) {   // 0 all stand, else why one does not (BaseCreateWhy, wide_on + 16)
#ifdef SEDIT_HARNESS
    if(harness_gates_stand)return harness_gates_stand(w,ops);
#endif
    if(!made.empty())return sedit::BaseCreateTaken;
    std::vector<sedit::Op> list;for(const sedit::Op &o:ops)if(o.kind==sedit::OpKind::BaseCreate)list.push_back(o);
    if(list.empty())return 0;
    if(!ready() || !wide_ready() || !GA(GA_3214C0)) {note_not_ready();return sedit::BaseCreateNoHooks;}
    std::sort(list.begin(),list.end(),[](const sedit::Op &x,const sedit::Op &y){return sedit::new_base(x)<sedit::new_base(y);});
    const ULONGLONG from=now_ms();
    sedit::extra_base=&made_gate;
    unsigned why=0;for(const sedit::Op &o:list) {
        uint8_t *a=sedit::area_at(w,o.c);const unsigned n=sedit::new_base(o);
        if(n!=sedit::FirstNewBase+made.size()) {why=sedit::BaseCreateGap;break;}
        const sedit::Op now=sedit::base_create_op(n,0,a?sedit::field<uint16_t>(a,sedit::off::AreaCenter):sedit::HexCount,sedit::gate_angle(w,o.c),o.c);   // where the edits have brought it
        why=sedit::base_create_check(w,now,true);if(why)break;
        Obj g=ready_gate(n);if(!g) {why=sedit::BaseCreateNoHooks;break;}
        sedit::base_create(w,now,g,true);
        count_gate(o,g);
        gate_first(w,made.back(),ops);
    }
    const unsigned n=static_cast<unsigned>(made.size());
    if(!n)return why;
    if(const unsigned wide=refresh(w)) {
        for(const Made &m:made) {sedit::building_slot(w,m.n)[sedit::off::BuildingType]=0;reinterpret_cast<void(__fastcall *)(Obj)>(image+GA(GA_228850))(gate_object(m.n));}
        made.clear();refresh(w);   // the cities stood before: back to them
        editor_log("scenario_editor_base_up",n|(wide<<8),0);
        return 16+wide;
    }
    unsigned listed=0;
    for(const Made &m:made) {
        Obj g=gate_object(m.n),b=sedit::building_slot(w,m.n);
        gate_stamps(w,m.n,m.op.c,true);
        const auto list_in=[&](unsigned rva,Obj o){return (fn<unsigned long long(__fastcall *)(Obj,Obj)>(rva)(w.root,o)&0xFFu)!=0;};
        listed+=list_in(GA_3212B0,g) && list_in(GA_321180,g) && list_in(GA_3214C0,b);
    }
    for(const Made &m:made) {models::place(w,m.op.c);models::labels(w,m.op.c);}
    // gates that stand | why the next does not << 8 | in all three lists << 16, ms
    editor_log("scenario_editor_base_up",n|(why<<8)|(listed<<16),static_cast<unsigned>(now_ms()-from));
    return why;
}
static unsigned gates_up(const sedit::World &w,const std::vector<sedit::Op> &ops) {const unsigned why=gates_stand(w,ops);if(!gate_persons.empty())people_up(w);if(!made.empty())sedit::settle_world(w);return why;}   // the seats of the gates made again
// ---- new game / load, after the original read its data: begin(), then the map ops in their order (each BaseCreate comes to make_one through
// sedit::base_maker, so it finds the ground, the cells and the centre the ops before it left), then finish().
static const sedit::EditSet *making;static bool making_new;
static bool make_one(const sedit::World &w,const sedit::Op &o) {
        const sedit::EditSet &set=*making;const bool new_game=making_new;
        const unsigned n=sedit::new_base(o);
        unsigned moved_to=sedit::HexCount;
        for(const sedit::Op &m:set.ops)if(m.kind==sedit::OpKind::AreaMove && m.a==o.c)moved_to=m.b;   // baseid-17: a moved new gate
        unsigned why=ready() && wide_ready()?sedit::base_create_check(w,o,new_game,moved_to,&set.ops):static_cast<unsigned>(sedit::BaseCreateNoHooks);
        for(const Made &m:made)if(m.n==n && !why)why=sedit::BaseCreateTaken;
        Obj g=why?nullptr:ready_gate(n);if(!why && !g)why=sedit::BaseCreateNoHooks;
        unsigned words=0;
        if(!why) {
            uint8_t *a=sedit::area_at(w,o.c);fixdefs_note(a,a+sedit::AreaDirection,2,o.c);
            sedit::base_create(w,o,g,new_game);
            if(!new_game)words=sedit::base_state_apply(set.ops,n,g);
            count_gate(o,g);
        }
        editor_log("scenario_editor_base_create",n|(why<<8)|(new_game?1u<<16:0u)|(words<<20),why==sedit::BaseCreateNoHooks?installed()|(more_installed()<<16)|(wide_ready()?1u<<31:0u):GetCurrentThreadId());
        return !why;
}
static void begin(const sedit::World &w,const sedit::EditSet &set,bool new_game) {
    growth::edited=true;making=&set;making_new=new_game;sedit::base_maker=&make_one;sedit::extra_base=&made_gate;
    // baseid-42: the new cities of the edits, in their order (a city may be founded under another new one)
    unsigned n=0,words=0,refused=0;
    for(const sedit::Op &o:set.ops)if(sedit::is_new_city_op(o)) {
        Obj b=sedit::building_slot(w,o.a);
        if(!ready() || !wide_ready() || !b || (new_game && !city_made[o.a] && sedit::field<uint8_t>(b,sedit::off::BuildingType))) {++refused;continue;}
        if(!ready_city(w,o.a,o.b)) {++refused;continue;}
        Obj c=city_object(o.a);++n;
        if(new_game)sedit::field<uint8_t>(c,sedit::BaseDead)=0;   // the structural ops run before basestand and find it in use, as an original number's city
        else {sedit::field<uint8_t>(c,sedit::BaseDead)=sedit::field<uint8_t>(b,sedit::off::BuildingType)!=1;const unsigned dead=sedit::field<uint8_t>(c,sedit::BaseDead);
            words+=sedit::base_state_apply(set.ops,o.a,c,true);sedit::field<uint8_t>(c,sedit::BaseDead)=static_cast<uint8_t>(dead);}
    }
    if(n || refused)editor_log("scenario_editor_city_create",n|(refused<<8)|(new_game?1u<<16:0u),words);
}
static void finish(const sedit::World &w) {
    const bool new_game=making_new;const sedit::EditSet *set=making;
    sedit::base_maker=nullptr;making=nullptr;
    if(set && (!ready() || !wide_ready()))for(const sedit::Op &o:set->ops)if(o.kind==sedit::OpKind::BaseCreate || sedit::is_new_city_op(o)) {note_not_ready();break;}
    // a new city whose basestand was refused has no building: it goes out of use again
    unsigned cities=0;for(unsigned c=sedit::FirstNewBase;c<=sedit::LastCity;++c)if(city_made[c]) {if(city_stands(w,c))++cities;else sedit::field<uint8_t>(city_object(c),sedit::BaseDead)=1;}
    if(made.empty() && !cities)return;
    std::sort(made.begin(),made.end(),[](const Made &a,const Made &b){return a.n<b.n;});
    unsigned n=0;while(n<made.size() && made[n].n==sedit::FirstNewBase+n)++n;
    if(n<made.size()) {   // a gate before these was refused: the original checks one range from 62 on, so the gates behind the gap are not made
        for(size_t i=n;i<made.size();++i) {
            const Made &m=made[i];
            if(new_game)if(Obj b=sedit::building_slot(w,m.n))b[sedit::off::BuildingType]=0;
            data->base[m.n]=0;reinterpret_cast<void(__fastcall *)(Obj)>(image+GA(GA_228850))(gate_object(m.n));
            editor_log("scenario_editor_base_create",m.n|(static_cast<unsigned>(sedit::BaseCreateGap)<<8)|(new_game?1u<<16:0u),n);
        }
        made.resize(n);
        if(!n && !cities)return;
    }
    for(const Made &m:made) {
        if(new_game && set)gate_owner(w,m,set->ops,true);   // the ops after it may have moved the area to another city
        // its area's new name, until a name of its own is written (fixdefs, later); the numbers the edits gave it (a save has them already)
        if(set)gate_edits(w,m,set->ops,new_game);
    }
    const ULONGLONG from=now_ms();const unsigned wide=refresh(w);
    editor_log("scenario_editor_base_wide_on",n|(cities<<8)|(wide<<16),static_cast<unsigned>(now_ms()-from));   // new gates, new cities, why not; ms
    if(new_game && set)if(const unsigned in=sedit::people_to_gates(w,set->ops)) {sedit::settle_world(w);editor_log("scenario_editor_base_people",in,0);}
    state_due=true;
}
// The marker of a save: the edit list without old values, then the gates as they are now.
static void keep_state(sedit::EditSet &mark) {
    mark.ops.erase(std::remove_if(mark.ops.begin(),mark.ops.end(),[](const sedit::Op &o){return o.kind==sedit::OpKind::BaseState;}),mark.ops.end());
    if(!data)return;
    for(const Made &m:made)sedit::base_state_ops(m.n,gate_object(m.n),mark.ops);
    for(unsigned n=sedit::FirstNewBase;n<=sedit::LastCity;++n)if(city_made[n] && sedit::city_founded(mark.ops,n))sedit::base_state_ops(n,city_object(n),mark.ops,true);
}
#ifndef NO_RUNTIME_LOG
// At the first player screen after a new game / load: what the original rebuild made of the new gates.
// What the game's own functions say of a new city, one bit each: officer place n is a city (233600), a city's place is n (2437C0), its name by number
// (343D20), troop n-61 is passed over (22F4A0), its object is in the city table, its number by object, an area of it is alive.
static unsigned city_asks(const sedit::World &w,unsigned n) {
    static uint8_t officer[0x200];unsigned kind=0,id=0,bits=0;Obj c=city_object(n);
    if(!GA(GA_233600) || !GA(GA_2437C0) || !GA(GA_343D20) || !GA(GA_22F4A0))return 0;
    sedit::field<uint16_t>(officer,0xE4)=static_cast<uint16_t>(n);reinterpret_cast<void(__fastcall *)(Obj,unsigned *,unsigned *)>(image+GA(GA_233600))(officer,&kind,&id);bits|=kind==5 && id==n?1u:0u;
    reinterpret_cast<void(__fastcall *)(Obj,int,int)>(image+GA(GA_2437C0))(officer,5,static_cast<int>(n));bits|=sedit::field<uint16_t>(officer,0xE4)==n?2u:0u;
    bits|=reinterpret_cast<Obj(__fastcall *)(int,int)>(image+GA(GA_343D20))(5,static_cast<int>(n))==c+0x1A?4u:0u;
    const uint64_t first=reinterpret_cast<uint64_t>(pointer(w.root,sedit::off::ArmyTable));
    bits|=first && !static_cast<unsigned>(reinterpret_cast<uint64_t(__fastcall *)(uint64_t)>(image+GA(GA_22F4A0))(first+(n-sedit::MaxBase)*0x200))?8u:0u;
    bits|=wide_city(n)==c?16u:0u;
    bits|=static_cast<unsigned>(reinterpret_cast<uint64_t(__fastcall *)(Obj)>(image+GA(rows[CityNumber].id))(c))==n?32u:0u;
    for(unsigned a=1;a<=sedit::MaxArea;++a)if(uint8_t *x=sedit::area_slot(w,a))if(sedit::field<uint8_t>(x,sedit::off::AreaInitBase)==n) {
        bits|=reinterpret_cast<int(__fastcall *)(Obj)>(pointer(pointer(x,0),0x18))(x)?64u:0u;break;}
    return bits;
}
static void log_bases() {
    if(!state_due)return;
    state_due=false;
    const sedit::World w=game_world();
    for(const Made &m:made) {
        Obj g=gate_object(m.n),b=sedit::building_slot(w,m.n);
        unsigned cells=0,wall=0;
        for(unsigned h=0;h<sedit::HexCount;++h)if(uint8_t *x=sedit::hex_at(w,h))if(sedit::field<uint16_t>(x,sedit::off::HexFacility)==m.n) {++cells;wall+=sedit::field<uint8_t>(x,sedit::off::HexTerrain)==sedit::TerrainGate;}
        Obj vt=pointer(g,0);const bool alive=reinterpret_cast<int(__fastcall *)(Obj)>(pointer(vt,0x18))(g)!=0;
        const bool found=reinterpret_cast<Obj(__fastcall *)(Obj,unsigned)>(image+GA(GA_32E3B0))(w.root,m.n)==g;
        // number | owner << 8 | corps << 16 | alive << 24 | 32E3B0 finds it << 25 | 3D model << 26; cells with its number | of them gate ground << 8 | gates registered << 16
        editor_log("scenario_editor_base_state",m.n|(b[sedit::off::BuildingOwner]<<8)|(g[sedit::off::BaseCorps]<<16)|(alive?1u<<24:0u)|(found?1u<<25:0u)|(pointer(g,0xB8)?1u<<26:0u),cells|(wall<<8)|(registered_n<<16));
        editor_log("scenario_editor_base_values",*reinterpret_cast<uint32_t *>(g+sedit::off::BaseTroops),sedit::field<uint16_t>(b,sedit::off::BuildingDurability)|(static_cast<unsigned>(g[sedit::off::BaseMorale])<<16));
        if(const unsigned in=sedit::gate_people(w,m.n))editor_log("scenario_editor_base_people",in,m.n);   // at the first player screen: after the original rebuild
    }
    for(unsigned n=sedit::FirstNewBase;n<=sedit::LastCity;++n)if(city_stands(w,n)) {
        Obj c=city_object(n),b=sedit::building_slot(w,n);
        unsigned cells=0,areas=0,homes=0;
        for(unsigned h=0;h<sedit::HexCount;++h)if(uint8_t *x=sedit::hex_at(w,h))cells+=sedit::field<uint16_t>(x,sedit::off::HexFacility)==n;
        for(unsigned a=1;a<=sedit::MaxArea;++a)if(uint8_t *x=sedit::area_at(w,a)) {areas+=sedit::field<uint8_t>(x,sedit::off::AreaHomeBase)==n;homes+=sedit::field<uint8_t>(x,sedit::off::AreaInitBase)==n;}
        const bool alive=reinterpret_cast<int(__fastcall *)(Obj)>(pointer(pointer(c,0),0x18))(c)!=0,found=reinterpret_cast<Obj(__fastcall *)(Obj,unsigned)>(image+GA(GA_32E3B0))(w.root,n)==c;
        // number | owner << 8 | corps << 16 | alive << 24 | 32E3B0 finds it << 25 | 3D model << 26; cells with its number | areas under it << 8 | at the start << 16 | 3D shape << 24
        editor_log("scenario_editor_city_state",n|(b[sedit::off::BuildingOwner]<<8)|(c[sedit::off::BaseCorps]<<16)|(alive?1u<<24:0u)|(found?1u<<25:0u)|(pointer(c,0x158)?1u<<26:0u),cells|(areas<<8)|(homes<<16)|(static_cast<unsigned>(city_shape[n])<<24));
        editor_log("scenario_editor_city_values",sedit::field<uint32_t>(c,sedit::off::BaseTroops),sedit::field<uint32_t>(c,sedit::off::BaseGold));
        unsigned ground=0,strange=0,astray=0;   // the land under it at the start: cells, cells of another owner, areas that are under another city now
        for(unsigned h=0;h<sedit::HexCount;++h)if(uint8_t *x=sedit::hex_at(w,h))if(const uint8_t *a=sedit::area_at(w,sedit::field<uint16_t>(x,sedit::off::HexArea)))
            if(a[sedit::off::AreaInitBase]==n) {++ground;strange+=x[sedit::off::HexOwner]!=b[sedit::off::BuildingOwner];}
        for(unsigned a=1;a<=sedit::MaxArea;++a)if(const uint8_t *x=sedit::area_at(w,a))astray+=x[sedit::off::AreaInitBase]==n && x[sedit::off::AreaHomeBase]!=n;
        editor_log("scenario_editor_city_ground",n|(b[sedit::off::BuildingOwner]<<8)|(astray<<16),ground|(strange<<16));
        if(const unsigned in=sedit::gate_people(w,n))editor_log("scenario_editor_base_people",in,n);
        editor_log("scenario_editor_city_asks",n|(city_asks(w,n)<<8),table.is_ext(n));   // all seven bits = the game takes the number for a city everywhere these look
    }
    unsigned wrong=0;for(unsigned i=0;i<11;++i)if(Obj g=sedit::entry(w,sedit::off::GateTable,i))wrong+=sedit::field<uint16_t>(g,sedit::BaseNumber)!=0x33+i;
    editor_log("scenario_editor_base_original",wrong,data->searched);   // original gates whose number changed (0), path searches for pairs without a table entry
}
// ---- where the gate models come from (user 2026-12-18 「모델을 어디서 불러오는지 훅도 같이 설치해서 진단하면」): logs only
using GateBindFn=void(__fastcall *)(Obj,Obj);
static GateBindFn next_gate_model;
static volatile LONG bind_lines,take_count[0x61],take_empty[0x61];
static void __fastcall hook_gate_model(Obj model,Obj gate) {   // vt+0x38 of the gate model class = 1C9630
    next_gate_model(model,gate);
    if(!gate || InterlockedIncrement(&bind_lines)>160)return;
    // base number | direction << 16; model ids: +0x74 (castle gate) | +0x9C << 8 | counts +0x70 << 16 | +0x98 << 24
    const auto u=[&](unsigned at){return *reinterpret_cast<uint32_t *>(model+at);};
    editor_log("scenario_editor_gate_model",*reinterpret_cast<uint16_t *>(gate+sedit::BaseNumber)|(static_cast<unsigned>(*reinterpret_cast<float *>(model+0x50))<<16),(u(0x74)&0xFF)|((u(0x9C)&0xFF)<<8)|((u(0x70)&0xFF)<<16)|((u(0x98)&0xFF)<<24));
}
static void note_take(unsigned id,Obj r) {
    if(id>0x60)return;
    const LONG n=r?InterlockedIncrement(&take_count[id]):InterlockedIncrement(&take_empty[id]);
    if(n==1)editor_log(r?"scenario_editor_model_first":"scenario_editor_model_none",id,r?static_cast<unsigned>(reinterpret_cast<uintptr_t>(r)>>4):static_cast<unsigned>(take_count[id]));
}
static void log_models() {
    for(unsigned id:{2u,0x37u})editor_log("scenario_editor_model_taken",id|(static_cast<unsigned>(take_empty[id])<<8),static_cast<unsigned>(take_count[id]));
}
#endif
static ship_models::TakeFn next_take;
static Obj __fastcall hook_take_model(Obj manager,unsigned id,int any) {   // 1CA380 -> 1C7390: one ready instance of model id from the manager's pool (ships1226: of the right ship)
    Obj r=ship_models::take(next_take,manager,id,any);
#ifndef NO_RUNTIME_LOG
    note_take(id,r);
#endif
    return r;
}
// Room for the new gates' models (docs/BASE_EXT_CREATE.md 6-7, 10-1). The 3D manager makes its pools once, at the start state: ten gate models (1C6A40 ->
// 1C4810) and ten instances of each gate model id 37h..3Ah (1C67B0 -> 1C4230, counts in the table 1A24040). The loader 1C4CD0 fills what
// the pool holds, 3314D0 -> 2258C0 binds every registered gate, 333B40 lets them go. A pool that cannot grow is made in its own size.
using PoolFn=unsigned char(__fastcall *)(Obj,uint64_t,Obj,char);
static PoolFn next_gate_pool,next_city_pool,next_model_pool;static int pool_handles[3];
static Obj first_pool;static unsigned grown_models,grown_cities;
static unsigned committed_mb() {   // what the process has committed, MB (the cost of the pools)
    PROCESS_MEMORY_COUNTERS_EX m{};m.cb=sizeof(m);
    return K32GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&m),sizeof(m))?static_cast<unsigned>(m.PrivateUsage>>20):0;
}
// baseid-42: the city models (51 of them) get 66 more, and the instances of the three kinds of town (ids 0Bh..2Eh) kMoreCities each.
static int __fastcall hook_city_pool(Obj pool,uint64_t count,Obj heap,char index) {
    const unsigned more=sedit::LastCity-sedit::FirstNewBase+1;
    const unsigned char grown=next_city_pool(pool,count+more,heap,index),r=grown?grown:next_city_pool(pool,count,heap,index);
    editor_log("scenario_editor_city_pools",static_cast<unsigned>(count)+(grown?more:0),grown_cities|(committed_mb()<<8));   // city models, instance pools that grew (36), MB
    return r;
}
static int __fastcall hook_gate_pool(Obj pool,uint64_t count,Obj heap,char index) {
    const unsigned char more=next_gate_pool(pool,count+kNewGates,heap,index),r=more?more:next_gate_pool(pool,count,heap,index);
    editor_log("scenario_editor_model_pools",static_cast<unsigned>(count)+(more?kNewGates:0),grown_models);   // gate models, instance pools that grew (4)
    return r;
}
static int __fastcall hook_model_pool(Obj pool,uint64_t count,Obj heap,char index) {   // pool n of the manager = model id n, 0x90 bytes each
    if(!first_pool || pool<first_pool || pool>=first_pool+0x61*0x90) {first_pool=pool;grown_models=grown_cities=0;}
    const unsigned id=static_cast<unsigned>((pool-first_pool)/0x90);
    if(id>=0x37 && id<=0x3A && next_model_pool(pool,count+kNewGates,heap,index)) {++grown_models;return 1;}
    if(id>=0x0B && id<=0x2E && next_model_pool(pool,count+kMoreCities,heap,index)) {++grown_cities;return 1;}
    for(const bool troops:{true,false})if(const unsigned more=ship_models::more_places(id,troops))if(next_model_pool(pool,count+more,heap,index)) {ship_models::grew(more);return 1;}   // ships1226, troops1227
    return next_model_pool(pool,count,heap,index);
}
static void install_pools() {
    if(!GA(GA_1C6A40) || !GA(GA_1C67B0) || !GA(GA_1C4810) || !GA(GA_1C4230) || !GA(GA_21462A8) || pointer(image,GA(GA_21462A8)))return;   // the pools are there already
    if(model_handles[1]>0)ship_models::install();   // ships1226: without the hook of 1C7390 누선 could get one of them
    pool_handles[0]=layout->hook_call(BaseModelOwner,GA(GA_1C6A40)+0x7B,GA(GA_1C4810),reinterpret_cast<void *>(&hook_gate_pool),reinterpret_cast<void **>(&next_gate_pool),LAYOUT_ALL_OR_NONE);
    if(GA(GA_1C45B0))pool_handles[2]=layout->hook_call(BaseModelOwner,GA(GA_1C6A40)+0x61,GA(GA_1C45B0),reinterpret_cast<void *>(&hook_city_pool),reinterpret_cast<void **>(&next_city_pool),LAYOUT_ALL_OR_NONE);
    pool_handles[1]=layout->hook_call(BaseModelOwner,GA(GA_1C67B0)+0x4C,GA(GA_1C4230),reinterpret_cast<void *>(&hook_model_pool),reinterpret_cast<void **>(&next_model_pool),LAYOUT_ALL_OR_NONE);
}
#ifndef NO_RUNTIME_LOG
// ---- baseid-52 (「데모도 한번 끝까지 돌려볼 계획인데 로그로 뭐 이상한거 없는지 측정할 수 있게 준비해줘」): what a long game does with the new places.
// Asked at the first step of each day (44DEE0 case 0, the call of 1EF050), so a demo game writes it too. Only reads; tools/log_summary.py --bases
// makes the report. A fault turns it off.
//  _owner  n | old force << 8 | new force << 16, troops          every base whose owner changed (and all of them on the first day, old = FFh)
//  _land   area | city before << 16 | city now << 24, owner of its centre cell       the new areas (towns, ports)
//  _goal   place | force << 8 | new area << 16, troop number     a troop marches to a new place (once a season for a force and place)
//  _at     place | force << 8 | owner << 16, troop number        a troop stands on a new base's cell (the same)
//  _still  place | force << 8 | days << 16, troop | cell << 16   a troop on its way to a new place has not moved for 40 days
//  _base   n | owner << 8 | people << 16 | durability / 100 << 24, troops      new bases, once a season
//  _size   n | owner << 8, size 1..4 of a new city              each size once
//  _month  forces that hold a base | troops << 8 | still 40 days << 20, new bases | new areas << 8
//  _bad    kind | n << 8 | detail << 16, value                   something is wrong (once a year for a kind and place)
namespace watch {
enum Bad:unsigned {BadDead=1,BadLookup,BadModel,BadLabel,BadOwner,BadCells,BadAreas,BadNumber,BadDurability,BadTroops,BadCorps,BadCentre};
constexpr int Season=90,Year=360,Still=40;
constexpr unsigned FirstNewArea=344;
using StepFn=Obj(__fastcall *)();
static StepFn next_step;static int handle;static bool stopped;
static Obj (*label_of)(Obj base);              // the map label of a base, set by the editor's label code
static void (*each_day)(const sedit::World &w,int day);   // baseid-96: the audit of the running game (scenario_editor_dll.cpp)
static Obj seen_world;static int last_day=-1,last_month=-1;
static uint8_t owner[256];static uint16_t land[sedit::MaxArea+1];static uint16_t spot[501];static int since[501];
static std::map<uint64_t,int> said;
static bool due(unsigned what,unsigned a,unsigned b,int day,int every) {
    const auto it=said.insert({(static_cast<uint64_t>(what)<<56)|(static_cast<uint64_t>(a)<<28)|b,day});
    if(it.second)return true;
    if(day-it.first->second<every)return false;
    it.first->second=day;return true;
}
static int day_of(const sedit::World &w) {
    const uint8_t *t=w.root?pointer(w.root,sedit::off::WorldData):nullptr;if(!t)return -1;
    t+=sedit::off::WorldNowYear;return *reinterpret_cast<const uint16_t *>(t)*360+(t[2]-1)*30+t[3]-1;
}
static bool is_new(unsigned n) {return n>=sedit::FirstNewBase && n<=sedit::LastCity;}
static bool is_city(unsigned n) {return n<sedit::FirstGate || (n<=sedit::LastCity && city_made[n]);}
// The new base a goal means, the new area in the upper half. Goals: 5 city, 6 gate (slot), 9 cell, 0Bh area.
static unsigned place_of(const sedit::World &w,unsigned kind,unsigned id) {
    unsigned n=0,area=0;
    if(kind==5)n=id;else if(kind==6)n=id+sedit::FirstGate-1;
    else if(kind==9) {if(uint8_t *h=id<sedit::HexCount?sedit::hex_at(w,id):nullptr) {n=sedit::field<uint16_t>(h,sedit::off::HexFacility);area=sedit::field<uint16_t>(h,sedit::off::HexArea);
        uint8_t *a=sedit::area_at(w,area);if(!a || sedit::field<uint16_t>(a,sedit::off::AreaCenter)!=id)area=0;}}
    else if(kind==0xB)area=id;
    if(!is_new(n))n=0;
    if(area<FirstNewArea || area>sedit::MaxArea)area=0;
    return n|(area<<16);
}
static void bad(unsigned kind,unsigned n,unsigned detail,unsigned value,int day) {
    if(due(1,kind,n,day,Year))editor_log("scenario_editor_watch_bad",kind|(n<<8)|(detail<<16),value);
}
static void check_bases(const sedit::World &w,int day,unsigned &count) {
    static uint16_t cells[256],areas[256];memset(cells,0,sizeof cells);memset(areas,0,sizeof areas);
    for(unsigned h=0;h<sedit::HexCount;++h)if(uint8_t *x=sedit::hex_at(w,h)) {const unsigned f=sedit::field<uint16_t>(x,sedit::off::HexFacility);if(f<256)++cells[f];}
    for(unsigned a=1;a<=sedit::MaxArea;++a)if(uint8_t *x=sedit::area_at(w,a))++areas[sedit::field<uint8_t>(x,sedit::off::AreaHomeBase)];
    for(unsigned n=1;n<=sedit::LastCity;++n) {
        Obj b=sedit::base_at(w,n),s=b?sedit::building_slot(w,n):nullptr;if(!s)continue;
        const bool city=is_city(n);
        const unsigned force=s[sedit::off::BuildingOwner],corps=b[sedit::off::BaseCorps],troops=sedit::field<uint32_t>(b,sedit::off::BaseTroops),wall=sedit::field<uint16_t>(s,sedit::off::BuildingDurability);
        if(troops>400000)bad(BadTroops,n,0,troops,day);
        // a gate keeps the corps it had when it falls (26E850 writes it for a city only; a gate asks its building and its city), so only a city's is looked at
        if(!city) {}
        else if(Obj c=corps?sedit::entry(w,sedit::off::CorpsTable,corps):nullptr) {if(sedit::field<uint8_t>(c,sedit::off::CorpsForce)!=force)bad(BadOwner,n,force|(sedit::field<uint8_t>(c,sedit::off::CorpsForce)<<8),corps,day);}
        else if(corps)bad(BadCorps,n,force,corps,day);
        if(sedit::field<uint16_t>(b,sedit::BaseNumber)!=n)bad(BadNumber,n,0,sedit::field<uint16_t>(b,sedit::BaseNumber),day);
        if(!is_new(n))continue;
        ++count;
        if(GA(GA_32E3B0) && reinterpret_cast<Obj(__fastcall *)(Obj,unsigned)>(image+GA(GA_32E3B0))(w.root,n)!=b)bad(BadLookup,n,0,0,day);
        if(!pointer(b,city?0x158:0xB8))bad(BadModel,n,0,0,day);
        if(label_of && !label_of(b))bad(BadLabel,n,0,0,day);
        if(!cells[n])bad(BadCells,n,0,0,day);
        if(city && !areas[n])bad(BadAreas,n,0,0,day);
        const unsigned cell=sedit::field<uint16_t>(s,sedit::off::BuildingCell);uint8_t *h=cell<sedit::HexCount?sedit::hex_at(w,cell):nullptr;
        if(!h || sedit::field<uint16_t>(h,sedit::off::HexFacility)!=n)bad(BadCentre,n,0,cell,day);
        if(city && due(6,n,b[0xB8],day,Year*10))editor_log("scenario_editor_watch_size",n|(force<<8),b[0xB8]);   // once for each size
        if(due(2,n,0,day,Season))editor_log("scenario_editor_watch_base",n|(force<<8)|((sedit::gate_people(w,n)&0xFF)<<16)|(std::min(wall/100,255u)<<24),troops);
    }
}
// baseid-112 (user 2026-12-19 「군단번호가 불일치하면 장수가 성에 입성을 못해서」): how many officers of each corps left a base with a unit and how many
// got back into one. scenario_editor_watch_corps: army = corps | force << 8 | its order << 16, value = officers | away now << 16;
// the same event with bit 31 of army: value = went out | came in << 16 since the start. scenario_editor_watch_away: army = officer, value = days.
static uint16_t went[64],came[64];static int16_t away_since[sedit::MaxPersonNumber+1];static int away_base;
static void corps_day(const sedit::World &w,int day,bool first) {
    if(first) {memset(went,0,sizeof went);memset(came,0,sizeof came);memset(away_since,0xFF,sizeof away_since);away_base=day;}
    uint16_t men[64]{},away[64]{};
    sedit::each_person(w,[&](unsigned n,uint8_t *p) {
        const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus),at=sedit::field<uint16_t>(p,sedit::off::PersonLocation),c=sedit::field<uint8_t>(p,sedit::off::PersonCorps);
        if(st<sedit::StRuler || st>sedit::StPlain || c>=64) {away_since[n]=-1;return;}
        const bool unit=at>=0x3E && at<0x232;const int today=std::min(day-away_base,0x7FFE);++men[c];away[c]+=unit;
        if(unit && away_since[n]<0) {away_since[n]=static_cast<int16_t>(today);if(!first)++went[c];}
        else if(!unit && away_since[n]>=0) {away_since[n]=-1;++came[c];}
        else if(unit && today-away_since[n]>=2*Season && due(8,n,0,day,Year))editor_log("scenario_editor_watch_away",n|(c<<16),static_cast<unsigned>(today-away_since[n]));
    });
    for(unsigned c=1;c<64;++c)if(men[c])if(Obj o=sedit::entry(w,sedit::off::CorpsTable,c))if(due(7,c,0,day,Season)) {
        const unsigned who=c|(sedit::field<uint8_t>(o,sedit::off::CorpsForce)<<8)|(static_cast<unsigned>(sedit::field<uint8_t>(o,sedit::off::CorpsOrder)&0x7F)<<16);
        editor_log("scenario_editor_watch_corps",who,men[c]|(static_cast<unsigned>(away[c])<<16));
        editor_log("scenario_editor_watch_corps",who|(1u<<31),went[c]|(static_cast<unsigned>(came[c])<<16));
    }
}
__declspec(noinline) static void step(const sedit::World &w,int day) {
    const bool first=w.root!=seen_world || day<last_day || last_day<0;
    if(first) {seen_world=w.root;said.clear();last_month=-1;memset(owner,0xFF,sizeof owner);memset(land,0xFF,sizeof land);memset(spot,0xFF,sizeof spot);for(int &d:since)d=day;}
    last_day=day;corps_day(w,day,first);
    unsigned held[8]{},forces=0,bases=0,areas=0,armies=0,still=0;
    for(unsigned n=1;n<=sedit::LastCity;++n) {
        Obj b=sedit::base_at(w,n),s=b?sedit::building_slot(w,n):nullptr;
        if(!s) {if(is_new(n) && owner[n]!=0xFF)bad(BadDead,n,owner[n],0,day);continue;}
        const unsigned force=s[sedit::off::BuildingOwner];
        if(force && !(held[force>>5]>>(force&31)&1)) {held[force>>5]|=1u<<(force&31);++forces;}
        if(force==owner[n])continue;
        editor_log("scenario_editor_watch_owner",n|(static_cast<unsigned>(owner[n])<<8)|(force<<16),sedit::field<uint32_t>(b,sedit::off::BaseTroops));owner[n]=static_cast<uint8_t>(force);
    }
    for(unsigned a=FirstNewArea;a<=sedit::MaxArea;++a)if(uint8_t *x=sedit::area_at(w,a)) {
        ++areas;uint8_t *h=sedit::hex_at(w,sedit::field<uint16_t>(x,sedit::off::AreaCenter));
        const unsigned city=x[sedit::off::AreaHomeBase],force=h?h[sedit::off::HexOwner]:0u,now=city|(force<<8);
        if(now==land[a])continue;
        editor_log("scenario_editor_watch_land",a|((land[a]&0xFFu)<<16)|(city<<24),force);land[a]=static_cast<uint16_t>(now);
    }
    for(unsigned i=1;i<=500;++i) {
        Obj t=sedit::entry(w,sedit::off::ArmyTable,i);if(!t) {spot[i]=0xFFFF;continue;}
        ++armies;const unsigned cell=sedit::field<uint16_t>(t,sedit::off::ArmyCell);
        if(cell!=spot[i]) {spot[i]=static_cast<uint16_t>(cell);since[i]=day;}
        const bool stuck=day-since[i]>=Still;still+=stuck;
        const unsigned goal=place_of(w,t[0x38],sedit::field<uint16_t>(t,0x3A)),at=place_of(w,9,cell)&0xFF;
        if(!goal && !at)continue;
        const unsigned force=GA(GA_22E690)?reinterpret_cast<unsigned(__fastcall *)(Obj)>(image+GA(GA_22E690))(t)&0xFF:0u;
        if(goal && due(3,goal,force,day,Season))editor_log("scenario_editor_watch_goal",goal|(force<<8),i);
        if(at && due(4,at,force,day,Season))editor_log("scenario_editor_watch_at",at|(force<<8)|(static_cast<unsigned>(owner[at])<<16),i);
        if(goal && stuck && due(5,i,goal,day,Season))editor_log("scenario_editor_watch_still",(goal&0xFF)|(force<<8)|(static_cast<unsigned>(day-since[i])<<16),i|(cell<<16));
    }
    if(day/30==last_month)return;
    last_month=day/30;check_bases(w,day,bases);
    editor_log("scenario_editor_watch_month",forces|(armies<<8)|(still<<20),bases|(areas<<8));
}
static void guarded() {
    __try {const sedit::World w=game_world();const int day=day_of(w);if(day>=0 && day!=last_day) {step(w,day);if(each_day)each_day(w,day);}}
    __except(EXCEPTION_EXECUTE_HANDLER) {stopped=true;editor_log("scenario_editor_watch_off",GetExceptionCode(),static_cast<unsigned>(last_day));}
}
static Obj __fastcall hook_step() {if(!stopped)guarded();return next_step();}
static void install() {
    if(!GA(GA_44E32A) || !GA(GA_1EF050))return;
    handle=layout->hook_call("scenario_editor_watch",GA(GA_44E32A),GA(GA_1EF050),reinterpret_cast<void *>(&hook_step),reinterpret_cast<void **>(&next_step),0);
    editor_log("scenario_editor_watch_hook",static_cast<unsigned>(handle),0);
}
}
#endif
static void install_more() {   // after install() made the page
    if(!relay || !layout->hook_call || !layout->hook_vtable)return;
    unsigned bad=0;if(!more_expected(bad)) {fail_note::add("editor.gates","more bad=%u",bad);editor_log("scenario_editor_base_rejected",bad,0);return;}
    unsigned ok=0;
    for(unsigned i=0;i<MoreCount;++i) {
        const MoreRow &r=more_rows[i];
        more_handles[i]=layout->hook_span(BaseCreateOwner,GA(r.id)+r.at,r.bytes,r.len,more_entry(i),LAYOUT_ALL_OR_NONE);ok+=more_handles[i]>0;
    }
    register_handle=layout->hook_call(BaseCreateOwner,GA(GA_3329AA),GA(GA_3332D0),reinterpret_cast<void *>(&hook_register),reinterpret_cast<void **>(&next_register),LAYOUT_ALL_OR_NONE);ok+=register_handle>0;
    models_handle=layout->hook_call(BaseCreateOwner,GA(GA_506ED0)+9,GA(GA_331710),reinterpret_cast<void *>(&hook_models_off),reinterpret_cast<void **>(&next_models_off),LAYOUT_ALL_OR_NONE);ok+=models_handle>0;
#ifndef NO_RUNTIME_LOG
    if(GA(GA_13A3520) && GA(GA_1C9630))model_handles[0]=layout->hook_vtable(BaseModelOwner,GA(GA_13A3520),GA(GA_1C9630),reinterpret_cast<void *>(&hook_gate_model),reinterpret_cast<void **>(&next_gate_model),0);
#endif
    if(GA(GA_1CA460) && GA(GA_1C7390))model_handles[1]=layout->hook_call(BaseModelOwner,GA(GA_1CA460),GA(GA_1C7390),reinterpret_cast<void *>(&hook_take_model),reinterpret_cast<void **>(&next_take),0);
    if(GA(GA_25E7D0) && GA(GA_2AAC40))raid_handles[0]=layout->hook_call(BaseModelOwner,GA(GA_25E7D0)+0x133,GA(GA_2AAC40),reinterpret_cast<void *>(&hook_raid_force),reinterpret_cast<void **>(&next_raid_force),0);
    if(GA(GA_1FC530) && GA(GA_2CAF30))raid_handles[1]=layout->hook_call(BaseModelOwner,GA(GA_1FC530)+0x3CD,GA(GA_2CAF30),reinterpret_cast<void *>(&hook_raid_trait),reinterpret_cast<void **>(&next_raid_trait),0);
    if(GA(GA_4466E0) && GA(GA_4215E0))opening_handle=layout->hook_call(BaseModelOwner,GA(GA_4466E0)+0x1C4,GA(GA_4215E0),reinterpret_cast<void *>(&hook_opening),reinterpret_cast<void **>(&next_opening),0);
    install_pools();
    install_wide();
    far_label::install();
#ifndef NO_RUNTIME_LOG
    watch::install();
#endif
    growth::install();
    editor_log("scenario_editor_base_hooks",ok,(model_handles[0]>0?1u:0u)|(model_handles[1]>0?2u:0u)|(pool_handles[0]>0?4u:0u)|(pool_handles[1]>0?8u:0u)|(pool_handles[2]>0?16u:0u)|(raid_handles[0]>0?32u:0u)|(raid_handles[1]>0?64u:0u)|(opening_handle>0?128u:0u));
}
