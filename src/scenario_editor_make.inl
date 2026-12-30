// map1225-4 (user 2026-12-25 「무장한테 신전법 신개성 주고싶을때 바로 줄 수 있어야하고」): 만들면 이미 주어져 있다. Included by scenario_editor_screen.inl.
// From an officer: the list of a 개성 / 전법 slot has 「새로 만들어서 주기」 on top. The new thing stands in the slot in the same step (one 되돌리기 takes both),
// its page opens in the officer's own panel and 「완료」 goes back to him. From a thing: 「무장에게 주기」 is a list of officers; a press gives it or takes it back.
// Whose slot it is was written down when the list was pressed (Make::who): another officer opened meanwhile never gets it.
static bool make_tactic() {return m.make.kind==AbTactic;}
static unsigned &made_thing(bool tactic) {return tactic?m.tactic:m.trait;}
static std::wstring thing_name(const sedit::World &w,bool tactic,unsigned id) {return tactic?sedit::tactic_name(w,id):sedit::trait_name(w,id);}
static unsigned thing_holders(const sedit::World &w,bool tactic,unsigned id) {return tactic?tactic_holders(w,id):static_cast<unsigned>(sedit::trait_holders(w,id).size());}
static bool thing_free(const sedit::World &w,bool tactic) {return (tactic?sedit::free_tactic(w):sedit::free_new_trait(w))!=0;}
static void make_lists_shut() {m.trait_pick_field=m.tactic_pick_field=-1;m.copy_pick=CopyNone;m.look_pick=m.tactic_base_too=false;m.look_part=0;}
static void make_close() {   // back to the officer; the pages of 자료 show what they showed before
    if(!m.make.kind)return;
    made_thing(make_tactic())=m.make.was;make_lists_shut();m.make=Make{};m.picker=0;m.t_field=0;
}
static bool make_stands(const sedit::World &w) {   // false: the player went somewhere else, or 되돌리기 took the thing away
    const Make &k=m.make;if(!k.kind)return false;
    return k.tab==m.tab && k.table==m.table && k.person==m.person && k.serial==m.t_sel_serial && made_thing(make_tactic())==k.id && (k.id?!thing_name(w,make_tactic(),k.id).empty():m.copy_pick!=CopyNone);
}
// The thing goes into the slot (field), into the first empty slot of each (field 0), or in the place of another (instead). Who has it is passed over.
static unsigned give_to(const sedit::World &w,bool tactic,unsigned id,const std::vector<unsigned> &who,unsigned field,unsigned instead,unsigned &full) {
    const unsigned first=tactic?sedit::FieldTactic:sedit::FieldTrait,slots=tactic?sedit::TacticSlots:sedit::TraitSlots;std::vector<sedit::Op> ops;full=0;
    for(unsigned n:who) {
        uint8_t *p=sedit::person_num(w,n);if(!p || !sedit::person_field_allowed(w,n,first))continue;
        unsigned at=0,empty=0;bool has=false;
        for(unsigned k=0;k<slots;++k) {const unsigned v=static_cast<unsigned>(table_value(p,first+k));has=has || v==id;if(!v && !empty)empty=first+k;if(instead && v==instead && !at)at=first+k;}
        if(has)continue;
        if(!at)at=field?field:empty;
        if(at)ops.push_back(sedit::Op{sedit::OpKind::PersonFieldSet,n,at,id});else ++full;
    }
    return ops.empty()?0u:live_people_fields(ops);
}
static std::wstring make_whom(const sedit::World &w) {return m.make.who.size()==1?L"「"+person_name(w,m.make.who[0])+L"」":L"무장 "+std::to_wstring(m.make.who.size())+L"명";}
static void make_from(unsigned from,unsigned instead) {
    const bool tactic=make_tactic();const unsigned id=tactic?tactic_from(from,true):trait_from(from,true);if(!id) {make_close();return;}
    m.make.id=id;m.make.made=true;if(!edit::undo.empty())edit::undo.back().made=about_of(static_cast<AboutKind>(m.make.kind),id);
    const sedit::World w=game_world();unsigned full=0;const unsigned done=give_to(w,tactic,id,m.make.who,m.make.field,instead,full);
    if(done)edit::undo.back().joined=true;   // one 되돌리기: the slot and the thing
    const std::wstring thing=tactic?L"전법":L"개성";
    session::say(done?L"새 "+thing+L"을 만들어 "+make_whom(w)+L"에게 주었습니다. 이름과 효과를 정하고 「완료」를 누르세요."+(full?L" 칸이 모두 찬 무장 "+std::to_wstring(full)+L"명은 빠졌습니다.":L""):
        L"새 "+thing+L"을 만들었지만 "+(full?L"칸이 모두 차서 ":L"")+L"무장에게 넣지 못했습니다. 아래 「무장에게 주기」에서 바꿀 칸을 고르세요.");
    editor_log("scenario_editor_make",id|(tactic?1u<<16:0u),done|(full<<16));
}
enum MakeHow:unsigned {MakeNew=0,MakeOwn,MakeAll};   // from the start, a copy for these officers only, the thing itself for all who have it
static void make_start(unsigned how,bool tactic,unsigned about) {
    const sedit::World w=game_world();Make k;k.kind=tactic?AbTactic:AbTrait;
    if(ui_mode()==ModeTable && m.t_field) {k.who=table_chosen();k.field=m.t_field<PkBase?m.t_field:0u;}
    else {const unsigned n=target(about,AbPerson);if(!n)return;k.who.push_back(n);k.field=m.picker;}
    const unsigned first=tactic?sedit::FieldTactic:sedit::FieldTrait;
    if(k.who.empty() || (k.field && (k.field<first || k.field>=first+(tactic?sedit::TacticSlots:sedit::TraitSlots))))return;
    unsigned now=0;if(k.field && k.who.size()==1)if(uint8_t *p=sedit::person_num(w,k.who[0]))now=static_cast<unsigned>(table_value(p,k.field));
    if(how!=MakeNew && !now)return;
    if(how!=MakeAll && !thing_free(w,tactic)) {session::say(tactic?L"빈 전법 칸이 없습니다. 쓰지 않는 새 전법을 먼저 지우세요.":L"빈 개성 칸이 없습니다. 쓰지 않는 새 개성을 먼저 지우세요.");return;}
    make_close();
    k.was=made_thing(tactic);k.tab=m.tab;k.table=m.table;k.person=m.person;k.serial=m.t_sel_serial;k.id=how==MakeAll?now:0u;
    make_lists_shut();m.give=m.give_full=0;m.full_page=false;m.make=k;made_thing(tactic)=k.id;
    if(how==MakeNew)copy_open(tactic?CopyNewTactic:CopyNewTrait);
    else if(how==MakeOwn)make_from(now,now);
}
static bool made_step(const edit::Undo &u,unsigned id) {   // a step of this page: the thing's own numbers and words, or who has it
    if(!u.people.empty())return true;
    if(u.keyed.empty() || u.bundle)return false;
    for(const edit::KeyedPrev &k:u.keyed) {
        const bool text=k.kind==sedit::OpKind::Text && (k.b==sedit::TextTraitDesc || k.b==sedit::TextTacticName || k.b==sedit::TextTacticDesc);
        if(k.a!=id || !(text || k.kind==sedit::OpKind::TraitDef || k.kind==sedit::OpKind::TraitName || k.kind==sedit::OpKind::TacticDef))return false;
    }
    return true;
}
static void make_cancel() {   // neither the thing nor the slot stays
    const Make k=m.make;if(!k.made) {make_close();return;}
    const unsigned about=about_of(static_cast<AboutKind>(k.kind),k.id);size_t at=edit::undo.size();bool found=false;
    while(at && !found) {--at;found=edit::undo[at].made==about;if(!found && !made_step(edit::undo[at],k.id))break;}
    if(!found) {session::say(L"만드는 동안 다른 것도 고쳐서 한 번에 취소할 수 없습니다. 「되돌리기」로 하나씩 돌리세요.");return;}
    make_close();while(edit::undo.size()>at)undo_last();
    session::say(L"만들기를 취소했습니다. 무장의 칸도 앞의 것으로 돌아갔습니다.");
}
static bool make_escape() {   // the lists on top first (people_escape shuts the picture page)
    if(!m.make.kind || m.look_pick)return false;
    if(m.trait_pick_field>=0 || m.tactic_pick_field>=0)m.trait_pick_field=m.tactic_pick_field=-1;
    else if(m.make.id && m.copy_pick)m.copy_pick=CopyNone;
    else if(m.give_full)m.give_full=0;
    else if(m.give)m.give=0;
    else make_close();
    return true;
}
// The top of a slot's list. Returns where the rest goes on.
static double make_rows(const sedit::World &w,bool tactic,unsigned now,double y) {
    using namespace gfx;
    const std::wstring thing=tactic?L"전법":L"개성";
    {const Why why(tactic?L"빈 전법 칸이 없습니다. 쓰지 않는 새 전법을 먼저 지우세요.":L"빈 개성 칸이 없습니다. 쓰지 않는 새 개성을 먼저 지우세요.");
        button(24,y,432,34,L"+ 새 "+thing+L" 만들어서 주기",HAct,tactic?ActMakeTactic:ActMakeTrait,thing_free(w,tactic),false,SPrimary);}
    y+=40;if(!now)return y;
    const unsigned held=thing_holders(w,tactic,now);const bool mine=held<=1 && (tactic?sedit::made_tactic(now):sedit::new_trait_number(now));
    text(24,y,132,30,L"「"+thing_name(w,tactic,now)+L"」",FSmall,tone::AccentHi);
    if(mine)button(160,y,296,30,L"고치기",HAct,ActMakeAll,true,false,SPlain,FSmall);
    else {   // the same thing belongs to others too: his own copy is the first choice
        const Why why(tactic?L"빈 전법 칸이 없습니다.":L"빈 개성 칸이 없습니다.");
        button(160,y,140,30,L"이 무장만 고치기",HAct,ActMakeOwn,thing_free(w,tactic),false,SPlain,FSmall);
        button(308,y,148,30,L"가진 "+std::to_wstring(std::max(1u,held))+L"명 모두 고치기",HAct,ActMakeAll,true,false,SPlain,FSmall);
    }
    return y+36;
}
static bool body_make(const sedit::World &w) {   // in the officer's panel, instead of his page
    using namespace gfx;
    if(!m.make.kind)return false;
    if(!make_stands(w)) {const bool gone=m.make.id!=0;make_close();if(gone)++rev;return false;}
    const bool tactic=make_tactic();const Make &k=m.make;
    uint8_t *p=sedit::person_num(w,k.who[0]);if(p)draw_face(p,24,66,52,tone::Gold);
    const std::wstring thing=tactic?L"전법":L"개성";
    fit_text(86,64,k.id?196:364,28,make_whom(w)+(k.made || !k.id?L"에게 줄 새 "+thing:L"의 "+thing),FBody,tone::Title,DT_LEFT);
    fit_text(86,92,k.id?196:364,26,!k.id?std::wstring(L"비슷한 것을 고르면 쉽습니다."):k.made?std::wstring(L"이미 넣었습니다. 고치면 바로 듣습니다."):L"가진 "+std::to_wstring(thing_holders(w,tactic,k.id))+L"명 모두 바뀝니다.",FTiny,tone::Muted,DT_LEFT);
    if(k.id) {
        button(366,68,90,46,L"완료",HAct,ActMakeDone,true,false,SPrimary);
        if(k.made)button(286,68,72,46,L"취소",HAct,ActMakeCancel,true,false,SPlain,FSmall);
    }
    fill(24,126,432,1,tone::GoldDim);
    oy=-58;bottom=BodyBottom;if(tactic)body_tactics(w);else body_traits(w);
    return true;
}
// 「목록」 of the pages of 개성 and 전법; while one is being made, only an open list has a way back here (「완료」 stands above).
static void back_button(bool list_open) {
    if(!m.make.kind) {button(24,194,72,34,L"목록",HAct,ActDefBack);return;}
    if(list_open)button(24,194,72,34,L"뒤로",HAct,m.look_pick?ActLookClose:make_tactic()?ActTacticPickClose:ActTraitPickClose);
    else gfx::text(24,194,72,34,L"이름",gfx::FSmall,tone::Muted);
}
// ---- 무장에게 주기
static bool give_page(const sedit::World &w,AboutKind kind,unsigned id) {
    using namespace gfx;
    if(!id || m.give!=about_of(kind,id))return false;
    const bool tactic=kind==AbTactic;const unsigned first=tactic?sedit::FieldTactic:sedit::FieldTrait,slots=tactic?sedit::TacticSlots:sedit::TraitSlots;const std::wstring thing=tactic?L"전법":L"개성",name=L"「"+thing_name(w,tactic,id)+L"」";
    if(m.give_full)if(uint8_t *p=sedit::person_num(w,m.give_full)) {
        const About about(AbPerson,m.give_full);
        button(24,194,72,34,L"뒤로",HAct,ActGiveClose);fit_text(108,194,348,34,name+L" 넣을 칸",FHead,tone::Title,DT_LEFT);
        draw_face(p,24,240,72,tone::Gold);
        para(108,240,348,72,L"「"+person_name_of(p)+L"」의 "+thing+L" 칸이 모두 찼습니다. 아래에서 빼고 넣을 "+thing+L"을 고르세요.",FBody,tone::Text);
        for(unsigned k=0;k<slots;++k) {const unsigned v=static_cast<unsigned>(table_value(p,first+k));button(24+(k%2)*219.0,330+(k/2)*42.0,213,36,v?slot_name(w,first+k,v):std::wstring(L"비어 있음"),HAct,ActGiveSlot0+k);}
        return true;
    }
    button(24,194,72,34,L"뒤로",HAct,ActGiveClose);fit_text(108,194,348,34,name+L" 누구에게 줄까요",FHead,tone::Title,DT_LEFT);
    std::vector<Row> rows;unsigned held=0;
    sedit::each_person(w,[&](unsigned n,uint8_t *p) {
        bool has=false;unsigned used=0;for(unsigned k=0;k<slots;++k) {const unsigned v=static_cast<unsigned>(table_value(p,first+k));used+=v!=0;has=has || v==id;}
        held+=has;if(m.give_held && !has)return;
        Row r=officer_row(p,n);r.order=n;r.stats=false;r.selected=has;r.dim=!sedit::person_field_allowed(w,n,first);
        const unsigned f=sedit::person_force_of(w,p),b=place_of(w,p);
        r.right=has?std::wstring(L"가짐"):used>=slots?std::wstring(L"칸이 모두 참"):(f?force_name(w,f):std::wstring(status_word(sedit::field<uint8_t>(p,sedit::off::PersonStatus))));
        r.key=r.text+L" "+(f?force_name(w,f):std::wstring())+L" "+(b?base_name(w,b):std::wstring())+L" #"+std::to_wstring(n);rows.push_back(r);
    });
    button(grid_x(3,0),236,grid_w(3),30,L"모든 무장",HAct,ActGiveAll,true,!m.give_held,SPlain,FSmall);button(grid_x(3,1),236,grid_w(3),30,L"가진 무장 "+std::to_wstring(held)+L"명",HAct,ActGiveHeld,true,m.give_held,SPlain,FSmall);
    search_box(LGivePick,24,274,432);filter_rows(LGivePick,rows);
    list_box(LGivePick,24,308,432,492,rows,m.give_held?L"아직 가진 무장이 없습니다.":L"맞는 무장이 없습니다.");
    para(24,806,432,42,L"무장을 누르면 바로 주고, 가진 무장을 누르면 거둡니다. 이름·세력·성으로 찾을 수 있습니다.",FTiny,tone::Muted);
    return true;
}
static void give_turn(unsigned about,unsigned n) {   // about: the thing the list was drawn for
    const bool tactic=about>>24==AbTactic;const unsigned id=target(about,tactic?AbTactic:AbTrait);const sedit::World w=game_world();uint8_t *p=sedit::person_num(w,n);if(!id || !p)return;
    const unsigned first=tactic?sedit::FieldTactic:sedit::FieldTrait,slots=tactic?sedit::TacticSlots:sedit::TraitSlots;
    if(!sedit::person_field_allowed(w,n,first)) {session::say(L"아직 나오지 않은 무장이거나 사망한 무장입니다. 먼저 무장의 「신분」에서 되살리세요.");return;}
    const std::wstring who=L"「"+person_name_of(p)+L"」",what=L"「"+thing_name(w,tactic,id)+L"」";
    std::vector<sedit::Op> out;for(unsigned k=0;k<slots;++k)if(static_cast<unsigned>(table_value(p,first+k))==id)out.push_back(sedit::Op{sedit::OpKind::PersonFieldSet,n,first+k,0});
    if(!out.empty()) {if(live_people_fields(out))session::say(who+L"에게서 "+what+L"을(를) 거두었습니다.");return;}
    unsigned full=0;if(give_to(w,tactic,id,{n},0,0,full))session::say(who+L"에게 "+what+L"을(를) 주었습니다.");
    else if(full) {m.give_full=n;session::say(who+L"의 칸이 모두 찼습니다. 바꿀 칸을 고르세요.");}
}
static bool make_act(unsigned code,unsigned about) {
    if(code>=ActGiveSlot0 && code<=ActGiveSlotLast) {
        const unsigned n=target(about,AbPerson),id=m.give&0xFFFFFFu;const bool tactic=m.give>>24==AbTactic;const sedit::World w=game_world();uint8_t *p=n?sedit::person_num(w,n):nullptr;if(!p || !id || n!=m.give_full)return true;
        const unsigned field=(tactic?sedit::FieldTactic:sedit::FieldTrait)+code-ActGiveSlot0;if(code-ActGiveSlot0>=(tactic?sedit::TacticSlots:sedit::TraitSlots))return true;
        if(live_people_fields({sedit::Op{sedit::OpKind::PersonFieldSet,n,field,id}}))session::say(L"「"+person_name_of(p)+L"」에게 「"+thing_name(w,tactic,id)+L"」을(를) 주었습니다.");
        m.give_full=0;return true;
    }
    switch(code) {
    case ActMakeTrait:case ActMakeTactic:make_start(MakeNew,code==ActMakeTactic,about);return true;
    case ActMakeOwn:case ActMakeAll:make_start(code==ActMakeOwn?MakeOwn:MakeAll,(ui_mode()==ModeTable && m.t_field?m.t_field:m.picker)>=sedit::FieldTactic,about);return true;
    case ActMakeDone: {const sedit::World w=game_world();const std::wstring what=m.make.id?L"「"+thing_name(w,make_tactic(),m.make.id)+L"」을(를) 정했습니다. 저장하면 시나리오에 들어갑니다.":std::wstring();make_close();if(!what.empty())session::say(what);return true;}
    case ActMakeCancel:make_cancel();return true;
    case ActGive:if(about>>24==AbTrait || about>>24==AbTactic) {m.give=about;m.give_full=0;m.give_held=false;scroll[LGivePick]=0;search[LGivePick].clear();}return true;
    case ActGiveClose:if(m.give_full)m.give_full=0;else m.give=0;return true;
    case ActGiveAll:case ActGiveHeld:m.give_held=code==ActGiveHeld;scroll[LGivePick]=0;return true;
    default:return false;
    }
}
