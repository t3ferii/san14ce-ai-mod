// The redesigned screen of the scenario editor (user 2026-12-18 「12시에 무장, 영역, 지형 메뉴를 선택할 수 있게 … UI전체적으로 갈아엎고 지도랑 실시간으로
// interactive하게」, 2026-12-19 「제안대로 진행해줘」; docs/SCENARIO_EDITOR_REDESIGN.md). Included by scenario_editor_ui.inl inside namespace panel (new_ui).
//  - mode bar (12시): 무장 / 영역 / 지형 = m.tab TabBase / TabArea / TabTerrain; 자료 ▼ (top right) opens the other pages.
//  - the panel shows the page of the mode; the guide line (bottom middle) says what a click does now; save, undo and leave stand bottom right.
//  - 영역: the chosen area has an orange border on the ground (scenario_editor_overlay.inl) and grows or shrinks under the pressed mouse.
//  - 무장: numbers beside the name of every city and gate (wheel = step, click = type, Shift + click = several at once).
// Each of these small pictures is a surface: its own bitmap, hot rectangles and key, drawn again only when its key changes.
struct Hasher {
    uint64_t h=1469598103934665603ull;
    Hasher &add(uint64_t v) {for(int i=0;i<8;++i) {h=(h^((v>>(i*8))&255u))*1099511628211ull;}return *this;}
    Hasher &add(const std::wstring &t) {add(static_cast<uint64_t>(t.size()));for(wchar_t c:t)h=(h^static_cast<uint16_t>(c))*1099511628211ull;return *this;}
};
static uint64_t u64(uint64_t v) {return v;}
struct Canvas {
    HDC dc=nullptr;HBITMAP bitmap=nullptr;HGDIOBJ first=nullptr;uint32_t *bits=nullptr;int width=0,height=0;
    void swap() {   // the panel's drawing functions work on this bitmap until the second call
        std::swap(gfx::dc,dc);std::swap(gfx::bitmap,bitmap);std::swap(gfx::first_bitmap,first);std::swap(gfx::bits,bits);std::swap(gfx::width,width);std::swap(gfx::height,height);
    }
};
// draw() on a bitmap of dw x dh design units, then take(bits, w, h); fresh holds the hot rectangles of the drawing.
template<class Draw,class Take> static void on_canvas(Canvas &c,double dw,double dh,uint64_t hover,Draw draw,Take take,bool clear=true) {
    std::vector<HotRect> keep;keep.swap(fresh);const uint64_t hover_was=hover_now;const bool pad_was=pad_at.on;const double ox=gfx::ox,oy=gfx::oy,bottom=gfx::bottom;
    c.swap();
    if(gfx::ensure(gfx::X(dw),gfx::X(dh))) {
        gfx::ox=gfx::oy=gfx::bottom=0;hover_now=hover;
        if(clear)gfx::fill_dev(0,0,gfx::width,gfx::height,tone::Paper);   // the table draws over what it drew before
        draw();
        GdiFlush();SelectObject(gfx::dc,GetStockObject(SYSTEM_FONT));   // the faces can go when the size changes
        take(gfx::bits,gfx::width,gfx::height);
    }
    c.swap();
    gfx::ox=ox;gfx::oy=oy;gfx::bottom=bottom;fresh.swap(keep);hover_now=hover_was;pad_at.on=pad_was;
}
static Canvas surface_canvas[SurfCount],chip_canvas[3];
static uint64_t surface_key[SurfCount];
static void hide_surface(unsigned id) {
    if(!surfaces[id].rev)return;
    AcquireSRWLockExclusive(&lock);surfaces[id].rev=0;surfaces[id].hots.clear();ReleaseSRWLockExclusive(&lock);
}
static uint64_t hover_on(LONG place) {return InterlockedCompareExchange(&over_surface,0,0)==place && !InterlockedCompareExchange(&over_menu,0,0)?static_cast<uint64_t>(InterlockedCompareExchange64(&hover_key,0,0)):0;}
template<class Draw> static void put_surface(unsigned id,double dw,double dh,int x,int y,Hasher key,Draw draw) {
    const uint64_t hover=hover_on(static_cast<LONG>(id));
    key.add(hover).add(static_cast<uint64_t>(dw*16)).add(static_cast<uint64_t>(dh*16)).add(u64(static_cast<uint32_t>(x))).add(u64(static_cast<uint32_t>(y))).add(static_cast<uint64_t>(gfx::s*100000));
    if(surfaces[id].rev && surface_key[id]==key.h)return;
    on_canvas(surface_canvas[id],dw,dh,hover,[&]{draw();gfx::frame(0,0,dw,dh,tone::Gold,2);},[&](const uint32_t *bits,int w,int h) {
        AcquireSRWLockExclusive(&lock);
        Surface &s=surfaces[id];const size_t n=static_cast<size_t>(w)*static_cast<size_t>(h);
        s.px.resize(n);for(size_t i=0;i<n;++i)s.px[i]=bits[i]|(255u<<24);
        s.x=x;s.y=y;s.w=w;s.h=h;s.hots.swap(fresh);
        s.rev=++surface_serial;if(!s.rev)s.rev=++surface_serial;
        ReleaseSRWLockExclusive(&lock);
        surface_key[id]=key.h;
    });
}
static void draw_icon(unsigned icon,double x,double y,double size,uint32_t c) {   // scenario_editor_icons.h: 56 x 56 alpha, averaged down
    const int x0=gfx::XP(x),y0=gfx::Y(y),n=gfx::X(size);if(n<=0 || icon>=editor_icons::Count)return;
    const char *a=editor_icons::alpha[icon];const int side=editor_icons::Side;
    const auto at=[&](int u,int v) {const char d=a[v*side+u];return static_cast<unsigned>(d>='A'?d-'A'+10:d-'0');};
    for(int j=0;j<n;++j)for(int i=0;i<n;++i) {
        const int px=x0+i,py=y0+j;if(px<0 || py<0 || px>=gfx::width || py>=gfx::height)continue;
        const int u0=i*side/n,v0=j*side/n,u1=std::max(u0+1,(i+1)*side/n),v1=std::max(v0+1,(j+1)*side/n);
        unsigned sum=0,k=0;for(int v=v0;v<v1 && v<side;++v)for(int u=u0;u<u1 && u<side;++u) {sum+=at(u,v);++k;}
        if(!k || !sum)continue;
        uint32_t &p=gfx::bits[static_cast<size_t>(py)*static_cast<size_t>(gfx::width)+static_cast<size_t>(px)];
        p=gfx::mix(p&0xFFFFFFu,c,std::min(255u,sum*17/k));
    }
}
// ---- mode
enum Mode:int {ModeOfficers=0,ModeArea,ModeGround,ModeData,ModeTable};
static int ui_mode() {
    if(m.table)return ModeTable;   // baseid-79 집중 편집
    if(m.tab==TabArea)return ModeArea;
    if(m.tab==TabTerrain)return ModeGround;
    return m.tab==TabBase && m.base_mode!=2?ModeOfficers:ModeData;
}
struct DataPage {int tab;const wchar_t *name;};
static const DataPage data_pages[]={{TabForce,L"세력"},{TabPost,L"관직"},{TabTrait,L"개성"},{TabTactic,L"전법"},{TabTreasure,L"명품"},{TabFormation,L"진형"},
    {TabGeo,L"지역이점"},{TabTrade,L"교역"},{TabBase,L"규모별 상한"},{TabInfo,L"시나리오 정보"},
    {TabChanges,L"고친 곳"},{TabPreset,L"프리셋"},{TabFind,L"찾기"}};
