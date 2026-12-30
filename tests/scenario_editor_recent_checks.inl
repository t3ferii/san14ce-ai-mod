// 최근 편집 칸, 찾기 칸, 처음 화면 (edui1227). Included in namespace screen of scenario_editor_panel_harness.cpp after scenario_editor_officer_checks.inl.
static constexpr unsigned FindBoxHot=(static_cast<unsigned>(TfSearch)<<8)|LFind;
static void drag_onto(unsigned id,unsigned arg,unsigned hex,ULONGLONG &now) {   // from a picture onto the map
    POINT p{};if(!find_hot(id,arg,p)) {miss("nothing to drag",static_cast<long long>(id)<<16|arg);return;}
    mouse(WM_MOUSEMOVE,p);mouse(WM_LBUTTONDOWN,p);edit_frame(now);over_map(hex);edit_frame(now+=20);edit_frame(now+=20);mouse(WM_LBUTTONUP,on_screen(hex));settle(now+=10000);
}
static void recent_checks(const std::wstring &dir,ULONGLONG &now) {
    const sedit::World w=game_world();const size_t steps=edit::undo.size();
    go_home();m.home=false;recent::list.clear();recent::primed=false;++rev;settle(now+=10000);if(!recent::list.empty() || surfaces[SurfRecent].rev)miss("nothing was edited yet",static_cast<long long>(recent::list.size()));
    std::vector<unsigned> who;sedit::each_person(w,[&](unsigned n,uint8_t *p) {if(who.size()<12 && sedit::field<uint8_t>(p,sedit::off::PersonStatus)==sedit::StPlain && place_of(w,p))who.push_back(n);});if(who.size()<12) {miss("twelve officers",static_cast<long long>(who.size()));return;}
    const auto turn=[&](unsigned n,unsigned field,int by) {open_person(n);live_person_field(n,field,static_cast<unsigned>(static_cast<int>(sedit::read_person_field(sedit::person_num(w,n),*sedit::person_field(field)))+by));++rev;settle(now+=10000);};
    const auto turn_open=[&](unsigned n,unsigned field,int by) {live_person_field(n,field,static_cast<unsigned>(static_cast<int>(sedit::read_person_field(sedit::person_num(w,n),*sedit::person_field(field)))+by));++rev;settle(now+=10000);};
    const auto tile=[&](unsigned about) {for(size_t i=0;i<recent::list.size();++i)if(recent::list[i].about==about)return static_cast<int>(i);return -1;};
    // one tile for one thing: new ones on the left, one that is there keeps its place
    turn(who[0],sedit::FieldStat,-1);turn(who[1],sedit::FieldStat+1,-1);turn(who[0],sedit::FieldStat+2,-1);
    if(recent::list.size()!=2 || tile(about_of(AbPerson,who[0]))!=1 || tile(about_of(AbPerson,who[1]))!=0)miss("a tile keeps its place",static_cast<long long>(recent::list.size()));
    if(recent::list.size()==2 && recent::list[1].what.find(L"지력")!=0)miss("what was changed last",static_cast<long long>(recent::list[1].what.size()));
    if(!surfaces[SurfRecent].rev)miss("the strip shows");
    // undone: the words of the change before, then the tile goes
    undo_last();++rev;settle(now+=10000);{const int i=tile(about_of(AbPerson,who[0]));if(i<0 || recent::list[static_cast<size_t>(i)].what.find(L"통솔")!=0)miss("되돌리기 shows the change before",i);}
    undo_last();++rev;settle(now+=10000);if(tile(about_of(AbPerson,who[1]))>=0 || recent::list.size()!=1)miss("nothing is left of it: the tile goes",static_cast<long long>(recent::list.size()));
    // more than ten: the one untouched for the longest goes, not the one at the end
    for(unsigned k=2;k<11;++k)turn(who[k],sedit::FieldStat,-1);turn(who[0],sedit::FieldStat+1,-1);if(recent::list.size()!=10)miss("ten tiles",static_cast<long long>(recent::list.size()));turn(who[11],sedit::FieldStat,-1);
    if(recent::list.size()!=10 || tile(about_of(AbPerson,who[0]))<0 || tile(about_of(AbPerson,who[2]))>=0)miss("the oldest one goes",tile(about_of(AbPerson,who[2])));
    go_home();++rev;settle(now+=10000);if(!m.home || !surfaces[SurfHome].rev || !panel_off)miss("the first screen",m.home);shot(dir,L"130_home");
    // a tile opens the same card on the same row
    click(HHomeCard,7,now+=10000);if(m.home || surfaces[SurfHome].rev || panel_off)miss("바로 지도로",m.home);
    {open_person(who[5]);m.page=4;++rev;settle(now+=10000);turn_open(who[5],sedit::FieldStat+3,-1);go_home();m.home=false;++rev;settle(now+=10000);
     const int i=tile(about_of(AbPerson,who[5]));if(i<0)miss("his tile");else {{POINT at{};if(find_hot(HRecent,static_cast<unsigned>(i),at)) {mouse(WM_MOUSEMOVE,at);settle(now+=10000);}}shot(dir,L"131_recent_hover");click(HRecent,static_cast<unsigned>(i),now+=10000);if(m.person!=static_cast<int>(who[5]) || m.page!=4)miss("the same row is open again",m.person*10+static_cast<int>(m.page));shot(dir,L"132_recent");}}
    // review1228: in the table a tile chooses that one officer, whoever is chosen behind a filter
    {click(HAct,ActTable,now+=10000);if(m.t_kind)click(HAct,ActKindOfficers,now+=10000);table_clear();const std::wstring only=person_name(w,who[5]);for(const unsigned n:{who[1],who[2],who[3]})table_mark(n,true);++m.t_sel_serial;search[LTable]=only;++rev;settle(now+=10000);
     const int i=tile(about_of(AbPerson,who[5]));if(table_row_of(who[1])>=0 || i<0)miss("a filter hides them",i);else {click(HRecent,static_cast<unsigned>(i),now+=10000);if(m.t_count!=1 || m.person!=static_cast<int>(who[5]))miss("only he is chosen",m.t_count);}
     search[LTable].clear();table_clear();++m.t_sel_serial;++rev;settle(now+=10000);click(HAct,ActTable,now+=10000);}
    // cities, towns, forces, traits and the ground have tiles as well
    while(edit::undo.size()>steps)undo_last();++rev;settle(now+=10000);if(!recent::list.empty())miss("everything undone: no tile",static_cast<long long>(recent::list.size()));
    choose_base(5);{const uint32_t gold=sedit::read_base_field(w,5,sedit::BaseFieldGold);live_tail(sedit::Op{sedit::OpKind::BaseFieldSet,5,sedit::BaseFieldGold,gold==4321?4322u:4321u});}++rev;settle(now+=10000);if(tile(about_of(AbBase,5))!=0)miss("a city",static_cast<long long>(recent::list.size()));
    {unsigned town=0;for(unsigned a=1;a<=sedit::MaxArea && !town;++a)if(sedit::area_at(w,a) && sedit::area_kind_now(w,a)==sedit::TerrainTown)town=a;if(town) {set_area_field(town,1,sedit::read_area_field(w,town,1)==77?78u:77u);++rev;settle(now+=10000);const int i=tile(about_of(AbArea,town));if(i!=0)miss("a town",i);else {click(HRecent,0,now+=10000);if(m.place_sel!=town)miss("the card of the town opens",m.place_sel);}}}
    {unsigned cell=0;for(unsigned k=0;k<400 && !cell;++k) {const unsigned c=centre[12]+300+k;if(c>=sedit::HexCount)break;const unsigned ground=sedit::field<uint8_t>(sedit::hex_at(w,c),sedit::off::HexTerrain),g=ground==2?3u:2u;
        begin_stroke();unsigned no=0;if(sedit::paintable_terrain(ground) && live_cell(sedit::Op{sedit::OpKind::Terrain,c,g,0},&edit::undo.back().cells,no,false)) {cell=c;++edit::dirty;}end_stroke();}}
    ++rev;settle(now+=10000);if(recent::list.empty() || recent::list[0].about!=about_of(AbState,static_cast<unsigned>(sedit::OpKind::Terrain)))miss("the ground",static_cast<long long>(recent::list.size()));
    if(!recent::list.empty()) {click(HRecent,0,now+=10000);if(ui_mode()!=ModeGround)miss("the ground opens",ui_mode());}
    shot(dir,L"133_recent_kinds");
    // kept with the scenario's file
    {const std::vector<recent::One> had=recent::list;const std::wstring file=session::file;session::file=L"재설계시험.s14scn";recent::store();recent::list.clear();recent::primed=false;++rev;settle(now+=10000);
     if(recent::list.size()!=had.size())miss("the tiles are there again",static_cast<long long>(recent::list.size()));else for(size_t i=0;i<had.size();++i)if(recent::list[i].about!=had[i].about || recent::list[i].what!=had[i].what)miss("in the same order, with the same words",static_cast<long long>(i));
     recent::list.clear();recent::store();session::file=file;recent::primed=false;++rev;settle(now+=10000);}
    // an officer from his tile onto a city
    while(edit::undo.size()>steps)undo_last();++rev;settle(now+=10000);turn(who[0],sedit::FieldStat,-1);go_home();m.home=false;++rev;look(centre[7],46);settle(now+=10000);
    {const int i=tile(about_of(AbPerson,who[0]));if(i<0)miss("the tile to drag");else {drag_onto(HRecent,static_cast<unsigned>(i),centre[7],now);if(place_of(w,sedit::person_num(w,who[0]))!=7)miss("dragged into the city",place_of(w,sedit::person_num(w,who[0])));}}
    while(edit::undo.size()>steps)undo_last();++rev;settle(now+=10000);
    // 찾기: everything by its name, the answers under the box
    const auto ask=[&](const std::wstring &t) {click(HName,FindBoxHot,now+=10000);m.text=t;m.caret=t.size();++rev;settle(now+=10000);};const auto row=[&](int v) {const std::vector<int> &all=row_values[LFind];const auto it=std::find(all.begin(),all.end(),v);return it==all.end()?-1:static_cast<int>(it-all.begin());};
    const auto go=[&](int v,const char *what) {const int i=row(v);if(i<0) {miss(what,v);return;}reveal[LFind]=v;++rev;settle(now+=10000);click(HRow,(LFind<<16)|static_cast<unsigned>(i),now+=10000);if(m.hits)miss("the answers close",v);};
    ask(person_name(w,who[3]));shot(dir,L"134_hits");go(static_cast<int>(who[3]),"the officer");if(m.person!=static_cast<int>(who[3]))miss("his card",m.person);
    if(search[LFind]!=person_name(w,who[3]))miss("what was asked stays in the box");click(HClear,LFind,now+=10000);if(!search[LFind].empty())miss("× empties the box");
    {const std::wstring t=table_name(w,sedit::off::TraitTable,5,sedit::MaxTrait);ask(t);go(FindTrait|5,"the trait");if(m.tab!=TabTrait || m.trait!=5)miss("the trait's page",m.trait);}
    {unsigned f=0;for(unsigned k=1;k<=sedit::MaxForce && !f;++k)if(sedit::force_alive(w,k))f=k;ask(force_name(w,f));shot(dir,L"135_hits_force");go(FindForce|static_cast<int>(f),"the force");if(m.tab!=TabForce || m.force_a!=static_cast<int>(f) || !m.force_open)miss("the force's page",m.force_a);}
    {unsigned t=0;for(unsigned k=1;k<=sedit::MaxTreasure && !t;++k)if(sedit::treasure_at(w,k) && !sedit::treasure_name(w,k).empty())t=k;if(t) {ask(sedit::treasure_name(w,t));go(FindItem|static_cast<int>(t),"the treasure");if(m.tab!=TabTreasure || m.treasure!=t)miss("the treasure's page",m.treasure);}}
    {   // edui1228: a formation, by the name it has now and by the one it had; a ship; one that was searched while a page stood open there
        const size_t at=edit::undo.size();const std::wstring first=ship_name(w,3);text_done(sedit::TextShipName,3,L"기러기떼");{const auto named=[&](unsigned n,const wchar_t *kind) {for(const Change &c:changes(w))if(c.what==ship_name(w,n)+kind)return true;return false;};if(!named(3,L" · 진형 이름"))miss("고친 곳 calls it a formation",3);text_done(sedit::TextShipName,12,L"큰배");if(!named(12,L" · 배 이름"))miss("고친 곳 calls it a ship",12);undo_last();}for(const std::wstring &t:{std::wstring(L"기러기떼"),first}) {ask(t);go(FindForm|3,"the formation");if(m.tab!=TabFormation || m.formation!=3)miss("the formation's page",m.formation);}
        form_open(OvStart);ask(ship_name(w,12));go(FindForm|12,"the ship");if(m.formation!=12 || m.form_over || !form_items.size())miss("the ship's page",m.formation);shot(dir,L"135_hits_ship");while(edit::undo.size()>at)undo_last();
    }
    ask(L"없는이름없는이름");shot(dir,L"136_hits_none");if(!row_values[LFind].empty())miss("nothing is found",static_cast<long long>(row_values[LFind].size()));push(EvNameCommit,VK_RETURN);settle(now+=10000);if(!m.hits)miss("the box stays open when nothing was found");
    ask(L"");shot(dir,L"137_hits_empty");click_map(centre[5],now+=10000);if(m.hits || surfaces[SurfHits].rev)miss("a press on the map closes the answers",m.hits);
    ask(L"장");{const int had=scroll[LFind];if(row_values[LFind].size()<15)miss("many answers",static_cast<long long>(row_values[LFind].size()));else {drag_hot(HBar,LFind,0,600,now);if(scroll[LFind]<=had || scroll[LFind]!=bars[LFind].count-bars[LFind].visible)miss("the golden bar is dragged to its end",scroll[LFind]);}}push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.hits)miss("Esc closes the answers");
    // the first screen: every card opens its page, the map and the buttons at the top close it
    end_text(true);search[LFind].clear();
    for(unsigned i=0;i<6;++i) {set_tab(TabBase);home_open();++rev;settle(now+=10000);click(HHomeCard,i,now+=10000);const bool ok=i==0?m.copy_pick==CopyNewPerson:i==1?m.people_all && ui_mode()==ModeOfficers:i==2?ui_mode()==ModeOfficers && !m.people_all:i==3?ui_mode()==ModeGround:i==4?m.tab==TabForce:m.tab==TabTrait;if(m.home || !ok)miss("a card of the first screen",i);if(i==0) {click(HAct,ActCopyClose,now+=10000);}}
    set_tab(TabBase);click(HAct,ActFirst,now+=10000);if(!m.home)miss("처음 화면",m.home);look(centre[5]+12,46);settle(now+=10000);click_map(centre[5],now+=10000);if(m.home || m.base_detail!=5)miss("a city pressed on the map",m.base_detail);
    click(HAct,ActFirst,now+=10000);click(HTab,TabArea,now+=10000);if(m.home || ui_mode()!=ModeArea)miss("영역 closes it",ui_mode());click(HAct,ActFirst,now+=10000);push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.home)miss("Esc closes it");
    while(edit::undo.size()>steps)undo_last();set_tab(TabBase);choose_base(0);++rev;settle(now+=10000);
}
