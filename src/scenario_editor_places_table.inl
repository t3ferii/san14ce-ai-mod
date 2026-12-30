// 성·관문·항구 in 집중 편집 (edui1227-5, 7, 11, DESIGN 8-3, 8-5, 8-6): every city, gate, town and port is a row. Included by scenario_editor_screen.inl after the cards;
// the frame of the table (bands, sorting, choosing rows) is scenario_editor_table.inl. A row is known by the area the place stands on, its numbers are those of the map
// (scenario_editor_plates.inl: 0.. = of the base, 16 + = of the land), so a number means the same in both.
//  - a press on a name writes there (Enter = done, Tab = the next row's name); on a number too (Enter = the next row, Tab = the next column, +100 / -100 = add / take).
//  - several rows chosen: the number goes to all of them, each within its own limit. Whatever one press changed goes back with one 되돌리기.
enum PlaceCol:unsigned {PcCheck=0,PcIcon=1,PcName,PcOwner,PcKind,PcBar,PcNum=32};   // PcNum + the number of the map
static bool places_on() {return m.table && m.t_kind==TkPlaces;}
static unsigned place_of_area(const sedit::World &w,unsigned a) {const unsigned b=area_place_base(w,a);return b?b:PlaceTown|a;}
static bool place_table_number(unsigned code) {return code>=PcNum;}
static bool place_here(const sedit::World &w,unsigned a) {return sedit::area_at(w,a) && sedit::area_kind_now(w,a)!=0;}
static std::vector<TableCol> place_cols() {
    const auto num=[](unsigned f,const wchar_t *name,double wide) {return TableCol{PcNum+f,name,wide,0};};
    std::vector<TableCol> c{{PcCheck,L"",30,0},{PcIcon,L"",32,0},{PcName,L"이름",176,0},{PcOwner,L"주인",116,0},{PcKind,L"종류",130,0},
        num(sedit::BaseFieldTroops,L"병사",84),num(sedit::BaseFieldGold,L"금",76),num(sedit::BaseFieldFood,L"군량",84),num(sedit::BaseFieldMorale,L"사기",52),
        num(sedit::BaseFieldDurability,L"내구",64),num(sedit::BaseFieldGateCap,L"최대 내구",76),{PcBar,L"남은 내구",84,0},
        num(ChipSum+sedit::AreaFieldCommerce,L"금 산출",72),num(ChipSum+sedit::AreaFieldFarm,L"군량 산출",76),num(ChipSum+sedit::AreaFieldBarracks,L"병사 산출",76),num(ChipSum+sedit::AreaFieldPopulation,L"인구",92),num(ChipSum+sedit::AreaFieldSecurity,L"치안",52)};
    double x=6;for(TableCol &k:c) {k.x=x;x+=k.w;}
    return c;
}
static bool place_field_on(const sedit::World &w,unsigned pl,unsigned f) {   // it can be written here
    if(!chip_on(w,pl,f))return false;
    if(f==sedit::BaseFieldDurability)return sedit::building_at(w,pl)!=nullptr;
    return f!=sedit::BaseFieldGateCap || !sedit::city_number(pl) || !limits::refused();
}
static long long place_low(unsigned f) {return f==sedit::BaseFieldGateCap?100:0;}
static unsigned place_rank(const sedit::World &w,unsigned a) {const unsigned k=sedit::area_kind_now(w,a);return k==sedit::TerrainCity?0u:k==sedit::TerrainGate?1u:2u;}
static std::wstring place_table_word(const sedit::World &w,unsigned a,unsigned code) {
    const unsigned pl=place_of_area(w,a),own=pl&PlaceTown?0u:pl,home=own?own:area_home_base(w,a);
    if(place_table_number(code)) {const unsigned f=code-PcNum;return place_field_on(w,pl,f)?grouped(static_cast<unsigned long long>(chip_value(w,pl,f))):std::wstring(L"—");}
    switch(code) {
    case PcName:return place_shown_name(w,a);
    case PcOwner: {if(!own && area_neutral_now(a) && sedit::area_can_be_neutral(w,a))return L"무소속";const unsigned f=home?sedit::base_force(w,home):0u;return f?force_name(w,f):std::wstring(L"—");}
    case PcKind: {
        static const wchar_t *const sizes[sedit::CitySizeMax]={L"소규모 성",L"중규모 성",L"대규모 성",L"거대 성"};
        if(own && sedit::city_number(own)) {const unsigned s=sedit::read_base_field(w,own,sedit::BaseFieldSize);return s>=1 && s<=sedit::CitySizeMax?std::wstring(sizes[s-1]):std::wstring(L"성");}
        const unsigned city=area_home_base(w,a);return std::wstring(menu::kind_word(sedit::area_kind_now(w,a)))+(city && city!=own?L" · "+base_name(w,city):std::wstring());
    }
    case PcBar:if(own && sedit::building_at(w,own)) {const long long cap=chip_value(w,own,sedit::BaseFieldGateCap);return cap?std::to_wstring(chip_value(w,own,sedit::BaseFieldDurability)*100/cap)+L"%":std::wstring(L"—");}return L"—";
    default:return L"";
    }
}
static void places_edited(const sedit::World &w,std::vector<uint8_t> &out) {   // 「고친 것만 보기」
    out.assign(sedit::MaxArea+1,static_cast<uint8_t>(0));
    const auto mark=[&](unsigned a) {if(a && a<out.size())out[a]=1;};const auto base=[&](unsigned b) {if(sedit::base_at(w,b))mark(base_area_of(w,b));};
    for(const sedit::Op &o:edit::current.ops)switch(o.kind) {
    case sedit::OpKind::BaseFieldSet:case sedit::OpKind::BaseOwner:base(o.a);break;
    case sedit::OpKind::AreaFieldSet:case sedit::OpKind::AreaCreate:case sedit::OpKind::AreaKind:case sedit::OpKind::AreaMove:mark(o.a);break;
    case sedit::OpKind::PlaceName:if(sedit::place_is_base(o.a))base(sedit::place_id(o.a));else mark(sedit::place_id(o.a));break;
    default:break;
    }
}
static bool place_passes(const sedit::World &w,unsigned a) {   // the buttons above the table
    const unsigned k=sedit::area_kind_now(w,a);
    if(m.t_show && k!=(m.t_show==1?sedit::TerrainCity:m.t_show==2?sedit::TerrainGate:m.t_show==3?sedit::TerrainTown:sedit::TerrainPort))return false;
    if(m.t_hidden && !table_on(a))return false;
    if(m.pforce<0)return true;
    const unsigned home=area_home_base(w,a),own=area_place_base(w,a),f=own?sedit::base_force(w,own):area_neutral_now(a)?0u:home?sedit::base_force(w,home):0u;return f==static_cast<unsigned>(m.pforce);
}
static void places_first_order(const sedit::World &w,std::vector<unsigned> &v) {   // cities, gates, then the towns and ports city by city
    std::sort(v.begin(),v.end(),[&](unsigned x,unsigned y) {const std::array<unsigned,3> a{place_rank(w,x),place_rank(w,x)==2?area_home_base(w,x):0u,x},b{place_rank(w,y),place_rank(w,y)==2?area_home_base(w,y):0u,y};return a<b;});
}
// ---- what is chosen: one = its card is open in the panel, several = the page for all of them
static unsigned places_open_area(const sedit::World &w) {return m.place_sel?m.place_sel:m.base_detail?base_area_of(w,m.base_detail):0u;}
static void places_settle() {
    const sedit::World w=game_world();
    if(m.t_count==1) {const unsigned a=table_chosen()[0],own=area_place_base(w,a);if(places_open_area(w)!=a) {if(own)choose_base(own);else choose_town(a);}}
    else choose_base(0);
}
static void places_choose(unsigned a) {   // this one row
    for(const unsigned n:table_chosen())table_mark(n,false);
    table_mark(a,true);m.t_anchor=a;++m.t_sel_serial;places_settle();reveal[LTable]=static_cast<int>(a);
}
static void places_follow(const sedit::World &w) {   // a button of the card opened another place, or the chosen one is gone
    for(const unsigned n:table_chosen())if(!place_here(w,n)) {table_mark(n,false);++m.t_sel_serial;}
    if(m.t_count>1 || m.put_pick)return;
    const unsigned a=places_open_area(w);if(a?table_on(a):!m.t_count)return;
    for(const unsigned n:table_chosen())table_mark(n,false);
    if(a) {table_mark(a,true);m.t_anchor=a;reveal[LTable]=static_cast<int>(a);}
    ++m.t_sel_serial;++rev;
}
static std::vector<unsigned> places_walls(const sedit::World &w,bool &chosen) {   // whose walls the two buttons mean: the chosen rows, or every row that is shown
    chosen=m.t_count>1;std::vector<unsigned> v;
    for(const unsigned a:chosen?table_chosen():table_rows)if(const unsigned b=area_place_base(w,a))if(sedit::building_at(w,b))v.push_back(b);
    return v;
}
// ---- writing
static unsigned places_write(const std::vector<sedit::Op> &ops) {unsigned refused=0;return ops.empty()?0u:live_bundle(ops,refused);}   // one 되돌리기
static void places_say(const std::wstring &what,unsigned done) {session::say(done?what+L" "+std::to_wstring(done)+L"곳이 바뀌었습니다.":what+L" 바뀐 곳이 없습니다. 이미 같은 값이거나 그 값이 없는 곳입니다.");}
static void places_numbers(unsigned f,int how,long long v) {   // how 0 = to v, 1 = + v, -1 = - v
    const sedit::World w=game_world();std::vector<sedit::Op> ops;
    for(const unsigned a:table_chosen()) {
        const unsigned pl=place_of_area(w,a);if(!place_field_on(w,pl,f))continue;
        const long long now=chip_value(w,pl,f),to=std::max(place_low(f),std::min(chip_limit(w,pl,f),how?now+how*v:v));if(to==now)continue;
        ops.push_back(f>=ChipSum?sedit::Op{sedit::OpKind::AreaFieldSet,a,f-ChipSum,static_cast<uint32_t>(to)}:sedit::Op{sedit::OpKind::BaseFieldSet,pl,f,static_cast<uint32_t>(to)});
    }
    const unsigned done=places_write(ops);places_say(std::wstring(L"「")+chip_name(f)+L"」 "+(how?how>0?L"+":L"−":L"")+grouped(static_cast<unsigned long long>(v))+L":",done);
    editor_log("scenario_editor_places_many",f|(done<<8),static_cast<unsigned>(v));
}
static void places_fill() {
    const sedit::World w=game_world();bool chosen=false;std::vector<sedit::Op> ops;
    for(const unsigned b:places_walls(w,chosen)) {const long long cap=chip_value(w,b,sedit::BaseFieldGateCap);if(chip_value(w,b,sedit::BaseFieldDurability)<cap)ops.push_back(sedit::Op{sedit::OpKind::BaseFieldSet,b,sedit::BaseFieldDurability,static_cast<uint32_t>(cap)});}
    const unsigned done=places_write(ops);session::say(done?(chosen?L"고른 성과 관문 ":L"보이는 성과 관문 ")+std::to_wstring(done)+L"곳의 내구를 가득 채웠습니다.":std::wstring(L"내구가 이미 모두 가득 차 있습니다."));
}
static void places_by_size() {   // the walls the game gives a city of that size
    const sedit::World w=game_world();std::vector<sedit::Op> ops,walls;
    for(const unsigned a:table_chosen())if(const unsigned b=area_place_base(w,a))if(sedit::city_number(b) && wall_has_own_cap(b))ops.push_back(sedit::Op{sedit::OpKind::BaseFieldSet,b,sedit::BaseFieldGateCap,0});
    const unsigned done=places_write(ops);
    for(const sedit::Op &o:ops) {const long long cap=chip_value(w,o.a,sedit::BaseFieldGateCap);if(chip_value(w,o.a,sedit::BaseFieldDurability)>cap)walls.push_back(sedit::Op{sedit::OpKind::BaseFieldSet,o.a,sedit::BaseFieldDurability,static_cast<uint32_t>(cap)});}
    if(done && places_write(walls) && !edit::undo.empty())edit::undo.back().joined=true;
    places_say(L"최대 내구를 규모대로:",done);
}
static void places_size(unsigned size) {
    const sedit::World w=game_world();std::vector<sedit::Op> ops;
    for(const unsigned a:table_chosen())if(const unsigned b=area_place_base(w,a))if(sedit::city_number(b) && sedit::read_base_field(w,b,sedit::BaseFieldSize)!=size)ops.push_back(sedit::Op{sedit::OpKind::BaseFieldSet,b,sedit::BaseFieldSize,size});
    places_say(L"성의 규모:",places_write(ops));
}
static bool places_owner(unsigned to) {   // the force chosen for several bases; true = done here
    if(!places_on() || m.t_count<2)return false;
    const sedit::World w=game_world();std::vector<unsigned> bases;for(const unsigned a:table_chosen())if(const unsigned b=area_place_base(w,a))if(sedit::base_force(w,b)!=to)bases.push_back(b);
    std::vector<sedit::Op> ops;for(const unsigned b:bases)ops.push_back(sedit::Op{sedit::OpKind::BaseOwner,b,to,0});
    unsigned done=0;const size_t before=edit::undo.size();
    if(!ops.empty() && live_structure_ops(ops))done=static_cast<unsigned>(ops.size());
    else {m.owner_force=static_cast<int>(to);for(const unsigned b:bases)if(sedit::base_force(w,b)!=to) {apply_base_owner(w,b);done+=sedit::base_force(game_world(),b)==to?1u:0u;}}   // one of them cannot be given: each by itself, a ruler moves first
    m.owner_target=0;m.base_mode=1;m.tool=ToolNone;size_t steps=edit::undo.size()-before;
    if(steps>1 && steps<=60) {for(size_t i=before+1;i<edit::undo.size();++i)edit::undo[i].joined=true;steps=1;}
    session::say(L"성과 관문 "+std::to_wstring(done)+L"곳의 주인을 바꿨습니다."+(done<bases.size()?L" "+std::to_wstring(bases.size()-done)+L"곳은 세력의 마지막 거점이거나 군단장이 있어 그대로입니다.":L"")+(steps>1?L" 되돌리기는 "+std::to_wstring(steps)+L"번입니다.":L""));
    return true;
}
// ---- cells
static bool place_cell_edit(unsigned a,unsigned code) {   // typing starts in the cell
    const sedit::World w=game_world();const unsigned pl=place_of_area(w,a),f=code-PcNum;if(!place_table_number(code) || !place_field_on(w,pl,f))return false;
    m.num_arg=TableNum;m.num_about=about_of(AbArea,a);num_meta[num_key(m.num_about,TableNum)]=NumMeta{chip_value(w,pl,f),place_low(f),chip_limit(w,pl,f)};
    start_text(TfNum,0,m.num_about);if(m.text_field!=TfNum)return false;
    m.t_cell=((a<<8)|code)+1;reveal[LTable]=static_cast<int>(a);return true;
}
static void place_cell_typed(unsigned cell,const std::wstring &t) {
    std::wstring digits;bool plus=false,minus=false;
    for(wchar_t c:t) {if(c>=L'0' && c<=L'9')digits+=c;else if(digits.empty() && c==L'+')plus=true;else if(digits.empty() && c==L'-')minus=true;}
    if(digits.empty() || digits.size()>9)return;
    places_numbers(((cell-1)&255u)-PcNum,plus?1:minus?-1:0,std::stoll(digits));
}
static void place_name_next(int dir) {   // Tab in a name: the next row
    const unsigned about=m.text_about;end_text(true);const int row=about>>24==AbArea?table_row_of(about&0xFFFFFFu):-1,to=row+dir;
    if(row<0 || to<0 || to>=static_cast<int>(table_rows.size())) {drop_focus();return;}
    const unsigned a=table_rows[static_cast<size_t>(to)];places_choose(a);start_text(TfPlace,0,about_of(AbArea,a));if(m.text_field!=TfPlace)drop_focus();else InterlockedExchange(&text_focus,1);
}
static void places_move(int dx,int dy) {   // Enter, Tab, up, down
    const unsigned cell=m.t_cell;if(m.text_field)end_text(true);
    if(!cell) {
        drop_focus();const std::vector<unsigned> now=table_chosen();const int row=now.empty()?-1:table_row_of(dy>0?now.back():now.front());if(table_rows.empty() || !dy)return;
        places_choose(table_rows[static_cast<size_t>(std::max(0,std::min(static_cast<int>(table_rows.size())-1,row<0?0:row+dy)))]);return;
    }
    const unsigned a=(cell-1)>>8,code=(cell-1)&255u;int row=table_row_of(a);const std::vector<TableCol> cols=place_cols();size_t c=0;while(c<cols.size() && cols[c].code!=code)++c;
    bool on=false;
    if(row>=0 && c<cols.size() && m.t_count==1)for(unsigned tries=0;tries<1000 && !on;++tries) {   // towns have no troops: on to the next row that has the number
        if(dx) {do {c=dx>0?(c+1)%cols.size():(c+cols.size()-1)%cols.size();if((dx>0 && !c) || (dx<0 && c+1==cols.size()))row+=dx;}while(!place_table_number(cols[c].code));}
        else row+=dy;
        if(row<0 || row>=static_cast<int>(table_rows.size()))break;
        const unsigned to=table_rows[static_cast<size_t>(row)];const sedit::World w=game_world();if(!place_field_on(w,place_of_area(w,to),cols[c].code-PcNum))continue;
        if(to!=a)places_choose(to);
        on=place_cell_edit(to,cols[c].code);
    }
    if(on)InterlockedExchange(&text_focus,1);else drop_focus();
}
static void place_cell_press(unsigned arg,bool shift) {
    const unsigned a=arg>>8,code=arg&255u;const bool ctrl=key_down(VK_CONTROL);if(m.text_field)end_text(true);
    const int row=table_row_of(a);if(row<0) {drop_focus();return;}
    m.owner_target=0;m.base_mode=1;
    if(code==PcCheck || code==PcIcon || code==PcKind || shift || ctrl) {
        drop_focus();table_before=m.t_on;if(!ctrl && !shift && code!=PcCheck)table_before.clear();
        table_select(row,shift,ctrl,code==PcCheck);m.t_drag=row+1;table_last=row;m.t_drag_off=!table_on(a);return;
    }
    if(code==PcName) {
        if(m.t_count!=1 || !table_on(a))places_choose(a);
        start_text(TfPlace,0,about_of(AbArea,a));if(m.text_field!=TfPlace)drop_focus();return;
    }
    if(!table_on(a))places_choose(a);
    if(place_table_number(code) || code==PcBar) {if(!place_cell_edit(a,code==PcBar?PcNum+sedit::BaseFieldDurability:code))drop_focus();return;}
    drop_focus();
    if(code==PcOwner) {
        const unsigned b=area_place_base(game_world(),a);if(!b) {session::say(L"마을과 항구의 주인은 딸린 성을 따릅니다. 성의 주인을 바꾸세요.");return;}
        m.owner_target=b;m.base_mode=0;scroll[LForces]=0;
    }
}
// ---- drawing
static void place_row(const sedit::World &w,const std::vector<TableCol> &cols,unsigned a,double y,bool odd) {
    using namespace gfx;const About about(AbArea,a);const unsigned pl=place_of_area(w,a),kind=sedit::area_kind_now(w,a);const bool on=table_on(a);
    fill(2,y,TableW-18,TableRow,on?tone::RowSel:odd?tone::Field:tone::Paper);
    for(const TableCol &c:cols) {
        const unsigned arg=(a<<8)|c.code;const bool number=place_table_number(c.code),live=!number || place_field_on(w,pl,c.code-PcNum),hv=live && hovering(number?HNumCell:HCell,arg);
        if(c.code==PcCheck) {frame(c.x+7,y+8,16,16,hv?tone::Gold:tone::GoldDim);if(on)fill(c.x+10,y+11,10,10,tone::AccentHi);}
        else if(c.code==PcIcon)draw_icon(kind==sedit::TerrainCity?editor_icons::Castle:kind==sedit::TerrainGate?editor_icons::Gate:kind==sedit::TerrainPort?editor_icons::Port:editor_icons::Village,c.x+4,y+4,TableRow-8,hv?tone::White:tone::Wall);
        else if(c.code==PcName) {
            const std::wstring name=place_shown_name(w,a);
            if(editing_field(TfPlace,0)) {text_box(c.x,y,c.w,TableRow-1,TfPlace,0,name,L"이름",48);text(c.x+c.w-48,y,42,TableRow-4,std::to_wstring(m.text.size())+L"/"+std::to_wstring(place_name_limit(a)),FTiny,tone::BoxHint,DT_RIGHT);continue;}
            if(hv)fill(c.x,y+2,c.w-4,TableRow-5,tone::White);
            fit_text(c.x+6,y,c.w-16,TableRow,name,FBody,hv?tone::BoxInk:on?tone::AccentHi:tone::Text,DT_LEFT);
            fill(c.x+6,y+TableRow-6,std::min(c.w-16,std::max(28.0,text_width(name,FBody)/s)),2,tone::Type);   // the blue line of what is written in
        } else if(c.code==PcBar) {
            if(pl&PlaceTown || !sedit::building_at(w,pl))continue;
            const long long now=chip_value(w,pl,sedit::BaseFieldDurability),cap=std::max(1ll,chip_value(w,pl,sedit::BaseFieldGateCap));const double part=std::max(0.0,std::min(1.0,static_cast<double>(now)/static_cast<double>(cap)));
            fill(c.x+4,y+11,c.w-8,10,tone::PaperLow);fill(c.x+5,y+12,(c.w-10)*part,8,wall_tone(now,cap));frame(c.x+4,y+11,c.w-8,10,hv?tone::White:tone::GoldDim);
        } else {
            const std::wstring t=place_table_word(w,a,c.code);
            if(m.t_cell==arg+1 && m.text_field==TfNum) {
                white_box(c.x,y+1,c.w,TableRow-2,true);fit_text(c.x+3,y,c.w-6,TableRow-2,(m.text.empty()?t:m.text)+L"|",FNum,m.text.empty()?tone::BoxHint:tone::BoxInk,DT_CENTER);continue;
            }
            if(hv)frame(c.x+1,y+2,c.w-2,TableRow-4,tone::Gold);
            const bool low=c.code==PcNum+sedit::BaseFieldDurability && live && chip_value(w,pl,sedit::BaseFieldDurability)*100<chip_value(w,pl,sedit::BaseFieldGateCap)*35;
            fit_text(c.x+4,y,c.w-8,TableRow,t,number?FBody:FSmall,t==L"—"?tone::Off:low?wall_tone(0,1):tone::Text,number?DT_CENTER:DT_LEFT);
        }
        if(live)hot(c.x,y,c.w,TableRow,number?HNumCell:HCell,arg);
    }
    fill(2,y+TableRow-1,TableW-18,1,tone::Row);
}
static void places_toolbar(const sedit::World &w) {   // the second row of the tool bar
    using namespace gfx;static const wchar_t *const kinds[5]={L"전체",L"성",L"관문",L"마을",L"항구"};
    search_box(LTable,10,9,220);
    for(unsigned k=0;k<5;++k)button(234+k*60.0,8,56,32,kinds[k],HTView,k,true,m.t_show==k,SPlain,FSmall);
    button(542,8,28,32,L"◀",HForceStep,0);fill(572,8,126,32,tone::Field);fit_text(576,8,118,32,force_filter_name(w,m.pforce),FSmall,m.pforce>=0?tone::AccentHi:tone::Text,DT_CENTER);button(700,8,28,32,L"▶",HForceStep,1);
    button(736,8,120,32,L"고친 곳만 보기",HAct,ActTableOnly,true,m.t_only,SPlain,FSmall);
    {const Why why(L"먼저 표에서 거점을 고르세요.");button(860,8,120,32,L"고른 곳만 보기",HAct,ActTableHidden,m.t_count || m.t_hidden,m.t_hidden,SPlain,FSmall);}
    bool chosen=false;const bool any=!places_walls(w,chosen).empty();const Why why(L"보이는 줄에 성이나 관문이 없습니다.");
    button(1000,8,190,32,chosen?L"고른 곳 내구 가득 채우기":L"내구 모두 가득 채우기",HAct,ActPlacesFull,any,false,SPlain,FSmall);
    button(1194,8,192,32,L"최대 내구 한 번에 ▶",HAct,ActPlacesCaps,any,false,SPlain,FSmall);
}
static void places_foot(double y) {
    using namespace gfx;
    text(14,y+4,330,34,L"거점 "+std::to_wstring(table_rows.size())+L"곳  ·  고른 거점 "+std::to_wstring(m.t_count)+L"곳",FBody,m.t_count?tone::AccentHi:tone::Text);
    {const Why why(L"보이는 거점이 없습니다.");button(350,y+6,126,30,L"보이는 곳 모두",HAct,ActTableAll,!table_rows.empty(),false,SPlain,FSmall);}
    {const Why why(L"고른 거점이 없습니다.");button(484,y+6,104,30,L"고르기 풀기",HAct,ActTableNone,m.t_count!=0,false,SPlain,FSmall);}
    text(600,y+4,782,34,L"제목 = 정렬  ·  이름과 숫자를 누르면 쓰기  ·  그림을 끌기 = 여러 곳  ·  Shift = 여기까지  ·  Ctrl = 하나씩 더",FSmall,tone::Muted,DT_RIGHT);
}
static void places_bulk(const sedit::World &w) {   // several rows are chosen
    using namespace gfx;const std::vector<unsigned> all=table_chosen();
    text(GridL,104,GridW,34,L"고른 거점 "+std::to_wstring(all.size())+L"곳",FTitle,tone::Title);
    std::wstring names;unsigned cities=0,walls=0;for(const unsigned a:all) {const unsigned b=area_place_base(w,a);cities+=b && sedit::city_number(b);walls+=b && sedit::building_at(w,b);if(names.size()<60)names+=(names.empty()?L"":L", ")+place_shown_name(w,a);}
    para(GridL,138,GridW,46,names+(names.size()>=60?L" …":L""),FSmall,tone::Muted);
    static const unsigned items[12]={sedit::BaseFieldTroops,sedit::BaseFieldGold,sedit::BaseFieldFood,sedit::BaseFieldMorale,sedit::BaseFieldDurability,sedit::BaseFieldGateCap,ChipSum+sedit::AreaFieldCommerce,ChipSum+sedit::AreaFieldFarm,
        ChipSum+sedit::AreaFieldBarracks,ChipSum+sedit::AreaFieldPopulation,ChipSum+sedit::AreaFieldSecurity,ChipSum+sedit::AreaFieldBuildCap};
    card_head(190,L"무엇을 바꿀까요");
    for(unsigned k=0;k<12;++k)grid_button(4,k%4,220+(k/4)*38.0,chip_name(items[k]),items[k],true,m.t_place==items[k],SPlain,HTItem,32);
    num_stepper(GridL,340,L"숫자",m.t_put,0,999999,0xE01,true,78);
    text(grid_x(2,1),340,grid_w(2),28,L"숫자를 누르면 직접 씁니다",FTiny,tone::Muted,DT_RIGHT);
    grid_button(3,0,376,L"이 값으로",ActBulkSet,true,false,SPrimary);grid_button(3,1,376,L"더하기",ActBulkAdd);grid_button(3,2,376,L"빼기",ActBulkSub);
    fit_text(GridL,412,GridW,24,L"값이 없는 곳은 건너뜁니다. 예: 마을에는 병사가 없습니다.",FTiny,tone::Muted,DT_LEFT);
    card_line(442);card_head(448,(L"내구 (성과 관문 "+std::to_wstring(walls)+L"곳)").c_str());
    {const Why why(L"고른 곳에 성이나 관문이 없습니다.");grid_button(2,0,480,L"내구 가득 채우기",ActPlacesFull,walls!=0);}
    {const Why why(L"고른 곳에 성이 없습니다.");grid_button(2,1,480,L"최대 내구를 규모대로",ActWallBySize,cities!=0);
     card_line(522);card_head(528,(L"성의 규모 (성 "+std::to_wstring(cities)+L"곳)").c_str());static const wchar_t *const sizes[sedit::CitySizeMax]={L"소규모",L"중규모",L"대규모",L"거대"};
     for(unsigned k=0;k<sedit::CitySizeMax;++k)grid_button(4,k,560,sizes[k],ActSize1+k,cities!=0);}
    card_line(602);card_head(608,L"주인");{const Why why(L"고른 곳에 성이나 관문이 없습니다.");grid_button(1,0,640,L"고른 성과 관문의 주인 바꾸기 ▶",ActOwnerPick,walls!=0);}
    para(GridL,690,GridW,110,L"표에서 고른 줄의 숫자 하나를 고쳐도 고른 곳이 모두 바뀝니다. 한 번 누른 일은 「되돌리기」 한 번(Ctrl+Z)으로 모두 돌아갑니다. 숫자는 거점마다 자기 한계 안으로 맞춰집니다.",FSmall,tone::Muted);
}
static void body_places(const sedit::World &w) {
    using namespace gfx;
    back_button_new(w,grid_x(3,0),64,grid_w(3));{const Why why(L"먼저 표에서 거점 하나를 고르세요.");grid_button(3,1,64,L"지도에서 보기",ActTableMap,m.t_count==1);}{const Why why(L"고른 거점이 없습니다.");grid_button(3,2,64,L"고르기 풀기",ActTableNone,m.t_count!=0);}
    if(m.t_count==1 || (m.t_count>1 && m.base_mode==0 && m.owner_target) || m.copy_pick==CopyNewPerson) {officers_page(w);return;}
    if(m.t_count>1) {places_bulk(w);return;}
    text(GridL,104,GridW,34,L"성·관문·마을·항구",FTitle,tone::Title);
    para(GridL,142,GridW,250,L"표의 이름을 누르면 그 자리에서 새 이름을 씁니다. Tab을 누르면 다음 줄의 이름으로 갑니다.\n\n숫자를 누르면 그 자리에서 씁니다. Enter는 아래 줄, Tab은 옆 칸입니다. +100이나 −100처럼 쓰면 더하고 뺍니다.\n\n그림이나 종류를 누르면 그 거점의 카드가 여기에 열립니다. 여러 줄을 고르면 한꺼번에 고칩니다.",FSmall,tone::Text);
    card_line(404);card_head(410,L"한꺼번에");bool chosen=false;const bool any=!places_walls(w,chosen).empty();const Why why(L"보이는 줄에 성이나 관문이 없습니다.");
    grid_button(1,0,442,L"보이는 성과 관문의 내구를 가득 채우기",ActPlacesFull,any);grid_button(1,0,480,L"보이는 성과 관문의 최대 내구 바꾸기 ▶",ActPlacesCaps,any);
}
// ---- presses
static bool places_press(const Event &e) {   // true = done here
    switch(e.id) {
    case HTView:m.t_show=e.arg%5;++table_serial;scroll[LTable]=0;return true;
    case HTItem:m.t_place=e.arg;m.t_put=e.arg==sedit::BaseFieldMorale || e.arg==ChipSum+sedit::AreaFieldSecurity?100:e.arg==ChipSum+sedit::AreaFieldBuildCap?10:e.arg==sedit::BaseFieldDurability || e.arg==sedit::BaseFieldGateCap?5000:e.arg>=ChipSum && e.arg!=ChipSum+sedit::AreaFieldPopulation?500:10000;return true;
    case HForceStep:m.pforce=step_force_filter(game_world(),m.pforce,e.arg?1:-1);++table_serial;scroll[LTable]=0;return true;
    case HAct:break;
    default:return false;
    }
    const sedit::World w=game_world();
    switch(e.arg) {
    case ActTableOnly:m.t_only=!m.t_only;++table_serial;scroll[LTable]=0;return true;
    case ActTableAll: {bool all=!table_rows.empty();for(const unsigned a:table_rows)all=all && table_on(a);for(const unsigned a:table_rows)table_mark(a,!all);++m.t_sel_serial;places_settle();return true;}
    case ActTableNone:case ActBaseBack:for(const unsigned a:table_chosen())table_mark(a,false);m.t_hidden=false;++m.t_sel_serial;places_settle();return true;
    case ActTableMap:if(const unsigned a=places_open_area(w)) {const unsigned b=area_place_base(w,a);set_tab(TabBase);if(b)choose_base(b);else choose_town(a);look_at(area_centre(w,a));}return true;
    case ActPlacesFull:places_fill();return true;
    case ActPlacesCaps: {
        if(m.t_count<2) {bool chosen=false;const std::vector<unsigned> walls=places_walls(w,chosen);for(const unsigned a:table_chosen())table_mark(a,false);for(const unsigned b:walls)table_mark(base_area_of(w,b),true);++m.t_sel_serial;places_settle();}
        m.owner_target=0;m.base_mode=1;m.t_place=sedit::BaseFieldGateCap;m.t_put=5000;return true;
    }
    default:break;
    }
    if(m.t_count<2)return false;   // the card of the one that is open does the rest
    switch(e.arg) {
    case ActBulkSet:places_numbers(m.t_place,0,m.t_put);return true;
    case ActBulkAdd:places_numbers(m.t_place,1,m.t_put);return true;
    case ActBulkSub:places_numbers(m.t_place,-1,m.t_put);return true;
    case ActWallBySize:places_by_size();return true;
    case ActSize1:case ActSize2:case ActSize3:case ActSize4:places_size(e.arg-ActSize1+1);return true;
    case ActOwnerPick:for(const unsigned a:table_chosen())if(const unsigned b=area_place_base(w,a)) {m.owner_target=b;m.base_mode=0;scroll[LForces]=0;break;}return true;
    default:return false;
    }
}
static bool places_escape() {
    if(m.owner_target) {m.owner_target=0;m.base_mode=1;return true;}
    if(m.put_pick || m.copy_pick || m.base_tactic)return false;   // the list of the card first
    if(m.t_count) {for(const unsigned a:table_chosen())table_mark(a,false);m.t_hidden=false;++m.t_sel_serial;places_settle();return true;}
    set_tab(TabBase);return true;
}
static void places_leave() {   // a button of the card waits for a press on the map: the map comes
    if(!places_on() || m.tool==ToolNone || m.tool==ToolBaseDetail)return;
    const sedit::World w=game_world();const unsigned a=m.area?m.area:places_open_area(w);m.table=m.t_filters=false;m.t_field=0;if(a)look_at(area_centre(w,a));++map_rev;++rev;
}
