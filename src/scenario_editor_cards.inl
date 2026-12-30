// The cards of a place (edui1227-5, 7, 11, 12, DESIGN 4, 8-3, 8-5, 8-6): a city, a gate, a town, a port. Included by scenario_editor_screen.inl before the page of
// the officers; the old panel keeps body_base_detail. One grid for everything that is pressed (edui1227-30 「버튼도 조금 정렬해줘 삐뚤빼뚤한건 싫다」): the width 432 cut
// into 1, 2, 3 or 4 columns, 8 between them, rows of one height.
// The helpers grid_w, grid_x, grid_button stand in scenario_editor_screen.inl, before the pages that use them.
static void grid_number(unsigned i,double y,const wchar_t *lbl,long long v,long long lo,long long hi,unsigned arg,bool enabled=true) {num_stepper(grid_x(2,i),y,lbl,v,lo,hi,arg,enabled,78);}
static void card_head(double y,const wchar_t *t,double w=GridW) {gfx::text(GridL,y,w,28,t,gfx::FSmall,tone::Title);}
static void card_line(double y) {gfx::fill(GridL,y,GridW,1,tone::GoldDim);}
static void card_name(const sedit::World &w,unsigned a,double y,double wide) {   // the name is written where it is read
    const bool editing=editing_field(TfPlace,0);const std::wstring now=place_shown_name(w,a);
    text_box(GridL,y,wide,36,TfPlace,0,now,L"이름",editing?52:8);
    if(editing)gfx::text(GridL+wide-52,y,46,33,std::to_wstring(m.text.size())+L"/"+std::to_wstring(place_name_limit(a)),gfx::FTiny,tone::BoxHint,DT_RIGHT);
}
static double card_yields(const sedit::World &w,unsigned a,double y) {   // what one land gives: six numbers, always there
    static const struct {const wchar_t *name;unsigned field;} six[6]={{L"금 산출",sedit::AreaFieldCommerce},{L"군량 산출",sedit::AreaFieldFarm},{L"병사 산출",sedit::AreaFieldBarracks},{L"인구",sedit::AreaFieldPopulation},{L"치안",sedit::AreaFieldSecurity},{L"시설 칸",sedit::AreaFieldBuildCap}};
    const About land(AbArea,a);const Why why(L"이 거점이 선 지역을 찾지 못했습니다.");
    for(unsigned k=0;k<6;++k)grid_number(k%2,y+(k/2)*34.0,six[k].name,a?sedit::read_area_field(w,a,six[k].field):0,0,sedit::area_field_max(six[k].field),0x420+six[k].field,a!=0);
    return y+102;
}
// ---- the walls (edui1227-5 「성마다, 관문마다 현재내구 최대내구를 조절할 수 있었으면 좋겠어」)
static struct {double x=0,w=1;unsigned base=0;long long cap=0,value=0;} wall_track;   // the bar as drawn; value = where it is held (m.slide == SlideWall)
static void wall_follow(double cx) {
    const double f=std::max(0.0,std::min(1.0,(cx-wall_track.x)/wall_track.w));const long long v=f>=1?wall_track.cap:std::min(wall_track.cap,static_cast<long long>(std::lround(f*static_cast<double>(wall_track.cap)/10))*10);
    if(v!=wall_track.value) {wall_track.value=v;++rev;}
}
static bool wall_put(unsigned b,long long v) {
    const sedit::World w=game_world();if(!sedit::building_at(w,b) || v==static_cast<long long>(sedit::read_base_field(w,b,sedit::BaseFieldDurability)))return true;
    return live_tail(sedit::Op{sedit::OpKind::BaseFieldSet,b,sedit::BaseFieldDurability,static_cast<uint32_t>(v)});
}
static void wall_let_go() {if(wall_track.base && !wall_put(wall_track.base,wall_track.value))session::say(L"내구를 바꿀 수 없습니다.");}
static bool wall_has_own_cap(unsigned b) {return b<=sedit::LastCity && sedit::city_caps()[b]!=0;}
static double card_wall(const sedit::World &w,unsigned b,double y) {
    using namespace gfx;const bool city=sedit::city_number(b),there=sedit::building_at(w,b)!=nullptr;
    const long long now=sedit::read_base_field(w,b,sedit::BaseFieldDurability),cap=sedit::read_base_field(w,b,sedit::BaseFieldGateCap);
    fill(GridL,y,GridW,76,tone::Row);fill(GridL,y,4,76,tone::Wall);
    text(36,y+8,40,28,L"내구",FSmall,tone::Title);text(208,y+8,12,28,L"/",FNum,tone::Muted,DT_CENTER);
    {const Why why(L"이 거점에는 내구를 가진 건물이 없습니다.");num_stepper(76,y+8,L"",now,0,cap,0x400+sedit::BaseFieldDurability,there,0);}
    {const Why why(L"게임의 상한 계산에 연결하지 못해 바꿀 수 없습니다.");num_stepper(214,y+8,L"",cap,100,sedit::DurabilityCapMax,0x400+sedit::BaseFieldGateCap,!city || !limits::refused(),0);}
    {const Why why(there?L"이미 가득 차 있습니다.":L"이 거점에는 내구를 가진 건물이 없습니다.");button(356,y+8,100,28,L"가득",HAct,ActWallFull,there && now<cap,false,SPlain,FSmall);}
    const double bx=80,bw=268;const bool held=m.slide==SlideWall && wall_track.base==b;const long long at=held?wall_track.value:std::min(now,cap);
    if(!held)wall_track.value=now;
    wall_track.x=bx;wall_track.w=bw;wall_track.base=b;wall_track.cap=cap;
    const double part=cap?std::max(0.0,std::min(1.0,static_cast<double>(at)/static_cast<double>(cap))):0;
    fill(bx,y+48,bw,14,tone::Field);fill(bx+2,y+50,(bw-4)*part,10,wall_tone(at,cap));frame(bx,y+48,bw,14,held || hovering(HWall,b)?tone::White:tone::GoldDim);
    if(there) {fill(bx+std::max(0.0,std::min(bw-8,bw*part-4)),y+44,8,22,tone::Plate);hot(bx-4,y+42,bw+8,28,HWall,b);}
    if(held)text(36,y+42,42,26,grouped(static_cast<unsigned long long>(at)),FTiny,tone::AccentHi);
    if(city) {const Why why(L"이미 규모에 맞는 값입니다.");button(356,y+42,100,28,L"규모대로",HAct,ActWallBySize,wall_has_own_cap(b),false,SPlain,FSmall);}
    return y+76;
}
// ---- the towns, ports and gates of a city: a name to write in, what the land gives, its card
static void card_places(const sedit::World &w,const std::vector<unsigned> &all,double y,double h) {
    using namespace gfx;constexpr double Line=36;
    fill(GridL,y,GridW,h,tone::Field);frame(GridL,y,GridW,h,tone::GoldDim);hot(GridL,y,GridW,h,HList,LBaseAreas);
    if(all.empty()) {para(36,y+10,408,60,L"딸린 마을과 항구가 없습니다. 「영역」에서 새로 세우거나 소속 성을 바꿀 수 있습니다.",FSmall,tone::Muted);return;}
    const int seen=std::max(1,static_cast<int>((h-6)/Line)),count=static_cast<int>(all.size());int &top=scroll[LBaseAreas];top=std::max(0,std::min(top,count-seen));
    const bool bar=count>seen;const double right=GridL+GridW-(bar?24:8);
    for(int i=0;i<seen && top+i<count;++i) {
        const unsigned a=all[static_cast<size_t>(top+i)],kind=sedit::area_kind_now(w,a);const double ry=y+4+i*Line;const About land(AbArea,a);
        const bool editing=editing_field(TfPlace,0);
        text_box(32,ry,136,30,TfPlace,0,place_shown_name(w,a),L"이름",8);
        if(editing)frame(32,ry,136,30,tone::On,2);
        text(174,ry,36,30,menu::kind_word(kind),FSmall,tone::Accent);
        fit_text(212,ry,right-72-212,30,L"인구 "+grouped(sedit::read_area_field(w,a,sedit::AreaFieldPopulation))+L" · 금 "+std::to_wstring(sedit::read_area_field(w,a,sedit::AreaFieldCommerce)),FTiny,tone::Muted,DT_LEFT);
        button(right-64,ry,64,30,L"열기",HAct,ActPlateOpen,true,false,SPlain,FSmall);
    }
    if(bar)scroll_bar(LBaseAreas,GridL+GridW-12,y+5,h-10,top,count,seen);
}
static std::vector<unsigned> card_lands(const sedit::World &w,unsigned b) {   // every land of the city but the one it stands on
    std::vector<unsigned> v;const unsigned own=base_area_of(w,b);
    for(unsigned a=1;a<=sedit::MaxArea;++a)if(a!=own && sedit::area_at(w,a) && area_home_base(w,a)==b && sedit::area_kind_now(w,a))v.push_back(a);
    return v;
}
static unsigned governor_of(const sedit::World &w,unsigned b) {
    unsigned who=0;sedit::each_person(w,[&](unsigned n,uint8_t *p) {const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);if(st>=sedit::StRuler && st<=sedit::StGovernor && sedit::field<uint16_t>(p,sedit::off::PersonLocation)==b && (!who || st<sedit::field<uint8_t>(sedit::person_num(w,who),sedit::off::PersonStatus)))who=n;});
    return who;
}
static void card_base(const sedit::World &w) {
    using namespace gfx;const unsigned b=m.base_detail,a=base_area_of(w,b),owner=sedit::base_force(w,b);const bool city=sedit::city_number(b);const About about(AbBase,b);
    // who it is
    {const About land(AbArea,a);card_name(w,a,106,grid_x(3,2)-GridGap-GridL);}
    button(grid_x(3,2),106,grid_w(3),36,L"거점 목록",HAct,ActBaseBack,true,false,SPlain,FSmall);
    std::wstring line=city?L"성":L"관문";if(const unsigned g=governor_of(w,b)) {uint8_t *p=sedit::person_num(w,g);line+=std::wstring(L"  ·  ")+status_word(sedit::field<uint8_t>(p,sedit::off::PersonStatus))+L" "+person_name_of(p);}
    if(a) {   // edui1228-30: the card of a city or a gate had no way to take it away
        const About land(AbArea,a);const bool sure=compose_now<m.tribe_armed && m.tribe_armed_for==a;
        button(grid_x(3,2),144,grid_w(3),26,sure?L"정말 지우기":L"이 거점 지우기",HAct,ActMenuRemove,true,false,SDanger,FSmall);
    }
    fit_text(GridL,144,grid_x(3,2)-GridGap-GridL,24,line+L"  ·  영역 "+std::to_wstring(area_cell_count(a))+L"칸",FSmall,tone::Accent,DT_LEFT);
    {const Why why(L"이 거점의 주인은 바꿀 수 없습니다.");grid_button(3,0,172,owner?L"주인: "+force_name(w,owner)+L" ▼":std::wstring(city?L"빈 성 ▼":L"주인 없음 ▼"),ActOwnerPick,sedit::land_base(b));}
    if(city) {const unsigned st=sedit::state_of(w,b);const Why why(L"이민족의 성은 다른 주로 옮길 수 없습니다.");grid_button(3,1,172,L"주: "+(st?sedit::state_name(w,st):std::wstring(L"없음"))+L" ▼",ActProvince,!sedit::tribe_city(b));}
    else {const Why why(L"이 거점이 선 지역을 찾지 못했습니다.");grid_button(3,1,172,L"땅과 진군로 ▶",ActPlateLand,a!=0);}
    {const unsigned tactic=sedit::read_base_field(w,b,sedit::BaseFieldTactic);grid_button(3,2,172,L"전법: "+(tactic?slot_name(w,sedit::FieldTactic,tactic):std::wstring(L"없음"))+L" ▼",ActBaseTactic);}
    double y=card_wall(w,b,212)+8;
    // what it has
    static const unsigned have_city[5]={sedit::BaseFieldTroops,sedit::BaseFieldWounded,sedit::BaseFieldGold,sedit::BaseFieldFood,sedit::BaseFieldMorale},have_gate[3]={sedit::BaseFieldTroops,sedit::BaseFieldWounded,sedit::BaseFieldMorale};
    const unsigned *const have=city?have_city:have_gate;const unsigned n=city?5:3;
    for(unsigned k=0;k<n;++k)grid_number(k%2,y+(k/2)*34.0,sedit::base_field(have[k]).label,sedit::read_base_field(w,b,have[k]),0,sedit::base_field_limit(w,b,have[k]),0x400+have[k]);
    y+=((n+1)/2)*34.0;
    if(city) {   // v8 규모 (「성의 규모또한 소규모 중규모 대규모 거대규모 설정가능」)
        static const wchar_t *const sizes[sedit::CitySizeMax]={L"소규모",L"중규모",L"대규모",L"거대"};const unsigned size=sedit::read_base_field(w,b,sedit::BaseFieldSize);
        text(grid_x(2,1),y-34,grid_w(2),28,L"성의 규모 (아래에서 고르기)",FSmall,tone::Muted);
        for(unsigned k=0;k<sedit::CitySizeMax;++k)grid_button(4,k,y+2,sizes[k],ActSize1+k,true,size==k+1);
        y+=42;
    }
    card_line(y);y+=6;
    // what its land gives
    const std::vector<unsigned> all=sedit::areas_of(w,b),lands=card_lands(w,b);
    card_head(y,L"산출과 인구",grid_w(2));
    if(city) {grid_button(4,2,y,L"본성만",50,true,m.yield_all==0,SPlain,HMode,28);grid_button(4,3,y,L"모두 합쳐",51,true,m.yield_all==1,SPlain,HMode,28);}
    y+=34;
    if(city && m.yield_all) {   // the total, shared out over the areas as they share it now (map1224-5)
        static const struct {const wchar_t *name;unsigned field;} four[4]={{L"금 합",sedit::AreaFieldCommerce},{L"군량 합",sedit::AreaFieldFarm},{L"병사 합",sedit::AreaFieldBarracks},{L"인구 합",sedit::AreaFieldPopulation}};
        const Why why(L"이 성에 딸린 지역이 없습니다.");
        for(unsigned k=0;k<4;++k)grid_number(k%2,y+(k/2)*34.0,four[k].name,sedit::area_sum(w,b,four[k].field),0,static_cast<long long>(sedit::area_field_max(four[k].field))*static_cast<long long>(all.size()),0x430+four[k].field,!all.empty());
        fit_text(GridL,y+68,GridW,28,L"딸린 곳까지 "+std::to_wstring(all.size())+L"곳을 지금 나눈 비율대로 함께 바꿉니다.",FTiny,tone::Muted,DT_LEFT);y+=102;
    } else y=card_yields(w,a,y);
    if(city) {fit_text(GridL,y,GridW,22,L"한 달 수입 약 금 "+grouped(sedit::month_income(w,b,false))+L" · 군량 "+grouped(sedit::month_income(w,b,true))+L" (모든 지역, 담당 무장이 없을 때)",FTiny,tone::Accent,DT_LEFT);y+=24;}
    card_line(y);y+=6;
    // who is there, what belongs to it
    std::vector<Row> officers;
    sedit::each_person(w,[&](unsigned k,uint8_t *p) {
        const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);if(st<sedit::StRuler || st>sedit::StCaptive || sedit::field<uint16_t>(p,sedit::off::PersonLocation)!=b)return;
        Row r=officer_row(p,k);r.cycle=cycle_allowed(p);r.selected=std::find(m.drag_sel.begin(),m.drag_sel.end(),k)!=m.drag_sel.end();officers.push_back(r);
    });
    grid_button(2,0,y,L"무장 "+std::to_wstring(officers.size())+L"명",24,true,m.base_lower==0 || !city,SPlain,HMode);
    if(city)grid_button(2,1,y,L"딸린 곳 "+std::to_wstring(lands.size()),25,true,m.base_lower==1,SPlain,HMode);
    else grid_button(2,1,y,L"포위점령 설정",ActPlateSiege,a!=0);
    y+=38;
    if(m.base_lower==0 || !city) {
        grid_button(2,0,y,L"다른 곳의 무장 넣기",ActPut);
        {const Why why(L"게임의 무장 함수에 연결하지 못했거나 빈자리가 없어 새 무장을 만들 수 없습니다.");grid_button(2,1,y,L"+ 새 무장 만들기",ActNewPerson,people::officers_on && sedit::free_new_person(w)!=0);}
        y+=38;sort_or_filter(LBaseOfficers,officers);
        list_box(LBaseOfficers,GridL,y,GridW,std::min(CardH-16,gfx::bottom-8)-y,officers,L"이 거점에 있는 무장이 없습니다. 「무장 넣기」로 넣거나 초상화를 지도의 이 거점에 놓으세요.");
        return;
    }
    {const About land(AbArea,a);grid_button(3,0,y,L"땅과 진군로 ▶",ActPlateLand,a!=0);const Why why(L"이 성에 딸린 다른 지역이 없습니다.");grid_button(3,1,y,L"본성 값을 모두에",ActAreaCopy,a && all.size()>1);grid_button(3,2,y,L"포위점령 설정",ActSiegeBase,a!=0);}
    y+=38;card_places(w,lands,y,std::min(CardH-16,gfx::bottom-8)-y);   // beside the table (집중 편집) the panel is a little lower
}
static void card_town(const sedit::World &w) {
    using namespace gfx;const unsigned a=m.place_sel,kind=sedit::area_kind_now(w,a),home=area_home_base(w,a);const About about(AbArea,a);
    card_name(w,a,106,grid_x(3,2)-GridGap-GridL);
    if(home) {const About city(AbBase,home);button(grid_x(3,2),106,grid_w(3),36,L"◀ "+base_name(w,home),HAct,ActPlatePeople,true,false,SPlain,FSmall);}
    else button(grid_x(3,2),106,grid_w(3),36,L"거점 목록",HAct,ActBaseBack,true,false,SPlain,FSmall);
    const bool neutral=area_neutral_now(a) && sedit::area_can_be_neutral(w,a);
    fit_text(GridL,144,GridW,24,std::wstring(menu::kind_word(kind))+(home?L"  ·  「"+base_name(w,home)+L"」에 딸린 곳":std::wstring(L"  ·  딸린 성 없음"))+(neutral?L"  ·  무소속":home?L"  ·  "+force_name(w,sedit::base_force(w,home)):L"")+L"  ·  영역 "+std::to_wstring(area_cell_count(a))+L"칸",FSmall,tone::Accent,DT_LEFT);
    double y=176;card_head(y,L"종류 바꾸기");y+=30;
    static const struct {const wchar_t *name;unsigned act,kind;} kinds[4]={{L"마을",ActKindTown,sedit::TerrainTown},{L"항구",ActKindPort,sedit::TerrainPort},{L"관문",ActKindGate,sedit::TerrainGate},{L"성",ActKindCity,sedit::TerrainCity}};
    for(unsigned k=0;k<4;++k)grid_button(4,k,y,kinds[k].name,kinds[k].act,true,kind==kinds[k].kind);
    y+=42;card_line(y);y+=6;card_head(y,L"산출과 인구");y+=32;y=card_yields(w,a,y);
    fit_text(GridL,y,GridW,24,L"이 땅 하나의 값입니다. 성의 수입은 딸린 땅을 모두 더한 것입니다.",FTiny,tone::Muted,DT_LEFT);y+=30;
    {const Why why(L"이 성에 딸린 다른 지역이 없습니다.");grid_button(1,0,y,L"이 값을 같은 성에 딸린 모든 곳에",ActAreaCopy,home && sedit::areas_of(w,home).size()>1);}
    y+=42;card_line(y);y+=6;card_head(y,L"땅과 소속");y+=32;
    grid_button(2,0,y,L"영역 넓히기 · 떼어내기 ▶",ActPlateLand);grid_button(2,1,y,L"자리 옮기기",ActMenuMove,true,m.tool==ToolAreaMove && m.area==a);y+=38;
    grid_button(2,0,y,L"소속 성 바꾸기 ▶",ActMenuHome);{const unsigned nb=near_base(w,a);const Why why(L"소속 성이 없는 영역입니다.");grid_button(2,1,y,L"이웃과 진군로 ▶",ActBaseLinks,nb!=0);}y+=38;
    grid_button(2,0,y,siege_out(w,a)?L"포위점령: 예외 ▶":L"포위점령: 일어남 ▶",ActSiege);{const Why why(L"이 땅은 무소속으로 둘 수 없습니다.");grid_button(2,1,y,neutral?L"성 소속으로 되돌리기":L"무소속으로 두기",ActAreaNeutral,sedit::area_can_be_neutral(w,a),neutral);}y+=38;
    grid_button(2,0,y,L"이 거점 지우기",ActMenuRemove,true,false,SDanger);
}
static bool card_shown(const sedit::World &w) {   // the open place, if it is still there
    if(m.place_sel) {const unsigned kind=sedit::area_at(w,m.place_sel)?sedit::area_kind_now(w,m.place_sel):0u;if(!town_kind(kind)) {const unsigned b=kind?area_place_base(w,m.place_sel):0u;m.place_sel=0;m.base_detail=b;}}
    if(m.base_detail && !sedit::base_at(w,m.base_detail))m.base_detail=0;
    if(m.place_sel)return true;
    return m.base_detail && !m.put_pick && m.base_tactic!=m.base_detail;
}
static bool card_act(const sedit::World &w,unsigned code,unsigned about) {
    if(code==ActPlateOpen) {if(about>>24==AbArea) {const unsigned a=about&0xFFFFFFu,own=area_place_base(w,a);if(own)choose_base(own);else choose_town(a);look_at(area_centre(w,a));}return true;}   // the row of a town is about its area
    const unsigned b=target(about,AbBase);
    switch(code) {
    case ActWallFull:if(b && !wall_put(b,sedit::read_base_field(w,b,sedit::BaseFieldGateCap)))session::say(L"내구를 바꿀 수 없습니다.");return true;
    case ActWallBySize:
        if(b && live_tail(sedit::Op{sedit::OpKind::BaseFieldSet,b,sedit::BaseFieldGateCap,0})) {
            const long long cap=sedit::read_base_field(w,b,sedit::BaseFieldGateCap);if(static_cast<long long>(sedit::read_base_field(w,b,sedit::BaseFieldDurability))>cap && wall_put(b,cap) && !edit::undo.empty())edit::undo.back().joined=true;
            session::say(L"최대 내구를 규모에 맞는 "+grouped(static_cast<unsigned long long>(cap))+L"(으)로 되돌렸습니다. 규모를 바꾸면 함께 바뀝니다.");
        } else session::say(L"최대 내구를 바꿀 수 없습니다.");
        return true;
    case ActPlateSiege:if(b)open_siege(base_area_of(w,b));return true;
    default:return false;
    }
}
