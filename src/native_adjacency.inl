#include "base_roster.h"
#include "game_addresses.h"
/* Keep native unit stats and change only their regional multiplier.
 * 2A8D40 serves unit estimates as well as the combat score stage; 16B880
 * supplies the other native regional consumer with its actual opponent. */
using Adjacency = float(__fastcall *)(Obj,int,int *);
static Adjacency original_adjacency;
#include "expert_combat_settings.h"
#include "adjacency_ramp_bridge.h"
struct CombatScope { unsigned first,second; bool fixed,player_battle,first_unit,second_unit; };
static __declspec(thread) CombatScope combat_scope;
struct ExpertUnitScope { Obj army;bool active; };
static __declspec(thread) ExpertUnitScope expert_unit_scope;
using ExpertUnitPower=float(__fastcall *)(Obj,Obj,int,int);
static ExpertUnitPower original_expert_unit_power;
static Obj expert_option(Obj options,unsigned key) {
    return options+(key==4?0x24C:0x264);
}
static unsigned __fastcall expert_native_adjacency_option(Obj options,unsigned key,unsigned preset) { COST_SCOPE("battle_expert_native_adjacency_option");
    unsigned value=fn<unsigned(__fastcall *)(Obj,unsigned,unsigned)>(GA(GA_3EC920))(options,key,preset);
    // Keep the native regional count and force traits. The packed settings
    // themselves are interpreted only for a unit in an actual player battle.
    return (key==4 || key==5) && expert_combat::tagged(value)?100:value;
}
static void log_bonus(const char *kind,unsigned force,unsigned opponent,int score,float native,float used) {
#ifdef NO_RUNTIME_LOG
    (void)kind;(void)force;(void)opponent;(void)score;(void)native;(void)used;
#else
    if(!diagnostic_logging)return;
    AcquireSRWLockExclusive(&log_lock);
    {
        char line[256];SYSTEMTIME t;GetLocalTime(&t);
        int n=sprintf_s(line,"%04u-%02u-%02u %02u:%02u:%02u %s force=%u opponent=%u score=%d native=%.6f used=%.6f\r\n",
            t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond,kind,force,opponent,score,native,used);
        if(n>0)log_queue.push(log_path,line,static_cast<DWORD>(n),reuse_log_handle!=0);   // same queue, same order
    }
    ReleaseSRWLockExclusive(&log_lock);
#endif
}
static unsigned combat_record_force(Obj record) {
    if(!record)return 0;
    unsigned id=word(record,0),kind=dword(record,4);
    if(kind==27) {
        Obj army=table(0x7E838,id,500);
        return valid(army)?army_force(army):0;
    }
    if(kind==11 && id>0 && id<=3000) {
        Obj building=table(0x6DA98,id,3000);
        return valid(building)?building[0x13]:0;
    }
    if(kind==5 || kind==6) {
        if(kind==6) {if(!base_roster::gate(id+51))return 0;id+=51;}
        else if(!base_roster::city(id))return 0;
        Obj goal=fn<Obj(__fastcall *)(Obj,unsigned)>(GA(GA_32E3B0))(world(),id);
        Obj owner=valid(goal)?fn<Obj(__fastcall *)(Obj)>(GA(GA_22E3E0))(goal):nullptr;
        if(!valid(owner))return 0;
        return (*reinterpret_cast<unsigned(__fastcall **)(Obj)>(pointer(owner,0)+0x60))(owner);
    }
    return 0;
}
static float __fastcall expert_unit_power(Obj army,Obj city,int parts,int kind) { COST_SCOPE("battle_expert_unit_power");
    ExpertUnitScope previous=expert_unit_scope;
    expert_unit_scope={army,true};
    float result=original_expert_unit_power(army,city,parts,kind);
    expert_unit_scope=previous;
    // 2026-11-20 user "의용병 무리는 사기에의한 부대 공군/방어 스탯 변화를 크게": a live band's factor (1 for every other army)
    if(auto power=band_power_fn)if(army)result*=power(army);
    return result;
}
static unsigned expert_field_force(Obj army,Obj city) {
    if(valid(army))return army_force(army);
    Obj owner=valid(city)?fn<Obj(__fastcall *)(Obj)>(GA(GA_22E3E0))(city):nullptr;
    return valid(owner)?(*reinterpret_cast<unsigned(__fastcall **)(Obj)>(pointer(owner,0)+0x60))(owner):0;
}
static Obj __fastcall expert_field_stats(Obj context,Obj entries) { COST_SCOPE("battle_expert_field_stats");
    CombatScope previous=combat_scope;
    ExpertUnitScope previous_unit=expert_unit_scope;
    if(enabled && context) {
        combat_scope={};
        Obj army=pointer(context,0x98),opponent=pointer(context,0xA8);
        unsigned a=expert_field_force(army,pointer(context,0xA0));
        unsigned b=expert_field_force(opponent,pointer(context,0xB0)),player=player_force();
        if(a>0 && a<46 && b>0 && b<46) {
            bool enemies=a!=b && fn<int(__fastcall *)(unsigned,unsigned)>(GA(GA_2CC630))(a,b)!=0;
            combat_scope={a,b,enemies && a!=player && b!=player,
                enemies && player && (a==player || b==player),valid(army),valid(opponent)};
        }
        expert_unit_scope={army,true};
    }
    Obj result=fn<Obj(__fastcall *)(Obj,Obj)>(GA(GA_16C830))(context,entries);
    expert_unit_scope=previous_unit;combat_scope=previous;
    return result;
}
static void __fastcall combat_pair_scores(Obj pair,Obj history,Obj output) { COST_SCOPE("battle_combat_pair_scores");
    CombatScope previous=combat_scope;
    combat_scope={};
    unsigned player=player_force();
    if(enabled && pair && (player || observer_mode())) {
        combat_scope.first=combat_record_force(pointer(pair,0));
        combat_scope.second=combat_record_force(pair+8);
        unsigned a=combat_scope.first,b=combat_scope.second;
        bool enemies=a>0 && a<46 && b>0 && b<46 && a!=b &&
            fn<int(__fastcall *)(unsigned,unsigned)>(GA(GA_2CC630))(a,b)!=0;
        combat_scope.fixed=enemies && a!=player && b!=player;
        combat_scope.player_battle=enemies && player && (a==player || b==player);
        combat_scope.first_unit=pointer(pair,0) && dword(pointer(pair,0),4)==27;
        combat_scope.second_unit=dword(pair+8,4)==27;
    }
    fn<void(__fastcall *)(Obj,Obj,Obj)>(GA(GA_16AFE0))(pair,history,output);
    combat_scope=previous;
}
// Per-mille-of-a-percent regional rate the NATIVE adjacency function itself applied for `force` (build 25953386 conflict 1,
// docs/HISTORY.md): 1a4a447d (2B2A90) applies the AI rate in every mode: AI force and AI level (E58==0: cfg+0x134,
// else cfg+0x28) 3 -> 16, above 3 -> 24. cfg = the E58 flag address minus 0xE58 (same object native 3E9C90 returns).
static int adjacency_native_rate(unsigned force) {
    unsigned player=player_force();
    if(player && force==player)return 4;
    Obj cfg=image+GA(GA_1A4AAE8)-0xE58;
    int level=static_cast<int>(dword(cfg,0xE58)==0?dword(cfg,0x134):dword(cfg,0x28));
    return level==3?16:level>3?24:4;
}
static float contextual_adjacency_core(Obj tile,int force,int *occupation_score) { COST_SCOPE("battle_contextual_adjacency");
    // Native code retains unit/officer/formation stats and exact occupation.
    float native=original_adjacency(tile,force,occupation_score);
    if(!enabled || !occupation_score || !valid(tile))return native;
    int score=*occupation_score;
    if(score<0 || score>900)return native;
    // [battle_rules] adjacency_ramp (2026-12-26, SAN14F_adjacency.dll): the score the army has charged so far. Empty cell = the original's score.
    if(int (*const charged)(int)=adjacency_ramp_bridge::score)if(score>0) {
        const int now=charged(score);
        if(now!=score) {native=1.0f+(native-1.0f)*static_cast<float>(now)/static_cast<float>(score);score=now;}
    }
    unsigned opponent=static_cast<unsigned>(force)==combat_scope.first?combat_scope.second:combat_scope.first;
    bool first=static_cast<unsigned>(force)==combat_scope.first;
    bool member=first || static_cast<unsigned>(force)==combat_scope.second;
    if(combat_scope.fixed && member) {
        // AI-vs-AI fixed path: 4 percent on every build (user 2026-11-05: intended design to help AI expansion; the new
        // original's 16/24 AI step is deliberately not followed). Player battles still subtract adjacency_native_rate below.
        return 1.0f+static_cast<float>(score)*4.0f*0.0001f;
    }
    bool unit=expert_unit_scope.active?
        valid(expert_unit_scope.army) && army_force(expert_unit_scope.army)==static_cast<unsigned>(force):
        combat_scope.player_battle && member && (first?combat_scope.first_unit:combat_scope.second_unit);
    bool applicable=!combat_scope.first || (combat_scope.player_battle && member);
    if(unit && applicable &&
       dword(image,GA(GA_1A4AAE8))==0) {
        unsigned key=static_cast<unsigned>(force)==player_force()?4:5;
        unsigned value=dword(expert_option(image+GA(GA_1A49C98),key),0);
        if(expert_combat::encoded(value)) {
            auto settings=expert_combat::decode(value);
            // Native already contains 1 + score*(rate + native force traits)/10000 (rate 4, or the AI 16/24 on 1a4a447d).
            return native+expert_combat::multiplier(settings,score)-
                   (1.0f+static_cast<float>(score)*static_cast<float>(adjacency_native_rate(static_cast<unsigned>(force)))*0.0001f);
        }
    }
    // Build 25953386 (user 2026-11-05): the original applies the AI 16/24 percent step in expert mode (E58==0) too, where the
    // previous build never did. Outside the encoded settings above, expert mode must give the previous build's result: remove the excess.
    if(dword(image,GA(GA_1A4AAE8))==0) {
        int excess=adjacency_native_rate(static_cast<unsigned>(force))-4;
        if(excess>0)native-=static_cast<float>(score)*static_cast<float>(excess)*0.0001f;
    }
    static volatile LONG player_samples,outside_samples;
    bool pair=combat_scope.first && combat_scope.second;
    volatile LONG *counter=pair?&player_samples:&outside_samples;
    if(InterlockedIncrement(counter)<=12)
        log_bonus(pair?"adjacency_native_pair_preserved":"adjacency_outside_pair_preserved",static_cast<unsigned>(force),opponent,score,native,native);
    return native;
}
// local100 diagnostics (user 2026-11-12: 장포 on 저산 shows 공군 1114 -> 2168, x1.946, where the original term for
// 지세활용 gives x1.05 with the data value 5). Read only. For a unit of the player force whose common multiplier is being
// computed: the doctrine value the original terrain term reads (22DB30(force, 0x30)), the terrain category of the tile
// the unit stands on (2 = mountain, 4 = river: the term applies), the occupation score, and the regional multiplier the
// original returned and the one the mod returned. One pair of lines per unit and tile, 300 pairs at most.
static float __fastcall contextual_adjacency(Obj tile,int force,int *occupation_score) {
    const float used=contextual_adjacency_core(tile,force,occupation_score);
#ifndef NO_RUNTIME_LOG
    if(diagnostic_logging && expert_unit_scope.active && valid(expert_unit_scope.army) && static_cast<unsigned>(force)==player_force()) {
        static volatile LONG lines;static unsigned last_army,last_hex;
        Obj army=expert_unit_scope.army;const unsigned hex=word(army,0x2A);unsigned id=0;
        for(unsigned i=1;i<=500 && !id;++i)if(table(0x7E838,i,500)==army)id=i;
        if((id!=last_army || hex!=last_hex) && InterlockedIncrement(&lines)<=300) {
            last_army=id;last_hex=hex;
            Obj owner=table(0xDF30,static_cast<unsigned>(force),51);
            const int doctrine=valid(owner)?fn<int(__fastcall *)(Obj,unsigned)>(GA(GA_22DB30))(owner,0x30):-1;
            Obj here=hex<48400?table(0xE270,hex,48399):nullptr;
            Obj terrain=valid(here) && here[0x10]<0x1F?pointer(world(),0x73860+here[0x10]*8):nullptr;
            const unsigned category=valid(terrain)?terrain[0x42]:255u,kind=valid(here)?here[0x10]:255u;
            log_event("terrain_probe",id,static_cast<unsigned>(doctrine),(kind<<8)|category);   // value = 지세활용 값, hex = 지형 종류<<8 | 분류
            log_event("terrain_probe_adj",static_cast<unsigned>(occupation_score?*occupation_score:-1),
                      static_cast<unsigned>(original_adjacency(tile,force,occupation_score)*10000.0f),static_cast<unsigned>(used*10000.0f));   // army = 점령 점수, value = 원작 배율 x10000, hex = 모드 배율 x10000
        }
    }
#endif
    return used;
}
