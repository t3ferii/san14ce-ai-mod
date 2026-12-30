// Scenario editor, te1223: the pages for traits, tactics and officers a player can make of his own (user 2026-12-23 「개성 편집이 삼국지14초보도 다양하게 수정할 수
// 있을만큼 직관적이면서 자유도도 떨어뜨리면안돼」, 「이름부터 뭐 다 시나리오 신무장 추가도 해야하고」). Included by scenario_editor_screen.inl after the presets.
//  - 「쉽게」 (the first look): 언제 · 누구에게 · 무엇을 · 얼마나, the sentence the game will follow, name, colour, description. 「자세히」 = the whole old page.
//  - a new trait / tactic / officer starts as a copy of one of the game's own (or empty), on the next free number. One 되돌리기 takes it back.
//  - what a page writes goes through live_keyed / live_person_field / live_structure_ops like every other page.
static std::wstring numbered(const std::wstring &n,unsigned id) {return n.empty()?L"#"+std::to_wstring(id):n;}
// ---- texts of the scenario: what the page shows and what a box starts with
static const sedit::Op *own_text(unsigned kind,unsigned a) {return edit::current.find_keyed(sedit::OpKind::Text,a,kind);}
static std::wstring shown_text(unsigned kind,unsigned a) {
    const sedit::World w=game_world();
    if(kind==sedit::TextTacticName)return sedit::tactic_name(w,a);
    if(sedit::officer_name_text(kind))return sedit::person_text(sedit::person_num(w,a),kind);
    if(kind==sedit::TextKingdomDesc)return sedit::kingdom_desc(w,a);
    if(kind==sedit::TextKingdomName)return sedit::kingdom_name(w,a);   // map1224-20, 22
    if(kind==sedit::TextPolicyName)return sedit::policy_title(w,a);
    if(kind==sedit::TextPolicyDesc)return sedit::policy_desc(w,a);
    if(kind==sedit::TextStateName)return sedit::state_name(w,a);   // map1224-30
    if(kind==sedit::TextScenicName)return sedit::scenic_name(w,a);   // map1224-85
    if(kind==sedit::TextGeoName)return sedit::geo_name(w,a);
    if(sedit::ship_text(kind))return ship_words(w,a,kind);   // ships1226
    if(kind==sedit::TextNavyDesc)return navy_text(w,a);
    if(kind==sedit::TextTraitDesc) {   // the world holds what the game will show
        std::wstring s;uint8_t *t=sedit::trait_at(w,a);
        for(unsigned i=0;t && i<sedit::off::TraitDescChars;++i) {const wchar_t c=static_cast<wchar_t>(sedit::field<uint16_t>(t,sedit::off::TraitDesc+i*2));if(!c)break;s+=c;}
        return s;
    }
    if(const sedit::Op *o=own_text(kind,a))if(!sedit::text_of(o->c).empty())return sedit::text_of(o->c);
    if(kind==sedit::TextBio && image && GA(GA_30E0B0))if(const wchar_t *s=fn<const wchar_t *(__fastcall *)(unsigned)>(GA_30E0B0)(a))return std::wstring(s,wcsnlen(s,1200));
    return {};
}
static bool written_by_hand(unsigned kind,unsigned a) {const sedit::Op *o=own_text(kind,a);return o && !sedit::text_of(o->c).empty();}
static AboutKind text_about_kind(unsigned kind) {return sedit::ship_text(kind)?AbFormation:kind==sedit::TextNavyDesc?AbForce:kind==sedit::TextStateName?AbProvince:kind==sedit::TextScenicName?AbScenic:kind==sedit::TextGeoName?AbGeo:kind==sedit::TextTraitDesc?AbTrait:kind==sedit::TextTacticName || kind==sedit::TextTacticDesc?AbTactic:kind==sedit::TextKingdomName || kind==sedit::TextKingdomDesc?AbKingdom:kind==sedit::TextPolicyName || kind==sedit::TextPolicyDesc?AbPolicy:AbPerson;}
static bool text_starts(unsigned kind,unsigned about) {return kind && kind<sedit::TextKinds && target(about,text_about_kind(kind));}
static void plain_desc(const sedit::World &w,unsigned id) {   // no text of the player's own: the sentence of the edits, or the original text when nothing was edited
    bool made=false;for(const sedit::Op &o:edit::current.ops)made=made || (o.kind==sedit::OpKind::TraitDef && o.a==id && o.b!=sedit::TraitFieldColor && o.b!=sedit::TraitFieldFlags) || ((o.kind==sedit::OpKind::TraitShip || o.kind==sedit::OpKind::TraitForm) && o.a==id && id>=256 && o.c);
    if(made) {fixdefs::write_desc(w,id);return;}
    if(uint8_t *t=sedit::trait_at(w,id))if(uint8_t *was=origin::part(origin::traits,id))memcpy(t+sedit::off::TraitDesc,was+sedit::off::TraitDesc,(sedit::off::TraitDescChars+1)*2);
}
static void text_done(unsigned kind,unsigned a,const std::wstring &t) {   // the box was closed with Enter or by a press elsewhere
    const sedit::World w=game_world();const std::wstring now=shown_text(kind,a);if(t==now)return;
    const std::wstring cut=t.substr(0,sedit::text_limit(kind));
    std::vector<Piece> pieces;
    if(kind==sedit::TextTraitDesc) {if(uint8_t *o=sedit::trait_at(w,a))pieces.push_back(Piece{o+sedit::off::TraitName,0xB0});}
    else if(kind==sedit::TextTacticName) {if(uint8_t *o=sedit::tactic_at(w,a))pieces.push_back(Piece{o+sedit::off::TacticName,sedit::off::TacticKind-sedit::off::TacticName});}
    else if(sedit::officer_name_text(kind)) {if(uint8_t *o=sedit::person_num(w,a))pieces.push_back(Piece{o+0x10,0x5A-0x10});}
    else if(kind==sedit::TextKingdomName || kind==sedit::TextKingdomDesc) {if(uint8_t *k=sedit::kingdom_at(w,a)) {pieces.push_back(Piece{k+sedit::KingdomName,sedit::KingdomNameBytes});pieces.push_back(Piece{fixdefs::kingdom_ours[a],sedit::KingdomNameBytes});}}
    else if(kind==sedit::TextPolicyName || kind==sedit::TextPolicyDesc) {if(uint8_t *k=sedit::policy_at(w,a))pieces.push_back(Piece{k+sedit::PolicyName,sedit::PolicyEnd-sedit::PolicyName});}
    else if(kind==sedit::TextStateName) {if(uint8_t *s=sedit::state_at(w,a))pieces.push_back(Piece{s+sedit::StateName,sedit::StateNameEnd-sedit::StateName});}
    else if(kind==sedit::TextScenicName) {if(uint8_t *s=sedit::scenic_at(w,a))pieces.push_back(Piece{s+sedit::ScenicNameAt,sedit::ScenicCell-sedit::ScenicNameAt});}
    else if(sedit::ship_text(kind)) {   // ships1226; edui1228-14: the sentence of a trait that gives it says its name
        if(uint8_t *f=sedit::our_form(a)?nullptr:sedit::formation_at(w,a))pieces.push_back(Piece{f+sedit::ShipRowFrom,sedit::FormTextBytes});
        for(unsigned id=256;kind==sedit::TextShipName && id<=sedit::LastTrait;++id)if(sedit::trait_names_form(id,a))if(uint8_t *row=sedit::trait_at(w,id))pieces.push_back(Piece{row+sedit::off::TraitName,0xB0});
    }
    else if(kind==sedit::TextGeoName) {if(uint8_t *g=sedit::geo_at(w,a))pieces.push_back(Piece{g+sedit::GeoName,sedit::GeoDesc-sedit::GeoName});}
    if((kind==sedit::TextKingdomName || kind==sedit::TextPolicyName) && cut.empty()) {session::say(L"이름은 비울 수 없습니다.");return;}
    if(kind==sedit::TextTacticName && cut.empty()) {session::say(L"전법 이름은 비울 수 없습니다.");return;}
    if(kind==sedit::TextSurname && cut.empty()) {session::say(L"성은 비울 수 없습니다. 비우면 게임이 이름을 보이지 않습니다. 한 덩어리 이름은 성 칸에 쓰고 이름 칸을 비우세요.");return;}
    if(!live_keyed({sedit::Op{sedit::OpKind::Text,a,kind,sedit::intern_text(cut)}},pieces)) {session::say(L"글을 바꿀 수 없습니다.");return;}
    if(kind==sedit::TextTraitDesc && cut.empty())plain_desc(w,a);
    if(kind==sedit::TextShipName)for(unsigned id=256;id<=sedit::LastTrait;++id)if(sedit::trait_names_form(id,a))plain_desc(w,id);
    if(kind==sedit::TextPolicyDesc && cut.empty())fixdefs::write_policy_desc(w,a);
    if(kind==sedit::TextKingdomName)refresh_colors();
    if(sedit::officer_name_text(kind))++people_epoch;
    session::say(cut.empty() && !sedit::officer_name_text(kind)?kind==sedit::TextTraitDesc || kind==sedit::TextPolicyDesc || kind==sedit::TextNavyDesc?L"설명을 저절로 쓰는 문장으로 돌렸습니다.":L"글을 지웠습니다. 원래대로 보입니다.":L"글을 바꿨습니다. 이 시나리오와 그 세이브에만 보입니다.");
}
// The heading of a text box: what it is, how much is written, and the button that takes the player's own text away.
static void text_head(double y,const std::wstring &t,unsigned kind,unsigned a,const wchar_t *undo_word) {
    const bool editing=editing_field(TfText,kind);
    text(24,y,300,22,t,gfx::FSmall,tone::Muted);
    if(editing)text(330,y,126,22,std::to_wstring(m.text.size())+L" / "+std::to_wstring(sedit::text_limit(kind))+L"자",gfx::FTiny,tone::Muted,DT_RIGHT);
    else if(undo_word && written_by_hand(kind,a))button(336,y-2,120,24,undo_word,HAct,ActTextOff+kind,true,false,SPlain,gfx::FTiny);
}
static void long_box(double y,double h,unsigned kind,const std::wstring &value,const std::wstring &hint,double x,double wide) {
    using namespace gfx;
    const unsigned arg=(static_cast<unsigned>(TfText)<<8)|kind;const bool editing=editing_field(TfText,kind);
    fill(x,y,wide,h,tone::Field);frame(x,y,wide,h,editing?tone::Accent:hovering(HName,arg)?tone::Gold:tone::GoldDim);
    std::wstring t=value;
    if(editing) {const size_t c=std::min(m.caret,m.text.size());t=m.text.substr(0,c)+comp_now+L"│"+m.text.substr(c);}
    const double room=h-8;
    if(t.empty())para(x+10,y+4,wide-20,room,hint,FTiny,tone::Off);
    else {
        const unsigned face=para_height(wide-20,t,FSmall)<=room?FSmall:FTiny;
        size_t from=0;
        if(para_height(wide-20,t,face)>room) {   // while typing the end stays in sight, else the beginning
            if(editing) {while(from+20<t.size() && para_height(wide-20,L"…"+t.substr(from),face)>room)from+=10;t=L"…"+t.substr(from);}
            else {while(t.size()>20 && para_height(wide-20,t+L"…",face)>room)t.resize(t.size()-6);t+=L"…";}
        }
        para(x+10,y+4,wide-20,room,t,face,tone::Text);
    }
    if(!session::blocked)hot(x,y,wide,h,HName,arg);
}
// A box that says what is chosen and opens the list of the rest.
static void pick_box(double x,double y,double w,const std::wstring &t,unsigned id,unsigned arg,bool wrong) {
    using namespace gfx;
    const bool hv=hovering(id,arg);
    if(hv) {fill(x,y,w,30,tone::PlateHot);frame(x,y,w,30,tone::White,2);}else plate(x,y,w,30,tone::Plate,tone::Plate2,tone::PlateEdge);
    if(wrong)frame(x,y,w,30,tone::Danger,2);
    text(x+10,y,w-36,30,t,FBody,tone::Ink);text(x+w-26,y,20,30,L"▼",FTiny,tone::Ink,DT_CENTER);
    hot(x,y,w,30,id,arg);
}
// ---- 개성
static int first_value(unsigned e) {   // a value that shows an effect when its kind was just chosen
    if(sedit::names::switch_effect(e))return 1;
    switch(sedit::names::trait_effect_unit(e)) {
    case sedit::names::UnitStep5:return 2;case sedit::names::UnitPercent:case sedit::names::UnitShorter:case sedit::names::UnitLess:return 20;
    case sedit::names::UnitMorale:return 5;case sedit::names::UnitAmount:return 10;case sedit::names::UnitSoldiers:return 500;default:return 1;
    }
}
// The boxes a change leaves without sense are set right in the same step: an effect needs a 「언제」, a 「언제」 needs a second condition (일반 부대 as in the
// original traits), the first effect is never the empty one, and a new kind starts with a value of its own unit.
static std::vector<sedit::Op> trait_ops(const sedit::World &w,unsigned id,unsigned f,int32_t v) {
    uint8_t *t=sedit::trait_at(w,id);int32_t was[9],now[9];
    for(unsigned k=0;k<9;++k)was[k]=now[k]=sedit::read_trait_field(t,k);
    if(f<9)now[f]=v;
    if(f==5 || f==7) {
        const unsigned a=static_cast<unsigned>(was[f]),b=static_cast<unsigned>(v);
        if(b && (!a || !now[f+1] || sedit::names::trait_effect_unit(a)!=sedit::names::trait_effect_unit(b) || sedit::names::switch_effect(a)!=sedit::names::switch_effect(b)))now[f+1]=first_value(b);
        if(!b)now[f+1]=0;
    }
    if(f==0 && v==20 && !now[1])now[1]=3000;
    if(f==2 && v==20 && !now[3])now[3]=3000;
    if(f==0 && sedit::names::radius_from_value(id,static_cast<unsigned>(v)) && !now[1])now[1]=3;
    if(!now[5] && now[7]) {now[5]=now[7];now[6]=now[8];now[7]=now[8]=0;}
    if(now[5]) {
        if(!now[0])now[0]=now[2]==13?36:1;
        if(!now[2])now[2]=now[0]==13 || sedit::names::range_condition(static_cast<unsigned>(now[0]))?36:1;
    }
    std::vector<sedit::Op> ops;
    if(f>=9) {uint32_t c=0;memcpy(&c,&v,4);ops.push_back(sedit::Op{sedit::OpKind::TraitDef,id,f,c});return ops;}
    for(unsigned k=0;k<9;++k)if(now[k]!=was[k] || k==f) {uint32_t c=0;memcpy(&c,&now[k],4);ops.push_back(sedit::Op{sedit::OpKind::TraitDef,id,k,c});}
    return ops;
}
// edui1227-32: a trait of another colour has another place. Who had his traits in order has them in order again, in the same 되돌리기; whom the original or an older edit left mixed stays so.
static void color_trait(unsigned id,int32_t c) {
    const sedit::World w=game_world();std::vector<unsigned> who;uint8_t *t=sedit::trait_at(w,id);if(!t || sedit::read_trait_field(t,sedit::TraitFieldColor)==c)return;
    sedit::each_person(w,[&](unsigned n,uint8_t *p) {const sedit::TraitRow v=sedit::trait_row(p);if(std::find(v.begin(),v.end(),id)!=v.end() && sedit::person_field_allowed(w,n,sedit::FieldTrait) && sedit::traits_in_order(w,p))who.push_back(n);});
    set_trait_field(id,sedit::TraitFieldColor,c);if(sedit::read_trait_field(t,sedit::TraitFieldColor)!=c)return;
    std::vector<sedit::Op> ops;for(const unsigned n:who) {uint8_t *p=sedit::person_num(w,n);sedit::trait_row_ops(n,p,sedit::trait_order(w,sedit::trait_row(p)),ops);}
    if(!ops.empty() && live_people_fields(ops))edit::undo.back().joined=true;
}
static unsigned order_traits(const std::vector<unsigned> &who) {   // whose traits were mixed: the original's own officers, and what was given before they were put in order
    const sedit::World w=game_world();std::vector<sedit::Op> ops;
    for(const unsigned n:who)if(uint8_t *p=sedit::person_num(w,n))if(sedit::person_field_allowed(w,n,sedit::FieldTrait))sedit::trait_row_ops(n,p,sedit::trait_order(w,sedit::trait_row(p)),ops);
    return ops.empty()?0u:live_people_fields(ops);
}
static const wchar_t *color_word(unsigned c) {return c==3?L"황금":c==1?L"청":c==2?L"적":c==5?L"새 개성 색":L"없음";}
static uint32_t color_ink(unsigned c) {return c==3?rgb24(0xF0,0xC8,0x4C):c==1?rgb24(0x6F,0xA8,0xE8):c==2?rgb24(0xE8,0x70,0x60):tone::Muted;}
static void trait_head(const sedit::World &w,uint8_t *t) {   // both pages: 목록, name, 쉽게 / 자세히, colour
    using namespace gfx;
    back_button(false);
    text_box(104,194,170,34,TfTrait,0,sedit::trait_name(w,m.trait),L"이름 (5자)");
    text(278,194,66,34,L"#"+std::to_wstring(m.trait)+L" · "+std::to_wstring(sedit::trait_holders(w,m.trait).size())+L"명",FTiny,tone::Muted,DT_CENTER);
    button(346,194,46,34,L"쉽게",HAct,ActEasy,true,!m.full_page,SPlain,FSmall);button(396,194,60,34,L"자세히",HAct,ActFull,true,m.full_page,SPlain,FSmall);
    text(24,236,34,28,L"색",FSmall,tone::Muted);
    const unsigned now=static_cast<unsigned>(sedit::read_trait_field(t,sedit::TraitFieldColor));
    static const unsigned colors[4]={3,1,2,0};
    const bool can=people::traits_on || m.trait<256 || sedit::extra_number(m.trait);   // traits1227: ours are settled by the package
    const Why why(L"게임의 새 개성 정리 함수에 연결하지 못해 새 개성의 색은 바꿀 수 없습니다.");
    for(unsigned k=0;k<4;++k) {
        const double x=58+k*62.0;button(x,236,58,28,color_word(colors[k]),HAct,ActColor0+colors[k],can,now==colors[k] || (colors[k]==0 && now!=1 && now!=2 && now!=3),SPlain,FSmall);
        if(colors[k])fill(x+4,240,4,20,color_ink(colors[k]));
    }
    if(new_ui && !m.make.kind)button(310,236,146,28,L"표에서 고치기",HAct,ActTableTrait,true,false,SPlain,FSmall);   // baseid-79
}
static void trait_words_box(uint8_t *t) {
    using namespace gfx;
    const sedit::names::TraitView view=sedit::names::trait_view(t,m.trait);
    std::wstring sentence=sedit::names::trait_sentence(view),bad=sedit::names::trait_problems(view);
    if(view.e1 && (sedit::names::effect_value(view.v1)!=view.v1 || (view.e2 && sedit::names::effect_value(view.v2)!=view.v2)) && bad.empty())bad=L"게임은 효과 값을 -100~2000으로 자릅니다.";
    fill(24,272,432,108,tone::Field);frame(24,272,432,108,tone::GoldDim);
    const double low=bad.empty()?0:para_height(412,bad,FTiny)+2;
    const unsigned face=para_height(412,sentence,FSmall)<=98-low?FSmall:FTiny;
    if(para_height(412,sentence,face)>98-low)sentence=sedit::names::trait_brief(view);   // three clauses beside two long warnings
    para(34,277,412,98-low,sentence,face,tone::Text);
    if(!bad.empty())para(34,376-low,412,low,bad,FTiny,tone::Danger);
    const bool own=written_by_hand(sedit::TextTraitDesc,m.trait);
    text_head(386,own?L"게임 안 설명 (직접 쓴 글 · 효과와 다를 수 있음)":L"게임 안 설명 (저절로 · 눌러서 직접 쓰기)",sedit::TextTraitDesc,m.trait,L"저절로 쓰기");
    long_box(410,42,sedit::TextTraitDesc,shown_text(sedit::TextTraitDesc,m.trait),L"설명을 쓰려면 누르세요 (50자).");
}
static void trait_easy(const sedit::World &w,uint8_t *t) {
    using namespace gfx;
    (void)w;
    const sedit::names::TraitView view=sedit::names::trait_view(t,m.trait);
    const bool range=sedit::names::range_condition(view.c1);
    double y=464;
    const auto line=[&](const wchar_t *title,const std::wstring &word,unsigned f,bool cut) {
        text(24,y,80,30,title,FBody,tone::Accent);
        pick_box(108,y,cut?312.0:348.0,word,HPick,0x100+f,sedit::read_trait_field(t,f)!=0 && !sedit::names::kind_fits(view,f,static_cast<unsigned>(sedit::read_trait_field(t,f))));
        if(cut)button(424,y,32,30,L"×",HPick,0x180+f);
        y+=34;
    };
    const auto value=[&](const wchar_t *title,unsigned f,const std::wstring &word,long long lo,long long hi) {
        value_stepper(108,y,0,240,L"",word,0x100+f,sedit::read_trait_field(t,f),lo,hi);text(24,y,80,28,title,FBody,tone::Accent);y+=34;
    };
    line(L"언제",sedit::names::condition_label(view.c1,0,range),0,false);
    if(sedit::names::condition_uses_value(m.trait,view.c1,0)) {
        if(sedit::names::radius_from_value(m.trait,view.c1))value(L"  범위",1,std::to_wstring(std::max(1,static_cast<int>(sedit::names::trait_radius(m.trait,view.c1,view.cv1))))+L"칸",1,9);
        else value(L"  병사",1,sedit::names::condition_value_text(view.c1,view.cv1),0,99999);
    }
    const bool second=range || !(view.c2==0 || view.c2==1 || view.c2==36 || view.c2==11);
    if(second) {
        line(range?L"누구에게":L"그리고",sedit::names::condition_label(view.c2,1,range),2,!range);
        if(sedit::names::condition_uses_value(m.trait,view.c2,1))value(L"  병사",3,sedit::names::condition_value_text(view.c2,view.cv2),0,99999);
    }
    const auto effect=[&](unsigned f,unsigned e,int v,bool cut) {
        line(cut?L"그리고":L"무엇을",e?sedit::names::effect_label(e):std::wstring(L"효과를 고르세요"),f,cut);
        if(e && (!sedit::names::switch_effect(e) || v<1))value(L"얼마나",f+1,sedit::names::trait_value_text(e,v),-100,2000);
    };
    effect(5,view.e1,view.v1,false);
    if(view.e2)effect(7,view.e2,view.v2,true);
    if(!second)button(24,y+4,212,30,L"+ 조건 하나 더",HPick,0x102,true,false,SPlain,FSmall);
    if(!view.e2) {const Why why(L"먼저 「무엇을」에서 첫 효과를 고르세요.");button(second?24.0:244.0,y+4,212,30,L"+ 효과 하나 더",HPick,0x107,view.e1!=0,false,SPlain,FSmall);}
    y+=42;
    if(y<=740)para(24,y,432,774-y,L"칸을 누르면 목록에서 고릅니다. 지금 다른 칸과 함께 쓸 수 없는 것은 목록에 「조합 불가」로 보입니다. 값은 Shift를 누르면 10씩 바뀌고, 숫자를 눌러 직접 쓸 수 있습니다.",FTiny,tone::Muted);
    trait_ship_row(w,778);   // ships1226
    const bool mine=sedit::new_trait_number(m.trait);
    button(24,814,mine?138.0:212.0,34,L"무장에게 주기",HAct,ActGive,true,false,SPlain,FSmall);   // map1225-4
    button(mine?170.0:244.0,814,mine?138.0:212.0,34,mine?L"베껴 오기":L"다른 개성에서 베껴 오기",HAct,ActCopyOnto,true,false,SPlain,FSmall);
    if(mine)button(grid_x(3,2),814,grid_w(3),34,compose_now<m.drop_armed && m.drop_for==about_now?L"정말 지우기":L"이 개성 지우기",HAct,ActDropThing,true,false,SDanger,FSmall);
}
// ---- 출진 화면에 보일 개성 (edui1227 8-4; the hook: scenario_editor_rules_hooks.inl sortie). Under both pages of an open 개성: the three ways, what comes of it in words, and the names the
// window of a troop about to leave gives beside an officer who has it. Body coordinates, from the last buttons of the page down.
static bool wall_open() {return new_ui && m.trait && m.trait_pick_field<0 && m.copy_pick==CopyNone && !m.give;}
static uint8_t *sortie_person(const sedit::World &w,unsigned trait) {   // whose window: the officer who was open last, else the first who has it
    const auto has=[&](uint8_t *p) {if(!p)return false;const sedit::TraitRow v=sedit::trait_row(p);return std::find(v.begin(),v.end(),trait)!=v.end();};
    if(uint8_t *p=m.person>=0?sedit::person_num(w,static_cast<unsigned>(m.person)):nullptr)if(has(p))return p;
    const std::vector<unsigned> who=sedit::trait_holders(w,trait);return who.empty()?nullptr:sedit::person_num(w,who[0]);
}
static bool trait_there(uint8_t *t,unsigned id) {return t && (!sedit::settled_trait(id)?sedit::trait_on(t):sedit::field<uint8_t>(t,sedit::off::TraitEffect)!=0);}   // else no window names it (331780, bit 4)
static void sortie_wall(const sedit::World &w,uint8_t *t,double y) {
    using namespace gfx;const unsigned id=m.trait,mode=sedit::sortie_shows()[id];const bool seen=sortie::shown(w,id),off=!trait_there(t,id);const std::wstring word=sedit::trait_name(w,id),name=word.empty()?std::wstring(L"이 개성"):L"「"+word+L"」";
    fill(24,y,432,1,tone::GoldDim);y+=4;eye_mark(24,y+4,22,tone::AccentHi,true);text(54,y,402,28,L"출진 화면에 보이기",FBody,tone::Accent);y+=30;
    {const Why why(L"다른 모드가 출진 화면의 같은 자리를 쓰고 있어 바꿀 수 없습니다.");for(unsigned k=0;k<sedit::SortieShows;++k)grid_button(3,k,y,sortie_word(k),ActSortie0+k,k==sedit::SortiePlain || sortie::works(),mode==k);}
    y+=36;
    const unsigned need=sedit::field<uint8_t>(t,sedit::off::TraitCond);
    std::wstring says=mode==sedit::SortieNever?name+L"의 이름만 출진 화면에서 숨깁니다. 효과는 그대로 납니다.":mode==sedit::SortieAlways?name+L"의 이름이 출진 화면에 늘 나옵니다.":
        seen?L"원작대로 두면 "+name+L"은(는) 출진 화면에 보입니다.":L"원작대로 두면 "+name+L"은(는) 출진 화면에 보이지 않습니다. 효과는 그대로 납니다.";
    if(off && sedit::settled_trait(id))says=L"아직 효과가 없어 어느 화면에도 나오지 않습니다. 먼저 「무엇을」에서 효과를 고르세요.";
    else if(off)says=L"게임이 꺼 둔 개성이라 어느 화면에도 나오지 않습니다. 「자세히」의 「발동 방식」에서 「켜짐」을 먼저 누르세요.";
    else if(seen && need==12)says+=L" 병기 진형으로 나갈 때만 나옵니다(원작 규칙).";else if(seen && need==37)says+=L" 병기 진형으로 나가면 빠집니다(원작 규칙).";
    para(24,y,432,40,says,FSmall,off?tone::Danger:tone::Text);y+=44;
    if(bottom-y<102)return;   // the page of a 개성 being made for an officer has no room for the window
    uint8_t *p=sortie_person(w,id);fill(24,y,432,96,tone::Field);frame(24,y,432,96,tone::GoldDim);
    if(p)draw_face(p,30,y+6,84,tone::GoldDim);else {fill(30,y+6,84,84,tone::Row);text(30,y+6,84,84,L"?",FTitle,tone::Muted,DT_CENTER);}
    fit_text(122,y+3,328,20,p?L"「"+person_name_of(p)+L"」을(를) 출진시킬 때 나오는 「발동개성」":std::wstring(L"아직 가진 무장이 없습니다. 무장에게 주면 이렇게 나옵니다."),FTiny,tone::Muted,DT_LEFT);
    std::vector<unsigned> names;if(p) {for(const uint32_t v:sedit::trait_row(p))if(v)if(sortie::shown(w,v) && trait_there(sedit::trait_at(w,v),v))names.push_back(v);}
    else if(seen && !off)names.push_back(id);
    unsigned n=0;for(const unsigned v:names) {
        const double x=122+(n%3)*110.0,cy=y+24+(n/3)*23.0;uint8_t *o=sedit::trait_at(w,v);const bool mine=v==id;++n;
        fill(x,cy,106,21,tone::Trait);if(const uint32_t c=o?trait_ink(static_cast<unsigned>(sedit::read_trait_field(o,sedit::TraitFieldColor))):0u)fill(x,cy,5,21,c);frame(x,cy,106,21,mine?tone::White:tone::TraitEdge,mine?2:1);
        text(x+10,cy,92,21,sedit::trait_name(w,v),FSmall,tone::TraitInk);
    }
    if(names.empty())text(122,y+36,328,24,p?L"이름이 나오는 개성이 없습니다.":L"이름이 나오지 않습니다.",FSmall,tone::Muted);
}
static bool sortie_act(unsigned code,unsigned about) {
    if(code<ActSortie0 || code>ActSortieLast)return false;
    const sedit::World w=game_world();const unsigned t=target(about,AbTrait),k=code-ActSortie0;if(!t || sedit::sortie_shows()[t]==k)return true;
    if(!live_keyed({sedit::Op{sedit::OpKind::TraitShow,t,0,k}},{})) {session::say(L"출진 화면에 연결하지 못해 바꿀 수 없습니다. 다른 모드가 같은 자리를 쓰고 있을 수 있습니다.");return true;}
    ++rev;session::say(L"「"+sedit::trait_name(w,t)+(sortie::shown(w,t)?L"」의 이름이 이제 출진 화면에 나옵니다.":L"」의 이름이 이제 출진 화면에 나오지 않습니다. 효과는 그대로 납니다."));return true;
}
// ---- 전법
static const wchar_t *family_word(unsigned f) {static const wchar_t *const t[9]={L"없음",L"공격",L"원거리",L"방어",L"제압",L"계략",L"지원",L"병기",L"배"};return f<9?t[f]:L"?";}
static bool step_kind(unsigned kind) {return (kind>=5 && kind<=14) || kind==21 || kind==22;}
static std::wstring tactic_sentence(uint8_t *t) {
    std::wstring s;
    for(unsigned k=0;k<2;++k) {
        const unsigned kind=sedit::read_tactic_field(t,k);const wchar_t *n=sedit::names::tactic_kind(kind);if(!kind)continue;
        s+=(s.empty()?L"":L"\n")+sedit::names::tactic_range_text(kind,sedit::read_tactic_field(t,2+k))+L"에 "+(n?std::wstring(n):L"종류 "+std::to_wstring(kind))+L" · "+sedit::names::tactic_power_text(kind,1,sedit::read_tactic_field(t,sedit::tactic_power_field(1,k)));
        if(step_kind(kind))s+=L" · "+sedit::names::tactic_power_text(kind,0,sedit::read_tactic_field(t,sedit::tactic_power_field(0,k)));
    }
    if(s.empty())s=L"아직 효과가 없습니다.";
    return s;
}
static std::vector<Piece> tactic_pieces(const sedit::World &w,unsigned id);
static uint32_t all_forms(const sedit::World &w) {   // every formation some tactic of the game can be used in
    uint32_t all=0;for(unsigned id=1;id<=sedit::MaxTactic;++id)if(!sedit::spare_tactic(id))if(uint8_t *t=sedit::tactic_at(w,id))all|=sedit::read_tactic_field(t,sedit::TacticFieldMask);
    return all&((1u<<22)-2);
}
static bool empty_tactic(uint8_t *t) {return !sedit::read_tactic_field(t,0) && !sedit::read_tactic_field(t,1);}   // the unused numbers of the game (「전200」)
static std::wstring tactic_problem(uint8_t *t) {   // why nobody would see it work (user 2026-12-23 「시험전법 선택이 안되네 뭘까 조건이 안맞나」)
    if(!sedit::read_tactic_field(t,sedit::TacticFieldMask))return L"쓸 수 있는 진형이 없어 출진할 때 고를 수 없습니다.";
    if(empty_tactic(t))return L"효과를 고르세요. 지금은 아무 일도 하지 않습니다.";
    if(!sedit::read_tactic_field(t,sedit::TacticFieldFamily))return L"계통이 없습니다. 「자세히」에서 고르세요.";
    for(unsigned k=0;k<2;++k) {
        const unsigned kind=sedit::read_tactic_field(t,k);if(!kind || kind==19 || kind>=sedit::names::TacticKinds)continue;
        if(!sedit::read_tactic_field(t,sedit::tactic_power_field(1,k)))return std::wstring(L"「")+sedit::names::tactic_kind(kind)+L"」의 값이 0입니다. 값을 올리세요.";
        if(step_kind(kind) && !sedit::read_tactic_field(t,sedit::tactic_power_field(0,k)))return std::wstring(L"「")+sedit::names::tactic_kind(kind)+L"」의 세기가 0단계입니다. 세기를 올리세요.";
    }
    return {};
}
// A kind starts with the range and the values the game's own first tactic of that kind has; one 되돌리기 takes it all back.
static void pick_tactic_kind(unsigned id,unsigned slot,unsigned kind) {
    const sedit::World w=game_world();uint8_t *t=sedit::tactic_at(w,id);if(!t || slot>1 || sedit::read_tactic_field(t,slot)==kind)return;
    std::vector<sedit::Op> ops{sedit::Op{sedit::OpKind::TacticDef,id,slot,kind}};
    unsigned from=0,at=0;
    for(unsigned n=1;kind && n<=sedit::MaxTactic && !from;++n)if(!sedit::spare_tactic(n))if(uint8_t *o=sedit::tactic_at(w,n))for(unsigned k=0;k<2 && !from;++k)if(sedit::read_tactic_field(o,k)==kind && (kind==19 || (sedit::read_tactic_field(o,sedit::tactic_power_field(1,k)) && (!step_kind(kind) || sedit::read_tactic_field(o,sedit::tactic_power_field(0,k)))))) {from=n;at=k;}
    for(unsigned f=2;f<=6;f+=2)ops.push_back(sedit::Op{sedit::OpKind::TacticDef,id,f+slot,from?sedit::read_tactic(w,from,f+at):0u});
    if(!live_keyed(ops,tactic_pieces(w,id)))session::say(L"원작 확인 함수가 이 값을 받아들이지 않아 쓰지 않았습니다.");
}
static void tactic_head(const sedit::World &w) {
    using namespace gfx;
    back_button(false);
    text_box(104,194,170,34,TfText,sedit::TextTacticName,sedit::tactic_name(w,m.tactic),L"이름 (4자)");
    fit_text(278,194,66,34,sedit::our_tactic(m.tactic)?std::wstring(L"새 전법"):L"#"+std::to_wstring(m.tactic),FTiny,tone::Muted,DT_CENTER);
    button(346,194,46,34,L"쉽게",HAct,ActEasy,true,!m.full_page,SPlain,FSmall);button(396,194,60,34,L"자세히",HAct,ActFull,true,m.full_page,SPlain,FSmall);
}
static unsigned tactic_holders(const sedit::World &w,unsigned id) {
    unsigned n=0;sedit::each_person(w,[&](unsigned,uint8_t *p) {for(unsigned k=0;k<sedit::TacticSlots;++k)if(const sedit::PersonField *f=sedit::person_field(sedit::FieldTactic+k))if(sedit::read_person_field(p,*f)==id) {++n;break;}});return n;
}
static unsigned cut_shown(unsigned id) {const tactic_art::Pick c=tactic_art::cut_of(id);return c?c.kind==tactic_art::KindCut?ArtCut+static_cast<unsigned>(c.number):static_cast<unsigned>(c.number):sedit::drawn_as(id)?ArtCut+sedit::drawn_as(id):0u;}   // the picture numbers of faces_read
static unsigned letter_shown(unsigned id) {const tactic_art::Pick l=tactic_art::letter_of(id,true);return l?l.kind==tactic_art::KindLetter?ArtLetter+static_cast<unsigned>(l.number):static_cast<unsigned>(l.number):sedit::drawn_as(id)?ArtLetter+sedit::drawn_as(id):0u;}
static void tactic_easy(const sedit::World &w,uint8_t *t) {
    using namespace gfx;
    const bool art=people::texts_on;const double wide_box=art?368.0:432.0;   // map1225-8: its picture, a press opens 「그림과 글씨」
    fill(24,236,wide_box,58,tone::Field);frame(24,236,wide_box,58,tone::GoldDim);
    if(art) {draw_picture(cut_shown(m.tactic),L"그",398,236,58,hovering(HAct,ActLookPick)?tone::Gold:tone::GoldDim);hot(398,236,58,58,HAct,ActLookPick);}
    const std::wstring bad=tactic_problem(t);const double low=bad.empty()?0:para_height(wide_box-20,bad,FTiny);
    const std::wstring says=tactic_sentence(t);para(34,239,wide_box-20,52-low,says,bad.empty() && para_height(wide_box-20,says,FSmall)<=52?FSmall:FTiny,tone::Text);if(!bad.empty())para(34,291-low,wide_box-20,low,bad,FTiny,tone::Danger);
    text_head(302,L"설명 (말풍선 맨 위에 보이는 글)",sedit::TextTacticDesc,m.tactic,L"글 지우기");
    long_box(326,80,sedit::TextTacticDesc,shown_text(sedit::TextTacticDesc,m.tactic),L"설명을 쓰려면 누르세요 (150자). 비우면 게임이 만드는 설명만 보입니다.");
    const bool ours=sedit::our_tactic(m.tactic);const double line=ours?31:34,block=ours?34:38;   // traits1227-9: one of ours has a row more
    double y=416;
    const auto effect=[&](unsigned k) {
        const unsigned kind=sedit::read_tactic_field(t,k);const wchar_t *n=sedit::names::tactic_kind(kind);
        text(24,y,80,30,k?L"그리고":L"무엇을",FBody,tone::Accent);
        pick_box(108,y,k?312.0:348.0,!kind?std::wstring(L"효과를 고르세요"):n?std::wstring(n):L"종류 "+std::to_wstring(kind),HPick,0x200+k);
        if(k)button(424,y,32,30,L"×",HPick,0x280+k);
        y+=line;if(!kind)return;
        const auto row=[&](const wchar_t *title,unsigned f,const std::wstring &word,long long hi) {text(24,y,80,28,title,FBody,tone::Accent);value_stepper(108,y,0,240,L"",word,0x200+f,sedit::read_tactic_field(t,f),0,hi);y+=line;};
        row(L"어디까지",2+k,sedit::names::tactic_range_text(kind,sedit::read_tactic_field(t,2+k)),20);
        row(step_kind(kind)?L"며칠":L"얼마나",sedit::tactic_power_field(1,k),sedit::names::tactic_power_text(kind,1,sedit::read_tactic_field(t,sedit::tactic_power_field(1,k))),255);
        if(step_kind(kind))row(L"세기",sedit::tactic_power_field(0,k),sedit::names::tactic_power_text(kind,0,sedit::read_tactic_field(t,sedit::tactic_power_field(0,k))),255);
    };
    effect(0);
    if(sedit::read_tactic_field(t,1))effect(1);
    else {button(24,y+2,432,30,L"+ 효과 하나 더",HPick,0x201,true,false,SPlain,FSmall);y+=block;}
    text(24,y,80,28,L"대기",FBody,tone::Accent);
    value_stepper(108,y,0,240,L"",sedit::names::days4(sedit::read_tactic_field(t,sedit::TacticFieldWait))+L"마다",0x200+sedit::TacticFieldWait,sedit::read_tactic_field(t,sedit::TacticFieldWait)/4,0,sedit::TacticWaitMax/4);y+=line;
    text(24,y,80,30,L"거점",FBody,tone::Accent);
    {const bool on=sedit::read_tactic_field(t,sedit::TacticFieldSiege)!=0;button(108,y,170,30,L"거점도 공격",HAct,ActSiegeTactic,true,on,SPlain,FSmall);button(286,y,170,30,L"부대만",HAct,ActFieldTactic,true,!on,SPlain,FSmall);}
    y+=block;
    text(24,y,80,30,L"진형",FBody,tone::Accent);
    {const uint32_t mask=sedit::read_tactic_field(t,sedit::TacticFieldMask),all=all_forms(w);unsigned n=0;for(unsigned k=1;k<=sedit::FormationLearnMax;++k)n+=(mask>>k)&1u;
     button(108,y,170,30,L"모든 진형",HAct,ActAllForms,true,all && (mask&all)==all,SPlain,FSmall);button(286,y,170,30,L"고르기 (지금 "+std::to_wstring(n)+L"종)",HAct,ActFull,true,false,SPlain,FSmall);}
    y+=block;
    if(ours) {text(24,y,80,30,L"바탕",FBody,tone::Accent);pick_box(108,y,348,L"「"+sedit::tactic_name(w,sedit::tactic_base(m.tactic))+L"」 (모드를 끄면 이 전법)",HPick,0x200+sedit::TacticFieldBase);y+=block;}
    const bool mine=sedit::made_tactic(m.tactic);
    if(y<784)para(24,y,432,808-y,L"계통은 「자세히」에서 고칩니다. 이 전법을 배운 무장은 "+std::to_wstring(tactic_holders(w,m.tactic))+L"명입니다.",FTiny,tone::Muted);
    const double wide=grid_w(mine?4:3),step=wide+GridGap;
    button(24,814,wide,34,L"무장에게 주기",HAct,ActGive,true,false,SPlain,FSmall);   // map1225-4
    button(24+step,814,wide,34,L"베껴 오기",HAct,ActCopyOnto,true,false,SPlain,FSmall);
    {const Why why(L"게임의 전법 화면 함수에 연결하지 못해 그림은 바꿀 수 없습니다.");button(24+step*2,814,wide,34,L"그림과 글씨",HAct,ActLookPick,people::texts_on,false,SPlain,FSmall);}
    if(mine)button(24+step*3,814,wide,34,compose_now<m.drop_armed && m.drop_for==about_now?L"정말 지우기":L"지우기",HAct,ActDropThing,true,false,SDanger,FSmall);
}
static void tactic_rest(const sedit::World &w,uint8_t *t) {   // 「자세히」 under the two effects
    using namespace gfx;
    const unsigned family=sedit::read_tactic_field(t,sedit::TacticFieldFamily),wait=sedit::read_tactic_field(t,sedit::TacticFieldWait),ability=sedit::read_tactic_field(t,sedit::TacticFieldAbility);
    text(24,556,40,28,L"계통",FSmall,tone::Muted);
    for(unsigned k=1;k<=8;++k)button(k<=2?64+(k-1)*46.0:168+(k-3)*48.6,556,k==1?42.0:k==2?54.0:45.0,28,family_word(k),HAct,ActFamily0+k,true,family==k,SPlain,FTiny);
    value_stepper(24,588,40,112,L"대기",sedit::names::days4(wait),0x200+sedit::TacticFieldWait,wait/4,0,sedit::TacticWaitMax/4);
    text(256,588,40,28,L"의존",FSmall,tone::Muted);
    button(300,588,76,28,L"무력",HAct,ActAbility1,true,ability==1,SPlain,FSmall);button(380,588,76,28,L"지력",HAct,ActAbility2,true,ability==2,SPlain,FSmall);
    const bool on=sedit::read_tactic_field(t,sedit::TacticFieldSiege)!=0;
    button(24,620,204,28,on?L"거점 공격: 가능":L"거점 공격: 불가",HAct,on?ActFieldTactic:ActSiegeTactic,true,on,SPlain,FSmall);
    const unsigned look=sedit::read_tactic(w,m.tactic,sedit::TacticFieldLook);
    {const Why why(L"게임의 전법 화면 함수에 연결하지 못해 그림은 바꿀 수 없습니다.");button(236,620,220,28,L"그림과 글씨"+(look?L": "+sedit::tactic_name(w,look):std::wstring()),HAct,ActLookPick,people::texts_on,false,SPlain,FSmall);}
    const uint32_t mask=sedit::read_tactic_field(t,sedit::TacticFieldMask);
    const bool ours=sedit::our_tactic(m.tactic);label(24,652,ours?208.0:432.0,ours?L"쓸 수 있는 진형 (켜고 끄기)":L"쓸 수 있는 진형 (눌러서 켜고 끕니다)");
    if(ours)button(236,650,220,24,L"바탕 전법: "+sedit::tactic_name(w,sedit::tactic_base(m.tactic)),HPick,0x200+sedit::TacticFieldBase,true,false,SPlain,FTiny);   // traits1227-9
    for(unsigned k=0;k<sedit::FormationLearnMax;++k){const std::wstring n=formation_label(k+1);button(24+(k%5)*87.0,676+(k/5)*32.0,84,28,n,HMask,k+1,true,(mask>>(k+1))&1u,SPlain,n.size()>4?FTiny:FBody);}
}
// ---- 베껴서 시작 (one list for the three kinds)
// traits1227-9: up to 1,222 tactics in a list. 「원작」 = what the game has, 「새 전법」 = what somebody made, on the empty numbers of the original or on ours.
static bool tactic_passes(unsigned id) {return !m.tactic_kind || (m.tactic_kind==2)==sedit::made_tactic(id);}
static double tactic_filter(double y) {
    using namespace gfx;
    static const wchar_t *const words[3]={L"모든 전법",L"원작 전법",L"새 전법"};
    for(unsigned k=0;k<3;++k)button(grid_x(3,k),y,grid_w(3),28,words[k],HAct,ActTacticsAll+k,true,m.tactic_kind==k,SPlain,FSmall);
    return y+32;
}
static bool copy_page(const sedit::World &w,AboutKind kind) {
    using namespace gfx;
    const unsigned c=m.copy_pick;
    const bool trait=c==CopyNewTrait || c==CopyOntoTrait,tactic=c==CopyNewTactic || c==CopyOntoTactic;
    if(!c || (kind==AbTrait)!=trait || (kind==AbTactic)!=tactic || (kind==AbPerson)!=(c==CopyNewPerson))return false;
    static const wchar_t *const titles[6]={L"",L"새 개성: 무엇에서 시작할까요",L"어느 개성을 베껴 올까요",L"새 전법: 무엇에서 시작할까요",L"어느 전법을 베껴 올까요",L"새 무장: 누구를 본떠 만들까요"};
    text(24,194,340,30,titles[c],FHead,tone::Title);button(376,194,80,30,L"닫기",HAct,ActCopyClose);
    std::vector<Row> rows;
    if(c==CopyNewTrait || c==CopyNewPerson) {Row r;r.text=L"빈 칸에서 시작";r.value=0;r.order=0;r.head=true;rows.push_back(r);}
    if(trait)for(unsigned id=1;id<=sedit::last_trait();++id) {
        const std::wstring n=sedit::trait_name(w,id);if(n.empty() || (c==CopyOntoTrait && id==m.trait))continue;
        uint8_t *t=sedit::trait_at(w,id);const sedit::names::TraitView v=sedit::names::trait_view(t,id);
        Row r;r.text=n;r.number=id;r.value=static_cast<int>(id);r.order=id;r.right=v.e1?sedit::names::effect_label(v.e1):std::wstring(L"번호로 작동");r.dim=!v.e1;r.key=n+L" "+r.right;rows.push_back(r);
    }
    if(tactic)for(unsigned id=1;id<=sedit::last_tactic();id=sedit::next_tactic(id)) {
        const std::wstring n=sedit::tactic_name(w,id);uint8_t *t=sedit::tactic_at(w,id);if(n.empty() || !t || empty_tactic(t) || (c==CopyOntoTactic && id==m.tactic) || !tactic_passes(id))continue;
        const wchar_t *k=sedit::names::tactic_kind(sedit::read_tactic_field(t,0));
        Row r;r.text=n;r.number=id;r.value=static_cast<int>(id);r.order=id;r.right=std::wstring(family_word(sedit::read_tactic_field(t,sedit::TacticFieldFamily)))+L" · "+(k?k:L"?");r.key=n+L" "+r.right;rows.push_back(r);
    }
    if(c==CopyNewPerson)sedit::each_person(w,[&](unsigned n,uint8_t *p) {Row r=officer_row(p,n);r.order=1+n;rows.push_back(r);});
    search_box(LCopyPick,24,232,432);filter_rows(LCopyPick,rows);
    para(24,268,432,38,trait?L"조건·효과·색을 그대로 가져옵니다. 이름과 나머지는 다음 화면에서 고칩니다.":tactic?L"효과·범위·진형·그림을 그대로 가져옵니다. 이름과 나머지는 다음 화면에서 고칩니다.":
        L"능력·개성·전법·진형·목소리·얼굴을 가져옵니다. 이름과 나머지는 다음 화면에서 고칩니다. 가족·관계는 가져오지 않습니다.",FTiny,tone::Muted);
    double top=308;
    if(c==CopyNewTactic) {   // traits1227-9: a base keeps the number of its 전법 in a byte, so only one of the original's empty numbers can go there
        const unsigned plain=sedit::free_plain_tactics(w);if(!plain)m.tactic_base_too=false;
        const Why why(L"거점도 쓸 수 있는 칸이 남지 않았습니다. 무장에게 주는 전법은 만들 수 있습니다.");
        if(sedit::tactic_room.last) {button(24,top,432,30,(m.tactic_base_too?L"✓ 거점에서도 쓰기 (남은 칸 ":L"거점에서도 쓰기 (남은 칸 ")+std::to_wstring(plain)+L"곳)",HAct,ActTacticBaseToo,plain!=0,m.tactic_base_too,SPlain,FSmall);top+=34;}
    }
    if(tactic)top=tactic_filter(top);
    list_box(LCopyPick,24,top,432,852-top,rows,L"맞는 것이 없습니다.");
    return true;
}
static void copy_open(unsigned what) {m.copy_pick=what;m.tactic_base_too=false;m.look_pick=m.face_pick=false;m.voice_pick=0;m.trait_pick_field=m.tactic_pick_field=-1;scroll[LCopyPick]=0;search[LCopyPick].clear();}
static unsigned trait_from(unsigned from,bool made_new) {   // 0 = refused
    const sedit::World w=game_world();const unsigned id=made_new?sedit::free_new_trait(w,from):m.trait;uint8_t *t=sedit::trait_at(w,id),*o=from?sedit::trait_at(w,from):nullptr;
    if(!t || !id) {session::say(L"빈 개성 칸이 없습니다.");return 0;}
    std::vector<sedit::Op> ops;std::vector<Piece> held;
    // traits1227: one of ours keeps the number it was made after; the game's code looks at that number for what is not in the condition and the effects (「일심」, 「신산」)
    const bool ours=sedit::extra_number(id),original=from && from<sedit::FirstNewTrait;const unsigned base=ours?sedit::trait_base(from):0u;const bool settled=ours?!base:id>=sedit::FirstNewTrait;
    if(ours)ops.push_back(sedit::Op{sedit::OpKind::TraitDef,id,sedit::TraitFieldBase,base});
    if(ours && !made_new && base!=sedit::trait_base(id))for(const unsigned n:sedit::trait_holders(w,id))if(uint8_t *p=sedit::person_num(w,n)) {
        held.push_back(Piece{p+sedit::off::PersonTraits,sedit::TraitSlots*2});held.push_back(Piece{reinterpret_cast<uint8_t *>(sedit::extra_cells(n)),sedit::ExtraCellBytes});
    }
    if(made_new) {const std::wstring name=(from?L"새"+sedit::trait_name(w,from):std::wstring(L"새 개성")).substr(0,sedit::off::TraitNameChars);for(const sedit::Op &n:sedit::trait_name_ops(id,name))ops.push_back(n);}
    for(unsigned f=0;f<sedit::TraitFieldBase;++f) {
        if((f==sedit::TraitFieldSelf || f==sedit::TraitFieldFlags) && settled)continue;   // the game sets it for these numbers
        if(f==sedit::TraitFieldFlags && !o)continue;
        int32_t v=o?sedit::read_trait_field(o,f):f==0 || f==2 || f==sedit::TraitFieldColor?1:0;
        if(f==sedit::TraitFieldColor && ((!people::traits_on && id>=256 && !ours) || v>3))v=people::traits_on || ours?1:-1;
        if(f==sedit::TraitFieldColor && v<0)continue;
        if(!o && f==sedit::TraitFieldSelf)v=-1;
        if(ours && f==sedit::TraitFieldFlags)v=(v&31)|16;
        if(f==1 && original && id>=sedit::FirstNewTrait) {const int when=sedit::read_trait_field(o,0);if(when==9 || when==10)v=3;}   // 22DDF0: the range of the original's own traits is 3, that of the numbers from 256 on is this value
        uint32_t c=0;memcpy(&c,&v,4);ops.push_back(sedit::Op{sedit::OpKind::TraitDef,id,f,c});
    }
    std::vector<Piece> pieces{Piece{t+sedit::off::TraitName,0xB0}};pieces.insert(pieces.end(),held.begin(),held.end());if(uint8_t *c=traitflags::codes(t))pieces.push_back(Piece{c,4});
    if(!live_keyed(ops,pieces)) {session::say(L"개성을 만들 수 없습니다.");return 0;}
    fixdefs::write_desc(w,id);m.trait=id;m.full_page=false;thing_counts_key=0;
    session::say(made_new?L"새 개성 #"+std::to_wstring(id)+L"을 만들었습니다. 이름과 효과를 정하고 아래 「무장에게 주기」를 누르세요.":L"「"+sedit::trait_name(w,from)+L"」의 조건과 효과를 가져왔습니다.");
    return id;
}
static std::vector<Piece> tactic_pieces(const sedit::World &w,unsigned id) {
    std::vector<Piece> p;uint8_t *t=sedit::tactic_at(w,id);if(!t)return p;
    p.push_back(Piece{t+sedit::off::TacticName,sedit::off::TacticCodes-sedit::off::TacticName});if(uint8_t *c=tactics::codes(t))p.push_back(Piece{c,0x28});p.push_back(Piece{sedit::tactic_looks()+id,1});p.push_back(Piece{reinterpret_cast<uint8_t *>(sedit::tactic_arts()+id),sizeof(sedit::TacticArt)});return p;
}
static unsigned tactic_from(unsigned from,bool made_new) {
    const sedit::World w=game_world();const bool plain=made_new && m.tactic_base_too;const unsigned id=!made_new?m.tactic:plain?sedit::free_plain_tactic(w):sedit::free_tactic(w,sedit::shaped_tactic(from));uint8_t *o=sedit::tactic_at(w,from);
    if(!id || !o) {session::say(plain?L"거점도 쓸 수 있는 칸이 남지 않았습니다. 「거점에서도 쓰기」를 끄고 만드세요.":L"빈 전법 칸이 없습니다.");return 0;}
    std::vector<sedit::Op> ops;const bool mine=sedit::made_tactic(id);const unsigned like=sedit::our_tactic(from)?sedit::base_for_copy(from):from;   // like: the tactic whose picture it shows as it is
    if(made_new)m.tactic_base_too=false;
    if(sedit::our_tactic(id))ops.push_back(sedit::Op{sedit::OpKind::TacticDef,id,sedit::TacticFieldBase,sedit::base_for_copy(from)});   // traits1227-9: first, its record starts as that one's
    if(made_new)ops.push_back(sedit::Op{sedit::OpKind::Text,id,sedit::TextTacticName,sedit::intern_text((L"새"+sedit::tactic_name(w,from)).substr(0,sedit::off::TacticNameChars))});
    for(unsigned f=0;f<sedit::TacticFieldBase;++f) {
        uint32_t v=sedit::read_tactic(w,from,f);
        if(f==sedit::TacticFieldUsable)v=1;
        else if(f==sedit::TacticFieldAbility)v=v==2?2:1;
        else if(f==sedit::TacticFieldWait)v=std::min<uint32_t>(v,sedit::TacticWaitMax);
        else if(f==sedit::TacticFieldMask) {v&=(1u<<22)-2;if(!v)v=all_forms(w);}
        else if(f==sedit::TacticFieldFamily && !v)v=1;
        else if(f==sedit::TacticFieldLook) {if(!mine)continue;if(!v)v=like;}
        else if(f==sedit::TacticFieldCut) {if(!mine)continue;if(!v && !sedit::read_tactic(w,from,sedit::TacticFieldCutFace) && sedit::drawn_tactic(like))v=like;}   // map1224-62
        else if(f==sedit::TacticFieldCutFace) {if(!mine)continue;}
        else if(f==sedit::TacticFieldLetter) {if(!mine)continue;v=sedit::LetterName;}   // another name: another writing
        ops.push_back(sedit::Op{sedit::OpKind::TacticDef,id,f,v});
    }
    if(!live_keyed(ops,tactic_pieces(w,id))) {session::say(L"원작 확인 함수가 이 전법을 받아들이지 않아 쓰지 않았습니다.");return 0;}
    m.tactic=id;m.full_page=false;
    session::say(made_new?L"새 전법을 만들었습니다. 이름과 효과를 정하고 아래 「무장에게 주기」를 누르세요.":L"「"+sedit::tactic_name(w,from)+L"」의 효과를 가져왔습니다.");
    return id;
}
static unsigned person_from(unsigned from,unsigned city=0,unsigned force=0,const std::wstring *name=nullptr) {   // his number, 0 = refused; one 되돌리기 with the name and the force
    const sedit::World w=game_world();const unsigned id=sedit::free_new_person(w);uint8_t *o=from?sedit::person_num(w,from):nullptr;
    if(!id) {session::say(L"새 무장은 150명까지입니다. 빈자리가 없습니다.");return 0;}
    if(!city) {city=m.base_detail;if(!sedit::city_number(city))city=o?place_of(w,o):0u;}
    if(!sedit::city_number(city) || !sedit::base_at(w,city))city=1;
    std::vector<sedit::Op> ops{sedit::Op{sedit::OpKind::PersonNew,id,0,city}};
    const sedit::TraitRow traits=o?sedit::trait_order(w,sedit::trait_row(o)):sedit::TraitRow{};
    if(o)for(unsigned f=0;f<=sedit::FieldEnd;++f) {
        const sedit::PersonField *k=sedit::person_field(f);if(!k)continue;
        const sedit::Op op{sedit::OpKind::PersonFieldSet,id,f,f>=sedit::FieldTrait && f<sedit::FieldTrait+sedit::TraitSlots?traits[f-sedit::FieldTrait]:sedit::read_person_field(o,*k)};
        if(sedit::copied_field(f) && sedit::op_valid(op))ops.push_back(op);
    }
    if(name)for(unsigned k=0;k<3;++k)ops.push_back(sedit::Op{sedit::OpKind::Text,id,sedit::TextSurname+k,sedit::intern_text(name[k].substr(0,sedit::text_limit(sedit::TextSurname+k)))});
    if(force)ops.push_back(sedit::Op{sedit::OpKind::PersonMove,id,force,city});
    if(!live_structure_ops(ops)) {session::say(L"새 무장을 만들 수 없습니다.");return 0;}
    ++people_epoch;m.copy_pick=CopyNone;
    if(m.table && !m.t_kind) {table_clear();table_mark(id,true);table_order.clear();++m.t_sel_serial;table_settle();reveal[LTable]=static_cast<int>(id);}
    else {if(!new_ui)m.people_all=true;open_person(id);}
    if(!new_ui) {m.page=5;m.id_page=0;session::say(L"새 무장을 「"+base_name(w,city)+L"」의 재야로 만들었습니다. 이름과 얼굴을 정하고, 「신분」에서 세력에 넣으세요.");}
    else session::say(L"새 무장 「"+person_name(w,id)+L"」을 만들었습니다. 이름은 맨 위의 칸에서 언제든 고칩니다.");
    return id;
}
// ---- 지우기: only what this scenario made. The edits that name it go with it; one 되돌리기 brings all of it back.
static void drop_thing(AboutKind kind,unsigned id) {
    const sedit::World w=game_world();
    edit::Undo u;u.raw.reset(new snap::Shot);snap::take(w,*u.raw);u.bundle=true;u.all_ops=edit::current.ops;std::vector<sedit::Op> &ops=edit::current.ops;
    if(kind==AbTrait) {
        uint8_t *t=sedit::trait_at(w,id);if(!t || !sedit::new_trait_number(id))return;
        const size_t held=sedit::trait_holders(w,id).size();bool given=false;
        for(const sedit::Op &o:ops)given=given || ((o.kind==sedit::OpKind::PostTrait || o.kind==sedit::OpKind::TreasureTrait) && o.c==id);
        if(held || given) {session::say(held?L"이 개성을 가진 무장이 "+std::to_wstring(held)+L"명 있습니다. 먼저 그 무장들의 개성 칸을 비우세요.":std::wstring(L"관직이나 명품이 이 개성을 줍니다. 먼저 그것을 지우세요."));return;}
        snap::add(*u.raw,t,sedit::off::TraitName,0xB0);end_stroke();memset(t+sedit::off::TraitName,0,0xB0);
        ops.erase(std::remove_if(ops.begin(),ops.end(),[&](const sedit::Op &o) {return sedit::names_number(o,sedit::NumberTrait,id);}),ops.end());m.trait=0;thing_counts_key=0;sedit::learn_extra_traits(ops);tables_follow(w);
    } else if(kind==AbTactic) {
        uint8_t *t=sedit::tactic_at(w,id);if(!t || !sedit::made_tactic(id))return;
        if(const unsigned held=tactic_holders(w,id)) {session::say(L"이 전법을 배운 무장이 "+std::to_wstring(held)+L"명 있습니다. 먼저 그 무장들의 전법 칸을 비우세요.");return;}
        for(const Piece &p:tactic_pieces(w,id))snap::add(*u.raw,p.at,0,p.len);
        end_stroke();if(sedit::our_tactic(id))memset(t+sedit::off::TacticName,0,sedit::off::TacticCodes-sedit::off::TacticName);else fixdefs::put_back(t);
        sedit::tactic_looks()[id]=0;sedit::tactic_arts()[id]=sedit::TacticArt{};
        ops.erase(std::remove_if(ops.begin(),ops.end(),[&](const sedit::Op &o) {return o.a==id && (o.kind==sedit::OpKind::TacticDef || (o.kind==sedit::OpKind::Text && (o.b==sedit::TextTacticName || o.b==sedit::TextTacticDesc)));}),ops.end());m.tactic=0;thing_counts_key=0;sedit::learn_extra_tactics(ops);
    } else {
        uint8_t *p=sedit::new_person_slot(w,id);if(!p || sedit::person_number(p)!=id)return;
        const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);
        if(st!=sedit::StFree && st!=sedit::StHidden && st!=sedit::StUnfound && st!=sedit::StDead) {session::say(L"세력에 있는 무장은 지울 수 없습니다. 먼저 「신분」에서 재야로 돌리세요.");return;}
        for(unsigned i=1;i<=sedit::MaxTreasure;++i)if(uint8_t *t=sedit::treasure_at(w,i))if(sedit::treasure_kind(t) && sedit::field<uint8_t>(t,sedit::off::TreasureState)==1 && sedit::field<uint16_t>(t,sedit::off::TreasureOwner)==id) {session::say(L"명품을 가진 무장입니다. 먼저 명품을 거두세요.");return;}
        for(unsigned c=1;c<=sedit::MaxCorps;++c)if(uint8_t *o=sedit::corps_raw(w,c))if(sedit::field<uint8_t>(o,sedit::off::CorpsForce) && sedit::field<uint16_t>(o,sedit::off::CorpsLeader)==id) {session::say(L"군단을 맡은 무장입니다. 먼저 다른 사람에게 맡기세요.");return;}
        snap::add_new_person(*u.raw,w,id);
        const std::wstring name=person_name_of(p);end_stroke();
        sedit::each_person(w,[&](unsigned,uint8_t *o) {for(unsigned k=0;k<sedit::RelSlots;++k) {uint16_t &v=sedit::field<uint16_t>(o,sedit::relation_offset(k));if(v==id)v=0;}});
        sedit::blank_person(p);*reinterpret_cast<uint8_t **>(w.root+sedit::off::PersonNumbers+id*8)=nullptr;
        for(sedit::Op &o:ops)if(o.kind==sedit::OpKind::PersonRelation && o.a!=id && o.c==id)o.c=0;
        ops.erase(std::remove_if(ops.begin(),ops.end(),[&](const sedit::Op &o) {return sedit::names_number(o,sedit::NumberPerson,id);}),ops.end());
        close_person();table_clear();table_order.clear();++m.t_sel_serial;++people_epoch;session::say(L"「"+name+L"」을 지웠습니다. 「되돌리기」로 되살립니다.");
    }
    if(kind!=AbPerson)session::say(kind==AbTrait?L"개성을 지웠습니다. 「되돌리기」로 되살립니다.":L"전법을 지웠습니다. 「되돌리기」로 되살립니다.");
    edit::undo.push_back(std::move(u));++edit::dirty;if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    editor_log("scenario_editor_drop",kind,id);
}
// ---- 무장 · 인물 (page 5): 이름·얼굴 / 목소리·열전
struct Users {std::vector<uint16_t> face,voice,own;std::vector<std::vector<uint16_t>> voices,owns;uint64_t key=0;};   // who uses a number first; everyone with a voice, the ablest first
static const Users &users(const sedit::World &w) {
    static Users u;const uint64_t key=Hasher().add(u64(edit::current.ops.size())).add(u64(edit::undo.size())).add(u64(edit::dirty)).add(u64(people_epoch)).add(u64(rev)).add(u64(reinterpret_cast<uintptr_t>(w.root))).h;
    if(key==u.key)return u;
    u.key=key;u.face.assign(sedit::FaceMax+1,0);u.voice.assign(256,0);u.own.assign(256,0);u.voices.assign(256,{});u.owns.assign(256,{});
    sedit::each_person(w,[&](unsigned n,uint8_t *p) {
        const auto first=[&](std::vector<uint16_t> &v,unsigned at) {if(at<v.size() && !v[at])v[at]=static_cast<uint16_t>(n);};
        first(u.face,face_of(p));first(u.voice,sedit::field<uint8_t>(p,0x14E));first(u.own,sedit::field<uint8_t>(p,0x14F));
        u.voices[sedit::field<uint8_t>(p,0x14E)].push_back(static_cast<uint16_t>(n));u.owns[sedit::field<uint8_t>(p,0x14F)].push_back(static_cast<uint16_t>(n));
    });
    const auto worth=[&](uint16_t n) {unsigned s=0;if(uint8_t *p=sedit::person_num(w,n))for(unsigned k=0;k<5;++k)s+=sedit::field<uint8_t>(p,0xEC+k);return s;};
    for(auto *list:{&u.voices,&u.owns})for(auto &v:*list) {
        std::vector<std::pair<unsigned,uint16_t>> s;for(uint16_t n:v)s.emplace_back(~worth(n),n);
        std::sort(s.begin(),s.end());for(size_t i=0;i<v.size();++i)v[i]=s[i].second;
        if(!v.empty())(list==&u.voices?u.voice:u.own)[static_cast<size_t>(&v-list->data())]=v[0];
    }
    return u;
}
namespace photo {static bool can_again(unsigned face,std::wstring &why);}   // scenario_editor_picture_page.inl
static void body_person_identity(const sedit::World &w,uint8_t *p) {
    using namespace gfx;
    const unsigned id=static_cast<unsigned>(m.person);
    button(24,284,212,30,L"얼굴·집안",HAct,ActIdFace,true,m.id_page==0,SPlain,FSmall);button(244,284,212,30,L"목소리·열전",HAct,ActIdVoice,true,m.id_page==1,SPlain,FSmall);
    const auto value=[&](unsigned f) {const sedit::PersonField *k=sedit::person_field(f);return k?sedit::read_person_field(p,*k):0u;};
    if(m.id_page==0) {
        draw_face(p,24,324,132,tone::Gold);hot(24,324,132,132,HAct,ActFaceGrid);
        para(168,324,288,104,L"이름은 맨 위 칸에서 바로 고칩니다. 칸은 차례로 성, 이름, 자입니다. 「자무카」처럼 한 덩어리 이름은 성 칸에 쓰고 이름 칸을 비우세요. 전법을 쓸 때 나오는 큰 그림도 이 얼굴을 따릅니다. 원작 무장의 고유전법만 전법마다 따로 그림이 있습니다.",FTiny,tone::Muted);
        text(168,440,40,30,L"성별",FSmall,tone::Muted);
        const unsigned sex=value(sedit::FieldGender);
        button(212,440,118,30,L"남성",HAct,ActMale,true,sex==0,SPlain,FSmall);button(338,440,118,30,L"여성",HAct,ActFemale,true,sex==1,SPlain,FSmall);
        button(24,462,132,30,L"얼굴 고르기",HAct,ActFaceGrid,true,false,SPlain,FSmall);
        const unsigned face=face_of(p),who=face<=sedit::FaceMax?users(w).face[face]:0u;
        const bool added=faces_read::own_face(face);{std::wstring word;const bool can=added && photo::can_again(face,word);const Why why(word.c_str());if(added)button(344,474,112,28,L"다시 맞추기",HAct,ActPicAgain0,can,false,SPlain,FSmall);}   // gamecheck1227-14
        fit_text(168,478,added?172:288,22,L"얼굴 #"+std::to_wstring(face)+(who && who!=id?L" · "+person_name(w,who)+L"의 얼굴":faces_read::own_face(face)?std::wstring(share::made_face(face)?L" · 만든 얼굴":share::shown(face)?L" · 시나리오에 든 그림":L" · 신무장 그림"):std::wstring()),FTiny,tone::Muted,DT_LEFT);
        label(24,508,432,L"능력 상한 (이 무장이 자랄 수 있는 끝)");
        static const wchar_t *const stats[5]={L"통솔",L"무력",L"지력",L"정치",L"매력"};
        for(unsigned k=0;k<5;++k) {const sedit::PersonField *f=sedit::person_field(sedit::FieldCap+k);if(f)num_stepper(k%2?244.0:24.0,532+(k/2)*34.0,stats[k],value(sedit::FieldCap+k),f->min,sedit::person_field_max(*f),sedit::FieldCap+k,true,52);}
        const unsigned clan=value(sedit::FieldClan);uint8_t *head=sedit::person_num(w,clan);
        num_stepper(24,640,L"혈통",clan,0,sedit::MaxPersonNumber,sedit::FieldClan,true,52);
        text(230,640,226,28,clan==id?std::wstring(L"자기 집안"):head?person_name_of(head)+L"의 집안":clan?L"집안 #"+std::to_wstring(clan):std::wstring(L"없음"),FSmall,tone::Muted);
        text(24,676,56,30,L"수명",FSmall,tone::Muted);
        const unsigned death=value(sedit::FieldCause);
        button(80,676,184,30,L"졸년 무렵까지",HAct,ActDeath0,true,death==0,SPlain,FSmall);button(272,676,184,30,L"졸년보다 10년 더",HAct,ActDeath1,true,death==1,SPlain,FSmall);
        const bool made=sedit::new_person_number(id);
        para(24,714,432,made?92.0:138.0,L"같은 혈통 번호를 가진 무장은 한 집안입니다. 화면에는 성·이름·자를 이어 보여 줍니다. 태어난 해·죽는 해는 「능력·연도」, 가족은 「관계」에서 고칩니다.",FTiny,tone::Muted);
        if(made)button(24,814,432,34,compose_now<m.drop_armed && m.drop_for==about_now?L"정말 이 무장 지우기":L"이 무장 지우기",HAct,ActDropThing,true,false,SDanger,FSmall);
        return;
    }
    const unsigned voice=value(sedit::FieldVoice),own=value(sedit::FieldOwnVoice);const Users &u=users(w);
    const auto like=[&](const std::vector<uint16_t> &v,unsigned n) {const unsigned who=n<v.size()?v[n]:0u;return who && who!=id?L"#"+std::to_wstring(n)+L" · "+person_name(w,who):L"#"+std::to_wstring(n);};
    text(24,324,72,30,L"목소리",FBody,tone::Accent);pick_box(100,324,258,like(u.voice,voice),HAct,ActVoiceList);button(366,324,90,28,L"들어 보기",HAct,ActHear,true,false,SPlain,FSmall);
    const bool has=own>=sedit::OwnVoiceMin;
    text(24,360,72,30,L"전용",FBody,tone::Accent);pick_box(100,360,258,has?like(u.own,own):std::wstring(L"없음"),HAct,ActOwnList);{const Why why(L"전용 목소리를 먼저 고르세요.");button(366,360,90,28,L"들어 보기",HAct,ActHearOwn,has,false,SPlain,FSmall);}
    para(24,396,432,56,L"칸을 누르면 목록이 열리고, 목록에서 누른 목소리는 바로 들립니다. 전용 목소리는 유명한 무장에게 따로 녹음한 대사입니다. 전용 목소리가 있는 장면에서는 그것이 먼저 나옵니다.",FTiny,tone::Muted);
    text_head(462,written_by_hand(sedit::TextBio,id)?L"열전 (직접 쓴 글)":L"열전 (눌러서 고치기)",sedit::TextBio,id,L"원래 글로");
    {const Why why(L"게임의 열전 함수에 연결하지 못해 고칠 수 없습니다.");
     if(people::texts_on)long_box(488,360,sedit::TextBio,shown_text(sedit::TextBio,id),L"열전을 쓰려면 누르세요 (300자).");else button(24,488,432,34,L"열전은 지금 고칠 수 없습니다",HAct,ActTextOff,false);}
}
// user 2026-12-23 「목소리가 + -로만 선택하는게 불편해 목록을 띄워서 선택하게해줘」: a press takes the voice and plays it, the list stays open.
static bool body_voice_list(const sedit::World &w,uint8_t *p) {
    using namespace gfx;
    if(!m.voice_pick)return false;
    const bool own=m.voice_pick==2;const Users &u=users(w);const unsigned id=static_cast<unsigned>(m.person),now=sedit::field<uint8_t>(p,own?0x14F:0x14E);
    text(24,194,344,30,person_name_of(p)+(own?L" · 전용 목소리":L" · 목소리"),FHead,tone::Title);button(376,194,80,30,L"닫기",HAct,ActVoiceClose);
    static const wchar_t *const kinds[3]={L"모두",L"남성",L"여성"};
    for(unsigned k=0;k<3;++k)button(24+k*109.0,232,105,30,kinds[k],HAct,ActVoiceKind0+k,true,m.voice_kind==k,SPlain,FSmall);
    {const Why why(L"전용 목소리를 먼저 고르세요.");button(351,232,105,30,L"다시 듣기",HAct,own?ActHearOwn:ActHear,!own || now>=sedit::OwnVoiceMin,false,SPlain,FSmall);}
    std::vector<Row> rows;
    if(own) {Row r;r.text=L"전용 목소리 없음";r.value=0;r.order=0;r.head=true;r.selected=now<sedit::OwnVoiceMin;rows.push_back(r);}
    for(unsigned v=own?sedit::OwnVoiceMin:0u;v<=(own?sedit::OwnVoiceMax:sedit::VoiceMax);++v) {
        std::wstring names,key;unsigned n=0,women=0;
        for(uint16_t who:(own?u.owns:u.voices)[v]) {
            uint8_t *o=who==id?nullptr:sedit::person_num(w,who);if(!o)continue;
            const std::wstring name=person_name_of(o);if(n<3)names+=(n?L"·":L"")+name;key+=name+L" ";++n;women+=sedit::field<uint8_t>(o,0xA9)==1;
        }
        if(m.voice_kind && (!n || (women*2>n)!=(m.voice_kind==2)))continue;
        Row r;r.text=n?names+(n>3?L" 외 "+std::to_wstring(n-3)+L"명":L""):std::wstring(L"쓰는 무장 없음");r.dim=!n;r.key=n?key:r.text;
        r.number=v;r.value=static_cast<int>(v);r.order=1+v;r.right=L"#"+std::to_wstring(v);r.selected=v==now;rows.push_back(r);
    }
    search_box(LVoicePick,24,270,432);filter_rows(LVoicePick,rows);list_box(LVoicePick,24,308,432,500,rows,L"맞는 목소리가 없습니다.");
    para(24,814,432,38,L"누르면 그 목소리로 바뀌고 바로 들립니다. 이름은 그 목소리를 쓰는 무장입니다. 무장 이름으로도 찾습니다.",FTiny,tone::Muted);
    return true;
}
// map1225-8 그림판: one board for the picture and one for the writing of a tactic; what can be chosen stands there as pictures, a tab for each kind.
// Pictures side by side in a box with the golden bar at its right; draw(i, x, y, w, under the cursor) draws one, the rows are pressed like those of a list.
template<class Draw> static void tile_box(unsigned lid,double y,double high,int across,int down,size_t count,Draw &&draw) {
    using namespace gfx;
    const double cell=418.0/across,tall=(high-8)/down;
    fill(24,y,432,high,tone::Field);frame(24,y,432,high,tone::GoldDim);hot(24,y,432,high,HList,lid);
    const int lines=(static_cast<int>(count)+across-1)/across;int &top=scroll[lid];
    if(reveal[lid]!=NoReveal) {for(size_t i=0;i<row_values[lid].size() && i<count;++i)if(row_values[lid][i]==reveal[lid])top=static_cast<int>(i)/across-1;reveal[lid]=NoReveal;}
    top=std::max(0,std::min(top,lines-down));
    for(int i=0;i<across*down;++i) {const size_t at=static_cast<size_t>(top*across+i);if(at>=count)break;const unsigned arg=(lid<<16)|static_cast<unsigned>(at);const double x=29+(i%across)*cell,ty=y+5+(i/across)*tall;hot(x,ty,cell-6,tall-4,HRow,arg);draw(at,x,ty,cell-6,hovering(HRow,arg));}
    if(lines>down) {scroll_bar(lid,447,y+4,high-8,top,lines,down);}
}
static void art_tabs(bool writing) {
    struct Tab {const wchar_t *name;unsigned part;};static const Tab cut[4]={{L"전법 그림",LookCutTactic},{L"무장 얼굴",LookCutFace},{L"시나리오 그림",LookCutShared},{L"그림 폴더",LookCutFile}},letter[3]={{L"전법 글씨",LookLetterTactic},{L"시나리오 그림",LookLetterShared},{L"그림 폴더",LookLetterFile}};
    const unsigned n=writing?3u:4u;double x=24;const double wide=writing?104:76,shared=writing?128:104;   // the longest word gets the most room
    for(unsigned k=0;k<n;++k) {const Tab &t=writing?letter[k]:cut[k];const double w=t.part==LookCutShared || t.part==LookLetterShared?shared:wide;button(x,194,w,30,t.name,HAct,ActLookPart0+t.part,true,m.look_part==t.part,SPlain,gfx::FSmall);x+=w+4;}
    button(376,194,80,30,L"뒤로",HAct,ActLookPart0);
}
#include "scenario_editor_shelf.inl"
#include "scenario_editor_picture_page.inl"
#include "scenario_editor_picture_many.inl"
#include "scenario_editor_face_view.inl"   // with scenario_editor_breath_view.inl (breath1229) inside
static bool body_face_grid(const sedit::World &w,uint8_t *p) {
    using namespace gfx;
    if(p && !m.face_pick)return false;   // p == nullptr: the cut-in of a tactic (map1224-62)
    if(p && photo::page(person_name_of(p)))return true;   // audit1226-31
    faces_read::begin();
    if(p) {fit_text(24,194,194,30,person_name_of(p)+L" · 얼굴",FHead,tone::Title,DT_LEFT);button(224,194,144,30,L"새 얼굴 만들기",HAct,ActPicNew,true,false,SPrimary);button(376,194,80,30,L"닫기",HAct,ActFaceGridClose);}else art_tabs(false);
    static const wchar_t *const kinds[6]={L"모두",L"남성",L"여성",L"안 쓰는 것",L"신무장 그림",L"시나리오 그림"};static const double wide[6]={48,48,48,80,88,100};
    const unsigned kind=!p && m.face_kind==5?0u:m.face_kind;   // artmix1226: the pictures of the scenarios; for a cut-in they have a tab of their own
    {double x=24;for(unsigned k=0;k<(p?6u:5u);++k) {const double w1=p?wide[k]:k==4?100:80;button(x,232,w1,30,kinds[k],HAct,ActFaceKind0+k,true,kind==k,SPlain,FSmall);x+=w1+(p?4:3);}}
    if(kind==5) {shelf_board(shelf::Face,face_of(p),270);return true;}
    const LONG state=InterlockedCompareExchange(&faces_read::state,0,0);
    search_box(LFaceGrid,24,270,432);
    const bool mine=p && kind==4;const int Down=mine?4:5;const double High=mine?438:544;   // audit1226-31: a row less, a button for the faces nobody wears
    if(mine)button(24,814,432,34,photo::tidying?L"확인하는 중":compose_now<m.drop_armed && m.drop_for==photo::TidyKey?L"정말 안 쓰는 얼굴 치우기":L"안 쓰는 얼굴 치우기",HAct,ActPicTidy,!photo::tidying,false,SPlain,FSmall);
    if(mine)para(24,754,432,52,L"추가 그림은 모두 합쳐 1000장까지 둘 수 있습니다.\n시나리오와 세이브가 쓰는 얼굴은 치우지 않습니다.",FTiny,tone::Muted);
    fill(24,308,432,High,tone::Field);frame(24,308,432,High,tone::GoldDim);
    if(state<2) {para(38,322,404,60,L"얼굴 그림을 읽고 있습니다. 잠시 기다리세요.",FSmall,tone::Muted);return true;}
    const Users &u=users(w);std::vector<unsigned> all;
    for(const auto &f:faces_read::index)if(f.first && f.first<faces_read::ItemFace && f.first<=sedit::FaceMax)all.push_back(f.first);
    for(const uint32_t n:share::faces_here())if(!faces_read::index.count(n))all.push_back(n);   // map1225-1: 「이순신 얼굴 어디서 고르는거야」 — the faces of the shared scenarios opened here
    std::sort(all.begin(),all.end());
    const bool seek=!query_of(LFaceGrid).empty();std::map<unsigned,std::wstring> names;
    if(seek)sedit::each_person(w,[&](unsigned,uint8_t *o) {names[face_of(o)]+=person_name_of(o)+L" ";});
    std::vector<Row> list;
    for(const unsigned face:all) {
        const unsigned who=u.face[face];
        if(kind==4) {if(!faces_read::own_face(face) || (!faces_read::index.count(face) && !share::made_face(face)))continue;}   // audit1226-31: those of the game's tool and those made here
        else if(kind==3) {if(who)continue;}
        else if(kind) {uint8_t *o=who?sedit::person_num(w,who):nullptr;if(!o || sedit::field<uint8_t>(o,0xA9)!=(kind==2?1:0))continue;}
        Row r;r.value=static_cast<int>(face);r.number=face;if(seek) {const auto k=names.find(face);r.key=k!=names.end()?k->second:L"#"+std::to_wstring(face);}
        list.push_back(std::move(r));
    }
    if(seek)filter_rows(LFaceGrid,list);
    constexpr int Across=5;constexpr double Cell=83,Tall=107;
    const int rows=(static_cast<int>(list.size())+Across-1)/Across;int &top=scroll[LFaceGrid];const unsigned now=p?face_of(p):sedit::read_tactic(w,m.tactic,sedit::TacticFieldCutFace);
    if(reveal[LFaceGrid]!=NoReveal) {for(size_t i=0;i<list.size();++i)if(list[i].value==reveal[LFaceGrid])top=static_cast<int>(i)/Across-2;reveal[LFaceGrid]=NoReveal;}
    top=std::max(0,std::min(top,rows-Down));hot(24,308,432,High,HList,LFaceGrid);
    if(list.empty())para(38,322,404,190,kind==4 && !seek?L"아직 만든 얼굴이 없습니다. 위의 「새 얼굴 만들기」를 누르세요. 그림 한 장이면 됩니다. 그림을 복사하고 여기서 Ctrl+V를 눌러도 됩니다. 공유받은 시나리오의 얼굴은 「시나리오 그림」에 있습니다.":L"맞는 얼굴이 없습니다.",FSmall,tone::Muted);
    for(int i=0;i<Across*Down;++i) {
        const size_t at=static_cast<size_t>(top*Across+i);if(at>=list.size())break;
        const unsigned face=list[at].number,who=u.face[face];const double x=28+(i%Across)*Cell,y=312+(i/Across)*Tall;const bool hv=hovering(HFaceCell,face);
        draw_picture(face,L"?",x+1,y,Cell-3,face==now?tone::Accent:hv?tone::Gold:tone::GoldDim);
        fit_text(x,y+Cell-2,Cell-2,24,who?person_name(w,who):faces_read::own_face(face)?(faces_read::index.count(face)?L"신무장 그림 ":L"추가 그림 ")+std::to_wstring(face-faces_read::OwnFace):L"#"+std::to_wstring(face),FTiny,face==now?tone::AccentHi:who?tone::Text:tone::Muted,DT_CENTER);
        hot(x,y,Cell-1,Tall-2,HFaceCell,face);
    }
    if(rows>Down) {scroll_bar(LFaceGrid,445,312,High-8,top,rows,Down);}
    return true;
}
// map1224-62..64: the picture and the writing of a tactic. Part 0 = the page with both; the others choose one thing (LLookPick).
static std::wstring art_word(uint32_t v,bool cut) {
    if(v>=sedit::PictureFirst && shelf::looked)if(const shelf::Picture *p=shelf::find(share::tag_of(v)))return L"「"+p->name+L"」 "+(cut?L"그림":L"글씨");   // artmix1226
    return cut && v<sedit::PictureFirst?L"얼굴 #"+std::to_wstring(v):L"추가한 그림 "+std::to_wstring(v-sedit::PictureFirst);
}
static bool cut_face_grid(const sedit::World &w) {   // the page of a chosen tab
    using namespace gfx;
    if(m.look_pick && m.pic) {const About about(AbTactic,m.tactic);if(photo::page(sedit::tactic_name(w,m.tactic)))return true;}   // audit1226-31
    const unsigned part=m.look_part;if(!m.look_pick || !part || part>=LookIcon)return false;
    if(part==LookCutFace)return body_face_grid(w,nullptr);
    if(part==LookCutShared || part==LookLetterShared) {   // artmix1226
        const bool words=part==LookLetterShared;faces_read::begin();art_tabs(words);
        shelf_board(words?shelf::Writing:shelf::Cut,sedit::read_tactic(w,m.tactic,words?sedit::TacticFieldLetter:sedit::TacticFieldCutFace),232);return true;
    }
    if(part==LookCutFile || part==LookLetterFile) {art_tabs(part==LookLetterFile);photo::source_box(part==LookLetterFile?photo::ForWriting:photo::ForCut,230);return true;}   // audit1226-31
    faces_read::begin();
    const bool writing=part==LookLetterTactic;const unsigned id=m.tactic;
    const uint32_t look=sedit::read_tactic(w,id,sedit::TacticFieldLook),cut=sedit::read_tactic(w,id,sedit::TacticFieldCut),face=sedit::read_tactic(w,id,sedit::TacticFieldCutFace),letter=sedit::read_tactic(w,id,sedit::TacticFieldLetter);
    art_tabs(writing);
    text(24,230,432,34,writing?L"누르면 이 전법의 글씨가 바로 바뀝니다.":L"누르면 이 전법의 컷인 그림이 바로 바뀝니다.",FTiny,tone::Muted);
    std::vector<Row> rows;const unsigned drawn=sedit::drawn_as(id);const bool ours=sedit::our_tactic(id);   // traits1227-9: with nothing chosen one of ours shows the pictures of what it was made after
    const auto add=[&](const std::wstring &t,unsigned value,unsigned order,unsigned picture,bool now) {Row r;r.text=t;r.key=t;r.value=static_cast<int>(value);r.order=order;r.number=picture;r.selected=now;rows.push_back(r);return &rows.back();};
    {
        if(writing) {const uint32_t made=tactic_art::name_number(w,id);add(L"이름으로 만들기",0,0,made,letter==sedit::LetterName || (letter<sedit::PictureFirst && letter_shown(id)==made && made));if(drawn)add(ours?L"바탕 전법의 글씨":L"원래 글씨",id,1,ArtLetter+drawn,letter_shown(id)==ArtLetter+drawn);}
        else {
            const bool leader=tactic_art::face_on && sedit::made_tactic(id) && !drawn;add(drawn?ours?L"바탕 전법의 그림":L"자기 그림":leader?L"대장 얼굴":L"컷인 없음",0,0,drawn?ArtCut+drawn:0u,!face && (!cut || cut==drawn));
            if(drawn || leader)add(L"일반처럼 짧게",sedit::CutShort,1,0,!face && cut==sedit::CutShort);   // audit1226-13
        }
        for(unsigned k=1;k<=sedit::MaxTactic;++k) {
            const std::wstring n=sedit::tactic_name(w,k);if(n.empty() || k==id || k==drawn || sedit::spare_tactic(k) || !sedit::own_shape(k))continue;
            add(n,k,k+1,(writing?ArtLetter:ArtCut)+k,writing?letter==sedit::LetterLook && look==k:!face && cut==k)->key=n+L" "+family_word(sedit::read_tactic(w,k,sedit::TacticFieldFamily));
        }
    }
    search_box(LLookPick,24,270,432);filter_rows(LLookPick,rows);
    std::vector<int> &values=row_values[LLookPick];values.clear();for(const Row &r:rows)values.push_back(r.value);
    const int across=writing?2:4,down=writing?6:4;const double box=writing?51:100;
    tile_box(LLookPick,308,544,across,down,rows.size(),[&](size_t at,double x,double y,double wide,bool hv) {
        const Row &r=rows[at];const uint32_t edge=r.selected?tone::Accent:hv?tone::Gold:tone::GoldDim;
        if(writing)draw_wide(r.number,r.number?L"…":L"만드는 중",x,y,wide,box,edge);
        else if(r.number)draw_picture(r.number,L"…",x,y,box-2,edge);
        else {fill(x,y,box-2,box-2,tone::Strip);text(x,y,box-2,box-2,r.value==static_cast<int>(sedit::CutShort)?L"짧게":r.text==L"대장 얼굴"?L"얼굴":L"없음",FSmall,tone::Muted,DT_CENTER);frame(x,y,box-2,box-2,edge,r.selected || hv?2:1);}
        fit_text(x,y+box,wide,24,r.text,FTiny,r.selected?tone::AccentHi:hv?tone::Text:tone::Muted,DT_CENTER);
        if(r.selected)chosen_spot(HRow,(LLookPick<<16)|static_cast<unsigned>(at));
    });
    if(rows.empty())para(38,322,404,60,L"맞는 전법이 없습니다.",FSmall,tone::Muted);
    return true;
}
static bool look_page(const sedit::World &w) {   // 그림과 글씨: both as they are; a press on one opens its board
    using namespace gfx;
    if(!m.look_pick)return false;
    const unsigned id=m.tactic;const uint32_t look=sedit::read_tactic(w,id,sedit::TacticFieldLook),cut=sedit::read_tactic(w,id,sedit::TacticFieldCut),face=sedit::read_tactic(w,id,sedit::TacticFieldCutFace),letter=sedit::read_tactic(w,id,sedit::TacticFieldLetter);
    const bool shaped=sedit::shaped_tactic(id),drawn=sedit::drawn_as(id)!=0,ours=sedit::our_tactic(id);const unsigned base=sedit::tactic_base(id);
    if(m.look_part==LookIcon) {
        text(24,238,340,30,L"목록에 보일 아이콘 고르기",FHead,tone::Title);button(376,238,80,30,L"뒤로",HAct,ActLookPart0);
        std::vector<Row> rows;if(!sedit::spare_tactic(id)) {Row r;r.text=ours?L"바탕 전법의 것":L"자기 것";r.value=0;r.order=0;r.selected=!look;rows.push_back(r);}
        for(unsigned k=1;k<=sedit::MaxTactic;++k) {
            const std::wstring n=sedit::tactic_name(w,k);if(n.empty() || k==id || sedit::spare_tactic(k))continue;
            Row r;r.text=n;r.number=k;r.value=static_cast<int>(k);r.order=k;r.selected=k==look;r.right=family_word(sedit::read_tactic(w,k,sedit::TacticFieldFamily));r.key=n+L" "+r.right;rows.push_back(r);
        }
        search_box(LLookPick,24,274,432);filter_rows(LLookPick,rows);list_box(LLookPick,24,308,432,544,rows,L"맞는 전법이 없습니다.");
        return true;
    }
    faces_read::begin();
    text(24,238,340,30,L"그림과 글씨",FHead,tone::Title);button(376,238,80,30,L"닫기",HAct,ActLookClose);
    const Why why(L"게임의 전법 연출 함수에 연결하지 못했습니다.");const bool can=tactic_art::on;
    para(24,270,432,22,L"그림이나 글씨를 누르면 바꿀 수 있는 것이 모두 그림으로 나옵니다.",FTiny,tone::Muted);
    const unsigned cut_board=ActLookPart0+(face>=sedit::PictureFirst?picture_tab(face,false):face?LookCutFace:LookCutTactic),letter_board=ActLookPart0+(letter>=sedit::PictureFirst?picture_tab(letter,true):LookLetterTactic);
    // the picture
    const bool leader=tactic_art::face_on && sedit::made_tactic(id) && !drawn;   // audit1226-13: nothing chosen = the face of the leader of the unit
    const wchar_t *const word=cut_shown(id)?L"":cut==sedit::CutShort?L"짧게":!face && !cut && leader?L"대장 얼굴":L"";   // no picture to show, but a scene all the same
    draw_picture(cut_shown(id),*word?L" ":L"—",24,296,212,can && hovering(HAct,cut_board)?tone::Gold:tone::GoldDim);if(can)hot(24,296,212,212,HAct,cut_board);
    if(*word)text(24,296,212,212,word,FHead,tone::Muted,DT_CENTER);
    text(248,296,208,28,L"컷인 그림",FBody,tone::Accent);
    para(248,326,208,44,face?(share::there(face)?art_word(face,true):L"그림 파일이 없어 원래대로 나옵니다."):cut==sedit::CutShort?std::wstring(L"일반 전법처럼 짧게 나옵니다."):cut?L"「"+sedit::tactic_name(w,cut)+L"」의 그림":drawn?ours?L"바탕 전법 「"+sedit::tactic_name(w,base)+L"」의 그림":std::wstring(L"자기 그림"):leader?std::wstring(L"전법을 쓰는 대장의 얼굴이 크게 나옵니다."):std::wstring(L"컷인 없이 일반 전법처럼 나옵니다."),FSmall,tone::Text);
    button(248,374,208,38,L"그림 바꾸기",HAct,cut_board,can,false,SPrimary);
    button(248,418,208,30,drawn?ours?L"바탕 전법의 그림으로":L"자기 그림으로":leader?L"대장 얼굴로":L"컷인 없음",HAct,ActCutOwn,can,!face && !cut,SPlain,FSmall);
    para(248,454,208,56,L"전투에서 이 전법을 쓸 때 크게 나옵니다. 새 무장은 원작에서 얼굴이 나옵니다.",FTiny,tone::Muted);
    // the writing
    text(24,520,432,28,shaped?L"전법 글씨 (전투와 전법 목록)":L"전법 글씨 (컷인과 함께 나옴)",FBody,tone::Accent);
    const tactic_art::Pick l=tactic_art::letter_of(id,true);const bool own=!l && drawn,borrowed=letter==sedit::LetterLook && look,by_name=letter<sedit::PictureFirst && l && l.kind==tactic_art::KindLarge;
    draw_wide(letter_shown(id),L"—",24,550,432,108,can && hovering(HAct,letter_board)?tone::Gold:tone::GoldDim);if(can)hot(24,550,432,108,HAct,letter_board);
    text(24,660,432,24,letter>=sedit::PictureFirst?(share::there(letter)?art_word(letter,false):L"그림 파일이 없어 이름으로 만듭니다."):by_name?std::wstring(L"이름으로 만든 글씨. 이름을 바꾸면 글씨도 바뀝니다."):l || borrowed?L"「"+sedit::tactic_name(w,look)+L"」의 글씨":own?std::wstring(ours?L"바탕 전법의 글씨":L"원래 글씨"):std::wstring(L"글씨를 만들고 있거나 없습니다."),FSmall,tone::Text);
    button(24,688,156,36,L"글씨 바꾸기",HAct,letter_board,can,false,SPrimary);button(188,688,130,36,L"이름으로 만들기",HAct,ActLetterName,can,by_name,SPlain,FSmall);
    {const Why none(L"이 번호에는 원래 글씨가 없습니다.");button(326,688,130,36,ours?L"바탕 글씨":L"원래 글씨",HAct,ActLetterOwn,can && drawn,own,SPlain,FSmall);}
    double y=736;
    if(!shaped) {text(24,y,100,30,L"목록 아이콘",FBody,tone::Accent);button(132,y,324,30,look?numbered(sedit::tactic_name(w,look),look):std::wstring(ours?L"바탕 전법의 것":L"자기 것"),HAct,ActLookPart0+LookIcon,people::texts_on,false,SPlain,FSmall);y+=38;}
    button(24,y,280,32,L"그림 붙여넣기 (Ctrl+V)",HAct,ActPicPaste,can,false,SPrimary);button(312,y,144,32,L"그림 폴더 열기",HAct,ActArtFolder,true,false,SPlain,FSmall);
    para(24,y+36,432,44,L"고른 그림은 시나리오를 저장할 때 .s14art 파일에 함께 들어갑니다. 받는 사람은 두 파일만 있으면 됩니다.",FTiny,tone::Muted);
    return true;
}
static void set_tactic_art(unsigned id,std::initializer_list<std::pair<unsigned,uint32_t>> values) {
    const sedit::World w=game_world();std::vector<sedit::Op> ops;for(const auto &v:values)if(sedit::read_tactic(w,id,v.first)!=v.second)ops.push_back(sedit::Op{sedit::OpKind::TacticDef,id,v.first,v.second});
    if(!ops.empty() && !live_keyed(ops,tactic_pieces(w,id)))session::say(L"이 그림은 쓸 수 없습니다.");
}
static void art_file_picked(unsigned id,const std::wstring &path) {   // a file of a folder: taken at once, whatever its shape
    const bool writing=m.look_part==LookLetterFile;std::wstring why;const uint32_t n=tactic_art::from_file(path,writing,sedit::tactic_name(game_world(),id).size(),why);
    if(!n) {session::say(why);return;}
    m.look_part=0;if(writing)set_tactic_art(id,{{sedit::TacticFieldLetter,n}});else set_tactic_art(id,{{sedit::TacticFieldCutFace,n}});
    session::say(L"「"+paste::name_of(path)+L"」을 넣었습니다. 시나리오를 저장하면 공유 파일에 함께 들어갑니다.");
}
static void look_picked(unsigned id,int value) {
    const unsigned part=m.look_part,v=static_cast<unsigned>(value);m.look_part=0;
    if(part==LookCutTactic)set_tactic_art(id,{{sedit::TacticFieldCut,v},{sedit::TacticFieldCutFace,0}});
    else if(part==LookLetterTactic && !v)set_tactic_art(id,{{sedit::TacticFieldLetter,sedit::LetterName}});   // the first tile: made from the name
    else if(part==LookLetterTactic && v==id)set_tactic_art(id,{{sedit::TacticFieldLook,0},{sedit::TacticFieldLetter,sedit::LetterLook}});
    else if(part==LookLetterTactic)set_tactic_art(id,{{sedit::TacticFieldLook,v},{sedit::TacticFieldLetter,sedit::LetterLook}});
    else if(part==LookIcon)set_tactic_field(id,sedit::TacticFieldLook,v);
}
#include "scenario_editor_make.inl"
// ---- presses (true = done here)
static void make_open(const sedit::World &w);   // scenario_editor_person_card.inl
static bool people_list_pressed(unsigned lid,int value,unsigned about) {
    if(person_card_row(game_world(),lid,value,about))return true;
    if(lid==LCopyPick) {
        const unsigned c=m.copy_pick,v=static_cast<unsigned>(value);m.copy_pick=CopyNone;
        if(m.make.kind && !m.make.id && (c==CopyNewTrait || c==CopyNewTactic)) {make_from(v,0);return true;}   // map1225-4
        if(c==CopyNewTrait)trait_from(v,true);else if(c==CopyOntoTrait) {if(target(about,AbTrait))trait_from(v,false);}
        else if(c==CopyNewTactic)tactic_from(v,true);else if(c==CopyOntoTactic) {if(target(about,AbTactic))tactic_from(v,false);}
        else if(c==CopyNewPerson)person_from(v);
        return true;
    }
    if(lid==LVoicePick) {
        const unsigned n=target(about,AbPerson),v=static_cast<unsigned>(value);uint8_t *p=n?sedit::person_num(game_world(),n):nullptr;if(!p || !m.voice_pick)return true;
        const bool own=m.voice_pick==2;
        if(!live_person_field(n,own?sedit::FieldOwnVoice:sedit::FieldVoice,v)) {session::say(L"이 값은 바꿀 수 없습니다.");return true;}
        if(!own || v>=sedit::OwnVoiceMin)if(!people::hear(sedit::field<uint8_t>(p,0x14E),own?v:0u))session::say(L"목소리를 바꿨습니다. 앞 소리가 끝나면 「다시 듣기」를 누르세요.");
        return true;
    }
    if(lid==LShelf) {m.shelf_from=value>0 && static_cast<size_t>(value)<=shelf::files.size()?shelf::files[static_cast<size_t>(value)-1].path:std::wstring();m.shelf_open=false;scroll[LLookPick]=0;return true;}   // artmix1226
    if(lid==LLookPick && (about>>24==AbPerson || m.look_part==LookCutShared || m.look_part==LookLetterShared)) {shelf_picked(about,static_cast<unsigned>(value));return true;}
    if(lid==LLookPick) {if(const unsigned n=target(about,AbTactic))look_picked(n,value);return true;}
    if(lid==LPicMany) {photo::many_pressed(about,static_cast<unsigned>(value));return true;}
    if(lid==LPicFiles) {   // audit1226-31
        const unsigned v=static_cast<unsigned>(value);if(about>>24==AbPerson || about>>24==AbFormation) {photo::file_pressed(about,v);return true;}
        if(const unsigned n=target(about,AbTactic))if(v<paste::places.size())art_file_picked(n,paste::places[v]);
        return true;
    }
    if(lid==LGivePick) {give_turn(about,static_cast<unsigned>(value));return true;}
    return false;
}
static bool people_act(unsigned code,ULONGLONG now,unsigned about) {
    if(photo::act(code,about,now))return true;   // audit1226-31
    if(make_act(code,about))return true;   // map1225-4
    const sedit::World w=game_world();if(person_card_act(w,code,about))return true;   // edui1227-1
    const auto field=[&](unsigned f,unsigned v) {if(const unsigned n=target(about,AbPerson))if(!live_person_field(n,f,v))session::say(L"이 값은 바꿀 수 없습니다.");};
    if(code>=ActTextOff && code<ActTextOff+sedit::TextKinds) {const unsigned kind=code-ActTextOff;if(text_starts(kind,about))text_done(kind,about&0xFFFFFFu,L"");return true;}
    if(code>=ActTraitFlag0 && code<=ActTraitFlag4) {if(const unsigned n=target(about,AbTrait))if(uint8_t *t=sedit::trait_at(game_world(),n))set_trait_field(n,sedit::TraitFieldFlags,sedit::read_trait_field(t,sedit::TraitFieldFlags)^(1<<(code-ActTraitFlag0)));return true;}
    if(code==ActBaseTactic) {const unsigned b=target(about,AbBase);m.base_tactic=m.base_tactic==b?0u:b;scroll[LBaseTactic]=0;search[LBaseTactic].clear();return true;}
    if(code==ActTraitsOrder) {if(const unsigned n=target(about,AbPerson))if(order_traits({n}))session::say(L"개성을 황금, 청, 적 순서로 놓았습니다.");return true;}
    if(code>=ActColor0 && code<=ActColor0+3) {if(const unsigned n=target(about,AbTrait))color_trait(n,static_cast<int32_t>(code-ActColor0));return true;}
    if(code>=ActFamily0+1 && code<=ActFamily0+sedit::TacticFamilies) {if(const unsigned n=target(about,AbTactic))set_tactic_field(n,sedit::TacticFieldFamily,code-ActFamily0);return true;}
    if(code>=ActLookPart0 && code<=ActLookPartLast) {
        if(!target(about,AbTactic))return true;
        photo::close();m.look_part=code-ActLookPart0;scroll[LLookPick]=scroll[LFaceGrid]=scroll[LPicFiles]=0;search[LLookPick].clear();search[LFaceGrid].clear();search[LPicFiles].clear();if(photo::files_shown())paste::look_again();
        const unsigned n=target(about,AbTactic);if(m.look_part==LookCutShared || m.look_part==LookLetterShared)shelf_opened(m.look_part==LookCutShared?sedit::tactic_arts()[n].face:sedit::tactic_arts()[n].letter);
        else if(m.look_part==LookCutFace)reveal[LFaceGrid]=sedit::tactic_arts()[n].face;else if(m.look_part)reveal[LLookPick]=m.look_part==LookCutTactic?sedit::tactic_arts()[n].cut:sedit::tactic_looks()[n];
        return true;
    }
    if(code>=ActVoiceKind0 && code<=ActVoiceKindLast) {m.voice_kind=code-ActVoiceKind0;scroll[LVoicePick]=0;return true;}
    if(code>=ActFaceKind0 && code<=ActFaceKindLast) {
        m.face_kind=code-ActFaceKind0;scroll[LFaceGrid]=0;
        if(m.face_kind==5)if(const unsigned n=target(about,AbPerson))if(uint8_t *p=sedit::person_num(w,n))shelf_opened(face_of(p));   // artmix1226
        return true;
    }
    if(code==ActShelfFrom) {m.shelf_open=!m.shelf_open;scroll[LShelf]=0;return true;}
    switch(code) {
    case ActVoiceList:case ActOwnList:if(const unsigned n=target(about,AbPerson)) {m.voice_pick=code==ActOwnList?2:1;scroll[LVoicePick]=0;search[LVoicePick].clear();if(uint8_t *p=sedit::person_num(w,n))reveal[LVoicePick]=sedit::field<uint8_t>(p,code==ActOwnList?0x14F:0x14E);}return true;
    case ActVoiceClose:m.voice_pick=0;return true;
    case ActAllForms:if(const unsigned n=target(about,AbTactic))if(uint8_t *t=sedit::tactic_at(w,n)) {
        std::vector<sedit::Op> ops{sedit::Op{sedit::OpKind::TacticDef,n,sedit::TacticFieldMask,sedit::read_tactic_field(t,sedit::TacticFieldMask)|all_forms(w)}};
        if(!sedit::read_tactic_field(t,sedit::TacticFieldFamily))ops.push_back(sedit::Op{sedit::OpKind::TacticDef,n,sedit::TacticFieldFamily,1});   // a tactic of local704 made from an unused number: 공격
        if(!live_keyed(ops,tactic_pieces(w,n)))session::say(L"원작 확인 함수가 이 값을 받아들이지 않아 쓰지 않았습니다.");
    }return true;
    case ActEasy:m.full_page=false;return true;
    case ActFull:m.full_page=true;return true;
    case ActNewTrait:if(!sedit::free_new_trait(w))session::say(L"빈 개성 칸이 없습니다.");else copy_open(CopyNewTrait);return true;
    case ActTacticBaseToo:m.tactic_base_too=!m.tactic_base_too;return true;
    case ActTacticsAll:case ActTacticsOriginal:case ActTacticsMade:   // traits1227-9: the lists of tactics
        m.tactic_kind=code-ActTacticsAll;scroll[LPicker]=scroll[LCellPick]=scroll[LTactics]=scroll[LCopyPick]=0;if(m.t_kind==TkTactics) {++table_serial;scroll[LTable]=0;}return true;
    case ActNewTactic:if(!sedit::free_tactic(w))session::say(L"빈 전법 칸이 없습니다.");else copy_open(CopyNewTactic);return true;
    case ActNewPerson:if(!sedit::free_new_person(w))session::say(L"빈 무장 칸이 없습니다.");else if(new_ui)make_open(w);else copy_open(CopyNewPerson);return true;
    case ActCopyOnto:if(about>>24==AbTrait)copy_open(CopyOntoTrait);else if(target(about,AbTactic))copy_open(CopyOntoTactic);return true;
    case ActCopyClose:m.copy_pick=CopyNone;m.tactic_base_too=false;if(m.make.kind && !m.make.id)make_close();return true;
    case ActLookPick:if(target(about,AbTactic)) {photo::close();m.look_pick=true;m.look_part=0;}return true;
    case ActCutOwn:if(const unsigned n=target(about,AbTactic))set_tactic_art(n,{{sedit::TacticFieldCut,0},{sedit::TacticFieldCutFace,0}});return true;
    case ActLetterName:if(const unsigned n=target(about,AbTactic))set_tactic_art(n,{{sedit::TacticFieldLetter,sedit::LetterName}});return true;
    case ActLetterOwn:if(const unsigned n=target(about,AbTactic))if(sedit::drawn_as(n))set_tactic_art(n,{{sedit::TacticFieldLook,0},{sedit::TacticFieldLetter,sedit::LetterLook}});return true;
    case ActArtFolder:tactic_art::open_folder();paste::from_downloads=0;paste::look_again();session::say(L"그림 폴더를 열었습니다. 창이 게임 뒤에 있을 수 있습니다. 그림을 넣으면 「그림 폴더」에 저절로 나옵니다.");return true;
    case ActLookClose:photo::close();m.look_pick=false;return true;
    case ActSiegeTactic:case ActFieldTactic:if(const unsigned n=target(about,AbTactic))set_tactic_field(n,sedit::TacticFieldSiege,code==ActSiegeTactic);return true;
    case ActAbility1:case ActAbility2:if(const unsigned n=target(about,AbTactic))set_tactic_field(n,sedit::TacticFieldAbility,code==ActAbility1?1:2);return true;
    case ActIdFace:m.id_page=0;return true;
    case ActIdVoice:m.id_page=1;return true;
    case ActFaceGrid:if(const unsigned n=target(about,AbPerson)) {photo::close();m.face_pick=true;scroll[LFaceGrid]=0;search[LFaceGrid].clear();if(uint8_t *p=sedit::person_num(w,n)) {reveal[LFaceGrid]=static_cast<int>(face_of(p));if(m.face_kind==5)shelf_opened(face_of(p));}}return true;
    case ActFaceGridClose:photo::close();m.face_pick=false;m.voice_pick=0;return true;
    case ActMale:field(sedit::FieldGender,0);return true;
    case ActFemale:field(sedit::FieldGender,1);return true;
    case ActDeath0:field(sedit::FieldCause,0);return true;
    case ActDeath1:field(sedit::FieldCause,1);return true;
    case ActHear:case ActHearOwn:
        if(const unsigned n=target(about,AbPerson))if(uint8_t *p=sedit::person_num(w,n))if(!people::hear(sedit::field<uint8_t>(p,0x14E),code==ActHearOwn?sedit::field<uint8_t>(p,0x14F):0u))session::say(L"지금은 소리가 나지 않습니다. 앞 소리가 끝난 뒤 다시 누르세요.");
        return true;
    case ActDropThing: {
        const AboutKind kind=static_cast<AboutKind>(about>>24);if((kind!=AbTrait && kind!=AbTactic && kind!=AbPerson) || !(about&0xFFFFFFu))return true;
        if(now<m.drop_armed && m.drop_for==about) {m.drop_armed=0;drop_thing(kind,about&0xFFFFFFu);}
        else {m.drop_armed=now+4000;m.drop_for=about;session::say(L"한 번 더 누르면 지웁니다.");}
        return true;
    }
    default:return false;
    }
}
static bool people_press(const Event &e,ULONGLONG now) {
    if(e.id==HPhoto) {if(e.about==photo::now.about) {photo::hold(e.arg);m.slide=SlidePhoto;slide_follow();}return true;}   // audit1226-31
    if(e.id==HGuest) {guest_press(e.arg);return true;}   // edui1227-34
    if(e.id==HFaceCell) {
        if(e.about>>24==AbTactic) {if(const unsigned t=target(e.about,AbTactic)) {m.look_part=0;set_tactic_art(t,{{sedit::TacticFieldCutFace,e.arg}});}}
        else if(const unsigned n=target(e.about,AbPerson))if(live_person_field(n,sedit::FieldFace,e.arg))session::say(L"얼굴을 바꿨습니다. 마음에 들면 「닫기」를 누르세요.");
        const std::wstring short_of=share::sizes_missing(e.arg);   // artmix1226: it would come out as another face in the game, and not go into the shared file at all
        if(!short_of.empty())session::say(L"신무장 그림 "+std::to_wstring(e.arg-faces_read::OwnFace)+L"번은 「"+short_of+L"」 그림이 없습니다. 게임에서 다른 얼굴로 나오고 공유 파일에도 담기지 않습니다. 「무장 CG 추가 툴」에서 대·중·소를 모두 넣으세요.");
        return true;
    }
    if(e.id==HPick && (e.arg==0x182 || e.arg==0x187)) {if(const unsigned n=target(e.about,AbTrait))set_trait_field(n,e.arg-0x180,e.arg==0x182?1:0);return true;}   // × : 그냥 일반 부대 / 효과 없음
    if(e.id==HPick && e.arg==0x281) {if(const unsigned n=target(e.about,AbTactic))set_tactic_field(n,1,0);return true;}
    if(e.id==HAct)return people_act(e.arg,now,e.about);
    return false;
}
static bool people_escape() {   // Esc closes what lies on top
    if(m.card_pick) {m.card_pick=0;return true;}   // edui1227-1: the list open on the card or while one is being made
    if(m.item_pick) {m.item_pick=0;return true;}   // map1225-6
    if(make_escape())return true;   // map1225-4
    if(m.give) {if(m.give_full)m.give_full=0;else m.give=0;return true;}
    if(m.copy_pick==CopyGuests && guest_close())return true;   // edui1227-34: from his officers to the scenarios first
    if(m.copy_pick) {m.copy_pick=CopyNone;return true;}
    if((m.look_pick || m.face_pick) && photo::escape())return true;   // audit1226-31
    if(m.shelf_open && ((m.look_pick && (m.look_part==LookCutShared || m.look_part==LookLetterShared)) || (m.face_pick && m.face_kind==5))) {m.shelf_open=false;return true;}   // artmix1226
    if(m.look_pick && m.look_part) {m.look_part=0;return true;}
    if(m.look_pick) {m.look_pick=false;return true;}
    if(m.voice_pick) {m.voice_pick=0;return true;}
    if(m.face_pick) {m.face_pick=false;m.voice_pick=0;return true;}
    return false;
}
