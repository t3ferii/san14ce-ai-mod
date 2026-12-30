// Second half of base_ext_hooks_fixture.cpp: the places of native_base_create.inl (new gates and cities) on the game's own code.
// The instructions behind each place become jumps to "left" / "right" exits of the test; the original bytes ran once before the hooks.
static const unsigned kMore=MoreCount;
static std::vector<std::string> steps;
static volatile uint8_t side;                              // 1 = first exit, 2 = second exit
static std::vector<uint8_t> big(0x200000);        // a whole small world: pointer tables + objects
static unsigned big_at;
struct Back {unsigned exit;uint64_t r14,cx,dx,ax;};
static Obj obj(unsigned bytes) {big_at=(big_at+15)&~15u;Obj p=big.data()+big_at;big_at+=bytes;memset(p,0,bytes);return p;}
static int __fastcall fake_gates(Obj w,Obj g) {steps.push_back(w==world_root && g[0x10]==0xB?"gates":"bad");return 1;}
static int __fastcall fake_bases(Obj,Obj g) {steps.push_back(*reinterpret_cast<uint16_t *>(g+0x4E)==62?"bases":"base "+std::to_string(*reinterpret_cast<uint16_t *>(g+0x4E)));return 1;}
static int __fastcall fake_cities(Obj,Obj c) {steps.push_back("city "+std::to_string(*reinterpret_cast<uint16_t *>(c+0x4E)));return 1;}
static unsigned listed_buildings;static int __fastcall fake_buildings(Obj,Obj b) {++listed_buildings;return b[sedit::off::BuildingType]==2;}
static int __fastcall fake_register(Obj,int n) {steps.push_back(n?"original new":"original load");return 5;}
static void *call_hook,*vtable_hook,*take_hook,*alloc_hook,*make_hook;
static Obj __fastcall fake_alloc(size_t n) {steps.push_back(n==kWorldSize+kWorldMore?"alloc more":"alloc");return big.data();}
static std::vector<uint8_t> gates(11*0xC0);
static Obj __fastcall fake_make(Obj w) {for(unsigned i=0;i<11;++i)*reinterpret_cast<Obj *>(w+sedit::off::GateTable+i*8)=gates.data()+i*0xC0;return w;}
// byte patches as SAN14_Layout.dll does them: written only over the expected bytes, taken back, written again
struct Patch {Obj at;std::vector<uint8_t> before,after;bool in;};
static std::vector<Patch> patches;
static int bytes_span(const char *owner,uint32_t rva,const uint8_t *e,const uint8_t *p,uint32_t len,uint32_t) {
    if(strcmp(owner,BaseWideOwner) || memcmp(image+rva,e,len))return -1;
    patches.push_back({image+rva,{e,e+len},{p,p+len},true});memcpy(image+rva,p,len);return 1000+static_cast<int>(patches.size());
}
// hook_span of the compares: E9 rel32 + NOP, taken out and put back like a byte patch
static int plain_span(const char *owner,uint32_t rva,const uint8_t *e,uint32_t len,void *to,uint32_t flags) {
    if(strcmp(owner,BaseWideOwner))return span(owner,rva,e,len,to,flags);
    uint8_t p[32];memset(p,0x90,sizeof(p));p[0]=0xE9;const int rel=static_cast<int>(static_cast<Obj>(to)-(image+rva+5));memcpy(p+1,&rel,4);
    return len<5 || len>32?-1:bytes_span(owner,rva,e,p,len,flags);
}
static int swap_patch(int h,bool on) {
    Patch &p=patches[h-1001];if(p.in==on)return on?LAYOUT_REHOOK_ACTIVE:LAYOUT_UNHOOK_INACTIVE;
    const auto &from=on?p.before:p.after,&to=on?p.after:p.before;
    if(memcmp(p.at,from.data(),from.size()))return on?LAYOUT_REHOOK_CHANGED:LAYOUT_UNHOOK_STUCK;
    memcpy(p.at,to.data(),to.size());p.in=on;return 0;
}
static int bytes_unhook(int h) {return swap_patch(h,false);}
static int bytes_rehook(int h) {return swap_patch(h,true);}
static int bytes_patch(int h,const uint8_t *p,uint32_t len) {Patch &x=patches[h-1001];if(x.in || x.after.size()!=len)return -1;x.after.assign(p,p+len);return 0;}
// The whole replay of an edit set, as hook_new_game / hook_load run it.
static void create(const sedit::World &w,const sedit::EditSet &set,bool new_game) {begin(w,set,new_game);if(new_game)sedit::apply_structure(w,set);sedit::apply_map(w,set,false);finish(w);}
// The places of a group that do not hold the original's bytes, and of these the ones that do not hold what `many` new gates want.
static unsigned wide_count(int g,unsigned many=1,unsigned *wrong=nullptr) {
    unsigned n=0,bad=0;
    for(unsigned i=0;i<kWideSites;++i)if(const WideSite &s=wide_sites[i];group_of(s)==g) {
        uint8_t want[32];wide_bytes(s,many,want);const Obj at=image+GA(s.id)+s.at;
        n+=memcmp(at,s.before,s.len)!=0;bad+=memcmp(at,want,s.len)!=0;
    }
    for(unsigned i=0;i<kCheckSites;++i)if(const CheckSite &s=check_sites[i];group_of(s)==g) {
        const Obj at=image+GA(s.id)+s.at;int rel;memcpy(&rel,at+1,4);const bool placed=at[0]==0xE9 && at+5+rel==check_entry(i);
        n+=memcmp(at,s.bytes,s.len)!=0;bad+=!placed;
    }
    for(unsigned i=0;i<kSideSites && g==Cities;++i) {
        const SideSite &s=side_sites[i];const Obj at=image+GA(s.id)+s.at;int rel;memcpy(&rel,at+1,4);
        n+=memcmp(at,s.bytes,s.len)!=0;bad+=!(at[0]==0xE9 && at+5+rel==side_entry(i));
    }
    if(wrong)*wrong=bad;
    return n;
}
static unsigned group_size(int g) {unsigned n=0;for(const WideSite &s:wide_sites)n+=group_of(s)==g;for(const CheckSite &s:check_sites)n+=group_of(s)==g;return n+(g==Cities?kSideSites:0);}
static const unsigned kTables=group_size(Tables);
static unsigned wide_rest() {return wide_count(Gates)+wide_count(Bases)+wide_count(Cities);}
static Standing some_gates(unsigned n) {Standing s;s.gates=n;for(unsigned i=0;i<n;++i)s.gate[i]=*reinterpret_cast<Obj *>(big.data()+sedit::off::GateTable);return s;}
static uint8_t officer[0x200];
// What the game's own code answers: officer place -> kind and number, kind and number -> place, kind and slot -> name, troop -> number.
static std::vector<uint64_t> ask_game() {
    std::vector<uint64_t> v;
    for(unsigned n=0;n<=0x430;++n) {sedit::field<uint16_t>(officer,0xE4)=static_cast<uint16_t>(n);unsigned kind=0,id=0;reinterpret_cast<void(__fastcall *)(Obj,unsigned *,unsigned *)>(image+GA(GA_233600))(officer,&kind,&id);v.push_back(kind<<16|id);}
    for(unsigned kind:{5u,6u,10u,27u})for(int n=0;n<=502;++n) {reinterpret_cast<void(__fastcall *)(Obj,int,int)>(image+GA(GA_2437C0))(officer,kind,n);v.push_back(sedit::field<uint16_t>(officer,0xE4));}
    for(int n=0;n<=13;++n)v.push_back(reinterpret_cast<uint64_t(__fastcall *)(int,int)>(image+GA(GA_343D20))(6,n));
    const uint64_t first=*reinterpret_cast<uint64_t *>(pointer(image,GA(GA_2780F60))+sedit::off::ArmyTable);
    for(unsigned n=0;n<=500;++n)v.push_back(reinterpret_cast<uint64_t(__fastcall *)(uint64_t)>(image+GA(GA_22F4A0))(first+n*0x200));
    return v;
}
static const unsigned kKind=0x431,kName=kKind+4*503,kTroop=kName+14;
// imjin1226-49 (a report: a corps made in the Europe battle map ended the game). The screens of a corps keep tables of 52 cells and write to them
// by city number. fixed = false: the game's own bytes, which write past the state object and past the stack tables with a new city.
struct Swap {Obj at;uint8_t was[14];Swap(unsigned rva,const void *to):at(image+rva) {memcpy(was,at,14);Code c{at};c.jump(to);}~Swap() {memcpy(at,was,14);}Swap(const Swap &)=delete;Swap &operator=(const Swap &)=delete;};
static std::vector<std::pair<Obj,int>> corps_given;static std::vector<Obj> corps_listed;static Obj corps_cell;
static int __fastcall fake_alive(Obj p) {return p!=nullptr;}
static int __fastcall fake_corps_number(Obj) {return 9;}
static void __fastcall fake_give(Obj c,int corps,int,int,int) {corps_given.push_back({c,corps});}
static Obj *__fastcall fake_push(Obj,unsigned,int) {if(corps_cell)corps_listed.push_back(corps_cell);corps_cell=nullptr;return &corps_cell;}
static void test_corps_tables(const sedit::World &w,bool fixed) {
    const auto city_of=[&](unsigned n){return fixed && n>51?wide_city(n):pointer(w.root,sedit::off::CityTable+n*8);};
    std::vector<uint8_t> room(0x1000);
    const auto clean=[&]{memset(room.data(),0xCC,room.size());for(unsigned i=0;i<16;++i)in.r[i]=0x4444444444440000ull+i;};
    const auto whole=[&](unsigned from,unsigned to){for(unsigned i=from;i<to;++i)if(room[i]!=0xCC)return false;return true;};
    const auto at=[&](unsigned off){return reinterpret_cast<uint64_t>(room.data()+off);};
    // choosing the cities of a new corps: the state object of 5D8h bytes at room+100h, corps numbers by city
    clean();const uint64_t state=at(0x100);
    {const Swap out(GA(GA_72D920)+0x129,thunks+2048);in.r[SI]=state;run(GA(GA_72D920)+0x122);check(regs_out.r[AX]==state+0x4F0 && regs_out.r[SI]==state && regs_out.r[CX]==in.r[CX] && regs_out.r[DI]==in.r[DI] && !regs_out.r[SP],"the clear keeps the registers",fixed);}
    memset(room.data()+0x5F0,0,0xD0);
    const auto put=[&](unsigned n,unsigned corps,bool click) {
        const unsigned f=click?GA(GA_7974C0)+0x114:GA(GA_72D920)+0x1C7;const Swap out(f+10,thunks+2048);
        in.r[AX]=n;in.r[click?BP:SI]=state;in.r[click?BX:DI]=corps;run(f);
        check(regs_out.r[AX]==n && regs_out.r[click?BP:SI]==state && regs_out.r[click?BX:DI]==corps && !regs_out.r[SP],"a write keeps the registers",n,fixed);
    };
    put(3,2,false);put(5,1,false);put(127,2,false);put(126,1,false);
    check(whole(0x100+0x5C0,0x1000)==fixed && *reinterpret_cast<uint32_t *>(room.data()+0x5F0+12)==2,fixed?"a new city stays inside the object of the screen":"the game's own bytes write past it",fixed);
    const auto listed=[&](unsigned corps) {
        const Swap push(GA(GA_18D50),reinterpret_cast<const void *>(&fake_push)),out(GA(GA_6CC170)+0x37E,thunks+2048);
        std::vector<uint8_t> mine(0x20);mine[0x11]=static_cast<uint8_t>(corps);corps_listed.clear();corps_cell=nullptr;
        in.r[R12]=reinterpret_cast<uint64_t>(mine.data());in.r[R13]=state;in.r[R15]=in.r[BX]=0;run(GA(GA_6CC170)+0x2E5);
        check(regs_out.r[R13]==state && regs_out.r[R12]==in.r[R12] && !regs_out.r[SP],"the walk keeps the registers",corps,fixed);
        if(corps_cell)corps_listed.push_back(corps_cell);
        return corps_listed;
    };
    if(fixed) {
        check(listed(2)==std::vector<Obj>{city_of(3),city_of(127)} && listed(1)==std::vector<Obj>{city_of(5),city_of(126)},"a corps that is taken over brings its new cities",static_cast<unsigned>(corps_listed.size()));
        put(126,2,true);check(listed(2)==std::vector<Obj>{city_of(3),city_of(126),city_of(127)},"a click moves a new city",static_cast<unsigned>(corps_listed.size()));
        const Swap out(GA(GA_72D920)+0x129,thunks+2048);in.r[SI]=state;run(GA(GA_72D920)+0x122);check(!data->district[127] && !data->district[126],"the next screen starts empty");
    } else check(listed(2)==std::vector<Obj>{city_of(3)},"the game's own walk ends at 51",static_cast<unsigned>(corps_listed.size()));
    // the handler with two marks a city: rbp-60h and rbp+70h, the cookie at rbp+140h, the return address at rbp+188h
    clean();const uint64_t frame=at(0x400);in.r[BP]=frame;
    {const Swap out(GA(GA_71ECB0)+0xED,thunks+2048);run(GA(GA_71ECB0)+0xE7);check(static_cast<uint32_t>(regs_out.r[R8])==0xD0 && regs_out.r[BP]==frame && regs_out.r[CX]==in.r[CX] && regs_out.r[DI]==in.r[DI],"clear",fixed);}
    memset(room.data()+0x3A0,0,0xD0);memset(room.data()+0x470,0,0xD0);
    const auto mark=[&](unsigned n,unsigned f){const Swap out(f+11,thunks+2048);in.r[AX]=n;run(f);check(regs_out.r[AX]==n && regs_out.r[BP]==frame && !regs_out.r[SP],"a mark keeps the registers",n,fixed);};
    mark(4,GA(GA_71ECB0)+0x1B9);mark(9,GA(GA_71ECB0)+0x2A8);mark(123,GA(GA_71ECB0)+0x1B9);mark(101,GA(GA_71ECB0)+0x2A8);
    check(whole(0x540,0x1000)==fixed && (*reinterpret_cast<uint64_t *>(room.data()+0x588)!=0xCCCCCCCCCCCCCCCCull)==!fixed,fixed?"the return address stays":"the game's own bytes write the return address",fixed);
    if(fixed)for(unsigned n:{3u,4u,9u,51u,101u,122u,123u,127u}) {
        const Swap none(GA(GA_71ECB0)+0x379,thunks+2048),second(GA(GA_71ECB0)+0x3D2,thunks+1536);   // the second exit sets r11 first
        in.r[AX]=n;run(GA(GA_71ECB0)+0x368);const bool in_a_list=regs_out.r[R11]==0x5EC0;
        check(in_a_list==(n==4 || n==9 || n==101 || n==123) && regs_out.r[BP]==frame && !regs_out.r[SP],"a marked city is known",n,in_a_list);
    }
    // the corps window's OK for the first corps: corps by city at rbp-50h, given out after the walk
    clean();in.r[BP]=frame;
    {const Swap out(GA(GA_73ED40)+0x223,thunks+2048);run(GA(GA_73ED40)+0x21D);check(static_cast<uint32_t>(regs_out.r[R8])==0x1A0 && regs_out.r[DI]==in.r[DI],"clear",fixed);}
    memset(room.data()+0x3B0,0,0x1A0);
    Obj corps=obj(0x20);
    for(unsigned n:{6u,51u,62u,127u}) {const Swap out(GA(GA_73ED40)+0x2D7,thunks+2048);in.r[AX]=n;in.r[BX]=reinterpret_cast<uint64_t>(corps);run(GA(GA_73ED40)+0x2CF);check(regs_out.r[AX]==n && regs_out.r[BX]==in.r[BX] && !regs_out.r[SP],"a write keeps the registers",n,fixed);}
    check(whole(0x550,0x1000)==fixed,fixed?"nothing past the table":"the game's own bytes write past the table",fixed);
    const Swap alive(GA(GA_331780),reinterpret_cast<const void *>(&fake_alive)),number(GA(GA_22F650),reinterpret_cast<const void *>(&fake_corps_number)),give(GA(GA_26E780),reinterpret_cast<const void *>(&fake_give));
    const Swap out(GA(GA_73ED40)+0x38A,thunks+2048);corps_given.clear();in.r[R13]=0;run(GA(GA_73ED40)+0x31F);
    std::vector<std::pair<Obj,int>> want={{city_of(6),9},{city_of(51),9}};if(fixed) {want.push_back({city_of(62),9});want.push_back({city_of(127),9});}
    check(corps_given==want && regs_out.r[BP]==frame && !regs_out.r[SP],"every city of the table gets its corps",static_cast<unsigned>(corps_given.size()),fixed);
    // 영지 섞기: past its four pushes stands a mark of ours, so that the game's own body never runs here
    static volatile uint8_t dealt;dealt=0;Code past{thunks+3400};past.put({0x41,0x5C,0x5F,0x5E,0x5D,0x48,0xB8});past.u64(const_cast<const uint8_t *>(&dealt));past.put({0xC6,0x00,0x01,0xC3});
    const Swap body(GA(GA_62ADC0)+14,thunks+3400);reinterpret_cast<void(__fastcall *)(Obj,Obj,Obj)>(image+GA(GA_62ADC0))(room.data(),room.data(),room.data());
    check(dealt==!fixed,"영지 섞기 is left out while there are new cities",dealt,fixed);
}
// local654 crashed here: the cities of a force, counted by the game (22C410 begins the walk with 225C50 and asks 225E10 for its end), the other
// pair 225BB0 / 225DA0, the areas of a city (335230) and the small functions without unwind data that go from a city number to the city.
static uint64_t __fastcall walk_force(Obj) {return 3;}
static uint64_t __fastcall walk_owner(Obj o) {return o[0x167];}
static uint64_t __fastcall walk_number(Obj o) {return o[0x10];}
static std::vector<uint64_t> ask_walks(const sedit::World &w) {
    static void *lord[40],*dressed[40];lord[12]=reinterpret_cast<void *>(&walk_force);dressed[22]=reinterpret_cast<void *>(&walk_owner);dressed[12]=reinterpret_cast<void *>(&walk_number);
    static uint8_t self[0x200],area[0x98];*reinterpret_cast<void **>(self)=lord;
    std::vector<uint64_t> v;std::vector<std::pair<Obj,Obj>> was;
    auto dress=[&](Obj o) {for(const auto &p:was)if(p.first==o)return;was.push_back({o,pointer(o,0)});*reinterpret_cast<void **>(o)=dressed;o[0x167]=o[0x4E]==7 || o[0x4E]>=62?3:0;};
    for(unsigned n=0;n<sedit::FirstGate;++n)dress(pointer(w.root,sedit::off::CityTable+n*8));
    for(unsigned n=62;n<128;++n)if(sedit::base_at(w,n) && table.of(n)==base_ext::City)dress(sedit::base_at(w,n));
    struct Walk {void **vt;Obj *at,*end;uint64_t n;uint64_t more[4];} a={},b={};
    using Make=Walk *(__fastcall *)(Obj,Walk *);
    reinterpret_cast<Make>(image+0x225E10)(self,&a);
    void *&filter=a.vt[1];static void *seen;if(!seen) {DWORD o;VirtualProtect(a.vt,16,PAGE_READWRITE,&o);seen=image+(reinterpret_cast<uintptr_t>(filter)&0xFFFFFFF);filter=seen;}
    reinterpret_cast<Make>(image+0x225C50)(self,&b);
    v.push_back(a.at==b.end);v.push_back(static_cast<uint64_t>(a.at-reinterpret_cast<Obj *>(w.root+sedit::off::CityTable)));
    reinterpret_cast<Make>(image+0x225DA0)(self,&b);v.push_back(b.at==a.at && b.end==a.at);
    v.push_back(a.at==b.end?reinterpret_cast<unsigned(__fastcall *)(Obj)>(image+0x22C410)(self):999u);
    for(unsigned n=0;n<256;++n) {
        area[0x34]=area[0x35]=static_cast<uint8_t>(n);sedit::field<uint16_t>(area,0x1A)=static_cast<uint16_t>(n);uint64_t pair[2]={};Walk f={};f.n=n;Obj one=area;
        for(unsigned rva:{0x40060u,0x22C290u})v.push_back(reinterpret_cast<uint64_t(__fastcall *)(Obj)>(image+rva)(area));
        for(unsigned rva:{0x346B30u,0x34BA70u}) {reinterpret_cast<void(__fastcall *)(uint64_t *,Obj)>(image+rva)(pair,area);v.push_back(pair[1]-0x1A);}
        for(unsigned rva:{0x357D60u,0x35DFE0u})v.push_back(n?reinterpret_cast<uint64_t(__fastcall *)(Obj)>(image+rva)(area)-0x12:0);
        v.push_back(reinterpret_cast<uint64_t(__fastcall *)(Walk *,Obj *)>(image+0x335230)(&f,&one));
    }
    for(const auto &p:was)*reinterpret_cast<Obj *>(p.first)=p.second;
    return v;
}
static void *gate_pool_hook,*city_pool_hook,*model_pool_hook;static std::vector<std::string> pools;static uint64_t pool_limit=999;
static unsigned char __fastcall fake_pool(Obj p,uint64_t n,Obj,char) {pools.push_back(std::to_string((p-big.data())/0x90)+":"+std::to_string(n));return n<=pool_limit;}
static void *raid_force_hook,*raid_trait_hook;static unsigned raid_answer=46;
static unsigned __fastcall fake_raid_force(Obj) {return raid_answer;}
static int __fastcall fake_raid_trait(Obj,int trait,int) {return trait==0x54;}
static void *opening_hook;static Obj opened[2];static void __fastcall fake_opening(Obj,Obj home,Obj scene,Obj) {opened[0]=home;opened[1]=scene;}
static void *grow_hook;static int grow_answer;static int __fastcall fake_grow(Obj) {return grow_answer;}
static int call_span(const char *,uint32_t,uint32_t original,void *to,void **next,uint32_t) {
    if(original==GA(GA_27B4B0)) {grow_hook=to;*next=reinterpret_cast<void *>(&fake_grow);return 50;}
    if(original==GA(GA_1C45B0)) {city_pool_hook=to;*next=reinterpret_cast<void *>(&fake_pool);return 50;}
    if(original==GA(GA_1C4810) || original==GA(GA_1C4230)) {(original==GA(GA_1C4810)?gate_pool_hook:model_pool_hook)=to;*next=reinterpret_cast<void *>(&fake_pool);}
    else if(original==GA(GA_2AAC40)) {raid_force_hook=to;*next=reinterpret_cast<void *>(&fake_raid_force);}
    else if(original==GA(GA_4215E0)) {opening_hook=to;*next=reinterpret_cast<void *>(&fake_opening);}
    else if(original==GA(GA_2CAF30)) {raid_trait_hook=to;*next=reinterpret_cast<void *>(&fake_raid_trait);}
    else if(original==GA(GA_3F90E0)) {alloc_hook=to;*next=reinterpret_cast<void *>(&fake_alloc);}
    else if(original==GA(GA_31C800)) {make_hook=to;*next=reinterpret_cast<void *>(&fake_make);}
    else if(original==GA(GA_1A0030) || original==GA(GA_1EF050))return 60;
    else if(original==GA(GA_3332D0)) {call_hook=to;*next=reinterpret_cast<void *>(&fake_register);}else {if(original==GA(GA_1C7390))take_hook=to;*next=nullptr;}
    return 50;
}
static int vtable_span(const char *,uint32_t,uint32_t original,void *to,void **next,uint32_t) {vtable_hook=original==GA(GA_1C9630)?to:nullptr;*next=nullptr;return 51;}
static void exit_thunk(unsigned at,uint8_t which) {   // keeps every register, then the capture thunk of the fixture
    Code c{thunks+at};c.put({0x50,0x48,0xB8});c.u64(const_cast<const uint8_t *>(&side));c.put({0xC6,0x00,which,0x58});c.jump(thunks+2048);
}
static void exit_at(unsigned rva,unsigned which) {Code c{image+rva};c.jump(thunks+(which==1?3072:3136));}
static Back go(unsigned rva) {side=0;run(rva);return Back{side,regs_out.r[R14],regs_out.r[CX],regs_out.r[DX],regs_out.r[AX]};}
static bool equal(const Back &a,const Back &b) {return a.exit==b.exit && a.r14==b.r14 && a.cx==b.cx && a.dx==b.dx && a.ax==b.ax;}
static uint8_t to_obj[0x80];
static void number(uint8_t *o,unsigned n) {const uint16_t v=static_cast<uint16_t>(n);memcpy(o+0x4E,&v,2);}
// baseid-45: the land of every new city was under city 51 (242340 cuts the number), an officer in one had city 0's name (233700), and all of them
// shared one report row (342720). Answers by number: area +35h after 242340, 233700 minus the city table's own answer, the report row.
static std::vector<uint64_t> ask_lands() {
    static uint8_t area[0x98],who[0x200],town[0x80],row[24],keep[14];std::vector<uint64_t> v;
    const Obj body=image+GA(GA_342720)+5;memcpy(keep,body,14);exit_at(GA(GA_342720)+5,1);
    for(unsigned n=0;n<128;++n) {
        area[0x35]=0;reinterpret_cast<void(__fastcall *)(Obj,unsigned)>(image+GA(GA_242340))(area,n);v.push_back(area[0x35]);
        sedit::field<uint16_t>(who,0xE4)=static_cast<uint16_t>(n);v.push_back(n<62 || (group_in[Cities] && data->troop[n]==2)?reinterpret_cast<uint64_t(__fastcall *)(Obj)>(image+GA(GA_233700))(who):0);   // the other places are troops
        number(town,n);in.r[CX]=reinterpret_cast<uint64_t>(row);in.r[DX]=reinterpret_cast<uint64_t>(town);const Back b=go(GA(GA_342720));
        v.push_back(b.exit==1 && b.dx==reinterpret_cast<uint64_t>(town)?b.cx-reinterpret_cast<uint64_t>(row):~0ull);
    }
    memcpy(body,keep,14);return v;
}
// cityedit1226-1: the city list of the game's own 도시 편집 (ESC, 617370) leaves out the tribes' castles 47..51 and takes every other number. Runs its test
// of one city as it is: exit 1 = into the list, 2 = left out (and its force into another list). A new city was left out: its "above 33h" asked "is it a city".
static std::vector<uint64_t> ask_edit_list(const sedit::World &w) {
    std::vector<uint64_t> v;Obj one=nullptr;uint8_t keep[2][16];const Obj in_list=image+GA(GA_617370)+0x128,left_out=image+GA(GA_617370)+0x10B;
    memcpy(keep[0],in_list,16);memcpy(keep[1],left_out,16);exit_at(GA(GA_617370)+0x128,1);exit_at(GA(GA_617370)+0x10B,2);
    const Obj first=*reinterpret_cast<Obj *>(w.root+sedit::off::CityTable);
    for(unsigned n=0;n<128;++n) {
        if(n>=52 && !(sedit::new_city(n) && sedit::base_at(w,n))) {v.push_back(0);continue;}
        one=n<52?first+n*0x168:city_object(n);prepare_site(0,0);in.r[DI]=reinterpret_cast<uint64_t>(&one);v.push_back(go(GA(GA_617370)+0xF1).exit);
    }
    memcpy(in_list,keep[0],16);memcpy(left_out,keep[1],16);return v;
}
// The whole loop of 617370 from its first line: which numbers it puts into the list (1) and which it leaves out (2). It walks the city table, asks "in use"
// (331780) and then the test above; the list itself is not made here.
static std::vector<unsigned> walk_edit_list(const sedit::World &w) {
    static void *lives[40];lives[3]=reinterpret_cast<void *>(+[](Obj o)->int {return o[0x4E]!=0;});std::vector<std::pair<Obj,Obj>> was;   // the original cities of this world have no class table
    for(unsigned n=0;n<sedit::FirstGate;++n) {const Obj o=pointer(w.root,sedit::off::CityTable+n*8);if(o && !pointer(o,0)) {was.push_back({o,nullptr});*reinterpret_cast<void **>(o)=lives;}}
    std::vector<unsigned> v(128,0);const unsigned f=GA(GA_617370);uint8_t keep[3][16];const unsigned out[3]={f+0x128,f+0x10B,f+0x19B};
    for(unsigned i=0;i<3;++i) {memcpy(keep[i],image+out[i],16);}
    exit_at(out[0],1);exit_at(out[1],2);exit_at(out[2],1);
    unsigned from=f+0xBE;uint64_t at=0;
    for(unsigned step=0;step<400;++step) {
        prepare_site(0,0);in.r[DI]=at;const Back b=go(from);const uint64_t now=regs_out.r[DI];
        if(b.exit==1 && now==regs_out.r[AX])break;   // the end of the table: rdi == rax at +19B
        const Obj o=*reinterpret_cast<Obj *>(now);unsigned n=0;memcpy(&n,o+0x4E,2);if(n<128)v[n]=static_cast<unsigned>(b.exit);
        at=now;from=f+0x181;
    }
    for(unsigned i=0;i<3;++i)memcpy(image+out[i],keep[i],16);
    for(const auto &o:was)*reinterpret_cast<Obj *>(o.first)=o.second;
    return v;
}
static unsigned edit_list_wrong(const std::vector<uint64_t> &v) {   // the first number with the wrong answer, 0 = none
    for(unsigned n=1;n<128;++n)if(v[n] && v[n]!=(n>=47 && n<=51?2u:1u))return n;
    return 0;
}
static Back link(unsigned b,uint64_t wall) {prepare_site(0,0);in.r[R15]=base(building)+b*0x20;in.r[R14]=base(gate);in.r[R12]=wall;return go(GA(GA_333450)+0x137);}
static Back distance(unsigned a,unsigned b) {prepare_site(0,0);number(to_obj,b);in.r[CX]=a*61;in.r[DX]=reinterpret_cast<uint64_t>(to_obj);return go(GA(GA_2AEC00)+0x32);}
// The game's base list as 32E3B0 walks it: world +80 -> slot number, slot table -> first node {object, next}. Cells read from its own code.
static struct Node {uint8_t *object;Node *next;} nodes[2];static Node *slots[1]={nodes};static uint32_t list_slot;static uint8_t listed[2][0x80];
static Obj global(unsigned at) {int rel;memcpy(&rel,image+GA(GA_32E3B0)+at+3,4);return image+GA(GA_32E3B0)+at+7+rel;}
static void give_list(Obj w) {
    number(listed[0],1);number(listed[1],61);nodes[0]={listed[0],&nodes[1]};nodes[1]={listed[1],nullptr};
    *reinterpret_cast<uint64_t *>(global(0x2E))=1;*reinterpret_cast<Node ***>(global(0x1F))=slots;
    {int rel;memcpy(&rel,image+GA(GA_32E3B0)+0x40,4);*reinterpret_cast<uint32_t *>(image+GA(GA_32E3B0)+0x44+rel)=1;}
    *reinterpret_cast<uint32_t **>(w+0x80)=&list_slot;
}
static Obj find(Obj w,unsigned n) {return reinterpret_cast<Obj(__fastcall *)(Obj,unsigned)>(image+GA(GA_32E3B0))(w,n);}
static std::vector<Obj> found;static std::vector<Back> links,pairs;
static const unsigned kPairs[][2]={{1,1},{1,61},{61,1},{61,61},{30,52}};
static std::vector<uint8_t> head_bytes;
static unsigned long long head_hash(bool restore) {
    unsigned long long h=0xcbf29ce484222325ull;
    for(unsigned i=0;i<0xCD;++i)h=(h^(restore && i<base_ext_site::kBaseHead?base_ext_site::kBaseBytes[i]:image[GA(GA_32E3B0)+i]))*0x100000001b3ull;
    return h;
}
static unsigned long long head_before;
static void new_places_before() {
    exit_thunk(3072,1);exit_thunk(3136,2);
    const unsigned link_at=GA(GA_333450),pair_at=GA(GA_2AEC00);
    head_before=head_hash(false);
    unsigned bad=0;check(more_expected(bad),"the mapped EXE holds the expected bytes of the new places",bad);
    exit_at(link_at+0x13C,1);exit_at(link_at+0x15E,2);exit_at(pair_at+0x39,1);exit_at(pair_at+0x47,2);
    {Code c{image+GA(GA_333B40)+6};c.put({0x41,0x5F,0x41,0x5E,0x5F,0xC3});}   // the world clear: the pushes undone, nothing cleared
    give_list(root.data());
    for(unsigned n=0;n<=70;++n)found.push_back(find(root.data(),n));
    for(unsigned b:{1u,52u,61u,62u,200u,3000u})for(uint64_t w:{0ull,1ull})links.push_back(link(b,w));
    for(const auto &p:kPairs) pairs.push_back(distance(p[0],p[1]));
    check(found[1]==listed[0] && found[61]==listed[1] && found[62]==listed[0],"32E3B0 walks the list; a number past 61 falls back to the first base");
    check(links[0].exit==2 && links[1].exit==1 && pairs[0].exit==1,"the original leaves by the known exits");
    check(static_cast<uint32_t>(pairs[0].ax)==static_cast<uint32_t>(1-62),"and computes what the hooks assume");
    static San14LayoutApiV1 api;api=*layout;api.hook_call=&call_span;api.hook_vtable=&vtable_span;api.hook_bytes=&bytes_span;api.hook_span=&plain_span;api.unhook=&bytes_unhook;api.rehook=&bytes_rehook;api.hook_patch=&bytes_patch;api.size=sizeof(api);layout=&api;
    *reinterpret_cast<Obj *>(image+GA(GA_2780F60))=nullptr;   // the hooks go in before the game makes its world
    // exits hide two second-exit bytes from more_expected: the real ones were checked above
    static const unsigned char second[2][3]={{0x4D,0x85,0xF6},{0x48,0x8D,0x05}};
    memcpy(image+link_at+0x15E,second[0],3);memcpy(image+pair_at+0x47,second[1],3);
}
static void old_numbers(const char *when) {
    for(unsigned n=0;n<=70;++n)if(!(data->live && n==62))check(find(root.data(),n)==found[n],when,n);
    unsigned i=0;for(unsigned b:{1u,52u,61u,62u,200u,3000u})for(uint64_t w:{0ull,1ull}) {const Back now=link(b,w);if(!(data->live && b==62))check(now.exit==links[i].exit && now.r14==links[i].r14,when,0x100+b,static_cast<unsigned>(w));++i;}
    i=0;for(const auto &p:kPairs) {check(equal(distance(p[0],p[1]),pairs[i]),when,0x200,i);++i;}
}
static sedit::Op test_gate(unsigned centre,unsigned k=0) {return sedit::base_create_op(62+k,k?0:0x9,centre+k*440,90,344+k);}
static void make_world(unsigned centre) {
    using namespace sedit;big_at=0x90000;world_root=big.data();
    auto put=[&](unsigned where,unsigned id,unsigned size) {Obj o=obj(size);*reinterpret_cast<Obj *>(world_root+where+id*8)=o;return o;};
    Obj area=put(off::AreaTable,344,0x98);field<uint16_t>(area,off::AreaCenter)=static_cast<uint16_t>(centre);field<uint8_t>(area,off::AreaHomeBase)=7;
    unsigned n[6];const unsigned c=hex_neighbors(centre,n);
    Obj h=put(off::HexTable,centre,0x40);field<uint16_t>(h,off::HexArea)=344;field<uint8_t>(h,off::HexTerrain)=17;
    for(unsigned k=0;k<c;++k) {h=put(off::HexTable,n[k],0x40);field<uint16_t>(h,off::HexArea)=2;field<uint8_t>(h,off::HexTerrain)=1;}
    Obj town=put(off::CityTable,7,0x168);field<uint8_t>(town,off::BaseCorps)=4;
    Obj home=put(off::BuildingTable,7,0x20);field<uint8_t>(home,off::BuildingType)=1;field<uint8_t>(home,off::BuildingOwner)=3;
    put(off::BuildingTable,62,0x20);
    for(unsigned k=1;k<kNewGates;++k) {   // areas 345.. with a gate centre each, two rows apart
        Obj b=put(off::AreaTable,344+k,0x98);field<uint16_t>(b,off::AreaCenter)=static_cast<uint16_t>(centre+k*440);field<uint8_t>(b,off::AreaHomeBase)=7;
        h=put(off::HexTable,centre+k*440,0x40);field<uint16_t>(h,off::HexArea)=static_cast<uint16_t>(344+k);field<uint8_t>(h,off::HexTerrain)=17;
        put(off::BuildingTable,62+k,0x20);
    }
}
static void new_places_after() {
    using namespace sedit;
    const unsigned link_at=GA(GA_333450),pair_at=GA(GA_2AEC00);
#ifndef NO_RUNTIME_LOG
    check(ready() && call_hook && vtable_hook && take_hook,"every new hook is in",more_installed());
#else
    check(ready() && call_hook && !vtable_hook && take_hook,"every new hook is in (ships1226: the public DLL gives the ships' models too), the watcher of the gate model is not",more_installed());
#endif
#ifndef NO_RUNTIME_LOG
    check(std::find(lines.begin(),lines.end(),"scenario_editor_base_hooks 7 FF")!=lines.end(),"hook line");
#else
    check(std::find(lines.begin(),lines.end(),"scenario_editor_base_hooks 7 FE")!=lines.end(),"hook line, without the watcher of the gate model");
#endif
    for(unsigned i=0;i+1<MoreCount;++i) {const Obj e=relay+kMoreAt+(i+1)*kMoreStub;bool room=true;for(Obj q=e-8;q<e;++q)room=room && !*q;check(room,"a new relay stays inside its slot",i);}
    check(base_ext_site::ours(image,GA(GA_32E3B0),base_ext_site::kBaseHead) && head_hash(true)==head_before && head_hash(false)!=head_before,"path_fast reads the original head of 32E3B0 back");
    exit_at(link_at+0x15E,2);exit_at(pair_at+0x47,2);
    old_numbers("no new base: original");
    // the original list functions are stand-ins here; constructor and destructor are the game's own
    {Code a{image+GA(GA_3212B0)};a.jump(reinterpret_cast<void *>(&fake_gates));Code b{image+GA(GA_321180)};b.jump(reinterpret_cast<void *>(&fake_bases));}
    const unsigned centre=220*80+80;
    // the world: a little larger, the longer gate table behind it, the table places in before its pointer is stored
    check(wide_listed && alloc_hook && make_hook && !wide_count(Tables) && !wide_rest(),"every place is listed and original",wide_count(Tables),wide_rest());
    const auto give=[&] {*reinterpret_cast<Obj *>(image+GA(GA_2780F60))=big.data();*reinterpret_cast<uint64_t *>(big.data()+off::ArmyTable)=0x10000000;};
    fake_make(big.data());give();const std::vector<uint64_t> was=ask_game();
    check(was[62]==(27u<<16|1) && was[61]==(6u<<16|10) && was[kKind+503+11]==0 && was[kName+11]==was[kName] && was[kTroop+1]==1,"the game's code answers as assumed");
    {EditSet set;set.ops.push_back(test_gate(centre));make_world(centre);create(game_world(),set,true);check(made.empty() && lines.back().rfind("scenario_editor_base_create 1073E ",0)==0,"a world of the original size gets no gate");}
    steps.clear();Obj room=reinterpret_cast<AllocFn>(alloc_hook)(0x40);check(steps.back()=="alloc" && !grown_block,"another allocation keeps its size");
    reinterpret_cast<WorldMakeFn>(make_hook)(room);check(!wide_world && !wide_count(Tables),"a block of another size is not used");
    room=reinterpret_cast<AllocFn>(alloc_hook)(kWorldSize);memset(room+kWorldSize,0xCC,kWorldMore);
    check(steps.back()=="alloc more" && reinterpret_cast<WorldMakeFn>(make_hook)(room)==room && wide_count(Tables)==kTables && !wide_rest() && wide_slot(10)==gates.data()+10*0xC0 && wide_slot(11)==gates.data() && wide_city(200)==wide_city(0),"the longer tables stand behind the world",wide_count(Tables));
    give();check(ask_game()==was,"with the longer table the game answers the same");
    make_world(centre);fake_make(big.data());const World w=game_world();
    static Obj vt[4];{static const uint8_t code[]={0xB8,1,0,0,0,0xC3};memcpy(thunks+3200,code,sizeof(code));vt[3]=thunks+3200;}   // an object that is alive
    *reinterpret_cast<Obj *>(building_slot(w,62))=reinterpret_cast<Obj>(vt);
    {   // a troop 1 on the map, and a place another mod changed
        static Obj troop[1];troop[0]=reinterpret_cast<Obj>(vt);
        *reinterpret_cast<Obj *>(big.data()+off::ArmyTable+8)=reinterpret_cast<Obj>(troop);
        check(wide_set(some_gates(1))==2 && !wide_rest() && !data->wide && !data->troop[62],"troop 1 on the map: the checks stay original");*reinterpret_cast<Obj *>(big.data()+off::ArmyTable+8)=nullptr;
        unsigned k=0;while(wide_sites[k].kind!=Class)++k;const WideSite &s=wide_sites[k];image[GA(s.id)+s.at]^=1;const unsigned got=wide_set(some_gates(1));image[GA(s.id)+s.at]^=1;
        check(got==1 && !wide_rest() && !data->wide && wide_slot(11)==gates.data() && ask_game()==was,"a changed place: all of them stay original",got,wide_rest());
    }
    EditSet set,saved;set.ops.push_back(test_gate(centre));
    for(unsigned round=0;round<2;++round) {   // a second game after the first was cleared
        give();const bool fresh=round==0;
        create(w,fresh?set:saved,fresh);
        Obj g=gate_object(62);
        check(data->live==1 && made.size()==1 && data->base[62]==reinterpret_cast<uint64_t>(g) && table.is_ext(62) && table.of(62)==base_ext::Gate,"one new gate",round);
        check(ext_gate_first==reinterpret_cast<uintptr_t>(g) && field<uint16_t>(g,BaseNumber)==62 && g[off::GateNumber]==0xB && g[BaseAdjacent]==7,"its numbers",round);
        check(g[off::BaseCorps]==4 && field<uint32_t>(g,off::BaseTroops)==(fresh?NewGateTroops:1234u),"the home city's corps; a load takes the words of the marker",round);
        {
            unsigned x=0,y=0;wide_count(Gates,1,&x);wide_count(Bases,1,&y);check(data->wide && !x && !y && !wide_count(Cities) && wide_count(Tables)==kTables,"every place lets 62 through, no city place is touched",x,y);
            const std::vector<uint64_t> now=ask_game();unsigned other=0;
            for(unsigned i=0;i<now.size();++i)if(i!=62 && i!=kKind+503+11 && i!=kName+11 && i!=kTroop+1 && i!=kKind+3*503+1)other+=now[i]!=was[i];
            check(now[62]==(6u<<16|11) && now[kKind+503+11]==62 && now[kName+11]==reinterpret_cast<uint64_t>(g)+0x1A && now[kTroop+1]==0 && !other,"place 62 is the gate, slot 11 its name, troop 1 is passed over; the rest is the original",other,round);
        }
        set_world(true);
        check(find(w.root,62)==g && find(root.data(),62)==g,"32E3B0 finds it");old_numbers("a new base: old numbers keep the original");
        {const Back b=link(62,0),c=link(62,1);check(b.exit==2 && c.exit==1 && b.r14==reinterpret_cast<uint64_t>(g) && c.r14==b.r14,"building 62 is linked to it");}
        check(distance(62,1).exit==2 && distance(1,62).exit==2 && distance(255,255).exit==2,"no table row is read for it");
        give();
        steps.clear();check(reinterpret_cast<WorldStep>(call_hook)(w.root,round==0)==5 && steps==std::vector<std::string>({"gates","bases",fresh?"original new":"original load"}),"listed before the original step");
#ifndef NO_RUNTIME_LOG
        log_bases();check(lines[lines.size()-3]=="scenario_editor_base_state 304033E 10000" && lines[lines.size()-2].rfind("scenario_editor_base_values ",0)==0,"state line");
#endif
        if(fresh) {field<uint32_t>(g,off::BaseTroops)=1234;EditSet mark=set;keep_state(mark);keep_state(mark);saved=mark;check(mark.ops.size()==17 && mark.ops[1].kind==OpKind::BaseState,"the marker keeps the gate once",static_cast<unsigned>(mark.ops.size()));}
        reinterpret_cast<WorldClearFn>(image+GA(GA_333B40))(w.root);
        check(!data->wide && !wide_rest() && wide_count(Tables)==kTables && ask_game()==was,"the checks are the original's again",wide_rest(),round);
        check(!data->live && !data->base[62] && made.empty() && !table.on && !ext_gate_first,"gone with the world",round);
        *reinterpret_cast<Obj *>(image+GA(GA_2780F60))=world_root;
        check(*reinterpret_cast<Obj *>(g)==image+(0x1413A9C30ull-0x140000000ull) && !field<uint16_t>(g,BaseNumber) && !reinterpret_cast<int(__fastcall *)(Obj)>(image+GA(GA_331780))(g),"a late reader finds a dead gate, not a hole (crash 33178C)",round);set_world(true);
        old_numbers("after the clear: original");
        steps.clear();reinterpret_cast<WorldStep>(call_hook)(w.root,1);check(steps.size()==1,"nothing is listed without a new base");
        if(!round) {   // baseid-38: city 30 stands somewhere else (its row and its column leave the distance table), city 7 is out of use
            edit::current.ops={base_void_op(30,7,0),base_found_op(30,7,344)};mark_resettled(edit::current.ops);
            const Back a=distance(30,52),b=distance(52,30),c=distance(1,61);
            check(data->far_any && a.exit==2 && b.exit==2 && c.exit==1 && equal(c,pairs[1]),"a resettled number is searched, the others read the table");
            check(a.cx==30*61 && a.dx==reinterpret_cast<uint64_t>(to_obj),"the search gets its values");
            {   // baseid-46: the raids of an ended tribe are bandits'
                const auto force=[&](unsigned f){raid_answer=f;return reinterpret_cast<unsigned(__fastcall *)(Obj)>(raid_force_hook)(nullptr);};
                const auto trait=[&](int t){return reinterpret_cast<int(__fastcall *)(Obj,int,int)>(raid_trait_hook)(nullptr,t,1);};
                check(force(46)==46 && force(50)==50 && !trait(0x53) && trait(0x54)==1 && !trait(0x57),"the tribes raid as in the original");
                const std::vector<Op> before=edit::current.ops;edit::current.ops.push_back(Op{OpKind::ForceExtinct,46,0,0});mark_resettled(edit::current.ops);
                check(force(46)==0x33 && force(47)==47 && force(0x33)==0x33 && trait(0x53)==1 && !trait(0x55),"an ended tribe raids no more");
                tribes::moved=48;check(force(48)==0x33 && force(47)==47 && force(50)==50 && trait(0x55)==1 && !trait(0x56),"a tribe set down elsewhere raids no city of its old land");tribes::moved=0;
                check(force(48)==48 && !trait(0x55),"and raids again when it is not");
                edit::current.ops=before;mark_resettled(edit::current.ops);check(force(46)==46,"without the edit: the original");
            }
            field<uint8_t>(base_slot(w,7),BaseDead)=1;const size_t at=lines.size();reinterpret_cast<WorldStep>(call_hook)(w.root,1);
            check(lines.size()==at+1 && lines.back()=="scenario_editor_base_void_lists 1 0","the base out of use leaves the list");
            field<uint8_t>(base_slot(w,7),BaseDead)=0;edit::current.ops.clear();reinterpret_cast<WorldStep>(call_hook)(w.root,1);
            check(!data->far_any && lines.size()==at+1 && distance(30,52).exit==1,"no such edit: the original");steps.clear();
        }
        check(noted==round+1,"the area's direction is put back by the editor");
    }
    give();{EditSet wrong;wrong.ops.push_back(test_gate(centre+3));create(w,wrong,true);check(!data->live && made.empty() && lines.back().rfind("scenario_editor_base_create 1023E ",0)==0,"a wrong centre makes nothing");}
    reinterpret_cast<WorldClearFn>(image+GA(GA_333B40))(w.root);
    // baseid-29: n gates (user 2026-12-18 「관문 상한을 40개로 하자」): places 62..61+n, kind 6 slots 11..10+n, their names, troops 1..n passed over
    for(unsigned many:{2u,17u,kNewGates}) {
        make_world(centre);fake_make(big.data());give();
        for(unsigned k=0;k<kNewGates;++k)*reinterpret_cast<Obj *>(building_slot(w,62+k))=reinterpret_cast<Obj>(vt);
        EditSet all;for(unsigned k=many;k--;)all.ops.push_back(test_gate(centre,k));   // the order of the ops does not matter
        for(const Op &o:place_name_ops(345,L"가나다라"))all.ops.push_back(o);
        create(w,all,true);
        if(made.size()!=many)for(size_t q=lines.size()>6?lines.size()-6:0;q<lines.size();++q)printf("LINE %s\n",lines[q].c_str());
        check(made.size()==many && data->wide==many && new_gates()==many && [&]{unsigned x=0;wide_count(Gates,many,&x);return !x;}() && !wide_count(Cities),"n gates are made and every place lets them through",static_cast<unsigned>(made.size()));
        const std::vector<uint64_t> now=ask_game();unsigned other=0,bad_gate=0;
        for(unsigned k=0;k<many;++k) {
            bad_gate+=now[62+k]!=(6u<<16|(11+k)) || now[kKind+503+11+k]!=62+k || now[kTroop+1+k]!=0;
            if(11+k<=13)bad_gate+=now[kName+11+k]!=reinterpret_cast<uint64_t>(gate_object(62+k))+0x1A;
        }
        for(unsigned i=0;i<now.size();++i) {
            const bool ours=(i>=62 && i<62+many) || (i>=kKind+503+11 && i<kKind+503+11+many) || (i>=kName+11 && i<kName+11+many && i<kTroop) || (i>=kTroop+1 && i<kTroop+1+many) || (i>=kKind+3*503+1 && i<kKind+3*503+1+many);
            if(!ours)other+=now[i]!=was[i];
        }
        check(!bad_gate && !other,"the game answers for every new gate and as before for the rest",bad_gate,other);
        check(field<uint16_t>(gate_object(63),off::BaseName)==L'가' && field<uint16_t>(gate_object(63),off::BaseName+4)==L'다' && field<uint16_t>(gate_object(63),off::BaseName+6)==L'라' && !field<uint16_t>(gate_object(63),off::BaseName+8),"a gate takes its area's new name");
        {   // the 62 distances of 6BD530 are ours now, long enough for every number, and its clear loop reaches them all
            bool near_ok=true;for(const WideSite &s:wide_sites)if(s.kind==Near) {int rel;memcpy(&rel,image+GA(s.id)+s.at+3,4);near_ok=near_ok && image+GA(s.id)+s.at+7+rel==reinterpret_cast<Obj>(data->per_base);}
            check(near_ok,"every user of the distance table reads the longer one");
            uint8_t code[64];Code c{code};c.put({0x41,0x56,0x45,0x33,0xF6,0x33,0xC0,0x48,0xB9});c.u64(data->per_base);
            const Obj loop=c.at;c.put({0x4C,0x89,0x34,0x81,0x90,0x48,0x83,0xC0,0x02,0x48,0x83,0xF8,0x7C});c.put({0x7C,static_cast<unsigned char>(loop-(c.at+2))});c.put({0x41,0x5E,0xC3});
            check(!memcmp(code+(loop-code),image+GA(GA_6BD530)+0x48,5),"the clear step in the game");
            for(unsigned i=0;i<256;++i)data->per_base[i]=7;
            memcpy(thunks+3300,code,sizeof(code));reinterpret_cast<void(__fastcall *)()>(thunks+3300)();
            unsigned zero=0;while(zero<256 && !data->per_base[zero])++zero;
            check(zero>=128,"the clear covers numbers 0..127",zero);
        }
        {static Obj troop[1];troop[0]=reinterpret_cast<Obj>(vt);wide_set(Standing{});*reinterpret_cast<Obj *>(big.data()+off::ArmyTable+8*many)=reinterpret_cast<Obj>(troop);
         check(wide_set(some_gates(many))==2 && !wide_rest(),"troop n on the map: refused");*reinterpret_cast<Obj *>(big.data()+off::ArmyTable+8*many)=nullptr;}
        reinterpret_cast<WorldClearFn>(image+GA(GA_333B40))(w.root);
        check(!data->wide && !wide_rest() && made.empty() && ask_game()==was,"all gone with the world",wide_rest(),many);
    }
    {   // number 63 cannot be made (its centre is another cell): 64 behind the gap is not made either
        make_world(centre);give();EditSet gap;gap.ops={test_gate(centre),base_create_op(63,0,centre+1,0,345),test_gate(centre,2)};
        for(unsigned k=0;k<3;++k)*reinterpret_cast<Obj *>(building_slot(w,62+k))=reinterpret_cast<Obj>(vt);
        create(w,gap,true);
        check(made.size()==1 && data->wide==1 && !data->base[64] && !field<uint8_t>(building_slot(w,64),off::BuildingType) && !table.is_ext(64),"a gap ends the new gates",static_cast<unsigned>(made.size()));
    }
    reinterpret_cast<WorldClearFn>(image+GA(GA_333B40))(w.root);
    {   // baseid-31: the gates of a session go and come back around an edit; one less, so the last takes another number
        make_world(centre);give();for(unsigned k=0;k<3;++k)*reinterpret_cast<Obj *>(building_slot(w,62+k))=reinterpret_cast<Obj>(vt);
        {Code a{image+GA(GA_3214C0)};a.jump(reinterpret_cast<void *>(&fake_buildings));}
        EditSet plan;plan.ops={test_gate(centre),test_gate(centre,1),test_gate(centre,2)};
        for(const Op &o:place_name_ops(PlaceBase|64,L"삼관"))plan.ops.push_back(o);
        plan.ops.push_back({OpKind::BaseFieldSet,64,BaseFieldTroops,777});plan.ops.push_back({OpKind::BaseFieldSet,63,BaseFieldTroops,555});
        create(w,plan,true);
        check(made.size()==3 && field<uint32_t>(gate_object(64),off::BaseTroops)==777 && field<uint32_t>(gate_object(62),off::BaseTroops)==NewGateTroops,"a new game gives the gates their edited numbers");
        {   // te1222: a gate to nobody and back, the numbers those of a new game of the same list each time (64 has 777 written, 62 the first ones)
            const auto numbers=[](unsigned n){Obj g=gate_object(n);return std::vector<unsigned>{field<uint32_t>(g,off::BaseTroops),field<uint8_t>(g,off::BaseMorale),g[off::BaseCorps]};};
            for(const unsigned n:{62u,64u}) {
                const auto had=numbers(n);std::vector<Op> freed=plan.ops;freed.push_back({OpKind::GateFree,n,0,1});
                check(gate_values(w,n,freed) && numbers(n)==std::vector<unsigned>{n==64?777u:0u,0u,0u} && !building_slot(w,n)[off::BuildingOwner],"to nobody: empty, but for what the edits write",numbers(n)[0],n);
                const auto live=numbers(n);gates_down(w);check(!gates_up(w,freed) && numbers(n)==live,"the same as made from the list",numbers(n)[0],n);
                check(gate_values(w,n,plan.ops) && numbers(n)==had && building_slot(w,n)[off::BuildingOwner]==building_at(w,sedit::area_city(w,made[n-62].op.c))[off::BuildingOwner],"and back to its city",numbers(n)[0],n);
            }
            check(!gate_values(w,70,plan.ops),"a gate that does not stand");
        }
        static uint8_t resident_bytes[0x200];field<uint16_t>(resident_bytes,off::PersonNumber)=5;for(const unsigned at:{off::PersonTable,off::PersonNumbers})*reinterpret_cast<uint8_t **>(w.root+at+5*8)=resident_bytes;
        uint8_t *kept_one=person_num(w,5);if(kept_one) {field<uint16_t>(kept_one,off::PersonLocation)=64;field<uint16_t>(kept_one,off::PersonHome)=64;}
        shown.clear();gates_down(w);
        check(!data->live && !data->wide && made.empty() && ask_game()==was && !building_slot(w,62)[off::BuildingType] && !building_slot(w,64)[off::BuildingType] && shown.size()==3,"down: the game is the original's",static_cast<unsigned>(shown.size()));
        drop_gate_ops(plan.ops,63,7);check(compact_gates(plan.ops)==1,"64 is 63 now");
        field<uint8_t>(base_at(w,7),off::BaseCorps)=9;building_at(w,7)[off::BuildingOwner]=5;
        shown.clear();listed_buildings=0;
        const unsigned why=gates_up(w,plan.ops);
        const Obj g=gate_object(63);
        check(!why && data->live && data->wide==2 && made.size()==2 && listed_buildings==2 && shown.size()==4,"up: two gates stand",why,listed_buildings);
        check(field<uint32_t>(g,off::BaseTroops)==777 && field<uint16_t>(g,off::BaseName)==L'삼' && g[off::BaseCorps]==9 && building_slot(w,63)[off::BuildingOwner]==5 && field<uint16_t>(building_slot(w,63),off::BuildingCell)==centre+880,"with name, numbers, owner and cell");
        check(field<uint16_t>(hex_at(w,centre),off::HexFacility)==62 && field<uint16_t>(hex_at(w,centre+880),off::HexFacility)==63 && !field<uint16_t>(hex_at(w,centre+440),off::HexFacility),"their cells carry the numbers");
        check(kept_one && field<uint16_t>(kept_one,off::PersonLocation)==63 && field<uint16_t>(kept_one,off::PersonHome)==63,"the officer stays with his gate under its new number");
        if(kept_one)field<uint16_t>(kept_one,off::PersonLocation)=field<uint16_t>(kept_one,off::PersonHome)=0;
        check(gates_up(w,plan.ops)==BaseCreateTaken,"never twice");
        field<uint8_t>(base_at(w,7),off::BaseCorps)=2;gates_follow(w);check(g[off::BaseCorps]==2,"they follow the home city");
        gates_down(w);check(!field<uint16_t>(hex_at(w,centre),off::HexFacility) && !field<uint16_t>(hex_at(w,centre+880),off::HexFacility) && ask_game()==was,"down again");
        check(!gates_up(w,{}) && !data->live,"no gate in the list: nothing to do");
        check(!gates_up(w,plan.ops) && data->wide==2,"and up again");
        reinterpret_cast<WorldClearFn>(image+GA(GA_333B40))(w.root);check(made.empty() && ask_game()==was,"gone with the world");
    }
    {   // baseid-42: two new cities, 127 and 126, and a gate. The game's own functions answer for them, every old number as before
        const auto ask_bases=[&] {   // number -> base (343D20 kind 5: the city's name), officer place -> kind and number
            std::vector<uint64_t> v=ask_game();for(unsigned n=0;n<=255;++n)v.push_back(reinterpret_cast<uint64_t(__fastcall *)(int,int)>(image+GA(GA_343D20))(5,static_cast<int>(n)));return v;};
        const unsigned kCity=kTroop+501;
        make_world(centre);fake_make(big.data());give();
        {Code a{image+GA(GA_321040)};a.jump(reinterpret_cast<void *>(&fake_cities));}
        for(unsigned b=0;b<FirstGate;++b)if(b!=7) {Obj o=obj(0x168);number(o,b);*reinterpret_cast<Obj *>(world_root+off::CityTable+b*8)=o;}
        Obj home=base_slot(w,7);number(home,7);field<uint32_t>(home,CityCapGold)=4321;home[0xCE]=6;for(unsigned i=0;i<kCityRows;++i)wide_city(i)=pointer(w.root,off::CityTable+(i<FirstGate?i:0)*8);
        {   // baseid-131: the opening camera. 13 is the city scenario 3 names; the user took it away and the game ended in 4214CC
            static float model[sedit::LastCity+1][12];std::vector<std::pair<Obj *,Obj>> kept;
            const auto stand=[&](unsigned n,float x,float z){Obj *slot=reinterpret_cast<Obj *>(base_slot(w,n)+0x158);kept.push_back({slot,*slot});model[n][4]=x;model[n][6]=z;*slot=reinterpret_cast<Obj>(model[n]);};
            for(unsigned n=1;n<=51;++n)stand(n,n*10.0f,0);
            const std::vector<Op> before=edit::current.ops;
            const auto open=[&](Obj home,Obj scene){opened[0]=opened[1]=nullptr;reinterpret_cast<void(__fastcall *)(Obj,Obj,Obj,Obj)>(opening_hook)(nullptr,home,scene,nullptr);};
            const auto went=[&](unsigned home,unsigned scene){return opened[0]==base_slot(w,home) && opened[1]==(scene?base_slot(w,scene):nullptr);};
            const auto off=[&](unsigned n){*reinterpret_cast<Obj *>(base_slot(w,n)+0x158)=nullptr;};
            open(base_slot(w,5),base_slot(w,13));check(went(5,13),"both cities stand: the original's two");
            open(base_slot(w,5),nullptr);check(went(5,0),"a scenario without a scene");
            off(13);edit::current.ops={base_void_op(13,20,0)};mark_resettled(edit::current.ops);
            open(base_slot(w,5),base_slot(w,13));check(went(5,20),"the scene goes to the city that took the land over");
            off(20);edit::current.ops.push_back(base_void_op(20,22,0));mark_resettled(edit::current.ops);
            open(base_slot(w,5),base_slot(w,13));check(went(5,22),"and on to the next when that one went too");
            open(base_slot(w,13),base_slot(w,13));check(went(22,22),"the ruler's city too");
            off(1);edit::current.ops.clear();mark_resettled(edit::current.ops);
            open(base_slot(w,1),base_slot(w,13));check(opened[0]==base_slot(w,2) && !opened[1],"nothing to follow: a city that stands, no scene");
            static uint8_t fresh_city[0x168];static float fresh_model[12];fresh_model[4]=302.0f;*reinterpret_cast<Obj *>(fresh_city+0x158)=reinterpret_cast<Obj>(fresh_model);
            open(fresh_city,base_slot(w,30));check(went(30,30),"a new city has no row in the camera's table: the nearest original one");
            for(auto i=kept.rbegin();i!=kept.rend();++i)*i->first=i->second;
            edit::current.ops=before;mark_resettled(edit::current.ops);
        }
        for(unsigned n:{126u,127u}) {Obj b=obj(0x20);*reinterpret_cast<Obj *>(w.root+off::BuildingTable+n*8)=b;*reinterpret_cast<Obj *>(b)=reinterpret_cast<Obj>(vt);}
        *reinterpret_cast<Obj *>(building_slot(w,62))=*reinterpret_cast<Obj *>(building_slot(w,7))=reinterpret_cast<Obj>(vt);
        const unsigned at[2]={centre+20,centre+40};
        for(unsigned k=0;k<2;++k) {   // areas 400, 401: a town centre with open ground around it
            Obj a=obj(0x98);*reinterpret_cast<Obj *>(w.root+off::AreaTable+(400+k)*8)=a;*reinterpret_cast<Obj *>(a)=reinterpret_cast<Obj>(vt);field<uint16_t>(a,off::AreaCenter)=static_cast<uint16_t>(at[k]);a[off::AreaHomeBase]=a[off::AreaInitBase]=7;
            for(unsigned i=0;i<7;++i) {Obj h=obj(0x40);*reinterpret_cast<Obj *>(w.root+off::HexTable+(i<6?hex_step(at[k],i):at[k])*8)=h;field<uint16_t>(h,off::HexArea)=static_cast<uint16_t>(400+k);h[off::HexTerrain]=i<6?1:15;}
        }
        const std::vector<uint64_t> old=ask_bases(),walks=ask_walks(w),lands=ask_lands();
        check(lands[51*3]==51 && lands[127*3]==51 && !lands[127*3+2],"the original cuts a city number to 51 and has no row for it",static_cast<unsigned>(lands[127*3]));
        check(walks[0] && walks[1]==52 && walks[2] && walks[3]==1 && walks[4+7*7]==reinterpret_cast<uint64_t>(home),"the walks of the original",static_cast<unsigned>(walks[1]),static_cast<unsigned>(walks[3]));
        {const std::vector<uint64_t> v=ask_edit_list(w);check(!edit_list_wrong(v) && v[1]==1 && v[47]==2,"the original's own city list leaves out the tribes only",edit_list_wrong(v));}
        test_corps_tables(w,false);
        EditSet plan;plan.ops={test_gate(centre)};
        for(unsigned k=0;k<2;++k)for(const Op &o:{area_kind_op(400+k,TerrainCity,63,1),base_stand_op(127-k,400+k),Op{OpKind::BaseFound,127-k,k?127u:7u,400+k},Op{OpKind::AreaBase,400+k,127-k,0}})plan.ops.push_back(o);
        for(unsigned round=0;round<2;++round) {
            create(w,plan,!round);
            Obj c=city_object(127),d=city_object(126);
            check(city_stands(w,127) && city_stands(w,126) && made.size()==1 && data->live && base_at(w,127)==c && base_at(w,126)==d,"two cities and a gate stand",round,static_cast<unsigned>(made.size()));
            unsigned x=0,y=0,z=0;wide_count(Gates,1,&x);wide_count(Bases,1,&y);wide_count(Cities,1,&z);check(!x && !y && !z,"every place is in",x|y<<16,z);
            test_corps_tables(w,true);
            check(field<uint16_t>(c,BaseNumber)==127 && c[0x10]==127 && field<uint32_t>(c,CityCapGold)==4321 && d[0xCE]==6 && c[off::BaseCorps]==home[off::BaseCorps] && wide_city(127)==c && wide_city(125)==wide_city(0) && area_city(w,401)==126,"their numbers, common data and areas",round);
            check(table.of(127)==base_ext::City && table.of(62)==base_ext::Gate && !table.is_ext(125) && !data->city[127] && data->city[62]==2 && !data->known[62] && data->known[125]==2 && data->troop[127]==2 && !data->troop[125],"the tables tell them apart",round);
            const std::vector<uint64_t> now=ask_bases();unsigned other=0,first=0;
            for(unsigned i=0;i<now.size();++i) {
                const bool ours=i==62 || i==126 || i==127 || (i>=kKind && i<kTroop && i!=kName+12 && now[i]!=old[i] && (i==kKind+503+11 || i==kName+11 || i==kKind+126 || i==kKind+127 || i==kKind+3*503+1 || i==kKind+3*503+65 || i==kKind+3*503+66)) || i==kTroop+1 || i==kTroop+65 || i==kTroop+66 || i==kCity+126 || i==kCity+127;
                if(!ours && now[i]!=old[i] && !other++)first=i;
            }
            check(!other,"every other number answers as before",other,first);
            check(now[127]==(5u<<16|127) && now[126]==(5u<<16|126) && now[62]==(6u<<16|11) && now[kKind+127]==127 && now[kTroop+66]==0 && now[kTroop+65]==0 && old[kTroop+66]==66,"officer places 126 and 127 are cities, troops 65 and 66 are passed over",static_cast<unsigned>(now[127]),static_cast<unsigned>(now[kKind+127]));
            check(now[kCity+127]==reinterpret_cast<uint64_t>(c)+0x1A && now[kCity+126]==reinterpret_cast<uint64_t>(d)+0x1A,"the game finds a city by its number");
            {
                const std::vector<uint64_t> t=ask_walks(w);unsigned bad=0,where=0;
                check(t[0] && t[2] && t[3]==3,"the walk over a force's cities ends at the end of our table and finds both new ones",static_cast<unsigned>(t[1]),static_cast<unsigned>(t[3]));
                for(unsigned i=4;i<t.size();++i) {
                    const unsigned n=(i-4)/7,k=(i-4)%7;const uint64_t want=n<126 || n>127?walks[i]:k==6?1:reinterpret_cast<uint64_t>(city_object(n));
                    if(t[i]!=want && !bad++)where=i-4;
                }
                check(!bad,"an area's city, by every small function",bad,where);
                const std::vector<uint64_t> l=ask_lands();bad=where=0;
                for(unsigned n=0;n<128;++n) {
                    const bool ours=n>=126;
                    const bool good=(n>=62?l[n*3]==n:l[n*3]==lands[n*3] || l[n*3]==n) && (ours?l[n*3+1]==reinterpret_cast<uint64_t>(city_object(n))+0x12:n==62 || l[n*3+1]==lands[n*3+1]) && (n>=62 || !l[n*3+2]);
                    if(!good && !bad++)where=n;
                }
                {const std::vector<unsigned> e=walk_edit_list(w);check(e[126]==1 && e[127]==1,"the list of the game's own city edit walks to a new city",e[126],e[127]);
                 for(unsigned n=1;n<52;++n)if(e[n]!=(n>=47?2u:1u) && e[n])check(false,"the list walks the old cities as before",n,e[n]);
                 unsigned old_ones=0,tribes=0;for(unsigned n=1;n<52;++n)(n<47?old_ones:tribes)+=e[n]!=0;check(old_ones && tribes,"and it meets both kinds",old_ones,tribes);
                 if(!round)printf("city edit list: %u old cities, 126 %u, 127 %u; tribes left out %u\n",old_ones,e[126],e[127],tribes);}
                {const std::vector<uint64_t> e=ask_edit_list(w);check(!edit_list_wrong(e) && e[126]==1 && e[127]==1,"the game's own city edit lists a new city",edit_list_wrong(e),static_cast<unsigned>(e[127]));}
                check(!bad,"land goes under a new city, officers in it have its name",bad,where);
                check(l[127*3+2]-l[126*3+2]==24 && data->report[127][5]==1 && data->report[126][5]==1,"each new city has a report row of its own, worked out anew",static_cast<unsigned>(l[127*3+2]-l[126*3+2]));
            }
            {   // baseid-51: "a city, else a gate" with both new kinds standing: the place of the map label (1A01D0) and the city an officer is under (2ABBB0)
                alignas(16) static uint8_t label[0x2A0],man[0x200],model[0x40];alignas(16) static uint64_t seen[2];const Obj g=gate_object(62),kept=pointer(g,0xB8);
                const uint64_t spot[2]={0x4480000043FA0000ull,0x3F80000045000000ull};memcpy(model+0x10,spot,16);
                static void *lives[40];lives[3]=reinterpret_cast<void *>(+[](Obj)->int {return 1;});   // the fixture's original bases have no class table: 331780 asks +18h
                const auto place=[&](Obj base,unsigned off){const Obj was=pointer(base,off),table_was=pointer(base,0);*reinterpret_cast<void **>(base)=lives;*reinterpret_cast<Obj *>(base+off)=model;*reinterpret_cast<Obj *>(label+0x1F0)=base;seen[0]=seen[1]=0;
                    reinterpret_cast<void(__fastcall *)(Obj,uint64_t *)>(image+0x1A01D0)(label,seen);*reinterpret_cast<Obj *>(base+off)=was;*reinterpret_cast<Obj *>(base)=table_was;return seen[0]==spot[0] && seen[1]==spot[1];};
                const Obj old_gate=pointer(w.root,off::GateTable+8);const uint16_t old_number=field<uint16_t>(old_gate,0x4E);field<uint16_t>(old_gate,0x4E)=52;
                check(place(g,0xB8) && place(city_object(127),0x158) && place(pointer(w.root,off::CityTable+7*8),0x158) && place(old_gate,0xB8),"the label of a new gate stands at the gate",static_cast<unsigned>(seen[0]));
                field<uint16_t>(old_gate,0x4E)=old_number;
                const auto under=[&](unsigned n){*reinterpret_cast<uint16_t *>(man+0xE4)=static_cast<uint16_t>(n);return reinterpret_cast<Obj(__fastcall *)(Obj)>(image+0x2ABBB0)(man);};
                std::vector<std::pair<Obj,Obj>> lent;const auto lend=[&](Obj o){if(o && !pointer(o,0)) {lent.push_back({o,nullptr});*reinterpret_cast<void **>(o)=lives;}};
                for(unsigned a=0;a<=500;++a)lend(pointer(w.root,0x6CAF0+a*8));lend(building_slot(w,62));lend(reinterpret_cast<Obj(__fastcall *)(Obj)>(image+0x22EF50)(g));
                const Obj under_city=reinterpret_cast<Obj(__fastcall *)(Obj)>(image+0x22C1F0)(g);
                check(under_city && under(62)==under_city && under_city!=pointer(w.root,off::CityTable) && under(127)==city_object(127) && under(7)==pointer(w.root,off::CityTable+7*8),"an officer in a new gate is under its home city",*reinterpret_cast<uint16_t *>(under_city+0x4E));
                for(const auto &o:lent)*reinterpret_cast<Obj *>(o.first)=o.second;
                check(pointer(g,0xB8)==kept,"nothing is left behind");
            }
            {   // baseid-10 / 53: the table for our other DLLs; a new city of the player grows by the original's own test
                check(roster_kind[127]==5 && roster_kind[126]==5 && roster_kind[62]==6 && !roster_kind[63] && roster_kind[51]==5 && roster_kind[52]==6 && roster_last==127,"the table the AI mod asks",roster_kind[62],roster_last);
                check(grow_hook!=nullptr && growth::edited,"the question about growth is ours");
                const auto ask=reinterpret_cast<growth::AskFn>(grow_hook);grow_answer=1;check(ask(home)==1 && ask(c)==1,"a yes of the original stays");grow_answer=0;
                check(!ask(home),"an original city stays with the original's events");
                check(growth::ours(127) && growth::ours(47) && !growth::ours(46) && !growth::ours(52) && growth::ours(62),"new cities and the tribes' castles of an edited game");
                growth::edited=false;check(!growth::ours(47) && growth::ours(127),"the tribes' only there");growth::edited=true;
            }
#ifndef NO_RUNTIME_LOG
            {   // baseid-52: the daily watch: who holds what at the start, one line for a change, a season's line for a new base, nothing said twice
                const auto said=[&](size_t from,const char *what){unsigned n=0;for(size_t i=from;i<lines.size();++i)n+=lines[i].rfind(what,0)==0;return n;};
                watch::last_day=-1;size_t from=lines.size();watch::step(w,72000);
                check(said(from,"scenario_editor_watch_owner ")>=3 && said(from,"scenario_editor_watch_base ")==3 && said(from,"scenario_editor_watch_month ")==1,"the first day",said(from,"scenario_editor_watch_owner "),said(from,"scenario_editor_watch_base "));
                from=lines.size();watch::step(w,72001);check(lines.size()==from,"a quiet day writes nothing",static_cast<unsigned>(lines.size()-from));
                uint8_t &holds=building_slot(w,127)[off::BuildingOwner];const uint8_t held=holds;holds=9;
                watch::step(w,72002);check(lines.size()==from+1 && said(from,"scenario_editor_watch_owner ")==1,"a city falls");holds=held;watch::step(w,72003);
                from=lines.size();const uint16_t mid=field<uint16_t>(building_slot(w,127),off::BuildingCell);uint16_t &stamp=field<uint16_t>(hex_at(w,mid),off::HexFacility);stamp=0;
                watch::step(w,72030);check(said(from,"scenario_editor_watch_bad ")>=1 && !said(from,"scenario_editor_watch_base "),"its cell lost its number",said(from,"scenario_editor_watch_bad "));stamp=127;
                from=lines.size();watch::step(w,72060);check(!said(from,"scenario_editor_watch_bad 1") && said(from,"scenario_editor_watch_month ")==1,"once a year",static_cast<unsigned>(lines.size()-from));
            }
#endif
            steps.clear();reinterpret_cast<WorldStep>(call_hook)(w.root,1);check(steps==std::vector<std::string>({"gates","bases","city 126","base 126","city 127","base 127","original new"}) || steps.size()==7,"listed before the original step",static_cast<unsigned>(steps.size()));
#ifndef NO_RUNTIME_LOG
            log_bases();check(city_asks(w,127)==0x7F && city_asks(w,126)==0x7F && std::find(lines.begin(),lines.end(),"scenario_editor_city_asks 7F7F 1")!=lines.end(),"the diagnosis line: seven yes",city_asks(w,127),city_asks(w,126));
#endif
            if(!round) {field<uint32_t>(c,off::BaseTroops)=4444;c[0xD1]=5;EditSet mark=plan;keep_state(mark);keep_state(mark);unsigned n=0;for(const Op &o:mark.ops)n+=o.kind==OpKind::BaseState && new_base(o)==127;check(n==22,"the marker keeps every word of a city",n);plan=mark;}
            else check(field<uint32_t>(c,off::BaseTroops)==4444 && c[0xD1]==5,"a load brings its words back");
            {   // the session: the gate goes and the cities stay; a city goes and the gate stays
                if(!round) {gates_down(w);check(made.empty() && data->live && group_in[Cities] && !group_in[Gates] && !data->wide && city_stands(w,127),"the gate alone goes");
                    const unsigned why=gates_up(w,plan.ops);check(!why && group_in[Gates] && data->wide==1,"and comes back",why);}
            }
            reinterpret_cast<WorldClearFn>(image+GA(GA_333B40))(w.root);
            check(ask_walks(w)==walks && ask_lands()==lands,"and the walks are the original's again",round);
            check(!edit_list_wrong(ask_edit_list(w)),"and so is the city list",round);
            check(!wide_rest() && !data->live && !city_made[127] && !sedit::new_city(127) && made.empty() && !base_at(w,127),"all gone with the world",wide_rest(),round);
        }
        check(ask_bases()==old,"and the game is the original's");
        {Obj b=building_slot(w,127);b[off::BuildingType]=0;building_slot(w,126)[off::BuildingType]=0;}
        {   // the live edit: named, stood, then 되돌리기
            const unsigned why0=new_city(w,127,7)?0u:1u;check(!why0 && sedit::new_city(127) && !base_at(w,127) && !wide_rest(),"named but not standing: the game is untouched",why0);
            Obj c=city_object(127),b=building_slot(w,127);c[BaseDead]=0;b[off::BuildingType]=1;std::vector<Op> list={Op{OpKind::BaseFound,127,7,400}};
            check(!cities_now(w,list) && data->live && group_in[Cities] && !group_in[Gates],"it stands");
            c[BaseDead]=1;b[off::BuildingType]=0;check(!cities_now(w,{}) && !data->live && !wide_rest() && !sedit::new_city(127),"taken back",wide_rest());
            reinterpret_cast<WorldClearFn>(image+GA(GA_333B40))(w.root);
        }
        {   // baseid-43: a whole edit session with the tables in from its start: the code stays as it is while a city comes and goes, and answers as the original without one
            hold_tables(w,true);check(wide_hold && group_in[Cities] && group_in[Bases] && !group_in[Gates] && !data->live && lines.back().rfind("scenario_editor_city_tables 3 ",0)==0,"held");
            const auto same=[&]{const std::vector<uint64_t> t=ask_walks(w);unsigned bad=t[0] && t[2] && t[3]==1?0u:1u;for(size_t i=4;i<t.size();++i)bad+=t[i]!=walks[i];return bad;};
            check(!same() && ask_bases()==old,"every answer is the original's",same());
            const std::vector<uint8_t> walk(image+0x225C50,image+0x225E6A);const auto still=[&]{return !memcmp(walk.data(),image+0x225C50,walk.size()) && group_in[Cities] && group_in[Bases];};
            const unsigned why0=new_city(w,127,7)?0u:1u;Obj c=city_object(127),b=building_slot(w,127);c[BaseDead]=0;b[off::BuildingType]=1;
            check(!why0 && !cities_now(w,{Op{OpKind::BaseFound,127,7,400}}) && data->live && still() && ask_walks(w)[3]==2,"a city comes");
            c[BaseDead]=1;b[off::BuildingType]=0;check(!cities_now(w,{}) && !data->live && still() && !same(),"and goes, the code untouched");
            reinterpret_cast<WorldClearFn>(image+GA(GA_333B40))(w.root);check(!wide_hold && !wide_rest() && ask_walks(w)==walks,"the world ends: the original's bytes",wide_rest());
        }
        check(city_shape[127]<0 && [&]{for(unsigned n=62;n<=127;++n) {city_made[n]=true;give_shape(n,7);}unsigned most=0;for(int k=0;k<3;++k)most=std::max<unsigned>(most,static_cast<unsigned>(std::count(city_shape+62,city_shape+128,k)));for(unsigned n=62;n<=127;++n) {city_made[n]=false;city_shape[n]=-1;}return most==kMoreCities;}(),"66 cities share the three shapes, 22 each");
    }
    // the pools of the 3D manager: gate model ids 37h..3Ah and the gate models get 40 more, the town ids 0Bh..2Eh 22 more and the city models 66 more, every other pool keeps its size
    for(uint64_t limit:{999ull,300ull,998ull,10ull}) {   // 300: no room for the troops' models, 998: they are not installed; the ships' alone
        const bool all=limit!=10,troops=limit==999;no_troops=limit==998;ship_models::known=-1;pool_limit=limit;pools.clear();first_pool=nullptr;bool ok=true;
        for(unsigned id=0;id<0x61;++id) {const uint64_t n=id>=0x37 && id<=0x3A?10:5;ok=reinterpret_cast<PoolFn>(model_pool_hook)(big.data()+id*0x90,n,nullptr,1)!=0 && ok;}
        const unsigned grown=grown_models,towns=grown_cities;const size_t ships=static_cast<size_t>(std::count(pools.begin(),pools.end(),"9:"+std::to_string(5+(troops?ship_models::Most:sedit::ShipPlaces)-sedit::ShipModels)));   // ships1226: 누선, fifty more for each new ship; troops1227: TroopModels for each shape
        check(ship_models::handle>0 && ships==1 && (ship_models::grown!=0)==all && (all || std::count(pools.begin(),pools.end(),"9:5")==1),"the ships' pool grows, or keeps its size",static_cast<unsigned>(ships));
        InterlockedExchange(&ship_models::grown,0);
        ok=reinterpret_cast<PoolFn>(city_pool_hook)(big.data(),all?51:10,nullptr,0)!=0 && ok;check(pools.back()==(all?"0:117":"0:10"),"the city models");
        check(towns==(all?36u:0u),"the town instances",towns);
        ok=reinterpret_cast<PoolFn>(gate_pool_hook)(big.data(),10,nullptr,0)!=0 && ok;
        unsigned more=0;for(const auto &p:pools)more+=p.size()>3 && p.substr(p.size()-3)==":50";
        check(ok && more==5 && grown==(all?4u:0u) && pools.size()==(limit==300?0x64u:all?0x63u:0x63u+6+36+2),"four instance pools and the gate pool grow, or keep their size",more,static_cast<unsigned>(pools.size()));
        check(lines.back()==(all?"scenario_editor_model_pools 32 4":"scenario_editor_model_pools A 0"),"pool line");
    }
    {   // baseid-48: blocks let go in an edit session are kept back; a late write into one is told, and every block is let go in the end
        using namespace kept_blocks;static std::vector<Obj> gone;gone.clear();alignas(16) static uint8_t h[0x100];InitializeCriticalSection(reinterpret_cast<LPCRITICAL_SECTION>(h+0x68));
        std::vector<uint8_t> cells48(0x8000,7);const auto block=[&](unsigned at,int64_t n){Obj p=cells48.data()+at;memcpy(p-0x18,&n,8);return p;};
        next_free=[](Obj,Obj p){gone.push_back(p);};heap=h;handle=1;on=true;late=0;
        Obj a=block(0x100,-0x30),b=block(0x200,-0x40),large=block(0x300,-0x5000),odd=block(0x400,0x30);
        {edit_begin();hook_free(h,a);edit_end();}hook_free(h,b);check(gone.empty() && edits.size()==1 && waiting.size()==1 && waiting_bytes==0x40,"kept back");
        hook_free(h,large);hook_free(h,odd);hook_free(cells48.data(),b);hook_free(h,nullptr);check(gone==std::vector<Obj>{large,odd,b,nullptr},"large, strange, another heap's: let go at once");gone.clear();
#ifndef NO_RUNTIME_LOG
        sweep();check(!late,"nothing changed");memset(a+0x10,0,8);const size_t told=lines.size();sweep();sweep();
        check(late==1 && lines.size()==told+5 && lines[told]=="scenario_editor_late_write 100030 80000000" && lines[told+1]=="scenario_editor_late_value 7070707 0","a late write, once");
#else
        sweep();check(!late,"public build: nothing is looked at");
#endif
        hold(false);check(gone==std::vector<Obj>{a,b} && !on && edits.empty() && waiting.empty() && !edit_bytes && !waiting_bytes,"all let go");
        on=true;gone.clear();for(unsigned i=0;i<300;++i) {Obj p=block(0x1000,-0x4000);hook_free(h,p);}check(gone.size()==44 && waiting_bytes==kWaiting,"no more than the limit waits",static_cast<unsigned>(gone.size()));
        hold(false);hook_free(h,a);check(gone.back()==a && gone.size()==301,"off: the original");handle=0;next_free=nullptr;heap=nullptr;DeleteCriticalSection(reinterpret_cast<LPCRITICAL_SECTION>(h+0x68));
    }
    {   // baseid-50: the effect trees are whole before the original reads them
        using namespace effect_list;static std::vector<uint64_t> mem;mem.assign(0x400,0);Obj m=reinterpret_cast<Obj>(mem.data());
        alignas(16) static uint8_t h[0x100];InitializeCriticalSection(reinterpret_cast<LPCRITICAL_SECTION>(h+0x68));kept_blocks::heap=h;heap_low=m;heap_high=m+mem.size()*8;
        uint64_t object[8]{};Obj o=reinterpret_cast<Obj>(object);const auto put=[](Obj p,unsigned off,Obj v){*reinterpret_cast<Obj *>(p+off)=v;};
        Obj head=m,army=m+0x40,a=m+0x80,b=m+0xC0,c=m+0x100;const auto build=[&]{
            for(Obj p:{head,army}) {for(unsigned k:{0u,8u,0x10u})put(p,k,p);p[0x19]=1;}
            put(head,8,b);put(head,0,a);put(head,0x10,c);for(Obj p:{a,b,c}) {put(p,0,head);put(p,0x10,head);put(p,8,p==b?head:b);p[0x19]=0;}put(b,0,a);put(b,0x10,c);part(a,0x20)=11;part(b,0x20)=12;part(c,0x20)=13;
            put(o,8,head);object[2]=3;put(o,0x18,army);object[4]=0;};
        static unsigned ran;ran=0;next_update=[](Obj){++ran;};told=0;
        const auto quiet=[&]{const size_t n=lines.size();look(o+8,1);look(o+0x18,5);return lines.size()==n;};
        build();const std::vector<uint64_t> whole=mem;hook_update(o);check(ran==1 && mem==whole && quiet(),"a whole tree stays as it is");
#ifndef NO_RUNTIME_LOG
        kept_blocks::past.clear();kept_blocks::past.push_back({a-0x10,0x298,0x139C9F8,{},true});
#endif
#ifndef NO_RUNTIME_LOG
        put(a,0x10,nullptr);const size_t at=lines.size();hook_update(o);check(ran==2 && mem==whole && told==1 && lines.size()==at+11 && lines[at+7]=="scenario_editor_effect_owner 8139C9F8 300298","a child of 0 is the head again, and its last owner is told",static_cast<unsigned>(lines.size()-at));
#else
        put(a,0x10,nullptr);const size_t at=lines.size();hook_update(o);check(ran==2 && mem==whole && told==1 && lines.size()==at+1,"a child of 0 is the head again");
#endif
        put(a,8,c);hook_update(o);check(pointer(head,0)==head && pointer(head,8)==head && pointer(head,0x10)==head && !object[2] && quiet(),"a tree broken otherwise begins empty");
        build();put(b,0x10,reinterpret_cast<Obj>(uintptr_t(0x10)));hook_update(o);check(pointer(head,8)==head && quiet(),"a child outside the heap");
#ifndef NO_RUNTIME_LOG
        kept_blocks::past.clear();
#endif
        kept_blocks::heap=nullptr;next_update=nullptr;told=0;DeleteCriticalSection(reinterpret_cast<LPCRITICAL_SECTION>(h+0x68));
    }
    {   // baseid-51: the label the far map hangs on a place is looked up each time
        using namespace far_label;static uint8_t ctrl[0x100],lab[0x2A0];static Obj standing;missing=0;
        next_get[0]=[](Obj c)->Obj {Obj &kept=*reinterpret_cast<Obj *>(c+0xA8);if(!kept)kept=standing;return kept;};
        standing=lab;check(hook_get<0>(ctrl)==lab && hook_get<0>(ctrl)==lab && !missing,"the label");
        standing=nullptr;check(hook_get<0>(ctrl)==nobody && hook_get<0>(ctrl)==nobody && missing==2 && lines.back().rfind("scenario_editor_far_label 0 ",0)==0,"gone: never the old pointer, never 0");
        standing=lab;check(hook_get<0>(ctrl)==lab,"back again");next_get[0]=nullptr;missing=0;
    }
#ifndef NO_RUNTIME_LOG
    // model lines: the first answer of each id, both ways, and the answer itself is passed on
    next_take=[](Obj m,unsigned id,int) ->Obj {return id==2?nullptr:m;};
    check(reinterpret_cast<ship_models::TakeFn>(take_hook)(w.root,0x37,0)==w.root && lines.back().rfind("scenario_editor_model_first 37 ",0)==0,"first instance of a model");
    const size_t count=lines.size();reinterpret_cast<ship_models::TakeFn>(take_hook)(w.root,0x37,0);check(lines.size()==count,"only the first one is written");
    check(!reinterpret_cast<ship_models::TakeFn>(take_hook)(w.root,2,0) && lines.back()=="scenario_editor_model_none 2 0","an empty pool is written");
    log_models();check(lines.back()=="scenario_editor_model_taken 37 2","counts");
#endif
    set_world(true);
    for(unsigned i=0;i<SiteCount;++i)data->calls[i]=0;
}
