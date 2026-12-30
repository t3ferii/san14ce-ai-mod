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
// edui1227 (scenario_editor_recent.inl): the find box and its answers, 최근 편집, the first screen
constexpr double TopW=424,TopH=66;
static void find_box(double x,double y,double w,double h);static void hits_surface(const sedit::World &w,int at,const std::wstring &comp);static void recent_surface(const sedit::World &w,int bw);static void home_surface(const sedit::World &w,int bw);
static bool town_kind(unsigned kind);
static Canvas surface_canvas[SurfCount];
static uint64_t surface_key[SurfCount];
static void bars_off(int surf) {for(Bar &b:bars)if(b.surf==surf)b.on=false;}   // edui1228: a bar goes with the picture it stands in
static void hide_surface(unsigned id) {
    if(!surfaces[id].rev)return;
    bars_off(static_cast<int>(id));
    AcquireSRWLockExclusive(&lock);surfaces[id].rev=0;surfaces[id].hots.clear();ReleaseSRWLockExclusive(&lock);
}
static uint64_t hover_on(LONG place) {return InterlockedCompareExchange(&over_surface,0,0)==place && !InterlockedCompareExchange(&over_menu,0,0)?static_cast<uint64_t>(InterlockedCompareExchange64(&hover_key,0,0)):0;}
template<class Draw> static void put_surface(unsigned id,double dw,double dh,int x,int y,Hasher key,Draw draw,uint32_t edge=tone::Gold) {   // edge 0: none
    const uint64_t hover=hover_on(static_cast<LONG>(id));
    key.add(hover).add(static_cast<uint64_t>(dw*16)).add(static_cast<uint64_t>(dh*16)).add(u64(static_cast<uint32_t>(x))).add(u64(static_cast<uint32_t>(y))).add(static_cast<uint64_t>(gfx::s*100000));
    if(surfaces[id].rev && surface_key[id]==key.h)return;
    const int drawn_was=surface_drawn;surface_drawn=static_cast<int>(id);bars_off(surface_drawn);
    on_canvas(surface_canvas[id],dw,dh,hover,[&]{draw();if(edge)gfx::frame(0,0,dw,dh,edge,2);},[&](const uint32_t *bits,int w,int h) {
        AcquireSRWLockExclusive(&lock);
        Surface &s=surfaces[id];const size_t n=static_cast<size_t>(w)*static_cast<size_t>(h);
        s.px.resize(n);for(size_t i=0;i<n;++i)s.px[i]=bits[i]|(255u<<24);
        s.x=x;s.y=y;s.w=w;s.h=h;s.hots.swap(fresh);
        s.rev=++surface_serial;if(!s.rev)s.rev=++surface_serial;
        ReleaseSRWLockExclusive(&lock);
        surface_key[id]=key.h;
    });
    surface_drawn=drawn_was;
}
// A picture that lies on the map at a place: drawn like a surface, its spots go with it.
struct Pic {uint64_t key=0;map_draw::Chip chip;};
static unsigned chip_serial,label_epoch;
static bool make_pic(Pic &p,double dw,double dh,uint64_t hover,uint64_t key,const std::function<void()> &draw) {   // true = drawn anew
    static std::map<std::pair<int,int>,Canvas> canvases;
    if(p.chip.rev && p.key==key)return false;
    on_canvas(canvases[{static_cast<int>(dw*4),static_cast<int>(dh*4)}],dw,dh,hover,draw,[&](const uint32_t *bits,int cw,int ch) {
        auto px=std::make_shared<std::vector<uint32_t>>(bits,bits+static_cast<size_t>(cw)*static_cast<size_t>(ch));for(uint32_t &q:*px)q|=255u<<24;
        p.chip.px=px;p.chip.hots=std::make_shared<const std::vector<HotRect>>(fresh);p.chip.w=cw;p.chip.h=ch;p.chip.rev=++chip_serial;if(!p.chip.rev)p.chip.rev=++chip_serial;p.key=key;
    });
    return true;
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
enum Mode:int {ModeOfficers=0,ModeArea,ModeGround,ModeData,ModeTable,ModeForm};
static int ui_mode() {
    if(m.table)return ModeTable;   // baseid-79 집중 편집
    if(new_ui && m.tab==TabFormation)return ModeForm;   // edui1228: 진형
    if(m.tab==TabArea)return ModeArea;
    if(m.tab==TabTerrain)return ModeGround;
    return m.tab==TabBase && m.base_mode!=2?ModeOfficers:ModeData;
}
// What this PC remembers of the screen (edui1227-22): <game>\AI_TacticsMod\data\scenario_editor\view.txt, beside the other things of this PC. It is no setting of the
// mod and never goes into a scenario or its bundle.
namespace view {
enum Nums:unsigned {NumsOff=0,NumsHave,NumsYield};
static unsigned nums[2]={NumsHave,NumsOff};static bool loaded;   // [0] 무장·성 and 세력, [1] the pages that need the ground seen: 영역, 지형, the other lists
static std::vector<std::string> other;   // lines of other parts (scenario_editor_recent.inl)
static unsigned group() {return ui_mode()==ModeOfficers || (ui_mode()==ModeData && (m.tab==TabForce || m.tab==TabPolicy))?0u:1u;}
static std::wstring path() {return data_folder(nullptr)+L"\\view.txt";}
static void load() {
    if(loaded)return;loaded=true;
    std::string text;if(!read_file(path(),text))return;
    std::istringstream in(text);std::string line;
    while(std::getline(in,line)) {
        while(!line.empty() && (line.back()=='\r' || line.back()==' '))line.pop_back();
        unsigned a=0,b=0;if(sscanf_s(line.c_str(),"numbers %u %u",&a,&b)==2) {if(a<=NumsYield)nums[0]=a;if(b<=NumsYield)nums[1]=b;}
        else if(!line.empty() && other.size()<400)other.push_back(line);
    }
}
static void save() {
    std::string text="numbers "+std::to_string(nums[0])+" "+std::to_string(nums[1])+"\r\n";for(const std::string &l:other)text+=l+"\r\n";
    if(!write_file(path(),text))editor_log("scenario_editor_view_unsaved",GetLastError(),0);
}
static unsigned now() {load();return nums[group()];}
static void choose(unsigned mode) {load();if(mode>NumsYield || nums[group()]==mode)return;nums[group()]=mode;save();}
}
struct DataPage {int tab;const wchar_t *name;const wchar_t *head=nullptr;};   // head: the bundle that begins here (map1225-2)
static const DataPage data_pages[]={{TabTrait,L"개성",L"무장에게 주는 것"},{TabTactic,L"전법"},{TabTreasure,L"명품"},{TabSearch,L"보물·명승지"},{TabPost,L"관직"},
    {TabPolicy,L"주의·정책",L"나라와 땅"},{TabGeo,L"지역이점"},{TabTrade,L"교역"},{TabFormation,L"진형"},{TabBase,L"규모별 상한"},
    {TabInfo,L"시나리오 정보",L"시나리오"},{TabPreset,L"프리셋"},{TabChanges,L"고친 곳"}};
constexpr unsigned DataPages=sizeof(data_pages)/sizeof(data_pages[0]);
static const wchar_t *data_name() {for(const DataPage &p:data_pages)if(p.tab==m.tab)return p.name;return L"자료";}
static unsigned base_area_of(const sedit::World &w,unsigned b) {   // the area a city or a gate stands on
    uint8_t *bd=b?sedit::building_at(w,b):nullptr;if(!bd || !sedit::base_at(w,b))return 0;
    const unsigned a=sedit::cell_area(w,sedit::field<uint16_t>(bd,sedit::off::BuildingCell));
    return sedit::area_at(w,a)?a:0u;
}
static unsigned area_centre(const sedit::World &w,unsigned a) {uint8_t *o=sedit::area_at(w,a);return o?sedit::field<uint16_t>(o,sedit::off::AreaCenter):sedit::HexCount;}
#ifdef SEDIT_HARNESS
static unsigned harness_looked;
#endif
static void look_at(unsigned hex) {   // the map moves there (453570, the call of the 군사 보고 and the 포위점령 helper)
#ifndef SEDIT_HARNESS
    if(hex<sedit::HexCount && image && GA(GA_453570))fn<unsigned long long(__fastcall *)(unsigned,int,int,double,double,int)>(GA_453570)(hex,1,500,-1.0,-1.0,1);
#else
    harness_looked=hex+1;
#endif
}
static void choose_area(unsigned a) {
    m.area=m.menu_area=m.base_area=a;m.cut=false;m.place_page=m.area_base_pick=m.siege_page=m.near_page=false;m.near_goal=m.near_way=m.near_sect=m.near_area=0;m.check_page=0;m.tool=ToolNone;scroll[LAreaNear]=0;
}
static void choose_base(unsigned b) {
    m.base_detail=b;m.place_sel=0;m.base_mode=1;m.put_pick=false;m.put_sel.clear();m.owner_target=0;m.people_all=false;m.tool=ToolNone;close_person();
    scroll[LBaseOfficers]=scroll[LBaseAreas]=0;m.base_area=0;
}
static void form_leave();   // scenario_editor_form_screen.inl
static void enter_tab(int tab) {   // set_tab of the new screen; what was chosen stays chosen across the three modes
    const sedit::World w=game_world();const int from=ui_mode();
    if(m.table) {m.table=m.t_filters=false;m.t_field=0;close_person();}
    if(tab==TabPerson) {tab=TabBase;m.people_all=true;}
    if(tab==TabBase) {if(from==ModeArea && m.area) {const unsigned b=area_place_base(w,m.area);m.base_detail=b;m.place_sel=b?0:m.area;}if(m.base_mode==2)m.base_mode=1;}
    if(tab==TabArea && from==ModeOfficers)if(const unsigned a=m.place_sel?m.place_sel:base_area_of(w,m.base_detail))choose_area(a);
    if(tab==TabBase || tab==TabArea || tab==TabTerrain)m.back_tab=tab;
    if(ui_mode()!=from || m.tab!=tab)session::message.clear();   // what the last mode said is over
    m.tab=m.prev_tab=tab;m.force_mode=0;m.force_open=false;m.force_pick=0;m.force_back=0;ground_release();m.ground=0;m.link_drag=false;
    m.area_base_pick=m.put_pick=m.treasure_give=m.policy_pick=false;m.put_sel.clear();m.owner_target=0;m.tool_once=false;m.match_open=false;m.trait_pick_field=m.tactic_pick_field=-1;m.copy_pick=m.card_pick=0;m.give=m.give_full=0;m.look_pick=m.face_pick=false;m.voice_pick=0;form_leave();
    m.tool=tab==TabTerrain && m.natural_mode?ToolNatural:ToolNone;
    if(tab==TabSearch && from!=ModeData) {m.search_all=true;m.hide_all=false;m.scenic=m.hide=m.sbook=0;}m.hide_to=m.held_at=m.found_area=m.put_here=m.item_pick=m.land=0;m.carry=Model::Carry{};   // map1225-6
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
static void grid_button(unsigned n,unsigned i,double y,const std::wstring &t,unsigned act,bool enabled=true,bool on=false,unsigned style=SPlain,unsigned id=HAct,double h=32) {
    button(grid_x(n,i),y,grid_w(n),h,t,id,act,enabled,on,style,n>1?gfx::FSmall:gfx::FBody);
}
static void person_card(const sedit::World &w);static void people_card(const sedit::World &w);static void make_page(const sedit::World &w);static unsigned order_traits(const std::vector<unsigned> &who);static void back_button_new(const sedit::World &w,double x,double y,double wide);static void trail_follow();   // scenario_editor_person_card.inl
#include "scenario_editor_faces.inl"
#include "scenario_editor_table.inl"
#include "scenario_editor_presets.inl"
#include "scenario_editor_people_pages.inl"
#include "scenario_editor_form_screen.inl"   // edui1228: 진형
static void body_search(const sedit::World &w);static std::wstring search_guide(const sedit::World &w);static bool search_escape();static unsigned search_press(const sedit::World &w,unsigned hex);static std::wstring found_short(const sedit::World &w,unsigned a);   // scenario_editor_scenery.inl
static void find_first() {find_go(0);++rev;}
// ---- the panel
static double ground_height_of();   // scenario_editor_ground_page.inl
constexpr double CardH=974,TownH=660;static void card_base(const sedit::World &w);static void card_town(const sedit::World &w);static bool card_shown(const sedit::World &w);static bool card_act(const sedit::World &w,unsigned code,unsigned about);   // scenario_editor_cards.inl
static double screen_height() {
    switch(ui_mode()) {
    case ModeTable:case ModeForm:return 960;
    case ModeOfficers:return making() || m.people_all || m.person>=0?CardH:m.base_mode==0 && m.owner_target?700:!card_shown(game_world())?740+BaseMore:m.place_sel?TownH:CardH;
    case ModeArea:return 744;
    case ModeGround:return ground_height_of();
    default:return m.tab==TabTrait && wall_open()?CardH:780;
    }
}
static void body_owner(const sedit::World &w) {
    using namespace gfx;
    const About about(AbBase,m.owner_target);
    text(24,106,340,30,m.table && m.t_count>1?L"고른 "+std::to_wstring(m.t_count)+L"곳의 새 주인":L"「"+base_name(w,m.owner_target)+L"」의 새 주인",FHead,tone::Title);
    button(376,106,80,30,L"닫기",HAct,ActOwnerClose);
    std::vector<Row> forces;const unsigned now=sedit::base_force(w,m.owner_target);
    {Row r;r.text=sedit::city_number(m.owner_target)?L"공백 (빈 성으로)":L"주인 없음 (빈 관문으로)";r.key=L"공백 빈성 주인 없음";r.value=0;r.selected=!now;forces.push_back(r);}
    for(unsigned f=1;f<=sedit::MaxForce;++f)if(sedit::force_alive(w,f)) {Row r=force_row(w,f);r.order=f;r.selected=now==f;forces.push_back(r);}
    search_box(LForces,24,144,432);
    filter_rows(LForces,forces);
    list_box(LForces,24,178,432,510,forces,L"맞는 세력이 없습니다.");
}
static void officers_page(const sedit::World &w);
static void body_officers(const sedit::World &w) {
    if(m.base_mode==0 && !m.owner_target)m.base_mode=1;
    back_button_new(w,grid_x(3,0),64,grid_w(3));grid_button(3,1,64,L"성·관문",ActPeopleBases,true,!m.people_all && m.person<0);grid_button(3,2,64,L"모든 무장",ActPeopleAll,true,m.people_all && m.person<0);
    officers_page(w);
}
static void officers_page(const sedit::World &w) {   // below the buttons: what is open (집중 편집 shows the card of a place with it)
    using namespace gfx;
    if(m.base_mode==0 && !m.owner_target)m.base_mode=1;
    if(m.base_mode==0) {body_owner(w);return;}
    if(m.copy_pick==CopyNewPerson) {make_page(w);return;}   // edui1227-1
    if(m.copy_pick==CopyGuests) {guest_page(w);return;}
    if(m.person>=0 && !sedit::person_num(w,static_cast<unsigned>(m.person)))close_person();
    if(m.person>=0)person_card(w);else if(m.people_all)people_card(w);
    else if(card_shown(w)) {refresh_area_counts(w);if(m.place_sel)card_town(w);else card_base(w);}   // edui1227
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
// ---- te1222-32 성·관문의 이웃 표 (+0x58): the list the game itself goes by when it looks for what to attack. Set by hand on its third page (siegepath1224-9).
static unsigned near_base(const sedit::World &w,unsigned area) {   // whose list: the city or gate that stands here, else the city the area belongs to
    if(!area || !sedit::area_at(w,area))return 0;
    const unsigned b=area_place_base(w,area);return sedit::land_base(b) || sedit::area_kind_now(w,area)==sedit::TerrainGate?b:area_home_base(w,area);
}
static unsigned near_count(const sedit::World &w,unsigned b) {unsigned n=0;for(uint8_t x:sedit::base_links_now(w,b).to)n+=x!=0;return n;}
static void open_near(unsigned a) {m.menu_on=m.near_edit=false;set_tab(TabArea);choose_area(a);m.near_page=true;scroll[LBaseLinks]=0;}
// te1222-37/41: the ways of the attack to every neighbour, a bundle a pair, as the neighbours stand in the game's list. ways empty = none:
// `none` then tells why (through a city, too far, or empty = not joined).
struct NearMarch {unsigned goal=0;std::vector<sedit::MarchWay> ways;sedit::MarchWay none;bool round=false;};   // round: `none` goes round the cities, only too far round
static std::vector<NearMarch> near_marches(const sedit::World &w,unsigned b) {
    std::vector<NearMarch> out;if(!b || !sedit::base_at(w,b))return out;
    const unsigned from=base_area_of(w,b);sedit::MarchTree over,open;
    for(const uint8_t x:sedit::base_links_now(w,b).to)if(x && (sedit::land_base(x) || sedit::base_at(w,x))) {
        NearMarch n;n.goal=x;
        if(const unsigned to=sedit::base_at(w,x)?base_area_of(w,x):0u) {
            n.ways=sedit::march_ways(w,from,to);
            if(n.ways.empty()) {
                if(open.steps.empty()) {open=sedit::march_tree(w,from);over=sedit::march_tree(w,from,true);}
                n.none=sedit::march_way(w,open,to);n.round=!n.none.areas.empty() && over.steps[to]<=sedit::MarchMost+1;if(n.none.areas.empty())n.none=sedit::march_way(w,over,to);
            }
        }
        out.push_back(std::move(n));
    }
    return out;
}
constexpr double NearShort=216;constexpr int NearRows=static_cast<int>((NearShort-4)/RowH);   // the list while a bundle is open
constexpr unsigned NearWay=1u<<16;   // a row's value: the goal + the way's number (1 the first) * NearWay
static bool march_far(const sedit::MarchWay &way) {return way.areas.size()>sedit::MarchMost+1;}
static std::wstring march_words(const sedit::World &w,const sedit::MarchWay &way) {   // 장안 → 남전 → 안양 → 한중
    std::wstring t;
    for(size_t i=0;i<way.areas.size();++i) {
        const unsigned a=way.areas[i],b=area_place_base(w,a),k=sedit::area_kind_now(w,a);const bool end=!i || i+1==way.areas.size();
        t+=(i?L" → ":L"")+(end && b && sedit::base_at(w,b)?base_name(w,b):area_label(w,a));
        if(!end)t+=k==sedit::TerrainGate?L"(관문)":k==sedit::TerrainPort?L"(항구)":k==sedit::TerrainCity?L"(성)":L"";
    }
    return t;
}
static std::wstring march_middle(const sedit::World &w,const sedit::MarchWay &way) {   // 아양 → 오지: a row of the list
    if(way.areas.size()<3)return L"바로 옆";
    std::wstring t;for(size_t i=1;i+1<way.areas.size();++i)t+=(i>1?L" → ":L"")+area_label(w,way.areas[i]);
    return t;
}
constexpr unsigned NearShut=0xFFFF;
static std::vector<uint16_t> take_way(const sedit::World &w,unsigned b,unsigned a) {return sedit::march_way(w,sedit::march_tree(w,base_area_of(w,b),true),a).areas;}
static void body_take(const sedit::World &w,unsigned b) {   // te1222-50: 거점 점령, a drop-down for the original's sorties and one for each city the mod's detachments go against
    using namespace gfx;
    para(24,110,432,84,L"컴퓨터가 거점을 차지하러 부대를 내보낼 수 있는 곳입니다. 세력과 상관없이 계산합니다. 실제로 나갈지는 그때의 주인, 병력, 군량, 가까운 적에 따라 다릅니다. 성과 관문은 빠집니다.",FSmall,tone::Muted);
    fill(24,200,432,1,tone::GoldDim);
    if(!b || !sedit::base_at(w,b)) {para(24,210,432,48,L"지도에서 성이나 관문을 누르세요.",FBody,tone::Text);list_box(LBaseLinks,24,300,432,372,{},L"고른 성이 없습니다.");return;}
    const std::wstring here=base_name(w,b);std::vector<Row> rows;size_t all=0;
    const auto part=[&](unsigned sect,const std::wstring &name,const std::vector<sedit::TakePlace> &places) {
        const bool open=m.near_sect==sect && !places.empty();Row head;head.text=(places.empty()?L"     ":open?L"▼  ":L"▶  ")+name;head.right=std::to_wstring(places.size())+L"곳";
        head.head=true;head.value=static_cast<int>(sect*NearWay);head.selected=open && !m.near_area;rows.push_back(head);
        if(open)for(const sedit::TakePlace &t:places) {
            Row r;r.text=L"          "+area_label(w,t.area)+L" ("+menu::kind_word(sedit::area_kind_now(w,t.area))+L")";if(!sect)r.right=t.steps==1?L"바로 옆":t.steps==2?L"두 지역":L"세 지역";
            r.value=static_cast<int>(sect*NearWay+t.area);r.selected=m.near_area==t.area;rows.push_back(r);
        }
    };
    const std::vector<sedit::TakePlace> own=sedit::sortie_places(w,b);all=own.size();part(0,L"원작 점령 출진",own);
    if(sedit::city_number(b))for(const uint8_t x:sedit::base_links_now(w,b).to)if(x && sedit::city_number(x) && sedit::base_at(w,x))part(x,L"모드: "+base_name(w,x)+L" 공격 때",sedit::detachment_places(w,b,x));
    text(24,208,300,32,L"「"+here+L"」",FHead,tone::Title);
    text(304,208,152,32,L"원작 "+std::to_wstring(all)+L"곳",FBody,tone::AccentHi,DT_RIGHT);
    para(24,244,432,48,!m.near_sect?std::wstring(L"원작은 성에서 세 지역 안의 거점으로 보냅니다. 지도에서 진할수록 가깝습니다. 더 가까운 아군 성이 있으면 그 성에서 나갑니다."):
        m.near_sect==NearShut?std::wstring(L"줄을 누르면 거점이 펼쳐지고, 다시 누르면 닫힙니다."):
        std::wstring(L"「공성 분견대」를 켰을 때, 그 성을 치러 가면서 바로 옆 거점에 1,000명 부대 하나를 보내 차례로 점령합니다."),FSmall,tone::Muted);
    list_box(LBaseLinks,24,300,432,372,rows);
    std::wstring t;if(m.near_area)for(const uint16_t a:take_way(w,b,m.near_area))t+=(t.empty()?L"":L" → ")+(a==base_area_of(w,b)?here:area_label(w,a));
    para(24,682,432,48,!t.empty()?t:std::wstring(L"거점 줄을 누르면 지도에서 그곳이 금색으로 밝아집니다. 다른 성은 지도에서 누르세요."),FSmall,t.empty()?tone::Muted:tone::AccentHi);
}
// siegepath1224-9 이웃 고치기: the list itself, and what the edits put in it or took out. A row turns its pair over, as a press on the map does.
static void turn_pair(const sedit::World &w,unsigned b,unsigned x) {
    bool joined=false;if(!live_base_link(b,x,joined))return;
    session::say(L"「"+base_name(w,b)+L"」과 「"+base_name(w,x)+(joined?L"」을 이웃으로 이었습니다.":L"」을 이웃에서 뺐습니다. 서로 바로 공격 목표로 삼지 않습니다."));
}
static void body_pairs(const sedit::World &w,unsigned b) {
    using namespace gfx;
    para(24,110,432,84,L"컴퓨터는 이웃인 성과 관문을 공격 목표로 고릅니다. 이웃은 전선을 판단할 때도 쓰이므로 병력과 무장의 배치도 달라질 수 있습니다. 관문도 성처럼 한 칸을 씁니다.",FSmall,tone::Muted);
    fill(24,200,432,1,tone::GoldDim);
    if(!b || !sedit::base_at(w,b)) {para(24,210,432,48,L"지도에서 성이나 관문을 누르세요.",FBody,tone::Text);list_box(LBaseLinks,24,300,432,372,{},L"고른 성이 없습니다.");return;}
    const sedit::BaseLinks now=sedit::base_links_now(w,b),was=fixdefs::base_links_before(w,b);const unsigned n=near_count(w,b);std::vector<Row> rows;
    const auto row=[&](unsigned x,bool in) {
        if(!sedit::base_at(w,x))return;
        Row r;r.text=base_name(w,x)+(sedit::city_number(x)?L" (성)":L" (관문)");r.right=in?was.has(x)?L"원래 이웃":L"새 이웃":L"뺀 이웃";r.value=static_cast<int>(x);r.dim=!in;
        if(in && sedit::march_ways(w,base_area_of(w,b),base_area_of(w,x)).empty())r.right+=L" · 길 없음";
        rows.push_back(r);
    };
    for(const uint8_t x:now.to)if(x)row(x,true);
    for(const uint8_t x:was.to)if(x && !now.has(x))row(x,false);
    text(24,208,300,32,L"「"+base_name(w,b)+L"」",FHead,tone::Title);
    text(304,208,152,32,L"이웃 "+std::to_wstring(n)+L" / "+std::to_wstring(sedit::BaseLinkMax),FBody,n>=sedit::BaseLinkMax?tone::Danger:tone::AccentHi,DT_RIGHT);
    para(24,244,432,48,L"지도에서 다른 성이나 관문을 누르면 이웃으로 잇고, 이미 이웃이면 뺍니다. 두 곳의 목록이 함께 바뀝니다.",FSmall,tone::AccentHi);
    list_box(LBaseLinks,24,300,432,372,rows,L"이웃이 없습니다. 컴퓨터가 이곳을 공격 목표로 찾지 못합니다.");
    para(24,682,432,48,L"줄을 누르면 그 이웃을 빼거나 되살립니다. 다른 성의 이웃을 고치려면 「진군로」로 돌아가 그 성을 누르세요.",FSmall,tone::Muted);
}
static void body_near(const sedit::World &w) {
    using namespace gfx;
    const About about(AbArea,m.area);const unsigned b=near_base(w,m.area);
    button(24,72,104,32,L"◀ 뒤로",HAct,ActBaseLinksClose,true,false,SPlain,FSmall);
    button(136,72,102,32,L"진군로",HAct,ActNearMarch,true,!m.near_take && !m.near_edit);button(245,72,102,32,L"거점 점령",HAct,ActNearTake,true,m.near_take);
    button(354,72,102,32,L"이웃 고치기",HAct,ActNearEdit,true,m.near_edit);
    if(m.near_edit) {body_pairs(w,b);return;}
    if(m.near_take) {body_take(w,b);return;}
    para(24,110,432,84,L"원작의 진군로에, 길 곁과 바로 다음 거점도 차지하게 하는 모드의 개선을 더했습니다. 세력과 상관없이 계산합니다. 길 자체는 직접 고칠 수 없습니다. 지형을 바꿔 지역을 잇거나 끊어서 조절하세요.",FSmall,tone::Muted);
    fill(24,200,432,1,tone::GoldDim);
    if(!b || !sedit::base_at(w,b)) {para(24,210,432,48,L"지도에서 성이나 관문을 누르세요.",FBody,tone::Text);list_box(LBaseLinks,24,300,432,328,{},L"고른 성이 없습니다.");return;}
    const sedit::BaseLinks now=sedit::base_links_now(w,b),was=fixdefs::base_links_before(w,b);const std::vector<NearMarch> all=near_marches(w,b);
    std::vector<Row> rows;unsigned cut=0;const NearMarch *chosen=nullptr;const std::wstring here=base_name(w,b);
    const auto place=[&](unsigned x) {return sedit::base_at(w,x)?base_name(w,x):std::wstring(L"없어진 성");};
    for(const NearMarch &n:all) {   // a bundle: its head, then its ways while it is the open one (te1222-47: a drop-down, one open at a time)
        const bool open=n.goal==m.near_goal;Row head;head.text=(n.ways.empty()?L"     ":open?L"▼  ":L"▶  ")+here+L" → "+place(n.goal);if(!was.has(n.goal))head.text+=L"  ·  새 이웃";
        head.right=!n.ways.empty()?L"진군로 "+std::to_wstring(n.ways.size())+L"개":n.none.areas.empty()?L"인접선으로 못 감":n.round?L"너무 돌아감":march_far(n.none)?L"너무 멂":L"성을 지나야 함";
        cut+=n.ways.empty();head.head=true;head.value=static_cast<int>(n.goal);head.selected=n.goal==m.near_goal && !m.near_way;if(n.goal==m.near_goal)chosen=&n;rows.push_back(head);
        if(open)for(size_t i=0;i<n.ways.size();++i) {
            Row r;r.text=L"          "+std::to_wstring(i+1)+L".  "+march_middle(w,n.ways[i]);r.right=n.ways[i].gates?L"관문":L"";
            r.value=static_cast<int>(n.goal+static_cast<unsigned>(i+1)*NearWay);r.selected=n.goal==m.near_goal && m.near_way==i+1;rows.push_back(r);
        }
    }
    for(uint8_t x:was.to)if(x && !now.has(x) && (sedit::land_base(x) || sedit::base_at(w,x))) {Row r;r.text=place(x)+(sedit::city_number(x)?L" (성)":L" (관문)");r.right=L"편집으로 빠짐";r.value=static_cast<int>(x);r.dim=true;rows.push_back(r);}
    const unsigned n=static_cast<unsigned>(all.size());
    text(24,208,300,32,L"「"+here+L"」",FHead,tone::Title);
    text(304,208,152,32,L"이웃 "+std::to_wstring(n)+L" / "+std::to_wstring(sedit::BaseLinkMax),FBody,n>=sedit::BaseLinkMax?tone::Danger:tone::AccentHi,DT_RIGHT);
    para(24,244,432,48,cut?L"진군로가 없는 이웃이 "+std::to_wstring(cut)+L"곳 있습니다. 지도에 빨간 선으로 보입니다. 그 줄을 누르면 까닭이 나옵니다.":n>=sedit::BaseLinkMax?std::wstring(L"열 칸이 모두 찼습니다. 더 가까운 성이 생겨도 새로 들어가지 못할 수 있습니다."):
        std::wstring(L"성 이름을 누르면 그 성으로 가는 길이 짧은 순서로 펼쳐집니다. 지도에서 북은 이 성, 깃발은 갈 수 있는 이웃입니다."),FSmall,cut || n>=sedit::BaseLinkMax?tone::Danger:tone::Muted);
    list_box(LBaseLinks,24,300,432,chosen?NearShort:372.0,rows,L"이웃이 없습니다. 컴퓨터가 이곳을 공격 목표로 찾지 못합니다.");
    if(!chosen) {para(24,682,432,48,L"펼친 성 이름을 다시 누르면 닫힙니다. 번호 줄은 그 길 하나만 밝힙니다. 다른 성은 지도에서 누르세요.",FSmall,tone::Muted);return;}
    const sedit::MarchWay *way=m.near_way && m.near_way<=chosen->ways.size()?&chosen->ways[m.near_way-1]:nullptr;const bool bad=chosen->ways.empty();
    text(24,524,270,32,way?L"진군로 "+std::to_wstring(m.near_way)+L" / "+std::to_wstring(chosen->ways.size()):bad?std::wstring(L"진군로 없음"):L"진군로 "+std::to_wstring(chosen->ways.size())+L"개",FHead,tone::Title);
    button(304,524,152,32,L"이 성의 진군로",HAct,ActNearGo,sedit::base_at(w,chosen->goal)!=nullptr,false,SPlain,FSmall);
    const sedit::MarchWay &none=chosen->none;
    para(24,562,432,88,way?march_words(w,*way):!bad?here+L" → "+place(chosen->goal):none.areas.empty()?here+L" → ? → "+place(chosen->goal):march_words(w,none),FBody,bad?tone::Danger:tone::AccentHi);
    para(24,654,432,80,bad?(none.areas.empty()?std::wstring(L"사이의 지역이 인접선으로 이어지지 않습니다. 4번 키 화면에서 길을 이으세요."):
        chosen->round?std::wstring(L"성을 피하는 길은 너무 돌아가서 게임이 쓰지 않습니다. 더 가까운 지역끼리 이으면 길이 생깁니다."):
        march_far(none)?L"지역을 "+std::to_wstring(none.areas.size()-1)+L"번 옮겨야 합니다. "+std::to_wstring(sedit::MarchMost)+L"번이 넘으면 게임이 진군로를 만들지 않습니다.":
        L"「"+place(none.city)+L"」의 지역을 지나는 길뿐입니다. 진군로는 성을 지나가지 못합니다. 성을 돌아가는 지역을 이으면 길이 생깁니다."):
        !way?std::wstring(L"가장 짧은 길과 한 지역 더 도는 길입니다. 게임이 이 가운데서 고릅니다. 사이에 있는 적의 지역이나 성에 따라 못 쓰는 길이 생깁니다."):
        way->gates?std::wstring(L"관문이 있는 지역을 지납니다. 관문을 가진 세력만 지나갑니다."):
        std::wstring(L"부대는 이 지역들을 차례로 차지하며 갑니다."),FSmall,bad?tone::Danger:tone::Muted);
}
static void near_lines(const sedit::World &w,map_draw::Scene &s,map_draw::Heights &heights) {
    constexpr uint32_t Orange=rgb24(0xFF,0x8C,0x1E),Red=rgb24(0xE8,0x3A,0x2A),Pale=rgb24(0xFF,0xE2,0xB4),Gold=rgb24(0xFF,0xD2,0x3C);
    const auto close=[&](map_draw::Line &l) {for(size_t i=l.p.size()-1;i>1;--i)l.p.push_back(l.p[i-1]);s.lines.push_back(std::move(l));};   // there and back: the drawn lines are closed
    const auto line=[&](const std::vector<uint16_t> &areas,uint32_t colour,float half,float alpha) {   // centre to centre
        map_draw::Line l;l.colour=colour;l.half=half;l.alpha=alpha;
        for(size_t k=0;k+1<areas.size();++k) {
            const unsigned from=area_centre(w,areas[k]),to=area_centre(w,areas[k+1]);if(from>=sedit::HexCount || to>=sedit::HexCount || from==to)continue;
            float p[3],q[3];if(!map_draw::cell_world(from,p) || !map_draw::cell_world(to,q))return;
            const std::vector<unsigned> under=sedit::hex_line(from,to);
            constexpr int Steps=16;for(int i=l.p.empty()?0:1;i<=Steps;++i) {const float t=static_cast<float>(i)/Steps;const size_t c=std::min(under.size()-1,static_cast<size_t>(t*static_cast<float>(under.size()-1)+0.5f));
                l.p.push_back(map_draw::P3{p[0]+(q[0]-p[0])*t,heights.at(static_cast<int>(under[c])),p[2]+(q[2]-p[2])*t});}
        }
        if(l.p.size()>1)close(l);
    };
    const auto pin=[&](unsigned area,unsigned kind) {   // te1222-46: a picture on the castle (it was the number of the bundle)
        const unsigned at=area_centre(w,area);float o[3];if(at<sedit::HexCount && map_draw::cell_world(at,o))s.marks.push_back({map_draw::P3{o[0],heights.at(static_cast<int>(at)),o[2]},kind});
    };
    const unsigned chosen=near_base(w,m.area);const auto area=[&](unsigned x) {return static_cast<uint16_t>(base_area_of(w,x));};
    const auto cells=[&](unsigned a,uint32_t colour,float alpha) {for(unsigned h=0;h<sedit::HexCount;++h)if(sedit::cell_area(w,h)==a)map_draw::fill(s,heights,static_cast<int>(h),colour,alpha);};
    std::vector<std::pair<uint16_t,uint16_t>> legs;   // each piece of road once, however many ways use it
    const auto leg_of=[&](const std::vector<uint16_t> &way) {for(size_t k=0;k+1<way.size();++k) {const std::pair<uint16_t,uint16_t> leg=std::minmax({way[k],way[k+1]});if(std::find(legs.begin(),legs.end(),leg)==legs.end())legs.push_back(leg);}};
    if(m.near_take) {   // te1222-50: the places of the open list lit, the nearer the stronger
        if(!chosen || !sedit::base_at(w,chosen))return;
        const bool own=!m.near_sect;std::vector<sedit::TakePlace> places;if(own)places=sedit::sortie_places(w,chosen);else if(m.near_sect!=NearShut)places=sedit::detachment_places(w,chosen,m.near_sect);
        const sedit::MarchTree tree=sedit::march_tree(w,area(chosen),true);
        for(const sedit::TakePlace &t:places) {const bool on=t.area==m.near_area;cells(t.area,on?Gold:Orange,on?0.5f:!own || t.steps==1?0.42f:t.steps==2?0.27f:0.15f);if(own)leg_of(sedit::march_way(w,tree,t.area).areas);}
        for(const auto &l:legs)line({l.first,l.second},0,3.4f,0.35f);
        for(const auto &l:legs)line({l.first,l.second},Orange,1.8f,0.8f);
        if(m.near_area) {const std::vector<uint16_t> way=sedit::march_way(w,tree,m.near_area).areas;line(way,0,8.0f,0.45f);line(way,Gold,5.0f,1.0f);pin(m.near_area,editor_pins::Chosen);}
        if(!own && m.near_sect!=NearShut && sedit::base_at(w,m.near_sect))pin(area(m.near_sect),editor_pins::Goal);
        pin(area(chosen),editor_pins::Start);return;
    }
    const std::vector<NearMarch> all=near_marches(w,chosen);
    for(unsigned x=1;x<=sedit::LastCity;x=sedit::next_base(x))if(x!=chosen && sedit::base_at(w,x))for(uint8_t y:sedit::base_links_now(w,x).to)if(y && y!=chosen && sedit::base_at(w,y)) {
        if(y<x && sedit::base_links_now(w,y).has(x))continue;   // a pair once
        line({area(x),area(y)},Pale,1.0f,0.3f);
    }
    std::vector<uint16_t> beside;
    const NearMarch *on=nullptr;
    for(const NearMarch &n:all) {
        if(n.goal==m.near_goal)on=&n;
        if(!sedit::base_at(w,n.goal) || (m.near_goal && n.goal!=m.near_goal))continue;   // a chosen bundle stands alone
        if(n.ways.empty()) {const std::vector<uint16_t> r=n.none.areas.empty()?std::vector<uint16_t>{area(chosen),area(n.goal)}:n.none.areas;line(r,0,5.5f,0.45f);line(r,Red,3.0f,1.0f);pin(area(n.goal),editor_pins::Blocked);continue;}
        for(const sedit::MarchWay &r:n.ways)leg_of(r.areas);
        for(const sedit::MarchWay &r:n.ways)for(size_t k=0;k+1<r.areas.size();++k) {
            if(n.goal==m.near_goal && k && std::find(beside.begin(),beside.end(),r.areas[k])==beside.end())beside.push_back(r.areas[k]);
        }
        if(!m.near_way)pin(area(n.goal),editor_pins::Goal);
    }
    const sedit::MarchWay *way=on && m.near_way && m.near_way<=on->ways.size()?&on->ways[m.near_way-1]:nullptr;
    for(const uint16_t a:beside) {const bool lit=way && std::find(way->areas.begin(),way->areas.end(),a)!=way->areas.end();cells(a,lit?Gold:Pale,lit?0.26f:0.12f);}
    const float alpha=way?0.6f:1.0f;
    for(const auto &l:legs)line({l.first,l.second},0,5.0f,0.45f*alpha);
    for(const auto &l:legs)line({l.first,l.second},Orange,3.0f,alpha);
    if(way) {line(way->areas,0,8.0f,0.45f);line(way->areas,Gold,5.0f,1.0f);pin(area(on->goal),editor_pins::Chosen);}
    if(chosen && sedit::base_at(w,chosen))pin(area(chosen),editor_pins::Start);
}
// te1222-51 (user 「이 버튼이 지금 눈에 잘 띄지 않는데」): the way to 진군로 / 거점 점령, light and large with the banner of the map on it.
static void march_button(double y,const std::wstring &right,unsigned act,bool enabled) {
    using namespace gfx;
    button(24,y,432,48,L"",HAct,act,enabled,false,SPrimary);
    const int x0=XP(32),y0=Y(y+3),n=X(42),From=editor_pins::Side;
    if(n>0)for(int j=0;j<n;++j)for(int i=0;i<n;++i) {
        const int px=x0+i,py=y0+j;if(px<0 || py<0 || px>=width || py>=height)continue;
        unsigned sum[4]={},k=0;for(int v=j*From/n;v<std::max(j*From/n+1,(j+1)*From/n);++v)for(int u=i*From/n;u<std::max(i*From/n+1,(i+1)*From/n);++u) {const unsigned p=editor_pins::px[editor_pins::Goal][v*From+u];for(int c=0;c<4;++c)sum[c]+=(p>>(c*8))&255u;++k;}
        if(!sum[3])continue;
        uint32_t &to=bits[static_cast<size_t>(py)*static_cast<size_t>(width)+static_cast<size_t>(px)],out=0;const unsigned a=sum[3]/k*(enabled?255u:90u)/255u;
        for(int c=0;c<3;++c)out|=std::min(255u,sum[c]/k*(enabled?255u:90u)/255u+((to>>(c*8))&255u)*(255u-a)/255u)<<(c*8);
        to=(to&(255u<<24))|out;
    }
    text(82,y,right.empty()?366:270,48,L"진군로 · 거점 점령 보기",FHead,enabled?tone::Ink:tone::Off);
    if(!right.empty())text(356,y,92,48,right,FSmall,enabled?tone::Ink:tone::Off,DT_RIGHT);
}
static void body_area_mode(const sedit::World &w) {
    using namespace gfx;
    refresh_area_counts(w);
    if(m.area && !sedit::area_at(w,m.area))m.area=0;   // a new area that was undone
    if(m.siege_page) {body_siege(w);return;}
    if(m.near_page) {body_near(w);return;}
    if(m.check_page) {if(m.check_page==1)body_homes(w);else body_names(w);return;}
    if(m.place_page || (m.area_base_pick && m.area)) {oy=-160;bottom=BodyBottom;m.area_mode=0;body_area_units(w);return;}
    if(!m.area) {
        para(24,72,432,44,L"지도에서 성·관문·항구·마을을 누르세요. 그 영역이 주황색 테두리로 보이고, 끌어서 넓힐 수 있습니다.",FSmall,tone::Muted);
        march_button(120,L"",ActNearPage,true);
        button(24,178,264,36,L"새 성·관문·항구·마을 세우기",HAct,ActPlacePage,true,false,SPrimary);
        button(296,178,160,36,L"포위점령 설정",HAct,ActSiege);
        search_box(LAreas,24,224,432);
        std::vector<Row> rows;
        for(unsigned a=1;a<=sedit::MaxArea;++a) {
            if(!sedit::area_at(w,a))continue;
            const unsigned n=area_cell_count(a),home=area_home_base(w,a),kind=sedit::area_kind_now(w,a);if(!n && sedit::area_name(w,a).empty())continue;
            Row r;r.text=area_label(w,a);r.number=a;r.value=static_cast<int>(a);r.order=a;r.dim=!n;
            r.right=std::wstring(menu::kind_word(kind))+(home?L"  ·  "+base_name(w,home):std::wstring());r.key=r.text+L" "+(home?base_name(w,home):std::wstring());
            rows.push_back(r);
        }
        sort_or_filter(LAreas,rows);
        list_box(LAreas,24,258,432,474,rows,L"맞는 영역이 없습니다.");
        return;
    }
    const unsigned a=m.area,kind=sedit::area_kind_now(w,a),home=area_home_base(w,a),b=area_place_base(w,a);const About about(AbArea,a);
    const bool gate=kind==sedit::TerrainGate;const unsigned leads=gate?static_cast<unsigned>(sedit::gate_leads_to(w,a).size()):0u;
    text_box(24,72,300,36,TfPlace,0,place_shown_name(w,a),L"이름 ("+std::to_wstring(place_name_limit(a))+L"자)");
    button(332,72,124,36,L"다른 영역",HAct,ActAreaNone);
    std::wstring line=std::wstring(menu::kind_word(kind));
    if(home && home!=b)line+=L"  ·  소속 "+base_name(w,home);
    const bool neutral=area_neutral_now(a) && sedit::area_can_be_neutral(w,a);   // 2026-12-21 무소속
    if(neutral || (gate && b && !sedit::base_force(w,b)))line+=L"  ·  무소속(주인 없음)";
    else if(home)line+=L"  ·  "+force_name(w,sedit::base_force(w,home));
    text(24,112,432,24,line+L"  ·  "+std::to_wstring(area_cell_count(a))+L"칸",FSmall,tone::AccentHi);
    {const unsigned nb=near_base(w,a);const Why why(L"소속 성이 없는 영역입니다.");march_button(142,nb?L"이웃 "+std::to_wstring(near_count(w,nb))+L" / "+std::to_wstring(sedit::BaseLinkMax):std::wstring(),ActBaseLinks,nb!=0);}   // te1222-32
    button(24,198,212,40,L"넓히기",HAct,ActAreaGrow,true,!m.cut);
    button(244,198,212,40,L"떼어내기",HAct,ActAreaCut,true,m.cut);
    radius_row(242);
    para(24,280,432,44,m.cut?L"주황 테두리 안을 누른 채 끌면 그 칸을 이웃 영역에 돌려줍니다. 거점이 선 칸은 남습니다.":L"주황 테두리 안이나 바로 바깥을 누른 채 끌면 영역이 넓어집니다. 이웃 영역은 그만큼 줄어듭니다.",FSmall,tone::Muted);
    const std::vector<Beside> beside=beside_areas(w,a);
    unsigned joined=0;for(const Beside &x:beside)joined+=x.joined;
    button(24,326,132,28,L"맞닿은 지역 "+std::to_wstring(beside.size()),HMode,52,true,m.area_tab==0,SPlain,FSmall);
    button(160,326,80,28,L"산출",HMode,53,true,m.area_tab==1,SPlain,FSmall);   // map1224-5: a town and a port bring in gold, food and troops of their own
    if(gate)text(244,326,212,28,leads<sedit::GateNeedAreas?L"지나갈 곳 "+std::to_wstring(leads)+L"곳 (2곳 필요)":L"지나갈 곳 "+std::to_wstring(leads)+L"곳",FSmall,leads<sedit::GateNeedAreas?tone::Danger:tone::AccentHi,DT_RIGHT);
    else text(244,326,212,28,L"인접선 "+std::to_wstring(joined)+L"개 (4번 키 선)",FSmall,tone::Muted,DT_RIGHT);
    std::vector<Row> rows;
    for(const Beside &x:beside) {
        Row r;r.text=area_label(w,x.area)+L" ("+menu::kind_word(sedit::area_kind_now(w,x.area))+L")";r.value=static_cast<int>(x.area);r.dim=!x.joined;
        r.right=x.joined?L"인접선 끊기":L"인접선 잇기";   // baseid-129: the game's own word for the line of key 4 (「길 끊기」 was not understood)
        r.cycle=true;rows.push_back(r);
    }
    if(m.area_tab==0)list_box(LAreaNear,24,356,432,124,rows,L"맞닿은 지역이 없습니다.");
    else {
        num_stepper(24,362,L"금 산출",sedit::read_area_field(w,a,sedit::AreaFieldCommerce),0,sedit::AreaBaseMax,0x423,true,64);
        num_stepper(244,362,L"군량 산출",sedit::read_area_field(w,a,sedit::AreaFieldFarm),0,sedit::AreaBaseMax,0x424,true,64);
        num_stepper(24,398,L"병사 산출",sedit::read_area_field(w,a,sedit::AreaFieldBarracks),0,sedit::AreaBaseMax,0x425,true,64);
        num_stepper(244,398,L"시설 칸",sedit::read_area_field(w,a,sedit::AreaFieldBuildCap),0,sedit::BuildCapMax,0x422,true,64);
        text(24,434,432,42,L"이 지역 하나의 값입니다. 성의 수입은 딸린 지역을 모두 더한 것입니다.",FTiny,tone::Muted);
    }
    num_stepper(24,486,L"인구",sedit::read_area_field(w,a,sedit::AreaFieldPopulation),0,sedit::PopulationMax,0x420,true,36);
    num_stepper(244,486,L"치안",sedit::read_area_field(w,a,sedit::AreaFieldSecurity),0,sedit::SecurityMax,0x421,true,36);
    {const Why why(L"거점이 없는 영역입니다.");button(24,524,212,34,L"중심 옮기기",HAct,ActMenuMove,kind!=0,m.tool==ToolAreaMove);}
    {const Why why(L"성은 다른 성에 딸리지 않습니다.");button(244,524,212,34,L"소속 성 바꾸기",HAct,ActMenuHome,kind!=sedit::TerrainCity);}
    {const Why why(L"거점이 없는 영역이거나, 이미 이 종류입니다.");button(24,562,102,34,L"마을로",HAct,ActKindTown,kind && kind!=sedit::TerrainTown,false,SPlain,FSmall);}
    {const Why why(L"거점이 없는 영역이거나, 이미 이 종류입니다.");button(134,562,102,34,L"관문으로",HAct,ActKindGate,kind && !gate,false,SPlain,FSmall);}
    {const Why why(L"거점이 없는 영역이거나, 이미 이 종류입니다.");button(244,562,102,34,L"항구로",HAct,ActKindPort,kind && kind!=sedit::TerrainPort,false,SPlain,FSmall);}
    {const Why why(L"거점이 없는 영역이거나, 이미 이 종류입니다.");button(354,562,102,34,L"성으로",HAct,ActKindCity,kind && kind!=sedit::TerrainCity,false,SPlain,FSmall);}
    if(gate) {
        button(24,600,102,30,L"왼쪽 60°",HAct,ActGateLeft,true,false,SPlain,FSmall);
        button(134,600,102,30,L"오른쪽 60°",HAct,ActGateRight,true,false,SPlain,FSmall);
        num_stepper(244,601,L"각도",sedit::gate_angle(w,a),0,359,0x305,true,36);
    } else if(sedit::land_base(b)) {
        button(24,600,212,34,L"주인 세력 바꾸기",HAct,ActMenuOwner);
        if(kind==sedit::TerrainCity) {   // 2026-12-21 무소속: this city's towns and ports at once
            const std::vector<unsigned> places=city_places(w,a);const bool all=city_places_neutral(places);
            const Why why(L"이 성에 딸린 마을·항구가 없습니다.");
            button(244,600,212,34,all?L"마을·항구 모두 되돌리기":L"마을·항구 모두 무소속",HAct,ActCityNeutral,!places.empty(),all,SPlain,FSmall);
        }
    }
    else if(sedit::area_can_be_neutral(w,a)) {   // 2026-12-21 무소속: a town, a port or plain land
        button(24,600,212,34,neutral?L"성 소속으로 되돌리기":L"무소속으로 두기",HAct,ActAreaNeutral,true,neutral);
        text(244,606,212,24,neutral?L"새 게임에서 주인 없이 시작":L"지금: 성을 따라 세력 땅",FSmall,tone::Muted,DT_RIGHT);
    }
    button(24,638,gate?212:432,36,siege_out(w,a)?L"포위점령 (지금: 예외)":L"포위점령 (지금: 일어남)",HAct,ActSiege);   // baseid-98
    if(gate && sedit::land_base(b)) {const unsigned f=sedit::base_force(w,b);button(244,638,212,36,f?L"주인: "+force_name(w,f)+L" ▼":std::wstring(L"주인 없음 ▼"),HAct,ActMenuOwner);}   // te1222
    else if(gate) {const bool free=sedit::gate_free(edit::current.ops,b);button(244,638,212,36,free?L"성 소속으로 되돌리기":L"주인 없이 두기",HAct,ActGateFree,b!=0,free);}
    button(24,678,212,36,L"새 거점 세우기",HAct,ActPlacePage);
    const bool tribe=sedit::tribe_city(b) && sedit::tribe_force_number(sedit::base_force(w,b)),sure=(tribe || falls_with(w,b)) && compose_now<m.tribe_armed && m.tribe_armed_for==a;
    {const Why why(L"거점이 없는 땅입니다.");button(244,678,212,36,sure?L"정말 지우기":L"이 거점 지우기",HAct,ActMenuRemove,kind!=0,false,SDanger);}   // edui1228-30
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
    const uint32_t ink=!enabled?tone::Off:selected?tone::OnInk:tone::Ink,ink_text=ink;
    if(stacked) {draw_icon(icon,x+(w-32)/2,y+5,32,ink);text(x,y+h-25,w,22,word,FSmall,ink_text,DT_CENTER);}
    else {draw_icon(icon,x+8,y+(h-26)/2,26,ink);text(x+38,y,w-42,h,word,FSmall,ink_text);}
}
// te1221 round 2 (user 「진행해」): 판정만 바꾸기 / 그림만 바꾸기, for the terrain brush and 붙이기 alike (one on at a time, both off = both change)
static void look_row(double y) {
    icon_button(24,y,212,40,editor_icons::RulesOnly,L"판정만 바꾸기",HAct,ActLookRules,true,m.look==1,false);
    icon_button(244,y,212,40,editor_icons::PaintOnly,L"그림만 바꾸기",HAct,ActLookPicture,true,m.look==2,false);
}
#include "scenario_editor_ground_page.inl"
static void compose_screen(ULONGLONG now) {
    using namespace gfx;
    const sedit::World w=game_world();
    compose_now=now;oy=ox=0;trail_follow();
    bars_off(-1);
    pad_at.on=false;
    const int mode=ui_mode();const double h=screen_height();
    background();
    static const wchar_t *const names[3]={L"무장",L"영역",L"지형"};
    text(24,12,220,44,mode==ModeForm?L"진형":m.tab==TabForce && mode==ModeData?L"세력":mode==ModeData?data_name():mode==ModeTable?L"집중 편집":names[mode],FTitle,tone::Title);
    const bool closes=mode==ModeData && m.tab!=TabForce && m.tab!=TabSearch;   // te1222: 세력 has its own button above
    button(closes?248:332,18,124,32,panel_right?L"◀ 왼쪽":L"오른쪽 ▶",HAct,ActSide);
    if(closes)button(380,18,76,32,L"닫기",HAct,ActDataClose);
    fill(24,58,432,1,tone::GoldDim);
    bottom=h-8;
    if(session::blocked)para(24,80,432,120,L"이 시나리오는 편집할 수 없습니다. 끝내기를 누르세요.",FBody,tone::Text);
    else if((mode==ModeOfficers || mode==ModeTable) && body_make(w)) {}   // map1225-4
    else switch(mode) {
    case ModeOfficers:body_officers(w);break;
    case ModeArea:refresh_counts(w);body_area_mode(w);break;
    case ModeGround:body_ground();break;
    case ModeTable:body_table(w);break;
    case ModeForm:form_panel(w);break;
    default:
        if(m.tab==TabPreset) {body_preset(w,now);break;}
        if(m.tab==TabChanges) {body_changes(w);break;}
        oy=-116;bottom=BodyBottom;
        switch(m.tab) {
        case TabForce:body_force(w);break;
        case TabPolicy:body_policy(w);break;
        case TabTrait:body_traits(w);break;
        case TabTactic:body_tactics(w);break;
        case TabTreasure:body_treasure(w);break;
        case TabFormation:body_formation(w);break;
        case TabGeo:body_geo(w);break;
        case TabSearch:body_search(w);break;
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
    if(ui_mode()==ModeGround) {const float ht=ground_edit::height_of(hex);if(std::isfinite(ht))s+=L"  높이 "+height_text(static_cast<int>(std::lround(ht)));}   // te1222: over the water
    if(area)s+=L"   ·   "+area_label(w,area);
    if(ui_mode()==ModeData && m.tab==TabSearch) {if(area) {const std::wstring all=found_short(w,area);if(!all.empty())s+=L"   ·   "+all;}}   // map1224-85
    else if(const unsigned k=sedit::scenic_on(w,hex))s+=L"   ·   명승지 「"+sedit::scenic_name(w,k)+L"」";
    if(b)s+=L"   ·   "+base_name(w,b)+L" ("+force_name(w,sedit::base_force(w,b))+L")";
    return s+L"   ·   칸 "+std::to_wstring(hex%sedit::MapSide)+L","+std::to_wstring(hex/sedit::MapSide);
}
static std::wstring guide_text(const sedit::World &w) {   // what a click on the map does now
    if(session::blocked)return L"편집할 수 없는 시나리오입니다. 「끝내기」를 누르세요.";
    if(m.home)return L"고칠 것을 고르세요. 지도의 성이나 관문을 바로 눌러도 됩니다.";   // edui1227
    if(ui_mode()==ModeForm)return form_guide(w);   // edui1228
    if(ui_mode()==ModeGround) {const std::wstring s=ground_guide();if(!s.empty())return s;}   // te1222
    if(m.make.kind)return !m.make.id?L"비슷한 것을 고르거나 「빈 칸에서 시작」을 누르세요.":L"옆 패널에서 이름과 효과를 정하고 「완료」를 누르세요.";   // map1225-4
    if((m.drag_on && !m.drag_shift) || m.grab.kind) {const std::wstring s=drag_words(w);if(!s.empty())return s+L"   ·   Esc를 누르면 그만둡니다";if(m.drag_on)return L"지도의 성·관문에 놓으면 그 거점에 들어갑니다.";}
    if(m.put_pick && ui_mode()==ModeOfficers)return L"무장을 끌어 지도의 성·관문에 하나씩 놓으세요. 목록은 닫히지 않습니다.";
    if(m.chip_edit)return L"숫자를 쓰고 Enter를 누르세요. Esc를 누르면 그만둡니다.";
    if(ui_mode()==ModeTable && m.land)return L"옆 패널에서 땅을 고르세요. 이름의 첫소리로도 찾을 수 있습니다.";
    if(places_on())return m.text_field==TfPlace?std::wstring(L"이름을 쓰고 Enter를 누르세요. Tab은 다음 줄의 이름, Esc는 그만두기입니다."):m.t_cell?m.t_count>1?L"숫자를 쓰고 Enter를 누르면 고른 "+std::to_wstring(m.t_count)+L"곳이 모두 바뀝니다. +100, −100처럼 쓰면 더하고 뺍니다.":std::wstring(L"숫자를 쓰고 Enter를 누르면 아래 줄로 갑니다. Tab은 옆 칸, Esc는 그만두기입니다."):m.t_count>1?L"숫자 하나를 고치면 고른 "+std::to_wstring(m.t_count)+L"곳이 모두 바뀝니다.":std::wstring(L"이름이나 숫자를 누르면 그 자리에서 씁니다. 그림을 누르면 옆에 카드가 열립니다.");
    if(ui_mode()==ModeTable && m.t_kind)return m.t_kind==TkTactics?L"전법을 고르고 옆 패널에서 고치세요. 그림을 누르면 컷인을 바꿉니다.":m.t_kind==TkScenic?L"명승지를 고르고 옆 패널에서 고치세요. 「지도에서 고르기」를 누르면 지도로 갑니다.":m.t_kind==TkBooks?L"숨긴 땅을 누르면 다른 땅을 고를 수 있습니다. 「지도에서」를 누르면 지도로 갑니다.":m.t_kind==TkTraits?L"개성을 고르고 옆 패널에서 고치세요. 제목을 누르면 그 순서로 정렬합니다.":L"명품을 고르세요. 능력값·가치·개성·주인은 표에서 바로 눌러 고칩니다.";
    if(ui_mode()==ModeTable) {
        if(m.t_cell)return m.t_count>1?L"숫자를 쓰고 Enter를 누르면 고른 "+std::to_wstring(m.t_count)+L"명이 모두 바뀝니다. +5, −5처럼 쓰면 더하고 뺍니다.":std::wstring(L"숫자를 쓰고 Enter를 누르면 아래 칸으로 갑니다. Tab은 옆 칸, Esc는 그만두기입니다.");
        if(!m.t_count)return L"표에서 무장을 고르세요. 제목을 누르면 그 순서로 정렬합니다.";
        return m.t_count>1?L"칸 하나를 고치면 고른 "+std::to_wstring(m.t_count)+L"명이 모두 바뀝니다.":std::wstring(L"표의 칸이나 패널의 값을 눌러 고치세요. 이름을 끌면 여러 명을 고릅니다.");
    }
    if(m.link_drag)return L"이웃 영역에 놓으면 인접선을 잇거나 끊고, 이 영역 안에 놓으면 중심이 옮겨집니다.";
    const std::wstring area=m.area?L"「"+area_label(w,m.area)+L"」":std::wstring(L"고른 영역");
    switch(m.tool) {
    case ToolAreaMove:return area+L" 안에서 중심을 옮길 칸을 누르세요.";
    case ToolAreaHome:return area+L" 영역이 속할 성의 땅을 누르세요.";
    case ToolAreaLink:return area+L" 영역과 인접선을 잇거나 끊을 영역을 누르세요.";
    case ToolTribe:return L"이민족의 성을 세울 땅을 누르세요.";
    case ToolSearchPut:return search_guide(w);
    case ToolPlaceAdd:return std::wstring(L"새 ")+place_kind_name(m.place_kind)+L" 자리를 누르세요.";
    case ToolPersonDest:case ToolReviveBase:case ToolHomeBase:return L"무장을 둘 성·관문의 땅을 누르세요.";
    case ToolCreateBase:return L"새 세력이 시작할 성의 땅을 누르세요.";
    default:break;
    }
    switch(ui_mode()) {
    case ModeOfficers:
        if(m.copy_pick==CopyNewPerson)return L"새 무장이 있을 성을 지도에서 눌러도 됩니다.";
        if(m.copy_pick==CopyGuests)return guest_city()?L"무장을 고르고 아래의 「데려오기」를 누르세요. 무장이 있을 성은 지도에서 눌러도 됩니다.":L"무장을 가져올 시나리오를 목록에서 고르세요.";
        if(m.put_mode)return L"무장을 여러 명 고른 뒤 지도의 성·관문으로 끌어 놓으세요.";
        return view::now()?L"성·관문을 누르면 무장이 열립니다. 이름 옆 숫자는 눌러서 바로 고칩니다.":L"성·관문을 누르면 그곳의 무장과 수치가 열립니다.";
    case ModeArea:
        if(m.check_page)return m.check_page==1?L"빨간 테두리 지역을 누르고, 이어서 딸릴 성을 누르세요.":L"이름을 고칠 거점을 누르세요. 빨간 테두리가 이름이 같은 거점입니다.";
        if(m.siege_page)return L"지역을 누르면 고르고, 고른 지역을 한 번 더 누르면 포위점령 설정이 바뀝니다.";
        if(m.near_page && m.near_take)return L"성이나 관문을 누르면 그곳에서 점령하러 갈 수 있는 거점이 보입니다.";
        if(m.near_page && m.near_edit)return near_base(game_world(),m.area)?L"다른 성이나 관문을 누르면 이웃으로 잇고, 이미 이웃이면 뺍니다.":L"이웃을 고칠 성이나 관문을 먼저 누르세요.";
        if(m.near_page)return L"성이나 관문을 누르면 그곳의 진군로가 모두 보입니다.";
        if(!m.area)return L"성·관문·항구·마을을 누르면 그 영역이 주황색으로 보입니다.";
        return m.cut?L"주황 테두리 안을 누른 채 끌면 영역에서 떼어냅니다.":L"테두리를 끌면 넓어지고, 한가운데 칸을 끌면 인접선을 잇거나 중심을 옮깁니다.";
    case ModeGround:return L"왼쪽에서 지형을 고르고 지도를 칠하세요. Alt+클릭은 그 칸의 지형을 가져옵니다.";
    case ModeData:if(m.tab==TabSearch)return search_guide(w);
        if(m.tab==TabGeo)return m.province_city?L"「"+base_name(w,m.province_city)+L"」을 옮길 주의 땅을 누르세요.":std::wstring(L"지도의 땅을 누르면 그 땅이 든 주를 엽니다. 같은 색이 한 주입니다.");   // map1224-31
        [[fallthrough]];
    default:return L"성·관문을 누르면 무장 화면으로 갑니다. 「닫기」를 누르면 앞 화면으로 돌아갑니다.";
    }
}
// ---- 초상화 줄 (baseid-69): who is in the open city or gate. A press opens him, dragging him onto another place moves him there.
static void screen_faces(const sedit::World &w,int bw,int guide_y) {
    using namespace gfx;
    const unsigned b=m.base_detail;
    if(ui_mode()!=ModeOfficers || session::blocked || !b || m.owner_target || m.people_all || !sedit::base_at(w,b)) {hide_surface(SurfFaces);bars[LFaces].on=false;scroll[LFaces]=0;return;}
    struct One {unsigned n,st,sum;};static std::vector<One> list;static uint64_t key;static unsigned listed;
    const uint64_t now=Hasher().add(u64(b)).add(u64(edit::current.ops.size())).add(u64(edit::undo.size())).add(u64(edit::dirty)).add(u64(people_epoch)).h;
    if(now!=key) {
        key=now;list.clear();if(listed!=b) {listed=b;scroll[LFaces]=0;}
        sedit::each_person(w,[&](unsigned n,uint8_t *p) {const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);if(st>=sedit::StRuler && st<=sedit::StCaptive && place_of(w,p)==b)list.push_back({n,st,stat_sum(p)});});
        std::stable_sort(list.begin(),list.end(),[](const One &a,const One &c) {return a.st!=c.st?a.st<c.st:a.sum>c.sum;});
    }
    if(list.empty()) {hide_surface(SurfFaces);return;}
    // edui1227-31 「리스트가 많으면 화살표로 하는것보다 표를 한칸위로 확장해서 2줄로」: ten in a row, a second row above the first line's place when there are more. Only a place with
    // more than twenty has the golden bar (wheel, drag), which goes row by row so that nobody changes his column.
    constexpr unsigned Fit=10,Two=2;const unsigned n=static_cast<unsigned>(list.size()),per=std::min(Fit,n),lines=(n+Fit-1)/Fit,seen=std::min(lines,Two);const bool more=lines>Two;
    scroll[LFaces]=std::max(0,std::min(scroll[LFaces],static_cast<int>(lines-seen)));const unsigned first=static_cast<unsigned>(scroll[LFaces])*Fit,fits=std::min(seen*Fit,n-first);
    constexpr double cell=70,line_h=88;const double side=more?20:0,wide=std::max(470.0,16+per*cell+side),high=34+seen*line_h,left=seen>1?8.0:(wide-per*cell)/2;
    Hasher k;k.add(now).add(u64(first)).add(u64(m.person>=0?static_cast<unsigned>(m.person):0u)).add(u64(m.drag_on?m.drag_person:0u));
    for(unsigned i=0;i<fits;++i)if(uint8_t *p=sedit::person_num(w,list[first+i].n))k.add(u64(faces_read::get(face_of(p))!=nullptr));
    const int at=panel_right?std::max((bw-X(wide))/2,X(16+560+8)):std::min((bw-X(wide))/2,bw-X(16+560+8+wide));   // beside the save box
    put_surface(SurfFaces,wide,high,at,guide_y-X(high)-X(6),k,[&] {
        unsigned over=0;hot(0,34,wide,high-34,HList,LFaces);
        for(unsigned i=0;i<fits;++i) {
            const One &o=list[first+i];uint8_t *p=sedit::person_num(w,o.n);if(!p)continue;
            const double x=left+(i%Fit)*cell,y=34+(i/Fit)*line_h;const bool hv=hovering(HFace,o.n),open=m.person==static_cast<int>(o.n);if(hv)over=o.n;
            draw_face(p,x+3,y+2,64,open || hv?tone::AccentHi:tone::GoldDim);
            fit_text(x,y+66,cell,22,person_name_of(p),FSmall,o.st==sedit::StRuler?tone::AccentHi:o.st>=sedit::StFree?tone::Muted:tone::Text,DT_CENTER);
            hot(x,y,cell,line_h-2,HFace,o.n);
        }
        bars[LFaces].on=false;if(more)scroll_bar(LFaces,wide-14,38,high-46,scroll[LFaces],static_cast<int>(lines),static_cast<int>(seen));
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
    const int edge=X(16),mode=ui_mode();InterlockedExchange(&arrows_on,(mode==ModeTable && m.t_kind) || mode==ModeForm?1:0);
    static const wchar_t *const closed=L"지금은 편집할 수 없습니다. 아래 안내를 보세요.";
    const bool find=mode==ModeData && m.tab==TabSearch,force=mode==ModeData && (m.tab==TabForce || find);   // te1222 (user 「12시 패널에 세력버튼을 추가하고」)
    put_surface(SurfLogo,480,66,edge,X(14),Hasher().add(u64(m.home)).add(u64(session::blocked)),[&] {   // edui1227
        text(16,8,270,50,L"시나리오 편집기",FTitle,tone::Title);
        const Why why(closed);button(340,12,132,42,L"처음 화면",HAct,ActFirst,!session::blocked,m.home);
    });
    put_surface(SurfBar,920,66,(bw-X(920))/2,X(14),Hasher().add(u64(static_cast<unsigned>(mode))).add(u64(m.home)).add(u64(force)).add(u64(find)).add(u64(session::blocked)),[&] {   // edui1228: 진형 stands among them
        const auto mode_plate=[](double x,double wide,bool on,bool hv) {if(on) {plate(x,8,wide,50,tone::On,tone::On2,tone::OnEdge,2);}else {fill(x,8,wide,50,hv?tone::PlateHot:tone::Row);frame(x,8,wide,50,hv?tone::White:tone::GoldDim,hv?2:1);}};
        static const struct {int tab;unsigned icon;const wchar_t *name;} items[6]={{TabBase,editor_icons::Helmet,L"무장"},{TabArea,editor_icons::Hex,L"영역"},{TabTerrain,editor_icons::Mountain,L"지형"},{TabForce,editor_icons::Banner,L"세력"},{TabFormation,editor_icons::Count,L"진형"},{TabSearch,editor_icons::Gem,L"보물"}};   // map1225-6
        for(int i=0;i<6;++i) {
            const double x=8+i*122.0;const unsigned arg=static_cast<unsigned>(items[i].tab);const bool on=m.home?false:i<3?mode==i:i==3?force && !find:i==4?mode==ModeForm:find,hv=!on && hovering(HTab,arg);const uint32_t ink=on?tone::OnInk:hv?tone::Ink:tone::Accent;
            mode_plate(x,119,on,hv);if(i==4)troop_picture(x+12,16,34,ink);else draw_icon(items[i].icon,x+11,15,36,ink);
            text(x+54,8,62,50,items[i].name,FHead,on?tone::OnInk:hv?tone::Ink:tone::Text);
            if(!session::blocked)hot(x,8,119,50,HTab,arg);else locked(x,8,119,50,closed);
            if(on)chosen_spot(HTab,arg);
        }
        {   // baseid-79: the fourth one works without the map
            const bool on=mode==ModeTable && !m.home,hv=!on && hovering(HAct,ActTable);
            mode_plate(740,172,on,hv);draw_icon(editor_icons::Scroll,749,15,36,on?tone::OnInk:hv?tone::Ink:tone::Accent);
            text(791,8,117,50,L"집중 편집",FHead,on?tone::OnInk:hv?tone::Ink:tone::Text);
            if(!session::blocked)hot(740,8,172,50,HAct,ActTable);else locked(740,8,172,50,closed);
        }
    });
    const int more_x=bw-edge-X(TopW);
    {
        const bool finding=editing_field(TfSearch,LFind);Hasher key;key.add(u64(m.more_on)).add(u64(mode==ModeData && !force)).add(u64(finding)).add(search[LFind]).add(u64(session::blocked));if(finding)key.add(m.text).add(u64(m.caret)).add(comp);
        put_surface(SurfMore,TopW,TopH,more_x,X(14),key,[&] {
            const Why why(closed);const std::wstring comp_was=comp_now;comp_now=comp;
            if(session::blocked) {fill(8,12,288,42,tone::OffBg);frame(8,12,288,42,tone::GoldDim);text(16,12,272,42,L"찾기",FSmall,tone::Off);locked(8,12,288,42);}else find_box(8,12,288,42);
            comp_now=comp_was;button(304,12,112,42,m.more_on?L"자료 ▲":L"자료 ▼",HAct,ActMore,!session::blocked,mode==ModeData && !force);
        });
    }
    hits_surface(w,more_x,comp);recent_surface(w,bw);home_surface(w,bw);photo::view_surfaces(w,bw,bh);
    if(mode!=ModeTable && mode!=ModeForm && !session::blocked) {   // edui1227-22 「그부분은 살리고싶어」: on every page where the map is seen
        const unsigned on=view::now();
        put_surface(SurfNums,424,50,panel_right?edge:bw-edge-X(424),X(86),Hasher().add(u64(on)),[&] {
            text(12,0,112,50,L"이름 옆 숫자",FSmall,tone::Muted);
            button(122,8,70,34,L"끄기",HAct,ActNumsOff,true,on==view::NumsOff,SPlain,FSmall);button(196,8,122,34,L"금·군량·병사",HAct,ActNumsHave,true,on==view::NumsHave,SPlain,FSmall);button(322,8,96,34,L"산출·인구",HAct,ActNumsYield,true,on==view::NumsYield,SPlain,FSmall);
        });
    } else hide_surface(SurfNums);
    if(m.more_on && !session::blocked) {
        const bool file=!session::file.empty();const unsigned n=DataPages+(file?1u:0u);
        put_surface(SurfMoreList,200,12+n*36.0+3*26,panel_right?bw-edge-X(480+8+200):bw-edge-X(200),X(84),Hasher().add(u64(static_cast<unsigned>(m.tab))).add(u64(static_cast<unsigned>(mode))).add(u64(file)).add(u64(now<m.delete_armed)),[&] {
            double y=6;for(unsigned i=0;i<DataPages;++i) {if(data_pages[i].head) {text(10,y,180,24,data_pages[i].head,FTiny,tone::Accent);y+=26;}button(8,y,184,32,data_pages[i].name,HMore,i,true,(mode==ModeData || mode==ModeForm) && data_pages[i].tab==m.tab);y+=36;}
            if(file)button(8,y,184,32,now<m.delete_armed?L"정말 삭제":L"이 시나리오 삭제",HDelete,0,true,false,SDanger);
        });
    } else hide_surface(SurfMoreList);
    int guide_y=bh;
    {
        const std::wstring line=guide_text(w),cell=session::blocked?std::wstring():mode==ModeTable?std::wstring(L"Ctrl+Z 되돌리기   ·   Esc 고르기 풀기 · 지도로 돌아가기"):mode==ModeForm?std::wstring(L"Ctrl+Z 되돌리기   ·   ↑ ↓ 다음 진형   ·   Esc 닫기 · 지도로 돌아가기"):cell_text(w,hex),note=session::message;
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
    screen_faces(w,bw,guide_y);table_surface(w,bw,bh,comp);form_surfaces(w,bw,bh,comp);
    const double save_h=98;const int save_x=panel_right?edge:bw-edge-X(560),save_y=bh-edge-X(save_h);
    {
        const bool naming=m.text_field==TfName,file=!session::file.empty(),undo=!session::blocked && !edit::undo.empty(),leave=now<m.exit_armed,gates=home_list.empty() && name_list.empty();const unsigned bad=static_cast<unsigned>(to_check());
        Hasher key;key.add(shown_name()).add(base_title).add(u64(edit::dirty)).add(u64(undo)).add(u64(file)).add(u64(session::blocked)).add(u64(leave)).add(u64(bad)).add(u64(gates)).add(u64(naming));
        const bool quick=file && session::quick_file==session::file;key.add(u64(quick));
        if(naming)key.add(m.text).add(u64(m.caret)).add(comp);
        put_surface(SurfSave,560,save_h,save_x,save_y,key,[&] {
            const std::wstring comp_was=comp_now;comp_now=comp;
            text_box(12,10,330,34,TfName,0,shown_name(),L"시나리오 이름",56);
            comp_now=comp_was;
            if(naming)text(282,10,52,34,std::to_wstring(m.text.size())+L"/"+std::to_wstring(sedit::NameChars),FTiny,tone::Muted,DT_RIGHT);
            const bool unsaved=edit::dirty!=0;
            text(352,8,196,20,session::blocked?std::wstring(L"편집할 수 없음"):unsaved?std::to_wstring(edit::dirty)+L"건 저장 안 함":file?std::wstring(quick?L"저장됨 · 빠른 지도 만듦":L"저장됨"):std::wstring(L"아직 저장 안 함"),FTiny,unsaved?tone::Accent:tone::Muted,DT_RIGHT);
            text(352,27,196,20,base_title.empty()?std::wstring():L"원본 「"+base_title+L"」",FTiny,tone::Muted,DT_RIGHT);
            {const Why why(session::blocked?closed:L"되돌릴 편집이 없습니다.");button(12,52,96,36,L"되돌리기",HUndo,0,undo,false,SPlain,FSmall);}
            const Why why(closed);
            button(116,52,file?88:196,36,file?L"저장":L"시나리오로 저장",HSave,0,!session::blocked,false,SPrimary);
            if(file)button(212,52,98,36,L"새로 저장",HSave,1,!session::blocked,false,SPlain,FSmall);
            if(bad)button(318,52,132,36,(gates?L"막다른 관문 ":L"확인할 것 ")+std::to_wstring(bad),HAct,ActIssues,true,false,SDanger,FSmall);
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
    if(m.year_ask && !session::blocked && session::base_year) {   // map1224-18: in the middle of the screen
        const unsigned want=m.year_ask,was=year_now()+sedit::shown_add_now();const YearAlone just=year_alone(want);const bool alone=just.year!=0;
        const YearDead n=year_dead(w,alone?just.year:want);
        const std::wstring head=L"시작 연도를 "+std::to_wstring(was)+L"년에서 "+std::to_wstring(want)+L"년으로 옮깁니다",
            line=n.dead?L"무장의 생년·졸년이 그대로면, 살아 있는 무장 "+std::to_wstring(n.living)+L"명 가운데 "+std::to_wstring(n.dead)+L"명은 이미 졸년이 지나 사망합니다.":std::wstring(L"무장의 생년·졸년도 함께 옮길 수 있습니다. 나이와 남은 수명은 지금과 같습니다.");
        const double h=310;
        put_surface(SurfAsk,560,h,(bw-X(560))/2,std::max(0,(bh-X(h))/2),Hasher().add(head).add(line).add(u64(alone)),[&] {
            text(20,14,520,36,head,FHead,tone::Title);fill(20,54,520,1,tone::GoldDim);
            para(20,64,520,52,line,FBody,n.dead?tone::AccentHi:tone::Text);
            button(20,124,520,44,L"무장의 생년·졸년도 함께 옮기기",HAct,ActYearAll,true,false,SPrimary);
            para(20,170,520,24,L"나이와 남은 수명이 지금과 같습니다. (권장)",FSmall,tone::Muted);
            {const Why why(L"원작 달력은 350년에 끝나, 이 연도는 무장과 함께만 옮길 수 있습니다.");button(20,200,520,40,L"시작 연도만 옮기기",HAct,ActYearStart,alone,false,SPlain);}
            button(20,254,520,40,L"그만두기",HAct,ActYearKeep,true,false,SPlain);
        });
    } else {m.year_ask=0;hide_surface(SurfAsk);}
}
// map1224-31 (user 2026-12-24 「주의 이점으로 묶이는 성을 시각적으로 표시해주는 기능」): on the 지역이점 page every 주 has a colour on the map and a label at its middle
// city: its name, the cities it asks for of the cities it has, its 지역이점. The labels go through the pictures of the numbers beside a name (the pages differ).
constexpr double ProvinceW=164,ProvinceH=54;
static bool provinces_on() {return ui_mode()==ModeData && m.tab==TabGeo && !session::blocked;}
static unsigned province_city_at(const sedit::World &w,const std::vector<unsigned> &cities) {   // the city nearest to the middle of them
    long long x=0,z=0;std::vector<std::array<int,3>> at;
    for(unsigned b:cities)if(const unsigned c=area_centre(w,base_area_of(w,b));c && c<sedit::HexCount) {const int cx=static_cast<int>(c%sedit::MapSide),cz=static_cast<int>(c/sedit::MapSide);at.push_back({static_cast<int>(b),cx,cz});x+=cx;z+=cz;}
    const long long n=static_cast<long long>(at.size());unsigned best=0;long long least=0;
    for(const auto &p:at) {const long long dx=p[1]*n-x,dz=p[2]*n-z,d=dx*dx+dz*dz;if(!best || d<least) {best=static_cast<unsigned>(p[0]);least=d;}}
    return best;
}
static void draw_province(const sedit::World &w,unsigned st,bool chosen,bool hv) {
    using namespace gfx;
    uint8_t *g=sedit::geo_at(w,sedit::state_geo(w,st));const std::wstring n=std::to_wstring(g?geo::read(g,0):0u)+L"/"+std::to_wstring(sedit::state_cities(w,st).size())+L"성";
    fill(0,0,ProvinceW,ProvinceH,hv?tone::RowSel:tone::Paper);fill(0,0,8,ProvinceH,province_colour(st));
    fit_text(16,2,86,26,sedit::state_name(w,st),FBody,tone::Text,DT_LEFT);text(100,2,ProvinceW-108,26,n,FSmall,tone::Accent,DT_RIGHT);
    fit_text(16,27,ProvinceW-24,24,sedit::geo_name(w,sedit::state_geo(w,st)),FSmall,tone::Muted,DT_LEFT);
    frame(0,0,ProvinceW,ProvinceH,chosen?tone::AccentHi:tone::GoldDim,chosen?2:1);
}
constexpr unsigned PlProvince=1u<<16,PlSpot=2u<<16;   // keys of the pictures of the 주 and of the marks of 보물
static void update_provinces(const sedit::World &w,std::vector<map_draw::Chip> &out) {
    static Pic labels[sedit::MaxGeo+1];static unsigned epoch;static uint64_t ground;
    const uint64_t hover=hover_on(OverChip);const unsigned under=static_cast<unsigned>(hover>>32)==HLabel?static_cast<unsigned>(hover&0xFFFFFFFFu)>>8:0u;
    const float k=static_cast<float>(gfx::s);
    const uint64_t now=Hasher().add(u64(edit::current.ops.size())).add(u64(edit::undo.size())).add(u64(edit::dirty)).add(u64(map_rev)).add(static_cast<uint64_t>(gfx::s*100000)).add(u64(m.geo)).add(u64(under)).h;
    if(epoch!=label_epoch) {epoch=label_epoch;for(Pic &l:labels)l=Pic();}else if(now==ground)return;
    ground=now;out.clear();
    for(unsigned pass=0;pass<2;++pass)for(unsigned st=1;st<=sedit::MaxGeo;++st) {   // the open one first: another that would lie over it stays away
        const unsigned id=sedit::state_geo(w,st);const bool chosen=m.geo && id==m.geo;if(chosen!=(pass==0))continue;
        Pic &l=labels[st];const std::vector<unsigned> cities=id?sedit::state_cities(w,st):std::vector<unsigned>();
        const unsigned b=province_city_at(w,cities);uint8_t *bd=b?sedit::building_at(w,b):nullptr;const unsigned cell=bd?sedit::field<uint16_t>(bd,sedit::off::BuildingCell):0u;float at[3];
        if(!b || !cell || cell>=sedit::HexCount || !map_draw::cell_world(cell,at)) {l=Pic();continue;}
        const uint8_t *g=sedit::geo_at(w,id);
        const uint64_t key=Hasher().add(sedit::state_name(w,st)).add(sedit::geo_name(w,id)).add(u64(geo::read(const_cast<uint8_t *>(g),0))).add(u64(cities.size())).add(u64(chosen)).add(u64(under==st)).add(static_cast<uint64_t>(gfx::s*100000)).h;
        make_pic(l,ProvinceW,ProvinceH,0,key,[&]{draw_province(w,st,chosen,under==st);hot(0,0,ProvinceW,ProvinceH,HLabel,st<<8);});
        l.chip.key=PlProvince|st;l.chip.at={at[0],at[1],at[2]};l.chip.dx=static_cast<float>(-ProvinceW/2)*k;l.chip.dy=22*k;l.chip.strong=true;l.chip.layer=chosen?0u:4u;
        out.push_back(l.chip);
    }
}
static void open_province(const sedit::World &w,unsigned st) {
    const unsigned id=sedit::state_geo(w,st);if(!id)return;
    m.geo=id;m.geo_pick=false;m.province_city=0;scroll[LProvinceCity]=0;
}
// Rim and cities of every 주. Not every cell is filled: the whole map at once would cost the frame.
static void province_land(const sedit::World &w,map_draw::Scene &s,map_draw::Heights &heights) {
    std::vector<uint8_t> of(sedit::HexCount,static_cast<uint8_t>(0)),area(sedit::MaxArea+1,static_cast<uint8_t>(0));
    for(unsigned a=1;a<=sedit::MaxArea;++a)if(sedit::area_at(w,a)) {const unsigned b=area_home_base(w,a);if(b && sedit::city_number(b)) {const unsigned st=sedit::state_of(w,b);if(st<=sedit::MaxGeo && sedit::state_geo(w,st))area[a]=static_cast<uint8_t>(st);}}
    for(unsigned h=0;h<sedit::HexCount;++h) {const unsigned a=sedit::cell_area(w,h);of[h]=a<=sedit::MaxArea?area[a]:static_cast<uint8_t>(0);}
    for(unsigned st=1;st<=sedit::MaxGeo;++st) {
        const bool chosen=m.geo && sedit::state_geo(w,st)==m.geo;const uint32_t c=province_colour(st);std::vector<int> mine;std::vector<uint8_t> in(sedit::HexCount,static_cast<uint8_t>(0));
        for(unsigned h=0;h<sedit::HexCount;++h)if(of[h]==st) {mine.push_back(static_cast<int>(h));in[h]=1;}
        if(mine.empty())continue;
        for(int x:mine) {
            bool rim=chosen;for(int k=0;!rim && k<6;++k) {const int y=encircle_outline::across(x,k,map_draw::grid().even_down);rim=y<0 || of[static_cast<size_t>(y)]!=st;}
            if(rim)map_draw::fill(s,heights,x,c,chosen?0.34f:0.55f);
        }
        map_draw::outline(s,heights,mine,[&](int x) {return in[static_cast<size_t>(x)]!=0;},chosen?rgb24(255,240,200):0u,chosen?3.0f:1.2f,chosen?1.0f:0.7f);
        for(unsigned b:sedit::state_cities(w,st))for(unsigned h:sedit::hex_disc(area_centre(w,base_area_of(w,b)),2))map_draw::fill(s,heights,static_cast<int>(h),c,0.6f);
    }
}
#include "scenario_editor_scenery.inl"   // map1224-85
static void update_spots(const sedit::World &w,std::vector<map_draw::Chip> &out) {   // map1225-6: one mark for each place, a line with a picture for each thing there
    static std::map<unsigned,Pic> labels;static unsigned epoch;static uint64_t last;
    const uint64_t hover=hover_on(OverChip);const unsigned under=static_cast<unsigned>(hover>>32)==HLabel?static_cast<unsigned>(hover&0xFFFFFFFFu)+1:0u;
    const uint64_t now=Hasher().add(search_key(w)).add(u64(map_rev)).add(static_cast<uint64_t>(gfx::s*100000)).add(u64(m.search|(m.search_all?16u:0u))).add(u64(m.scenic|m.hide<<8|m.sbook<<20)).add(u64(under)).add(u64(faces_read::arrived)).add(u64(m.carry.on?m.carry.kind<<24|m.carry.id:0u)).h;
    if(epoch!=label_epoch) {epoch=label_epoch;labels.clear();}else if(now==last)return;
    last=now;out.clear();const float k=static_cast<float>(gfx::s);std::map<unsigned,Pic> next;
    for(const Spot &p:search_spots(w)) {
        float at[3];if(p.cell>=sedit::HexCount || !map_draw::cell_world(p.cell,at))continue;
        Pic l;if(const auto it=labels.find(p.id);it!=labels.end())l=it->second;const int n=static_cast<int>(p.rows.size());
        Hasher key;key.add(static_cast<uint64_t>(gfx::s*100000)).add(u64(p.chosen));
        for(int i=0;i<n;++i) {const Found &f=p.rows[static_cast<size_t>(i)];key.add(spot_word(w,f)).add(u64(f.kind)).add(u64(spot_open(f))).add(u64(under==((p.id<<8)|static_cast<unsigned>(i))+1)).add(u64(f.kind==SkItem && spot_picture(w,f)));}
        make_pic(l,SpotW,SpotH*n,0,key.h,[&]{
            for(int i=0;i<n;++i) {const unsigned arg=(p.id<<8)|static_cast<unsigned>(i);draw_spot_row(w,p.rows[static_cast<size_t>(i)],i*SpotH,under==arg+1);hot(0,i*SpotH,SpotW,SpotH,HLabel,arg);}
            gfx::frame(0,0,SpotW,SpotH*n,p.chosen?tone::OnEdge:tone::GoldDim,p.chosen?2:1);
        });
        l.chip.key=PlSpot|p.id;l.chip.at={at[0],at[1],at[2]};l.chip.dx=static_cast<float>(-SpotW/2)*k;l.chip.dy=(m.search_all && p.id<AreaSpot?-14-static_cast<float>(SpotH):14)*k;l.chip.strong=true;l.chip.layer=p.chosen?0u:4u;   // the open one first
        next[p.id]=l;if(l.chip.rev)out.push_back(l.chip);
    }
    labels.swap(next);
}
static void map_faces(const sedit::World &w,std::vector<map_draw::Chip> &list);static uint64_t bonds_key(const sedit::World &w);   // scenario_editor_drag.inl
#include "scenario_editor_plates.inl"   // edui1227
#include "scenario_editor_cards.inl"
#include "scenario_editor_places_table.inl"   // edui1227-5, 11
#include "scenario_editor_person_card.inl"   // edui1227-1
#include "scenario_editor_guest_page.inl"   // edui1227-34
#include "scenario_editor_recent.inl"
#include "scenario_editor_drag.inl"
// ---- 영역 테두리
// What the open 자료 page is about, on the map (baseid-69): the land of the force, of the bases where the holders of the trait or the owner of the
// treasure are, of the cities with the 지역이점.
static void data_land(const sedit::World &w,std::vector<uint8_t> &in) {
    std::vector<uint8_t> base(sedit::LastCity+1,static_cast<uint8_t>(0)),area(sedit::MaxArea+1,static_cast<uint8_t>(0));
    const auto here=[&](unsigned n) {if(uint8_t *p=sedit::person_num(w,n)) {const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);if(st>=sedit::StRuler && st<=sedit::StCaptive)base[place_of(w,p)]=1;}};
    if(m.tab==TabForce && m.force_a>0) {for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))if(sedit::base_at(w,b) && sedit::base_force(w,b)==static_cast<unsigned>(m.force_a))base[b]=1;}
    else if(m.tab==TabTrait && m.trait) {for(unsigned n:sedit::trait_holders(w,m.trait))here(n);}
    else if(m.tab==TabGeo && m.geo) {for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_city(b))if(uint8_t *o=sedit::base_at(w,b)) {uint8_t *s=sedit::state_at(w,sedit::field<uint8_t>(o,sedit::CityState));if(s && sedit::field<uint8_t>(s,sedit::StateGeo)==m.geo)base[b]=1;}}
    else if(m.tab==TabSearch) {   // map1224-85: the area of what is open
        const auto on=[&](unsigned a) {if(a && a<=sedit::MaxArea)area[a]=1;};
        on(m.found_area);if(m.held_at || m.hide_to)on(base_area_of(w,m.held_at?m.held_at:m.hide_to));
        if(m.search==SkScenic)on(m.scenic?sedit::scenic_area(w,m.scenic):0u);else if(m.search==SkItem)on(m.hide?item_area(w,m.hide):0u);else for(unsigned i=0;m.sbook && i<sedit::BookPlaces;++i)on(sedit::book_area(w,m.sbook,i));
    }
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
    const uint64_t base_now=Hasher().add(ground).add(bonds_key(w)).add(u64(m.search_all)).add(u64(m.found_area|m.held_at<<16)).add(u64(m.hide_to|m.hide<<16)).add(u64(static_cast<unsigned>(mode))).add(u64(m.area)).add(u64(city)).add(dead_key).add(u64(m.place_page)).add(u64(m.siege_page)).add(u64(m.near_page)).add(u64(m.near_goal|m.near_way<<16)).add(u64(m.near_take)).add(u64(m.near_edit?edit::dirty+1u:0u)).add(u64(m.near_sect|m.near_area<<16)).add(u64(m.check_page)).add(u64(mode!=ModeData?0u:static_cast<unsigned>(m.tab)<<24|(m.tab==TabForce?static_cast<unsigned>(m.force_a):m.tab==TabTrait?m.trait:m.tab==TabTreasure?m.treasure:m.tab==TabGeo?m.geo:m.tab==TabSearch?(m.search+1)<<20|search_open():0u))).h;
    const bool drop=m.drag_on && !m.drag_shift;const unsigned into=drag_into(w),lit=drop || into?0u:pointed_area(w);   // lit (edui1227): the place of the tile or the row under the cursor
    const uint64_t now=Hasher().add(base_now).add(u64(lit)).add(u64(m.carry.on)).add(u64(m.carry.kind<<24|m.carry.at<<16|m.carry.id)).add(u64(mode==ModeOfficers?into:hex)).add(u64(into)).add(u64(m.radius)).add(u64(m.natural_radius)).add(u64(m.terrain)).add(u64(static_cast<unsigned>(m.tool))).add(u64(m.cut)).add(u64(m.place_kind)).add(u64(m.place_radius)).add(u64(m.link_drag)).add(u64(mode==ModeData && m.tab==TabTactic?m.tactic:0u)).h;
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
        if(mode==ModeOfficers)bond_lines(w,base,heights);   // edui1227: whom the open officer is bound to
        if(provinces_on())province_land(w,base,heights);
        else if(mode==ModeData) {data_land(w,in);if(std::find(in.begin(),in.end(),static_cast<uint8_t>(1))!=in.end()) {for(int x:cells_of(in))map_draw::fill(base,heights,x,Orange,0.14f);border(base,in,0,6,0.4f);border(base,in,Orange,2.6f,1);}
            if(m.tab==TabSearch)search_marks(w,base,heights);}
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
            else if(!m.siege_page && !m.near_page)for(const sedit::DeadGate &d:dead_list)warned(d.area);
            if(m.area && sedit::area_at(w,m.area)) {
                if(const unsigned b=area_place_base(w,m.area))if(sedit::city_number(b)) {land_in(b);border(base,in,Pale,1.2f,0.7f);}
                area_in(m.area);
                for(int c:cells_of(in))map_draw::fill(base,heights,c,Orange,0.16f);
                border(base,in,0,7,0.45f);border(base,in,Orange,3.2f,1);
            }
            if(m.near_page)near_lines(w,base,heights);
        }
    }
    map_draw::Scene s=base;
    if(lit) {area_in(lit);border(s,in,0,6,0.4f);border(s,in,Pale,2.6f,1);}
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
        std::vector<sedit::Op> plan;if(m.tool==ToolNone && !m.place_page && !m.siege_page && !m.near_page && !m.check_page && m.area && !m.link_drag)plan=m.cut?sedit::plan_area_cut(w,m.area,hex,m.radius):sedit::plan_area_grow(w,m.area,hex,m.radius);
        for(const sedit::Op &o:plan)map_draw::fill(s,heights,static_cast<int>(o.a),m.cut?Red:Pale,0.5f);
        if(under && under!=m.area && plan.empty() && m.tool!=ToolPlaceAdd && !m.link_drag) {area_in(under);border(s,in,0,4,0.3f);border(s,in,Pale,1.6f,0.95f);}
        if(m.tool==ToolPlaceAdd)for(unsigned h:sedit::hex_disc(hex,m.place_radius))map_draw::fill(s,heights,static_cast<int>(h),h==hex?Orange:Pale,h==hex?0.6f:0.3f);
        if(m.tool==ToolAreaMove)map_draw::fill(s,heights,static_cast<int>(hex),under==m.area?Orange:Red,0.6f);
    }
    if(mode==ModeGround)ground_overlay(s,heights,hex);   // te1222
    if(hex<sedit::HexCount && mode==ModeData && (m.tool==ToolSearchPut || (m.carry.on && m.carry.kind<SearchKinds))) {   // map1224-85: the land it would go to
        const unsigned kind=m.carry.on?m.carry.kind:m.search,to=m.carry.on && kind==SkItem?give_base(w,carry_land(w,kind,hover_on(OverChip))):0u;
        const bool ok=to || put_refusal(w,hex,kind,m.carry.on?m.carry.id:search_open(),m.carry.on?m.carry.at:m.sbook_at).empty();
        if(to) {std::fill(in.begin(),in.end(),static_cast<uint8_t>(0));for(unsigned h:sedit::hex_disc(area_centre(w,base_area_of(w,to)),1)) {in[h]=1;map_draw::fill(s,heights,static_cast<int>(h),Violet,0.45f);}border(s,in,Violet,3,1);}   // onto a castle: to its officers
        else if(kind!=SkScenic && under && ok) {area_in(under);border(s,in,0,4,0.3f);border(s,in,Orange,2,1);}
        map_draw::fill(s,heights,static_cast<int>(hex),ok?Orange:Red,0.7f);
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
    if(m.near_page && m.near_edit) {   // siegepath1224-9: the pair of the chosen one and this one; without a chosen one this is it
        const unsigned b=near_base(w,m.area),x=near_base(w,a);
        if(b && sedit::base_at(w,b)) {if(x==b)session::say(L"「"+base_name(w,b)+L"」과 이을 다른 성이나 관문을 누르세요.");else if(x)turn_pair(w,b,x);return 4;}
    }
    if(m.near_page) {choose_area(a);m.near_page=true;scroll[LBaseLinks]=0;return 4;}   // te1222-32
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
    const int mode=ui_mode();m.grow_stroke=false;if(mode==ModeTable || mode==ModeForm)return 3;
    if(mode==ModeGround)return ground_map_press(hex);   // te1222
    if(m.tool!=ToolNone && m.tool!=ToolBaseDetail && m.tool!=ToolPersonBase)return 0;
    if(mode==ModeArea)return m.place_page || m.area_base_pick?3:area_press(w,hex);
    if(mode==ModeData && m.tab==TabSearch)return search_press(w,hex);   // map1224-85
    if(provinces_on()) {   // map1224-31: the 주 of the land pressed, or the 주 the asked city goes to
        const unsigned a=sedit::cell_area(w,hex),home=a?area_home_base(w,a):0u,st=home && sedit::city_number(home)?sedit::state_of(w,home):0u;
        if(!st || !sedit::state_geo(w,st))return 3;
        if(const unsigned city=m.province_city) {
            if(sedit::state_of(w,city)==st) {session::say(L"「"+base_name(w,city)+L"」은 이미 「"+sedit::state_name(w,st)+L"」에 있습니다. 옮길 주의 땅을 누르세요.");return 4;}
            province_move(w,city,st);return 4;
        }
        open_province(w,st);session::say(L"「"+sedit::state_name(w,st)+L"」 — 성 "+std::to_wstring(sedit::state_cities(w,st).size())+L"곳");return 4;
    }
    if(mode==ModeOfficers && (m.copy_pick==CopyNewPerson || (m.copy_pick==CopyGuests && guest_city()))) {make_place(w,base_pick(hex));return 4;}   // edui1227-1: the city of the officer who is being made
    if(mode==ModeOfficers)if(const unsigned a=town_at(w,hex)) {m.chip_sel.clear();choose_town(a);return 4;}   // edui1227: a town or a port has a card of its own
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
    if(lid==LBaseLinks) {   // te1222-47: the head opens and shuts its bundle; a number chooses that way, pressed again the whole bundle
        if(m.near_edit) {if(const unsigned b=near_base(w,m.area))turn_pair(w,b,v);return;}   // siegepath1224-9
        if(m.near_take) {   // te1222-50: a head opens and shuts its places, a place is lit
            const unsigned sect=v/NearWay,a=v%NearWay;
            if(a) {m.near_area=m.near_area==a?0u:a;if(m.near_area)look_at(area_centre(w,a));}
            else {const bool shut=m.near_sect==sect;m.near_area=0;m.near_sect=shut?NearShut:sect;if(!shut) {int at=0;for(const int x:row_values[LBaseLinks]) {if(x==static_cast<int>(v))break;at+=static_cast<unsigned>(x)%NearWay==0;}scroll[LBaseLinks]=at;if(sect)look_at(area_centre(w,base_area_of(w,sect)));}}
            return;
        }
        const unsigned goal=v%NearWay,way=v/NearWay;if(!sedit::base_at(w,goal) || !sedit::base_links_now(w,near_base(w,m.area)).has(goal))return;
        const bool same=m.near_goal==goal;
        if(way && same) {m.near_way=m.near_way==way?0u:way;return;}
        m.near_way=0;m.near_goal=same?0u:goal;if(same)return;
        const std::vector<NearMarch> all=near_marches(w,near_base(w,m.area));   // as many of its ways as the list holds; the others shut, so a head stands at its own number
        for(size_t i=0;i<all.size();++i)if(all[i].goal==goal) {const int head=static_cast<int>(i),room=NearRows-1;int &top=scroll[LBaseLinks];top=std::min(head,std::max(top,head+std::min(room,static_cast<int>(all[i].ways.size()))-room));}
        look_at(area_centre(w,base_area_of(w,goal)));return;
    }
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
    if(form_press(e) || table_press(e,now_ms()) || preset_press(e,now_ms()) || (ui_mode()==ModeGround && ground_press(e)))return true;
    switch(e.id) {
    case HFace:m.drag_on=true;m.drag_shift=e.shift;m.drag_person=e.arg;m.drag_sel.clear();return true;   // a portrait: let go here = open, on the map = move
    case HChip:chip_press(e.arg,e.shift);return true;
    case HRecent:   // edui1227: go on there; an officer can be dragged onto a city as well
        if(e.arg>=recent::Tiles) {if(m.tab==TabChanges && ui_mode()==ModeData)set_tab(m.back_tab);else set_tab(TabChanges);m.home=false;return true;}
        if(e.arg<recent::list.size() && recent::list[e.arg].about>>24==AbPerson) {m.drag_on=true;m.drag_shift=false;m.drag_person=recent::list[e.arg].about&0xFFFFFFu;m.drag_sel.clear();m.drag_from=e.arg+1;return true;}
        recent::go(e.arg);return true;
    case HHomeCard:home_go(e.arg);return true;
    case HWall:if(wall_track.base==e.arg) {m.slide=SlideWall;slide_follow();}return true;   // edui1227-5
    case HPenta:case HYear:return card_slide(e);
    case HLabel: {const sedit::World w=game_world();if(provinces_on())open_province(w,e.arg>>8);else if(search_on())spot_press(w,e.arg);return true;}   // map1224-31, map1224-85
    case HMore:if(e.arg<DataPages) {const int tab=data_pages[e.arg].tab,back=m.back_tab;set_tab(tab);if(tab==TabFormation)m.more_on=false;   // edui1228: its screen fills the place the list opens over
        if(tab==TabBase) {m.base_mode=2;m.back_tab=back;}}return true;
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
        if(search_carry(e.arg))return true;   // map1225-6: a row of what can be found can be dragged onto the map
        if((e.arg>>16)==LAreas || (e.arg>>16)==LAreaNear) {if(ui_mode()==ModeArea && !m.place_page) {screen_row(e.arg>>16,e.arg&65535u);return true;}return false;}
        if((e.arg>>16)==LSiege || (e.arg>>16)==LCheck || (e.arg>>16)==LBaseLinks) {screen_row(e.arg>>16,e.arg&65535u);return true;}
        if((e.arg>>16)==LBaseDetail)screen_row(LBaseDetail,e.arg&65535u);
        return false;
    case HAct:break;
    default:return false;
    }
    const sedit::World w=game_world();
    switch(e.arg) {
    case ActMore:m.more_on=!m.more_on;return true;
    case ActFirst:if(m.home)m.home=false;else home_open();return true;   // edui1227
    case ActTable:if(m.table)set_tab(TabBase);else enter_table();return true;
    case ActTableBase: {const unsigned b=target(e.about,AbBase);enter_table();m.t_base=b;m.pfilter=0;m.pforce=-1;m.t_trait=0;return true;}
    case ActTableTrait: {const unsigned t=target(e.about,AbTrait);enter_table();m.t_trait=t;m.t_base=0;m.pfilter=0;m.pforce=-1;m.t_view=1;return true;}
    case ActTableForce: {const int f=static_cast<int>(target(e.about,AbForce));enter_table();m.pforce=f;m.pfilter=0;m.t_base=m.t_trait=0;return true;}

    case ActDataClose:m.base_mode=1;set_tab(m.back_tab);return true;
    case ActPeopleBases:m.people_all=false;m.owner_target=0;m.base_mode=1;close_person();return true;
    case ActPeopleAll:m.people_all=true;m.owner_target=0;m.base_mode=1;close_person();return true;
    case ActNumsOff:case ActNumsHave:case ActNumsYield:view::choose(e.arg-ActNumsOff);m.chip_sel.clear();return true;
    case ActWallFull:case ActWallBySize:case ActPlateOpen:case ActPlateSiege:return card_act(game_world(),e.arg,e.about);
    case ActPlatePeople:if(const unsigned b=target(e.about,AbBase))choose_base(b);return true;
    case ActPlateLand:if(const unsigned a=e.about>>24==AbArea?e.about&0xFFFFFFu:base_area_of(w,target(e.about,AbBase))) {set_tab(TabArea);choose_area(a);}return true;
    case ActOwnerPick:if(const unsigned b=target(e.about,AbBase)) {m.owner_target=b;m.base_mode=0;scroll[LForces]=0;}return true;
    case ActOwnerClose:m.owner_target=0;m.base_mode=1;return true;
    case ActAreaNone:choose_area(0);return true;
    case ActSiege:open_siege(e.about>>24==AbArea?e.about&0xFFFFFFu:0u);return true;   // with no area chosen: the page's own words
    case ActSiegeBase:open_siege(target(e.about,AbArea));return true;
    case ActSiegeClose:m.siege_page=false;return true;
    case ActBaseLinks:if(const unsigned a=target(e.about,AbArea))open_near(a);return true;
    case ActNearPage:choose_area(0);m.near_page=true;m.near_edit=false;scroll[LBaseLinks]=0;return true;
    case ActNearMarch:case ActNearTake:case ActNearEdit:m.near_take=e.arg==ActNearTake;m.near_edit=e.arg==ActNearEdit;m.near_goal=m.near_way=m.near_sect=m.near_area=0;scroll[LBaseLinks]=0;return true;
    case ActBaseLinksClose:m.near_page=m.near_edit=false;m.near_goal=m.near_way=0;return true;
    case ActNearGo:if(sedit::base_at(w,m.near_goal)) {const unsigned a=base_area_of(w,m.near_goal);choose_area(a);m.near_page=true;scroll[LBaseLinks]=0;look_at(area_centre(w,a));}return true;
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
    if(m.carry.on) {m.carry.on=false;return true;}   // map1225-6
    if(m.land) {m.land=0;return true;}
    if(m.year_ask) {m.year_ask=0;return true;}   // map1224-18
    if(m.slide || m.turning) {ground_release();return true;}   // te1222
    if(m.more_on) {m.more_on=false;return true;}
    if(m.hits) {m.hits=false;return true;}
    if(m.home) {m.home=false;return true;}   // edui1227
    if(m.issues_on) {m.issues_on=false;return true;}
    if(!m.chip_sel.empty()) {m.chip_sel.clear();return true;}
    const int mode=ui_mode();if(mode==ModeTable)return table_escape();if(mode==ModeForm)return form_escape();
    if(m.put_mode || m.picker || m.rel_slot>=0 || m.dest || m.revive || m.home_pick || m.hold || m.put_pick || m.policy_pick || m.post_pick)return false;   // the old order first
    if(mode==ModeOfficers) {
        if(m.owner_target) {m.owner_target=0;m.base_mode=1;return true;}
        if(m.person>=0) {if(m.page!=CardMain)m.page=CardMain;else close_person();return true;}
        if(m.tool!=ToolNone && m.tool!=ToolBaseDetail && m.tool!=ToolPersonBase) {m.tool=ToolNone;return true;}
        if(m.people_all) {m.people_all=false;return true;}
        if(m.base_detail || m.place_sel) {m.base_detail=m.place_sel=0;m.tool=ToolNone;return true;}
        m.tool=ToolNone;return false;
    }
    if(mode==ModeArea) {
        if(m.area_base_pick) {m.area_base_pick=false;m.tool=ToolNone;return true;}
        if(m.tool!=ToolNone) {m.tool=ToolNone;m.tool_once=false;return true;}
        if(m.place_page) {m.place_page=false;return true;}
        if(m.siege_page) {m.siege_page=false;return true;}
        if(m.near_page) {if(m.near_area)m.near_area=0;else if(m.near_way)m.near_way=0;else if(m.near_goal)m.near_goal=0;else if(m.near_edit)m.near_edit=false;else m.near_page=false;return true;}
        if(m.check_page) {choose_area(0);return true;}
        if(m.cut) {m.cut=false;return true;}
        if(m.area) {choose_area(0);return true;}
        return false;
    }
    if(mode==ModeGround) {if(m.tool!=ToolNone) {m.tool=ToolNone;return true;}if(!ground_edit::picked.cells.empty()) {ground_edit::unpick();++map_rev;return true;}return false;}
    if(m.tab==TabSearch && search_escape())return true;   // map1224-85
    if(m.tab==TabPreset && (m.p_report || m.p_other || !m.p_file.empty())) {if(m.p_report)m.p_report=false;else if(m.p_other)m.p_other=false;else m.p_file.clear();return true;}
    if((m.tab==TabForce && (m.force_mode || m.force_open)) || (m.tab==TabPolicy && (m.policy || m.policy_fx || m.force_pick)) || m.treasure_give || m.treasure_trait || m.trait || m.tactic || m.treasure || m.geo || m.province_city || m.post_fx_trait || m.post_fx_post || m.face_slot)return false;
    m.base_mode=1;set_tab(m.back_tab);return true;
}
static void hide_screen() {   // the session ends, or the old panel is on
    for(unsigned i=0;i<SurfCount;++i)hide_surface(i);
    scenery::forget();map_draw::clear();place_states.clear();dead_list.clear();home_list.clear();name_list.clear();dead_key=asked_key=0;
    InterlockedExchange(&panel_off,0);recent::list.clear();recent::seen.clear();recent::primed=false;made_now.clear();
}
static void screen_frame(const sedit::World &w,unsigned hex,ULONGLONG now) {
    if(m.chip_edit && m.text_field!=TfNum)m.chip_edit=0;
    if(!have_raster)return;
    const unsigned faces_had=faces_read::arrived;faces_read::collect();table_dragging();places_leave();
    if(m.page==5 && m.person>=0 && faces_had!=faces_read::arrived)++rev;   // te1223: 인물 shows faces in the panel itself
    InterlockedExchange(&panel_off,(m.home && !session::blocked) || fit_view_on()?1:0);recent::follow(w,now);
    check_places(w);scenery::follow(w);
    screen_surfaces(w,hex,now);
    update_overlay(w,hex);
    update_chips(w,hex);
}
