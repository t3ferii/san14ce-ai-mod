// The pages of the formations (ships1226, user 2026-12-26 「원작 수군진형 + 추가한 수군진형 모아서 조절할 수 있으면 멋지겠는데?」, 「격류통과 여부도 체크해서」, 「각각 단계에서
// 수상진형을 한개 고를 수 있었으면」, 「세력마다 수군육성 툴팁도 다르게」, 「세력마다 무장마다 그 번호를 확장표로 대체해서 기존진형을 교체」). Included by scenario_editor_ui.inl.
//   진형 → 육지 진형: the original ones and the player's own, 수군 진형: all seven ships in one table; the one pressed is changed below. 세력 → 배와 수군: the ship of
//   each step and the words of 수군육성; 세력 → 육지 진형: what stands in the place of each formation of the land. 개성 → 이 개성의 배, 이 개성의 진형.
// What they write: FormBase, FormationDef, ShipDef, ForceShip, ForceForm, TraitShip, TraitForm, Text (scenario_form_rules.h), all through live_keyed, so 되돌리기 takes each back.
static void plain_desc(const sedit::World &w,unsigned id);   // scenario_editor_people_pages.inl
constexpr int TraitShipPick=20,TraitFormPick=21,TraitFormFor=30;   // m.trait_pick_field for the open 개성: the list of ships, the places on land, 30 + a place = what stands there
static unsigned ship_value(const sedit::World &w,unsigned ship,unsigned k) {return formations::read(w,ship,k);}
static unsigned ship_def(const sedit::World &w,unsigned ship,unsigned field) {return sedit::read_ship(w,ship,field);}   // as ShipDef has it
static std::wstring reach_words(unsigned reach) {return std::to_wstring(reach+1)+L"칸";}
static std::wstring ship_words(const sedit::World &w,unsigned ship,unsigned kind) {return sedit::ship_text_now(w,ship,kind);}
static std::wstring ship_name(const sedit::World &w,unsigned ship) {   // of any formation
    const std::wstring n=ship_words(w,ship,sedit::TextShipName);return !n.empty()?n:sedit::ship_number(ship)?std::wstring(sedit::ship_word(ship)):sedit::own_form(ship)?L"새 진형 "+std::to_wstring(ship-sedit::FirstOwnForm+1):formation_label(ship);
}
static bool form_here(const sedit::World &w,unsigned n) {return sedit::own_form(n)?sedit::form_there(sedit::form_rules(),n):sedit::formation_at(w,n)!=nullptr;}
static std::wstring mark_words(const sedit::World &w,unsigned mark) {   // whose picture (edui1228-6)
    if(mark>=sedit::PictureFirst)return L"내 그림 "+std::to_wstring(mark);
    if(mark>sedit::MarkOfShape)return std::wstring(sedit::troop_row(mark-sedit::MarkOfShape).name)+L" 모양";
    return mark?ship_name(w,mark)+L" 그림":std::wstring(L"바탕 진형의 그림");
}
static unsigned first_value(const sedit::World &w,unsigned n,unsigned k) {return formations::first(w,n,k);}
static std::wstring ship_line(const sedit::World &w,unsigned ship) {   // what it is good at, for a list
    return L"기동 "+std::to_wstring(ship_value(w,ship,0))+L" 공군 "+std::to_wstring(ship_value(w,ship,1))+L" 방어 "+std::to_wstring(ship_value(w,ship,4))+L" 사거리 "+std::to_wstring(ship_def(w,ship,sedit::ShipFieldReach)+1)+(ship_def(w,ship,sedit::ShipFieldRapid)?L" · 격류":L"");
}
static std::wstring navy_text(const sedit::World &w,unsigned f) {   // what 수군육성 says for this force now
    const sedit::Op *o=edit::current.find_keyed(sedit::OpKind::Text,f,sedit::TextNavyDesc);
    const std::wstring s=sedit::navy_words(w,f,o?sedit::text_of(o->c):std::wstring());return s.empty()?sedit::policy_desc(w,sedit::NavyPolicy):s;
}
static bool officer_has(uint8_t *p,unsigned trait) {const sedit::TraitRow v=sedit::trait_row(p);return std::find(v.begin(),v.end(),trait)!=v.end();}
static void draw_mark(unsigned ship,double x,double y,double size) {   // the picture of a new ship (부대 정보, 부대 깃발)
    static std::vector<uint8_t> px;if(px.empty() && !face_files::inflate_zlib(reinterpret_cast<const std::uint8_t *>(ship_marks::kData),ship_marks::kPacked,px,ship_marks::kBytes))px.assign(1,0);
    const int x0=gfx::XP(x),y0=gfx::Y(y),n=gfx::X(size),from=static_cast<int>(ship-sedit::FirstNewShip)*48;if(px.size()!=ship_marks::kBytes || n<=0)return;
    for(int j=0;j<n;++j)for(int i=0;i<n;++i) {
        const int tx=x0+i,ty=y0+j;if(tx<0 || ty<0 || tx>=gfx::width || ty>=gfx::height)continue;
        const int u0=i*48/n,v0=j*48/n,u1=std::max(u0+1,(i+1)*48/n),v1=std::max(v0+1,(j+1)*48/n);unsigned grey=0,alpha=0,k=0;
        for(int v=v0;v<v1 && v<48;++v)for(int u=u0;u<u1 && u<48;++u) {const uint8_t *p=&px[(static_cast<size_t>(v)*ship_marks::kW+static_cast<size_t>(from+u))*2];grey+=p[0]*p[1];alpha+=p[1];++k;}
        if(!k || !alpha)continue;
        const uint8_t g=static_cast<uint8_t>(grey/alpha);uint32_t &to=gfx::bits[static_cast<size_t>(ty)*static_cast<size_t>(gfx::width)+static_cast<size_t>(tx)];to=gfx::mix(to&0xFFFFFFu,rgb24(g,g,g),alpha/k);
    }
}
static bool draw_form_mark(const sedit::World &w,unsigned mark,double x,double y,double size);static unsigned mark_now(unsigned n);   // edui1228-6: the picture of any formation (scenario_editor_form_screen.inl)
static std::vector<Row> ship_rows(const sedit::World &w,const std::wstring &none,unsigned now) {
    std::vector<Row> rows;{Row r;r.text=none;r.selected=!now;rows.push_back(r);}
    for(unsigned i=0;i<sedit::ShipKinds;++i) {const unsigned n=sedit::ship_at(i);Row r;r.text=ship_name(w,n);r.value=static_cast<int>(n);r.order=n;r.selected=n==now;r.right=ship_line(w,n);rows.push_back(r);}
    return rows;
}
static std::wstring form_line(const sedit::World &w,unsigned n) {   // a formation of the land, for a list
    static const wchar_t *const heads[sedit::FormationFields]={L"기동 ",L"공군 ",L"공성 ",L"파성 ",L"방어 "};
    std::wstring s;for(const unsigned k:{0u,1u,2u,4u})s+=(s.empty()?L"":L" ")+std::wstring(heads[k])+std::to_wstring(ship_value(w,n,k));
    return s;
}
static unsigned form_shape_now(unsigned form);static std::wstring shape_name(unsigned shape);   // scenario_editor_troop_page.inl
static std::vector<Row> form_rows(const sedit::World &w,const std::wstring &none,unsigned place,unsigned now) {   // the player's own first, then the originals
    std::vector<Row> rows;{Row r;r.text=none;r.selected=!now;r.right=form_line(w,place);rows.push_back(r);}
    const auto add=[&](unsigned n) {if(n==place || !form_here(w,n))return;Row r;r.text=ship_name(w,n);if(const unsigned shape=sedit::own_form(n)?form_shape_now(n):0u)r.text+=L" · "+shape_name(shape);r.value=static_cast<int>(n);r.order=n;r.selected=n==now;r.right=form_line(w,n);rows.push_back(r);};
    for(unsigned n=sedit::FirstOwnForm;n<=sedit::LastForm;++n)add(n);
    for(unsigned i=0;i<sedit::LandPlaces;++i)add(sedit::land_at(i));
    return rows;
}
// ---- 진형: 육지 / 수군
static void formation_kinds() {
    const bool sea=sedit::ship_number(m.formation);
    button(24,194,212,32,L"육지 진형",HAct,ActFormLand,true,!sea);button(244,194,212,32,L"수군 진형 (배)",HAct,ActFormSea,true,sea);
}
static const wchar_t *reach_trouble() {   // why a ship of three cells fights over two now; nullptr = it does not
    switch(ships::reach_link()) {
    case 2:return nullptr;
    case 1:return L"사거리 3칸이 지금은 2칸으로 움직입니다. AI 모드의 「숙련 모드 공방 설정」을 켜면 3칸이 됩니다. 다른 모드가 사거리를 바꾸면 2칸 그대로입니다.";
    default:return L"사거리 3칸이 지금은 2칸으로 움직입니다. AI 모드의 편의성 기능이 함께 있어야 3칸이 됩니다.";
    }
}
static bool ship_changed(const sedit::World &w,unsigned ship) {
    bool d=false;for(unsigned k=0;k<sedit::FormationFields;++k)d=d || ship_value(w,ship,k)!=first_value(w,ship,k);
    if(sedit::our_form(ship) || sedit::ship_number(ship))d=d || ship_def(w,ship,sedit::ShipFieldReach)!=fixdefs::ship_first(w,ship,sedit::ShipFieldReach);
    if(sedit::ship_number(ship)) {
        d=d || ship_def(w,ship,sedit::ShipFieldRapid)!=fixdefs::ship_first(w,ship,sedit::ShipFieldRapid);
    }
    if(sedit::ship_number(ship) || sedit::land_place(ship))for(const unsigned t:{sedit::TextShipName,sedit::TextShipShort,sedit::TextShipDesc})d=d || written_by_hand(t,ship);   // edui1228-14
    return d;
}
static unsigned free_form() {for(unsigned n=sedit::FirstOwnForm;n<=sedit::LastForm;++n)if(!sedit::form_there(sedit::form_rules(),n))return n;return 0;}
static void ship_op_done(const std::vector<sedit::Op> &ops,const std::vector<Piece> &pieces,const std::wstring &said);
#include "scenario_editor_troop_page.inl"
static void body_land(const sedit::World &w) {   // user 2026-12-26 「2번으로 해야 육지진형 확장도 편한거아니야?」
    using namespace gfx;
    if(shape_page(w))return;   // troops1227
    label(24,234,300,L"땅에서 쓰는 진형입니다. 누르면 아래에서 고칩니다.");
    unsigned i=0;const auto cell=[&](const std::wstring &t,unsigned hot_id,unsigned arg,bool there,bool now,unsigned face) {button(24+(i%4)*109.0,262+(i/4)*36.0,105,32,t,hot_id,arg,there,now,SPlain,face);++i;};
    for(unsigned k=1;k<=sedit::FormationLearnMax;++k)if(!sedit::ship_number(k)) {const Why why(L"게임 자료에서 이 진형을 찾지 못했습니다.");cell(formation_label(k),HForm,k,sedit::formation_at(w,k)!=nullptr,m.formation==k,FBody);}   // local403: 15..20 are no formations of the land
    {const bool room=free_form()!=0;const Why why(room?L"먼저 바탕이 될 진형을 누르세요.":L"새 진형 100개를 모두 썼습니다. 안 쓰는 새 진형을 지우면 다시 만들 수 있습니다.");cell(L"+ 새 진형",HAct,ActFormNew,room && form_here(w,m.formation),false,FSmall);}
    double y=262+((i+3)/4)*36.0+2;const unsigned n=m.formation;
    {   // up to a hundred of the player's: a list, three at a time (troops1227)
        std::vector<Row> rows;for(unsigned k=sedit::FirstOwnForm;k<=sedit::LastForm;++k)if(form_here(w,k)) {Row r;r.text=ship_name(w,k);r.value=static_cast<int>(k);r.order=k;r.selected=k==n;
            r.right=(form_shape_now(k)?shape_name(form_shape_now(k)):ship_name(w,sedit::form_rules().defs[k].base)+L" 그림");rows.push_back(std::move(r));}
        if(!rows.empty()) {const double h=4+RowH*static_cast<double>(std::min<size_t>(rows.size(),3));if(rows.size()>3)label(344,234,112,L"새 진형 "+std::to_wstring(rows.size())+L"개");list_box(LOwnForms,24,y,432,h,rows);y+=h+6;}
    }
    const bool own=sedit::own_form(n);
    if(!form_here(w,n)) {para(24,y,432,60,L"진형을 고르세요.",FSmall,tone::Muted);return;}
    const About about(AbFormation,n);
    if(own) {
        text_box(24,y,144,32,TfText,sedit::TextShipName,ship_words(w,n,sedit::TextShipName),L"이름 (6자)");text_box(176,y,64,32,TfText,sedit::TextShipShort,ship_words(w,n,sedit::TextShipShort),L"2자");
        {const Why why(L"이미 처음 값입니다.");button(248,y,100,32,L"처음대로",HAct,ActFormationReset,ship_changed(w,n));}button(356,y,100,32,L"지우기",HAct,ActFormDrop,true,false,SDanger);
        long_box(y+36,44,sedit::TextShipDesc,ship_words(w,n,sedit::TextShipDesc),L"설명을 쓰려면 누르세요 (40자).");
        const unsigned reach=ship_def(w,n,sedit::ShipFieldReach);
        const unsigned shape=form_shape_now(n);const bool hv=hovering(HAct,ActFormShape);   // the model beside its name: the picture is pressed too
        fill(24,y+84,116,65,hv?tone::Row:tone::Field);frame(24,y+84,116,65,hv?tone::Gold:tone::GoldDim);if(shape)draw_shape(shape,28,y+86,108,60.75);else text(26,y+84,112,65,L"원작 병사",FSmall,tone::Muted,DT_CENTER);hot(24,y+84,116,65,HAct,ActFormShape);
        pick_box(148,y+84,308,L"부대 모양: "+shape_name(shape),HAct,ActFormShape);
        text(148,y+119,160,30,L"사거리",FSmall,tone::Muted);button(316,y+119,140,30,reach_words(reach),HAct,ActFormReach,true,reach!=0);y+=154;
    } else {
        text(24,y,300,32,L"「"+ship_name(w,n)+L"」",FHead,tone::Title);
        const Why why(L"이미 원래 값입니다.");button(332,y,124,32,L"원래대로",HAct,ActFormationReset,ship_changed(w,n));y+=40;
    }
    for(unsigned k=0;k<sedit::FormationFields;++k,y+=31) {
        const unsigned v=ship_value(w,n,k),o=first_value(w,n,k);
        num_stepper(24,y,sedit::formation_field(k).label,v,1,caps::limit(k),0x600+k,true,52);
        text(246,y,96,28,(own?L"처음 ":L"원래 ")+std::to_wstring(o),FSmall,v!=o?tone::Gold:tone::Muted);text(346,y,110,28,L"최대 "+std::to_wstring(caps::limit(k)),FTiny,tone::Muted,DT_RIGHT);
    }
    y+=3;button(24,y,138,30,L"세력마다 정하기 →",HAct,ActLandForces,true,false,SPlain,FSmall);button(170,y,140,30,L"개성으로 정하기 →",HAct,ActLandTraits,true,false,SPlain,FSmall);button(318,y,138,30,L"상성·방향 →",HAct,ActMatch,true,false,SPlain,FSmall);y+=31;
    if(const wchar_t *why=own && ship_def(w,n,sedit::ShipFieldReach)==sedit::ShipReachMost?reach_trouble():nullptr) {para(24,y,432,BodyBottom-y,why,FTiny,tone::Gold);return;}
    if(const wchar_t *why=own?shape_trouble(form_shape_now(n)):nullptr) {para(24,y,432,BodyBottom-y,why,FTiny,tone::Gold);return;}
    std::wstring hint=own?L"세력이나 개성에 정해야 게임에 나옵니다. 전법과 지형 보너스는 바꾼 자리의 원작 진형을 따릅니다.":
        L"「+ 새 진형」은 지금 고른 진형을 베껴 새 진형을 만듭니다. 새 진형에는 개마무사, 화차 같은 부대 모양을 고를 수 있습니다. 값은 Shift를 누른 채 누르면 10씩 바뀝니다. 이 시나리오와 그 세이브에만 듣습니다.";
    if(!caps::raised())hint+=L" 상한을 올리는 연결이 막혀 원작 상한까지만 쓸 수 있습니다.";
    para(24,y,432,BodyBottom-y,hint,y>780?FTiny:FSmall,tone::Muted);
}
static void body_ships(const sedit::World &w) {
    using namespace gfx;
    text(24,230,432,24,L"물에서 타는 배입니다. 줄을 누르면 아래에서 고칩니다.",FSmall,tone::Muted);
    static const wchar_t *const heads[sedit::FormationFields]={L"기동",L"공군",L"공성",L"파성",L"방어"};
    for(unsigned k=0;k<sedit::FormationFields;++k)text(132+k*42.0,256,40,20,heads[k],FTiny,tone::Muted,DT_CENTER);
    text(344,256,54,20,L"사거리",FTiny,tone::Muted,DT_CENTER);text(402,256,54,20,L"격류",FTiny,tone::Muted,DT_CENTER);
    bool far_ship=false;   // one of them attacks over three cells
    for(unsigned i=0;i<sedit::ShipKinds;++i) {
        const unsigned n=sedit::ship_at(i);const double y=278+i*33.0;const About about(AbFormation,n);const bool here=n==m.formation,hv=hovering(HForm,n);
        fill(24,y,316,31,here?tone::RowSel:hv?tone::RowSel:tone::Row);if(here)frame(24,y,316,31,tone::Gold);
        text(34,y,96,31,ship_name(w,n),FBody,here?tone::Title:sedit::new_ship(n)?tone::AccentHi:tone::Text);
        for(unsigned k=0;k<sedit::FormationFields;++k)text(132+k*42.0,y,40,31,std::to_wstring(ship_value(w,n,k)),FNum,tone::Text,DT_CENTER);
        hot(24,y,316,31,HForm,n);if(here)chosen_spot(HForm,n);
        const unsigned reach=ship_def(w,n,sedit::ShipFieldReach);const bool rapid=ship_def(w,n,sedit::ShipFieldRapid)!=0;far_ship=far_ship || reach==sedit::ShipReachMost;
        button(344,y,54,31,reach_words(reach),HAct,ActShipReach0+i,true,reach!=0,SPlain,FTiny);button(402,y,54,31,rapid?L"통과":L"막힘",HAct,ActShipRapid0+i,true,rapid,SPlain,FTiny);
    }
    const unsigned n=m.formation;const About about(AbFormation,n);
    fill(24,516,432,1,tone::GoldDim);
    double x=24;{fill(24,524,40,40,tone::Field);draw_form_mark(w,mark_now(n),24,524,40);x=72;}
    text_box(x,528,314-x-70,32,TfText,sedit::TextShipName,ship_words(w,n,sedit::TextShipName),L"이름 (6자)");text_box(252,528,72,32,TfText,sedit::TextShipShort,ship_words(w,n,sedit::TextShipShort),L"2자");
    {const Why why(L"이미 처음 값입니다.");button(332,528,124,32,L"처음대로",HAct,ActFormationReset,ship_changed(w,n));}
    long_box(570,44,sedit::TextShipDesc,ship_words(w,n,sedit::TextShipDesc),L"설명을 쓰려면 누르세요 (40자).");
    for(unsigned k=0;k<sedit::FormationFields;++k) {
        const double y=622+k*31.0;const unsigned v=ship_value(w,n,k),o=first_value(w,n,k);
        num_stepper(24,y,heads[k],v,1,caps::limit(k),0x600+k,true,52);
        text(246,y,96,28,L"처음 "+std::to_wstring(o),FSmall,v!=o?tone::Gold:tone::Muted);text(346,y,110,28,L"최대 "+std::to_wstring(caps::limit(k)),FTiny,tone::Muted,DT_RIGHT);
    }
    button(24,780,138,30,L"세력마다 정하기 →",HAct,ActShipForces,true,false,SPlain,FSmall);button(170,780,140,30,L"개성으로 정하기 →",HAct,ActShipTraits,true,false,SPlain,FSmall);button(318,780,138,30,L"상성·방향 →",HAct,ActMatch,true,false,SPlain,FSmall);
    if(const wchar_t *why=far_ship?reach_trouble():nullptr)para(24,814,432,44,why,FTiny,tone::Gold);
    else para(24,814,432,44,L"사거리: 몇 칸 떨어진 적까지 공격하는지입니다(원작 누선 2칸). 격류: 물살이 센 곳을 지나갑니다. 이 시나리오와 그 세이브에만 듣습니다.",FTiny,tone::Muted);
}
static void ship_op_done(const std::vector<sedit::Op> &ops,const std::vector<Piece> &pieces,const std::wstring &said) {
    session::say(live_keyed(ops,pieces)?said:std::wstring(L"진형을 게임에 연결하지 못해 바꿀 수 없습니다. 다른 모드가 같은 자리를 쓰고 있을 수 있습니다."));
}
static std::vector<Piece> form_pieces(const sedit::World &w,unsigned n) {   // the bytes of the game's row an edit of it writes; none for one of ours
    std::vector<Piece> v;uint8_t *f=sedit::our_form(n)?nullptr:sedit::formation_at(w,n);if(!f)return v;
    if(!sedit::ship_number(n))v.push_back(Piece{f+sedit::ShipRowFrom,sedit::FormTextBytes});   // edui1228-14
    v.push_back(sedit::ship_number(n)?Piece{f+sedit::ShipRowFrom,sedit::ShipRowCodes-sedit::ShipRowFrom}:
        Piece{f+sedit::formation_field(0).offset,sedit::formation_field(sedit::FormationFields-1).offset+1u-sedit::formation_field(0).offset});
    if(uint8_t *c=formations::codes(f))v.push_back(Piece{c,0x20});
    return v;
}
static void reset_ship(unsigned n) {
    const sedit::World w=game_world();if(!form_here(w,n))return;
    std::vector<sedit::Op> ops;using K=sedit::OpKind;const bool ship=sedit::ship_number(n);
    for(unsigned k=0;k<sedit::FormationFields;++k)if(ship_value(w,n,k)!=first_value(w,n,k))ops.push_back(sedit::Op{K::FormationDef,n,k,first_value(w,n,k)});
    for(unsigned k=0;k<sedit::ShipFields;++k)if((ship || (sedit::own_form(n) && k==sedit::ShipFieldReach)) && ship_def(w,n,k)!=fixdefs::ship_first(w,n,k))ops.push_back(sedit::Op{K::ShipDef,n,k,fixdefs::ship_first(w,n,k)});
    if(ship || sedit::land_place(n))for(const unsigned t:{sedit::TextShipName,sedit::TextShipShort,sedit::TextShipDesc})if(written_by_hand(t,n))ops.push_back(sedit::Op{K::Text,n,t,sedit::intern_text(L"")});
    if(!ops.empty())ship_op_done(ops,form_pieces(w,n),L"「"+ship_name(w,n)+L"」을(를) 처음 값으로 돌렸습니다.");
}
// ---- the player's own formations of the land: a copy of the chosen one under a number of ours. Everything it is goes into the edits, so an old file never lacks a value.
static void new_form() {
    const sedit::World w=game_world();const unsigned id=free_form(),from=m.formation;
    if(!id) {session::say(L"새 진형은 백 개까지 만들 수 있습니다.");return;}
    if(sedit::ship_number(from) || !form_here(w,from))return;
    const unsigned base=sedit::own_form(from)?sedit::form_rules().defs[from].base:from;using K=sedit::OpKind;
    std::vector<sedit::Op> ops{sedit::Op{K::FormBase,id,0,base},sedit::Op{K::FormBase,id,sedit::FormBaseShape,form_shape_now(from)},
        sedit::Op{K::FormBase,id,sedit::FormBaseMark,sedit::own_form(from)?sedit::form_rules().defs[from].mark:0u}};   // the shape and the picture always: a number that was taken away once may have them
    for(unsigned k=0;k<sedit::FormationFields;++k)ops.push_back(sedit::Op{K::FormationDef,id,k,std::max(1u,ship_value(w,from,k))});
    ops.push_back(sedit::Op{K::ShipDef,id,sedit::ShipFieldReach,ship_def(w,from,sedit::ShipFieldReach)});
    const std::wstring was=ship_name(w,from),short_was=ship_words(w,from,sedit::TextShipShort);
    ops.push_back(sedit::Op{K::Text,id,sedit::TextShipName,sedit::intern_text((L"새 "+was).substr(0,sedit::ShipNameChars))});
    ops.push_back(sedit::Op{K::Text,id,sedit::TextShipShort,sedit::intern_text((L"새"+(short_was.empty()?was:short_was)).substr(0,sedit::ShipShortChars))});
    ops.push_back(sedit::Op{K::Text,id,sedit::TextShipDesc,sedit::intern_text(ship_words(w,from,sedit::TextShipDesc).substr(0,sedit::ShipDescChars))});
    for(unsigned k=1;k<=sedit::LastForm;++k)for(uint32_t q=0;q<sedit::MatchKinds;++q) {   // what it does and what is done to it, the source against itself among them
        const unsigned hits=sedit::match_value(sedit::form_rules(),from,k,q),takes=sedit::match_value(sedit::form_rules(),k,from,q);
        if(hits!=sedit::match_first(q))ops.push_back(sedit::Op{K::FormMatch,id,sedit::match_b(k,q),hits});
        if(takes!=sedit::match_first(q))ops.push_back(sedit::Op{K::FormMatch,k,sedit::match_b(id,q),takes});
        if(k==from && hits!=sedit::match_first(q))ops.push_back(sedit::Op{K::FormMatch,id,sedit::match_b(id,q),hits});
    }
    for(uint32_t q=0;q<sedit::FrontParts;++q)if(const unsigned v=sedit::front_value(sedit::form_rules(),from,q))ops.push_back(sedit::Op{K::FormFacing,id,q,v});
    if(!live_keyed(ops,{})) {ship_op_done(ops,{},L"");return;}
    m.formation=id;reveal[LOwnForms]=static_cast<int>(id);session::say(L"「"+was+L"」을(를) 베껴 새 진형을 만들었습니다. 이름, 모양, 능력을 고친 뒤 세력이나 개성에 정하세요.");
}
static std::vector<sedit::Op> match_plain_all(unsigned n);static std::vector<sedit::Op> face_plain(unsigned n);
static void drop_form(unsigned id) {   // with the places it stands in; nothing of its number stays among the edits: those lines would go into another scenario as edits of the one that has the number there
    const sedit::World w=game_world();if(!sedit::own_form(id) || !form_here(w,id))return;
    const sedit::FormRules &r=sedit::form_rules();const std::wstring name=ship_name(w,id);const unsigned base=r.defs[id].base;
    edit::Undo u;u.raw.reset(new snap::Shot);snap::take(w,*u.raw);u.bundle=true;u.all_ops=edit::current.ops;std::vector<unsigned> traits;
    for(unsigned t=1;t<=sedit::LastTrait;++t) {   // the sentence of a trait says what stands in its places
        bool has=false;for(unsigned p=1;p<sedit::FormPlaces;++p)has=has || r.trait_land[t][p]==id;
        if(uint8_t *row=has?sedit::trait_at(w,t):nullptr) {snap::add(*u.raw,row+sedit::off::TraitName,0,0xB0);if(sedit::settled_trait(t))traits.push_back(t);}
    }
    end_stroke();std::vector<sedit::Op> &ops=edit::current.ops;
    ops.erase(std::remove_if(ops.begin(),ops.end(),[&](const sedit::Op &o) {return sedit::names_number(o,sedit::NumberForm,id);}),ops.end());tables_follow(w);
    for(const unsigned t:traits)plain_desc(w,t);
    edit::undo.push_back(std::move(u));++edit::dirty;if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    editor_log("scenario_editor_drop",sedit::NumberForm<<8,id);
    m.formation=base;session::say(L"「"+name+L"」을(를) 지웠습니다. 이 진형을 쓰던 자리는 원작 진형으로 돌아갑니다. 「되돌리기」로 되살립니다.");
}
// ---- 진형 상성 (traits1227-2, user 2026-12-27 「A진형이 B진형에게 데미지 %증감 . 또는 고정데미지 감소. 고정데미지 추가 같이」): what the chosen formation does to each of the others, or takes from it.
// Both are the same table read the two ways round: attacker, defender. The number of a stepper says the pair whole, so nothing typed lands on another line.
constexpr unsigned MatchArg=0x4000;   // + (the other formation << 3) + (the chosen one is hit: 4) + MatchShare .. MatchLess
struct MatchPair {unsigned a,d;};
static MatchPair match_pair(unsigned n,unsigned other,bool takes) {return takes?MatchPair{other,n}:MatchPair{n,other};}
static std::wstring match_line(unsigned a,unsigned d) {
    const sedit::FormRules &r=sedit::form_rules();const unsigned share=sedit::match_value(r,a,d,sedit::MatchShare),more=sedit::match_value(r,a,d,sedit::MatchMore),less=sedit::match_value(r,a,d,sedit::MatchLess);std::wstring s;
    if(share!=sedit::MatchPlain)s=std::to_wstring(share)+L"%";
    if(more)s+=(s.empty()?L"+":L" +")+std::to_wstring(more)+L"명";
    if(less)s+=(s.empty()?L"−":L" −")+std::to_wstring(less)+L"명";
    return s;
}
static std::vector<unsigned> match_others(const sedit::World &w) {   // 육지, 새 진형, 배
    std::vector<unsigned> v;for(unsigned i=0;i<sedit::LandPlaces;++i)v.push_back(sedit::land_at(i));
    for(unsigned n=sedit::FirstOwnForm;n<=sedit::LastForm;++n)v.push_back(n);for(unsigned i=0;i<sedit::ShipKinds;++i)v.push_back(sedit::ship_at(i));
    v.erase(std::remove_if(v.begin(),v.end(),[&](unsigned n){return !form_here(w,n);}),v.end());return v;
}
static std::vector<sedit::Op> match_plain(unsigned a,unsigned d) {   // the ops that make one pair the original's again
    std::vector<sedit::Op> ops;for(uint32_t k=0;k<sedit::MatchKinds;++k)if(sedit::match_value(sedit::form_rules(),a,d,k)!=sedit::match_first(k))ops.push_back(sedit::Op{sedit::OpKind::FormMatch,a,sedit::match_b(d,k),sedit::match_first(k)});
    return ops;
}
static std::vector<sedit::Op> match_plain_all(unsigned n) {   // both ways, those with formations that are gone too
    std::vector<sedit::Op> ops;const auto add=[&](unsigned a,unsigned d) {for(const sedit::Op &o:match_plain(a,d))ops.push_back(o);};
    for(unsigned k=1;k<=sedit::LastForm;++k) {add(n,k);if(k!=n)add(k,n);}
    return ops;
}
static void step_match(unsigned code,int d,unsigned n) {
    const sedit::World w=game_world();const unsigned other=code>>3,kind=code&3u;if(kind>=sedit::MatchKinds || !form_here(w,n) || !form_here(w,other))return;
    const MatchPair p=match_pair(n,other,(code&4u)!=0);const int now=static_cast<int>(sedit::match_value(sedit::form_rules(),p.a,p.d,kind)),v=std::max(0,std::min(static_cast<int>(sedit::match_most(kind)),pick(now+d)));
    if(v!=now)ship_op_done({sedit::Op{sedit::OpKind::FormMatch,p.a,sedit::match_b(p.d,kind),static_cast<uint32_t>(v)}},{},L"「"+ship_name(w,p.a)+L"」이(가) 「"+ship_name(w,p.d)+L"」을(를) 칠 때의 피해를 바꿨습니다.");
}
// ---- 앞·옆·뒤 (facing1228): the 36 cells around a troop that looks up. A tool is chosen, then cells are pressed; only what differs from the original is written (edui1228-11).
constexpr unsigned FaceArg=0x4400;   // + FrontSide, FrontRear
static int face_reach(unsigned n) {return static_cast<int>(ship_def(game_world(),n,sedit::ShipFieldReach))+1;}   // cells, as the scenario has it now
static const facing::Rule *face_rule(unsigned n,facing::Own &o) {return sedit::front_rule(sedit::form_rules(),n,face_reach(n),o);}
static std::vector<sedit::Op> face_plain(unsigned n) {   // the ops that make the formation the original's again
    std::vector<sedit::Op> ops;for(uint32_t q=0;q<sedit::FrontParts;++q)if(sedit::front_value(sedit::form_rules(),n,q))ops.push_back(sedit::Op{sedit::OpKind::FormFacing,n,q,0});
    return ops;
}
static std::vector<sedit::Op> face_table(unsigned n) {   // 「추천값」: the mod's own table of its base, as far as it is not said yet
    std::vector<sedit::Op> ops;const sedit::FormRules &r=sedit::form_rules();
    facing::recommend(sedit::front_base(r,n),face_reach(n),[&](unsigned part,unsigned v) {if(v!=sedit::front_value(r,n,part))ops.push_back(sedit::Op{sedit::OpKind::FormFacing,n,part,v});});
    return ops;
}
static std::vector<unsigned> face_untold() {   // the formations nothing is said about and whose table is not the original's; one that has values keeps them
    std::vector<unsigned> v;for(const unsigned n:match_others(game_world()))if(face_plain(n).empty() && !face_table(n).empty())v.push_back(n);
    return v;
}
static bool face_told() {for(unsigned n=1;n<=sedit::LastForm;++n)for(uint32_t q=0;q<sedit::FrontParts;++q)if(sedit::front_value(sedit::form_rules(),n,q))return true;return false;}
static std::wstring face_line(unsigned n) {
    facing::Own o;const facing::Rule *r=face_rule(n,o);if(!r || o.plain)return L"원작과 같음";
    int hits=0;for(int i=0;i<facing::CellsAround;++i)hits+=r->attack[i]=='1';
    return L"공격 "+std::to_wstring(hits)+L"칸 · 옆 "+std::to_wstring(r->side)+L"% · 뒤 "+std::to_wstring(r->rear)+L"%";
}
static int mirror_cell(int i) {const int ring=i<6?1:i<18?2:3,at=i-facing::slot(ring,0);return facing::slot(ring,facing::wrap(-at,6*ring));}   // left and right of the line it looks along
static void step_face(unsigned part,int d,unsigned n) {
    const sedit::World w=game_world();facing::Own o;const facing::Rule *r=part<sedit::FrontCell && form_here(w,n)?face_rule(n,o):nullptr;if(!r)return;
    const int now=part==sedit::FrontSide?r->side:r->rear;
    const int v=std::max(1,std::min(static_cast<int>(facing::ShareMost),pick(now+d)));if(v==now)return;
    ship_op_done({sedit::Op{sedit::OpKind::FormFacing,n,part,static_cast<uint32_t>(v==100?0:v)}},{},L"「"+ship_name(w,n)+(part==sedit::FrontSide?L"」이(가) 옆에서 맞을 때의 피해를 ":L"」이(가) 뒤에서 맞을 때의 피해를 ")+std::to_wstring(v)+L"%로 정했습니다.");
}
static void press_face(int cell,unsigned n) {
    const sedit::World w=game_world();facing::Own o;const facing::Rule *r=form_here(w,n)?face_rule(n,o):nullptr;if(!r || cell<0 || cell>=facing::CellsAround)return;
    const facing::Rule *first=facing::rule_of(sedit::front_base(sedit::form_rules(),n));const bool hit=r->attack[cell]=='1';const char zone=m.face_tool==1?'f':m.face_tool==2?'s':'r';
    const int cells[2]={cell,mirror_cell(cell)},count=m.face_mirror && cells[1]!=cell?2:1;std::vector<sedit::Op> ops;const int own=face_reach(n);
    if(!m.face_tool && cell==facing::AheadCell) {session::say(L"바로 앞 칸은 끌 수 없습니다. 붙은 적은 늘 공격합니다.");return;}
    for(int k=0;k<count;++k) {
        const int i=cells[k];const bool attack=m.face_tool?r->attack[i]=='1':!hit;const char z=m.face_tool?zone:r->zone[i];
        const uint32_t to=attack==(facing::ring_of(i)<=own) && z==first->zone[i]?0u:facing::cell_code(attack,z);
        if(to!=sedit::front_value(sedit::form_rules(),n,sedit::FrontCell+static_cast<unsigned>(i)))ops.push_back(sedit::Op{sedit::OpKind::FormFacing,n,sedit::FrontCell+static_cast<uint32_t>(i),to});
    }
    if(ops.empty()) {session::say(L"이 칸은 이미 그렇게 되어 있습니다.");return;}
    ship_op_done(ops,{},L"「"+ship_name(w,n)+(m.face_tool?L"」의 앞·옆·뒤를 바꿨습니다.":hit?L"」이(가) 이 칸을 공격하지 않습니다.":L"」이(가) 이 칸을 공격합니다."));
}
static void hexagon(double cx,double cy,double r,uint32_t c) {   // flat at its top, as the cells of the map
    using namespace gfx;const int x=XP(cx),y=Y(cy),half=X(r*0.8660254);if(half<1)return;
    for(int dy=-half;dy<=half;++dy) {const int wide=static_cast<int>(X(r)*(1.0-0.5*std::abs(dy)/half)+0.5);fill_dev(x-wide,y+dy,x+wide,y+dy+1,c);}
}
static void body_face(unsigned n) {
    using namespace gfx;facing::Own o;const facing::Rule *r=face_rule(n,o);
    if(!r) {para(24,270,432,40,L"이 진형에는 앞·옆·뒤가 없습니다.",FSmall,tone::Muted);return;}
    para(24,270,432,40,L"부대가 위쪽을 볼 때의 모습입니다. 도구를 고르고 칸을 누르세요. 밝은 칸의 적만 공격합니다.",FSmall,tone::Muted);
    static const wchar_t *const tools[4]={L"공격할 칸",L"앞으로",L"옆으로",L"뒤로"};
    for(unsigned k=0;k<4;++k)button(grid_x(4,k),314,grid_w(4),32,tools[k],HAct,ActFaceTool0+k,true,m.face_tool==k,SPlain,FSmall);
    static constexpr uint32_t on[3]={rgb24(0x5F,0xC0,0x72),rgb24(0xF0,0xB4,0x3C),rgb24(0x6C,0xA8,0xF4)},off[3]={rgb24(0x25,0x40,0x2C),rgb24(0x48,0x3A,0x1E),rgb24(0x1A,0x30,0x58)};   // the rear is blue, as on the map (user 2026-12-28)
    static const wchar_t *const names[3]={L"앞",L"옆",L"뒤"};
    constexpr double R=24,High=R*1.7320508,Cx=240,Cy=502;static constexpr int dq[6]={0,1,1,0,-1,-1},dr[6]={-1,0,1,1,0,-1};
    hexagon(Cx,Cy,R-1.5,tone::Gold);text(Cx-R,Cy-16,R*2,32,L"▲",FBody,tone::GoInk,DT_CENTER);
    for(int ring=1;ring<=facing::Rings;++ring) {
        int q=0,row=-ring;
        for(int i=0;i<6*ring;++i) {
            const int cell=facing::slot(ring,i);const double x=Cx+q*1.5*R,y=Cy+(row-q*0.5)*High;const unsigned z=r->zone[cell]=='s'?1u:r->zone[cell]=='r'?2u:0u;const bool hit=r->attack[cell]=='1',hv=hovering(HAct,ActFaceCell0+static_cast<unsigned>(cell));
            if(hv || hit)hexagon(x,y,R-0.5,hv?tone::White:tone::Title);
            hexagon(x,y,R-(hv || hit?3.0:1.5),hit?on[z]:off[z]);text(x-R*0.7,y-14,R*1.4,28,names[z],FSmall,hit?tone::GoInk:tone::Muted,DT_CENTER);
            hot(x-R*0.72,y-High*0.48,R*1.44,High*0.96,HAct,ActFaceCell0+static_cast<unsigned>(cell));
            const int side=(i/ring+2)%6;q+=dq[side];row+=dr[side];
        }
    }
    static const wchar_t *const heads[2]={L"옆에서 맞으면",L"뒤에서 맞으면"};
    for(unsigned k=0;k<2;++k) {
        const unsigned v=k?r->rear:r->side;const double y=660+k*32.0;
        num_stepper(24,y,heads[k],v,1,facing::ShareMost,FaceArg+k,true,110);text(306,y,150,28,L"% (원작 100)",FSmall,v!=100?tone::Gold:tone::Muted);
    }
    text(24,726,432,24,L"보기: 앞에서 300명이 줄 때 옆은 "+std::to_wstring(facing::hurt(300,r->side,0))+L"명, 뒤는 "+std::to_wstring(facing::hurt(300,r->rear,0))+L"명이 줍니다.",FSmall,tone::Text);
    button(24,754,212,28,m.face_mirror?L"좌우 같이 고치기: 켬":L"좌우 같이 고치기: 끔",HAct,ActFaceMirror,true,m.face_mirror,SPlain,FSmall);
    {const Why why(L"이미 원작과 같습니다.");button(244,754,212,28,L"이 진형 원작과 같게",HAct,ActFacePlain,!face_plain(n).empty(),false,SPlain,FSmall);}
    {const Why why(L"이미 추천값입니다.");button(grid_x(3,0),784,grid_w(3),28,L"추천값 넣기",HAct,ActFaceTable,!face_table(n).empty(),false,SPlain,FSmall);}
    {const Why why(L"값을 정하지 않은 진형이 없습니다.");button(grid_x(3,1),784,grid_w(3),28,L"모두 추천값",HAct,ActFaceTableAll,!face_untold().empty(),false,SPlain,FSmall);}
    {const Why why(L"모든 진형이 이미 원작과 같습니다.");button(grid_x(3,2),784,grid_w(3),28,L"모두 원작과 같게",HAct,ActFacePlainAll,face_told(),false,SPlain,FSmall);}
    if(!facing::works())para(24,814,432,44,L"다른 모드가 전투 자리를 쓰고 있어, 지금은 앞·옆·뒤가 게임에 듣지 않습니다. 고친 값은 시나리오에 그대로 남습니다.",FTiny,tone::Gold);
    else para(24,814,432,44,o.plain?L"지금은 원작과 똑같이 싸웁니다. 칸이나 피해를 바꾸면 이 시나리오와 그 세이브에서 이 진형만 달라집니다.":L"부대끼리의 보통 공격에만 듣습니다. 옆·뒤 피해를 먼저, 상성을 그다음에 셈합니다. 이 시나리오와 그 세이브에만 듣습니다.",FTiny,tone::Muted);
}
static void body_match(const sedit::World &w) {
    using namespace gfx;const unsigned n=m.formation;const About about(AbFormation,n);const std::wstring name=ship_name(w,n);
    text(24,194,340,32,L"「"+name+L"」 상성·방향",FHead,tone::Title);button(376,194,80,32,L"뒤로",HAct,ActMatchBack);
    button(grid_x(3,0),232,grid_w(3),32,L"공격할 때",HAct,ActMatchHits,true,!m.match_face && !m.match_takes);button(grid_x(3,1),232,grid_w(3),32,L"공격받을 때",HAct,ActMatchTakes,true,!m.match_face && m.match_takes);
    button(grid_x(3,2),232,grid_w(3),32,L"앞·옆·뒤",HAct,ActMatchFace,true,m.match_face);
    if(m.match_face) {body_face(n);return;}
    para(24,270,432,40,m.match_takes?L"아래 진형의 부대가 「"+name+L"」 부대를 칠 때 입히는 피해입니다. 줄을 누르면 밑에서 고칩니다.":L"「"+name+L"」 부대가 아래 진형의 부대를 칠 때 입히는 피해입니다. 줄을 누르면 밑에서 고칩니다.",FSmall,tone::Muted);
    const std::vector<unsigned> all=match_others(w);if(std::find(all.begin(),all.end(),m.match_with)==all.end())m.match_with=all.empty()?0:all[0];
    std::vector<Row> rows;for(const unsigned k:all) {const MatchPair p=match_pair(n,k,m.match_takes);Row r;r.text=ship_name(w,k);r.value=static_cast<int>(k);r.order=k;r.selected=k==m.match_with;r.right=match_line(p.a,p.d);if(r.right.empty())r.right=L"원작대로";rows.push_back(r);}
    list_box(LShipPick,24,314,432,296,rows);
    const unsigned other=m.match_with;if(!other)return;
    const MatchPair p=match_pair(n,other,m.match_takes);const sedit::FormRules &r=sedit::form_rules();
    text(24,618,432,30,L"「"+ship_name(w,p.a)+L"」 → 「"+ship_name(w,p.d)+L"」",FBody,tone::Accent);
    static const wchar_t *const heads[sedit::MatchKinds]={L"피해 비율",L"피해 더하기",L"피해 빼기"},*const hints[sedit::MatchKinds]={L"% (원작 100)",L"명을 더합니다",L"명을 뺍니다"};
    for(uint32_t k=0;k<sedit::MatchKinds;++k) {
        const double y=652+k*32.0;const unsigned v=sedit::match_value(r,p.a,p.d,k);
        num_stepper(24,y,heads[k],v,0,sedit::match_most(k),MatchArg+(other<<3)+(m.match_takes?4u:0u)+k,true,100);text(296,y,160,28,hints[k],FSmall,v!=sedit::match_first(k)?tone::Gold:tone::Muted);
    }
    text(24,750,432,24,L"보기: 원작에서 300명이 줄면 이제 "+std::to_wstring(sedit::matched(r,p.a,p.d,300,0))+L"명이 줍니다.",FSmall,tone::Text);
    {const Why why(L"이 줄은 이미 원작대로입니다.");button(24,780,212,30,L"이 줄 원작대로",HAct,ActMatchPlain,!match_plain(p.a,p.d).empty(),false,SPlain,FSmall);}
    {const Why why(L"이 진형에 정한 상성이 없습니다.");button(244,780,212,30,L"이 진형 상성 모두 지우기",HAct,ActMatchPlainAll,!match_plain_all(n).empty(),false,SPlain,FSmall);}
    if(!ships::matchup_works())para(24,814,432,44,L"다른 모드가 피해 계산 자리를 쓰고 있어, 지금은 상성이 게임에 듣지 않습니다. 고친 값은 시나리오에 그대로 남습니다.",FTiny,tone::Gold);
    else para(24,814,432,44,L"맞은 부대는 적어도 1명을 잃습니다. 부대끼리의 보통 공격에만 듣고 전법에는 듣지 않습니다. 숫자를 누르면 직접 씁니다. 이 시나리오와 그 세이브에만 듣습니다.",FTiny,tone::Muted);
}
// ---- 세력: 배와 수군
static std::wstring stage_words(const sedit::World &w,unsigned f,unsigned step) {
    const unsigned own=sedit::form_rules().stage[f][step];return own?ship_name(w,own):L"원작대로 ("+ship_name(w,sedit::ShipFirst+step)+L")";
}
static const wchar_t *stage_level(unsigned s) {static const wchar_t *const t[sedit::ShipStages]={L"Lv1",L"Lv5",L"Lv10"};return t[s<sedit::ShipStages?s:0];}
static void page_force_ships(const sedit::World &w,unsigned f) {
    using namespace gfx;
    if(m.force_pick && m.force_pick<=sedit::ShipStages) {
        const unsigned step=m.force_pick-1;back_head(std::wstring(L"수군육성 ")+stage_level(step)+L"에 탈 배");
        label(24,230,432,L"누르면 바로 바뀝니다. 「"+force_name(w,f)+L"」의 부대가 물에서 이 배를 탑니다.");
        list_box(LShipPick,24,258,432,300,ship_rows(w,L"원작대로 ("+ship_name(w,sedit::ShipFirst+step)+L")",sedit::form_rules().stage[f][step]));
        para(24,570,432,60,L"「사거리 2칸」은 2칸 떨어진 적까지 공격하는 배, 「격류」는 격류를 지나가는 배입니다. 배의 능력은 「진형 → 수군 진형」에서 고칩니다.",FSmall,tone::Muted);return;
    }
    back_head(L"「"+force_name(w,f)+L"」 배와 수군");
    label(24,230,432,L"수군육성 단계마다 물에서 탈 배를 고릅니다.");
    bool own=false;
    for(unsigned step=0;step<sedit::ShipStages;++step) {
        const double y=260+step*58.0;const unsigned n=sedit::force_form(sedit::form_rules(),f,sedit::ShipFirst+step);own=own || sedit::form_rules().stage[f][step];
        text(24,y,104,30,std::wstring(L"수군육성 ")+stage_level(step),FSmall,tone::Muted);pick_box(130,y,326,stage_words(w,f,step),HAct,ActForceShip0+step);
        text(130,y+31,326,20,ship_line(w,n),FTiny,tone::Muted);
    }
    {const Why why(L"이미 원작의 배를 탑니다.");button(302,436,154,30,L"원작대로",HAct,ActForceShipPlain,own,false,SPlain,FSmall);}
    text(24,436,270,30,L"수송 부대는 언제나 원작의 배를 탑니다.",FTiny,tone::Muted);
    text_head(482,L"수군육성 설명 (이 세력에만 보입니다)",sedit::TextNavyDesc,f,L"저절로 쓰기");
    long_box(506,62,sedit::TextNavyDesc,navy_text(w,f),L"설명을 쓰려면 누르세요 (45자).");
    section(584,L"개성으로 배가 정해진 무장");
    std::wstring who;unsigned more=0;
    sedit::each_person(w,[&](unsigned,uint8_t *p) {
        const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);if(st<sedit::StRuler || st>sedit::StPlain || sedit::person_force_of(w,p)!=f)return;
        const unsigned n=sedit::leader_form(sedit::form_rules(),sedit::ShipFirst,[&](unsigned t){return officer_has(p,t);});if(!n)return;
        if(who.size()>90) {++more;return;}
        who+=(who.empty()?L"":L", ")+person_name_of(p)+L" ("+ship_name(w,n)+L")";
    });
    if(more)who+=L" 외 "+std::to_wstring(more)+L"명";
    para(24,614,432,74,who.empty()?std::wstring(L"없습니다. 개성에 배를 정하면 그 개성을 가진 무장이 이끄는 부대는 단계와 관계없이 그 배를 탑니다."):who,FSmall,who.empty()?tone::Muted:tone::Text);
    button(24,694,212,34,L"개성으로 배 정하기 →",HAct,ActShipTraits,true,false,SPlain,FSmall);button(244,694,212,34,L"배의 능력 고치기 →",HAct,ActFormSea,true,false,SPlain,FSmall);
    para(24,742,432,112,L"지금 나가 있는 부대의 배도 바로 바뀝니다. 전법은 그 단계의 원작 배를 따릅니다. 군주가 죽거나 바뀌어도 그대로이고, 세력이 사라지고 다른 세력이 새로 생기면 끝납니다. 컴퓨터가 맡은 세력도 같은 배를 탑니다.",FSmall,tone::Muted);
}
// ---- 세력: 육지 진형
static std::wstring place_words(const sedit::World &w,unsigned f,unsigned place) {
    const unsigned n=sedit::force_form(sedit::form_rules(),f,place);return n==place?std::wstring(L"원작대로"):ship_name(w,n);
}
static void page_force_forms(const sedit::World &w,unsigned f) {
    using namespace gfx;
    if(m.force_pick && m.force_pick<=sedit::LandPlaces) {
        const unsigned place=sedit::land_at(m.force_pick-1);back_head(L"「"+ship_name(w,place)+L"」 대신 쓸 진형");
        label(24,230,432,L"누르면 바로 바뀝니다. 「"+force_name(w,f)+L"」의 부대에 듣습니다.");
        list_box(LShipPick,24,258,432,420,form_rows(w,L"원작대로 ("+ship_name(w,place)+L")",place,sedit::form_rules().land[f][place]));
        para(24,690,432,100,L"새 진형은 「진형 → 육지 진형」에서 「+ 새 진형」으로 만듭니다. 전법, 지형 보너스, 시정 효과는 「"+ship_name(w,place)+L"」 그대로입니다.",FSmall,tone::Muted);return;
    }
    back_head(L"「"+force_name(w,f)+L"」 육지 진형");
    label(24,230,432,L"왼쪽 진형 대신 쓸 진형을 오른쪽에서 고릅니다.");
    bool own=false;
    for(unsigned i=0;i<sedit::LandPlaces;++i) {
        const double y=258+i*34.0;const unsigned place=sedit::land_at(i);const bool here=sedit::force_form(sedit::form_rules(),f,place)!=place;own=own || here;
        text(24,y,104,30,ship_name(w,place),FBody,here?tone::AccentHi:tone::Text);pick_box(130,y,326,place_words(w,f,place),HAct,ActForceForm0+i);
    }
    button(24,640,212,30,L"새 진형 만들기 →",HAct,ActFormLandGo,true,false,SPlain,FSmall);
    {const Why why(L"이미 원작의 진형을 씁니다.");button(302,640,154,30,L"모두 원작대로",HAct,ActForceFormPlain,own,false,SPlain,FSmall);}
    section(682,L"개성으로 진형이 정해진 무장");
    std::wstring who;unsigned more=0;
    sedit::each_person(w,[&](unsigned,uint8_t *p) {
        const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);if(st<sedit::StRuler || st>sedit::StPlain || sedit::person_force_of(w,p)!=f)return;
        std::wstring has;for(unsigned i=0;i<sedit::LandPlaces;++i)if(const unsigned n=sedit::leader_form(sedit::form_rules(),sedit::land_at(i),[&](unsigned t){return officer_has(p,t);}))has+=(has.empty()?L"":L"·")+ship_name(w,n);
        if(has.empty())return;
        if(who.size()>70) {++more;return;}
        who+=(who.empty()?L"":L", ")+person_name_of(p)+L" ("+has+L")";
    });
    if(more)who+=L" 외 "+std::to_wstring(more)+L"명";
    para(24,712,432,56,who.empty()?std::wstring(L"없습니다. 개성에 진형을 정하면 그 개성을 가진 무장이 이끄는 부대가 세력과 관계없이 그 진형을 씁니다."):who,FSmall,who.empty()?tone::Muted:tone::Text);
    para(24,774,432,84,L"능력치, 사거리, 이름, 그림이 고른 진형으로 바뀝니다. 전법, 지형 보너스, 시정 효과는 왼쪽 진형 그대로입니다. 지금 나가 있는 부대와 컴퓨터가 맡은 세력에도 듣습니다. 군주가 바뀌어도 그대로입니다.",FTiny,tone::Muted);
}
// ---- 개성: 이 개성의 배와 진형
static void trait_ship_row(const sedit::World &w,double y) {
    const sedit::FormRules &r=sedit::form_rules();const unsigned n=r.trait[m.trait];unsigned land=0,last=0;for(unsigned p=1;p<sedit::FormPlaces;++p)if(r.trait_land[m.trait][p]) {++land;last=r.trait_land[m.trait][p];}
    gfx::text(24,y,80,30,L"대장이면",gfx::FBody,tone::Accent);
    pick_box(108,y,170,L"배: "+(n?ship_name(w,n):std::wstring(L"세력대로")),HAct,ActTraitShip);pick_box(286,y,170,L"진형: "+(!land?std::wstring(L"세력대로"):land==1?ship_name(w,last):std::to_wstring(land)+L"곳"),HAct,ActTraitForms);
}
static void trait_form_page(const sedit::World &w) {
    using namespace gfx;const sedit::FormRules &r=sedit::form_rules();const unsigned place=m.trait_pick_field>TraitFormFor?static_cast<unsigned>(m.trait_pick_field-TraitFormFor):0u;
    if(place) {
        text(24,238,340,30,L"「"+ship_name(w,place)+L"」 대신 쓸 진형",FHead,tone::Title);button(376,238,80,30,L"뒤로",HAct,ActTraitForms);
        list_box(LShipPick,24,278,432,420,form_rows(w,L"정하지 않음 (세력의 진형)",place,r.trait_land[m.trait][place]));
        para(24,710,432,80,L"누르면 바로 바뀝니다. 새 진형은 「진형 → 육지 진형」에서 「+ 새 진형」으로 만듭니다.",FSmall,tone::Muted);return;
    }
    text(24,238,340,30,L"이 개성을 가진 무장이 쓰는 진형",FHead,tone::Title);button(376,238,80,30,L"닫기",HAct,ActTraitPickClose);
    para(24,274,432,60,L"이 개성을 가진 무장이 부대의 대장이면, 왼쪽 진형 대신 오른쪽 진형을 씁니다. 줄을 눌러 고르세요. 부장의 개성은 보지 않습니다.",FSmall,tone::Muted);
    std::vector<Row> rows;
    for(unsigned i=0;i<sedit::LandPlaces;++i) {const unsigned p=sedit::land_at(i),n=r.trait_land[m.trait][p];Row row;row.text=ship_name(w,p);row.value=static_cast<int>(p);row.order=p;row.selected=n!=0;row.right=n?ship_name(w,n):std::wstring(L"세력의 진형");rows.push_back(row);}
    list_box(LShipPick,24,338,432,366,rows);
    para(24,716,432,80,L"세력에 정한 진형보다 개성이 앞섭니다. 한 무장이 이런 개성을 여럿 가지면 새 진형이 원작 진형보다 앞섭니다. 전법과 지형 보너스는 왼쪽 진형 그대로입니다.",FSmall,tone::Muted);
}
static void trait_ship_page(const sedit::World &w) {
    using namespace gfx;
    text(24,238,340,30,L"이 개성을 가진 무장이 이끄는 배",FHead,tone::Title);button(376,238,80,30,L"닫기",HAct,ActTraitPickClose);
    para(24,274,432,60,L"이 개성을 가진 무장이 부대의 대장이면, 수군육성 단계와 관계없이 물에서 이 배를 탑니다. 부장의 개성은 보지 않습니다.",FSmall,tone::Muted);
    list_box(LShipPick,24,338,432,300,ship_rows(w,L"정하지 않음 (세력의 배)",sedit::form_rules().trait[m.trait]));
    para(24,650,432,60,L"한 무장이 배를 정한 개성을 여럿 가지면 거북선, 안택선, 판옥선, 세키부네, 누선, 몽충, 주가 순서로 앞의 배를 탑니다.",FSmall,tone::Muted);
}
// ---- presses
static bool ship_list_pressed(unsigned lid,int value,unsigned about) {
    if(lid==LOwnForms) {if(sedit::own_form(static_cast<unsigned>(value)))m.formation=static_cast<unsigned>(value);return true;}
    if(lid!=LShipPick)return false;
    const sedit::World w=game_world();const unsigned v=static_cast<unsigned>(value);
    if(m.tab==TabFormation) {if(m.match_open && target(about,AbFormation))m.match_with=v;return true;}
    if(m.tab==TabForce) {
        const unsigned f=target(about,AbForce),s=m.force_pick-1;m.force_pick=0;if(!f)return true;
        if(m.force_mode==FmForms) {
            const unsigned place=sedit::land_at(s);if(!place || sedit::form_rules().land[f][place]==v)return true;
            ship_op_done({sedit::Op{sedit::OpKind::ForceForm,f,place,v}},{},v?L"「"+force_name(w,f)+L"」은(는) 「"+ship_name(w,place)+L"」 대신 「"+ship_name(w,v)+L"」을(를) 씁니다.":L"「"+force_name(w,f)+L"」이(가) 원작의 「"+ship_name(w,place)+L"」을(를) 씁니다.");return true;
        }
        if(s>=sedit::ShipStages || sedit::form_rules().stage[f][s]==v)return true;
        ship_op_done({sedit::Op{sedit::OpKind::ForceShip,f,s,v}},{},L"「"+force_name(w,f)+L"」은(는) 수군육성 "+stage_level(s)+L"부터 「"+ship_name(w,v?v:sedit::ShipFirst+s)+L"」을(를) 탑니다.");return true;
    }
    const int page=m.trait_pick_field;const unsigned t=target(about,AbTrait);if(!t) {m.trait_pick_field=-1;return true;}
    if(page==TraitFormPick) {if(sedit::land_place(v)) {m.trait_pick_field=TraitFormFor+static_cast<int>(v);scroll[LShipPick]=0;}return true;}
    const unsigned place=page>TraitFormFor?static_cast<unsigned>(page-TraitFormFor):0u;if(place && !sedit::land_place(place))return true;
    m.trait_pick_field=place?TraitFormPick:-1;if((place?sedit::form_rules().trait_land[t][place]:sedit::form_rules().trait[t])==v)return true;
    if(v && !sedit::settled_trait(t) && !sedit::trait_on(sedit::trait_at(w,t))) {session::say(L"이 개성은 게임이 꺼 두어서 가진 무장이 없는 것으로 칩니다. 개성의 「발동 방식」에서 「켜짐」을 먼저 누르세요.");return true;}
    uint8_t *row=sedit::trait_at(w,t);if(!row)return true;
    if(place)ship_op_done({sedit::Op{sedit::OpKind::TraitForm,t,place,v}},{Piece{row+sedit::off::TraitName,0xB0}},v?L"「"+sedit::trait_name(w,t)+L"」 무장이 이끄는 부대는 「"+ship_name(w,place)+L"」 대신 「"+ship_name(w,v)+L"」을(를) 씁니다.":L"이 자리에 정한 진형을 지웠습니다.");
    else ship_op_done({sedit::Op{sedit::OpKind::TraitShip,t,0,v}},{Piece{row+sedit::off::TraitName,0xB0}},v?L"「"+sedit::trait_name(w,t)+L"」 무장이 이끄는 부대는 언제나 「"+ship_name(w,v)+L"」을(를) 탑니다.":L"이 개성에 정한 배를 지웠습니다.");
    if(sedit::settled_trait(t))plain_desc(w,t);   // the in-game words follow (the snapshot above holds the old ones)
    return true;
}
static bool form_act(unsigned code,unsigned about);   // scenario_editor_form_screen.inl
static bool ship_act(unsigned code,unsigned about) {
    if(new_ui && form_act(code,about))return true;
    if(shape_act(code,about))return true;
    const sedit::World w=game_world();
    if((code>=ActShipReach0 && code<=ActShipReachLast) || (code>=ActShipRapid0 && code<=ActShipRapidLast)) {
        const unsigned n=target(about,AbFormation),k=code>=ActShipRapid0 && code<=ActShipRapidLast?sedit::ShipFieldRapid:sedit::ShipFieldReach;if(!sedit::ship_number(n))return true;
        m.formation=n;const unsigned to=(ship_def(w,n,k)+1)%(k==sedit::ShipFieldRapid?2u:sedit::ShipReachMost+1);
        const std::wstring said=k==sedit::ShipFieldRapid?std::wstring(to?L"」이(가) 격류를 지나갑니다.":L"」이(가) 격류를 지나가지 못합니다."):L"」의 사거리를 "+reach_words(to)+L"으로 정했습니다.";
        ship_op_done({sedit::Op{sedit::OpKind::ShipDef,n,k,to}},form_pieces(w,n),L"「"+ship_name(w,n)+said);
        return true;
    }
    if(code>=ActFaceTool0 && code<=ActFaceToolLast) {m.face_tool=code-ActFaceTool0;return true;}
    if(code>=ActFaceCell0 && code<=ActFaceCellLast) {if(const unsigned n=target(about,AbFormation))press_face(static_cast<int>(code-ActFaceCell0),n);return true;}
    if(code>=ActForceShip0 && code<=ActForceShipLast) {if(target(about,AbForce)) {m.force_pick=code-ActForceShip0+1;scroll[LShipPick]=0;}return true;}
    if(code>=ActForceForm0 && code<=ActForceFormLast) {if(target(about,AbForce)) {m.force_pick=code-ActForceForm0+1;scroll[LShipPick]=0;}return true;}
    switch(code) {
    case ActFormNew:new_form();return true;
    case ActMatch:if(const unsigned n=target(about,AbFormation)) {m.formation=n;m.match_open=true;m.match_takes=m.match_face=false;m.match_with=0;scroll[LShipPick]=0;}return true;
    case ActMatchBack:m.match_open=false;return true;
    case ActMatchHits:case ActMatchTakes:m.match_takes=code==ActMatchTakes;m.match_face=false;return true;
    case ActMatchFace:m.match_face=true;return true;
    case ActFaceMirror:m.face_mirror=!m.face_mirror;return true;
    case ActFacePlain:if(const unsigned n=target(about,AbFormation)) {const std::vector<sedit::Op> ops=face_plain(n);if(!ops.empty())ship_op_done(ops,{},L"「"+ship_name(w,n)+L"」의 앞·옆·뒤를 원작과 같게 했습니다.");}return true;
    case ActFaceTable:if(const unsigned n=target(about,AbFormation)) {const std::vector<sedit::Op> ops=face_table(n);if(!ops.empty())ship_op_done(ops,{},L"「"+ship_name(w,n)+L"」에 추천값을 넣었습니다.");}return true;
    case ActFaceTableAll: {
        std::vector<sedit::Op> ops;const std::vector<unsigned> which=face_untold();for(const unsigned n:which)for(const sedit::Op &o:face_table(n))ops.push_back(o);
        unsigned kept_=0;for(const unsigned n:match_others(w))kept_+=!face_plain(n).empty();
        if(!ops.empty())ship_op_done(ops,{},L"진형 "+std::to_wstring(which.size())+L"개에 추천값을 넣었습니다."+(kept_?L" 이미 값을 정한 "+std::to_wstring(kept_)+L"개는 그대로 두었습니다.":L""));
    }return true;
    case ActFacePlainAll: {
        std::vector<sedit::Op> ops;for(unsigned n=1;n<=sedit::LastForm;++n)for(const sedit::Op &o:face_plain(n))ops.push_back(o);
        if(!ops.empty())ship_op_done(ops,{},L"모든 진형의 앞·옆·뒤를 원작과 같게 했습니다.");
    }return true;
    case ActMatchPlain:if(const unsigned n=target(about,AbFormation)) {
        const MatchPair p=match_pair(n,m.match_with,m.match_takes);const std::vector<sedit::Op> ops=match_plain(p.a,p.d);
        if(!ops.empty())ship_op_done(ops,{},L"「"+ship_name(w,p.a)+L"」이(가) 「"+ship_name(w,p.d)+L"」을(를) 칠 때의 피해를 원작대로 돌렸습니다.");
    }return true;
    case ActMatchPlainAll:if(const unsigned n=target(about,AbFormation)) {const std::vector<sedit::Op> ops=match_plain_all(n);if(!ops.empty())ship_op_done(ops,{},L"「"+ship_name(w,n)+L"」의 상성을 모두 지웠습니다.");}return true;
    case ActFormDrop:if(const unsigned n=target(about,AbFormation))drop_form(n);return true;
    case ActFormReach:if(const unsigned n=target(about,AbFormation);sedit::own_form(n)) {
        const unsigned to=(ship_def(w,n,sedit::ShipFieldReach)+1)%(sedit::ShipReachMost+1);ship_op_done({sedit::Op{sedit::OpKind::ShipDef,n,sedit::ShipFieldReach,to}},{},L"「"+ship_name(w,n)+L"」의 사거리를 "+reach_words(to)+L"으로 정했습니다.");
    }return true;
    case ActFormLandGo:if(m.tab!=TabFormation)set_tab(TabFormation);if(!sedit::land_place(m.formation) && !sedit::own_form(m.formation))m.formation=1;return true;
    case ActLandForces:set_tab(TabForce);session::say(L"세력을 고르고 「육지 진형」을 누르세요.");return true;
    case ActLandTraits:set_tab(TabTrait);m.full_page=false;session::say(L"개성을 고르고 「대장이면」 줄의 「진형」을 누르세요.");return true;
    case ActForceForms:if(target(about,AbForce))force_to(FmForms);return true;
    case ActTraitForms:if(target(about,AbTrait)) {m.trait_pick_field=TraitFormPick;scroll[LShipPick]=0;}return true;
    case ActForceFormPlain:if(const unsigned f=target(about,AbForce)) {
        std::vector<sedit::Op> ops;for(unsigned q=1;q<sedit::FormPlaces;++q)if(sedit::form_rules().land[f][q])ops.push_back(sedit::Op{sedit::OpKind::ForceForm,f,q,0});
        if(!ops.empty())ship_op_done(ops,{},L"「"+force_name(w,f)+L"」이(가) 원작의 진형을 씁니다.");
    }return true;
    case ActFormLand:if(sedit::ship_number(m.formation))m.formation=1;return true;
    case ActFormSea:if(m.tab!=TabFormation)set_tab(TabFormation);if(!sedit::ship_number(m.formation))m.formation=sedit::ShipFirst;return true;
    case ActShipForces:set_tab(TabForce);session::say(L"세력을 고르고 「배와 수군」을 누르세요.");return true;
    case ActShipTraits:set_tab(TabTrait);m.full_page=false;session::say(L"개성을 고르고 「대장이면」 줄의 「배」를 누르세요.");return true;   // the row stands on the 「쉽게」 page
    case ActForceShips:if(target(about,AbForce))force_to(FmShips);return true;
    case ActTraitShip:if(target(about,AbTrait)) {m.trait_pick_field=TraitShipPick;scroll[LShipPick]=0;}return true;
    case ActForceShipPlain:if(const unsigned f=target(about,AbForce)) {
        std::vector<sedit::Op> ops;for(unsigned s=0;s<sedit::ShipStages;++s)if(sedit::form_rules().stage[f][s])ops.push_back(sedit::Op{sedit::OpKind::ForceShip,f,s,0});
        if(!ops.empty())ship_op_done(ops,{},L"「"+force_name(w,f)+L"」이(가) 원작의 배를 탑니다.");
    }return true;
    default:return false;
    }
}
