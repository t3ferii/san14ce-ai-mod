// 진형 바꿔 읽기 (ships1226-24..28): the values, the reach, the words and the pictures of what stands in the place of a troop's formation (scenario_form_rules.h).
// Inside namespace ships (scenario_editor_ship_hooks.inl), which holds the tables of the places and puts them in. The original always gets its own number and its own
// row; what is asked with a troop or an officer in hand is answered for that leader, what is asked with a force alone for the force.
// ---- the five values. 2B4460 공군, 2B4750 공성, 2AC0A0 방어, 2AC5A0 파성, 2B2550 기동 read the row of a troop's formation with one CALL each: the relay hands the troop over (r8).
using StatFn=unsigned(__fastcall *)(Obj);
static StatFn next_stat[sedit::FormationFields],next_listed[11];
static Obj list_officer() {Obj p=pointer(image+GA(GA_27812B0),0);return p && valid_object(p)?p:nullptr;}   // 27812B0 = the officer for whom a list of formations is open (0 = none)
static unsigned stat_of(const sedit::World &w,unsigned id,StatFn next,unsigned stat) {
    if(sedit::our_form(id))return sedit::form_rules().defs[id].value[stat];
    Obj row=sedit::formation_at(w,id);return row?next(row):0u;
}
static volatile LONG told[sedit::FormationFields+1][sedit::LastForm+1];   // the five values and the reach, a bit for each place: one line of the log for each
static void tell(unsigned what,unsigned id,unsigned place,unsigned value) {
    volatile LONG &t=told[what][id];if(t>>place&1 || InterlockedOr(&t,1L<<place)>>place&1)return;
    editor_log(what<sedit::FormationFields?"scenario_editor_form_value":"scenario_editor_form_reach",id|(place<<8)|(what<<16),value);
}
template<unsigned K> static unsigned __fastcall army_stat(Obj row,uint64_t,Obj army) {
    if(!on() || !row || !army)return next_stat[K](row);
    const sedit::World w=game_world();const unsigned place=place_of(w,row),id=place?army_form(w,army,place):0u;if(id==place)return next_stat[K](row);
    const unsigned value=stat_of(w,id,next_stat[K],K);tell(K,id,place,value&0xFFu);return value;
}
template<unsigned I,unsigned K> static unsigned __fastcall listed_stat(Obj row) {   // a column of the officer's list of formations: the value itself and what it is sorted by
    Obj officer=on() && row?list_officer():nullptr;if(!officer)return next_listed[I](row);
    const sedit::World w=game_world();const unsigned place=place_of(w,row),id=place?officer_form(w,officer,place):0u;
    return id==place?next_listed[I](row):stat_of(w,id,next_listed[I],K);
}
// 2AAE20(force, row, 1 기동 / 2 공군 / 3 공성 / 4 파성 / 5 방어) = the value of the row and what the policies of the force add for that formation: the place keeps the second.
using TotalFn=int(__fastcall *)(Obj,Obj,unsigned);
static TotalFn next_total;
static bool from_list(const void *from,std::initializer_list<unsigned> sites) {for(const unsigned s:sites)if(from==image+GA(s)+5)return true;return false;}
static int __fastcall hook_total(Obj force,Obj row,unsigned kind) {
    const void *const from=_ReturnAddress();const int was=next_total(force,row,kind);
    if(!on() || !row || kind<1 || kind>sedit::FormationFields)return was;
    const sedit::World w=game_world();const unsigned place=place_of(w,row);if(!place)return was;
    Obj officer=from_list(from,{GA_35915C,GA_35FC3C,GA_3603CC,GA_36050C,GA_36064C})?list_officer():nullptr;
    const unsigned id=officer?officer_form(w,officer,place):sedit::force_form(sedit::form_rules(),force_number(w,force),place);if(id==place)return was;
    const StatFn get=fn<StatFn>(formations::getter(kind-1));
    return was-static_cast<int>(get(row)&0xFFu)+static_cast<int>(stat_of(w,id,get,kind-1)&0xFFu);
}
// ---- the reach. 2C9080(force, row) = attacks over two cells. All its callers that mean a troop ask 22E2A0(troop) for the force just before; the two columns of the
// officer's list (363540, 350360) ask for the list's officer. Whoever makes a reach out of it (Convenience: 숙련 설정, combat.reach) asks reach_answer behind it.
using OwnerFn=Obj(__fastcall *)(Obj);using ReachFn=int(__fastcall *)(Obj,Obj);
constexpr unsigned OwnerSites=12;
static OwnerFn next_owner[OwnerSites];static ReachFn next_reach;
struct ReachAsk {Obj army,force;};
static thread_local ReachAsk reach_ask;static thread_local uint32_t reach_said;
template<unsigned K> static Obj __fastcall army_owner(Obj army) {Obj f=next_owner[K](army);reach_ask={army,f};return f;}
static unsigned cells_of(const sedit::World &w,Obj force,unsigned id) {
    const sedit::FormRules &r=sedit::form_rules();if(sedit::our_form(id))return r.defs[id].reach+1u;
    Obj row=sedit::formation_at(w,id);if(!row || !next_reach(force,row))return 1;
    return sedit::ship_number(id) && r.reach[id]==3?3u:2u;
}
static int __fastcall hook_reach(Obj force,Obj row) {
    const void *const from=_ReturnAddress();const ReachAsk ask=reach_ask;reach_ask={};reach_said=0;
    if(!on() || !row || !force)return next_reach(force,row);
    const sedit::World w=game_world();const unsigned place=place_of(w,row);if(!place)return next_reach(force,row);   // a supply troop's own row
    Obj officer=!ask.army && from_list(from,{GA_3635BD,GA_3503EE})?list_officer():nullptr;
    const unsigned id=ask.army && ask.force==force?army_form(w,ask.army,place):officer?officer_form(w,officer,place):sedit::force_form(sedit::form_rules(),force_number(w,force),place);
    const unsigned cells=cells_of(w,force,id);reach_said=cells|(id<<8);if(id!=place)tell(sedit::FormationFields,id,place,cells);
    return cells>1?1:0;
}
static uint32_t __cdecl reach_answer() {return reach_said;}   // of the 2C9080 this thread asked last: cells | what stands there << 8, 0 = the original's answer stands
// ---- what our other DLLs ask (editor.forms): any thread.
static uint32_t __cdecl ask_look(void *army) {   // what the flag of a troop shows, as 22CB80 says it; 100h | id = a ship of ours
    Obj a=static_cast<Obj>(army);const unsigned n=fn<unsigned(__fastcall *)(Obj)>(GA_22CB80)(a)&0xFFu;if(!on())return n;
    const sedit::World w=game_world();const unsigned id=army_form(w,a,n);
    return sedit::new_ship(id)?0x100u|id:sedit::own_form(id)?sedit::form_rules().defs[id].base:id;
}
static int __cdecl ask_reach(void *army) {   // 0 = as without us
    Obj a=static_cast<Obj>(army);if(!on() || !a)return 0;
    const sedit::World w=game_world();const unsigned n=fn<unsigned(__fastcall *)(Obj)>(GA_22CB80)(a)&0xFFu,id=army_form(w,a,n);Obj force=sedit::force_at(w,army_force(a));
    return force && (sedit::water_place(n) || sedit::land_place(n)) && next_reach?static_cast<int>(cells_of(w,force,id)):0;
}
static int __cdecl ask_value(uint32_t force,uint32_t place,uint32_t stat) {   // -1 = as without us
    if(!on() || stat>=sedit::FormationFields)return -1;
    const unsigned id=sedit::force_form(sedit::form_rules(),force,place);if(id==place)return -1;
    return static_cast<int>(stat_of(game_world(),id,fn<StatFn>(formations::getter(stat)),stat)&0xFFu);
}
static const San14EditorFormsV1 forms_service={sizeof(San14EditorFormsV1),&ask_look,&ask_reach,&ask_value};
// ---- 진형 상성 (traits1227-2). 16AC00 works out one direction of an exchange with 16B730(pair, sums), called from there alone: pair +0 -> the attacker {number, +4 kind}, +8 the
// one that is hit, +Ch its kind; the damage comes out in sums +20h (16 bits), and the tactics (170D80) and the loss (175950) go on from it. What a screen says beforehand asks
// 16B180 itself: 7FCB23, 7FCB4C (the order of an attack, both ways) and 916411 (the bar of ten days). Our own 예상 피해량 asks editor.matchup.
using ExchangeFn=void(__fastcall *)(Obj,Obj);using NormalFn=void(__fastcall *)(Obj,float,float,Obj,float,float,int *);
static ExchangeFn next_exchange;static NormalFn next_shown[3];
constexpr unsigned KindTroop=0x1B,ExchangeDamage=0x20,ArmySoldiers=0x16;
static unsigned stands(const sedit::World &w,Obj army) {const unsigned place=place_of(w,fn<Obj(__fastcall *)(Obj)>(GA_22CAD0)(army));return place?army_form(w,army,place):0u;}
static int matchup(Obj from,Obj to,int was) {   // both are troops
    const sedit::FormRules &r=sedit::form_rules();if(was<=0 || !fights() || !r.matches || !from || !to || !valid_object(from) || !valid_object(to))return was;
    const sedit::World w=game_world();const int men=sedit::field<uint16_t>(to,ArmySoldiers);   // each blow takes its soldiers at once, so the blows of one exchange together are never more than the troop had (traits1227-6); nobody left: as the original
    return w.root && men?sedit::matched(r,stands(w,from),stands(w,to),was,men):was;
}
static bool is_troop(Obj o) {return o && valid_object(o) && reinterpret_cast<unsigned(__fastcall *)(Obj)>(vslot(o,0x10))(o)==KindTroop;}
static void __fastcall hook_exchange(Obj pair,Obj sums) {
    next_exchange(pair,sums);if(!fights() || !sedit::form_rules().matches || !pair || !sums)return;
    Obj who=pointer(pair,0);if(!who || dword(who,4)!=KindTroop || dword(pair,0xC)!=KindTroop)return;
    const sedit::World w=game_world();uint16_t &d=sedit::field<uint16_t>(sums,ExchangeDamage);if(!w.root || !d)return;
    Obj from=sedit::army_at(w,sedit::field<uint16_t>(who,0)),to=sedit::army_at(w,sedit::field<uint16_t>(pair,8));const int was=d,now=matchup(from,to,was);if(now==was)return;
    d=static_cast<uint16_t>(now);static volatile LONG lines;if(InterlockedIncrement(&lines)<=20)editor_log("scenario_editor_matchup",stands(w,from)|(stands(w,to)<<8),static_cast<unsigned>(was)|(static_cast<unsigned>(now)<<16));
}
template<unsigned K> static void __fastcall shown_damage(Obj from,float attack,float a,Obj to,float b,float defense,int *out) {
    next_shown[K](from,attack,a,to,b,defense,out);if(fights() && sedit::form_rules().matches && out && is_troop(from) && is_troop(to))*out=matchup(from,to,*out);
}
static int __cdecl ask_matchup(void *from,void *to,int was) {Obj a=static_cast<Obj>(from),b=static_cast<Obj>(to);return matchup(a,b,facing::damage_now(a,b,was));}   // the side or the rear first, as in the fight
static const San14EditorMatchupV1 matchup_service={sizeof(San14EditorMatchupV1),&ask_matchup};
static int __cdecl ask_strikes(void *troop,uint32_t from,uint32_t to) {return facing::strikes(static_cast<Obj>(troop),static_cast<int>(from),static_cast<int>(to));}   // formrules1228-19
static const San14EditorStrikesV1 strikes_service={sizeof(San14EditorStrikesV1),&ask_strikes};
// ---- the words and the pictures (UI thread). A picture is asked for by number from many screens: the troop or the officer it is for is noted while the original draws.
static const wchar_t *brief_of(const sedit::World &w,unsigned id,const wchar_t *was) {if(sedit::our_form(id))return sedit::form_rules().defs[id].brief;Obj row=sedit::formation_at(w,id);return row?reinterpret_cast<const wchar_t *>(row+sedit::ShipRowShort):was;}
static const wchar_t *name_of(const sedit::World &w,unsigned id,const wchar_t *was) {if(sedit::our_form(id))return sedit::form_rules().defs[id].name;Obj row=sedit::formation_at(w,id);return row?reinterpret_cast<const wchar_t *>(row+sedit::ShipRowName):was;}
static const wchar_t *desc_of(const sedit::World &w,unsigned id,const wchar_t *was) {if(sedit::our_form(id))return sedit::form_rules().defs[id].desc;Obj row=sedit::formation_at(w,id);return row?reinterpret_cast<const wchar_t *>(row+sedit::ShipRowDesc):was;}
static Obj *kept;   // what a relay has put aside: a register of the caller, for the hooks whose arguments are all taken
enum Keep:unsigned {KeepFlag0,KeepFlagLast=KeepFlag0+7,KeepMark0,KeepMark1,KeepName0,KeepName1,KeepName2,KeepName3,KeepAll};
static Obj officer_in(const sedit::World &w,Obj record,unsigned at) {return record?sedit::person_num(w,dword(record,at)):nullptr;}
using FlagFn=uint64_t(__fastcall *)(Obj,unsigned,unsigned,unsigned,Obj,int);
static FlagFn next_flag[8];static FlagFn next_flag_window[2];
// 931820(windows, node, formation, rim, screen, 1): K 0..6 a troop, 7 the line of a list whose +4 is the number of the officer (7F365D)
template<unsigned K> static uint64_t __fastcall draw_flag(Obj windows,unsigned node,unsigned formation,unsigned rim,Obj screen,int one) {
    if(!on())return next_flag[K](windows,node,formation,rim,screen,one);
    const sedit::World w=game_world();Obj who=kept[KeepFlag0+K];
    const Drawing now(formation,K<7?army_form(w,who,formation):officer_form(w,officer_in(w,who,4),formation));
    return next_flag[K](windows,node,formation,rim,screen,one);
}
// 9318A0(node, formation, rim, screen, ..): the window of an officer (+178h his number)
using MarkNodeFn=uint64_t(__fastcall *)(Obj,unsigned,unsigned,Obj,int,int);
static MarkNodeFn next_mark_node[2];
template<unsigned K> static uint64_t __fastcall draw_node(Obj node,unsigned formation,unsigned rim,Obj screen,int a,int b) {
    if(!on())return next_mark_node[K](node,formation,rim,screen,a,b);
    const sedit::World w=game_world();const Drawing now(formation,officer_form(w,officer_in(w,kept[KeepMark0+K],0x178),formation));
    return next_mark_node[K](node,formation,rim,screen,a,b);
}
// 9332B0(windows, node, words, 1): the short name, +10h of the row of the formation
using WordsFn=uint64_t(__fastcall *)(Obj,unsigned,const wchar_t *,int);
static WordsFn next_words[4];
template<unsigned K> static uint64_t __fastcall draw_name(Obj windows,unsigned node,const wchar_t *words,int one) {   // 0, 1 a troop, 2, 3 the window of an officer
    if(on() && words) {
        const sedit::World w=game_world();Obj who=kept[KeepName0+K];const unsigned place=place_of(w,reinterpret_cast<const uint8_t *>(words)-sedit::ShipRowShort);
        const unsigned id=!place?0u:K<2?army_form(w,who,place):officer_form(w,officer_in(w,who,0x178),place);if(id!=place)words=brief_of(w,id,words);
    }
    return next_words[K](windows,node,words,one);
}
// A box of a formation (picture and short name) drawn once more for an officer: the boxes of the original skip a row they show already, and two officers have the same rows.
static bool boxes_ours;
static void draw_box(const sedit::World &w,Obj box,unsigned picture_node,unsigned name_node,Obj officer,Obj row) {
    if(!box || !row || (!on() && !boxes_ours))return;
    const unsigned place=place_of(w,row),id=place?officer_form(w,officer,place):0u;if(!place)return;
    boxes_ours=boxes_ours || id!=place;if(!boxes_ours)return;   // nothing of ours has been on such a box: the original's picture is right
    unsigned number=0;{const Drawing now(place,id);number=fn<MarkFn>(GA_8AB6B0)(nullptr,place);}
    fn<uint64_t(__fastcall *)(Obj,unsigned,unsigned,Obj,int,int)>(GA_931AB0)(box+0x130,picture_node,number,box,1,0);   // as 8EF940 and 7E7740 do it
    fn<WordsFn>(GA_9332B0)(box+0x130,name_node,id==place?reinterpret_cast<const wchar_t *>(row+sedit::ShipRowShort):brief_of(w,id,L""),1);
}
using LearnedFn=int(__fastcall *)(Obj,unsigned);using BoxFn=void(__fastcall *)(Obj,Obj);
static LearnedFn next_learned;static BoxFn next_box,next_button;
static int __fastcall box_learned(Obj officer,unsigned formation,Obj box) {   // 90A9E4, the ten boxes of the officer's window: does he know the formation of this box
    const int r=next_learned(officer,formation);if(box)draw_box(game_world(),box,4,3,officer,pointer(box,0x178));
    return r;
}
static void __fastcall box_only(Obj box,Obj row,Obj officer) {next_box(box,row);draw_box(game_world(),box,4,3,officer,row);}   // 90AA67: the one box of an officer with a formation of his own
static void __fastcall box_button(Obj button,Obj row,Obj officer) {next_button(button,row);draw_box(game_world(),button,3,4,officer,row);}   // 7F8FE0: a button of 출진
static unsigned __fastcall mark_for_line(Obj self,unsigned formation,Obj line) {   // 7F326F: a troop that is being made, +0 the number of its leader
    if(!on() || !line)return fn<MarkFn>(GA_8AB6B0)(self,formation);
    const sedit::World w=game_world();const Drawing now(formation,officer_form(w,officer_in(w,line,0),formation));
    return fn<MarkFn>(GA_8AB6B0)(self,formation);
}
static MarkFn next_line_mark;
// ---- the flag of a troop on the map. 1AC320 draws it again when 22CB80 says another number than +210h; what stands there can change under the same number.
using DrawFlagFn=void(__fastcall *)(Obj,unsigned);
static NowFn next_flag_now;static DrawFlagFn next_draw_flag;static std::unordered_map<Obj,uint32_t> flag_ids;   // drawn_as
static unsigned __fastcall flag_now(Obj army,uint64_t,Obj display) {
    const unsigned n=next_flag_now(army);if(!on() && flag_ids.empty())return n;
    const auto it=flag_ids.find(display);const unsigned has=it==flag_ids.end()?n&0xFFu:it->second,id=army_form(game_world(),army,n&0xFFu);
    return dword(display,0x210)==n && has!=drawn_as(id)?0xFFu:n;   // 0xFF: no number of a troop; the original asks again and draws
}
static void __fastcall draw_troop_flag(Obj flag,unsigned formation,Obj display) {
    Obj army=display?pointer(display,0x1F0):nullptr;const unsigned id=army?army_form(game_world(),army,formation):formation;
    if(id!=formation) {if(flag_ids.size()>2000)flag_ids.clear();}else flag_ids.erase(display);
    {const Drawing now(formation,id);next_draw_flag(flag,formation);}
    if(id!=formation)flag_ids[display]=drawn_as(id);   // after: the picture may have been made just now
}
// ---- the balloon that explains a formation: 8A49D0(balloon), +178h the row, +180h the force. The two screens that open it ask for the force of their officer just before.
using BalloonFn=void(__fastcall *)(Obj);using AskForceFn=Obj(__fastcall *)(Obj);
static BalloonFn next_balloon;static AskForceFn next_ask_force[2];static Obj balloon_officer;
static Obj __fastcall balloon_window(Obj force,uint64_t,Obj window) {balloon_officer=on()?officer_in(game_world(),window,0x178):nullptr;return next_ask_force[0](force);}   // 7C6E13
static Obj __fastcall balloon_person(Obj officer) {balloon_officer=on()?officer:nullptr;return next_ask_force[1](officer);}   // 8FD423
static void __fastcall hook_balloon(Obj balloon) {
    next_balloon(balloon);Obj officer=balloon_officer;balloon_officer=nullptr;
    Obj row=on() && balloon?pointer(balloon,0x178):nullptr;if(!row)return;
    const sedit::World w=game_world();const unsigned place=place_of(w,row);if(!place)return;
    Obj force=pointer(balloon,0x180);const unsigned id=officer?officer_form(w,officer,place):sedit::force_form(sedit::form_rules(),force_number(w,force),place);if(id==place)return;
    const WordsFn put=fn<WordsFn>(GA_9332B0);Obj windows=balloon+0x130;
    put(windows,3,brief_of(w,id,L""),1);put(windows,10,desc_of(w,id,L""),1);
    if(Obj part=fn<Obj(__fastcall *)(Obj,unsigned)>(GA_92F390)(windows,7))
        put(part+0x130,4,fn<const wchar_t *(__fastcall *)(unsigned)>(GA_30F010)(force && valid_object(force) && next_reach && cells_of(w,force,id)>1?0x338u:0x339u),1);
}
static const wchar_t *__fastcall target_name(Obj row,Obj army) {   // 88D07C: the formation of the troop a tactic is aimed at (the relay puts the answer where the original has the words of the row)
    const wchar_t *const was=reinterpret_cast<const wchar_t *>(row+sedit::ShipRowShort);if(!on())return was;
    const sedit::World w=game_world();const unsigned place=place_of(w,row),id=place && army && valid_object(army)?army_form(w,army,place):place;return id==place?was:brief_of(w,id,was);
}
// ---- the columns of the lists: a function of the line gives the words; the ones it is sorted by come as {1, words}.
struct SortKey {uint32_t kind,pad;const wchar_t *words;};
using ColumnFn=const wchar_t *(__fastcall *)(Obj);using SortFn=SortKey *(__fastcall *)(SortKey *,Obj);
static ColumnFn next_column[5];static SortFn next_sort[2];
template<unsigned K> static const wchar_t *__fastcall column_of_troop(Obj army) {   // 0 on land, 1 on the water
    const wchar_t *const was=next_column[K](army);if(!on() || !army)return was;
    const unsigned place=army[K?sedit::ArmyShipAt:sedit::ArmyLandAt];const sedit::World w=game_world();const unsigned id=army_form(w,army,place);return id==place?was:brief_of(w,id,was);
}
template<unsigned K> static SortKey *__fastcall sort_of_troop(SortKey *out,Obj army) {
    SortKey *r=next_sort[K](out,army);if(!on() || !army || !r)return r;
    const unsigned place=army[K?sedit::ArmyShipAt:sedit::ArmyLandAt];const sedit::World w=game_world();const unsigned id=army_form(w,army,place);if(id!=place)r->words=name_of(w,id,r->words);
    return r;
}
static const wchar_t *__fastcall column_of_force(Obj force) {   // the ship of its stage
    const wchar_t *const was=next_column[2](force);if(!on() || !force)return was;
    const unsigned place=force[sedit::ForceShipStage];const sedit::World w=game_world();const unsigned id=sedit::water_place(place)?sedit::force_form(sedit::form_rules(),force_number(w,force),place):place;
    return id==place?was:brief_of(w,id,was);
}
template<unsigned K> static const wchar_t *__fastcall column_of_form(Obj row) {   // the officer's list: 3 the short name, 4 the words
    const wchar_t *const was=next_column[K](row);Obj officer=on() && row?list_officer():nullptr;if(!officer)return was;
    const sedit::World w=game_world();const unsigned place=place_of(w,row),id=place?officer_form(w,officer,place):0u;return id==place?was:K==3?brief_of(w,id,was):desc_of(w,id,was);
}
