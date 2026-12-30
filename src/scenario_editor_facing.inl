// 진형 방향 전투 (facing1228; edui1228-11, user 2026-12-28 「방향별 진형값을 시나리오별로 종속되게 만들고. 방향별 공격기능을 원작 기본값으로 바꿔줘」): a scenario may say which cells a
// formation attacks, seen from its front, and how much an ordinary attack from the side or from behind hurts it (facing_rules.h). A formation it says nothing about fights as in the
// original: its troops go through the original's own code (rule_for). A package of its own (SAN14F_facing.dll) and a switch of 게임성 until local781; the editor's since edui1228-5, 17.
// Included by scenario_editor_dll.cpp after the hooks of the formations; ours go in with the first such edit of a game (fixdefs::apply_form).
// Original: 171160 makes the list of who fights, for each troop 171820(list, record, cell, reach) at 171359. That one asks 2A9A80 for the cells around (171901), keeps every enemy on
// them, and turns the model to one of them with 2EE750(troop, cells) at 172196. 16B730 works out the ordinary damage of one direction; its last CALL (16B925 -> 369030, an empty
// function) comes when the damage stands in out +20h, rsi = the attacker's record {number, +4 kind, +Ch cell}, rdi = the one that is hit {number, +4 kind, +Ch cell}.
// Mod: at 171359 the troop chooses its enemy (the one it was told to attack, then the one it hunts - 2903E0 writes that one by itself -, then the one it fights already, then the least
// turn; those it can attack first) and looks at him; cells it cannot attack from there are taken out of the answer of 2A9A80, so the shares, the pairs and the model follow by themselves.
// It never turns its back to reach somebody and never falls back to the original's fight to all sides: whom its cells do not meet it does not attack (formrules1228-6). The original
// turns the model of a troop that fights somebody; one that only looks is turned by us with the same call (face_enemy). The walk goes by the same
// cells (walk_on, formrules1228-11). The tactics (170280) and the walls (175B70 asks 2CC790) keep the original's reach. The 조조전 CALL (16B86C) and ours of 진형 상성 (16AF27)
// are other places: the order is original, side or rear, 진형 상성. Cities and gates attack as before. Nothing is written to a troop; the fronts are ours and are not saved: after a load
// a troop looks the way it last moved.
#include "encircle_ground.h"   // colour(): the game's own gamma
namespace facing {
static bool asked;
#ifdef SEDIT_HARNESS
static bool harness_works=true;
static bool works() {return harness_works;}
static bool install() {asked=true;return harness_hooks;}
#else
constexpr unsigned KindCity=5,KindGate=6,KindBuilding=0xB,KindTroop=0x1B,NoHex=48400,Troops=500;
static unsigned half(Obj p,unsigned at) {return *reinterpret_cast<uint16_t *>(p+at);}
static Obj world() {return game_world().root;}
static Obj row(unsigned table,unsigned id,unsigned most) {Obj w=world();Obj p=w && id<=most?pointer(w,table+id*8):nullptr;return p && valid_object(p)?p:nullptr;}
static Obj troop_at(unsigned id) {return id?row(sedit::off::ArmyTable,id,Troops):nullptr;}
static int today() {Obj w=world(),game=w?pointer(w,0x871E8):nullptr;return game?fn<int(__fastcall *)(Obj)>(GA_32DD00)(game+0x34):0;}
struct Front {uint16_t hex,leader;int day;int face;Wish foe;};   // face -1 = none yet; foe.kind FF = fights nobody
static Front fronts[Troops+1];
static Obj fronts_world;
static SRWLOCK front_lock=SRWLOCK_INIT;   // written by the game thread that makes the list, read by the preview on the UI thread
struct Scope {const Rule *rule;int hex,face,own,look;bool walked;};   // own = the original's reach; look = the cell of the chosen enemy; walked = it stood elsewhere when it looked last
static __declspec(thread) Scope *scope;
static const Rule *rule_for(Obj troop,Own &own,int cells) {   // the scenario's for what really stands there and reaches so far; nullptr = as the original
    if(!ships::fights() || !troop)return nullptr;
    const sedit::World w=game_world();const sedit::FormRules &r=sedit::form_rules();const unsigned id=w.root?ships::stands(w,troop):0u;
    const Rule *rule=sedit::match_form(id)?sedit::front_rule(r,id,cells,own):nullptr;return rule && !own.plain?rule:nullptr;
}
static int own_reach(Obj troop) {   // as 171160 asks for it
    const sedit::World w=game_world();const auto form=[&](unsigned at) {return pointer(w.root,sedit::off::FormationTable+troop[at]%21u*8);};
    return fn<int(__fastcall *)(unsigned,int,Obj,Obj,Obj)>(GA_16DC50)(half(troop,0x2A),static_cast<int>(KindTroop),form(0x1B),form(0x1C),troop);
}
// Caller holds the lock. The front of today: what it had, if it still stands there and was seen yesterday or today; else the way it last moved.
static Front front_of(unsigned id,Obj troop,int day) {
    Front f=fronts[id];
    if(fronts_world!=world() || f.leader!=half(troop,0x12) || f.hex!=half(troop,0x2A) || day<f.day || day-f.day>1 || f.face<0)f={static_cast<uint16_t>(half(troop,0x2A)),static_cast<uint16_t>(half(troop,0x12)),day,face_of_move(troop[0x36]),{}};
    return f;
}
static void keep(unsigned id,Front f,int day) {
    f.day=day;AcquireSRWLockExclusive(&front_lock);
    if(fronts_world!=world()) {for(Front &x:fronts)x=Front{0,0,-10,-1,{}};fronts_world=world();}
    fronts[id]=f;ReleaseSRWLockExclusive(&front_lock);
}
static bool hostile(unsigned a,unsigned b) {return fn<int(__fastcall *)(unsigned,unsigned)>(GA_2CC630)(a,b)!=0;}
static bool away(Obj troop) {return fn<int(__fastcall *)(Obj)>(GA_2CB6C0)(troop) || fn<int(__fastcall *)(Obj)>(GA_234DE0)(troop);}   // 171820 leaves these out
// Who stands on a cell and can be fought there, as 171820 asks it. far_off = beyond the original's reach and nobody lets the walls be hit from there (walls_hit): a building is no enemy then.
static bool enemy_on(int hex,int from,Obj troop,unsigned force,int reach_,bool far_off,Target &t) {
    Obj cell=row(sedit::off::HexTable,static_cast<unsigned>(hex),NoHex-1);if(!cell)return false;
    int kind=0xFF,id=0;fn<void(__fastcall *)(int *,int *,Obj)>(GA_16FA40)(&kind,&id,cell);
    if(kind==0xFF || id<0)return false;
    const Wish hunted={troop[0x3C],half(troop,0x3E)};
    if(troop[0x25] && (hunted.kind!=static_cast<unsigned>(kind) || hunted.id!=static_cast<unsigned>(id)))return false;
    t.hex=hex;t.kind=static_cast<unsigned>(kind);t.id=static_cast<unsigned>(id);t.at=place_of(from,hex);
    if(t.kind==KindTroop) {Obj other=troop_at(t.id);return other && hostile(force,ships::army_force(other)) && !away(other);}
    if(t.kind==KindCity || t.kind==KindGate) {
        Obj base=fn<Obj(__fastcall *)(Obj,unsigned)>(GA_32E3B0)(world(),t.kind==KindGate?t.id+51:t.id);if(!base || !valid_object(base))return false;
        if(t.kind==KindGate) {
            const unsigned middle=fn<unsigned(__fastcall *)(Obj)>(GA_22F190)(base);
            if(fn<int(__fastcall *)(unsigned,unsigned)>(GA_2ACB80)(static_cast<unsigned>(from),middle)>reach_)return false;
        }
        return hostile(force,reinterpret_cast<unsigned(__fastcall *)(Obj)>(vslot(base,0xB0))(base));
    }
    if(t.kind!=KindBuilding || far_off)return false;
    Obj building=row(sedit::off::BuildingTable,t.id,3000);if(!building || !hostile(force,building[0x13]))return false;
    if(troop[0x25])return true;
    Obj plan=row(sedit::off::BuildingKindTable,building[0x12],30);if(!plan)return false;
    return plan[0x2C]==2 || (plan[0x2C]==3 && ((hunted.kind==KindBuilding && hunted.id==t.id) || (troop[0x37]==6 && troop[0x38]==KindBuilding && half(troop,0x3A)==t.id)));
}
using FightFn=int(__fastcall *)(Obj,Obj,int,int);using CellsFn=int(__fastcall *)(int *,int,int);using LookFn=void(__fastcall *)(Obj,Obj);
static int wall_handle;static bool walls_hit() {return ships::standing(wall_handle);}
static FightFn next_fight;static CellsFn next_cells;static LookFn next_look;static void *next_hurt;
static void __fastcall look(Obj troop,Obj list);
static void face_enemy(Obj troop,int hex) {   // it attacks nobody: 171820 leaves the model alone then. The list of one cell is made and given back as 171820 does it (18AC0, 18C30; 9E00)
    Obj store=image+GA(GA_1B5F9E0),handles=store+0x48;if(!pointer(store,8))return;
    struct {Obj table;Obj id;} list={nullptr,fn<Obj(__fastcall *)(Obj,int,unsigned long long)>(GA_18AC0)(handles,0,0)};if(!list.id)return;   // 1C2610 reads +8 alone
    const unsigned id=dword(list.id,0);const auto empty=fn<void(__fastcall *)(Obj,unsigned)>(GA_18610);
    empty(store,id);
    if(Obj node=fn<Obj(__fastcall *)(Obj,unsigned,int)>(GA_18C30)(store,id,1)) {*reinterpret_cast<int *>(node)=hex;look(troop,reinterpret_cast<Obj>(&list));}
    empty(store,id);fn<void(__fastcall *)(Obj,Obj)>(GA_18790)(handles,list.id);
}
static int __fastcall fight(Obj list,Obj record,int hex,int own) {
    if(!ships::fights() || !record || dword(record,4)!=KindTroop || hex<0 || hex>=static_cast<int>(NoHex) || own<1)return next_fight(list,record,hex,own);
    Own held;const unsigned id=half(record,0);Obj troop=troop_at(id);const Rule *rule=rule_for(troop,held,own);
    if(!rule)return next_fight(list,record,hex,own);
    const int day=today(),far_cells=far_reach(*rule,own);
    AcquireSRWLockShared(&front_lock);Front f=front_of(id,troop,day);const bool walked=fronts[id].hex!=half(troop,0x2A);ReleaseSRWLockShared(&front_lock);
    int cells[CellsAround];for(int &c:cells)c=-1;
    next_cells(cells,hex,far_cells);
    const unsigned force=ships::army_force(troop);Target targets[CellsAround];int count=0;
    for(const int c:cells)if(c>=0 && count<CellsAround) {
        const Place p=place_of(hex,c);
        if(p.ring && enemy_on(c,hex,troop,force,far_cells,p.ring>own && !walls_hit(),targets[count]))++count;
    }
    const Wish wishes[3]={{troop[0x38],half(troop,0x3A)},{troop[0x3C],half(troop,0x3E)},f.foe};
    const Choice c=choose(*rule,f.face,targets,count,wishes,3);
    if(f.face<0 && c.target<0)return next_fight(list,record,hex,own);   // it has not moved a cell yet and nobody is there: no front
    Scope now={rule,hex,f.face,own,-1,walked};
    if(c.target>=0) {f.face=c.face;f.foe={targets[c.target].kind,targets[c.target].id};now.face=c.face;now.look=targets[c.target].hex;} else f.foe={};
    keep(id,f,day);
    Scope *const before=scope;scope=&now;const int fought=next_fight(list,record,hex,far_cells);if(!fought && now.look>=0)face_enemy(troop,now.look);scope=before;
#ifndef NO_RUNTIME_LOG
    // the troop | its front << 9 | how many it fights << 12 | how many stand around it << 18, the cell it looks at | the cell it stands on << 16 (tools/game_check.py facing_words)
    // Said again only when something of it has changed: 400 lines were gone in a minute and a half of play.
    static volatile LONG lines;static unsigned told[Troops+1][2];
    const unsigned what[2]={id|static_cast<unsigned>(now.face)<<9|static_cast<unsigned>(fought&0x3F)<<12|static_cast<unsigned>(count)<<18,static_cast<unsigned>(now.look>=0?now.look:0)|static_cast<unsigned>(hex)<<16};
    if(count && lines<400 && memcmp(told[id],what,sizeof what)) {memcpy(told[id],what,sizeof what);InterlockedIncrement(&lines);editor_log("scenario_editor_facing_front",what[0],what[1]);}
#endif
    return fought;
}
static int __fastcall cells_around(int *cells,int hex,int reach_now) {
    const int n=next_cells(cells,hex,reach_now);const Scope *s=scope;
    if(!s || s->hex!=hex || s->face<0 || !cells)return n;
    for(int i=0;i<CellsAround;++i) {
        if(cells[i]<0)continue;
        const Place p=place_of(hex,cells[i]);
        if(!open(*s->rule,p,s->face)) {cells[i]=-1;continue;}
        if(p.ring<=s->own || walls_hit())continue;
        Obj cell=row(sedit::off::HexTable,static_cast<unsigned>(cells[i]),NoHex-1);int kind=0xFF,id=0;
        if(cell)fn<void(__fastcall *)(int *,int *,Obj)>(GA_16FA40)(&kind,&id,cell);
        if(kind==static_cast<int>(KindBuilding))cells[i]=-1;
    }
    return n;   // 171820 does not read it: it goes through all cells of the reach and leaves out those below 0
}
static void __fastcall look(Obj troop,Obj list) {
    const Scope *s=scope;
    if(s && s->look>=0 && list) {   // the list lives on the stack of 171820, for this one CALL: the model is to turn to the chosen enemy alone
        // 1C2610 turns nothing while the cell the model looked at last (+50h +18h) is in the list, but a step has turned the model since: then the cell straight ahead stands for it.
        int to=s->look;Obj model=troop && valid_object(troop)?pointer(troop,0x148):nullptr;
        if(s->walked && model && dword(model,0x68)==static_cast<unsigned>(to)) {const int one=ahead(s->hex,s->face,1),two=ahead(s->hex,s->face,2);to=one>=0 && one!=to?one:two>=0?two:to;}
        Obj pool=pointer(image,GA(GA_1B5F9F0));const unsigned *handle=reinterpret_cast<const unsigned *>(pointer(list,8));
        if(pool && handle && *handle<dword(image,GA(GA_1B5FA20)))for(int *node=*reinterpret_cast<int **>(pool+*handle*8ull);node;node=*reinterpret_cast<int **>(node+2))*node=to;
    }
    next_look(troop,list);
}
// ---- the walk. 2B2390 lists the troops that go on today; 2B23F6 asks 2C9330(troop) for each. Order (+37h) 4 city, 5 gate, 6 building, 7 troop: the target is +38h / +3Ah; an enemy it hunts
// (+3Ch / +3Eh) goes before it. The original leaves the ring alone while a cell of the march is left (+2Ch), for the orders to go somewhere and for a retreat (0Bh, 0Ch): so do we.
using WalkFn=int(__fastcall *)(Obj);static WalkFn next_walk;
static bool may_walk(Obj troop) {   // what 2C9330 asks before it looks at any distance
    if(troop[0x10]==2 && (fn<int(__fastcall *)(Obj,int)>(GA_233BB0)(troop,3) || !(troop[0x26]&2)))return false;
    return !troop[0x24] && fn<int(__fastcall *)(Obj)>(GA_2B7450)(troop)!=static_cast<int>(NoHex) && !away(troop) && fn<int(__fastcall *)(Obj)>(GA_2B75C0)(troop)!=static_cast<int>(NoHex);
}
static Obj walls_of(Wish him,int &touch) {   // the building that takes the damage of a city, a gate or a building, and how far its middle is from a troop that touches it (2A0750)
    touch=him.kind==KindCity?2:1;unsigned id=him.id;
    if(him.kind!=KindBuilding) {
        Obj base=fn<Obj(__fastcall *)(Obj,unsigned)>(GA_32E3B0)(world(),him.kind==KindGate?him.id+51:him.id);if(!base || !valid_object(base))return nullptr;
        id=half(base,0x4E);
    }
    return id?row(sedit::off::BuildingTable,id,3000):nullptr;
}
static int __fastcall walk_on(Obj troop) {
    const int was=next_walk(troop);
    if(!ships::fights() || !troop || !valid_object(troop))return was;
    const unsigned order=troop[0x37];const bool hunts=troop[0x3C]!=0xFF;
    if(order==0xB || order==0xC || (!hunts && (order<4 || order>7 || half(troop,0x2C)<NoHex)))return was;
    const Wish him=hunts?Wish{troop[0x3C],half(troop,0x3E)}:Wish{troop[0x38],half(troop,0x3A)};
    const int hex=static_cast<int>(half(troop,0x2A)),own=hex<static_cast<int>(NoHex)?own_reach(troop):0;if(own<1)return was;
    Own held;const Rule *rule=rule_for(troop,held,own);if(!rule)return was;
    int cells[CellsAround];for(int &c:cells)c=-1;
    fn<int(__fastcall *)(int *,int,int)>(GA_2A9A80)(cells,hex,Rings);
    const unsigned force=ships::army_force(troop);const bool army=him.kind==KindTroop,far_walls=!army && walls_hit() && longer(*rule,own);bool seen_him=false,met=false;
    const int far_cells=far_walls?far_reach(*rule,own):Rings;   // of a gate the fight asks how far its middle is (enemy_on): the same here
    for(const int c:cells)if(c>=0 && !met) {
        const Place p=place_of(hex,c);Target t;
        if(!p.ring || !enemy_on(c,hex,troop,force,far_cells,false,t) || t.kind!=him.kind || t.id!=him.id)continue;
        seen_him=true;met=(army || far_walls || p.ring<=own) && meets(*rule,p);
    }
    int touch=0;const Obj walls=far_walls && seen_him?walls_of(him,touch):nullptr;
    int now=walls && half(walls,0x14)<=1?walks_up(was,fn<int(__fastcall *)(unsigned,unsigned)>(GA_2ACB80)(static_cast<unsigned>(hex),half(walls,0x10))==touch):walks(was,army || far_walls,seen_him,met);
    if(now && !was && !may_walk(troop))now=0;
#ifndef NO_RUNTIME_LOG
    // the troop | the original's answer << 9 | ours << 10 | the order << 11 | hunts << 16, the target's number | the cell it stands on << 16; once for each cell
    static uint16_t told[Troops+1];static unsigned lines;const unsigned id=fn<unsigned(__fastcall *)(Obj)>(GA_22F4A0)(troop);
    if((now!=0)!=(was!=0) && id<=Troops && told[id]!=hex && lines<400) {++lines;told[id]=static_cast<uint16_t>(hex);editor_log("scenario_editor_facing_walk",id|(was?1u:0u)<<9|(now?1u:0u)<<10|(order&31)<<11|(hunts?1u:0u)<<16,him.id|static_cast<unsigned>(hex)<<16);}
#endif
    return now;
}
// ---- the walls (formrules1228-19, user 2026-12-29 「공격버튼 누르면 최대사거리에서 때린다던지」). 175B70 takes the damage off a city, a gate or a building when 2CC790(cell of the troop, its middle)
// says that the original's reach goes so far (175BA6). A formation that attacks farther than that hits them from every cell of theirs it attacks now; whoever else stands in the way of an
// attack there (a confused troop, one that is provoked, no war between them) does here too. The other four that ask 2CC790 keep the original's answer.
using WallFn=int(__fastcall *)(unsigned,unsigned);static WallFn next_wall;
static int __fastcall wall_reached(unsigned from,unsigned to) {
    const int was=next_wall(from,to);if(was || !ships::fights() || from>=NoHex || to>=NoHex)return was;
    int kind=0xFF,id=0,at_kind=0xFF,at_id=0;Obj here=row(sedit::off::HexTable,from,NoHex-1),there=row(sedit::off::HexTable,to,NoHex-1);if(!here || !there)return was;
    fn<void(__fastcall *)(int *,int *,Obj)>(GA_16FA40)(&kind,&id,here);fn<void(__fastcall *)(int *,int *,Obj)>(GA_16FA40)(&at_kind,&at_id,there);
    if(kind!=static_cast<int>(KindTroop) || (at_kind!=static_cast<int>(KindCity) && at_kind!=static_cast<int>(KindGate) && at_kind!=static_cast<int>(KindBuilding)))return was;
    Obj troop=troop_at(static_cast<unsigned>(id));if(!troop || troop[0x23] || !half(troop,0x16))return was;
    const int own=own_reach(troop);Own held;const Rule *rule=own<1?nullptr:rule_for(troop,held,own);if(!rule || !longer(*rule,own))return was;
    AcquireSRWLockShared(&front_lock);const Front f=front_of(static_cast<unsigned>(id),troop,today());ReleaseSRWLockShared(&front_lock);if(f.face<0)return was;
    const int far_cells=far_reach(*rule,own);int cells[CellsAround];for(int &c:cells)c=-1;
    fn<int(__fastcall *)(int *,int,int)>(GA_2A9A80)(cells,static_cast<int>(from),far_cells);
    const unsigned force=ships::army_force(troop);
    for(const int c:cells)if(c>=0) {
        const Place p=place_of(static_cast<int>(from),c);Target t;
        if(!p.ring || !hits(*rule,p,f.face) || !enemy_on(c,static_cast<int>(from),troop,force,far_cells,false,t) || t.kind!=static_cast<unsigned>(at_kind) || t.id!=static_cast<unsigned>(at_id))continue;
#ifndef NO_RUNTIME_LOG
        // the troop | the kind of the target << 9 | the ring of the cell << 17, its number | the cell the troop stands on << 16
        static volatile LONG lines;if(lines<400) {InterlockedIncrement(&lines);editor_log("scenario_editor_facing_wall",static_cast<unsigned>(id)|t.kind<<9|static_cast<unsigned>(p.ring)<<17,t.id|from<<16);}
#endif
        return 1;
    }
    return was;
}
// Whether a troop that stood on `from` could attack `to` by turning alone (service editor.strikes): 1, 0, or -1 = its cells are the original's, the asker does what it did before. Where a
// building stands on `to`, any of its cells will do.
static bool standing_all();
static int strikes(Obj troop,int from,int to) {
    if(!ships::fights() || !standing_all() || !troop || !valid_object(troop))return -1;
    const int own=own_reach(troop);Own held;const Rule *rule=own<1?nullptr:rule_for(troop,held,own);if(!rule || held.same)return -1;
    if(from<0 || to<0 || from>=static_cast<int>(NoHex) || to>=static_cast<int>(NoHex))return 0;
    Obj there=row(sedit::off::HexTable,static_cast<unsigned>(to),NoHex-1);const unsigned building=there?half(there,0x1A):0u;
    if(!building)return meets(*rule,place_of(from,to))?1:0;
    const int far_cells=far_reach(*rule,own);const unsigned force=ships::army_force(troop);int cells[CellsAround];for(int &c:cells)c=-1;
    fn<int(__fastcall *)(int *,int,int)>(GA_2A9A80)(cells,from,far_cells);
    for(const int c:cells)if(c>=0) {   // as the fight asks it (enemy_on), or a troop that hits nothing would count as one that does
        const Place p=place_of(from,c);Target t;if(!p.ring || (p.ring>own && !walls_hit()))continue;
        Obj cell=row(sedit::off::HexTable,static_cast<unsigned>(c),NoHex-1);if(cell && half(cell,0x1A)==building && meets(*rule,p) && enemy_on(c,from,troop,force,far_cells,false,t))return 1;
    }
    return 0;
}
static unsigned share(Obj to,unsigned id,int from_hex,int to_hex,bool held_only) {
    Own held;const Rule *rule=rule_for(to,held,held_only && to?own_reach(to):1);if(!rule || (rule->side==100 && rule->rear==100))return 100;   // the reach matters for the front it could turn to alone
    AcquireSRWLockShared(&front_lock);const Front f=front_of(id,to,today());ReleaseSRWLockShared(&front_lock);
    const Place at=place_of(to_hex,from_hex);int face=f.face;
    if(held_only && f.foe.kind==0xFF && at.ring>=1 && at.ring<=far_reach(*rule,own_reach(to)))face=face_to(*rule,at,face);   // it looks at whoever comes that near
    return face<0?100u:percent(*rule,at,face);
}
static void __fastcall hurt_now(Obj from,Obj to,Obj sums) {
    if(!ships::fights() || !from || !to || !sums || dword(from,4)!=KindTroop || dword(to,4)!=KindTroop)return;
    uint16_t &damage=*reinterpret_cast<uint16_t *>(sums+0x20);if(!damage)return;
    const unsigned id=half(to,0);Obj hit=troop_at(id);if(!hit)return;
    const unsigned part=share(hit,id,static_cast<int>(dword(from,0xC)),static_cast<int>(dword(to,0xC)),false);if(part==100)return;
    const unsigned was=damage;damage=static_cast<uint16_t>(hurt(static_cast<int>(was),part,static_cast<int>(half(hit,0x16))));
#ifndef NO_RUNTIME_LOG
    // the attacker | the one that is hit << 9 | the share << 18, the damage before | after << 16
    static volatile LONG lines;if(lines<400) {InterlockedIncrement(&lines);editor_log("scenario_editor_facing_hurt",half(from,0)|id<<9|part<<18,was|static_cast<unsigned>(damage)<<16);}
#endif
}
// ---- the troop under the mouse shows on the map which cells it attacks (red), from where it is hit at its side (yellow) and from behind (blue) (edui1227-56, user 2026-12-28 「방향전투느느 근데
// 직관적으로 눈에 안들어온다」, 「만들어줘」). A share of 100 % is not shown, nothing comes of it; a troop that fights as in the original shows nothing (edui1228-12, 「원작과 같은 값을 쓴다면 우리 부대위에
// 마우스 오버했을때 보여주는기능은 자동꺼짐해줘」).
// Original: the map object 1BB6D50 has a byte a cell for each of its seven layers, the number of a colour. For the unit under the mouse 927490 puts layer 4 into mode 8 (the cells the
// leader's trait reaches: table 13986B0) or, when the player has that display off and in the screens where a cell is chosen, mode 0 (one cell: 1398640). +10h (state, cell under the
// mouse, ..) says whether to paint anew, +18h (state, bytes) paints the 48400 bytes; the original empties the layer by itself. Layer 4 covers layer 3, so the cells go on top of its answer.
// Mod: both functions run first; then the cells of the troop are written over the bytes, and a front that turned under a still mouse asks for a new painting. Bytes are only written, never
// read (a locked buffer). The colour numbers 7D..7F are the last ones: the original gives 19h and up to the forces it meets (at most 51), and an entry of +2F920 that is not 3Ch is taken.
constexpr unsigned ViewFirst=0x7D,ViewFree=0x3C;
static Shown shown_now;   // the UI thread alone: what the layer was painted with last
static Shown view(unsigned id) {
    Shown s;Obj troop=ships::fights()?troop_at(id):nullptr;Own held;const int hex=troop?static_cast<int>(half(troop,0x2A)):-1;
    if(hex<0 || hex>=static_cast<int>(NoHex) || away(troop))return s;
    const int own=own_reach(troop);const Rule *rule=own<1?nullptr:rule_for(troop,held,own);if(!rule)return s;
    AcquireSRWLockShared(&front_lock);const Front f=front_of(id,troop,today());ReleaseSRWLockShared(&front_lock);
    s.id=id;s.hex=hex;s.face=f.face;const int far_cells=f.face<0?own:far_reach(*rule,own);
    for(int k=0;k<ViewSpan*ViewSpan;++k) {const int c=view_cell(hex,k);if(c>=0)s.at[k]=view_of(*rule,far_cells,place_of(hex,c),f.face);}
    return s;
}
static unsigned under_mouse() {   // the unit the map has under the mouse, as the route display asks it: never one the player cannot see
    Obj map=fn<Obj(__fastcall *)()>(GA_18E70)(),h=map?pointer(map,0x110):nullptr;
    if(!h || !valid_object(h) || pointer(h,0)!=image+GA(GA_1345458))return 0;
    const unsigned id=fn<unsigned(__fastcall *)(Obj)>(GA_22F4A0)(h);
    return troop_at(id)==h?id:0;
}
static bool view_colours(Obj map) {
    static constexpr unsigned rgb[3][3]={{255,32,32},{255,208,32},{32,128,255}};   // red, yellow, blue
    for(unsigned i=0;i<3;++i)if(dword(map,0x2F920+(ViewFirst+i)*4)!=ViewFree) {static bool said;if(!said) {said=true;editor_log("scenario_editor_facing_view_taken",ViewFirst+i,dword(map,0x2F920+(ViewFirst+i)*4));}return false;}
    for(unsigned i=0;i<3;++i) {
        fn<void(__fastcall *)(Obj,unsigned,unsigned long long,int)>(GA_18D390)(map,ViewFirst+i,encircle_ground::colour(rgb[i][0]|rgb[i][1]<<8|rgb[i][2]<<16,i?0x70u:0x90u),1);
        fn<void(__fastcall *)(Obj,unsigned,unsigned long long,int)>(GA_18D460)(map,ViewFirst+i,0,1);   // no line: at this layer it is as wide as a cell from afar
    }
    return true;
}
static void view_paint(unsigned id,unsigned char *bytes) {
    shown_now=view(id);if(!shown_now.id)return;
    Obj map=pointer(image,GA(GA_1BB6D50));if(!map || !view_colours(map))return;   // shown_now stays: else it would be asked for again every frame
    unsigned n[4]={};
    for(int k=0;k<ViewSpan*ViewSpan;++k)if(const unsigned v=shown_now.at[k]) {bytes[view_cell(shown_now.hex,k)]=static_cast<unsigned char>(ViewFirst+v-1);++n[v];}
#ifndef NO_RUNTIME_LOG
    // the troop | its front (F = none yet) << 9 | cells attacked << 13 | at the side << 19 | behind << 25, the cell it stands on
    static unsigned said;if(said<200) {++said;editor_log("scenario_editor_facing_view",id|(static_cast<unsigned>(shown_now.face)&0xF)<<9|n[ViewAttack]<<13|n[ViewSide]<<19|n[ViewRear]<<25,static_cast<unsigned>(shown_now.hex));}
#endif
}
// Layer 5 has modes too, often the same mode 0, with a state of its own right behind: only layer 4's is ours, or the two would ask each other for ever.
static bool lower(Obj state) {Obj base=pointer(image,GA(GA_1BB6D50));return base && state==base+0x2F488;}
static unsigned aimed(Obj state,int mode) {return mode==8?dword(state,4):under_mouse();}
using AgainFn=int(__fastcall *)(Obj,Obj,unsigned,unsigned);using PaintFn=int(__fastcall *)(Obj,Obj,unsigned char *,void *);
static AgainFn next_again[2];static PaintFn next_paint[2];
template<int I> static int __fastcall view_again(Obj mode,Obj state,unsigned cell,unsigned shown) {
    const int was=next_again[I](mode,state,cell,shown);
    if(was || !lower(state) || (!ships::fights() && !shown_now.id))return was;
    const Shown s=view(aimed(state,I?8:0));
    return s.id!=shown_now.id || (s.id && (s.hex!=shown_now.hex || memcmp(s.at,shown_now.at,sizeof s.at)))?1:0;
}
template<int I> static int __fastcall view_layer(Obj mode,Obj state,unsigned char *bytes,void *d) {
    const int done=next_paint[I](mode,state,bytes,d);
    if(done && bytes && lower(state))view_paint(aimed(state,I?8:0),bytes);
    return done;
}
// ---- the nine places
struct Call {unsigned id,target;void *hook;void **next;int handle;};
struct Slot {unsigned id,target;void *hook;void **next;int handle;};
static Call calls[]={
    {GA_171359,GA_171820,reinterpret_cast<void *>(&fight),reinterpret_cast<void **>(&next_fight),0},{GA_171901,GA_2A9A80,reinterpret_cast<void *>(&cells_around),reinterpret_cast<void **>(&next_cells),0},
    {GA_172196,GA_2EE750,reinterpret_cast<void *>(&look),reinterpret_cast<void **>(&next_look),0},{GA_16B925,GA_369030,nullptr,&next_hurt,0},   // nullptr: hurt_relay
};
static int walk_handle;   // on its own, as the walls (wall_handle): where another mod has it, the fight keeps its rules
static Slot slots[]={
    {GA_1398650,GA_180510,reinterpret_cast<void *>(&view_again<0>),reinterpret_cast<void **>(&next_again[0]),0},{GA_1398658,GA_182270,reinterpret_cast<void *>(&view_layer<0>),reinterpret_cast<void **>(&next_paint[0]),0},
    {GA_13986C0,GA_1805C0,reinterpret_cast<void *>(&view_again<1>),reinterpret_cast<void **>(&next_again[1]),0},{GA_13986C8,GA_182440,reinterpret_cast<void *>(&view_layer<1>),reinterpret_cast<void **>(&next_paint[1]),0},
};
static bool guards_match() {   // what stands around the four CALLs: the registers and the numbers we take from there
    static const unsigned char before_fight[]={0x0F,0x11,0x48,0x10},before_cells[]={0x48,0x8D,0x4D,0x50},before_look[]={0x49,0x8B,0xCF},before_hurt[]={0x89,0x5C,0x24,0x20,0xB9,0x1C,0x00,0x00,0x00},
        out[]={0x66,0x89,0x5D,0x20,0x0F,0xB6,0x46,0x14};
    const auto same=[](unsigned at,unsigned back,const unsigned char *b,size_t n) {return at && !ga::mcmp_at(image,at-back,b,n);};
    return same(GA(GA_171359),4,before_fight,sizeof before_fight) && same(GA(GA_171901),4,before_cells,sizeof before_cells) && same(GA(GA_172196),3,before_look,sizeof before_look) &&
        same(GA(GA_16B925),9,before_hurt,sizeof before_hurt) && same(GA(GA_16B925),0x95,out,sizeof out);
}
static void hurt_relay(Obj at) {   // the CALL has an empty function behind it: its four registers need not live
    static const unsigned char head[]={0x48,0x83,0xEC,0x28,0x48,0x8B,0xCE,0x48,0x8B,0xD7,0x4C,0x8B,0xC5,0x48,0xB8},tail[]={0xFF,0xD0,0x48,0x83,0xC4,0x28,0xC3};   // sub rsp,28h; mov rcx,rsi; mov rdx,rdi; mov r8,rbp; mov rax,..; call rax; add rsp,28h; ret
    void *const target=reinterpret_cast<void *>(&hurt_now);
    memcpy(at,head,sizeof head);memcpy(at+sizeof head,&target,8);memcpy(at+sizeof head+8,tail,sizeof tail);
}
static bool standing_all() {for(const Call &c:calls)if(!ships::standing(c.handle))return false;return true;}
static bool works() {return !asked || standing_all();}   // before the first such edit nothing was tried
static bool install() {   // the four of the fight or none; without the colours the fight keeps its rules
    if(asked || !layout || !layout->hook_call || !layout->hook_vtable)return asked && standing_all();
    asked=true;unsigned fought=0,shown=0;bool walked=false,walled=false,whole=guards_match();
    for(const Call &c:calls)whole=whole && GA(c.id) && GA(c.target);
    for(const unsigned id:{GA_32DD00,GA_16DC50,GA_2CC630,GA_2CB6C0,GA_234DE0,GA_16FA40,GA_32E3B0,GA_22F190,GA_2ACB80,GA_1B5F9F0,GA_1B5FA20,GA_1B5F9E0,GA_18AC0,GA_18C30,GA_18610,GA_18790})whole=whole && GA(id);
    if(Obj relay=whole?posts::allocate_near():nullptr) {
        constexpr unsigned Cell=64;unsigned n=0;
        for(Call &c:calls) {Obj at=relay+Cell*n++;*c.next=image+GA(c.target);if(c.hook)posts::absolute_jump(at,c.hook);else hurt_relay(at);}
        Obj const walk_at=relay+Cell*n;next_walk=reinterpret_cast<WalkFn>(image+GA(GA_2C9330));posts::absolute_jump(walk_at,reinterpret_cast<void *>(&walk_on));
        Obj const wall_at=walk_at+Cell;next_wall=reinterpret_cast<WallFn>(image+GA(GA_2CC790));posts::absolute_jump(wall_at,reinterpret_cast<void *>(&wall_reached));
        DWORD old=0;VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old);FlushInstructionCache(GetCurrentProcess(),relay,4096);n=0;
        for(Call &c:calls)c.handle=layout->hook_call("scenario_editor_facing",GA(c.id),GA(c.target),relay+Cell*n++,c.next,LAYOUT_ALL_OR_NONE);
        for(const Call &c:calls)fought+=ships::standing(c.handle);
        static const unsigned char before_walk[]={0x48,0x8B,0x3B,0x48,0x8B,0xCF};bool can=fought==4 && GA(GA_2B23F6) && GA(GA_2C9330) && !ga::mcmp_at(image,GA(GA_2B23F6)-6,before_walk,sizeof before_walk);
        for(const unsigned id:{GA_233BB0,GA_2B7450,GA_2B75C0,GA_2A9A80,GA_22F4A0})can=can && GA(id);
        if(can) {walk_handle=layout->hook_call("scenario_editor_facing_walk",GA(GA_2B23F6),GA(GA_2C9330),walk_at,reinterpret_cast<void **>(&next_walk),LAYOUT_ALL_OR_NONE);walked=ships::standing(walk_handle);}
        static const unsigned char before_wall[]={0x8B,0x55,0x0C,0x41,0x8B,0x4F,0x0C,0x48,0x89,0x74,0x24,0x58,0x33,0xF6,0x48,0x89,0x7C,0x24,0x60,0x8B,0xFE};   // edx = the middle of the one that is hit, ecx = the troop's cell
        if(fought==4 && GA(GA_175BA6) && GA(GA_2CC790) && GA(GA_2A9A80) && !ga::mcmp_at(image,GA(GA_175BA6)-static_cast<unsigned>(sizeof before_wall),before_wall,sizeof before_wall)) {
            wall_handle=layout->hook_call("scenario_editor_facing_wall",GA(GA_175BA6),GA(GA_2CC790),wall_at,reinterpret_cast<void **>(&next_wall),LAYOUT_ALL_OR_NONE);walled=walls_hit();
        }
    }
    bool seen=fought==4;for(const unsigned id:{GA_18E70,GA_1345458,GA_22F4A0,GA_18D390,GA_18D460,GA_1BB6D50})seen=seen && GA(id);
    for(const Slot &v:slots)seen=seen && GA(v.id) && GA(v.target);
    if(seen) {
        for(Slot &v:slots) {*v.next=image+GA(v.target);v.handle=layout->hook_vtable("scenario_editor_facing_view",GA(v.id),GA(v.target),v.hook,v.next,LAYOUT_CHAIN_OK|LAYOUT_ALL_OR_NONE);}
        for(const Slot &v:slots)shown+=ships::standing(v.handle);
    }
    editor_log("scenario_editor_facing_install",fought|(shown<<8)|(walked?1u<<16:0u)|(walled?1u<<17:0u),whole?1u:0u);if(fought!=4)fail_note::add("editor.facing","hooks");else if(!walked)fail_note::add("editor.facing","walk");else if(!walled)fail_note::add("editor.facing","wall");
    return fought==4;
}
// What an ordinary attack between two troops comes to where they stand now (service editor.matchup, which adds 진형 상성 as the real attack does). A troop that fights nobody will turn to
// whoever comes: the share of what it has in front, unless he stays beyond the cells it looks at.
static int damage_now(Obj a,Obj b,int was) {
    if(was<=0 || !ships::fights() || !standing_all() || !a || !b || !valid_object(a) || !valid_object(b))return was;
    const unsigned id=fn<unsigned(__fastcall *)(Obj)>(GA_22F4A0)(b)&0xFFFFu;if(troop_at(id)!=b)return was;
    return hurt(was,share(b,id,static_cast<int>(half(a,0x2A)),static_cast<int>(half(b,0x2A)),true),static_cast<int>(half(b,0x16)));
}
#endif
}
