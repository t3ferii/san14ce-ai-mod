// ships1226: what may pass 격류, how a new ship looks, what 수군육성 says for a force, and the hooks of 「진형 바꿔 읽기」 (scenario_editor_form_hooks.inl). Rules:
// scenario_form_rules.h, scenario_ship_rules.h; each fact about the original below is run on its own code by tests/ship_original_emulate.py. The hooks go in with
// the first such edit of a game and answer as the original while no such edit is in the game (form_rules().on, fixdefs::start_forms). A troop keeps the original's
// number of its stage and of its formation, always: the original and a save never see one of ours. Included by scenario_editor_dll.cpp after the force hooks.
namespace ships {
static const char *const ShipOwner="scenario_editor_ships",*const LookOwner="scenario_editor_ship_looks";
static bool asked;
static bool on() {return sedit::form_rules().on!=0;}
static bool fights() {const sedit::FormRules &r=sedit::form_rules();return r.on || r.common;}   // formrules1228: 상성 and 앞·옆·뒤 count, whoever says them; all the rest asks on()
static unsigned force_number(const sedit::World &w,Obj force) {for(unsigned f=1;f<=sedit::MaxForce && force && w.root;++f)if(sedit::force_at(w,f)==force)return f;return 0;}
static unsigned force_stage(const sedit::World &w,unsigned force) {const uint8_t *f=sedit::force_at(w,force);return f?sedit::ship_stage(f[sedit::ForceShipStage]):0u;}
static unsigned place_of(const sedit::World &w,const void *row) {   // a row of the original -> its number; 0 = no place (a supply troop's, or nothing)
    if(w.root && row)for(unsigned n=1;n<sedit::FormPlaces;++n)if(*reinterpret_cast<const void *const *>(w.root+sedit::off::FormationTable+n*8)==row)return n;
    return 0;
}
#ifdef SEDIT_HARNESS
static unsigned harness_reach=2,harness_reach_asked;
static unsigned reach_link() {++harness_reach_asked;return harness_reach;}
static const San14EditorFormsV1 forms_service={};static const San14EditorMatchupV1 matchup_service={};static const San14EditorStrikesV1 strikes_service={};
static bool harness_matchup=true;static bool matchup_works() {return harness_matchup;}
#else
// 사거리 3칸: Convenience holds the seven places of the original that make a reach (service combat.reach); it asks us behind each of them. 2 = it does so now
static uint32_t __cdecl reach_answer();
static unsigned reach_link() {return host_links::combat_reach(&reach_answer);}
#endif
// edui1228-6: whose picture a number of a formation is (FormDef.mark over 14): the same content has the same key whatever number it has on this PC. 0 = there is none
static uint64_t form_key(unsigned mark) {
    if(mark>sedit::MarkOfShape && sedit::troop_shape(mark-sedit::MarkOfShape))return 0x100000000ull|mark;
    const uint32_t tag=sedit::own_face_number(mark)?share::tag_of(mark):0u;return tag?0x200000000ull|tag:0ull;
}
static bool form_cover(unsigned mark,form_art::Cover &o) {   // the file is read here: when an edit is applied or a game is loaded, not while something is drawn
    if(!sedit::own_face_number(mark))return form_art::shape_cover(mark-sedit::MarkOfShape,o);
    std::string z;if(const uint32_t tag=share::shown(mark))return share::art_bytes(tag,0,z) && form_art::page_cover(z,o);
    return share::theirs(mark) && read_file(share::own_file(mark,0),z) && form_art::page_cover(z,o);   // of the game's own tool
}
#ifdef SEDIT_HARNESS
static void marks_follow(unsigned=0) {}
static bool install() {asked=true;return harness_hooks;}
static unsigned army_force(Obj army) {const sedit::World w=game_world();Obj p=sedit::person_num(w,sedit::field<uint16_t>(army,sedit::ArmyLeaderAt));return p?sedit::person_force_of(w,p):0u;}
static bool leader_has(Obj officer,unsigned trait) {const sedit::TraitRow v=sedit::trait_row(reinterpret_cast<uint8_t *>(officer));return std::find(v.begin(),v.end(),trait)!=v.end();}
#else
static bool standing(int h) {if(h<=0 || !layout)return false;const int s=layout->hook_state(h);return s==LAYOUT_STATE_INSTALLED || s==LAYOUT_STATE_CHAINED;}
static unsigned army_force(Obj army) {return static_cast<unsigned>(fn<int(__fastcall *)(Obj)>(GA_22E690)(army));}
static bool rapids(const sedit::World &w,unsigned hex) {const uint8_t *h=hex<sedit::HexCount?sedit::hex_at(w,hex):nullptr;return h && h[sedit::off::HexTerrain]==0x18;}
static bool leader_has(Obj officer,unsigned trait) {return fn<int(__fastcall *)(Obj,unsigned)>(GA_2346A0)(officer,trait)!=0;}   // with the traits of posts, treasures and policies
#endif
// ---- what stands in a place, for a troop (its leader, its force) and for an officer who has none yet. A supply troop has no place: the original's, wholly.
static unsigned form_of(Obj leader,unsigned force,unsigned place) {
    return sedit::form_in(sedit::form_rules(),force,place,[&](unsigned t){return leader && leader_has(leader,t);});
}
static unsigned army_form(const sedit::World &w,Obj army,unsigned place) {
    if(!on() || !w.root || !army || army[sedit::ArmyKindAt]==sedit::ArmyKindSupply || (!sedit::water_place(place) && !sedit::land_place(place)))return place;
    Obj leader=sedit::person_num(w,sedit::field<uint16_t>(army,sedit::ArmyLeaderAt));
    return form_of(leader && valid_object(leader)?leader:nullptr,army_force(army),place);
}
static unsigned officer_form(const sedit::World &w,Obj officer,unsigned place) {return on() && w.root && officer && valid_object(officer)?form_of(officer,sedit::person_force_of(w,officer),place):place;}
#ifndef SEDIT_HARNESS
// ---- 격류 (terrain 18h). 2C89F0(cell, ?, troop, ?) = the ship of the troop and then 2C8AB0; 2C8AB0(cell, ?, force, ?, ask) asks the stage of the force when
// ask != 0; 2C70B0(terrain, ship) = 12, 13, 17 and 18 only. The four calls of 2C70B0 that mean a ship come through a relay that hands over the register
// with the troop or the force (r8): the number alone does not tell a stage from a ship. The one in 18B410 (18B4D1, rbx = the force) is known by its return
// address in 2C70B0 itself: 「게임 렉 제거」 compares the bytes of 18B410 with the original's (native_path_fast.inl guards_match), so nothing of ours stands there.
using PassFn=uint64_t(__fastcall *)(unsigned,int,Obj,int);using CanFn=uint64_t(__fastcall *)(unsigned,int,int,int,int);using ShallowFn=uint64_t(__fastcall *)(int,unsigned);
static PassFn next_pass;static CanFn next_can;static ShallowFn next_shallow[3];
static bool troop_passes(const sedit::World &w,Obj army) {return sedit::passes_rapids(sedit::form_rules(),army_form(w,army,army[sedit::ArmyShipAt]));}
static bool force_passes(const sedit::World &w,unsigned force) {return sedit::passes_rapids(sedit::form_rules(),sedit::force_form(sedit::form_rules(),force,sedit::ShipFirst+force_stage(w,force)));}
static uint64_t __fastcall hook_pass(unsigned hex,int a,Obj army,int b) {
    if(!on() || !army || army[sedit::ArmyKindAt]==sedit::ArmyKindSupply)return next_pass(hex,a,army,b);
    const sedit::World w=game_world();if(!w.root || !rapids(w,hex))return next_pass(hex,a,army,b);
    return troop_passes(w,army)?fn<CanFn>(GA_2C8AB0)(hex,a,static_cast<int>(army_force(army)),b,0):0u;
}
static uint64_t __fastcall hook_can(unsigned hex,int a,int force,int b,int ask) {
    if(!on() || !ask)return next_can(hex,a,force,b,ask);
    const sedit::World w=game_world();if(!w.root || !rapids(w,hex))return next_can(hex,a,force,b,ask);
    return force>0 && force_passes(w,static_cast<unsigned>(force))?next_can(hex,a,force,b,0):0u;
}
static uint64_t __fastcall shallow_route(int terrain,unsigned ship,Obj search) {   // BB8E: the drawn route of the troop at search +2F448h
    if(!on() || terrain!=0x18 || !sedit::water_place(ship))return next_shallow[0](terrain,ship);
    const sedit::World w=game_world();Obj army=search?pointer(search,0x2F448):nullptr;
    return sedit::passes_rapids(sedit::form_rules(),army && w.root && valid_object(army)?army_form(w,army,ship):ship)?1u:0u;
}
static uint64_t __fastcall hook_shallow(int terrain,unsigned ship,uint64_t force,const uint8_t *from) {   // all of 2C70B0
    if(terrain!=0x18)return 1;
    if(on() && from==image+GA(GA_18B4D1)+5) {const sedit::World w=game_world();return w.root && force_passes(w,static_cast<unsigned>(force))?1u:0u;}
    return ship==12 || ship==13 || ship==17 || ship==18?1u:0u;
}
static bool holder_passes(const sedit::World &w,Obj holder,unsigned ship) {
    if(const unsigned f=force_number(w,holder))return force_passes(w,f);
    return sedit::passes_rapids(sedit::form_rules(),holder && valid_object(holder)?army_form(w,holder,ship):ship);
}
static uint64_t __fastcall shallow_troop(int terrain,unsigned ship,Obj holder) {   // 7D8B0C: the troop, or the force of an officer who has not left yet
    if(!on() || terrain!=0x18 || !sedit::water_place(ship))return next_shallow[1](terrain,ship);
    const sedit::World w=game_world();return w.root && holder_passes(w,holder,ship)?1u:0u;
}
static uint64_t __fastcall shallow_list(int terrain,unsigned stage,Obj force) {   // 7D8B46
    if(!on() || terrain!=0x18 || !sedit::water_place(stage))return next_shallow[2](terrain,stage);
    const sedit::World w=game_world();return w.root && holder_passes(w,force,stage)?1u:0u;
}
// ---- the pictures and the volley. 22CB80(troop) = the formation it stands in now: the drawing of an attack (1C74DD, 1CC189) asks for 8, 9, 10 and 13 to let a volley fly.
using NowFn=unsigned(__fastcall *)(Obj);
static NowFn next_now[2];
template<unsigned K> static unsigned __fastcall hook_now(Obj army) {
    const unsigned n=next_now[K](army)&0xFFu;if(!on())return n;
    const sedit::World w=game_world();const unsigned id=army_form(w,army,n);
    if(!sedit::water_place(n))return sedit::own_form(id)?sedit::form_rules().defs[id].base:id;
    return sedit::read_ship(w,id,sedit::ShipFieldReach)?13u:id==13 || sedit::new_ship(id)?12u:id;
}
struct Subject {unsigned place,id;};   // the formation that is being drawn, and what stands there for the troop or the officer it is drawn for
static thread_local Subject drawing;
struct Drawing {Subject was;Drawing(unsigned place,unsigned id):was(drawing) {drawing={place,id};}~Drawing() {drawing=was;}Drawing(const Drawing &)=delete;Drawing &operator=(const Drawing &)=delete;};
// ---- the model of a troop on water: 1C9F70(display, 1) reads the number of the troop (+40h) and writes the model id into its slot (+830h one instance, +834h id).
using ShowFn=void(__fastcall *)(Obj,int);
static ShowFn next_show;static volatile LONG shown;
#include "scenario_editor_troop_hooks.inl"
static void __fastcall hook_show(Obj display,int state) {
    if(our_look(display))fn<void(__fastcall *)(Obj)>(GA_1C9210)(display+sedit::DisplayPieces);   // our model goes back first: a ship may follow it (troops1227)
    if(show_shape(display,state))return;
    next_show(display,state);
    if(state!=1 || !on() || !display)return;
    Obj army=pointer(display,0x40);const unsigned place=army && army[sedit::ArmyKindAt]!=sedit::ArmyKindSupply?army[sedit::ArmyShipAt]:0u;if(!sedit::water_place(place))return;
    const unsigned ship=army_form(game_world(),army,place);if(ship==place)return;
    const unsigned model=sedit::new_ship(ship) && ship_models::ready(ship)?sedit::ship_model(ship):sedit::original_model(sedit::new_ship(ship)?13u:ship);
    if(!model)return;
    dword(display,0x830)=1;dword(display,0x838)=0;dword(display,0x834)=model;
    const LONG n=InterlockedIncrement(&shown);if(n<=12)editor_log("scenario_editor_ship_shown",ship|(model<<8),static_cast<unsigned>(n));
}
// ---- what 수군육성 says. 755F90(window, policy, officer, ...) fills the tooltip from policy +3Ch (it reads nothing else of the policy); 8FD470 shows an officer's own
// policy: 2B51D0(officer) = the policy, whose +3Ch it hands on and nothing else of it.
using TipFn=void(__fastcall *)(Obj,Obj,Obj,int,Obj,Obj);using CardFn=Obj(__fastcall *)(Obj);
static TipFn next_tip;static CardFn next_card;
constexpr unsigned PolicyBytes=0xB0,TipSlots=16;
alignas(16) static uint8_t navy_copies[sedit::MaxForce+1][PolicyBytes];static void *navy_table[TipSlots];
static int __fastcall always(Obj) {return 1;}
static Obj navy_policy(const sedit::World &w,Obj policy,Obj officer) {   // the UI thread: this force's own copy, or the policy itself
    const unsigned f=on() && officer && valid_object(officer) && policy && policy==sedit::policy_at(w,sedit::NavyPolicy)?sedit::person_force_of(w,officer):0u;if(!f || f>sedit::MaxForce)return policy;
    std::wstring own;{EditGuard guard;if(const sedit::Op *o=edit::current.find_keyed(sedit::OpKind::Text,f,sedit::TextNavyDesc))own=sedit::text_of(o->c);}
    const std::wstring words=sedit::navy_words(w,f,own);if(words.empty())return policy;
    if(!navy_table[3]) {memcpy(navy_table,*reinterpret_cast<void **>(policy),sizeof(navy_table));navy_table[3]=reinterpret_cast<void *>(&always);}
    uint8_t *mine=navy_copies[f];memcpy(mine,policy,PolicyBytes);void *const table=navy_table;memcpy(mine,&table,sizeof(table));
    sedit::put_text(mine,sedit::PolicyDesc,sedit::PolicyDescChars+1,words);
    return mine;
}
static void __fastcall hook_tip(Obj window,Obj policy,Obj officer,int cost,Obj a,Obj b) {const sedit::World w=game_world();next_tip(window,w.root?navy_policy(w,policy,officer):policy,officer,cost,a,b);}
static Obj __fastcall hook_card(Obj officer) {Obj policy=next_card(officer);const sedit::World w=game_world();return w.root?navy_policy(w,policy,officer):policy;}
#include "scenario_editor_ship_marks.inl"
#include "scenario_editor_form_hooks.inl"
// ---- all of them. The needed ones stand or fall together; without one of the others the original's answer stays in that one place.
struct Entry {unsigned id;uint8_t bytes[11];unsigned len;void *hook;void **next;bool needed;int handle;Obj relay;};   // next = nullptr: made by hand below
constexpr unsigned NoKeep=~0u;constexpr uint8_t NoReg=0xFF,Rax=0,Rbx=3,Rbp=5,Rsi=6,Rdi=7,R12=12,R14=14,R15=15;
struct Site {unsigned id,target;uint8_t reg;unsigned keep;void *hook;void **next;bool needed;int handle;Obj relay;};   // reg: the register of the caller that holds the thing meant, handed over in r8, or put aside in kept[keep]
struct Slot {unsigned id,target;void *hook;void **next;int handle;};   // a function in the table of a list's columns
template<class F> static void **out(F &f) {return reinterpret_cast<void **>(&f);}
template<class F> static void *to(F f) {return reinterpret_cast<void *>(f);}
// edui1228-24: the white outline of a turn (B7D0 on a thread of its own) is begun by BED0 when the troop, its cell or the day is another one than before; the mobility of a formation that
// was edited meanwhile is none of these, so the first call after an edit starts it once for the next day too. BED0 stops the one that runs before it begins another.
using OutlineFn=void(__fastcall *)(Obj,Obj,unsigned,int);static OutlineFn next_outline;
static void __fastcall outline_again(Obj work,Obj army,unsigned cell,int day) {   // the UI thread alone
    static unsigned long long seen;
    sedit::begin_outline(seen,(static_cast<unsigned long long>(edit::change_serial)<<32)|edit::dirty,day,[&](int d) {next_outline(work,army,cell,d);});
}
static Entry entries[]={
    {GA_2C89F0,{0x48,0x89,0x5C,0x24,0x08},5,to(&hook_pass),out(next_pass),true,0,nullptr},
    {GA_2C8AB0,{0x48,0x89,0x5C,0x24,0x08},5,to(&hook_can),out(next_can),true,0,nullptr},
    {GA_2C70B0,{0x83,0xF9,0x18,0x75,0x13},5,to(&hook_shallow),nullptr,true,0,nullptr},
    {GA_2AAE20,{0x48,0x89,0x5C,0x24,0x08},5,to(&hook_total),out(next_total),false,0,nullptr},
    {GA_2C9080,{0x48,0x89,0x5C,0x24,0x18},5,to(&hook_reach),out(next_reach),false,0,nullptr},
    {GA_1C9F70,{0x48,0x89,0x5C,0x24,0x08},5,to(&hook_show),out(next_show),false,0,nullptr},
    {GA_8AB6B0,{0xFF,0xCA,0x83,0xFA,0x13},5,to(&hook_mark),out(next_mark),false,0,nullptr},
    {GA_8AB5E0,{0xFF,0xCA,0x83,0xFA,0x13},5,to(&hook_edge),out(next_edge),false,0,nullptr},
    {GA_8A49D0,{0x41,0x56,0x48,0x81,0xEC,0x60,0x08,0x00,0x00},9,to(&hook_balloon),out(next_balloon),false,0,nullptr},
    {GA_88D07C,{0x49,0x8B,0x96,0x78,0x04,0x00,0x00,0x48,0x83,0xC2,0x10},11,to(&target_name),nullptr,false,0,nullptr},
};
static Site sites[]={
    {GA_BB8E,GA_2C70B0,R15,NoKeep,to(&shallow_route),out(next_shallow[0]),true,0,nullptr},
    {GA_7D8B0C,GA_2C70B0,Rsi,NoKeep,to(&shallow_troop),out(next_shallow[1]),true,0,nullptr},
    {GA_7D8B46,GA_2C70B0,Rax,NoKeep,to(&shallow_list),out(next_shallow[2]),true,0,nullptr},
    {GA_2B268F,GA_2B24D0,Rdi,NoKeep,to(&army_stat<0>),out(next_stat[0]),true,0,nullptr},
    {GA_2B451A,GA_2B4AA0,Rbx,NoKeep,to(&army_stat<1>),out(next_stat[1]),true,0,nullptr},
    {GA_2B481A,GA_2B4A10,Rdi,NoKeep,to(&army_stat<2>),out(next_stat[2]),true,0,nullptr},
    {GA_2AC68F,GA_2B4B30,Rdi,NoKeep,to(&army_stat<3>),out(next_stat[3]),true,0,nullptr},
    {GA_2AC186,GA_2AC010,Rdi,NoKeep,to(&army_stat<4>),out(next_stat[4]),true,0,nullptr},
    {GA_34D5EC,GA_2B24D0,NoReg,NoKeep,to(&listed_stat<0,0>),out(next_listed[0]),false,0,nullptr},{GA_35FC0D,GA_2B24D0,NoReg,NoKeep,to(&listed_stat<1,0>),out(next_listed[1]),false,0,nullptr},
    {GA_34DD3C,GA_2B4AA0,NoReg,NoKeep,to(&listed_stat<2,1>),out(next_listed[2]),false,0,nullptr},{GA_36061D,GA_2B4AA0,NoReg,NoKeep,to(&listed_stat<3,1>),out(next_listed[3]),false,0,nullptr},
    {GA_34DCDC,GA_2B4A10,NoReg,NoKeep,to(&listed_stat<4,2>),out(next_listed[4]),false,0,nullptr},{GA_36039D,GA_2B4A10,NoReg,NoKeep,to(&listed_stat<5,2>),out(next_listed[5]),false,0,nullptr},
    {GA_34DD0C,GA_2B4B30,NoReg,NoKeep,to(&listed_stat<6,3>),out(next_listed[6]),false,0,nullptr},{GA_3604DD,GA_2B4B30,NoReg,NoKeep,to(&listed_stat<7,3>),out(next_listed[7]),false,0,nullptr},
    {GA_3474EC,GA_2AC010,NoReg,NoKeep,to(&listed_stat<8,4>),out(next_listed[8]),false,0,nullptr},{GA_35912D,GA_2AC010,NoReg,NoKeep,to(&listed_stat<9,4>),out(next_listed[9]),false,0,nullptr},
    {GA_359219,GA_2AC010,NoReg,NoKeep,to(&listed_stat<10,4>),out(next_listed[10]),false,0,nullptr},
    {GA_1F8AC,GA_22E2A0,NoReg,NoKeep,to(&army_owner<0>),out(next_owner[0]),false,0,nullptr},{GA_16DCDD,GA_22E2A0,NoReg,NoKeep,to(&army_owner<1>),out(next_owner[1]),false,0,nullptr},
    {GA_16DD04,GA_22E2A0,NoReg,NoKeep,to(&army_owner<2>),out(next_owner[2]),false,0,nullptr},{GA_170326,GA_22E2A0,NoReg,NoKeep,to(&army_owner<3>),out(next_owner[3]),false,0,nullptr},
    {GA_2C9414,GA_22E2A0,NoReg,NoKeep,to(&army_owner<4>),out(next_owner[4]),false,0,nullptr},{GA_2CB966,GA_22E2A0,NoReg,NoKeep,to(&army_owner<5>),out(next_owner[5]),false,0,nullptr},
    {GA_2CCAC1,GA_22E2A0,NoReg,NoKeep,to(&army_owner<6>),out(next_owner[6]),false,0,nullptr},{GA_88CFE9,GA_22E2A0,NoReg,NoKeep,to(&army_owner<7>),out(next_owner[7]),false,0,nullptr},
    {GA_34C27B,GA_22E2A0,NoReg,NoKeep,to(&army_owner<8>),out(next_owner[8]),false,0,nullptr},{GA_35420B,GA_22E2A0,NoReg,NoKeep,to(&army_owner<9>),out(next_owner[9]),false,0,nullptr},
    {GA_35E880,GA_22E2A0,NoReg,NoKeep,to(&army_owner<10>),out(next_owner[10]),false,0,nullptr},{GA_368620,GA_22E2A0,NoReg,NoKeep,to(&army_owner<11>),out(next_owner[11]),false,0,nullptr},
    {GA_8FD4F5,GA_2B51D0,NoReg,NoKeep,to(&hook_card),out(next_card),false,0,nullptr},
    {GA_6BC355,GA_755F90,NoReg,NoKeep,to(&hook_tip),out(next_tip),false,0,nullptr},
    {GA_1C74DD,GA_22CB80,NoReg,NoKeep,to(&hook_now<0>),out(next_now[0]),false,0,nullptr},{GA_1CC189,GA_22CB80,NoReg,NoKeep,to(&hook_now<1>),out(next_now[1]),false,0,nullptr},
    {GA_931BE4,GA_8AAFC0,NoReg,NoKeep,to(&hook_picture),out(next_picture),false,0,nullptr},
    {GA_905398,GA_931820,Rdi,KeepFlag0+0,to(&draw_flag<0>),out(next_flag[0]),false,0,nullptr},{GA_905FE8,GA_931820,R12,KeepFlag0+1,to(&draw_flag<1>),out(next_flag[1]),false,0,nullptr},
    {GA_780214,GA_931820,Rbp,KeepFlag0+2,to(&draw_flag<2>),out(next_flag[2]),false,0,nullptr},{GA_894F5C,GA_931820,Rsi,KeepFlag0+3,to(&draw_flag<3>),out(next_flag[3]),false,0,nullptr},
    {GA_89530D,GA_931820,Rbx,KeepFlag0+4,to(&draw_flag<4>),out(next_flag[4]),false,0,nullptr},{GA_921940,GA_931820,Rbp,KeepFlag0+5,to(&draw_flag<5>),out(next_flag[5]),false,0,nullptr},
    {GA_921CA4,GA_931820,Rsi,KeepFlag0+6,to(&draw_flag<6>),out(next_flag[6]),false,0,nullptr},{GA_7F365D,GA_931820,Rsi,KeepFlag0+7,to(&draw_flag<7>),out(next_flag[7]),false,0,nullptr},
    {GA_7FA60B,GA_9318A0,R15,KeepMark0,to(&draw_node<0>),out(next_mark_node[0]),false,0,nullptr},{GA_7FA7C4,GA_9318A0,R15,KeepMark1,to(&draw_node<1>),out(next_mark_node[1]),false,0,nullptr},
    {GA_9053BE,GA_9332B0,Rdi,KeepName0,to(&draw_name<0>),out(next_words[0]),false,0,nullptr},{GA_90600E,GA_9332B0,R12,KeepName1,to(&draw_name<1>),out(next_words[1]),false,0,nullptr},
    {GA_7FA626,GA_9332B0,R15,KeepName2,to(&draw_name<2>),out(next_words[2]),false,0,nullptr},{GA_7FA7D8,GA_9332B0,R15,KeepName3,to(&draw_name<3>),out(next_words[3]),false,0,nullptr},
    {GA_90A9E4,GA_233CF0,R14,NoKeep,to(&box_learned),out(next_learned),false,0,nullptr},{GA_90AA67,GA_8EF940,R12,NoKeep,to(&box_only),out(next_box),false,0,nullptr},
    {GA_7F8FE0,GA_7E7740,Rbx,NoKeep,to(&box_button),out(next_button),false,0,nullptr},{GA_7F326F,GA_8AB6B0,R14,NoKeep,to(&mark_for_line),out(next_line_mark),false,0,nullptr},
    {GA_1AC506,GA_22CB80,Rdi,NoKeep,to(&flag_now),out(next_flag_now),false,0,nullptr},{GA_1AC52E,GA_1A8140,Rdi,NoKeep,to(&draw_troop_flag),out(next_draw_flag),false,0,nullptr},
    {GA_1CBAF9,GA_1CCB30,NoReg,NoKeep,to(&look_again),out(next_pieces),false,0,nullptr},{GA_1CC0D0,GA_1CFCA0,NoReg,NoKeep,nullptr,out(next_action),false,0,nullptr},   // troops1227; hook = nullptr: write_action
    {GA_1CC16F,GA_37FA30,NoReg,NoKeep,to(&hook_sink),out(next_sink),false,0,nullptr},{GA_1CDC40,GA_BAAF50,NoReg,NoKeep,to(&hook_ground),out(next_ground),false,0,nullptr},
    {GA_1CDCC1,GA_22CB80,R14,NoKeep,to(&hook_height),out(next_height),false,0,nullptr},{GA_1C2EBB,GA_22CB80,Rsi,NoKeep,to(&hook_arrows),out(next_arrows),false,0,nullptr},
    {GA_7C6E13,GA_330B90,Rdi,NoKeep,to(&balloon_window),out(next_ask_force[0]),false,0,nullptr},{GA_8FD423,GA_22E450,NoReg,NoKeep,to(&balloon_person),out(next_ask_force[1]),false,0,nullptr},
    {GA_16AF27,GA_16B730,NoReg,NoKeep,to(&hook_exchange),out(next_exchange),false,0,nullptr},{GA_7FCB23,GA_16B180,NoReg,NoKeep,to(&shown_damage<0>),out(next_shown[0]),false,0,nullptr},
    {GA_7FCB4C,GA_16B180,NoReg,NoKeep,to(&shown_damage<1>),out(next_shown[1]),false,0,nullptr},{GA_916411,GA_16B180,NoReg,NoKeep,to(&shown_damage<2>),out(next_shown[2]),false,0,nullptr},
    {GA_927EB7,GA_BED0,NoReg,NoKeep,to(&outline_again),out(next_outline),false,0,nullptr},
};
static Slot slots[]={
    {GA_1A35A28,GA_35E810,to(&column_of_troop<0>),out(next_column[0]),0},{GA_1A35D28,GA_3685B0,to(&column_of_troop<1>),out(next_column[1]),0},
    {GA_1A35A38,GA_34C1F0,to(&sort_of_troop<0>),out(next_sort[0]),0},{GA_1A35D38,GA_354180,to(&sort_of_troop<1>),out(next_sort[1]),0},
    {GA_1A3AC18,GA_364730,to(&column_of_force),out(next_column[2]),0},{GA_1A3C348,GA_363720,to(&column_of_form<3>),out(next_column[3]),0},{GA_1A3C408,GA_35B920,to(&column_of_form<4>),out(next_column[4]),0},
};
static bool pictures() {for(const Site &s:sites)if(s.id==GA_931BE4)return standing(s.handle) && InterlockedCompareExchange(&mark_state,0,0)!=2;return false;}   // nobody else knows our numbers
static bool troop_looks() {   // without the first two the model would stand still or stay behind a troop that changed; the height, the arrows and the sinking are one thing less each
    static bool known;if(known)return true;
    unsigned n=0;for(const Site &s:sites)if((s.id==GA_1CBAF9 || s.id==GA_1CC0D0 || s.id==GA_1CDCC1 || s.id==GA_1CDC40) && standing(s.handle))++n;
    known=n==4;return known;
}
static bool matchup_works() {if(!asked)return true;for(const Site &s:sites)if(s.id==GA_16AF27)return standing(s.handle);return false;}   // nobody was asked before the first edit about a formation
static bool works() {for(const Entry &e:entries)if(e.needed && !standing(e.handle))return false;for(const Site &s:sites)if(s.needed && !standing(s.handle))return false;return true;}
static Obj write_relay(Obj at,const Entry &e,unsigned rva) {
    Obj p=at;const auto put=[&](std::initializer_list<uint8_t> b) {for(const uint8_t x:b)*p++=x;};
    if(e.id==GA_2C70B0) {put({0x4C,0x8B,0xC3,0x4C,0x8B,0x0C,0x24});posts::absolute_jump(p,e.hook);return at;}   // mov r8,rbx; mov r9,[rsp]; the hook is the whole function
    put({0x49,0x8B,0x8E,0x78,0x04,0,0,0x49,0x8B,0x96,0x70,0x04,0,0,0x41,0x50,0x48,0x83,0xEC,0x28,0x48,0xB8});   // 88D07C: rcx = the row, rdx = the troop; r8 is what the original compares with afterwards
    memcpy(p,&e.hook,8);p+=8;put({0xFF,0xD0,0x48,0x83,0xC4,0x28,0x41,0x58,0x48,0x8B,0xD0});posts::absolute_jump(p,image+rva+e.len);return at;
}
static bool install() {
    if(asked || !layout || !layout->hook_span)return asked && works();
    asked=true;constexpr unsigned Cell=64,Page=4096,Relays=sizeof(entries)/sizeof(entries[0])+sizeof(sites)/sizeof(sites[0]),PageCells=Page/Cell;
    Obj pages[(Relays+PageCells-1)/PageCells]={};for(Obj &p:pages)if(!(p=posts::allocate_near()))return false;
    Obj aside=posts::allocate_near();if(!aside)return false;   // stays writable: the registers the relays put aside
    kept=reinterpret_cast<Obj *>(aside);static_assert(KeepAll*8<=Page,"one page");
    unsigned used=0,ok_entries=0,ok_sites=0,ok_slots=0;const auto cell=[&]() {const unsigned n=used++;return pages[n/PageCells]+n%PageCells*Cell;};
    bool whole=GA(GA_18B4D1)!=0;
    for(Entry &e:entries) {
        const unsigned at=GA(e.id);if(!at || memcmp(image+at,e.bytes,e.len)) {whole=whole && !e.needed;continue;}
        e.relay=cell();
        if(!e.next) {write_relay(e.relay,e,at);continue;}
        posts::absolute_jump(e.relay,e.hook);memcpy(e.relay+32,e.bytes,e.len);posts::absolute_jump(e.relay+32+e.len,image+at+e.len);*e.next=e.relay+32;
    }
    for(Site &s:sites) {
        if(!GA(s.id) || !GA(s.target)) {whole=whole && !s.needed;continue;}
        s.relay=cell();*s.next=image+GA(s.target);Obj p=s.relay;
        if(s.reg!=NoReg && s.keep==NoKeep) {p[0]=static_cast<uint8_t>(s.reg>7?0x4D:0x4C);p[1]=0x8B;p[2]=static_cast<uint8_t>(0xC0|(s.reg&7));p+=3;}   // mov r8,reg
        else if(s.reg!=NoReg) {   // mov [kept+keep*8],reg
            p[0]=static_cast<uint8_t>(s.reg>7?0x4C:0x48);p[1]=0x89;p[2]=static_cast<uint8_t>(5|((s.reg&7)<<3));
            const int32_t d=static_cast<int32_t>(reinterpret_cast<Obj>(kept+s.keep)-(p+7));memcpy(p+3,&d,4);p+=7;
        }
        if(s.hook)posts::absolute_jump(p,s.hook);else write_action(p);
    }
    DWORD old=0;for(Obj p:pages) {VirtualProtect(p,Page,PAGE_EXECUTE_READ,&old);FlushInstructionCache(GetCurrentProcess(),p,Page);}
    if(whole) {   // the needed ones first; one of them refused = none
        for(Entry &e:entries)if(e.relay && e.needed)ok_entries+=standing(e.handle=layout->hook_block(ShipOwner,GA(e.id),e.bytes,e.len,e.relay,LAYOUT_ALL_OR_NONE));
        for(Site &s:sites)if(s.relay && s.needed)ok_sites+=standing(s.handle=layout->hook_call(ShipOwner,GA(s.id),GA(s.target),s.relay,s.next,LAYOUT_ALL_OR_NONE));
        if(works()) {
            for(Entry &look:entries)if(look.relay && !look.needed)ok_entries+=standing(look.handle=look.len==5?layout->hook_block(LookOwner,GA(look.id),look.bytes,look.len,look.relay,0):layout->hook_span(LookOwner,GA(look.id),look.bytes,look.len,look.relay,0));
            for(Site &look:sites)if(look.relay && !look.needed)ok_sites+=standing(look.handle=layout->hook_call(LookOwner,GA(look.id),GA(look.target),look.relay,look.next,LAYOUT_CHAIN_OK));
            for(Slot &v:slots)if(GA(v.id) && GA(v.target)) {*v.next=image+GA(v.target);ok_slots+=standing(v.handle=layout->hook_vtable(LookOwner,GA(v.id),GA(v.target),v.hook,v.next,LAYOUT_CHAIN_OK));}
        }
    }
    editor_log("scenario_editor_ships_install",ok_entries|(ok_sites<<8)|(ok_slots<<16)|(whole?1u<<24:0u),works()?1u:0u);
    return works();
}
#endif
}
