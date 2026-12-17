// [combat] ai_tactic_rate (child of ai_tactic_order), SAN14_CombatAI.dll only.
// 2026-12-12 user 「전투 dll 컴퓨터 출진전법 우선순위에 종속키를 하나 둘려고해 선택기로 선택할 수 있어야하는기능이고 … 1안은 플레이어
// 전법발동률을 컴퓨터군단 수준으로 (시작한 난이도에 맞춰서) 2안은 컴퓨터 군단 전법발동률을 난이도 무관하게 플레이어수준으로」, then
// 「인접효과는 필요없고 전법발동률만 바꿔」.
// Original (16C830, the per-candidate tactic roll; San14Library rules_combat_effects.md E1): p = u x P/100 x t/100 x f. P comes from
// `attacker force == 330B90(world+0x871E8)` (the player force): player 16/8/4/4/4, computer 4/4/4/4/16 by difficulty 3EC370
// (PE 141A4BA50/5C/68, 141A4BA38/AE8). Only that comparison is touched: the CALL 330B90 at 16CC08 is followed by `cmp r13,rax`
// (r13 = attacker force), so a relay passes r13 along and the answer decides which P row the original reads.
//   mode 1: no attacker is the player there -> everyone uses the computer row (ultimate: the player 4 -> 16).
//   mode 2: every attacker is the player there -> everyone uses the player row (ultimate: the computer 16 -> 4).
// The adjacency factor f, the formation / terrain values and every other use of the player force stay original. Switch off, no player
// force (observer) or a changed byte pattern = original.
// 2026-12-12 user 「그럼 로그를 찍어서 어느경로로 터졌는지 정확히 볼 수 있어야지」: the original prints every candidate through its debug
// printer 369030 (CALL at 16CD65: category 0x1C, format, unit name, tactic name = tactic+0x10, p as double, "TRUE"/"FALSE"). While the
// switch is on that CALL also goes through a relay: the printer still runs, and the diagnostic build writes one line per candidate,
// `tactic_roll` (see roll_print). Same journal row as the compare (kCombatTacticRate); a changed CALL there only skips the line.
namespace tactic_rate_hook {
// The answer the original compares with the attacker (pure; split_module_fixture checks every case).
static Obj pick(bool on,unsigned mode,Obj player,Obj attacker) {
    if(!on || !mode || mode>2 || !player || !attacker)return player;
    return mode==1?(attacker==player?nullptr:player):attacker;
}
// The compare of the candidate now being rolled, for the debug-print line that follows it in the same loop pass (game thread only).
struct LastCompare {bool valid,player,player_row,changed;};
static LastCompare last;
static Obj __fastcall player_force_at_roll(Obj player_slot,Obj attacker) { COST_SCOPE("tactic_rate:player_force");
    Obj player=fn<Obj(__fastcall *)(Obj)>(GA(GA_330B90))(player_slot);
    const unsigned mode=mod_features.ai_tactic_rate_mode;
    const bool on=mod_features.ai_tactic_order && mod_features.ai_tactic_rate;
    Obj answer=pick(on,mode,player,attacker);
    last={true,player && attacker==player,attacker!=nullptr && attacker==answer,player && attacker && (attacker==player)!=(attacker==answer)};
    if(!on || !mode || !player || !attacker)return answer;   // the original answer; nothing to count
#ifndef NO_RUNTIME_LOG
    // one line per game day: mode, rolls whose row changed (player -> computer row in mode 1, computer -> player row in mode 2), all rolls
    static int day=-1;static unsigned changed,rolls;
    if(day!=game_day()) {
        if(day>=0 && rolls)log_event("tactic_rate_day",mode,changed,rolls);
        day=game_day();changed=rolls=0;
    }
    ++rolls;if((attacker==player)!=(attacker==answer))++changed;
#endif
    return answer;
}
// tactic_roll: army = tactic number ((tactic - world+0x774D0 table) / 0x90, as 235090; 999 = outside the table), value = p x 100 before the 100 % cap
// (1600 = 16.00 %), hex bits: 0 success (the original's TRUE), 1 attacker is the player force, 2 P read from the player row,
// 3 the row was changed by this switch, 4-5 mode, 7 no compare seen before this line (should not happen).
static void __fastcall roll_print(unsigned category,const void *format,const void *who,const unsigned char *tactic_name,double p,
                                  const char *result) { COST_SCOPE("tactic_rate:roll_print");
#ifndef NO_RUNTIME_LOG
    if(category==0x1C && tactic_name && result) {
        const Obj w=world();const Obj table=w?pointer(w,0x774D0):nullptr;const Obj tactic=const_cast<Obj>(tactic_name-0x10);
        const long long id=table?(tactic-table)/0x90:-1;
        const unsigned scaled=p>0?static_cast<unsigned>(p*100.0+0.5):0u;
        const unsigned flags=(result[0]=='T'?1u:0u)|(last.player?2u:0u)|(last.player_row?4u:0u)|(last.changed?8u:0u)|
                             ((mod_features.ai_tactic_rate_mode&3u)<<4)|(last.valid?0u:0x80u);
        log_event("tactic_roll",id>=0 && id<200?static_cast<unsigned>(id):999u,scaled,flags);
    }
#endif
    last.valid=false;
    fn<void(*)(unsigned,const void *,...)>(GA(GA_369030))(category,format,who,tactic_name,p,result);
}
// mov rdx,r13 ; jmp [rip+0] player_force_at_roll
static const unsigned char kRelayHead[]={0x4C,0x89,0xEA};
static const unsigned char kAfterCall[]={0x4C,0x3B,0xE8};   // cmp r13,rax right after the CALL
static CallLink link,print_link;
static Obj relay;
static bool ready,print_ready;
static constexpr unsigned kPrintRelay=0x40;   // second stub on the same relay page: jmp [rip+0] roll_print
static bool print_site_matches() {
    const unsigned site=GA(GA_16CD65),target=GA(GA_369030);
    if(!image || !site || !target || image[site]!=0xE8)return false;
    int delta=0;memcpy(&delta,image+site+1,4);
    return image+site+5+delta==image+target;
}
static bool site_matches() {
    const unsigned site=GA(GA_16CC08),target=GA(GA_330B90);
    if(!image || !site || !target || image[site]!=0xE8)return false;
    int delta=0;memcpy(&delta,image+site+1,4);
    return image+site+5+delta==image+target && memcmp(image+site+5,kAfterCall,sizeof(kAfterCall))==0;
}
// 0 = prepared (or off), 1 = the CALL / its compare changed, 2 = prepare failed.
static unsigned prepare() { COST_SCOPE("tactic_rate:prepare");
    link=CallLink{};print_link=CallLink{};ready=print_ready=false;last={};
    if(!mod_features.ai_tactic_rate)return 0;
    if(!site_matches())return 1;
    if(!relay)relay=allocate_near(image+GA(GA_16CC08),0x1000);
    if(!relay)return 2;
    DWORD old=0;
    if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READWRITE,&old))return 2;
    memcpy(relay,kRelayHead,sizeof(kRelayHead));
    absolute_jump(relay+sizeof(kRelayHead),reinterpret_cast<void *>(&player_force_at_roll));
    absolute_jump(relay+kPrintRelay,reinterpret_cast<void *>(&roll_print));
    bool ok=call_prepare(link,GA(GA_16CC08),relay);
    // the log site is optional: a foreign CALL there leaves the feature on without tactic_roll lines
    if(ok && print_site_matches())print_ready=call_prepare(print_link,GA(GA_16CD65),relay+kPrintRelay);
    if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),relay,0x60))ok=false;
    if(!ok)return 2;
    ready=true;return 0;
}
static void restore() { COST_SCOPE("tactic_rate:restore");
    call_restore(print_link);call_restore(link);ready=print_ready=false;
}
static bool publish() { COST_SCOPE("tactic_rate:publish");
    if(!mod_features.ai_tactic_rate)return true;   // an off switch is not a publish failure
    int delta=0;memcpy(&delta,image+link.site+1,4);
    const bool ok=ready && image[link.site]==0xE8 && delta==link.original && call_publish(link);
    if(!ok)restore();
    const bool printing=ok && print_ready && call_publish(print_link);
    if(ok && print_ready && !printing) {call_restore(print_link);print_ready=false;}
#ifndef NO_RUNTIME_LOG
    log_event("tactic_rate_installed",ok?1u:0u,mod_features.ai_tactic_rate_mode,printing?1u:0u);   // hex 1 = tactic_roll lines on
#endif
    return ok;
}
}   // namespace tactic_rate_hook
