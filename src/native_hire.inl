// [game_flow] hire_editor (hire1217, user 2026-12-17 「메인화면에 고용무장 편집기」 「상한 조정하는기능은 끄자. 나머진 제안대로」): the rules of
// 고용무장 candidates, set in the title window (native_hire_window.inl) and kept in 기능설정.ini [hire_editor], so every save follows them.
// Original (1a4a447d; San14Library docs/orig/rules_people.md 9.8):
//   335C20 makes a force's candidates of the month; at 3369DF (CALL 22AE40) one candidate has its type (+0x1C5, 1..4), sex (+0xA9), abilities
//     (33D0D0) and traits (243300). The site is inside the candidate loop on purpose: 335C20 reads stack it never set (ability dice 1..3),
//     so a wrapper around the whole call would change the original's own result even while every setting is the original one.
//   3359B0 (tail JMP 336B2B new game, CALL 431DCC month start) clears and refills the candidates; the manager 331300 has +8 = places left of 200.
//   232800(force) = cap of the lord's rank (22F1E0) - the force's list +0x260. 2250F0 refuses to put an officer over the cap into that list
//     and a load fills the list through it, so after a demotion the list can miss officers. Read by the hire screen at 70FD20, 74C160, 77F678.
//   2801C0 = is a beaten officer caught; for a 고용무장 (+0x15E bit 14) caught means he leaves the force (2E3020 -> 266780). Asked at
//     25CCC1 (army beaten) and 2886FB (base fallen). 2801C0's own entry belongs to ccz_bands.
// Mod: traits / abilities are written again with the original writers when the settings differ from the original; hired officers of computer
// forces follow the same rules; the cap itself is never changed. Switch off = every site gives the original's answer.
#include "game_addresses.h"
#include "hire_settings.h"
namespace hire {
static const unsigned kCandidate=GA(GA_3369DF),kNewGame=GA(GA_336B2B),kMonth=GA(GA_431DCC),kRoomA=GA(GA_70FD20),kRoomB=GA(GA_74C160),kRoomC=GA(GA_77F678),
    kBeaten=GA(GA_25CCC1),kFallen=GA(GA_2886FB);
static const unsigned kVoice=GA(GA_22AE40),kRefill=GA(GA_3359B0),kRoom=GA(GA_232800),kCaught=GA(GA_2801C0);
constexpr unsigned kFirst=4201,kLast=4400,kPlaces=200;
static bool goes_to(unsigned site,unsigned char opcode,unsigned target) {return site && target && image[site]==opcode && site+5+*reinterpret_cast<int *>(image+site+1)==target;}
static bool call_to(unsigned site,unsigned target) {return goes_to(site,0xE8,target);}
bool guards_match() {
    return call_to(kCandidate,kVoice) && goes_to(kNewGame,0xE9,kRefill) && call_to(kMonth,kRefill) && call_to(kRoomA,kRoom) && call_to(kRoomB,kRoom) &&
        call_to(kRoomC,kRoom) && call_to(kBeaten,kCaught) && call_to(kFallen,kCaught);
}
static bool is_on() {return mod_features.hire_editor;}
// hire1217-17 (user photo: empty 개성 1, officers without any): the game reads a trait place with 232030, which answers 0 for a trait whose
// flag 4 (1707A0) is off. Such a trait written to a candidate is an empty place, so it is neither offered nor rolled.
static bool shows(int id) {
    Obj t=table(0x7DD18,static_cast<unsigned>(id),hire_model::kTraits-1);
    return hire_model::usable(id) && t && valid(t) && fn<bool(__fastcall *)(Obj,unsigned)>(GA(GA_1707A0))(t,4);
}
// Used only where the game's 66 own traits all pass (records read and the flags as in a game); else nothing is held back.
static bool can_tell() {for(const hire_model::Original &o:hire_model::kOriginal)if(!shows(o.id))return false;return true;}
static bool seen_hidden[hire_model::kTraits];   // logged once each
static bool hidden(int id) {   // call after can_tell()
    if(shows(id))return false;
    if(!seen_hidden[id]) {seen_hidden[id]=true;log_event("hire_hidden_trait",static_cast<unsigned>(id));}
    return true;
}
static unsigned hidden_n;
static unsigned traits_now(const hire_model::Config &c,int type) {return static_cast<unsigned>(hire_model::enabled(c,type)|(hire_model::enabled(c,type+1)<<16));}   // log: two types in one number
static unsigned made,traits_set,stats_set;   // this refill, game thread (logged by refill)
static uint32_t seed_of(unsigned id,int salt) {   // the game's own stateless roll (date and the world's seed), then this candidate's number
    return fn<unsigned(__fastcall *)(int,int,int,int,int,int)>(GA(GA_3FDAF0))(0x7FFFFFFF,1,salt,0,0,0)^(id*0x9E3779B1u);
}
static void rewrite(Obj p) {
    ++made;
    const unsigned type=p[0x1C5],id=word(p,0x10);
    if(type<1 || type>4)return;
    hire_model::Config c=hire_settings::get();
    if(!hire_model::stats_original(c)) {
        int v[hire_model::kStats];hire_model::roll_stats(c,static_cast<int>(type),seed_of(id,0x2E5),v);
        for(int s=0;s<hire_model::kStats;++s)fn<void(__fastcall *)(Obj,unsigned,int)>(GA(GA_33D0D0))(p,static_cast<unsigned>(s),v[s]);
        ++stats_set;
    }
    const int kind=static_cast<int>(type)-1;
    if(!hire_model::traits_original(c,kind)) {
        hidden_n=0;
        if(can_tell())for(int i=1;i<hire_model::kTraits;++i)if(c.on[kind][i] && hidden(i)) {c.on[kind][i]=0;++hidden_n;}
        int t[hire_model::kMaxTraits]={};const int n=hire_model::roll_traits(c,static_cast<int>(type),p[0xA9]!=0,seed_of(id,0x71B),t);
        // 227D30 cleared the nine places before the original wrote at most three
        for(int s=0;s<hire_model::kMaxTraits;++s)fn<void(__fastcall *)(Obj,unsigned,int)>(GA(GA_243300))(p,static_cast<unsigned>(s),s<n?t[s]:0);
        ++traits_set;
    }
}
static void __fastcall candidate(Obj p) { COST_SCOPE("hire::candidate");
    if(is_on() && p)rewrite(p);
    fn<void(__fastcall *)(Obj)>(kVoice)(p);
}
static unsigned held(int force) {   // officers in the 고용무장 places 4201..4400; force < 0 = all
    unsigned n=0;
    for(unsigned id=kFirst;id<=kLast;++id) {
        Obj p=table(0x158,id,6000);
        if(valid(p) && (force<0 || p[0x165]==force))++n;
    }
    return n;
}
// 「고용무장 상한 버그」: this build already counts the places again (32AEA0) at every new game and load (336AD0), so a difference is not
// expected here. It is checked at every refill, logged, and the original's own count runs again when it is there.
static void check_places(Obj manager,bool new_game) {
    if(!manager)return;
    const unsigned used=held(-1);const int left=static_cast<int>(dword(manager,8));
    const bool wrong=left!=static_cast<int>(kPlaces-used);
    log_event("hire_places",used,static_cast<unsigned>(left),(new_game?1u:0u)|(wrong?2u:0u));
    if(wrong)fn<void(__fastcall *)(Obj)>(GA(GA_32AEA0))(manager);
}
static int refill_with(Obj manager,bool new_game) {
    const bool run=is_on();
    if(run)check_places(manager,new_game);
    made=traits_set=stats_set=hidden_n=0;
    const int n=fn<int(__fastcall *)(Obj)>(kRefill)(manager);
    if(run)log_event("hire_candidates",made,traits_set,stats_set);
    if(run && hidden_n)log_event("hire_hidden_traits",hidden_n);   // chosen before this rule
    return n;
}
static int __fastcall refill_new(Obj manager) { COST_SCOPE("hire::refill");return refill_with(manager,true);}
static int __fastcall refill_month(Obj manager) { COST_SCOPE("hire::refill");return refill_with(manager,false);}
static int64_t __fastcall room(Obj force) { COST_SCOPE("hire::room");
    const int64_t v=fn<int64_t(__fastcall *)(Obj)>(kRoom)(force);
    if(!is_on() || !valid(force) || static_cast<int>(v)<1)return v;
    const unsigned rank=force[0x47];
    Obj title=table(0x78490,rank<0xD?rank:0,12);if(!valid(title))return v;
    const int cap=static_cast<int>(fn<int64_t(__fastcall *)(Obj)>(GA(GA_22F1E0))(title));
    const unsigned own=(*reinterpret_cast<unsigned(__fastcall **)(Obj)>(pointer(force,0)+0x60))(force);
    const unsigned has=held(static_cast<int>(own));
    const int real=hire_model::room(static_cast<int>(v),cap,static_cast<int>(has));
    if(real!=static_cast<int>(v))log_event("hire_room",own,static_cast<unsigned>(cap)|(has<<16),static_cast<unsigned>(static_cast<int>(v)));
    return real;
}
static int __fastcall caught(Obj p,Obj by) { COST_SCOPE("hire::caught");
    if(is_on() && p && (word(p,0x15E)&0x4000) && !hire_settings::get().resign) {   // not caught: he withdraws as any officer does
        log_event("hire_stays",word(p,0x10),p[0x165]);
        return 0;
    }
    return fn<bool(__fastcall *)(Obj,Obj)>(kCaught)(p,by)?1:0;
}
static CallLink links[7];static CodeLink new_game;
static volatile LONG installed;
bool install() {
    if(!guards_match()) {log_event("hire_guard_rejected");return false;}
    Obj relay=allocate_near(image+kCandidate);if(!relay)return false;
    const struct {unsigned site;void *to;} rows[7]={{kCandidate,reinterpret_cast<void *>(&candidate)},{kMonth,reinterpret_cast<void *>(&refill_month)},{kRoomA,reinterpret_cast<void *>(&room)},{kRoomB,reinterpret_cast<void *>(&room)},
        {kRoomC,reinterpret_cast<void *>(&room)},{kBeaten,reinterpret_cast<void *>(&caught)},{kFallen,reinterpret_cast<void *>(&caught)}};
    bool ok=true;DWORD old;
    for(unsigned i=0;i<7;++i)absolute_jump(relay+32*i,rows[i].to);
    absolute_jump(relay+224,reinterpret_cast<void *>(&refill_new));
    ok=prepare_link(new_game,kNewGame,0xE9,relay+224);
    for(unsigned i=0;i<7 && ok;++i)ok=call_prepare(links[i],rows[i].site,relay+32*i);
    if(!ok || !VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),relay,256)) {
        VirtualFree(relay,0,MEM_RELEASE);log_event("hire_prepare_rejected");return false;
    }
    if(!publish_link(new_game)) {log_event("hire_publish_rejected",7);return false;}
    for(unsigned i=0;i<7;++i)if(!call_publish(links[i])) {log_event("hire_publish_rejected",i);while(i)call_restore(links[--i]);restore_link(new_game);return false;}
    InterlockedExchange(&installed,1);
    log_event("hire_installed",traits_now(hire_settings::get(),0),traits_now(hire_settings::get(),2));
    return true;
}
}
