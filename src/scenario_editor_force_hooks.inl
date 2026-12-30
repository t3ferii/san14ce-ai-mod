// 정책 값, 정책이 주는 개성, 깃발 글자 (map1224-20, 22; words in scenario_force_rules.h, the world side in scenario_force_model.h). Included by
// scenario_editor_dll.cpp after posts (its relay helpers, and its hooks show the traits). Every hook stands only from the first op that needs it and
// passes the original's answer until the game in memory has one.
// ---- the numbers of an effect: ten levels, plain s16 at +0x82 and an encoded copy (+0x98 .. +0xA0, 40 B = 10 entries of 4 B) that 22DFD0 prefers.
// As for 관직 수치 the plain value is written and the entry searched until the original getter returns it; no match = refused, the old bytes kept.
namespace policydefs {
static uint8_t *codes(uint8_t *e) {
    uint8_t *begin=*reinterpret_cast<uint8_t **>(e+sedit::PolicyEffectCodes),*end=*reinterpret_cast<uint8_t **>(e+sedit::PolicyEffectCodes+8);
    return begin && end>begin && ((end-begin)&~3ll)==0x28?begin:nullptr;
}
static unsigned read(uint8_t *e,unsigned level) {   // what the game uses; level 0..9
    if(!e || level>=sedit::PolicyLevels)return 0;
#ifdef SEDIT_HARNESS
    return sedit::field<uint16_t>(e,sedit::PolicyEffectLevels+level*2);
#else
    return fn<uint16_t(__fastcall *)(Obj,int)>(GA_22DFD0)(e,static_cast<int>(level)+1);
#endif
}
static bool write(const sedit::World &w,const sedit::Op &o) {
    uint8_t *e=sedit::op_valid(o)?sedit::policy_effect_at(w,o.a):nullptr;if(!e)return false;
    if(read(e,o.b)==o.c)return true;
    uint16_t &plain=sedit::field<uint16_t>(e,sedit::PolicyEffectLevels+o.b*2);const uint16_t was=plain;
    uint8_t *c=codes(e);uint16_t *code=c?reinterpret_cast<uint16_t *>(c+o.b*4):nullptr;const uint16_t old=code?*code:uint16_t(0);
    plain=static_cast<uint16_t>(o.c);bool ok=read(e,o.b)==o.c;
    for(unsigned v=0;!ok && code && v<65536u;++v) {*code=static_cast<uint16_t>(v);ok=read(e,o.b)==o.c;}
    if(!ok) {plain=was;if(code)*code=old;editor_log("scenario_editor_policy_refused",o.a|(o.b<<16),o.c);return false;}
    static unsigned logged;if(logged<24) {++logged;editor_log("scenario_editor_policy_value",o.a|(o.b<<16),o.c|(code?1u<<20:0u));}
    return true;
}
}
// ---- traits a policy gives. words = the PolicyTrait ops of the game in memory. What every force has of it is worked out on the game thread (every frame of
// the player's turn, and when the original has moved the council's waits on for a turn: 304A70 in 430520), so the trait reads only look it up.
namespace policies {
static const char *const PolicyOwner="scenario_editor_policies";
static uint32_t words[sedit::MaxPolicy+1];
static uint16_t given[sedit::MaxForce+1][TraitsMost];
static volatile LONG active;
static int handle;static bool asked;
using WaitFn=uint64_t(__fastcall *)();static WaitFn next_wait;
static uint32_t read(unsigned policy) {return policy<=sedit::MaxPolicy?words[policy]:0u;}
static void refresh() {
    if(!InterlockedCompareExchange(&active,0,0))return;
    const sedit::World w=game_world();if(!w.root)return;
    unsigned forces=0,traits=0;
    for(unsigned f=1;f<=sedit::MaxForce;++f) {
        uint16_t now[TraitsMost]={};
        const unsigned n=sedit::force_policy_traits(w,f,words,[](uint8_t *p)->unsigned {
#ifdef SEDIT_HARNESS
            (void)p;return 0u;
#else
            return static_cast<unsigned>(fn<uint64_t(__fastcall *)(Obj,unsigned)>(GA_2ABF60)(p,3u)&0xFFu);   // the levels his merit adds (25A730)
#endif
        },now,TraitsMost);
        for(unsigned k=0;k<TraitsMost;++k)if(given[f][k]!=now[k])given[f][k]=now[k];
        if(n) {++forces;traits+=n;}
    }
    static unsigned last=~0u,logged;const unsigned sum=forces|(traits<<16);
    if(sum!=last && logged<40) {last=sum;++logged;editor_log("scenario_editor_policy_traits",forces,traits);}
}
static unsigned traits_of(Obj p,uint16_t out[TraitsMost]) {   // any thread
    if(!InterlockedCompareExchange(&active,0,0))return 0;
    const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);if(st<sedit::StRuler || st>sedit::StPlain)return 0;
    const unsigned f=sedit::person_force_of(game_world(),p);if(!f || f>sedit::MaxForce)return 0;
    unsigned n=0;for(unsigned k=0;k<TraitsMost;++k)if(given[f][k])out[n++]=given[f][k];
    return n;
}
static uint64_t __fastcall hook_wait() {const uint64_t r=next_wait();refresh();return r;}
static void install() {
#ifdef SEDIT_HARNESS
    asked=true;
#else
    if(asked || !layout)return;
    asked=true;if(!GA(GA_430526) || !GA(GA_304A70))return;
    next_wait=reinterpret_cast<WaitFn>(image+GA(GA_304A70));
    handle=layout->hook_call(PolicyOwner,GA(GA_430526),GA(GA_304A70),reinterpret_cast<void *>(&hook_wait),reinterpret_cast<void **>(&next_wait),LAYOUT_CHAIN_OK);
    editor_log("scenario_editor_policies_install",handle>0?1u:0u,0);
#endif
}
static void reset() {InterlockedExchange(&active,0);memset(words,0,sizeof(words));memset(given,0,sizeof(given));}
static void clear(unsigned policy) {if(policy<=sedit::MaxPolicy)words[policy]=0;refresh();}
static bool write(const sedit::Op &o) {
    if(!sedit::op_valid(o))return false;
    install();words[o.a]=o.c;InterlockedExchange(&active,1);posts::wake();refresh();
    static unsigned logged;if(logged<12) {++logged;editor_log("scenario_editor_policy_trait",o.a,o.c);}
    return posts::hooked();
}
}
// ---- the letter of a flag: 2AF080(force, u16[2]) gives the one letter every flag and force mark shows (the first of the 국호, else of the ruler's name).
namespace flags {
static const char *const FlagOwner="scenario_editor_flags";
using LetterFn=uint64_t(__fastcall *)(Obj,uint16_t *);
static LetterFn next_letter;
static uint32_t words[sedit::MaxForce+1];static volatile LONG active,used;
static bool bound[sedit::MaxForce+1];   // ships1226 계승: the letter was this force's with the ruler it was made for, so the rulers after him have it too
static int handle;static bool asked;
static uint32_t read(unsigned force) {return force<=sedit::MaxForce?words[force]:0u;}
static wchar_t letter(Obj force) {
    const sedit::World w=game_world();
    for(unsigned f=1;f<=sedit::MaxForce && w.root;++f)if(words[f] && sedit::force_at(w,f)==force)
        return sedit::flag_letter_of(words[f],sedit::field<uint8_t>(force,sedit::off::ForceKingdom),bound[f]?words[f]>>16:sedit::field<uint16_t>(force,sedit::off::ForceRuler));
    return 0;
}
static void bind(const sedit::World &w) {   // at the first player screen, after a load, after an edit
    for(unsigned f=1;f<=sedit::MaxForce && w.root;++f)if(uint8_t *o=words[f]?sedit::force_at(w,f):nullptr)
        bound[f]=bound[f] || ((words[f]>>16)<=sedit::FlagKingdom && (words[f]>>16)==sedit::field<uint16_t>(o,sedit::off::ForceRuler));
}
static void follow(const sedit::World &w,std::vector<sedit::Op> &ops) {   // a save: whose letter it is now
    for(sedit::Op &o:ops)if(o.kind==sedit::OpKind::FlagLetter && o.a<=sedit::MaxForce)if(uint8_t *f=sedit::force_at(w,o.a))
        sedit::letter_follows(o.c,sedit::field<uint8_t>(f,sedit::off::ForceKingdom),sedit::field<uint16_t>(f,sedit::off::ForceRuler),bound[o.a]);
}
static uint64_t __fastcall hook_letter(Obj force,uint16_t *out) {
    const uint64_t r=next_letter(force,out);
    if(!InterlockedCompareExchange(&active,0,0) || !force || !out || !out[0])return r;
    if(const wchar_t c=letter(force)) {out[0]=static_cast<uint16_t>(c);out[1]=0;const LONG n=InterlockedIncrement(&used);if(n<=3)editor_log("scenario_editor_flag_shown",c,static_cast<unsigned>(n));}
    return r;
}
static bool hooked() {
#ifdef SEDIT_HARNESS
    return asked && harness_hooks;
#else
    if(handle<=0 || !layout)return false;const int s=layout->hook_state(handle);return s==LAYOUT_STATE_INSTALLED || s==LAYOUT_STATE_CHAINED;
#endif
}
static void install() {
#ifdef SEDIT_HARNESS
    asked=true;
#else
    if(asked || !layout)return;
    asked=true;static const uint8_t entry[5]={0x48,0x89,0x5C,0x24,0x18};   // mov [rsp+18h],rbx
    const unsigned at=GA(GA_2AF080);
    if(at && !memcmp(image+at,entry,5))if(Obj r=posts::allocate_near()) {
        posts::absolute_jump(r,reinterpret_cast<void *>(&hook_letter));memcpy(r+32,entry,5);posts::absolute_jump(r+37,image+at+5);
        DWORD old=0;VirtualProtect(r,4096,PAGE_EXECUTE_READ,&old);FlushInstructionCache(GetCurrentProcess(),r,4096);
        next_letter=reinterpret_cast<LetterFn>(r+32);
        handle=layout->hook_block(FlagOwner,at,entry,5,r,LAYOUT_ALL_OR_NONE);
    }
    editor_log("scenario_editor_flags_install",hooked()?1u:0u,0);
#endif
}
static void reset() {InterlockedExchange(&active,0);memset(words,0,sizeof(words));memset(bound,0,sizeof(bound));}
static void clear(unsigned force) {if(force<=sedit::MaxForce) {words[force]=0;bound[force]=false;}}
static bool write(const sedit::Op &o) {
    if(!sedit::op_valid(o))return false;
    install();if(!hooked())return false;
    words[o.a]=o.c;bound[o.a]=false;InterlockedExchange(&active,1);
    static unsigned logged;if(logged<24) {++logged;editor_log("scenario_editor_flag_letter",o.a,o.c);}
    return true;
}
}
// ---- 세력별 시정 칸 (map1224-33). The seats of a row stand in the ruler's 주의 (+0x6B at the start, +0x70 how far it may be widened), one object for every force
// that follows it. The fifteen calls of 22D810 whose answer is read for these ten bytes (the 시정 screen 77E8B0 and its press 6D2150, the computer's 53790,
// 56BD0 and 8CAE0, the event 3A7C10) get a copy with this force's numbers; every other caller asks for the name or, by 22F680, for the number of the object,
// which is counted from its address, and keeps the original's. 22ECF0 reads the table itself, so it has a hook of its own.
namespace councils {
static const char *const CouncilOwner="scenario_editor_councils";
using WayFn=Obj(__fastcall *)(Obj);using RoomFn=int(__fastcall *)(Obj,int);
constexpr unsigned Sites=15,WayBytes=0x78,WaySlots=16;
static int handles[Sites+1];static void *next_way[Sites];static RoomFn next_room;static bool asked;
static volatile LONG active,used[2];
static SRWLOCK lock=SRWLOCK_INIT;
alignas(16) static uint8_t copies[sedit::MaxForce+1][sedit::MaxPrinciple+1][WayBytes];
static void *slots[WaySlots];
static int __fastcall always(Obj) {return 1;}   // the original's test (235780) counts the object's number from its address too
static Obj __fastcall hook_way(Obj force) {   // any thread
    const Obj was=fn<Obj(__fastcall *)(Obj)>(GA_22D810)(force);
    if(!InterlockedCompareExchange(&active,0,0) || !force || !was)return was;
    const sedit::World w=game_world();if(!w.root)return was;
    unsigned way=0;for(unsigned k=1;k<=sedit::MaxPrinciple && !way;++k)if(sedit::principle_at(w,k)==was)way=k;
    const unsigned f=way?sedit::council_force(w,force):0u;if(!f || !valid_object(was))return was;
    alignas(16) uint8_t now[WayBytes];memcpy(now,was,WayBytes);if(!sedit::council_view(now,f))return was;
    void *const table=slots;memcpy(now,&table,sizeof(table));
    uint8_t *mine=copies[f][way];
    AcquireSRWLockShared(&lock);const bool same=!memcmp(mine,now,WayBytes);ReleaseSRWLockShared(&lock);
    if(!same) {   // the first call, or an edit in between
        AcquireSRWLockExclusive(&lock);
        if(!slots[3]) {memcpy(slots,*reinterpret_cast<void **>(was),sizeof(slots));slots[3]=reinterpret_cast<void *>(&always);}
        memcpy(mine,now,WayBytes);ReleaseSRWLockExclusive(&lock);
        const LONG n=InterlockedIncrement(&used[0]);if(n<=8)editor_log("scenario_editor_council_way",f|(way<<8),static_cast<unsigned>(n));
    }
    return mine;
}
static int __fastcall hook_room(Obj force,int row) {
    const int was=next_room(force,row);
    if(!InterlockedCompareExchange(&active,0,0) || !force || row<0 || row>=static_cast<int>(sedit::CouncilRows))return was;
    const sedit::World w=game_world();const unsigned f=w.root?sedit::council_force(w,force):0u;const uint32_t rule=f?sedit::council_rules[f][row]:0u;
    if(!rule || !valid_object(fn<Obj(__fastcall *)(Obj)>(GA_22D810)(force)))return was;
    const int v=static_cast<int>(std::min(sedit::council_word_most(rule),sedit::council_word_open(rule)+force[sedit::CouncilExtraAt+row*sedit::CouncilStep]));   // the record that was handed in: the screen's copy moves first
    if(v!=was) {const LONG n=InterlockedIncrement(&used[1]);if(n<=8 || (n&0xFFFF)==0)editor_log("scenario_editor_council_room",f|(static_cast<unsigned>(row)<<8)|(static_cast<unsigned>(was)<<16)|(static_cast<unsigned>(v)<<24),static_cast<unsigned>(n));}
    return v;
}
static bool hooked() {
#ifdef SEDIT_HARNESS
    return asked && harness_hooks;
#else
    if(!layout)return false;
    for(int h:handles) {const int s=h>0?layout->hook_state(h):-1;if(s!=LAYOUT_STATE_INSTALLED && s!=LAYOUT_STATE_CHAINED)return false;}
    return true;
#endif
}
static void install() {
#ifdef SEDIT_HARNESS
    asked=true;
#else
    if(asked || !layout)return;
    asked=true;
    static const unsigned site[Sites]={GA_5383B,GA_5387B,GA_575AF,GA_575D4,GA_575FF,GA_5762A,GA_57655,GA_8D4D9,GA_8D4FE,GA_8D526,GA_8D551,GA_8D57C,GA_3A7C7F,GA_6D2194,GA_77E8E2};
    static const uint8_t entry[5]={0x48,0x89,0x5C,0x24,0x08};   // mov [rsp+8],rbx
    const unsigned at=GA(GA_22ECF0);bool all=at && GA(GA_22D810) && !memcmp(image+at,entry,5);for(unsigned s:site)all=all && GA(s);
    if(all)if(Obj r=posts::allocate_near()) {
        posts::absolute_jump(r,reinterpret_cast<void *>(&hook_room));memcpy(r+32,entry,5);posts::absolute_jump(r+37,image+at+5);
        DWORD old=0;VirtualProtect(r,4096,PAGE_EXECUTE_READ,&old);FlushInstructionCache(GetCurrentProcess(),r,4096);
        next_room=reinterpret_cast<RoomFn>(r+32);
        handles[Sites]=layout->hook_block(CouncilOwner,at,entry,5,r,LAYOUT_ALL_OR_NONE);
        for(unsigned i=0;i<Sites;++i)handles[i]=layout->hook_call(CouncilOwner,GA(site[i]),GA(GA_22D810),reinterpret_cast<void *>(&hook_way),&next_way[i],LAYOUT_ALL_OR_NONE);
    }
    unsigned standing=0;for(unsigned i=0;i<=Sites;++i)if(handles[i]>0) {const int s=layout->hook_state(handles[i]);if(s==LAYOUT_STATE_INSTALLED || s==LAYOUT_STATE_CHAINED)standing|=1u<<i;}
    editor_log("scenario_editor_councils_install",standing,hooked()?1u:0u);
#endif
}
static void reset() {InterlockedExchange(&active,0);sedit::clear_council_rules();}
static void clear(unsigned force,unsigned row) {if(force<=sedit::MaxForce && row<sedit::CouncilRows)sedit::council_rules[force][row]=0;}
static bool write(const sedit::Op &o) {
    if(!sedit::op_valid(o))return false;
    install();if(!hooked() || !sedit::apply_council_rule(o))return false;
    InterlockedExchange(&active,1);
    static unsigned logged;if(logged<24) {++logged;editor_log("scenario_editor_council_rule",o.a|(o.b<<8),o.c);}
    return true;
}
}
// ---- 계승: 28F910 writes a new ruler into the same record, so all that is kept by the force's number stays. 2DA030(officer, base, ...) alone puts another force on a number: what the
// edits gave to the old one ends with it. The first edit of such a kind (sedit::of_force: the ship, the formation, the letter, the council of a force) puts the hook in, whichever it is.
// audit1226-2: it stood among the hooks of the ships until then, so a force born on a dead one's number had the letter and the council of the dead one in a scenario without ships.
namespace new_force {
static const char *const NewForceOwner="scenario_editor_new_force";
using NewForceFn=Obj(__fastcall *)(Obj,Obj,int,unsigned,int);
static NewForceFn next_force;static int handle;static bool asked;
static volatile LONG own;   // the editor itself makes a force (call_new_force): the old number's edits are his too
static void taken(unsigned force) {
    EditGuard guard;std::vector<sedit::Op> &ops=edit::current.ops;
    if(std::none_of(ops.begin(),ops.end(),[&](const sedit::Op &o){return sedit::of_force(o,force);}))return;
    sedit::note_reborn(ops,force);for(unsigned s=0;s<sedit::ShipStages;++s)sedit::form_rules().stage[force][s]=0;
    for(unsigned p=0;p<sedit::FormPlaces;++p)sedit::form_rules().land[force][p]=0;
    flags::clear(force);for(unsigned r=0;r<sedit::CouncilRows;++r)councils::clear(force,r);
    editor_log("scenario_editor_force_reborn",force,0);
}
static Obj __fastcall hook_force(Obj officer,Obj base,int a,unsigned b,int c) {
    Obj force=next_force(officer,base,a,b,c);
    if(force && !InterlockedCompareExchange(&own,0,0)) {const sedit::World w=game_world();for(unsigned f=1;f<=sedit::MaxForce && w.root;++f)if(sedit::force_at(w,f)==force) {taken(f);break;}}
    return force;
}
static bool hooked() {
#ifdef SEDIT_HARNESS
    return asked && harness_hooks;
#else
    if(handle<=0 || !layout)return false;const int s=layout->hook_state(handle);return s==LAYOUT_STATE_INSTALLED || s==LAYOUT_STATE_CHAINED;
#endif
}
static void install() {
#ifdef SEDIT_HARNESS
    asked=true;
#else
    if(asked || !layout)return;
    asked=true;static const uint8_t entry[5]={0x40,0x55,0x53,0x56,0x57};   // push rbp, rbx, rsi, rdi
    const unsigned at=GA(GA_2DA030);
    if(at && !memcmp(image+at,entry,5))if(Obj r=posts::allocate_near()) {
        posts::absolute_jump(r,reinterpret_cast<void *>(&hook_force));memcpy(r+32,entry,5);posts::absolute_jump(r+37,image+at+5);
        DWORD old=0;VirtualProtect(r,4096,PAGE_EXECUTE_READ,&old);FlushInstructionCache(GetCurrentProcess(),r,4096);
        next_force=reinterpret_cast<NewForceFn>(r+32);
        handle=layout->hook_block(NewForceOwner,at,entry,5,r,LAYOUT_ALL_OR_NONE);
    }
    if(!hooked())fail_note::add("editor.new_force","hook");
    editor_log("scenario_editor_new_force_install",hooked()?1u:0u,0);
#endif
}
}
