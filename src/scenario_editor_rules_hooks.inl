// 이민족 규칙과 표시 연도의 훅 (map1224-16; numbers and rules in scenario_tribe_model.h). Included by scenario_editor_dll.cpp after posts (its relay
// helpers). Every hook stands only from the first op that needs it (as limits::) and passes the original's answer until the game in memory has one.
namespace tribes {
static const char *const TribeOwner="scenario_editor_tribes";
using RecoverFn=uint64_t(__fastcall *)(Obj,const int *);using RollFn=int(__fastcall *)(int,int,int,int,int,int);
static RecoverFn next_recover;static RollFn next_chance,next_reach;
static int handles[3];   // recovery, chance, reach
static bool asked;static volatile LONG used[3];
static void count(unsigned which,unsigned force,unsigned a) {
    const LONG n=InterlockedIncrement(&used[which]);if(n<=6 || (n&0x3FF)==0)editor_log("scenario_editor_tribe_rule",which|(force<<8),a);
}
// 2BF6E0(area, how): the troops the area brings its city, paid once a month (other callers ask it for the screen).
static uint64_t __fastcall hook_recover(Obj area,const int *how) {
    const uint64_t was=next_recover(area,how);
    if(!InterlockedCompareExchange(&active,0,0) || !area || !was)return was;
    const sedit::World w=game_world();const unsigned b=sedit::field<uint8_t>(area,sedit::off::AreaHomeBase),f=b+sedit::TribeForceFirst-sedit::TribeCityFirst;
    if(!sedit::tribe_force_id(f) || !rules[f-sedit::TribeForceFirst].recovers())return was;
    Obj city=sedit::base_at(w,b);if(!city || !valid_object(city) || !fn<int(__fastcall *)(Obj)>(GA_234950)(city))return was;   // someone else holds it: an ordinary city
    const int now=sedit::field<int32_t>(city,0x3C),cap=reinterpret_cast<int(__fastcall *)(Obj)>(vslot(city,0xC8))(city);
    const uint32_t v=sedit::tribe_recovery(rules[f-sedit::TribeForceFirst],static_cast<uint32_t>(was),now,cap,sedit::building_on(w,sedit::field<uint16_t>(area,sedit::off::AreaCenter))==b);
    if(v)count(0,f,v);
    return v;
}
static int __fastcall hook_chance(int n,int per,int force,int a,int b,int c) {   // 260A1C in 2607E0: the roll of a tribe's sortie
    const int r=next_chance(n,per,force,a,b,c);const sedit::TribeRule *t=rule(static_cast<unsigned>(force));if(!t)return r;
    const int v=sedit::tribe_sortie_roll(*t,r);if(v<0)count(1,static_cast<unsigned>(force),static_cast<unsigned>(r));
    return v;
}
static int reach_base() {
#ifdef SEDIT_HARNESS
    return 5;
#else
    const auto at=GA(GA_1A4AD84);return image && at?*reinterpret_cast<const int32_t *>(image+at):5;
#endif
}
static int __fastcall hook_reach(int n,int per,int cell,int force,int b,int c) {   // 2C5097 in 2C4D40: how near an army may come
    const int r=next_reach(n,per,cell,force,b,c);const sedit::TribeRule *t=rule(static_cast<unsigned>(force));if(!t)return r;
    return sedit::tribe_reach_roll(*t,r,reach_base());
}
static bool standing(int h) {if(h<=0 || !layout)return false;const int s=layout->hook_state(h);return s==LAYOUT_STATE_INSTALLED || s==LAYOUT_STATE_CHAINED;}
static bool hooked(unsigned field) {
#ifdef SEDIT_HARNESS
    (void)field;return asked && harness_hooks;
#else
    if(field==sedit::TribeSettled)return true;
    if(field==sedit::TribeTroops)return limits::hooked();
    return standing(handles[field==sedit::TribeChance?1:field==sedit::TribeReach?2:0]);
#endif
}
static void install() {
#ifdef SEDIT_HARNESS
    asked=true;
#else
    if(asked || !layout)return;
    asked=true;static const uint8_t entry[5]={0x40,0x55,0x57,0x41,0x57};   // push rbp, push rdi, push r15
    const unsigned at=GA(GA_2BF6E0);
    if(at && GA(GA_234950) && !memcmp(image+at,entry,5))if(Obj r=posts::allocate_near()) {
        posts::absolute_jump(r,reinterpret_cast<void *>(&hook_recover));memcpy(r+32,entry,5);posts::absolute_jump(r+37,image+at+5);
        DWORD old=0;VirtualProtect(r,4096,PAGE_EXECUTE_READ,&old);FlushInstructionCache(GetCurrentProcess(),r,4096);
        next_recover=reinterpret_cast<RecoverFn>(r+32);
        handles[0]=layout->hook_block(TribeOwner,at,entry,5,r,LAYOUT_ALL_OR_NONE);
    }
    if(GA(GA_3FDAF0)) {
        next_chance=next_reach=reinterpret_cast<RollFn>(image+GA(GA_3FDAF0));
        if(GA(GA_260A1C))handles[1]=layout->hook_call(TribeOwner,GA(GA_260A1C),GA(GA_3FDAF0),reinterpret_cast<void *>(&hook_chance),reinterpret_cast<void **>(&next_chance),LAYOUT_CHAIN_OK);
        if(GA(GA_2C5097) && GA(GA_1A4AD84))handles[2]=layout->hook_call(TribeOwner,GA(GA_2C5097),GA(GA_3FDAF0),reinterpret_cast<void *>(&hook_reach),reinterpret_cast<void **>(&next_reach),LAYOUT_CHAIN_OK);
    }
    editor_log("scenario_editor_tribes_installed",(standing(handles[0])?1u:0u)|(standing(handles[1])?2u:0u)|(standing(handles[2])?4u:0u),0);
#endif
}
static void clear(unsigned force,unsigned f) {if(sedit::tribe_force_id(force) && f<sedit::TribeFields)rules[force-sedit::TribeForceFirst].has[f]=0;}
static void settled_again(const std::vector<sedit::Op> &ops) {   // after 되돌리기 of a whole list
    for(unsigned f=sedit::TribeForceFirst;f<=sedit::TribeForceLast;++f) {
        sedit::TribeRule &r=rules[f-sedit::TribeForceFirst];const bool on=sedit::tribe_settled(ops,f);
        r.value[sedit::TribeSettled]=on;r.has[sedit::TribeSettled]=on;if(on)InterlockedExchange(&active,1);
    }
}
static bool write(const sedit::Op &o) {
    if(!sedit::op_valid(o))return false;
    install();if(o.b==sedit::TribeTroops)limits::install();
    if(!hooked(o.b))return false;
    sedit::TribeRule &r=rules[o.a-sedit::TribeForceFirst];r.value[o.b]=o.c;r.has[o.b]=o.b!=sedit::TribeSettled || o.c?1:0;
    InterlockedExchange(&active,1);if(o.b==sedit::TribeTroops)InterlockedExchange(&limits::active,1);   // after the value (AI threads read it)
    static unsigned logged;if(logged<24) {++logged;editor_log("scenario_editor_tribe",o.a|(o.b<<8),o.c);}
    return true;
}
}
// 군단신설 자리 (report1226-2; sedit::corps_room): the two callers of 6BE7D0, 70F60C (is 군단신설 open) and 70C88A (its reason text). The original's
// answer stands whenever the five tribes do; without one of them a full list of corps is refused as the original refuses it.
namespace corps_places {
static const char *const PlaceOwner="scenario_editor_corps_places";
using RoomFn=uint64_t(__fastcall *)(unsigned);
static RoomFn next_open,next_reason;static int handles[2];static volatile LONG refused;
static uint64_t answer(uint64_t was,unsigned wanted) {
    if(!was)return was;
    const sedit::World w=game_world();if(!w.root || !sedit::corps_at(w,1))return was;
    if(sedit::corps_room(wanted,[&](unsigned s){return valid_object(sedit::corps_at(w,s));}))return was;
    const LONG n=InterlockedIncrement(&refused);if(n<=4 || (n&0xFFF)==0)editor_log("scenario_editor_corps_full",wanted,static_cast<unsigned>(n));
    return 0;
}
static uint64_t __fastcall hook_open(unsigned wanted) {return answer(next_open(wanted),wanted);}
static uint64_t __fastcall hook_reason(unsigned wanted) {return answer(next_reason(wanted),wanted);}
static void install() {
#ifndef SEDIT_HARNESS
    if(!layout || !GA(GA_6BE7D0))return;
    next_open=next_reason=reinterpret_cast<RoomFn>(image+GA(GA_6BE7D0));
    if(GA(GA_70F60C))handles[0]=layout->hook_call(PlaceOwner,GA(GA_70F60C),GA(GA_6BE7D0),reinterpret_cast<void *>(&hook_open),reinterpret_cast<void **>(&next_open),LAYOUT_CHAIN_OK);
    if(GA(GA_70C88A))handles[1]=layout->hook_call(PlaceOwner,GA(GA_70C88A),GA(GA_6BE7D0),reinterpret_cast<void *>(&hook_reason),reinterpret_cast<void **>(&next_reason),LAYOUT_CHAIN_OK);
    editor_log("scenario_editor_corps_places",handles[0]>0?1u:0u,handles[1]>0?1u:0u);
#endif
}
}
// ---- 표시 연도. Three ways a year gets on the screen: a printf form (197E50 -> D4E90, the callers below), a sentence of msg.bin with the number in its
// slot 0 (vtable 13B1E20 slot 1) and the save list (542E60, whose header says which scenario the save is of). The number is raised for that one call and put
// back, so nothing of the game ever holds it. The scenario list takes its year from the header of our copy of the scenario file (build_cache).
namespace years {
static const char *const YearOwner="scenario_editor_years";
using FormFn=long long(__fastcall *)(void *,wchar_t *,uint64_t,const wchar_t *,int64_t *);using SentenceFn=void *(__fastcall *)(Obj,unsigned);
using SaveRowFn=void(__fastcall *)(Obj,uint64_t,Obj,uint64_t);
static FormFn next_form;static SentenceFn next_sentence;static SaveRowFn next_row;
static int handles[3];static bool asked;static volatile LONG used;
static thread_local unsigned row_add;
constexpr unsigned SiteCount=14;static const uint8_t *site[SiteCount],*save_site;   // return addresses
static unsigned read() {return static_cast<unsigned>(InterlockedCompareExchange(&add,0,0));}
static long long __fastcall hook_form(void *scratch,wchar_t *out,uint64_t size,const wchar_t *form,int64_t *va) {
    const unsigned game=read(),row=row_add;
    if((!game && !row) || !va)return next_form(scratch,out,size,form,va);
    const uint8_t *from=reinterpret_cast<const uint8_t *>(va[-5]);unsigned n=0;   // va = the 5th argument of 197E50, five slots above its return address
    if(row && from==save_site)n=row;
    else if(game)for(const uint8_t *s:site)if(s==from) {n=game;break;}
    int32_t &year=*reinterpret_cast<int32_t *>(va);const int32_t was=year;
    if(!n || !sedit::shown_year_value(was) || !sedit::first_is_number(form))return next_form(scratch,out,size,form,va);
    year=sedit::shown_year(was,n);const long long r=next_form(scratch,out,size,form,va);year=was;
    const LONG k=InterlockedIncrement(&used);if(k<=4 || (k&0xFFFF)==0)editor_log("scenario_editor_year_shown",static_cast<unsigned>(was)|(n<<16),static_cast<unsigned>(k));
    return r;
}
static void *__fastcall hook_sentence(Obj ctx,unsigned id) {
    const unsigned n=read();if(!n || !ctx || !sedit::year_sentence(id))return next_sentence(ctx,id);
    int32_t &year=sedit::field<int32_t>(ctx,0x12B0);const int32_t was=year;year=sedit::shown_year(was,n);
    void *r=next_sentence(ctx,id);year=was;return r;
}
static void __fastcall hook_row(Obj self,uint64_t a,Obj head,uint64_t b) {
    row_add=head?library::shown_add_of_save(reinterpret_cast<const wchar_t *>(head+0x10),reinterpret_cast<const wchar_t *>(head+0x2C)):0u;
    next_row(self,a,head,b);row_add=0;
}
static bool standing(int h) {if(h<=0 || !layout)return false;const int s=layout->hook_state(h);return s==LAYOUT_STATE_INSTALLED || s==LAYOUT_STATE_CHAINED;}
static bool hooked() {
#ifdef SEDIT_HARNESS
    return asked && harness_hooks;
#else
    return standing(handles[0]) && standing(handles[1]);
#endif
}
static void install() {
#ifdef SEDIT_HARNESS
    asked=true;
#else
    if(asked || !layout)return;
    asked=true;
    static const unsigned from[SiteCount]={GA_848447,GA_890737,GA_8CF346,GA_444399,GA_4444CA,GA_444534,GA_5D7605,GA_5F2092,GA_8CEF92,GA_8FD69D,GA_67BBC7,GA_67BCD5,GA_67BDC6,GA_42BD22};
    unsigned missing=0;for(unsigned i=0;i<SiteCount;++i) {const auto at=GA(from[i]);site[i]=at?image+at+5:nullptr;missing+=!at;}
    if(const auto at=GA(GA_543246))save_site=image+at+5;
    if(GA(GA_197E93) && GA(GA_D4E90)) {
        next_form=reinterpret_cast<FormFn>(image+GA(GA_D4E90));
        handles[0]=layout->hook_call(YearOwner,GA(GA_197E93),GA(GA_D4E90),reinterpret_cast<void *>(&hook_form),reinterpret_cast<void **>(&next_form),LAYOUT_CHAIN_OK);
    }
    if(GA(GA_13B1E20) && GA(GA_30AF60)) {
        next_sentence=reinterpret_cast<SentenceFn>(image+GA(GA_30AF60));
        handles[1]=layout->hook_vtable(YearOwner,GA(GA_13B1E20)+8,GA(GA_30AF60),reinterpret_cast<void *>(&hook_sentence),reinterpret_cast<void **>(&next_sentence),LAYOUT_CHAIN_OK);
    }
    static const uint8_t entry[5]={0x40,0x53,0x57,0x41,0x54};const unsigned at=GA(GA_542E60);   // push rbx, push rdi, push r12
    if(at && save_site && !memcmp(image+at,entry,5))if(Obj r=posts::allocate_near()) {
        posts::absolute_jump(r,reinterpret_cast<void *>(&hook_row));memcpy(r+32,entry,5);posts::absolute_jump(r+37,image+at+5);
        DWORD old=0;VirtualProtect(r,4096,PAGE_EXECUTE_READ,&old);FlushInstructionCache(GetCurrentProcess(),r,4096);
        next_row=reinterpret_cast<SaveRowFn>(r+32);
        handles[2]=layout->hook_block(YearOwner,at,entry,5,r,LAYOUT_ALL_OR_NONE);
    }
    editor_log("scenario_editor_years_installed",(standing(handles[0])?1u:0u)|(standing(handles[1])?2u:0u)|(standing(handles[2])?4u:0u),missing);
#endif
}
static bool write(const sedit::Op &o) {
    if(!sedit::op_valid(o))return false;
    install();if(!hooked())return false;
    InterlockedExchange(&add,static_cast<LONG>(o.c));sedit::shown_add_now()=o.c;editor_log("scenario_editor_year_add",o.c,0);return true;
}
static void clear() {InterlockedExchange(&add,0);sedit::shown_add_now()=0;}
}
// audit1226-24: the scenario's own 조타 lines (OpKind::RiverRule), handed to the combat module as a table (service_contracts.h editor.rivers). Nothing of the game is written.
namespace rivers {
static volatile uint8_t castle[sedit::RiverBases],closed[sedit::RiverBases];static volatile uint32_t helped,stamp;
static bool write(const sedit::Op &o) {
    if(!sedit::op_valid(o) || o.kind!=sedit::OpKind::RiverRule)return false;
    if(o.b==sedit::RiverCastle)castle[o.a]=static_cast<uint8_t>(o.c);else if(o.b==sedit::RiverHelped)helped=o.a;else closed[o.a]=1;
    stamp=stamp+1;editor_log("scenario_editor_river",o.a|(o.b<<8),o.c);return true;
}
static void clear(unsigned a,unsigned b) {
    if(a>=sedit::RiverBases)return;
    if(b==sedit::RiverCastle)castle[a]=0;else if(b==sedit::RiverHelped) {if(helped==a)helped=0;}else closed[a]=0;
    stamp=stamp+1;
}
static void reset() {
    bool any=helped!=0;for(unsigned i=0;i<sedit::RiverBases;++i) {any=any || castle[i] || closed[i];castle[i]=0;closed[i]=0;}
    helped=0;if(any)stamp=stamp+1;
}
static const San14EditorRiversV1 table={sizeof(San14EditorRiversV1),castle,closed,&helped,&stamp};
}
// ---- edui1227 8-4: 출진 화면에 보일 개성 (OpKind::TraitShow). 7F9170 builds the names of the window of a troop about to leave: for the nine traits of the leader it asks 89D800(1, trait)
// at +196h, and a trait it gets 0 for is left out. That one question is answered here; the same function for the other windows (columns 0, 2, 4, 10h) is not touched, and what comes behind
// it stays (331780, and the traits of a siege formation or of any other one). Installed with the first such line of a game; without a line the answer is the original's.
namespace sortie {
static const char *const SortieOwner="scenario_editor_sortie";
static bool asked;   // the place: 7F9306 = 7F9170+196h, mov edx,r14d; mov ecx,edi (1); call 89D800; test eax,eax
#ifdef SEDIT_HARNESS
static bool harness_free=true;   // false: another mod holds the place
static bool install() {asked=true;return harness_free;}
static bool works() {return harness_free;}
static bool plain(const sedit::World &w,unsigned trait) {
    uint8_t *t=sedit::trait_at(w,trait);if(!t)return false;
    return sedit::sortie_effect(sedit::field<uint8_t>(t,sedit::off::TraitEffect)) || sedit::sortie_effect(sedit::field<uint8_t>(t,sedit::off::TraitEffect+4));
}
#else
using AskFn=int(__fastcall *)(int,int);
static AskFn next_ask;static int handle;
static int __fastcall hook_ask(int column,int trait) {
    const int was=next_ask(column,trait),now=column==1 && trait>0?sedit::sortie_answer(static_cast<unsigned>(trait),was):was;
#ifndef NO_RUNTIME_LOG
    static bool told[sedit::LastTrait+1];if((now!=0)!=(was!=0) && static_cast<unsigned>(trait)<=sedit::LastTrait && !told[trait]) {told[trait]=true;editor_log("scenario_editor_sortie_said",static_cast<unsigned>(trait),now?1u:0u);}
#endif
    return now;
}
static bool standing(int h) {if(h<=0 || !layout)return false;const int s=layout->hook_state(h);return s==LAYOUT_STATE_INSTALLED || s==LAYOUT_STATE_CHAINED;}
static bool works() {return !asked || standing(handle);}
static bool install() {
    if(!asked && layout) {
        asked=true;
        if(GA(GA_7F9170) && GA(GA_89D800)) {
            next_ask=reinterpret_cast<AskFn>(image+GA(GA_89D800));
            handle=layout->hook_call(SortieOwner,GA(GA_7F9170)+0x196,GA(GA_89D800),reinterpret_cast<void *>(&hook_ask),reinterpret_cast<void **>(&next_ask),LAYOUT_CHAIN_OK);
        }
        if(!standing(handle))fail_note::add("editor.sortie","hook");
        editor_log("scenario_editor_sortie_install",static_cast<unsigned>(handle),standing(handle)?1u:0u);
    }
    return asked && standing(handle);
}
static bool plain(const sedit::World &w,unsigned trait) {return sedit::trait_at(w,trait) && GA(GA_89D800) && fn<AskFn>(GA_89D800)(1,static_cast<int>(trait))!=0;}   // the original's own answer
#endif
static bool write(const sedit::Op &o) {
    if(!sedit::op_valid(o) || o.kind!=sedit::OpKind::TraitShow || (o.c && !install()))return false;
    sedit::sortie_shows()[o.a]=static_cast<uint8_t>(o.c);return true;
}
static void reset() {memset(sedit::sortie_shows(),0,sedit::LastTrait+1);}
static void follow(const std::vector<sedit::Op> &ops) {reset();for(const sedit::Op &o:ops)if(o.kind==sedit::OpKind::TraitShow)write(o);}   // 되돌리기, a trait taken away: the table is what the edits say
static bool shown(const sedit::World &w,unsigned trait) {return sedit::sortie_answer(trait,plain(w,trait)?1:0)!=0;}
}