constexpr unsigned DataPages=sizeof(data_pages)/sizeof(data_pages[0])-1;   // 찾기 has its own button
static const wchar_t *data_name() {for(const DataPage &p:data_pages)if(p.tab==m.tab)return p.name;return L"자료";}
static unsigned base_area_of(const sedit::World &w,unsigned b) {   // the area a city or a gate stands on
    uint8_t *bd=b?sedit::building_at(w,b):nullptr;if(!bd || !sedit::base_at(w,b))return 0;
    const unsigned a=sedit::cell_area(w,sedit::field<uint16_t>(bd,sedit::off::BuildingCell));
    return sedit::area_at(w,a)?a:0u;
}
static unsigned area_centre(const sedit::World &w,unsigned a) {uint8_t *o=sedit::area_at(w,a);return o?sedit::field<uint16_t>(o,sedit::off::AreaCenter):sedit::HexCount;}
static void look_at(unsigned hex) {   // the map moves there (453570, the call of the 군사 보고 and the 포위점령 helper)
#ifndef SEDIT_HARNESS
    if(hex<sedit::HexCount && image && GA(GA_453570))fn<unsigned long long(__fastcall *)(unsigned,int,int,double,double,int)>(GA_453570)(hex,1,500,-1.0,-1.0,1);
#else
    (void)hex;
#endif
}
static void choose_area(unsigned a) {
    m.area=m.menu_area=m.base_area=a;m.cut=false;m.place_page=m.area_base_pick=m.siege_page=false;m.check_page=0;m.tool=ToolNone;scroll[LAreaNear]=0;
}
static void choose_base(unsigned b) {
    m.base_detail=b;m.base_mode=1;m.put_pick=false;m.put_sel.clear();m.owner_target=0;m.people_all=false;m.tool=ToolNone;close_person();
    scroll[LBaseOfficers]=scroll[LBaseAreas]=0;m.base_area=0;
}
static void enter_tab(int tab) {   // set_tab of the new screen; what was chosen stays chosen across the three modes
    const sedit::World w=game_world();const int from=ui_mode();
    if(m.table) {m.table=m.t_pages=m.t_filters=false;m.t_field=0;close_person();}
    if(tab==TabPerson) {tab=TabBase;m.people_all=true;}
    if(tab==TabBase) {if(from==ModeArea && m.area)if(const unsigned b=area_place_base(w,m.area))m.base_detail=b;if(m.base_mode==2)m.base_mode=1;}
    if(tab==TabArea && from==ModeOfficers)if(const unsigned a=base_area_of(w,m.base_detail))choose_area(a);
    if(tab==TabBase || tab==TabArea || tab==TabTerrain)m.back_tab=tab;
    if(ui_mode()!=from || m.tab!=tab)session::message.clear();   // what the last mode said is over
    m.tab=m.prev_tab=tab;m.force_mode=0;m.ground_height=false;m.link_drag=false;
    m.area_base_pick=m.put_pick=m.treasure_give=m.policy_pick=false;m.put_sel.clear();m.owner_target=0;m.tool_once=false;m.trait_pick_field=m.tactic_pick_field=-1;
    m.tool=tab==TabTerrain && m.natural_mode?ToolNatural:ToolNone;
    ++map_rev;
}
// ---- 막다른 관문 (baseid-63 「맞닿는 지역이 적어도 2개 이상이어야한다는거지」, 「경고를 띄워주고 수정할 수 있게」)
// 소속 성 정하기 · 같은 이름 (baseid-115·116, area_shape_model.h): asked about the same way, in the same box.
static std::vector<sedit::DeadGate> dead_list;static uint64_t dead_key;
static std::vector<sedit::HomeDoubt> home_list;static std::vector<sedit::NameClash> name_list;static uint64_t asked_key;   // asked_key: what the player saved as it is
static uint64_t ask_key() {
    Hasher k;for(const sedit::HomeDoubt &d:home_list)k.add(u64(d.area)).add(u64(d.home));
    for(const sedit::NameClash &c:name_list)k.add(u64(c.area)).add(c.name);
    return k.h;
}
static size_t to_check() {return dead_list.size()+home_list.size()+name_list.size();}
static void check_places(const sedit::World &w) {
    if(map_down)return;
    const uint64_t key=Hasher().add(u64(edit::current.ops.size())).add(u64(edit::undo.size())).add(u64(edit::dirty)).add(u64(reinterpret_cast<uintptr_t>(w.root))).h;
    if(key==dead_key)return;
    const size_t homes=home_list.size(),names=name_list.size();
    dead_key=key;const size_t was=dead_list.size();dead_list=sedit::dead_gates(w);home_list=sedit::home_doubts(w,edit::current.ops);name_list=sedit::name_clashes(w,edit::current.ops);
    if(home_list.size()!=homes || name_list.size()!=names) {static unsigned told;if(told<40) {++told;editor_log("scenario_editor_place_checks",static_cast<unsigned>(home_list.size()|name_list.size()<<16),home_list.empty()?0u:home_list[0].area|(home_list[0].home<<16));}}
    if(dead_list.size()!=was) {static unsigned logged;if(logged<24) {++logged;editor_log("scenario_editor_dead_gates",static_cast<unsigned>(dead_list.size()),dead_list.empty()?0u:dead_list[0].area|(dead_list[0].leads<<16));}}
}
static void made_place(const sedit::World &w,unsigned made) {   // a new place: its area stays chosen, ready to be grown
    set_tab(TabArea);choose_area(made);reveal[LAreas]=static_cast<int>(made);
    const std::wstring news=homes_news(w);
    if(sedit::area_kind_now(w,made)!=sedit::TerrainGate) {if(sedit::area_kind_now(w,made)!=sedit::TerrainCity && !news.empty())session::say(session::message+news);return;}   // a city says it itself
    const size_t n=sedit::gate_leads_to(w,made).size();
    session::say(n<sedit::GateNeedAreas?L"관문을 세웠습니다. 지나갈 수 있는 이웃 지역이 "+std::to_wstring(n)+L"곳입니다. 주황 테두리를 끌어 2곳 이상 닿게 넓히세요.":
        L"관문을 세웠습니다. 지나갈 수 있는 이웃 지역이 "+std::to_wstring(n)+L"곳입니다."+news);
}
#include "scenario_editor_faces.inl"
#include "scenario_editor_table.inl"
#include "scenario_editor_presets.inl"
static void find_first() {find_go(0);++rev;}
// ---- the panel
static double screen_height() {
    switch(ui_mode()) {
    case ModeTable:return 942;
    case ModeOfficers:return m.person<0 && m.people_all?960:m.person>=0?820:m.base_mode==0 && m.owner_target?700:740+BaseMore;
    case ModeArea:return 744;
    case ModeGround:return m.natural_mode?480:m.ground_height?602:m.ground_copy?560:670;   // te1221 round 1: the 높낮이 brushes, the 경계 row
    default:return 780;
    }
}
static void body_owner(const sedit::World &w) {
    using namespace gfx;
    const About about(AbBase,m.owner_target);
    text(24,106,340,30,L"「"+base_name(w,m.owner_target)+L"」의 새 주인",FHead,tone::Title);
    button(376,106,80,30,L"닫기",HAct,ActOwnerClose);
    std::vector<Row> forces;const unsigned now=sedit::base_force(w,m.owner_target);
    {Row r;r.text=L"공백 (빈 성으로)";r.key=L"공백 빈성";r.value=0;r.selected=!now;forces.push_back(r);}
    for(unsigned f=1;f<=sedit::MaxForce;++f)if(sedit::force_alive(w,f)) {Row r=force_row(w,f);r.order=f;r.selected=now==f;forces.push_back(r);}
    search_box(LForces,24,144,432);
    filter_rows(LForces,forces);
    list_box(LForces,24,178,432,510,forces,L"맞는 세력이 없습니다.");
}
static void body_officers(const sedit::World &w) {
    using namespace gfx;
    if(m.base_mode==0 && !m.owner_target)m.base_mode=1;
    button(24,64,104,32,L"성·관문",HAct,ActPeopleBases,true,!m.people_all,SPlain,FSmall);
    button(134,64,104,32,L"전체 무장",HAct,ActPeopleAll,true,m.people_all,SPlain,FSmall);
    button(284,64,172,32,m.chips_on?L"이름 옆 숫자 끄기":L"이름 옆 숫자 켜기",HAct,ActChips,true,false,SPlain,FSmall);
    if(m.base_mode==0) {body_owner(w);return;}
    if(m.person>=0 || m.people_all) {oy=-90;bottom=BodyBottom+BodyShift;if(m.person>=0)body_person_detail(w);else body_person_list(w);}
    else {oy=-130;bottom=BodyBottom+BaseMore;body_base_detail(w);}
}
// The areas beside the chosen one: joined ones (an army marches there) and those that only touch it.
struct Beside {unsigned area;bool joined;};
static std::vector<Beside> beside_areas(const sedit::World &w,unsigned area) {
    std::vector<Beside> out;std::vector<uint8_t> seen(sedit::MaxArea+1,static_cast<uint8_t>(0));seen[0]=1;seen[area]=1;
    const sedit::Adjacency now=sedit::read_adjacency(w,area);
    for(unsigned i=0;i<8;++i)if(const unsigned a=now.slot[i])if(a<=sedit::MaxArea && !seen[a] && sedit::area_at(w,a)) {seen[a]=1;out.push_back({a,true});}
    for(unsigned h=0;h<sedit::HexCount;++h)if(sedit::cell_area(w,h)==area) {
        for(unsigned n:sedit::hex_disc(h,1)) {const unsigned a=sedit::cell_area(w,n);if(a<=sedit::MaxArea && !seen[a] && sedit::area_at(w,a)) {seen[a]=1;out.push_back({a,false});}}
    }
    return out;
}
// 포위점령 설정 (baseid-98, user 2026-12-19 「테두리 성은 포위점령 비트란게 있어서 포위점령이 안터진다면서? 그것도 우리 시나리오 편집기에서 설정할 수 있으면 좋겠어.
// 설명을 자세하게 적어줘야할거야」): the areas 포위점령 leaves out, with what the rule does (San14Library rules_movement.md 10.1).
static bool siege_out(const sedit::World &w,unsigned a) {return sedit::read_area_field(w,a,sedit::AreaFieldEdge)!=0;}
static std::vector<unsigned> siege_city(const sedit::World &w,unsigned a) {   // every area of the city the chosen one belongs to
    const unsigned home=area_home_base(w,a);std::vector<unsigned> v;
    if(home)for(unsigned i=1;i<=sedit::MaxArea;++i)if(sedit::area_at(w,i) && area_home_base(w,i)==home)v.push_back(i);
    return v;
}
static double siege_words(double y) {
    using namespace gfx;
    const auto part=[&](const wchar_t *head,double high,const wchar_t *body) {text(24,y,432,22,head,FSmall,tone::AccentHi);para(24,y+22,432,high,body,FSmall,tone::Text);y+=high+27;};
    part(L"언제 일어나나",66,L"성·관문·항구·마을의 중심 칸을 새로 차지한 순에 판정합니다. 군주가 중랑장 이상인 세력만 할 수 있습니다. 주목, 주자사, 작위가 없는 군주는 둘러싸도 일어나지 않습니다.");
    part(L"무엇이 넘어가나",66,L"둘러싸인 지역의 땅이 한꺼번에 넘어갑니다. 둘러싸는 땅은 모두 한 세력의 것이어야 합니다. 안에 있는 적의 성과 관문, 그 둘레 2칸은 넘어가지 않으니 직접 공격해야 합니다.");
    part(L"예외 지역은 무엇이 다른가",66,L"예외 지역은 둘러싸여도 넘어가지 않습니다. 또 내 땅이 아닌 예외 지역은 빠져나갈 길이 됩니다. 그래서 그 지역과 이어진 다른 지역도 모두 포위점령되지 않습니다.");
    part(L"이렇게 쓰세요",88,L"변두리 성도 포위점령하고 싶으면 그 성의 지역을 모두 「일어남」으로 바꾸세요. 예외가 한 곳이라도 이어져 있으면 일어나지 않습니다. 오래 버티게 할 곳은 「예외」로 두세요. 이어졌는지는 길(인접선)로 봅니다.");
    return y;
}
static void body_siege(const sedit::World &w) {
    using namespace gfx;
    const About about(AbArea,m.area);
    const unsigned a=m.area;const bool out=a && siege_out(w,a);
    button(24,72,104,32,L"◀ 뒤로",HAct,ActSiegeClose,true,false,SPlain,FSmall);
    text(140,72,316,32,L"포위점령 설정",FHead,tone::Title);
    para(24,110,432,62,L"적의 지역을 내 땅으로 빈틈없이 둘러싸면 싸우지 않고 땅을 얻습니다. 원작은 지도 가장자리 65곳을 예외로 둡니다. 지도에서 보라색으로 칠한 곳이 예외 지역입니다.",FSmall,tone::Muted);
    fill(24,176,432,1,tone::GoldDim);
    if(a) {
        const std::vector<unsigned> all=siege_city(w,a);unsigned outs=0;for(unsigned i:all)outs+=siege_out(w,i);
        text(24,182,280,28,area_label(w,a),FHead,tone::Title);
        text(304,182,152,28,out?L"지금: 예외":L"지금: 일어남",FSmall,out?tone::Danger:tone::AccentHi,DT_RIGHT);
        button(24,212,212,36,L"포위점령 일어남",HAct,ActSiegeOff,true,!out);
        button(244,212,212,36,L"예외 (일어나지 않음)",HAct,ActSiegeOn,true,out);
        const unsigned home=area_home_base(w,a);
        text(24,254,212,32,home?L"「"+base_name(w,home)+L"」 지역 "+std::to_wstring(all.size())+L"곳 중 예외 "+std::to_wstring(outs)+L"곳":std::wstring(L"소속 성이 없는 지역"),FTiny,tone::Muted);
        {const Why why(L"이 성의 지역은 이미 모두 일어납니다.");button(244,254,102,32,L"모두 일어남",HAct,ActSiegeCityOff,outs>0,false,SPlain,FSmall);}
        {const Why why(L"이 성의 지역은 이미 모두 예외입니다.");button(354,254,102,32,L"모두 예외",HAct,ActSiegeCityOn,outs<all.size(),false,SPlain,FSmall);}
    } else para(24,186,432,96,L"지도에서 지역을 누르세요. 고른 지역을 한 번 더 누르면 「일어남」과 「예외」가 서로 바뀝니다.",FBody,tone::Text);
    fill(24,292,432,1,tone::GoldDim);
    std::vector<Row> rows;
    for(unsigned i=1;i<=sedit::MaxArea;++i)if(sedit::area_at(w,i) && siege_out(w,i)) {
        const unsigned home=area_home_base(w,i);Row r;r.text=area_label(w,i);r.number=r.order=i;r.value=static_cast<int>(i);r.selected=i==a;r.cycle=true;r.right=L"예외 풀기";
        r.key=r.text+L" "+(home?base_name(w,home):std::wstring());if(home)r.text+=L"  ·  "+base_name(w,home);rows.push_back(r);
    }
    button(24,298,212,32,L"자세한 설명",HAct,ActSiegeText,true,!m.siege_list);
    button(244,298,212,32,L"예외 지역 "+std::to_wstring(rows.size())+L"곳",HAct,ActSiegeList,true,m.siege_list);
    if(!m.siege_list) {siege_words(340);return;}
    search_box(LSiege,24,338,292);button(324,338,132,30,L"모두 원래대로",HAct,ActSiegeReset,true,false,SPlain,FSmall);
    sort_or_filter(LSiege,rows);
    list_box(LSiege,24,374,432,356,rows,L"예외 지역이 없습니다.");
}
static bool siege_set(const std::vector<unsigned> &areas,bool out) {   // one 되돌리기
    const sedit::World w=game_world();std::vector<sedit::Op> ops;std::vector<Piece> pieces;
    for(unsigned a:areas)if(uint8_t *o=sedit::area_at(w,a))if(siege_out(w,a)!=out) {ops.push_back(sedit::Op{sedit::OpKind::AreaFieldSet,a,sedit::AreaFieldEdge,out?1u:0u});pieces.push_back(Piece{o+sedit::AreaFlags,1});}
    return live_keyed(ops,pieces);
}
static void siege_turn(unsigned a) {
    const sedit::World w=game_world();const bool out=!siege_out(w,a);
    if(siege_set({a},out))session::say(L"「"+area_label(w,a)+(out?L"」 — 이제 포위점령이 일어나지 않습니다.":L"」 — 이제 둘러싸면 포위점령이 일어납니다."));
}
// 2026-12-21 무소속 (user 「거점이나 항구 영역을 재조정할 수 있는데 그때마다 세력 소속으로 색칠되는게 아쉽다 … 무소속세력으로 둘 수 있는 인터페이스」,
// 「모든 UI는 초보자도 이해하기 쉽고 직관적이어야해」): one button on a town's, port's or plain area's page. One 되돌리기.
static bool area_neutral_now(unsigned a) {const sedit::Op *o=edit::current.find_keyed(sedit::OpKind::AreaNeutral,a,0);return o && o->c;}
static void area_neutral_turn(unsigned a) {
    const sedit::World w=game_world();
    if(!sedit::area_can_be_neutral(w,a)) {session::say(L"성·관문의 영역은 「주인 세력 바꾸기」에서 「빈 땅」으로 비웁니다.");return;}
    const bool to=!area_neutral_now(a);
    if(!live_keyed({sedit::Op{sedit::OpKind::AreaNeutral,a,0,to?1u:0u}},{}))return;
    refresh_owners();
    if(to)session::say(L"「"+area_label(w,a)+L"」을 무소속으로 두었습니다. 새 게임에서 주인 없이 시작하고, 부대로 점령한 세력의 땅이 됩니다.");
    else session::say(L"「"+area_label(w,a)+L"」을 다시 「"+base_name(w,area_home_base(w,a))+L"」 소속으로 두었습니다.");
}
// 2026-12-21 무소속 (user 「한 성의 마을·항구를 한 번에 무소속으로 바꾸는 단추」 → 「이것도 같이해줘」): on a city's page, its towns and ports
// (home city = this city) all to 무소속, or all back when every one already is. One live_keyed call, so one 되돌리기.
static std::vector<unsigned> city_places(const sedit::World &w,unsigned city_area) {
    std::vector<unsigned> out;const unsigned city=area_place_base(w,city_area);if(!sedit::city_number(city))return out;
    for(unsigned a=1;a<=sedit::MaxArea;++a)if(a!=city_area && sedit::area_at(w,a) && area_home_base(w,a)==city) {
        const unsigned kind=sedit::area_kind_now(w,a);
        if((kind==sedit::TerrainTown || kind==sedit::TerrainPort) && sedit::area_can_be_neutral(w,a))out.push_back(a);
    }
    return out;
}
static bool city_places_neutral(const std::vector<unsigned> &places) {
    for(unsigned a:places)if(!area_neutral_now(a))return false;
    return !places.empty();
}
static void city_neutral_turn(unsigned city_area) {
    const sedit::World w=game_world();const std::vector<unsigned> places=city_places(w,city_area);
    if(places.empty()) {session::say(L"이 성에 딸린 마을·항구가 없습니다.");return;}
    const bool to=!city_places_neutral(places);
    std::vector<sedit::Op> ops;
    for(unsigned a:places)if(area_neutral_now(a)!=to)ops.push_back(sedit::Op{sedit::OpKind::AreaNeutral,a,0,to?1u:0u});
    if(!live_keyed(ops,{}))return;
    refresh_owners();
    const std::wstring name=base_name(w,area_place_base(w,city_area));
    if(to)session::say(L"「"+name+L"」에 딸린 마을·항구 "+std::to_wstring(places.size())+L"곳을 무소속으로 두었습니다. 새 게임에서 주인 없이 시작합니다.");
    else session::say(L"「"+name+L"」에 딸린 마을·항구 "+std::to_wstring(places.size())+L"곳을 다시 「"+name+L"」 소속 세력 땅으로 두었습니다.");
}
static void siege_reset() {
    const sedit::World w=game_world();if(!origin::ready) {session::say(L"원래 값을 읽지 못했습니다.");return;}
    std::vector<sedit::Op> ops;std::vector<Piece> pieces;
    for(unsigned a=1;a<=sedit::MaxArea;++a)if(uint8_t *o=sedit::area_at(w,a)) {
        const long long v=origin::area_value(a,sedit::AreaFieldEdge);if(v<0 || (v!=0)==siege_out(w,a))continue;
        ops.push_back(sedit::Op{sedit::OpKind::AreaFieldSet,a,sedit::AreaFieldEdge,static_cast<uint32_t>(v)});pieces.push_back(Piece{o+sedit::AreaFlags,1});
    }
    const size_t n=ops.size();if(!n) {session::say(L"바꾼 포위점령 설정이 없습니다.");return;}
    if(live_keyed(ops,pieces))session::say(L"지역 "+std::to_wstring(n)+L"곳의 포위점령 설정을 원래대로 돌렸습니다.");
}
// ---- 확인할 것 (baseid-115·116, user 2026-12-19 「지금처럼 성이 여러개면 1차로 이어진 거점이 여러 성에 둘러 쌓일 수 있어서 이건 편집기에서 관문처럼 경고 띄워서
// 플레이어가 정하게 해줘야겠다」, 「이름 중복문제도 다뤄야겠네」): one page each, a list of what is open, the map shows the same places.
static std::wstring steps_word(unsigned steps) {return steps==1?std::wstring(L"바로 옆"):std::to_wstring(steps-1)+L"지역 건너";}
static void check_choose(unsigned a,bool look) {const unsigned page=m.check_page;choose_area(a);m.check_page=page;reveal[LCheck]=static_cast<int>(a);if(look && a)look_at(area_centre(game_world(),a));}
static void open_check(unsigned page) {
    m.menu_on=m.issues_on=false;set_tab(TabArea);choose_area(0);m.check_page=page;scroll[LCheck]=0;search[LCheck].clear();
    check_places(game_world());
    if(page==1 && !home_list.empty())check_choose(home_list[0].area,true);
    else if(page==2)for(const sedit::NameClash &c:name_list)if(c.own) {check_choose(c.area,true);break;}
}
static void body_homes(const sedit::World &w) {
    using namespace gfx;
    const About about(AbArea,m.area);
    const unsigned a=m.area;
    button(24,72,104,32,L"◀ 뒤로",HAct,ActCheckClose,true,false,SPlain,FSmall);
    text(140,72,316,32,L"소속 성 정하기",FHead,tone::Title);
    para(24,110,432,62,L"성이 함락되면 그 성에 딸린 지역도 함께 넘어갑니다. 이웃한 성이 여러 곳이거나 더 가까운 성이 있는 지역만 모았습니다. 어느 성에 딸릴지 고르세요.",FSmall,tone::Muted);
    fill(24,176,432,1,tone::GoldDim);
    const bool place=a && sedit::area_at(w,a) && sedit::area_kind_now(w,a) && !sedit::area_castle(w,a);
    if(place) {
        const unsigned home=area_home_base(w,a);const std::vector<sedit::NearCity> all=sedit::near_cities(w,a);
        text(24,182,262,28,area_label(w,a)+L" ("+menu::kind_word(sedit::area_kind_now(w,a))+L")",FHead,tone::Title);
        text(286,182,170,28,home?L"지금: "+base_name(w,home):std::wstring(L"지금: 없음"),FSmall,tone::AccentHi,DT_RIGHT);
        std::vector<sedit::NearCity> rows;bool in=false;
        for(const sedit::NearCity &n:all)if(rows.size()<4) {rows.push_back(n);in=in || n.city==home;}
        if(!in && home) {sedit::NearCity own{home,0,0};for(const sedit::NearCity &n:all)if(n.city==home)own=n;if(rows.size()>3)rows.pop_back();rows.push_back(own);}
        double y=216;
        for(const sedit::NearCity &n:rows) {
            button(24,y,432,36,base_name(w,n.city)+L"  ·  "+force_name(w,sedit::base_force(w,n.city))+L"  ·  "+(n.steps?steps_word(n.steps)+L"  ·  "+std::to_wstring(n.hexes)+L"칸":std::wstring(L"다른 성 너머")),HHome,n.city,true,n.city==home);
            y+=40;
        }
        text(24,380,262,32,L"지도에서 성을 눌러도 됩니다.",FTiny,tone::Muted);
        {const Why why(L"아직 소속 성이 없습니다. 위에서 성을 고르세요.");button(296,380,160,32,L"지금 그대로 두기",HAct,ActHomeKeep,home!=0,false,SPlain,FSmall);}
    } else para(24,186,432,96,home_list.empty()?L"더 정할 지역이 없습니다. 다른 지역도 지도에서 누르면 소속 성을 바꿀 수 있습니다.":L"아래 목록이나 지도에서 지역을 누르세요. 그다음 딸릴 성을 고르세요.",FBody,tone::Text);
    fill(24,420,432,1,tone::GoldDim);
    text(24,428,432,28,L"정할 지역 "+std::to_wstring(home_list.size())+L"곳",FHead,tone::Title);
    {const Why why(L"더 정할 지역이 없습니다.");button(24,460,250,34,L"모두 가까운 성으로 (같은 세력)",HAct,ActHomesNear,!home_list.empty(),false,SPlain,FSmall);}
    {const Why why(L"더 정할 지역이 없습니다.");button(282,460,174,34,L"모두 지금 그대로",HAct,ActHomesKeep,!home_list.empty(),false,SPlain,FSmall);}
    std::vector<Row> rows;
    for(const sedit::HomeDoubt &d:home_list) {
        Row r;r.number=r.order=d.area;r.value=static_cast<int>(d.area);r.selected=d.area==a;
        r.text=area_label(w,d.area)+L"  ·  "+(d.home?base_name(w,d.home):std::wstring(L"없음"));
        for(const sedit::NearCity &n:d.near_by)if(n.steps==d.near_by[0].steps)r.right+=(r.right.empty()?L"":L"·")+base_name(w,n.city);
        r.right=L"이웃 "+r.right;r.key=r.text+L" "+r.right;rows.push_back(r);
    }
    search_box(LCheck,24,502,432);sort_or_filter(LCheck,rows);
    list_box(LCheck,24,536,432,194,rows,home_list.empty()?L"모두 정했습니다.":L"맞는 지역이 없습니다.");
}
static void body_names(const sedit::World &w) {
    using namespace gfx;
    const About about(AbArea,m.area);
    const unsigned a=m.area;bool own=false;for(const sedit::NameClash &c:name_list)own=own || c.own;
    button(24,72,104,32,L"◀ 뒤로",HAct,ActCheckClose,true,false,SPlain,FSmall);
    text(140,72,316,32,L"이름이 같은 거점",FHead,tone::Title);
    para(24,110,432,62,L"태수는 거점마다 한 명씩 따로 있습니다. 하지만 이름이 같으면 무장 목록에 「새관 태수」가 여러 명으로 보입니다. 이름을 새로 쓰거나 번호를 붙이세요.",FSmall,tone::Muted);
    fill(24,176,432,1,tone::GoldDim);
    if(a && sedit::area_at(w,a)) {
        text_box(24,186,300,36,TfPlace,0,place_shown_name(w,a),L"이름 ("+std::to_wstring(place_name_limit(a))+L"자)");
        text(332,186,124,36,menu::kind_word(sedit::area_kind_now(w,a)),FBody,tone::AccentHi);
    } else para(24,190,432,32,L"아래 목록이나 지도에서 거점을 누르세요.",FBody,tone::Text);
    {const Why why(L"번호를 붙일 거점이 없습니다. 원작 거점의 이름은 바꾸지 않습니다.");button(24,232,432,38,L"모두 번호 붙이기 (새관1, 새관2 …)",HAct,ActNamesNumber,own,false,SPrimary);}
    fill(24,282,432,1,tone::GoldDim);
    text(24,290,432,28,L"이름이 같은 거점 "+std::to_wstring(name_list.size())+L"곳",FHead,tone::Title);
    std::vector<Row> rows;
    for(const sedit::NameClash &c:name_list) {
        const unsigned home=area_home_base(w,c.area);
        Row r;r.text=c.name+L" ("+menu::kind_word(sedit::area_kind_now(w,c.area))+L")";r.number=r.order=c.area;r.value=static_cast<int>(c.area);r.selected=c.area==a;
        r.right=(home?L"소속 "+base_name(w,home):std::wstring())+(c.own?L"":L"  ·  원작");r.key=r.text+L" "+r.right;rows.push_back(r);
    }
    search_box(LCheck,24,324,432);sort_or_filter(LCheck,rows);
    list_box(LCheck,24,358,432,372,rows,name_list.empty()?L"이름이 같은 거점이 없습니다.":L"맞는 거점이 없습니다.");
}
static void home_next(const std::wstring &said) {   // the next open place comes up by itself
    check_places(game_world());const unsigned a=m.area;unsigned next=0;
    for(const sedit::HomeDoubt &d:home_list)if(d.area>a) {next=d.area;break;}
    if(!next && !home_list.empty())next=home_list[0].area;
    if(next)check_choose(next,true);
    session::say(said+(next?L" 다음은 「"+area_label(game_world(),next)+L"」입니다.":L" 소속 성을 모두 정했습니다."));
}
static void home_pick(unsigned city,unsigned a) {
    const sedit::World w=game_world();
    if(!a || !sedit::area_at(w,a) || sedit::area_castle(w,a) || !sedit::city_number(city))return;
    bool open=false;for(const sedit::HomeDoubt &d:home_list)open=open || d.area==a;
    session::message.clear();
    if(!live_area_base(a,city)) {if(session::message.empty())session::say(L"이 성으로 정할 수 없습니다.");return;}
    const std::wstring said=L"「"+area_label(w,a)+L"」의 소속 성을 「"+base_name(w,city)+L"」로 정했습니다.";
    if(open)home_next(said);else session::say(said);
}
static void homes_all(bool near_by) {   // 모두 가까운 성으로: among the nearest, one of the same owner; the land never changes hands by this button
    const sedit::World w=game_world();std::vector<std::pair<unsigned,unsigned>> to;unsigned moved=0;
    for(const sedit::HomeDoubt &d:home_list) {
        unsigned city=d.home;if(near_by)for(const sedit::NearCity &n:d.near_by)if(n.steps==d.near_by[0].steps && (!d.home || sedit::base_force(w,n.city)==sedit::base_force(w,d.home))) {city=n.city;break;}
        if(city) {to.push_back({d.area,city});moved+=city!=d.home;}
    }
    const unsigned n=live_area_homes(to);check_places(w);
    if(n)session::say(near_by?L"지역 "+std::to_wstring(n)+L"곳을 정했습니다. 그중 "+std::to_wstring(moved)+L"곳이 더 가까운 성으로 옮겼습니다.":L"지역 "+std::to_wstring(n)+L"곳을 지금 소속 그대로 두었습니다.");
    else session::say(L"바꿀 지역이 없습니다.");
}
static void names_all() {
    const sedit::World w=game_world();const unsigned n=rename_places(sedit::clash_names(w,edit::current.ops));check_places(w);
    session::say(n?L"거점 "+std::to_wstring(n)+L"곳의 이름에 번호를 붙였습니다.":L"번호를 붙일 거점이 없습니다.");
}
static void open_siege(unsigned a) {m.menu_on=false;set_tab(TabArea);choose_area(a);m.siege_page=true;m.siege_list=false;scroll[LSiege]=0;}
static void body_area_mode(const sedit::World &w) {
    using namespace gfx;
    refresh_area_counts(w);
    if(m.area && !sedit::area_at(w,m.area))m.area=0;   // a new area that was undone
    if(m.siege_page) {body_siege(w);return;}
    if(m.check_page) {if(m.check_page==1)body_homes(w);else body_names(w);return;}
    if(m.place_page || (m.area_base_pick && m.area)) {oy=-160;bottom=BodyBottom;m.area_mode=0;body_area_units(w);return;}
    if(!m.area) {
        para(24,72,432,44,L"지도에서 성·관문·항구·마을을 누르세요. 그 영역이 주황색 테두리로 보이고, 끌어서 넓힐 수 있습니다.",FSmall,tone::Muted);
        button(24,122,264,36,L"새 성·관문·항구·마을 세우기",HAct,ActPlacePage,true,false,SPrimary);
        button(296,122,160,36,L"포위점령 설정",HAct,ActSiege);
        search_box(LAreas,24,168,432);
        std::vector<Row> rows;
        for(unsigned a=1;a<=sedit::MaxArea;++a) {
            if(!sedit::area_at(w,a))continue;
            const unsigned n=area_cell_count(a),home=area_home_base(w,a),kind=sedit::area_kind_now(w,a);if(!n && sedit::area_name(w,a).empty())continue;
            Row r;r.text=area_label(w,a);r.number=a;r.value=static_cast<int>(a);r.order=a;r.dim=!n;
            r.right=std::wstring(menu::kind_word(kind))+(home?L"  ·  "+base_name(w,home):std::wstring());r.key=r.text+L" "+(home?base_name(w,home):std::wstring());
            rows.push_back(r);
        }
        sort_or_filter(LAreas,rows);
        list_box(LAreas,24,202,432,530,rows,L"맞는 영역이 없습니다.");
        return;
    }
    const unsigned a=m.area,kind=sedit::area_kind_now(w,a),home=area_home_base(w,a),b=area_place_base(w,a);const About about(AbArea,a);
    const bool gate=kind==sedit::TerrainGate,made=sedit::place_is_new(edit::current.ops,a);const unsigned leads=gate?static_cast<unsigned>(sedit::gate_leads_to(w,a).size()):0u;
    text_box(24,72,300,36,TfPlace,0,place_shown_name(w,a),L"이름 ("+std::to_wstring(place_name_limit(a))+L"자)");
    button(332,72,124,36,L"다른 영역",HAct,ActAreaNone);
    std::wstring line=std::wstring(menu::kind_word(kind));
    if(home && home!=b)line+=L"  ·  소속 "+base_name(w,home);
    const bool neutral=area_neutral_now(a) && sedit::area_can_be_neutral(w,a);   // 2026-12-21 무소속
    if(neutral)line+=L"  ·  무소속(주인 없음)";
    else if(home)line+=L"  ·  "+force_name(w,sedit::base_force(w,home));
    text(24,112,432,24,line+L"  ·  "+std::to_wstring(area_cell_count(a))+L"칸",FSmall,tone::AccentHi);
    button(24,142,212,40,L"넓히기",HAct,ActAreaGrow,true,!m.cut);
    button(244,142,212,40,L"떼어내기",HAct,ActAreaCut,true,m.cut);
    radius_row(190);
    para(24,230,432,44,m.cut?L"주황 테두리 안을 누른 채 끌면 그 칸을 이웃 영역에 돌려줍니다. 거점이 선 칸은 남습니다.":L"주황 테두리 안이나 바로 바깥을 누른 채 끌면 영역이 넓어집니다. 이웃 영역은 그만큼 줄어듭니다.",FSmall,tone::Muted);
    const std::vector<Beside> beside=beside_areas(w,a);
    unsigned joined=0;for(const Beside &x:beside)joined+=x.joined;
    text(24,280,220,28,L"맞닿은 지역 "+std::to_wstring(beside.size())+L"곳",FHead,tone::Title);
    if(gate)text(244,280,212,28,leads<sedit::GateNeedAreas?L"지나갈 곳 "+std::to_wstring(leads)+L"곳 (2곳 필요)":L"지나갈 곳 "+std::to_wstring(leads)+L"곳",FSmall,leads<sedit::GateNeedAreas?tone::Danger:tone::AccentHi,DT_RIGHT);
    else text(244,280,212,28,L"인접선 "+std::to_wstring(joined)+L"개 (4번 키 선)",FSmall,tone::Muted,DT_RIGHT);
    std::vector<Row> rows;
    for(const Beside &x:beside) {
        Row r;r.text=area_label(w,x.area)+L" ("+menu::kind_word(sedit::area_kind_now(w,x.area))+L")";r.value=static_cast<int>(x.area);r.dim=!x.joined;
        r.right=x.joined?L"인접선 끊기":L"인접선 잇기";   // baseid-129: the game's own word for the line of key 4 (「길 끊기」 was not understood)
        r.cycle=true;rows.push_back(r);
    }
    list_box(LAreaNear,24,312,432,124,rows,L"맞닿은 지역이 없습니다.");
    num_stepper(24,446,L"인구",sedit::read_area_field(w,a,sedit::AreaFieldPopulation),0,sedit::PopulationMax,0x420,true,36);
    num_stepper(244,446,L"치안",sedit::read_area_field(w,a,sedit::AreaFieldSecurity),0,sedit::SecurityMax,0x421,true,36);
    {const Why why(L"거점이 없는 영역입니다.");button(24,484,212,34,L"중심 옮기기",HAct,ActMenuMove,kind!=0,m.tool==ToolAreaMove);}
    {const Why why(L"성은 다른 성에 딸리지 않습니다.");button(244,484,212,34,L"소속 성 바꾸기",HAct,ActMenuHome,kind!=sedit::TerrainCity);}
    {const Why why(L"거점이 없는 영역이거나, 이미 이 종류입니다.");button(24,524,104,34,L"마을로",HAct,ActKindTown,kind && kind!=sedit::TerrainTown,false,SPlain,FSmall);}
    {const Why why(L"거점이 없는 영역이거나, 이미 이 종류입니다.");button(134,524,104,34,L"관문으로",HAct,ActKindGate,kind && !gate,false,SPlain,FSmall);}
    {const Why why(L"거점이 없는 영역이거나, 이미 이 종류입니다.");button(244,524,102,34,L"항구로",HAct,ActKindPort,kind && kind!=sedit::TerrainPort,false,SPlain,FSmall);}
    {const Why why(L"거점이 없는 영역이거나, 이미 이 종류입니다.");button(354,524,102,34,L"성으로",HAct,ActKindCity,kind && kind!=sedit::TerrainCity,false,SPlain,FSmall);}
    if(gate) {
        button(24,564,104,34,L"왼쪽 60°",HAct,ActGateLeft,true,false,SPlain,FSmall);
        button(134,564,104,34,L"오른쪽 60°",HAct,ActGateRight,true,false,SPlain,FSmall);
        num_stepper(248,567,L"각도",sedit::gate_angle(w,a),0,359,0x305,true,36);
    } else if(sedit::land_base(b)) {
        button(24,564,212,34,L"주인 세력 바꾸기",HAct,ActMenuOwner);
        if(kind==sedit::TerrainCity) {   // 2026-12-21 무소속: this city's towns and ports at once
            const std::vector<unsigned> places=city_places(w,a);const bool all=city_places_neutral(places);
            const Why why(L"이 성에 딸린 마을·항구가 없습니다.");
            button(244,564,212,34,all?L"마을·항구 모두 되돌리기":L"마을·항구 모두 무소속",HAct,ActCityNeutral,!places.empty(),all,SPlain,FSmall);
        }
    }
    else if(sedit::area_can_be_neutral(w,a)) {   // 2026-12-21 무소속: a town, a port or plain land
        button(24,564,212,34,neutral?L"성 소속으로 되돌리기":L"무소속으로 두기",HAct,ActAreaNeutral,true,neutral);
        text(244,570,212,24,neutral?L"새 게임에서 주인 없이 시작":L"지금: 성을 따라 세력 땅",FSmall,tone::Muted,DT_RIGHT);
    }
    button(24,610,432,36,siege_out(w,a)?L"포위점령 설정 (지금: 예외)":L"포위점령 설정 (지금: 일어남)",HAct,ActSiege);   // baseid-98
    button(24,660,212,36,L"새 거점 세우기",HAct,ActPlacePage);
    const bool tribe=sedit::tribe_city(b) && sedit::tribe_force_number(sedit::base_force(w,b)),sure=tribe && compose_now<m.tribe_armed && m.tribe_armed_for==a;
    {const Why why(L"원작에 있던 항구·마을은 지울 수 없습니다. 성·관문과 편집기로 세운 거점만 지웁니다.");button(244,660,212,36,sure?L"정말 지우기":L"이 거점 지우기",HAct,ActMenuRemove,made || sedit::land_base(b),false,SDanger);}
    text(24,700,432,24,L"지도에서 우클릭해도 같은 일을 할 수 있습니다.",FTiny,tone::Muted);
}
// The picture of a terrain (baseid-76, scenario_editor_terrain.h) as a flat-top hexagon like the cells of the map, w wide.
static bool terrain_picture(unsigned id,double x,double y,double w,uint32_t edge,double line) {
    using namespace gfx;
    static std::map<unsigned,std::vector<uint32_t>> pictures;
    if(pictures.empty())for(const editor_terrain::Picture &p:editor_terrain::pictures) {
        const auto digit=[](char c) {return static_cast<uint32_t>(c>='a'?c-'a'+26:c>='A'?c-'A':c>='0'?c-'0'+52:c=='+'?62:63);};
        std::vector<uint32_t> &px=pictures[p.terrain];px.reserve(editor_terrain::Wide*editor_terrain::High);
        std::vector<uint8_t> raw;for(const char *q=p.rgb565;q[0] && q[1] && q[2] && q[3];q+=4) {const uint32_t v=digit(q[0])<<18|digit(q[1])<<12|digit(q[2])<<6|digit(q[3]);raw.push_back(static_cast<uint8_t>(v>>16));raw.push_back(static_cast<uint8_t>(v>>8));raw.push_back(static_cast<uint8_t>(v));}
        for(int i=0;i<editor_terrain::Wide*editor_terrain::High;++i) {const size_t at=static_cast<size_t>(i)*2;const unsigned v=at+1<raw.size()?raw[at]|(raw[at+1]<<8):0u;px.push_back(rgb24(static_cast<uint8_t>((v>>11)*255/31),static_cast<uint8_t>((v>>5&63)*255/63),static_cast<uint8_t>((v&31)*255/31)));}
    }
    const auto it=pictures.find(id);if(it==pictures.end())return false;
    const int n=X(w),high=static_cast<int>(std::lround(n*0.8660254)),x0=XP(x),y0=Y(y);const double half=n*0.5,apothem=n*0.4330127,rim=line*s;
    for(int j=0;j<high;++j)for(int i=0;i<n;++i) {
        const int tx=x0+i,ty=y0+j;if(tx<0 || ty<0 || tx>=width || ty>=height)continue;
        const double u=std::fabs(i+0.5-half),v=std::fabs(j+0.5-high*0.5),in=std::min(apothem-v,(half-u)*0.8660254-v*0.5);   // pixels to the nearest side
        if(in<=-0.5)continue;
        const double fx=std::max(0.0,(i+0.5)*editor_terrain::Wide/n-0.5),fy=std::max(0.0,(j+0.5)*editor_terrain::High/high-0.5);unsigned r=0,g=0,b=0,k=0;
        const int u0=static_cast<int>(fx),v0=static_cast<int>(fy),au=static_cast<int>((fx-u0)*16),av=static_cast<int>((fy-v0)*16);
        const auto take=[&](int a,int c,int weight) {if(!weight)return;const uint32_t p=it->second[static_cast<size_t>(std::min(c,editor_terrain::High-1))*editor_terrain::Wide+static_cast<size_t>(std::min(a,editor_terrain::Wide-1))];r+=((p>>16)&255)*weight;g+=((p>>8)&255)*weight;b+=(p&255)*weight;k+=weight;};
        if(n<editor_terrain::Wide) {const int ua=i*editor_terrain::Wide/n,ub=(i+1)*editor_terrain::Wide/n,va=j*editor_terrain::High/high,vb=(j+1)*editor_terrain::High/high;for(int c=va;c<=vb;++c)for(int a=ua;a<=ub;++a)take(a,c,1);}
        else {take(u0,v0,(16-au)*(16-av));take(u0+1,v0,au*(16-av));take(u0,v0+1,(16-au)*av);take(u0+1,v0+1,au*av);}
        uint32_t colour=rgb24(static_cast<uint8_t>(r/k),static_cast<uint8_t>(g/k),static_cast<uint8_t>(b/k));
        if(in<rim+0.5)colour=mix(colour,edge,static_cast<unsigned>(255*std::min(1.0,rim+0.5-in)));
        uint32_t &to=bits[static_cast<size_t>(ty)*static_cast<size_t>(width)+static_cast<size_t>(tx)];to=mix(to&0xFFFFFFu,colour,static_cast<unsigned>(255*std::min(1.0,in+0.5)));
    }
    return true;
}
// te1221 round 1 (user 「아이콘 … 그거 다 구현해주지」, 「모든 UI는 초보자도 이해하기 쉽고 직관적이어야해」): a button with one of the icons
// (scenario_editor_icons.h), stacked = the icon above its word, else the icon left of it.
static void icon_button(double x,double y,double w,double h,unsigned icon,const std::wstring &word,unsigned id,unsigned arg,bool enabled,bool selected,bool stacked) {
    using namespace gfx;
    button(x,y,w,h,L"",id,arg,enabled,selected);
    const uint32_t ink=!enabled?tone::Off:selected?tone::Title:tone::Accent,ink_text=!enabled?tone::Off:selected?tone::Title:tone::Text;
    if(stacked) {draw_icon(icon,x+(w-32)/2,y+5,32,ink);text(x,y+h-25,w,22,word,FSmall,ink_text,DT_CENTER);}
    else {draw_icon(icon,x+8,y+(h-26)/2,26,ink);text(x+38,y,w-42,h,word,FSmall,ink_text);}
}
// te1221 round 2 (user 「진행해」): 판정만 바꾸기 / 그림만 바꾸기, for the terrain brush and 붙이기 alike (one on at a time, both off = both change)
static void look_row(double y) {
    icon_button(24,y,212,40,editor_icons::RulesOnly,L"판정만 바꾸기",HAct,ActLookRules,true,m.look==1,false);
    icon_button(244,y,212,40,editor_icons::PaintOnly,L"그림만 바꾸기",HAct,ActLookPicture,true,m.look==2,false);
}
static std::wstring copy_hint() {   // what the 옮겨 오기 page does now, in one sentence
    if(m.tool==ToolCopyPick)return L"지도에서 가져올 곳을 누르세요. 지금까지 편집한 것과 상관없이 처음 원작의 땅 모양을 가져옵니다.";
    if(m.tool==ToolCopyPaste)return std::wstring(L"붙일 곳을 누르거나 끄세요. 처음 누른 칸에 가져온 칸이 오고, 둘레도 같은 모양으로 따라옵니다.")+
        (m.look==1?L" 지금은 판정만 옮깁니다.":m.look==2?L" 지금은 그림만 옮깁니다.":L"");
    return L"원작 지도의 땅 모양(높낮이와 바닥 무늬)과 지형을 다른 곳에 그대로 옮깁니다. 높이는 붙일 곳 땅에 맞추고 경계는 둘레와 이어집니다.";
}
static std::wstring shape_hint() {   // what the chosen 높낮이 brush does, in one sentence
    if(m.tool==ToolHeight)return L"누른 채 끌면 칸 높이를 "+height_text(m.height)+L" 값으로 칠합니다. 0이면 원래 높이로 돌아갑니다.";
    if(m.tool==ToolHeightPick)return L"높이를 가져올 칸을 누르세요.";
    if(m.tool==ToolPadPick)return L"지도에서 마을·성·관문·항구를 누르면 그 거점이 선 자리를 평평하게 맞춥니다. 다 했으면 단추를 한 번 더 누르세요.";
    if(m.tool!=ToolShape)return L"붓을 고르고 지도를 누른 채 끄세요. 칸 사이는 저절로 매끄럽게 이어집니다.";
    static const wchar_t *const hints[6]={L"문지를 때마다 칸이 세기만큼 높아집니다.",L"문지를 때마다 칸이 세기만큼 낮아집니다.",
        L"처음 누른 칸의 높이에 맞춰 평평하게 합니다.",L"둘레 칸과 높이를 고르게 해 계단진 곳을 완만하게 합니다.",
        L"칸마다 조금씩 높낮이를 섞어 울퉁불퉁하게 합니다.",L"처음 누른 물 칸에 맞춰 물 바닥 깊이를 고르게 합니다."};
    return hints[m.shape<6?m.shape:0];
}
static void body_ground() {
    using namespace gfx;
    // te1221 round 2: four pages (옮겨 오기 = 원작 지형 가져오기·붙이기 and 지도 전체 다시 다듬기)
    icon_button(24,72,104,36,editor_icons::ChangeGround,L"땅 바꾸기",HAct,ActGroundTile,true,!m.natural_mode && !m.ground_height && !m.ground_copy,false);
    button(132,72,104,36,L"어울림 땅",HAct,ActGroundNatural,true,m.natural_mode);
    icon_button(240,72,104,36,editor_icons::Raise,L"높낮이",HAct,ActGroundHeight,true,m.ground_height,false);
    icon_button(348,72,108,36,editor_icons::CopyRegion,L"옮겨 오기",HAct,ActGroundCopy,true,m.ground_copy,false);
    if(m.natural_mode) {oy=-116;bottom=BodyBottom;body_natural();return;}
    if(m.ground_copy) {   // te1221 round 2 (user 「진행해」): 원작 지형 가져오기 → 붙이기 (a clone brush), 판정만 / 그림만, 지도 전체 다시 다듬기
        const bool have=copy_source<sedit::HexCount;
        icon_button(24,120,212,64,editor_icons::CopyRegion,L"원작 지형 가져오기",HAct,ActCopyPickTool,true,m.tool==ToolCopyPick,true);
        icon_button(244,120,212,64,editor_icons::PasteRegion,L"붙이기",HAct,ActCopyPasteTool,have,m.tool==ToolCopyPaste,true);
        {
            std::wstring where=L"아직 가져온 곳이 없습니다. 「원작 지형 가져오기」를 누르고 지도에서 가져올 곳을 누르세요.";
            if(have) {
                const sedit::World w=game_world();uint8_t *h=sedit::hex_at(w,copy_source);const unsigned a=h?sedit::field<uint16_t>(h,sedit::off::HexArea):0u;
                where=a?L"가져온 곳: 「"+area_label(w,a)+L"」 땅의 원작 모양":std::wstring(L"가져온 곳: 지도에서 누른 칸의 원작 모양");
            }
            para(24,192,432,44,where,FSmall,have?tone::Text:tone::Muted);
        }
        radius_row(240);
        look_row(286);
        text(24,338,432,24,L"다듬기",FHead,tone::Title);
        icon_button(24,368,432,40,editor_icons::RetouchAll,L"지도 전체 다시 다듬기",HAct,ActRetouch,true,false,false);
        para(24,418,432,124,copy_hint()+L" 단추에 마우스를 올리면 자세한 설명이 아래에 나옵니다.",FSmall,tone::Muted);
        return;
    }
    if(m.ground_height) {   // te1221 round 1: six brushes on whole cells, a value brush and the height pick; 세기; 성 터
        static const struct {unsigned icon;const wchar_t *word;unsigned act;} brushes[8]={
            {editor_icons::Raise,L"올리기",ActShapeRaise},{editor_icons::Lower,L"내리기",ActShapeLower},{editor_icons::Flatten,L"평평하게",ActShapeFlatten},
            {editor_icons::Smooth,L"부드럽게",ActShapeSmooth},{editor_icons::Roughen,L"거칠게",ActShapeRough},{editor_icons::WaterLevel,L"수위 맞추기",ActShapeWater},
            {editor_icons::HeightPick,L"높이 집기",ActHeightPickTool},{editor_icons::Flatten,L"값으로 칠하기",ActHeightValue}};
        for(unsigned k=0;k<8;++k) {
            const bool on=k<6?(m.tool==ToolShape && m.shape==k):k==6?m.tool==ToolHeightPick:m.tool==ToolHeight;
            icon_button(24+(k%4)*108.0,120+(k/4)*70.0,104,64,brushes[k].icon,brushes[k].word,HAct,brushes[k].act,true,on,true);
        }
        if(m.tool==ToolHeight)num_stepper(24,262,L"높이 값",m.height,-sedit::HeightMax,sedit::HeightMax,0x304,true,70);
        else num_stepper(24,262,L"세기",m.strength,1,5,0x307,m.tool==ToolShape && m.shape!=ShapeFlatten && m.shape!=ShapeWater,70);
        {   // te1221 칸 안 (user 「1헥스 내에서 … 랜덤으로 준다거나 아예 flat하게」)
            label(24,311,80,L"칸 안");
            static const wchar_t *const names[3]={L"원래대로",L"평평",L"울퉁불퉁"};
            static const unsigned acts[3]={ActInnerKeep,ActInnerFlat,ActInnerRough};
            for(unsigned k=0;k<3;++k)button(108+k*118.0,304,112,34,names[k],HAct,acts[k],m.tool==ToolShape || m.tool==ToolHeight,m.inner==k);
        }
        radius_row(348);
        text(24,394,432,24,L"거점 자리",FHead,tone::Title);
        icon_button(24,424,432,40,editor_icons::CastlePad,pads_off()?L"옮긴 거점 자리 자동 평탄화: 끔":L"옮긴 거점 자리 자동 평탄화: 켬",HAct,ActPadsTurn,true,!pads_off(),false);
        icon_button(24,470,432,40,editor_icons::CastleProtect,L"거점 골라 평평하게",HAct,ActPadPick,true,m.tool==ToolPadPick,false);
        para(24,520,432,70,shape_hint()+L" 단추에 마우스를 올리면 자세한 설명이 아래에 나옵니다.",FSmall,tone::Muted);
        return;
    }
    unsigned count=0;const sedit::BrushGroup *groups=sedit::brush_groups(count);unsigned i=0;
    for(unsigned g=0;g<count;++g)for(unsigned k=0;k<3;++k)if(const unsigned id=groups[g].ids[k]) {
        const double x=24+(i%6)*72.0,y0=120+(i/6)*86.0;const bool sel=m.terrain==id && m.tool==ToolTerrain,hv=hovering(HSwatch,id);++i;   // baseid-76: pictures, 6 in a row
        if(sel)fill(x+1,y0-1,70,84,tone::RowSel);
        if(!terrain_picture(id,x+4,y0+2,64,sel?tone::AccentHi:hv?tone::Gold:tone::GoldDim,sel?3:hv?2:1))fill(x+4,y0+2,64,55,sedit::terrain_info(id).rgb);
        text(x,y0+59,72,22,sedit::terrain_info(id).name,FSmall,sel?tone::AccentHi:hv?tone::Title:tone::Text,DT_CENTER);
        hot(x+1,y0-1,70,84,HSwatch,id);if(sel)chosen_spot(HSwatch,id);
    }
    const double y=120+((i+5)/6)*86.0+8;
    radius_row(y);
    {   // te1221 round 1 경계 부드러움: how far the painted ground blends into the cells around
        draw_icon(editor_icons::EdgeSoft,24,y+44,30,tone::Accent);label(58,y+51,50,L"경계");
        static const wchar_t *const names[3]={L"좁게",L"보통",L"넓게"};
        static const unsigned acts[3]={ActEdgeNarrow,ActEdgeNormal,ActEdgeWide},edges[3]={San14MarkEdgeNarrow,0u,San14MarkEdgeWide};
        for(unsigned k=0;k<3;++k)button(108+k*118.0,y+44,112,34,names[k],HAct,acts[k],true,m.edge==edges[k]);
    }
    look_row(y+88);   // te1221 round 2
    {const Why why(L"들고 있는 붓이 없습니다. 위에서 지형을 고르면 붓을 듭니다.");button(24,y+134,432,34,L"붓 내려놓기",HTool,ToolNone,m.tool!=ToolNone);}
    para(24,y+178,432,658-(y+178),L"지형을 고르고 지도를 누른 채 끌면 칠합니다. 산을 평지로 칠하면 둘레와 매끄럽게 이어지고, 통행불가 칸도 칠할 수 있습니다. Alt를 누른 채 칸을 누르면 그 칸의 지형을 가져옵니다.",FSmall,tone::Muted);
}
static void compose_screen(ULONGLONG now) {
    using namespace gfx;
    const sedit::World w=game_world();
    compose_now=now;oy=ox=0;
    for(Bar &x:bars)x.on=false;
    pad_at.on=false;
    const int mode=ui_mode();const double h=screen_height();
    background();
    static const wchar_t *const names[3]={L"무장",L"영역",L"지형"};
    text(24,12,220,44,mode==ModeData?data_name():mode==ModeTable?L"집중 편집":names[mode],FTitle,tone::Title);
    button(mode==ModeData?250:332,18,124,32,panel_right?L"◀ 왼쪽":L"오른쪽 ▶",HAct,ActSide);
    if(mode==ModeData)button(380,18,76,32,L"닫기",HAct,ActDataClose);
    fill(24,58,432,1,tone::GoldDim);
    bottom=h-8;
    if(session::blocked)para(24,80,432,120,L"영웅집결 시나리오는 편집할 수 없습니다. 끝내기를 누르세요.",FBody,tone::Text);
    else switch(mode) {
    case ModeOfficers:body_officers(w);break;
    case ModeArea:refresh_counts(w);body_area_mode(w);break;
    case ModeGround:body_ground();break;
    case ModeTable:body_table(w);break;
    default:
        if(m.tab==TabPreset) {body_preset(w,now);break;}
        if(m.tab==TabChanges) {body_changes(w);break;}
        if(m.tab==TabFind) {body_find(w);break;}
        oy=-116;bottom=BodyBottom;
        switch(m.tab) {
        case TabForce:body_force(w);break;
        case TabTrait:body_traits(w);break;
        case TabTactic:body_tactics(w);break;
        case TabTreasure:body_treasure(w);break;
        case TabFormation:body_formation(w);break;
        case TabGeo:body_geo(w);break;
        case TabTrade:body_trade(w);break;
        case TabPost:body_post_fx(w);break;
        case TabBase:body_caps();break;
        default:body_info(w);break;
        }
    }
    bottom=0;oy=0;
    frame(0,0,DesignW,h,tone::Gold,2);frame(7,7,DesignW-14,h-14,tone::GoldDim);
    if(!m.chip_edit)number_pad();
    ox=oy=0;
}
// ---- surfaces
static std::wstring cell_text(const sedit::World &w,unsigned hex) {
    uint8_t *h=sedit::hex_at(w,hex);if(!h)return L"W·A·S·D 화면 이동   ·   휠 확대·축소   ·   우클릭 메뉴   ·   Esc 그만두기";
    const unsigned area=sedit::field<uint16_t>(h,sedit::off::HexArea),b=base_pick(hex);
    std::wstring s=sedit::terrain_info(sedit::field<uint8_t>(h,sedit::off::HexTerrain)).name;
    if(const int ht=cell_height(hex))s+=L" "+height_text(ht);
    if(area)s+=L"   ·   "+area_label(w,area);
    if(b)s+=L"   ·   "+base_name(w,b)+L" ("+force_name(w,sedit::base_force(w,b))+L")";
    return s+L"   ·   칸 "+std::to_wstring(hex%sedit::MapSide)+L","+std::to_wstring(hex/sedit::MapSide);
}
// te1221 (user 「설명이 좀 더 자세해야해 마우스 오버할때 나오는 설명이 부실해」): what a button of the terrain page does, shown in the guide
// line at the bottom while the mouse is over it.
static const wchar_t *ground_help(unsigned act) {
    switch(act) {
    case ActGroundTile:return L"땅 바꾸기: 고른 지형으로 칸을 칠합니다. 높이는 둘레 같은 땅에 맞춰 매끄럽게 이어지고, 산을 평지로 칠하면 판판하게 고릅니다.";
    case ActGroundNatural:return L"어울림 땅: 칸을 누르면 둘레 땅에 어울리는 지형을 알아서 놓습니다.";
    case ActGroundHeight:return L"높낮이: 땅 종류는 그대로 두고 높이만 바꾸는 붓 모음입니다. 붓을 고르고 지도를 누른 채 끄세요.";
    case ActShapeRaise:return L"올리기: 문지를 때마다 칸을 세기만큼 높입니다(세기 1 = 25, 3 = 100, 5 = 400). 칸 사이는 매끄럽게 이어집니다.";
    case ActShapeLower:return L"내리기: 문지를 때마다 칸을 세기만큼 낮춥니다(세기 1 = 25, 3 = 100, 5 = 400).";
    case ActShapeFlatten:return L"평평하게: 처음 누른 칸의 높이로 문지른 칸들을 맞춥니다. 「칸 안: 평평」과 함께 쓰면 칸 안의 굴곡까지 없어집니다.";
    case ActShapeSmooth:return L"부드럽게: 칸 높이를 둘레 여섯 칸의 평균 쪽으로 끌어 계단진 곳을 완만하게 합니다. 여러 번 문지를수록, 세기가 클수록 더 완만해집니다.";
    case ActShapeRough:return L"거칠게: 칸마다 높이를 조금씩 다르게 올리고 내려 울퉁불퉁하게 합니다. 세기가 클수록 차이가 큽니다.";
    case ActShapeWater:return L"수위 맞추기: 물 칸을 누르고 끌면, 처음 누른 물 칸과 같은 바닥 높이로 물 칸들을 고릅니다. 땅 칸은 건드리지 않습니다.";
    case ActHeightPickTool:return L"높이 집기: 누른 칸을 원래보다 얼마나 올리거나 내렸는지(숫자 하나)를 가져와 「값으로 칠하기」에 넣습니다. 칸 안의 울퉁불퉁한 모양은 가져오지 않습니다. 손대지 않은 칸은 0입니다.";
    case ActHeightValue:return L"값으로 칠하기: 위의 「높이 값」을 원래 높이에 더한 높이로 칸을 칠합니다. 0이면 원래 높이로 돌아갑니다. 여러 칸을 한 높이로 맞추려면 「평평하게」를 쓰세요.";
    case ActInnerKeep:return L"칸 안 원래대로: 칸 안의 작은 굴곡은 원작 그대로 두고 칸 전체의 높이만 바꿉니다.";
    case ActInnerFlat:return L"칸 안 평평: 붓이 지나간 칸 안의 굴곡을 없애 판판하게 합니다.";
    case ActInnerRough:return L"칸 안 울퉁불퉁: 붓이 지나간 칸 안에 원작 굴곡을 그대로 두고 작은 굴곡을 더합니다.";
    case ActEdgeNarrow:return L"경계 좁게: 칠한 땅이 둘레 칸과 짧은 거리에서 이어져 경계가 또렷합니다.";
    case ActEdgeNormal:return L"경계 보통: 칠한 땅이 둘레 칸과 반 칸쯤에 걸쳐 이어집니다.";
    case ActEdgeWide:return L"경계 넓게: 칠한 땅이 둘레 칸까지 넓게 번져 아주 완만하게 이어집니다.";
    case ActPadsTurn:return L"옮긴 거점 자리 자동 평탄화: 켜 두면 새로 세우거나 옮긴 성·관문·마을·항구 자리를 평평하게 깎아 건물이 비탈에 묻히거나 뜨지 않게 합니다. 원래 있던 거점은 건드리지 않습니다. 누르면 켬과 끔이 바뀌고, 몇 곳이 바뀌었는지 아래에 알려 줍니다.";
    case ActPadPick:return L"거점 골라 평평하게: 이 단추를 누른 뒤 지도에서 거점을 누르면, 원래 있던 거점이라도 그 자리를 평평하게 맞춥니다. 높낮이 차이가 얼마였는지 아래에 알려 줍니다.";
    case ActLookRules:return L"판정만 바꾸기: 켜 두면 칠하거나 붙인 칸은 이동·전투에 쓰이는 지형 판정만 바뀌고 지도 그림은 지금 모습 그대로 남습니다. 예: 그림은 숲인데 평지처럼 지나가게 할 때. 다시 누르면 꺼집니다.";
    case ActLookPicture:return L"그림만 바꾸기: 켜 두면 칠하거나 붙인 칸은 지도 그림만 바뀌고 지형 판정은 그대로입니다. 예: 지나갈 수 있는 평지에 경치용 산이나 호수를 그릴 때. 다시 누르면 꺼집니다.";
    case ActGroundCopy:return L"옮겨 오기: 원작 지도의 한 곳을 가져와 다른 곳에 그대로 붙이는 단추와, 지도 전체를 다시 다듬는 단추가 있습니다.";
    case ActCopyPickTool:return L"원작 지형 가져오기: 누른 뒤 지도에서 가져올 곳을 누릅니다. 지금까지 편집한 것과 상관없이 처음 원작의 높낮이·바닥 무늬·지형을 가져옵니다. 가져오면 바로 「붙이기」가 켜집니다.";
    case ActCopyPasteTool:return L"붙이기: 붙일 곳을 누르거나 끕니다. 처음 누른 칸에 가져온 칸이 오고, 둘레 칸도 원작과 같은 모양으로 따라옵니다. 붓 크기만큼 한 번에 붙고, 높이는 처음 누른 곳 땅에 맞춥니다. 마을·성·관문·항구와 물 칸의 물가 모양은 옮기지 않습니다. 되돌리기 한 번으로 돌아갑니다.";
    case ActRetouch:return L"지도 전체 다시 다듬기: 이번에 고친 칸을 모두 다시 계산해 높이·물가·거점 자리를 새로 맞추고, 건물이 새 땅 위에 앉게 합니다. 그림이 어긋나 보이거나 계단이 남았을 때 한 번 누르세요. 편집 내용은 바뀌지 않습니다.";
    default:return nullptr;
    }
}
static std::wstring guide_text(const sedit::World &w) {   // what a click on the map does now
    if(session::blocked)return L"편집할 수 없는 시나리오입니다. 「끝내기」를 누르세요.";
    if(ui_mode()==ModeGround && (hover_now>>32)==HAct)if(const wchar_t *help=ground_help(static_cast<unsigned>(hover_now&0xFFFFFFFFu)))return help;
    if(m.drag_on && !m.drag_shift)return L"지도의 성·관문에 놓으면 그 거점에 들어갑니다.";
    if(m.put_pick && ui_mode()==ModeOfficers)return L"무장을 끌어 지도의 성·관문에 하나씩 놓으세요. 목록은 닫히지 않습니다.";
    if(m.chip_edit)return L"숫자를 쓰고 Enter를 누르세요. Esc를 누르면 그만둡니다.";
    if(ui_mode()==ModeTable && m.t_kind)return m.t_kind==1?L"개성을 고르고 옆 패널에서 고치세요. 제목을 누르면 그 순서로 정렬합니다.":L"명품을 고르고 옆 패널에서 고치세요. 능력값·가치·개성·주인은 표에서 바로 눌러 고칩니다.";
    if(ui_mode()==ModeTable) {
        if(m.t_cell)return m.t_count>1?L"숫자를 쓰고 Enter를 누르면 고른 "+std::to_wstring(m.t_count)+L"명이 모두 바뀝니다. +5, −5처럼 쓰면 더하고 뺍니다.":std::wstring(L"숫자를 쓰고 Enter를 누르면 아래 칸으로 갑니다. Tab은 옆 칸, Esc는 그만두기입니다.");
        if(!m.t_count)return L"표에서 무장을 고르세요. 제목을 누르면 그 순서로 정렬합니다.";
        return m.t_count>1?L"칸 하나를 고치면 고른 "+std::to_wstring(m.t_count)+L"명이 모두 바뀝니다.":std::wstring(L"표의 칸이나 패널의 값을 눌러 고치세요. 이름을 끌면 여러 명을 고릅니다.");
    }
    if(m.link_drag)return L"이웃 영역에 놓으면 인접선을 잇거나 끊고, 이 영역 안에 놓으면 중심이 옮겨집니다.";
    const std::wstring area=m.area?L"「"+area_label(w,m.area)+L"」":std::wstring(L"고른 영역");
    switch(m.tool) {
    case ToolTerrain:return std::wstring(L"누른 채 끌면 「")+sedit::terrain_info(m.terrain).name+L"」 지형으로 칠합니다.";
    case ToolHeight:return L"누른 채 끌면 높이를 "+height_text(m.height)+L" 값으로 칠합니다.";
    case ToolShape:case ToolPadPick:return shape_hint();   // te1221
    case ToolCopyPick:case ToolCopyPaste:return copy_hint();   // te1221 round 2
    case ToolNatural:return L"칸을 누르면 그 둘레에 어울리는 땅을 놓습니다.";
    case ToolAreaMove:return area+L" 안에서 중심을 옮길 칸을 누르세요.";
    case ToolAreaHome:return area+L" 영역이 속할 성의 땅을 누르세요.";
    case ToolAreaLink:return area+L" 영역과 인접선을 잇거나 끊을 영역을 누르세요.";
    case ToolPlaceAdd:return std::wstring(L"새 ")+place_kind_name(m.place_kind)+L" 자리를 누르세요.";
    case ToolPersonDest:case ToolReviveBase:case ToolHomeBase:return L"무장을 둘 성·관문의 땅을 누르세요.";
    case ToolCreateBase:return L"새 세력이 시작할 성의 땅을 누르세요.";
    default:break;
    }
    switch(ui_mode()) {
    case ModeOfficers:
        if(m.put_mode)return L"무장을 여러 명 고른 뒤 지도의 성·관문으로 끌어 놓으세요.";
        return m.chips_on?L"성·관문을 누르면 무장이 열립니다. 이름 옆 숫자는 눌러서 바로 고칩니다.":L"성·관문을 누르면 그곳의 무장과 수치가 열립니다.";
    case ModeArea:
        if(m.check_page)return m.check_page==1?L"빨간 테두리 지역을 누르고, 이어서 딸릴 성을 누르세요.":L"이름을 고칠 거점을 누르세요. 빨간 테두리가 이름이 같은 거점입니다.";
        if(m.siege_page)return L"지역을 누르면 고르고, 고른 지역을 한 번 더 누르면 포위점령 설정이 바뀝니다.";
        if(!m.area)return L"성·관문·항구·마을을 누르면 그 영역이 주황색으로 보입니다.";
        return m.cut?L"주황 테두리 안을 누른 채 끌면 영역에서 떼어냅니다.":L"테두리를 끌면 넓어지고, 한가운데 칸을 끌면 인접선을 잇거나 중심을 옮깁니다.";
    case ModeGround:return L"왼쪽에서 지형을 고르고 지도를 칠하세요. Alt+클릭은 그 칸의 지형을 가져옵니다.";
    default:return L"성·관문을 누르면 무장 화면으로 갑니다. 「닫기」를 누르면 앞 화면으로 돌아갑니다.";
    }
}
// ---- 초상화 줄 (baseid-69): who is in the open city or gate. A press opens him, dragging him onto another place moves him there.
static void screen_faces(const sedit::World &w,int bw,int guide_y) {
    using namespace gfx;
    const unsigned b=m.base_detail;
    if(ui_mode()!=ModeOfficers || session::blocked || !b || m.owner_target || m.people_all || !sedit::base_at(w,b)) {hide_surface(SurfFaces);m.face_top=0;return;}
    struct One {unsigned n,st,sum;};static std::vector<One> list;static uint64_t key;static unsigned listed;
    const uint64_t now=Hasher().add(u64(b)).add(u64(edit::current.ops.size())).add(u64(edit::undo.size())).add(u64(edit::dirty)).add(u64(people_epoch)).h;
    if(now!=key) {
        key=now;list.clear();if(listed!=b) {listed=b;m.face_top=0;}
        sedit::each_person(w,[&](unsigned n,uint8_t *p) {const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);if(st>=sedit::StRuler && st<=sedit::StCaptive && place_of(w,p)==b)list.push_back({n,st,stat_sum(p)});});
        std::stable_sort(list.begin(),list.end(),[](const One &a,const One &c) {return a.st!=c.st?a.st<c.st:a.sum>c.sum;});
    }
    if(list.empty()) {hide_surface(SurfFaces);return;}
    constexpr unsigned Fit=10;const unsigned n=static_cast<unsigned>(list.size()),fits=std::min(Fit,n);const bool more=n>Fit;
    m.face_top=more?std::min(m.face_top,n-Fit):0u;
    const double cell=70,side=more?30:0,wide=std::max(470.0,16+fits*cell+side*2),high=122,left=(wide-fits*cell)/2;
    Hasher k;k.add(now).add(u64(m.face_top)).add(u64(m.person>=0?static_cast<unsigned>(m.person):0u)).add(u64(m.drag_on?m.drag_person:0u));
    for(unsigned i=0;i<fits;++i)if(uint8_t *p=sedit::person_num(w,list[m.face_top+i].n))k.add(u64(faces_read::get(face_of(p))!=nullptr));
    const int at=panel_right?std::max((bw-X(wide))/2,X(16+560+8)):std::min((bw-X(wide))/2,bw-X(16+560+8+wide));   // beside the save box
    put_surface(SurfFaces,wide,high,at,guide_y-X(high)-X(6),k,[&] {
        unsigned over=0;
        for(unsigned i=0;i<fits;++i) {
            const One &o=list[m.face_top+i];uint8_t *p=sedit::person_num(w,o.n);if(!p)continue;
            const double x=left+i*cell;const bool hv=hovering(HFace,o.n),open=m.person==static_cast<int>(o.n);if(hv)over=o.n;
            draw_face(p,x+3,36,64,open || hv?tone::AccentHi:tone::GoldDim);
            fit_text(x,100,cell,22,person_name_of(p),FSmall,o.st==sedit::StRuler?tone::AccentHi:o.st>=sedit::StFree?tone::Muted:tone::Text,DT_CENTER);
            hot(x,34,cell,86,HFace,o.n);
        }
        if(more) {{const Why why(L"첫 무장입니다.");button(6,36,26,64,L"◀",HAct,ActFacesBack,m.face_top>0);}{const Why why(L"마지막 무장입니다.");button(wide-32,36,26,64,L"▶",HAct,ActFacesNext,m.face_top+Fit<n);}}
        std::wstring line=L"「"+base_name(w,b)+L"」 무장 "+std::to_wstring(n)+L"명  ·  끌어서 다른 성에 놓으면 옮겨 갑니다";
        if(uint8_t *p=over?sedit::person_num(w,over):nullptr) {
            static const wchar_t *const names[5]={L"통",L"무",L"지",L"정",L"매"};
            line=person_name_of(p)+L"  ("+status_word(sedit::field<uint8_t>(p,sedit::off::PersonStatus))+L")  ";for(unsigned i=0;i<5;++i)line+=std::wstring(L" ")+names[i]+L" "+std::to_wstring(p[0xEC+i]);
        }
        fit_text(12,5,wide-142,28,line,FSmall,over?tone::Title:tone::Muted,DT_LEFT);
        {const About about(AbBase,b);button(wide-124,5,116,27,L"표에서 고치기",HAct,ActTableBase,true,false,SPlain,FSmall);}
    });
}
static void screen_surfaces(const sedit::World &w,unsigned hex,ULONGLONG now) {
    using namespace gfx;
    if(!faces[FSmall] || s<=0)return;   // the panel raster has not made the fonts yet
    int bw=0,bh=0;std::wstring comp;
    AcquireSRWLockShared(&lock);bw=buffer_w;bh=buffer_h;comp=ime_comp;ReleaseSRWLockShared(&lock);
    const int edge=X(16),mode=ui_mode();InterlockedExchange(&arrows_on,mode==ModeTable && m.t_kind?1:0);
    static const wchar_t *const closed=L"지금은 편집할 수 없습니다. 아래 안내를 보세요.";
    put_surface(SurfBar,644,66,(bw-X(644))/2,X(14),Hasher().add(u64(static_cast<unsigned>(mode))).add(u64(session::blocked)),[&] {
        static const struct {int tab;unsigned icon;const wchar_t *name;} items[3]={{TabBase,editor_icons::Helmet,L"무장"},{TabArea,editor_icons::Hex,L"영역"},{TabTerrain,editor_icons::Mountain,L"지형"}};
        for(int i=0;i<3;++i) {
            const double x=8+i*149.0;const unsigned arg=static_cast<unsigned>(items[i].tab);const bool on=mode==i,hv=!on && hovering(HTab,arg);
            fill(x,8,146,50,on?rgb24(0x7A,0x24,0x1D):hv?tone::RowSel:tone::Row);frame(x,8,146,50,on?tone::AccentHi:tone::GoldDim,on?2:1);
            draw_icon(items[i].icon,x+20,15,36,on?tone::Title:tone::Accent);
            text(x+66,8,72,50,items[i].name,FHead,on?tone::Title:tone::Text);
            if(!session::blocked)hot(x,8,146,50,HTab,arg);else locked(x,8,146,50,closed);
            if(on)chosen_spot(HTab,arg);
        }
        {   // baseid-79: the fourth one works without the map
            const bool on=mode==ModeTable,hv=!on && hovering(HAct,ActTable);
            fill(455,8,181,50,on?rgb24(0x7A,0x24,0x1D):hv?tone::RowSel:tone::Row);frame(455,8,181,50,on?tone::AccentHi:tone::GoldDim,on?2:1);
            draw_icon(editor_icons::Scroll,467,15,36,on?tone::Title:tone::Accent);
            text(511,8,121,50,L"집중 편집",FHead,on?tone::Title:tone::Text);
            if(!session::blocked)hot(455,8,181,50,HAct,ActTable);else locked(455,8,181,50,closed);
        }
    });
    const int more_x=bw-edge-X(228);const bool finding=mode==ModeData && m.tab==TabFind;
    put_surface(SurfMore,228,46,more_x,X(24),Hasher().add(u64(m.more_on)).add(u64(mode==ModeData)).add(u64(finding)).add(u64(session::blocked)),[&] {
        const Why why(closed);button(4,4,104,38,L"찾기",HAct,ActFind,!session::blocked,finding);
        button(112,4,112,38,m.more_on?L"자료 ▲":L"자료 ▼",HAct,ActMore,!session::blocked,mode==ModeData && !finding);
    });
    if(m.more_on && !session::blocked) {
        const bool file=!session::file.empty();const unsigned n=DataPages+(file?1u:0u);
        put_surface(SurfMoreList,200,12+n*38.0,panel_right?bw-edge-X(480+8+200):bw-edge-X(200),X(74),Hasher().add(u64(static_cast<unsigned>(m.tab))).add(u64(static_cast<unsigned>(mode))).add(u64(file)).add(u64(now<m.delete_armed)),[&] {
            for(unsigned i=0;i<DataPages;++i)button(8,8+i*38.0,184,34,data_pages[i].name,HMore,i,true,mode==ModeData && data_pages[i].tab==m.tab);
            if(file)button(8,8+DataPages*38.0,184,34,now<m.delete_armed?L"정말 삭제":L"이 시나리오 삭제",HDelete,0,true,false,SDanger);
        });
    } else hide_surface(SurfMoreList);
    int guide_y=bh;
    {
        const std::wstring line=guide_text(w),cell=session::blocked?std::wstring():mode==ModeTable?std::wstring(L"Ctrl+Z 되돌리기   ·   Esc 고르기 풀기 · 지도로 돌아가기"):cell_text(w,hex),note=session::message;
        const double lh=std::max(22.0,static_cast<double>(para_height(612,line,FBody))+2),nh=note.empty()?0.0:static_cast<double>(para_height(612,note,FSmall))+10,h=14+lh+nh+30;
        guide_y=bh-edge-X(h);
        put_surface(SurfGuide,640,h,(bw-X(640))/2,guide_y,Hasher().add(line).add(cell).add(note),[&] {
            para(14,8,612,lh+2,line,FBody,tone::Title);
            double y=10+lh;
            if(nh>0) {para(14,y+2,612,nh-2,note,FSmall,tone::AccentHi);y+=nh;}
            fill(14,y+2,612,1,tone::GoldDim);
            text(14,y+4,612,22,cell,FTiny,tone::Muted);
        });
    }
    screen_faces(w,bw,guide_y);table_surface(w,bw,bh,comp);
    const double save_h=98;const int save_x=panel_right?edge:bw-edge-X(560),save_y=bh-edge-X(save_h);
    {
        const bool naming=m.text_field==TfName,file=!session::file.empty(),undo=!session::blocked && !edit::undo.empty(),leave=now<m.exit_armed,gates=home_list.empty() && name_list.empty();const unsigned bad=static_cast<unsigned>(to_check());
        Hasher key;key.add(shown_name()).add(base_title).add(u64(edit::dirty)).add(u64(undo)).add(u64(file)).add(u64(session::blocked)).add(u64(leave)).add(u64(bad)).add(u64(gates)).add(u64(naming));
        if(naming)key.add(m.text).add(u64(m.caret)).add(comp);
        put_surface(SurfSave,560,save_h,save_x,save_y,key,[&] {
            const std::wstring comp_was=comp_now;comp_now=comp;
            text_box(12,10,330,34,TfName,0,shown_name(),L"시나리오 이름",56);
            comp_now=comp_was;
            if(naming)text(282,10,52,34,std::to_wstring(m.text.size())+L"/"+std::to_wstring(sedit::NameChars),FTiny,tone::Muted,DT_RIGHT);
            const bool unsaved=edit::dirty!=0;
            text(352,8,196,20,session::blocked?std::wstring(L"편집할 수 없음"):unsaved?std::to_wstring(edit::dirty)+L"건 저장 안 함":file?std::wstring(L"저장됨"):std::wstring(L"아직 저장 안 함"),FTiny,unsaved?tone::Accent:tone::Muted,DT_RIGHT);
            text(352,27,196,20,base_title.empty()?std::wstring():L"원본 「"+base_title+L"」",FTiny,tone::Muted,DT_RIGHT);
            {const Why why(session::blocked?closed:L"되돌릴 편집이 없습니다.");button(12,52,98,36,L"되돌리기",HUndo,0,undo,false,SPlain,FSmall);}
            const Why why(closed);
            button(116,52,file?90:196,36,file?L"저장":L"시나리오로 저장",HSave,0,!session::blocked,false,SPrimary);
            if(file)button(212,52,100,36,L"새로 저장",HSave,1,!session::blocked,false,SPlain,FSmall);
            if(bad)button(318,52,134,36,(gates?L"막다른 관문 ":L"확인할 것 ")+std::to_wstring(bad),HAct,ActIssues,true,false,SDanger,FSmall);
            button(458,52,90,36,leave?L"정말 끝내기":L"끝내기",HExit,0,true,false,SPlain,FSmall);
        });
    }
    if(!to_check())m.issues_on=false;
    if(m.issues_on) {
        const size_t rows=std::min<size_t>(6,dead_list.size()),homes=home_list.size(),names=name_list.size();const bool only=!homes && !names;
        const double gates_h=rows?(only?54.0:82.0)+static_cast<double>(rows)*38.0+6:0.0,h=46+gates_h+(homes?76:0)+(names?76:0)+(m.issues_save?42:0)+6;
        Hasher key;key.add(u64(m.issues_save)).add(u64(dead_list.size())).add(u64(homes)).add(u64(names));for(size_t i=0;i<rows;++i)key.add(u64(dead_list[i].area)).add(u64(dead_list[i].leads)).add(place_shown_name(w,dead_list[i].area));
        put_surface(SurfIssues,460,h,panel_right?edge:bw-edge-X(460),save_y-X(h)-X(8),key,[&] {
            text(16,10,340,30,only?L"막다른 관문 "+std::to_wstring(rows?dead_list.size():0)+L"곳":m.issues_save?std::wstring(L"저장하기 전에 확인하세요"):std::wstring(L"확인할 것"),FHead,tone::Title);
            button(368,10,76,30,L"닫기",HAct,ActIssuesClose,true,false,SPlain,FSmall);
            double at=46;
            const auto part=[&](const std::wstring &name,const wchar_t *why,const wchar_t *act,unsigned code) {   // baseid-115·116
                fill(16,at-2,428,1,tone::GoldDim);
                text(16,at+2,290,26,name,FBody,tone::AccentHi);para(16,at+28,290,44,why,FTiny,tone::Muted);button(314,at+16,130,36,act,HAct,code,true,false,SPrimary,FSmall);at+=76;
            };
            if(homes)part(L"소속 성을 정할 지역 "+std::to_wstring(homes)+L"곳",L"이웃한 성이 여러 곳이거나 더 가까운 성이 있습니다.",L"정하러 가기",ActHomes);
            if(names)part(L"이름이 같은 거점 "+std::to_wstring(names)+L"곳",L"목록에서 태수가 여러 명으로 보입니다.",L"이름 고치기",ActNames);
            if(rows && !only) {fill(16,at-2,428,1,tone::GoldDim);text(16,at+2,428,26,L"막다른 관문 "+std::to_wstring(dead_list.size())+L"곳",FBody,tone::AccentHi);at+=28;}
            if(rows)para(16,at,428,54,L"관문은 지나갈 수 있는 이웃 지역이 2곳 이상이어야 합니다. 그렇지 않으면 컴퓨터가 이 관문을 길로 쓰지 않습니다.",FSmall,tone::Muted);
            for(size_t i=0;i<rows;++i) {
                const double y=at+54+static_cast<double>(i)*38.0;
                text(16,y,290,34,L"「"+place_shown_name(w,dead_list[i].area)+L"」  지나갈 곳 "+std::to_wstring(dead_list[i].leads)+L"곳",FSmall,tone::Danger);
                button(314,y,130,34,L"고치러 가기",HIssue,dead_list[i].area,true,false,SPlain,FSmall);
            }
            if(m.issues_save)button(16,h-44,428,36,L"고치지 않고 그대로 저장",HAct,ActIssuesSave);
        });
    } else hide_surface(SurfIssues);
}
// ---- 이름 옆 숫자 (baseid-66 「금 군량 병력은 성이나 관문 이름 우측에 바로 떠서 마우스나 숫자편집기로 바로 눌러서 편집」)
struct ChipState {bool placed=false,wide=false;float seen[2]={};ULONGLONG seen_at=0;unsigned cell=sedit::HexCount;uint64_t key=0;map_draw::Chip chip;bool measured=false;unsigned asked=0;};
static std::map<unsigned,ChipState> chip_states;
static unsigned chip_serial;static bool chips_shown;
// baseid-84, 120: 16 + area field = the ground the city itself stands on (금 산출·군량 산출·병사 산출·인구), the second column. It was the sum over all its
// areas until 2026-12-19 (user 「본성 인구수를 따로 조절해야지 본성이 갖고 있는 거점 인구수 합계를 조절하면 안되지~」).
constexpr unsigned ChipSum=16;
static unsigned chip_fields(unsigned b,unsigned out[8]) {   // 성 = 금·군량·병사·사기 (baseid-80, the order the user gave), 관문 = 병사·사기·내구
    if(sedit::city_number(b)) {out[0]=sedit::BaseFieldGold;out[1]=sedit::BaseFieldFood;out[2]=sedit::BaseFieldTroops;out[3]=sedit::BaseFieldMorale;
        out[4]=ChipSum+sedit::AreaFieldCommerce;out[5]=ChipSum+sedit::AreaFieldFarm;out[6]=ChipSum+sedit::AreaFieldBarracks;out[7]=ChipSum+sedit::AreaFieldPopulation;return 4u;}
    out[0]=sedit::BaseFieldTroops;out[1]=sedit::BaseFieldMorale;out[2]=out[3]=sedit::BaseFieldDurability;return 3u;
}
static const wchar_t *sum_name(unsigned f) {return f==sedit::AreaFieldCommerce?L"금 산출":f==sedit::AreaFieldFarm?L"군량 산출":f==sedit::AreaFieldBarracks?L"병사 산출":L"인구";}
static bool chip_on(const sedit::World &w,unsigned b,unsigned f) {return sedit::base_at(w,b) && (f>=ChipSum?f<ChipSum+sedit::AreaFields && sedit::city_number(b) && base_area_of(w,b):f<sedit::BaseFields && sedit::base_field_on(b,f));}
static long long chip_value(const sedit::World &w,unsigned b,unsigned f) {return f>=ChipSum?sedit::read_area_field(w,base_area_of(w,b),f-ChipSum):sedit::read_base_field(w,b,f);}
static long long chip_limit(const sedit::World &w,unsigned b,unsigned f) {
    return static_cast<long long>(f>=ChipSum?sedit::area_field_max(f-ChipSum):sedit::base_field_limit(w,b,f));
}
static unsigned chip_about(const sedit::World &w,unsigned b,unsigned f) {return f>=ChipSum?about_of(AbArea,base_area_of(w,b)):about_of(AbBase,b);}   // baseid-125
static const wchar_t *chip_name(unsigned f) {return f>=ChipSum?sum_name(f-ChipSum):f==sedit::BaseFieldTroops?L"병사":f==sedit::BaseFieldGold?L"금":f==sedit::BaseFieldFood?L"군량":f==sedit::BaseFieldMorale?L"사기":L"내구";}
static bool chip_chosen(unsigned b) {return std::find(m.chip_sel.begin(),m.chip_sel.end(),b)!=m.chip_sel.end();}
constexpr double ChipW=146,ChipW2=172,ChipRow=28,PlateMiddle=-84;   // baseid-74 「금 군량 병사가 조금 작은거같아 키워야할거같아」 (108 x 21 before); the name plate stands that far above the base's point
static void draw_chip(const sedit::World &w,unsigned b,const unsigned *f,unsigned rows,bool wide,bool chosen) {
    using namespace gfx;
    for(unsigned k=0;k<(wide?2u:1u);++k)for(unsigned i=0;i<rows;++i) {
        const unsigned id=f[k*4+i],arg=(b<<8)|id;const bool editing=m.chip_edit==arg+1 && m.text_field==TfNum,hv=hovering(HChip,arg);
        const double x=k?ChipW:0,y=i*ChipRow,wide_by=k?ChipW2:ChipW,lw=k?68:36;
        fill(x,y,wide_by,ChipRow,editing?tone::Field:hv?tone::RowSel:tone::Paper);
        text(x+8,y,lw,ChipRow,chip_name(id),FSmall,tone::Accent);
        const std::wstring v=grouped(static_cast<unsigned long long>(chip_value(w,b,id)));const double vx=x+8+lw,vw=wide_by-lw-16;
        if(editing)text(vx,y,vw,ChipRow,(m.text.empty()?v:m.text+comp_now)+L"|",FNum,m.text.empty()?tone::Off:tone::Text,DT_RIGHT);
        else text(vx,y,vw,ChipRow,v,FNum,hv?tone::AccentHi:tone::Text,DT_RIGHT);
        if(i)fill(x+4,y,wide_by-8,1,tone::GoldDim);
    }
    if(wide)fill(ChipW,3,1,rows*ChipRow-6,tone::GoldDim);
    frame(0,0,wide?ChipW+ChipW2:ChipW,rows*ChipRow,chosen?tone::AccentHi:tone::GoldDim,chosen?2:1);
}
#ifndef SEDIT_HARNESS
// Where the game's own name plate of a base ends on the screen (the label object's place and size, +0x20..+0x2C). Only a measure: anything
// that is not where a plate can be leaves the usual place beside it.
static bool label_box(Obj base,uint32_t out[4]) {
    __try {
        Obj l=models::label_found(base);if(!l || l==base)return false;
        memcpy(out,l+0x20,16);return true;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
static void measure_label(const sedit::World &w,unsigned b,ChipState &c,const float m16[16],float W,float H) {
    ++c.asked;uint32_t raw[4]={};
    const map_draw::P2 p=map_draw::project(m16,c.chip.at,W,H);if(!p.ok || p.x<0 || p.y<0 || p.x>W || p.y>H)return;
    const bool got=label_box(sedit::base_at(w,b),raw);float v[4];memcpy(v,raw,sizeof(v));
    const auto sane=[](float f) {return std::isfinite(f) && f>0.5f && f<8000;};
    if(!(sane(v[0]) && sane(v[1]) && sane(v[2]) && sane(v[3])))for(int i=0;i<4;++i)v[i]=static_cast<float>(static_cast<int32_t>(raw[i]));
    const float k=static_cast<float>(gfx::s);bool ok=false;
    for(const float scale:{1.0f,W/1920.0f}) {   // screen pixels, or the 1920 wide design
        // (v[0], v[1]) is the middle of the plate, not its corner: in the user's picture of 2026-12-19 (1280 x 720) the numbers stood 35 pixels right of the
        // plate's end. 20 = that picture's plate end, measured from the middle, and a small gap.
        const float right=(v[0]+v[2]*0.5f)*scale-p.x,middle=v[1]*scale-p.y;
        // 75: the plate's end is never nearer than that. baseid-87: right after the map stops the label still has its old place, so a place counts only
        // when it is the same one a moment later (27..39 pixels instead of 62 put the numbers over 「장사」).
        if(got && !ok && right>75*k && right<260*k && middle>-200*k && middle<20*k) {
            if(std::fabs(c.seen[0]-right)>1.5f || std::fabs(c.seen[1]-middle)>1.5f) {c.seen[0]=right;c.seen[1]=middle;return;}
            c.chip.dx=right+20*k;c.chip.dy=middle-static_cast<float>(c.chip.rows*ChipRow/2)*k;ok=c.placed=true;}
        if(ok) {v[0]=right;v[1]=middle;break;}
    }
    c.measured=ok;
    static unsigned logged;if(logged<12) {++logged;const auto clip=[](float f) {return static_cast<uint32_t>(static_cast<int>(std::max(-30000.0f,std::min(30000.0f,f))))&65535u;};
        editor_log("scenario_editor_chip_label",b|(got?256u:0u)|(ok?512u:0u)|((clip(v[2])&4095u)<<16),clip(ok?v[0]:v[0]-p.x)|(clip(ok?v[1]:v[1]-p.y)<<16));}   // ok: where the plate ends and its middle, from the base's point
}
#endif
static void chip_pad(const map_draw::ChipRect *at,int bw,int bh) {   // the number pad beside the number being typed
    using namespace gfx;
    if(!m.chip_edit || m.text_field!=TfNum || !at) {hide_surface(SurfPad);return;}
    int x=at->x+at->w+X(8),y=at->y-X(40);if(x+X(172)>bw)x=at->x-X(180);
    x=std::max(0,x);y=std::max(0,std::min(y,bh-X(210)));
    put_surface(SurfPad,172,210,x,y,Hasher(),[&] {
        static const wchar_t *const pad_faces[12]={L"7",L"8",L"9",L"4",L"5",L"6",L"1",L"2",L"3",L"−",L"0",L"←"};
        static const unsigned keys[12]={'7','8','9','4','5','6','1','2','3','-','0',8};
        for(unsigned i=0;i<12;++i)button(6+(i%3)*54.0,6+(i/3)*40.0,52,36,pad_faces[i],HKey,keys[i]);
        button(6,166,79,36,L"지움",HKey,1,true,false,SPlain,FSmall);
        button(87,166,79,36,L"확인",HKey,13,true,false,SPrimary,FSmall);
    });
}
static void update_chips(const sedit::World &w,unsigned hex) {
    const bool on=ui_mode()==ModeOfficers && m.chips_on && !session::blocked && gfx::faces[gfx::FSmall] && map_draw::grid().ok;
    if(!on) {
        if(chips_shown) {chips_shown=false;chip_states.clear();AcquireSRWLockExclusive(&lock);map_draw::chips.clear();++map_draw::chips_rev;map_draw::chip_rects.clear();ReleaseSRWLockExclusive(&lock);}
        hide_surface(SurfPad);return;
    }
    std::vector<unsigned> need;std::vector<map_draw::ChipRect> rects;int bw=0,bh=0;
    AcquireSRWLockShared(&lock);need=map_draw::chips_wanted;rects=map_draw::chip_rects;bw=buffer_w;bh=buffer_h;ReleaseSRWLockShared(&lock);
    for(const map_draw::ChipRect &r:rects)need.push_back(r.base);
    const uint64_t hover=hover_on(OverChip);const bool on_chip=static_cast<unsigned>(hover>>32)==HChip;
    const unsigned under=on_chip?static_cast<unsigned>(hover&0xFFFFFFFFu)>>8:hex<sedit::HexCount?base_pick(hex):0u;
    const unsigned typing=m.chip_edit?(m.chip_edit-1)>>8:0u;const float k=static_cast<float>(gfx::s);
    static uint64_t ground;const uint64_t ground_now=Hasher().add(u64(edit::current.ops.size())).add(u64(edit::undo.size())).add(u64(map_rev)).add(static_cast<uint64_t>(gfx::s*100000)).h;
    const bool moved=ground!=ground_now || !chips_shown;bool changed=!chips_shown;ground=ground_now;chips_shown=true;
#ifndef SEDIT_HARNESS
    static float last_camera[16];float camera[16];const bool seen=map_draw::read_camera(camera),still=seen && !memcmp(camera,last_camera,sizeof(camera));
    if(seen)memcpy(last_camera,camera,sizeof(camera));
    static float zoom,measure_size;const float zoom_now=map_draw::cell_px;   // another zoom or screen size: the plates are measured again
    if(still && (std::fabs(zoom_now-zoom)>zoom*0.06f || measure_size!=k)) {const bool size=measure_size!=k;zoom=zoom_now;measure_size=k;for(auto &c:chip_states) {c.second.measured=false;c.second.asked=0;if(size) {c.second.placed=false;c.second.cell=sedit::HexCount;}}}
#endif
    const bool near_by=map_draw::cell_px*1080.0f>=44.0f*static_cast<float>(bh);   // the second column stands there from this zoom on; before it, for the base pointed at or chosen
    std::vector<unsigned> gone;for(const auto &c:chip_states)gone.push_back(c.first);
    for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b)) {
        uint8_t *bd=sedit::base_at(w,b)?sedit::building_at(w,b):nullptr;const unsigned cell=bd?sedit::field<uint16_t>(bd,sedit::off::BuildingCell):sedit::HexCount;
        if(cell>=sedit::HexCount || !cell)continue;
        gone.erase(std::remove(gone.begin(),gone.end(),b),gone.end());
        ChipState &c=chip_states[b];float at[3];
        if((moved || c.cell!=cell) && map_draw::cell_world(cell,at)) {
            c.cell=cell;c.chip.base=b;c.chip.at={at[0],at[1],at[2]};c.chip.rows=static_cast<int>(chip_fields(b,c.chip.field));
            c.chip.first=gfx::X(ChipW);
            if(!c.placed) {c.chip.dy=static_cast<float>(PlateMiddle-c.chip.rows*ChipRow/2)*k;c.chip.dx=130*k;}
            changed=true;
        }
        const bool strong=b==m.base_detail || b==under || b==typing || chip_chosen(b);
        if(strong!=c.chip.strong) {c.chip.strong=strong;changed=true;}
        c.wide=c.chip.rows==4 && (strong || near_by);
    }
    for(unsigned b:gone) {chip_states.erase(b);changed=true;}
    unsigned budget=12;
    for(unsigned b:need) {
        const auto it=chip_states.find(b);if(it==chip_states.end() || it->second.cell>=sedit::HexCount)continue;
        ChipState &c=it->second;const unsigned rows=static_cast<unsigned>(c.chip.rows);const bool chosen=chip_chosen(b) || b==m.base_detail;
        const uint64_t over=on_chip && under==b?hover:0;
        Hasher key;key.add(over).add(u64(chosen)).add(static_cast<uint64_t>(gfx::s*100000));
        key.add(u64(c.wide));for(unsigned i=0;i<(c.wide?8u:rows);++i)key.add(static_cast<uint64_t>(chip_value(w,b,c.chip.field[i])));
        if(typing==b)key.add(u64(m.chip_edit)).add(m.text).add(comp_now).add(u64(static_cast<unsigned>(m.text_field)));
#ifndef SEDIT_HARNESS
        if(still && !c.measured && c.asked<24 && now_ms()>=c.seen_at+140) {c.seen_at=now_ms();measure_label(w,b,c,camera,static_cast<float>(bw),static_cast<float>(bh));changed|=c.measured;}
#endif
        if((c.chip.rev && c.key==key.h) || !budget)continue;
        --budget;
        on_canvas(chip_canvas[c.wide?2:rows==4?0:1],c.wide?ChipW+ChipW2:ChipW,rows*ChipRow,over,[&]{draw_chip(w,b,c.chip.field,rows,c.wide,chosen);},[&](const uint32_t *bits,int cw,int ch) {
            auto px=std::make_shared<std::vector<uint32_t>>(bits,bits+static_cast<size_t>(cw)*static_cast<size_t>(ch));
            for(uint32_t &p:*px)p|=255u<<24;
            c.chip.px=px;c.chip.w=cw;c.chip.h=ch;c.chip.rev=++chip_serial;if(!c.chip.rev)c.chip.rev=++chip_serial;
            c.key=key.h;changed=true;
        });
    }
    if(changed) {
        std::vector<map_draw::Chip> list;list.reserve(chip_states.size());for(const auto &c:chip_states)if(c.second.cell<sedit::HexCount)list.push_back(c.second.chip);
        AcquireSRWLockExclusive(&lock);map_draw::chips.swap(list);++map_draw::chips_rev;ReleaseSRWLockExclusive(&lock);
    }
    const map_draw::ChipRect *at=nullptr;for(const map_draw::ChipRect &r:rects)if(r.base==typing)at=&r;
    chip_pad(at,bw,bh);
}
static void choose_chip(unsigned b) {const auto it=std::find(m.chip_sel.begin(),m.chip_sel.end(),b);if(it!=m.chip_sel.end())m.chip_sel.erase(it);else m.chip_sel.push_back(b);}
// One value for every chosen base (each within its own cap), one 되돌리기.
static void chip_apply(unsigned f,long long v) {
    const sedit::World w=game_world();unsigned done=0;
    for(unsigned b:m.chip_sel) {
        if(!chip_on(w,b,f))continue;
        const long long to=std::max(0ll,std::min<long long>(chip_limit(w,b,f),v));if(to==chip_value(w,b,f))continue;
        const size_t before=edit::undo.size();const unsigned dirty=edit::dirty;
        if(!(f>=ChipSum?set_area_field(base_area_of(w,b),f-ChipSum,static_cast<uint32_t>(to)):live_tail(sedit::Op{sedit::OpKind::BaseFieldSet,b,f,static_cast<uint32_t>(to)})))continue;
        if(done && (edit::dirty!=dirty || edit::undo.size()!=before) && !edit::undo.empty())edit::undo.back().joined=true;
        ++done;
    }
    session::say(L"거점 "+std::to_wstring(done)+L"곳의 "+chip_name(f)+L" 수치를 함께 바꿨습니다.");
    editor_log("scenario_editor_chip_many",f|(done<<8),static_cast<unsigned>(v));
}
static void chip_press(unsigned arg,bool shift) {
    const sedit::World w=game_world();const unsigned b=arg>>8,f=arg&255u;
    if(m.text_field)end_text(true);
    if(!chip_on(w,b,f)) {drop_focus();return;}
    if(shift) {choose_chip(b);drop_focus();session::say(m.chip_sel.empty()?std::wstring(L"고른 거점이 없습니다."):L"거점 "+std::to_wstring(m.chip_sel.size())+L"곳을 골랐습니다. 숫자를 눌러 값을 쓰면 모두 바뀝니다.");return;}
    if(!m.chip_sel.empty() && !chip_chosen(b))m.chip_sel.clear();
    if(m.base_detail!=b || m.people_all || m.person>=0)choose_base(b);
    m.num_arg=(f>=ChipSum?0x420-ChipSum:0x400)+f;m.num_about=chip_about(w,b,f);num_meta[num_key(m.num_about,m.num_arg)]=NumMeta{chip_value(w,b,f),0,chip_limit(w,b,f)};
    start_text(TfNum,0,m.num_about);
    if(m.text_field==TfNum)m.chip_edit=arg+1;else drop_focus();
}
static void chip_wheel(unsigned arg,int dir,bool shift) {
    const unsigned b=arg>>8,f=arg&255u;const sedit::World w=game_world();
    if(m.text_field==TfNum) {end_text(true);drop_focus();}
    if(chip_on(w,b,f))step((f>=ChipSum?0x420-ChipSum:0x400)+f,dir,shift,chip_about(w,b,f));
}
// ---- 영역 테두리
// What the open 자료 page is about, on the map (baseid-69): the land of the force, of the bases where the holders of the trait or the owner of the
// treasure are, of the cities with the 지역이점.
static void data_land(const sedit::World &w,std::vector<uint8_t> &in) {
    std::vector<uint8_t> base(sedit::LastCity+1,static_cast<uint8_t>(0)),area(sedit::MaxArea+1,static_cast<uint8_t>(0));
    const auto here=[&](unsigned n) {if(uint8_t *p=sedit::person_num(w,n)) {const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);if(st>=sedit::StRuler && st<=sedit::StCaptive)base[place_of(w,p)]=1;}};
    if(m.tab==TabForce && m.force_a>0) {for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))if(sedit::base_at(w,b) && sedit::base_force(w,b)==static_cast<unsigned>(m.force_a))base[b]=1;}
    else if(m.tab==TabTrait && m.trait) {for(unsigned n:sedit::trait_holders(w,m.trait))here(n);}
    else if(m.tab==TabGeo && m.geo) {for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_city(b))if(uint8_t *o=sedit::base_at(w,b)) {uint8_t *s=sedit::state_at(w,sedit::field<uint8_t>(o,sedit::CityState));if(s && sedit::field<uint8_t>(s,sedit::StateGeo)==m.geo)base[b]=1;}}
    else if(m.tab==TabTreasure && m.treasure)if(uint8_t *t=sedit::treasure_at(w,m.treasure)) {
        const unsigned st=sedit::field<uint8_t>(t,sedit::off::TreasureState);
        if(st==1)here(sedit::field<uint16_t>(t,sedit::off::TreasureOwner));
        else if(st==2) {const unsigned a=sedit::field<uint16_t>(t,sedit::off::TreasureLocation);if(a<=sedit::MaxArea)area[a]=1;}
    }
    base[0]=0;area[0]=0;
    for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))if(base[b] && sedit::base_at(w,b) && !sedit::city_number(b)) {const unsigned a=base_area_of(w,b);if(a)area[a]=1;}
    for(unsigned a=1;a<=sedit::MaxArea;++a)if(sedit::area_at(w,a)) {const unsigned home=area_home_base(w,a);if(home && home<=sedit::LastCity && base[home] && sedit::city_number(home))area[a]=1;}
    for(unsigned h=0;h<sedit::HexCount;++h) {const unsigned a=sedit::cell_area(w,h);in[h]=a<=sedit::MaxArea && area[a];}
}
static void update_overlay(const sedit::World &w,unsigned hex) {
    static map_draw::Heights heights;static map_draw::Scene base;static uint64_t base_key,key;static bool any;
    const int mode=ui_mode();
    const uint64_t ground=Hasher().add(u64(edit::current.ops.size())).add(u64(edit::undo.size())).add(u64(edit::dirty)).add(u64(map_rev)).add(u64(m.stroke_cells)).add(u64(reinterpret_cast<uintptr_t>(w.root))).h;
    const unsigned under=hex<sedit::HexCount?sedit::cell_area(w,hex):0u,city=mode==ModeOfficers?m.base_detail:0u;
    const uint64_t base_now=Hasher().add(ground).add(u64(static_cast<unsigned>(mode))).add(u64(m.area)).add(u64(city)).add(dead_key).add(u64(m.place_page)).add(u64(m.siege_page)).add(u64(m.check_page)).add(u64(mode!=ModeData?0u:static_cast<unsigned>(m.tab)<<24|(m.tab==TabForce?static_cast<unsigned>(m.force_a):m.tab==TabTrait?m.trait:m.tab==TabTreasure?m.treasure:m.tab==TabGeo?m.geo:0u))).h;
    const bool drop=m.drag_on && !m.drag_shift;const unsigned into=drop && hex<sedit::HexCount?base_pick(hex):0u;
    const uint64_t now=Hasher().add(base_now).add(u64(mode==ModeOfficers?into:hex)).add(u64(m.radius)).add(u64(m.natural_radius)).add(u64(m.terrain)).add(u64(static_cast<unsigned>(m.tool))).add(u64(m.cut)).add(u64(m.place_kind)).add(u64(m.place_radius)).add(u64(m.link_drag)).add(u64(mode==ModeData && m.tab==TabTactic?m.tactic:0u)).h;
    if(now==key || !map_draw::grid().ok)return;
    key=now;
    const auto cells_of=[&](const std::vector<uint8_t> &in) {std::vector<int> out;for(unsigned h=0;h<sedit::HexCount;++h)if(in[h])out.push_back(static_cast<int>(h));return out;};
    const auto border=[&](map_draw::Scene &s,const std::vector<uint8_t> &in,uint32_t colour,float half,float alpha) {map_draw::outline(s,heights,cells_of(in),[&](int c) {return in[static_cast<size_t>(c)]!=0;},colour,half,alpha);};
    constexpr uint32_t Orange=rgb24(0xFF,0x8C,0x1E),Red=rgb24(0xE8,0x3A,0x2A),Pale=rgb24(0xFF,0xE2,0xB4),Violet=rgb24(0x9A,0x5C,0xFF);
    std::vector<uint8_t> in(sedit::HexCount,static_cast<uint8_t>(0));
    const auto area_in=[&](unsigned a) {for(unsigned h=0;h<sedit::HexCount;++h)in[h]=sedit::cell_area(w,h)==a;};
    const auto land_in=[&](unsigned b) {for(unsigned h=0;h<sedit::HexCount;++h) {const unsigned a=sedit::cell_area(w,h);in[h]=a && area_home_base(w,a)==b;}};
    if(base_now!=base_key) {
        base_key=base_now;base=map_draw::Scene();heights=map_draw::Heights();
        if(city && sedit::base_at(w,city)) {if(sedit::city_number(city))land_in(city);else area_in(base_area_of(w,city));border(base,in,0,4.5f,0.35f);border(base,in,Pale,1.6f,0.9f);}
        if(mode==ModeData) {data_land(w,in);if(std::find(in.begin(),in.end(),static_cast<uint8_t>(1))!=in.end()) {for(int x:cells_of(in))map_draw::fill(base,heights,x,Orange,0.14f);border(base,in,0,6,0.4f);border(base,in,Orange,2.6f,1);}}
        if(mode==ModeArea && m.siege_page) {   // baseid-98: every area 포위점령 leaves out
            for(unsigned h=0;h<sedit::HexCount;++h) {const unsigned a=sedit::cell_area(w,h);in[h]=a && siege_out(w,a);}
            for(int c:cells_of(in))map_draw::fill(base,heights,c,Violet,0.3f);
            border(base,in,0,5,0.35f);border(base,in,Violet,2.2f,1);
        }
        if(mode==ModeArea) {
            const auto warned=[&](unsigned a) {if(a!=m.area) {area_in(a);border(base,in,0,6,0.4f);border(base,in,Red,2.6f,1);}};
            if(m.check_page==1) {   // baseid-115: the land of its city now, the cities it could go to, every open place
                if(m.area && sedit::area_at(w,m.area) && !sedit::area_castle(w,m.area)) {
                    if(const unsigned b=area_home_base(w,m.area)) {land_in(b);for(int c:cells_of(in))map_draw::fill(base,heights,c,Pale,0.12f);border(base,in,Pale,1.6f,0.9f);}
                    const std::vector<sedit::NearCity> all=sedit::near_cities(w,m.area);
                    for(const sedit::NearCity &n:all)if(n.steps==all[0].steps) {area_in(base_area_of(w,n.city));for(int c:cells_of(in))map_draw::fill(base,heights,c,Violet,0.24f);border(base,in,Violet,2.4f,1);}
                }
                for(const sedit::HomeDoubt &d:home_list)warned(d.area);
            } else if(m.check_page==2) {for(const sedit::NameClash &c:name_list)warned(c.area);}
            else if(!m.siege_page)for(const sedit::DeadGate &d:dead_list)warned(d.area);
            if(m.area && sedit::area_at(w,m.area)) {
                if(const unsigned b=area_place_base(w,m.area))if(sedit::city_number(b)) {land_in(b);border(base,in,Pale,1.2f,0.7f);}
                area_in(m.area);
                for(int c:cells_of(in))map_draw::fill(base,heights,c,Orange,0.16f);
                border(base,in,0,7,0.45f);border(base,in,Orange,3.2f,1);
            }
        }
    }
    map_draw::Scene s=base;
    if(into)if(const unsigned a=base_area_of(w,into)) {
        std::fill(in.begin(),in.end(),static_cast<uint8_t>(0));
        for(unsigned h:sedit::hex_disc(area_centre(w,a),1)) {in[h]=1;map_draw::fill(s,heights,static_cast<int>(h),Orange,0.45f);}
        border(s,in,Orange,3,1);
    }
    if(hex<sedit::HexCount && mode==ModeArea) {
        if(m.link_drag) {   // baseid-77 the middle cell in the hand: the way to the other area, or the new middle
            const bool own=under==m.area,joined=!own && under && sedit::areas_linked(w,m.area,under);
            if(!own && under) {area_in(under);border(s,in,0,6,0.4f);border(s,in,joined?Red:Orange,3,1);}
            for(unsigned h:own?std::vector<unsigned>{hex}:sedit::hex_line(area_centre(w,m.area),hex))map_draw::fill(s,heights,static_cast<int>(h),own?Orange:joined?Red:Pale,0.7f);
        }
        std::vector<sedit::Op> plan;if(m.tool==ToolNone && !m.place_page && !m.siege_page && !m.check_page && m.area && !m.link_drag)plan=m.cut?sedit::plan_area_cut(w,m.area,hex,m.radius):sedit::plan_area_grow(w,m.area,hex,m.radius);
        for(const sedit::Op &o:plan)map_draw::fill(s,heights,static_cast<int>(o.a),m.cut?Red:Pale,0.5f);
        if(under && under!=m.area && plan.empty() && m.tool!=ToolPlaceAdd && !m.link_drag) {area_in(under);border(s,in,0,4,0.3f);border(s,in,Pale,1.6f,0.95f);}
        if(m.tool==ToolPlaceAdd)for(unsigned h:sedit::hex_disc(hex,m.place_radius))map_draw::fill(s,heights,static_cast<int>(h),h==hex?Orange:Pale,h==hex?0.6f:0.3f);
        if(m.tool==ToolAreaMove)map_draw::fill(s,heights,static_cast<int>(hex),under==m.area?Orange:Red,0.6f);
    }
    if(hex<sedit::HexCount && mode==ModeGround && (m.tool==ToolTerrain || m.tool==ToolHeight || m.tool==ToolShape || m.tool==ToolNatural || m.tool==ToolCopyPaste)) {
        unsigned kinds=0;const sedit::NaturalKind *nk=sedit::natural_kinds(kinds);
        const uint32_t colour=m.tool==ToolTerrain?sedit::terrain_info(m.terrain).rgb:m.tool==ToolNatural && m.natural<kinds?sedit::terrain_info(nk[m.natural].ids[0]).rgb:Pale;
        std::fill(in.begin(),in.end(),static_cast<uint8_t>(0));
        for(unsigned h:sedit::hex_disc(hex,m.tool==ToolNatural?m.natural_radius:m.radius)) {in[h]=1;map_draw::fill(s,heights,static_cast<int>(h),colour,m.tool==ToolNatural?0.3f:0.5f);}
        border(s,in,0,4,0.4f);border(s,in,rgb24(255,255,255),1.6f,0.95f);
    }
    if(hex<sedit::HexCount && mode==ModeData && m.tab==TabTactic && m.tactic)if(uint8_t *t=sedit::tactic_at(w,m.tactic))for(int col=1;col>=0;--col) {   // how far the tactic reaches
        if(!sedit::read_tactic_field(t,static_cast<unsigned>(col)))continue;
        std::fill(in.begin(),in.end(),static_cast<uint8_t>(0));const unsigned reach=std::min(12u,sedit::read_tactic_field(t,2+static_cast<unsigned>(col)));
        for(unsigned h:sedit::hex_disc(hex,reach)) {in[h]=1;map_draw::fill(s,heights,static_cast<int>(h),col?Pale:Orange,0.25f);}
        border(s,in,0,4,0.4f);border(s,in,col?Pale:Orange,2,1);
    }
    const bool some=!s.lines.empty() || !s.fills.empty();
    if(some || any)map_draw::publish(std::move(s));
    any=some;
}
// ---- input
static void grow_step(unsigned hex) {   // one move of a pressed 넓히기 / 떼어내기: every cell between the last place and this one
    const unsigned from=last_hex<sedit::HexCount?last_hex:hex;unsigned refused=0;
    for(unsigned h:sedit::hex_line(from,hex)) {
        if(h==from && from!=hex)continue;
        const sedit::World w=game_world();
        const std::vector<sedit::Op> ops=m.cut?sedit::plan_area_cut(w,m.area,h,m.radius):sedit::plan_area_grow(w,m.area,h,m.radius);
        if(ops.empty())continue;
        stroke_ops(ops,refused);m.stroke_cells+=static_cast<unsigned>(ops.size());
    }
}
static bool area_near(const sedit::World &w,unsigned hex) {   // the brush here could change the chosen area
    for(unsigned h:sedit::hex_disc(hex,m.radius))if(sedit::cell_area(w,h)==m.area || (!m.cut && sedit::touches_area(w,h,m.area)))return true;
    return false;
}
static unsigned area_press(const sedit::World &w,unsigned hex) {
    const unsigned a=sedit::cell_area(w,hex);
    if(!sedit::area_at(w,a)) {session::say(L"영역이 없는 칸입니다.");return 3;}
    if(m.siege_page) {   // baseid-98: choose it, and pressed again turn it over
        if(a==m.area)siege_turn(a);else {const bool list=m.siege_list;choose_area(a);m.siege_page=true;m.siege_list=list;reveal[LSiege]=static_cast<int>(a);}
        return 4;
    }
    if(m.check_page) {   // baseid-115: a place, then the city it goes to
        const unsigned b=sedit::area_castle(w,a);
        if(m.check_page==1 && b) {if(m.area && m.area!=a && !sedit::area_castle(w,m.area))home_pick(b,m.area);else session::say(L"지역을 먼저 누르세요. 그다음 성을 누르면 그 성에 딸립니다.");return 4;}
        check_choose(a,false);return 4;
    }
    if(m.area && a==m.area && !m.cut && hex==area_centre(w,a) && sedit::area_kind_now(w,a)) {m.link_drag=true;return 5;}   // baseid-77: let go in area_drop
    const bool middle=a!=m.area && sedit::hex_distance(area_centre(w,a),hex)<=1;   // a city, gate, port or village itself = choose it
    if(m.area && !middle && area_near(w,hex)) {
        begin_stroke();map_down=m.grow_stroke=true;last_hex=sedit::HexCount;m.stroke_cells=0;stroke_step(hex);return 1;
    }
    choose_area(a);session::say(L"「"+area_label(w,a)+L"」 영역을 골랐습니다.");return 4;
}
static void area_drop(bool over) {   // the middle cell let go: on a neighbour = join or part, inside the area = the middle moves there
    m.link_drag=false;const unsigned hex=hovered_hex();const sedit::World w=game_world();
    if(over || hex>=sedit::HexCount || !sedit::area_at(w,m.area))return;
    if(hex==area_centre(w,m.area)) {session::say(L"이 칸을 끌어 이웃 영역에 놓으면 두 지역의 인접선(4번 키 선)을 잇거나 끊습니다. 영역 안의 다른 칸에 놓으면 중심이 옮겨집니다.");return;}
    const unsigned a=sedit::cell_area(w,hex);const std::wstring name=L"「"+area_label(w,m.area)+L"」";
    if(a==m.area) {session::say(live_area_move(m.area,hex)?name+L"의 중심을 옮겼습니다.":name+L"의 중심을 이 칸으로 옮길 수 없습니다.");return;}
    bool near_by=false;for(const Beside &x:beside_areas(w,m.area))near_by=near_by || x.area==a;
    if(!near_by) {session::say(L"맞닿은 영역하고만 인접선을 이을 수 있습니다.");return;}
    bool joined=false;if(live_area_link(m.area,a,joined))session::say(name+L" — 「"+area_label(w,a)+(joined?L"」 두 지역을 잇는 인접선을 그었습니다.":L"」 두 지역을 잇는 인접선을 끊었습니다. 지도의 연결선이 없어집니다."));
}
static unsigned screen_map_press(unsigned hex) {   // 0 = the old path (a tool)
    const sedit::World w=game_world();uint8_t *h=sedit::hex_at(w,hex);if(!h)return 8;
    const int mode=ui_mode();m.grow_stroke=false;if(mode==ModeTable)return 3;
    if(mode==ModeGround) {
        if(key_down(VK_MENU)) {   // 스포이트
            if(m.ground_height)m.tool=ToolHeightPick;else {m.natural_mode=false;m.tool=ToolTerrainPick;}
            click_tool(hex);if(m.tool==ToolTerrainPick)m.tool=ToolNone;
            else if(m.tool==ToolTerrain)session::say(std::wstring(L"「")+sedit::terrain_info(m.terrain).name+L"」 지형을 가져왔습니다.");
            return 2;
        }
        if(m.tool==ToolNone) {session::say(L"왼쪽에서 지형을 먼저 고르세요.");return 3;}
        return 0;
    }
    if(m.tool!=ToolNone && m.tool!=ToolBaseDetail && m.tool!=ToolPersonBase)return 0;
    if(mode==ModeArea)return m.place_page || m.area_base_pick?3:area_press(w,hex);
    const unsigned b=mode==ModeOfficers?base_pick(hex):own_base_cell(hex);
    if(!b)return 3;
    if(mode!=ModeOfficers)set_tab(TabBase);
    m.chip_sel.clear();choose_base(b);return 4;
}
static void screen_row(unsigned lid,unsigned index) {   // a place chosen in a list is shown on the map
    const sedit::World w=game_world();if(lid>=ListCount || index>=row_values[lid].size())return;
    const unsigned v=static_cast<unsigned>(row_values[lid][index]);
    if(lid==LSiege) {choose_area(v);m.siege_page=m.siege_list=true;look_at(area_centre(w,v));return;}
    if(lid==LCheck) {check_choose(v,true);return;}
    if(lid==LAreas || lid==LAreaNear) {choose_area(v);look_at(area_centre(w,v));}
    else if(lid==LBaseDetail)look_at(area_centre(w,base_area_of(w,v)));
}
static void toggle_link(unsigned index) {   // 길 잇기 / 길 끊기 of a neighbour row
    const sedit::World w=game_world();if(index>=row_values[LAreaNear].size() || !m.area)return;
    const unsigned a=static_cast<unsigned>(row_values[LAreaNear][index]);bool joined=false;
    if(live_area_link(m.area,a,joined))session::say(L"「"+area_label(w,m.area)+L"」 — 「"+area_label(w,a)+(joined?L"」 두 지역을 잇는 인접선을 그었습니다.":L"」 두 지역을 잇는 인접선을 끊었습니다. 지도의 연결선이 없어집니다."));
}
static bool save_held(bool as_new) {   // 저장: the dead end gates first
    check_places(game_world());
    if(dead_list.empty() && ((home_list.empty() && name_list.empty()) || asked_key==ask_key()))return false;   // what was once saved as it is, is not asked again
    m.issues_on=m.issues_save=true;m.issues_new=as_new;
    session::say(home_list.empty() && name_list.empty()?L"지나갈 수 없는 관문이 있습니다. 고치거나 그대로 저장하세요.":L"확인할 것이 있습니다. 고치거나 그대로 저장하세요.");return true;
}
static bool screen_press(const Event &e) {   // true = done here
    if(table_press(e,now_ms()) || preset_press(e,now_ms()))return true;
    switch(e.id) {
    case HFace:m.drag_on=true;m.drag_shift=e.shift;m.drag_person=e.arg;m.drag_sel.clear();return true;   // a portrait: let go here = open, on the map = move
    case HChip:chip_press(e.arg,e.shift);return true;
    case HMore:if(e.arg<DataPages) {const int tab=data_pages[e.arg].tab,back=m.back_tab;set_tab(tab);if(tab==TabBase) {m.base_mode=2;m.back_tab=back;}}return true;
    case HIssue:
        if(sedit::area_at(game_world(),e.arg)) {
            set_tab(TabArea);choose_area(e.arg);m.issues_on=false;look_at(area_centre(game_world(),e.arg));
            session::say(L"주황 테두리를 끌어, 지나갈 수 있는 이웃 지역 2곳 이상에 닿게 하세요.");
        }
        return true;
    case HHome:if(m.check_page==1)home_pick(e.arg,target(e.about,AbArea));return true;
    case HSave:if(!save_held(e.arg==1)) {m.issues_on=false;save_scenario(e.arg==1);}return true;
    case HCycle:
        if((e.arg>>16)==LAreaNear) {toggle_link(e.arg&65535u);return true;}
        if((e.arg>>16)==LSiege) {if((e.arg&65535u)<row_values[LSiege].size())siege_turn(static_cast<unsigned>(row_values[LSiege][e.arg&65535u]));return true;}
        return false;
    case HRow:
        if((e.arg>>16)==LBaseOfficers && (e.arg&65535u)<row_values[LBaseOfficers].size()) {   // the officers of the open base can be dragged too
            m.drag_on=true;m.drag_shift=e.shift;m.drag_person=static_cast<unsigned>(row_values[LBaseOfficers][e.arg&65535u]);return true;
        }
        if((e.arg>>16)==LPutPick && (e.arg&65535u)<row_values[LPutPick].size()) {   // baseid-82
            m.drag_on=m.drag_put=true;m.drag_shift=false;m.drag_person=static_cast<unsigned>(row_values[LPutPick][e.arg&65535u]);return true;
        }
        if((e.arg>>16)==LAreas || (e.arg>>16)==LAreaNear) {if(ui_mode()==ModeArea && !m.place_page) {screen_row(e.arg>>16,e.arg&65535u);return true;}return false;}
        if((e.arg>>16)==LSiege || (e.arg>>16)==LCheck) {screen_row(e.arg>>16,e.arg&65535u);return true;}
        if((e.arg>>16)==LBaseDetail)screen_row(LBaseDetail,e.arg&65535u);
        return false;
    case HAct:break;
    default:return false;
    }
    const sedit::World w=game_world();
    switch(e.arg) {
    case ActMore:m.more_on=!m.more_on;return true;
    case ActTable:if(m.table)set_tab(TabBase);else enter_table();return true;
    case ActTableBase: {const unsigned b=target(e.about,AbBase);enter_table();m.t_base=b;m.pfilter=0;m.pforce=-1;m.t_trait=0;return true;}
    case ActTableTrait: {const unsigned t=target(e.about,AbTrait);enter_table();m.t_trait=t;m.t_base=0;m.pfilter=0;m.pforce=-1;m.t_view=1;return true;}
    case ActTableForce: {const int f=static_cast<int>(target(e.about,AbForce));enter_table();m.pforce=f;m.pfilter=0;m.t_base=m.t_trait=0;return true;}
    case ActFacesBack:m.face_top=m.face_top>6?m.face_top-6:0;return true;
    case ActFacesNext:m.face_top+=6;return true;
    case ActDataClose:m.base_mode=1;set_tab(m.back_tab);return true;
    case ActPeopleBases:m.people_all=false;m.owner_target=0;m.base_mode=1;close_person();return true;
    case ActPeopleAll:m.people_all=true;m.owner_target=0;m.base_mode=1;close_person();return true;
    case ActChips:m.chips_on=!m.chips_on;m.chip_sel.clear();return true;
    case ActOwnerPick:if(const unsigned b=target(e.about,AbBase)) {m.owner_target=b;m.base_mode=0;scroll[LForces]=0;}return true;
    case ActOwnerClose:m.owner_target=0;m.base_mode=1;return true;
    case ActAreaNone:choose_area(0);return true;
    case ActSiege:open_siege(e.about>>24==AbArea?e.about&0xFFFFFFu:0u);return true;   // with no area chosen: the page's own words
    case ActSiegeBase:open_siege(target(e.about,AbArea));return true;
    case ActSiegeClose:m.siege_page=false;return true;
    case ActSiegeText:m.siege_list=false;return true;
    case ActSiegeList:m.siege_list=true;return true;
    case ActSiegeOn:case ActSiegeOff:if(const unsigned a=target(e.about,AbArea))if(siege_out(w,a)!=(e.arg==ActSiegeOn))siege_turn(a);return true;
    case ActSiegeCityOn:case ActSiegeCityOff: {
        const bool out=e.arg==ActSiegeCityOn;const unsigned a=target(e.about,AbArea);const std::vector<unsigned> all=siege_city(w,a);
        if(siege_set(all,out))session::say(L"「"+base_name(w,area_home_base(w,a))+L"」의 지역 "+std::to_wstring(all.size())+(out?L"곳을 모두 예외로 두었습니다.":L"곳 모두에서 포위점령이 일어납니다."));
        return true;
    }
    case ActSiegeReset:siege_reset();return true;
    case ActAreaNeutral:if(const unsigned a=target(e.about,AbArea))area_neutral_turn(a);return true;
    case ActCityNeutral:if(const unsigned a=target(e.about,AbArea))city_neutral_turn(a);return true;   // 2026-12-21 무소속
    case ActAreaGrow:m.cut=false;m.tool=ToolNone;return true;
    case ActAreaCut:m.cut=true;m.tool=ToolNone;return true;
    case ActGroundTile:m.natural_mode=m.ground_height=m.ground_copy=false;m.tool=ToolNone;return true;
    case ActGroundNatural:m.natural_mode=true;m.ground_height=m.ground_copy=false;m.tool=ToolNatural;return true;
    case ActGroundHeight:m.natural_mode=m.ground_copy=false;m.ground_height=true;m.tool=ToolShape;return true;
    case ActGroundCopy:m.natural_mode=m.ground_height=false;m.ground_copy=true;m.tool=copy_source<sedit::HexCount?ToolCopyPaste:ToolCopyPick;return true;   // te1221 round 2   // te1221: the 높낮이 page opens on its brush (올리기 first)
    case ActIssues:m.issues_on=!m.issues_on;m.issues_save=false;return true;
    case ActIssuesClose:m.issues_on=false;return true;
    case ActIssuesSave:asked_key=ask_key();m.issues_on=false;save_scenario(m.issues_new);return true;
    case ActHomes:open_check(1);return true;
    case ActNames:open_check(2);return true;
    case ActCheckClose:choose_area(0);return true;
    case ActHomeKeep:if(const unsigned a=target(e.about,AbArea))if(const unsigned b=area_home_base(w,a))home_pick(b,a);return true;
    case ActHomesNear:homes_all(true);return true;
    case ActHomesKeep:homes_all(false);return true;
    case ActNamesNumber:names_all();return true;
    case ActMenuGrow: {
        const unsigned a=target(e.about,AbArea);if(!a)return true;
        m.menu_on=false;set_tab(TabArea);choose_area(a);
        session::say(L"「"+area_label(w,a)+L"」의 주황 테두리를 바깥으로 끌면 영역이 넓어집니다.");return true;
    }
    case ActMenuPaint:
        m.menu_on=false;
        if(uint8_t *h=sedit::hex_at(w,m.menu_hex)) {
            const unsigned t=sedit::field<uint8_t>(h,sedit::off::HexTerrain);
            if(sedit::paintable_terrain(t)) {set_tab(TabTerrain);m.natural_mode=false;m.terrain=t;m.tool=ToolTerrain;session::say(std::wstring(L"「")+sedit::terrain_info(t).name+L"」 지형으로 칠합니다.");}
            else session::say(L"이 칸의 지형으로는 칠할 수 없습니다.");
        }
        return true;
    default:return false;
    }
}
static bool escape_screen() {   // true = something closed
    if(m.more_on) {m.more_on=false;return true;}
    if(m.issues_on) {m.issues_on=false;return true;}
    if(!m.chip_sel.empty()) {m.chip_sel.clear();return true;}
    const int mode=ui_mode();if(mode==ModeTable)return table_escape();
    if(m.put_mode || m.picker || m.rel_slot>=0 || m.dest || m.revive || m.home_pick || m.put_pick || m.policy_pick || m.post_pick)return false;   // the old order first
    if(mode==ModeOfficers) {
        if(m.owner_target) {m.owner_target=0;m.base_mode=1;return true;}
        if(m.person>=0) {close_person();return true;}
        if(m.tool!=ToolNone && m.tool!=ToolBaseDetail && m.tool!=ToolPersonBase) {m.tool=ToolNone;return true;}
        if(m.people_all) {m.people_all=false;return true;}
        if(m.base_detail) {m.base_detail=0;m.tool=ToolNone;return true;}
        m.tool=ToolNone;return false;
    }
    if(mode==ModeArea) {
        if(m.area_base_pick) {m.area_base_pick=false;m.tool=ToolNone;return true;}
        if(m.tool!=ToolNone) {m.tool=ToolNone;m.tool_once=false;return true;}
        if(m.place_page) {m.place_page=false;return true;}
        if(m.siege_page) {m.siege_page=false;return true;}
        if(m.check_page) {choose_area(0);return true;}
        if(m.cut) {m.cut=false;return true;}
        if(m.area) {choose_area(0);return true;}
        return false;
    }
    if(mode==ModeGround) {if(m.tool!=ToolNone) {m.tool=ToolNone;return true;}return false;}
    if(m.tab==TabPreset && (m.p_report || m.p_other || !m.p_file.empty())) {if(m.p_report)m.p_report=false;else if(m.p_other)m.p_other=false;else m.p_file.clear();return true;}
    if(m.force_mode || m.treasure_give || m.treasure_trait || m.trait || m.tactic || m.treasure || m.geo || m.province_city || m.post_fx_trait || m.post_fx_post || m.face_slot)return false;
    m.base_mode=1;set_tab(m.back_tab);return true;
}
static void hide_screen() {   // the session ends, or the old panel is on
    for(unsigned i=0;i<SurfCount;++i)hide_surface(i);
    map_draw::clear();chip_states.clear();chips_shown=false;dead_list.clear();home_list.clear();name_list.clear();dead_key=asked_key=0;
}
static void screen_frame(const sedit::World &w,unsigned hex,ULONGLONG now) {
    if(m.chip_edit && m.text_field!=TfNum)m.chip_edit=0;
    if(!have_raster)return;
    faces_read::collect();table_dragging();
    check_places(w);
    screen_surfaces(w,hex,now);
    update_overlay(w,hex);
    update_chips(w,hex);
}
