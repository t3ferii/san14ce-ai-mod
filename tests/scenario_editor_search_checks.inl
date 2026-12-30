// map1224-85 탐색 pressed through the screen (included in namespace screen of scenario_editor_panel_harness.cpp): 명승지, 숨은 보물, 전법서. For each: a row,
// 지도에서 자리 고르기, land that cannot take it (and why), land that can, one 되돌리기, 원래대로, the file; the marks in the cells; the names on the map.
constexpr unsigned LostArea=200;   // an area without land (make_map puts a treasure and a book there)
static void search_world() {   // make_map: what can be found on this small map; the last ten 명승지 stand where nobody goes
    using namespace sedit;const World w{fake.root.data(),nullptr};
    static const wchar_t *const names[10]={L"태산",L"거용관",L"낙수교",L"화타암",L"단계",L"오장원",L"황학루",L"공묘",L"도강언",L"석림"};
    for(unsigned k=1;k<=MaxScenic;++k) {
        uint8_t *s=scenic_at(w,k)?scenic_at(w,k):fake.make(ScenicTable,k,0x78);memset(s+0x10,0,0x68);
        put_name(s,ScenicNameAt,(names[k%10]+std::to_wstring(k)).c_str(),18);put_name(s,ScenicReading,names[k%10],18);
        s[ScenicLook]=static_cast<uint8_t>(1+k%ScenicLooks);s[ScenicState]=static_cast<uint8_t>(k%10==0?3:k%3==0?2:0);s[ScenicPicture]=static_cast<uint8_t>(1+k%ScenicPictures);
        unsigned cell=k+3;   // the top row belongs to nobody
        if(k<=90)for(unsigned h:hex_disc(centre[1+(k-1)%Places],4))if(scenic_place_ok(w,h,k) && cell_area(w,h)==1+(k-1)%Places && hex_distance(h,centre[1+(k-1)%Places])>2)cell=h;
        field<uint16_t>(s,ScenicCell)=static_cast<uint16_t>(cell);
    }
    for(unsigned k=1;k<=MaxHiddenBook;++k)if(uint8_t *b=book_at(w,k))for(unsigned i=0;i<BookPlaces;++i) {b[BookThere+i]=1;field<uint16_t>(b,BookArea+i*2)=static_cast<uint16_t>(k>26?0:k==3 && i==2?LostArea:1+(k*7+i*5)%Places);}
    for(unsigned t=1;t<=151;++t)if(uint8_t *o=treasure_at(w,t))if(o[off::TreasureState]==2)field<uint16_t>(o,off::TreasureLocation)=static_cast<uint16_t>(t==5?LostArea:1+t%8);
    scenic_marks(w);scenery::forget();
}
static std::vector<uint8_t> search_bytes() {
    using namespace sedit;const World w=game_world();std::vector<uint8_t> out;const auto add=[&](uint8_t *o,size_t n) {if(o)out.insert(out.end(),o,o+n);};
    for(unsigned k=1;k<=MaxScenic;++k)add(scenic_at(w,k),0x64);
    for(unsigned k=1;k<=MaxHiddenBook;++k)add(book_at(w,k),0x50);
    for(unsigned t=1;t<=MaxTreasure;++t)add(treasure_at(w,t),0x60);
    for(unsigned h=0;h<HexCount;++h)out.push_back(field<uint8_t>(hex_at(w,h),HexScenic));
    return out;
}
// map1225-6: all kinds on the map, a line of a mark and a row of a list dragged onto land, onto a castle, let go where they were; the right button; an officer's own page
static bool line_of(unsigned kind,unsigned id,unsigned &arg) {   // the line of a mark that stands for it, on the screen now
    const sedit::World w=game_world();
    for(const Spot &s:search_spots(w))for(size_t i=0;i<s.rows.size();++i)if(s.rows[i].kind==kind && s.rows[i].id==id)for(const map_draw::ChipRect &r:map_draw::chip_rects)if(r.key==(PlSpot|s.id)) {arg=(s.id<<8)|static_cast<unsigned>(i);return true;}
    return false;
}
static bool drag_to(unsigned id,unsigned arg,unsigned hex,ULONGLONG &now,const wchar_t *badge=nullptr) {   // press it, go to the land, let go
    POINT at{};if(!find_hot(id,arg,at)) {miss("nothing to drag",static_cast<long long>(id)<<16|arg);return false;}
    mouse(WM_MOUSEMOVE,at);mouse(WM_LBUTTONDOWN,at);edit_frame(now+=1000);if(!m.carry.on)miss("a press takes it up",arg);
    over_map(hex);edit_frame(now+=1000);if(badge) {uint32_t tint=0;const std::wstring says=badge_label(game_world(),tint);if(says.find(badge)==std::wstring::npos) {miss("the words beside the cursor",hex);session::message=says;tell();}}
    mouse(WM_LBUTTONUP,on_screen(hex));settle(now+=10000);if(m.carry.on)miss("letting go puts it down",arg);
    return true;
}
static void drag_checks(const std::wstring &dir,ULONGLONG &now,const std::vector<uint8_t> &clean) {
    const sedit::World w=game_world();const size_t steps=edit::undo.size();
    const auto undo_to=[&](size_t n) {while(edit::undo.size()>n)undo_last();settle(now+=10000);};
    const auto said=[&](const wchar_t *t) {return session::message.find(t)!=std::wstring::npos;};
    const auto one_step=[&](const char *what) {if(edit::undo.size()!=steps+1)miss(what,static_cast<long long>(edit::undo.size()-steps));};
    const auto all=[&]{for(int i=0;i<4 && (search_open() || m.found_area || m.held_at || m.put_here || m.hide_to);++i) {push(EvKey,VK_ESCAPE);settle(now+=10000);}click(HAct,ActSearchAll,now+=10000);if(!m.search_all || search_open() || m.found_area)miss("모두",m.search);};   // the list of all of them, the way back a player has
    shot(dir,L"90a_all");
    {size_t want=0;for(unsigned k=0;k<SearchKinds;++k)want+=found_rows(w,k,true).size();if(row_values[LFound].size()!=want)miss("a row for everything",static_cast<long long>(row_values[LFound].size()));}
    // what is on the marks and what the lists say is the same
    {std::set<std::pair<unsigned,unsigned>> seen;unsigned more=0;for(const Spot &s:search_spots(w)) {if(s.rows.size()>SpotRows || s.rows.empty())miss("rows of a mark",static_cast<long long>(s.rows.size()));for(const Found &f:s.rows)if(f.kind<SearchKinds)seen.insert({f.kind,f.id});else if(f.kind==SkMore)more+=f.at;}
     for(unsigned k=1;k<=sedit::MaxTreasure;++k)if(search_reach(w,item_area(w,k)) && !seen.count({SkItem,k}) && !more)miss("a treasure without a mark",k);}
    // a 명승지: from its mark to other land
    unsigned scenic=0,arg=0;for(unsigned k=1;k<=90 && !scenic;++k) {look(sedit::scenic_cell(w,k),46);settle(now+=10000);if(line_of(SkScenic,k,arg))scenic=k;}
    if(!scenic) {miss("a 명승지 on the screen");return;}
    const unsigned home=sedit::scenic_cell(w,scenic),area=sedit::cell_area(w,home);unsigned good=0;for(const unsigned h:sedit::hex_disc(home,3))if(h!=home && sedit::scenic_place_ok(w,h,scenic) && h!=centre[area])good=h;
    drag_to(HLabel,arg,good,now,L"놓기");if(sedit::scenic_cell(w,scenic)!=good || m.scenic!=scenic) {miss("dragged to other land",sedit::scenic_cell(w,scenic));tell();}one_step("one step for a drag");shot(dir,L"90b_dragged");
    undo_to(steps);if(search_bytes()!=clean)miss("되돌리기 of a drag");
    look(home,46);settle(now+=10000);if(line_of(SkScenic,scenic,arg)) {drag_to(HLabel,arg,centre[area],now,L"둘 수 없음");if(sedit::scenic_cell(w,scenic)!=home || !said(L"놓을 수 없습니다") || edit::undo.size()!=steps) {miss("not on a city",sedit::scenic_cell(w,scenic));tell();}}
    open_found(SkScenic,0);settle(now+=10000);if(line_of(SkScenic,scenic,arg)) {click(HLabel,arg,now+=10000);if(m.scenic!=scenic || m.search!=SkScenic || edit::undo.size()!=steps)miss("let go where it was = open",m.scenic);}
    click(HAct,ActSearchBack,now+=10000);if(search_open() || !m.search_all)miss("목록 goes back to all of them",m.search);
    // a treasure: to other land, then onto a castle
    unsigned item=0,from=0;for(unsigned k=1;k<=sedit::MaxTreasure && !item;++k)if(const unsigned a=item_area(w,k))if(a<=Places && sedit::treasure_movable(w,k)) {look(centre[a],46);settle(now+=10000);if(line_of(SkItem,k,arg)) {item=k;from=a;}}
    if(!item) {miss("a treasure on the screen");return;}
    unsigned castle=0;for(unsigned b=1;b<=sedit::LastCity && !castle;++b)if(uint8_t *o=sedit::building_at(w,b))if(sedit::base_at(w,b)) {const unsigned h=sedit::field<uint16_t>(o,sedit::off::BuildingCell);if(own_base_cell(h)==b && people_at(w,b).size()>4 && sedit::cell_area(w,h)!=from)castle=b;}
    if(!castle) {miss("a castle with officers");return;}
    const unsigned gate=sedit::field<uint16_t>(sedit::building_at(w,castle),sedit::off::BuildingCell),to=sedit::cell_area(w,gate);unsigned land=0;for(const unsigned h:sedit::hex_disc(gate,4))if(h+2*sedit::MapSide<gate && sedit::cell_area(w,h)==to && !own_base_cell(h) && !sedit::scenic_on(w,h) && put_refusal(w,h,SkItem,item,0).empty())land=h;   // above the castle: its mark hangs below
    if(!land) {miss("land above the castle",gate);return;}
    drag_to(HLabel,arg,land,now,L"숨기기");if(item_area(w,item)!=to || m.hide!=item) {miss("a treasure dragged to other land",item_area(w,item));tell();}one_step("one step for a treasure");shot(dir,L"90c_treasure_moved");keep_ops("treasure moved");undo_to(steps);
    all();reveal[LFound]=found_value({SkItem,item,0});++rev;settle(now+=10000);
    {const std::vector<int> &v=row_values[LFound];const size_t i=static_cast<size_t>(std::find(v.begin(),v.end(),found_value({SkItem,item,0}))-v.begin());if(i<v.size())drag_to(HRow,(LFound<<16)|static_cast<unsigned>(i),gate,now,L"무장에게 주기");else miss("the row of the treasure",item);}
    if(m.hide_to!=castle || edit::undo.size()!=steps) {miss("a castle asks who takes it",m.hide_to);return;}
    shot(dir,L"90d_give");const unsigned who=static_cast<unsigned>(row_values[LItemTo][2])&0xFFFFu;click(HRow,(LItemTo<<16)|2,now+=10000);
    if(item_owner(w,item)!=who || m.hide_to) {miss("the pressed officer has it",item_owner(w,item));tell();}one_step("one step for giving");keep_ops("treasure given");
    // what the officers of the castle have, from the mark; a drag takes it away again
    m.hide=0;m.found_area=0;look(gate,46);settle(now+=10000);if(!line_of(SkHeld,castle,arg))miss("가진 명품 on the mark",castle);else {click(HLabel,arg,now+=10000);if(m.held_at!=castle)miss("it opens what they have",m.held_at);shot(dir,L"90e_held");
        const std::vector<int> &v=row_values[LHeldItem];const size_t i=static_cast<size_t>(std::find(v.begin(),v.end(),static_cast<int>(item))-v.begin());if(i>=v.size())miss("the given treasure is there",item);
        else {drag_to(HRow,(LHeldItem<<16)|static_cast<unsigned>(i),land,now,L"숨기기");if(item_area(w,item)!=to || item_owner(w,item))miss("taken from the officer into the land",item_area(w,item));if(edit::undo.size()!=steps+2)miss("one more step",static_cast<long long>(edit::undo.size()-steps));}}
    undo_to(steps);if(search_bytes()!=clean)miss("the treasures are back");
    // a cancelled question changes nothing; Esc too
    look(centre[from],46);all();if(line_of(SkItem,item,arg)) {drag_to(HLabel,arg,gate,now);if(m.hide_to==castle)click(HAct,ActPutHereStop,now+=10000);if(m.hide_to || edit::undo.size()!=steps)miss("그만두기",m.hide_to);
        look(centre[from],46);all();if(line_of(SkItem,item,arg)) {drag_to(HLabel,arg,gate,now);click(HAct,ActHideHere,now+=10000);if(item_area(w,item)!=to || m.hide_to) {miss("이 땅에 숨기기",item_area(w,item));tell();}undo_to(steps);}}
    // a book: only the place that was dragged
    unsigned book=0;for(unsigned k=1;k<=sedit::MaxHiddenBook && !book;++k)for(unsigned i=0;i<sedit::BookPlaces && !book;++i)if(const unsigned a=sedit::book_area(w,k,i))if(a<=Places && a!=to) {bool there=false;for(unsigned j=0;j<sedit::BookPlaces;++j)there=there || sedit::book_area(w,k,j)==to;if(there)continue;all();look(centre[a],46);click(HAct,ActSearch0+2,now+=10000);if(line_of(SkBook,k,arg))book=k;}
    if(book) {unsigned was[sedit::BookPlaces];for(unsigned i=0;i<sedit::BookPlaces;++i)was[i]=sedit::book_area(w,book,i);drag_to(HLabel,arg,land,now,L"숨기기");unsigned moved=0;for(unsigned i=0;i<sedit::BookPlaces;++i)moved+=sedit::book_area(w,book,i)!=was[i];if(moved!=1 || edit::undo.size()!=steps+1) {miss("one place of the book moves",moved);tell();}undo_to(steps);}else miss("a book on the screen");
    // the land pressed: what is there, and three buttons
    const auto press_land=[&]{all();look(land,46);settle(now+=10000);for(const unsigned h:sedit::hex_disc(land,4)) {unsigned line=0;HotRect spot{};const POINT at=on_screen(h);if(sedit::cell_area(w,h)==to && !sedit::scenic_on(w,h) && !own_base_cell(h) && !chip_at(at.x,at.y,spot,line)) {click_map(h,now+=10000);return;}}miss("land without a mark",to);};   // where a mark lies the mark is pressed
    press_land();if(m.found_area!=to)miss("the pressed land opens",m.found_area);shot(dir,L"90f_land");
    click(HAct,ActMenuHide,now+=10000);if(!m.put_here || m.search!=SkItem || row_values[LHideAll].size()<2) {miss("+ 보물 숨기기",m.put_here);return;}shot(dir,L"90g_choose_treasure");
    {const unsigned id=static_cast<unsigned>(row_values[LHideAll][1]);click(HRow,(LHideAll<<16)|1,now+=10000);if(item_area(w,id)!=to || m.put_here || edit::undo.size()!=steps+1) {miss("the chosen treasure lies there",item_area(w,id));tell();}undo_to(steps);}
    press_land();click(HAct,ActMenuScenic,now+=10000);if(row_values[LScenic].size()<3) {miss("+ 명승지 놓기",m.put_here);return;}{const unsigned id=static_cast<unsigned>(row_values[LScenic][2]);shot(dir,L"90h_choose_scenic");click(HRow,(LScenic<<16)|2,now+=10000);if(sedit::scenic_area(w,id)!=to || edit::undo.size()!=steps+1) {miss("the chosen 명승지 stands there",sedit::scenic_area(w,id));tell();}undo_to(steps);}
    press_land();click(HAct,ActMenuBook,now+=10000);{unsigned i=0;const std::vector<int> v=row_values[LHiddenBook];while(i<v.size() && (book_room(w,static_cast<unsigned>(v[i]))<sedit::BookPlaces || [&]{for(unsigned j=0;j<sedit::BookPlaces;++j)if(sedit::book_area(w,static_cast<unsigned>(v[i]),j)==to)return true;return false;}()))++i;
        if(i<v.size()) {const unsigned id=static_cast<unsigned>(v[i]);reveal[LHiddenBook]=v[i];++rev;settle(now+=10000);click(HRow,(LHiddenBook<<16)|i,now+=10000);if(m.sbook!=id || !m.put_here || edit::undo.size()!=steps)miss("a full book asks which place",m.sbook);shot(dir,L"90i_full_book");click(HAct,ActBookPut0+3,now+=10000);if(sedit::book_area(w,id,3)!=to || m.put_here || edit::undo.size()!=steps+1)miss("the fourth place moves",sedit::book_area(w,id,3));undo_to(steps);}else miss("a full book in the list");}
    // the right button on land, from another page
    set_tab(TabBase);settle(now+=10000);open_map_menu(land,200,200);settle(now+=10000);shot(dir,L"90j_menu");if(m.menu_ground) {click(HAct,ActMenuHide,now+=10000);if(m.tab!=TabSearch || !m.put_here || m.menu_on)miss("the menu goes to the choice",m.tab);click(HAct,ActPutHereStop,now+=10000);}else miss("the menu of land",land);
    set_tab(TabBase);settle(now+=10000);open_map_menu(gate,200,200);settle(now+=10000);if(!m.menu_ground) {click(HAct,ActMenuFound,now+=10000);if(m.menu_page!=3)miss("보물·명승지·전법서 ▶",m.menu_page);shot(dir,L"90k_menu_castle");click(HAct,ActMenuBook,now+=10000);if(m.search!=SkBook || !m.put_here)miss("the castle's land takes a book",m.search);push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.put_here)miss("Esc stops the choice");}else miss("the menu of a castle",gate);
    // the officer's own page
    set_tab(TabBase);open_person(who);m.page=1;settle(now+=10000);shot(dir,L"90l_person");click(HAct,ActGiveItem,now+=10000);if(m.item_pick!=who)miss("+ 명품 주기",m.item_pick);shot(dir,L"90m_person_pick");
    if(row_values[LPersonItem].size()<4) {miss("treasures to give",m.item_pick);return;}{const unsigned id=static_cast<unsigned>(row_values[LPersonItem][3]);click(HRow,(LPersonItem<<16)|3,now+=10000);if(item_owner(w,id)!=who || m.item_pick || edit::undo.size()!=steps+1) {miss("the officer has it",item_owner(w,id));tell();}shot(dir,L"90n_person_has");keep_ops("treasure from the officer");undo_to(steps);}
    close_person();if(search_bytes()!=clean)miss("nothing left of the drags");
    // the bar's own button
    set_tab(TabArea);settle(now+=10000);click(HTab,TabSearch,now+=10000);if(m.tab!=TabSearch || !m.search_all)miss("보물 above the map",m.tab);
}
// map1225-4: 전법, 명승지, 전법서 and the hidden treasures in 집중 편집, the land chosen by its name
static void found_table_checks(const std::wstring &dir,ULONGLONG &now,const std::vector<uint8_t> &clean) {
    const sedit::World w=game_world();const size_t steps=edit::undo.size();
    const auto undo_to=[&](size_t n) {while(edit::undo.size()>n)undo_last();settle(now+=10000);};
    const auto land=[&](unsigned a) {reveal[LLandPick]=static_cast<int>(a);++rev;settle(now+=10000);const std::vector<int> &v=row_values[LLandPick];const size_t i=static_cast<size_t>(std::find(v.begin(),v.end(),static_cast<int>(a))-v.begin());if(!m.land || i>=v.size()) {miss("the land in the list",a);return;}click(HRow,(LLandPick<<16)|static_cast<unsigned>(i),now+=10000);};
    const auto row=[&](unsigned id,unsigned col) {reveal[LTable]=static_cast<int>(id);++rev;settle(now+=10000);click(HCell,(id<<8)|col,now+=10000);};
    if(ui_mode()!=ModeTable)click(HAct,ActTable,now+=10000);
    for(unsigned k=0;k<TkCount;++k) {click(HAct,ActKindOfficers+k,now+=10000);if(m.t_kind!=k || table_rows.empty())miss("a table of the kind",k);for(const TableCol &c:thing_cols())if(k && c.code!=ThPic && !(k==TkPlaces && c.code==PcCheck)) {click(HTSort,c.code,now+=10000);click(HTSort,c.code,now+=10000);}}
    // 전법: a row opens the page, the picture the pictures
    click(HAct,ActKindTactics,now+=10000);shot(dir,L"100_table_tactics");unsigned tactic=0;for(const unsigned id:table_rows)if(cut_shown(id)) {tactic=id;break;}
    if(tactic) {row(tactic,ThName);if(m.tactic!=tactic)miss("a tactic opens",m.tactic);shot(dir,L"101_table_tactic");row(tactic,ThPic);if(!m.look_pick)miss("its picture opens the pictures",m.look_pick);shot(dir,L"102_table_tactic_look");push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.look_pick)miss("Esc",m.tactic);push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.tactic || ui_mode()!=ModeTable)miss("Esc closes the tactic",m.tactic);}else miss("a tactic with a picture");
    // 명승지: moved by the name of the land, known from the start by one press
    click(HAct,ActKindScenic,now+=10000);shot(dir,L"103_table_scenic");const unsigned home=sedit::scenic_cell(w,7);row(7,ThWhere);if(m.scenic!=7 || m.land!=SkScenic+1)miss("있는 땅 opens the lands",m.land);shot(dir,L"104_table_scenic_land");land(12);
    if(sedit::scenic_area(w,7)!=12 || m.land || edit::undo.size()!=steps+1) {miss("the chosen land",sedit::scenic_area(w,7));tell();}shot(dir,L"105_table_scenic_page");keep_ops("scenic by the name of the land");
    const bool found=sedit::scenic_found(w,7);row(7,ThStart);if(sedit::scenic_found(w,7)==found || edit::undo.size()!=steps+2)miss("시작할 때",sedit::scenic_found(w,7));undo_to(steps);if(sedit::scenic_cell(w,7)!=home)miss("되돌리기 in the table",sedit::scenic_cell(w,7));
    row(7,ThName);click(HAct,ActFoundPut,now+=10000);if(ui_mode()!=ModeData || m.tab!=TabSearch || m.scenic!=7 || m.tool!=ToolSearchPut)miss("지도에서 고르기 goes to the map",m.tab);push(EvKey,VK_ESCAPE);settle(now+=10000);
    // by name on the map's page too
    click(HAct,ActLandPick,now+=10000);land(9);if(sedit::scenic_area(w,7)!=9 || edit::undo.size()!=steps+1)miss("by its name beside the map",sedit::scenic_area(w,7));undo_to(steps);
    // 전법서: the place that was pressed
    click(HAct,ActTable,now+=10000);click(HAct,ActKindBooks,now+=10000);shot(dir,L"106_table_books");unsigned to=1;for(;;++to) {bool has=false;for(unsigned i=0;i<sedit::BookPlaces;++i)has=has || sedit::book_area(w,4,i)==to;if(!has)break;}
    unsigned was[sedit::BookPlaces];for(unsigned i=0;i<sedit::BookPlaces;++i)was[i]=sedit::book_area(w,4,i);row(4,ThPlace+2);if(m.land_at!=2 || m.land!=SkBook+1)miss("숨긴 땅 3",m.land_at);land(to);
    for(unsigned i=0;i<sedit::BookPlaces;++i)if(sedit::book_area(w,4,i)!=(i==2?to:was[i]))miss("only the third place moves",i);
    shot(dir,L"107_table_book_page");row(4,ThPlace);land(to);if(sedit::book_area(w,4,0)!=was[0] || !m.land)miss("not twice in one land",sedit::book_area(w,4,0));push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.land)miss("Esc closes the lands",m.land);undo_to(steps);
    // 명품: only what is hidden; the owner's column gives it a land
    click(HAct,ActKindItems,now+=10000);const size_t every=table_rows.size();click(HAct,ActTableHidden,now+=10000);if(table_rows.empty() || table_rows.size()>=every)miss("only the hidden ones",static_cast<long long>(table_rows.size()));for(const unsigned id:table_rows)if(!item_area(w,id)) {miss("not hidden",id);break;}
    shot(dir,L"108_table_hidden");unsigned item=0;for(const unsigned id:table_rows)if(sedit::treasure_movable(w,id)) {item=id;break;}
    row(item,ThWhere);if(!m.treasure_give)miss("the owner's column",m.treasure);shot(dir,L"109_table_item_give");click(HAct,ActItemLand,now+=10000);const unsigned a=item_area(w,item)==11?12u:11u;land(a);if(item_area(w,item)!=a || m.treasure_give || edit::undo.size()!=steps+1) {miss("땅에 숨기기",item_area(w,item));tell();}keep_ops("treasure hidden by the name of the land");undo_to(steps);
    if(search_bytes()!=clean)miss("nothing left of the table");set_tab(TabBase);settle(now+=10000);
}
// edui1227-34: the way of a save through the DLL's own functions. hook_save writes the file beside it, hook_load reads that file, and then the original goes over every
// officer (226DB0, as the machine code has it: 226FA0..2272D7, also at every turn). A save of the original after it has the original's switches again.
static void original_clean(const sedit::World &w,unsigned limit) {
    using namespace sedit;
    each_person(w,[&](unsigned n,uint8_t *p) {
        std::set<uint32_t> seen;unsigned filled=0;bool all=false;
        for(const uint32_t id:stored_trait_row(p))if(uint8_t *t=id?trait_at(w,id):nullptr)all=++filled>limit || !seen.insert(id).second || (!keeps_locked_traits(n) && !(field<uint8_t>(t,off::TraitFlags)&TraitOpen)) || all;
        if(all)for(unsigned k=0;k<TraitSlots;++k)field<uint16_t>(p,off::PersonTraits+k*2)=0;
        if(keeps_locked_tactics(n))return;
        bool shut=false;for(unsigned k=0;k<TacticSlots;++k)if(const unsigned id=p[PersonTactics+k])if(uint8_t *t=tactic_at(w,id))shut=shut || (!read_tactic_field(t,TacticFieldUsable) && !in_a_book(w,id));
        if(shut)memset(p+PersonTactics,1,TacticSlots);   // the bytes alone: the game knows nothing of the numbers past 200 (traits1227-9)
    });
}
static void check_save_round() {
    using namespace sedit;const World w=game_world();const EditSet kept=edit::current;auto undo=std::move(edit::undo);edit::undo.clear();const LoadFn was_load=next_load,was_save=next_save;fixdefs::restore();
    std::vector<uint8_t> flags;for(unsigned id=1;id<=MaxTrait;++id)if(uint8_t *t=trait_at(w,id)) {uint8_t &f=field<uint8_t>(t,off::TraitFlags);flags.push_back(f);f=id==159?uint8_t(2):uint8_t(TraitOpen|2);}
    for(unsigned id=1;id<=MaxTactic;++id)if(uint8_t *t=tactic_at(w,id)) {uint8_t &f=field<uint8_t>(t,off::TacticFlags);flags.push_back(f);f=id==131?uint8_t(1):uint8_t(3);}
    const uint8_t &trait=field<uint8_t>(trait_at(w,159),off::TraitFlags),&tactic=field<uint8_t>(tactic_at(w,131),off::TacticFlags);
    unsigned who=0,twice=0;each_person(w,[&](unsigned n,uint8_t *) {if(n<4000 && person_field_allowed(w,n,FieldTrait)) {if(!who)who=n;else if(!twice)twice=n;}});if(!twice) {miss("two officers for the save");return;}
    const auto people=[&](const std::vector<uint8_t> *from) {   // what a save has of them
        std::vector<uint8_t> v;size_t at=0;each_person(w,[&](unsigned,uint8_t *p) {for(unsigned k=0;k<TraitSlots*2+TacticSlots;++k) {uint8_t &b=k<TraitSlots*2?p[off::PersonTraits+k]:p[0x130+k-TraitSlots*2];if(from)b=(*from)[at++];v.push_back(b);}});return v;
    };
    const std::vector<uint8_t> before=people(nullptr);for(const unsigned n:{who,twice})for(unsigned k=0;k<TraitSlots;++k)field<uint16_t>(person_num(w,n),off::PersonTraits+k*2)=0;
    const std::vector<uint8_t> plain=people(nullptr);
    std::string path[2]={"C:\\Users\\x\\Documents\\save_round_ours.s14","C:\\Users\\x\\Documents\\save_round_plain.s14"};std::vector<uint8_t> around[2];
    for(unsigned i=0;i<2;++i) {around[i].assign(0x100,0);*reinterpret_cast<const char **>(&around[i][0x50])=path[i].c_str();*reinterpret_cast<uint64_t *>(&around[i][0x60])=path[i].size();*reinterpret_cast<uint64_t *>(&around[i][0x68])=path[i].size();}
    next_save=[](uint8_t *,int,const char *) {return 0;};next_load=[](uint8_t *,int,const char *) {return 0;};
    const auto has=[&](unsigned n,unsigned id) {const TraitRow r=trait_row(person_num(w,n));return static_cast<unsigned>(std::count(r.begin(),r.end(),id));};
    const auto knows=[&](unsigned n,unsigned id) {unsigned c=0;for(unsigned k=0;k<TacticSlots;++k)c+=read_person_field(person_num(w,n),*person_field(FieldTactic+k))==static_cast<int>(id);return c;};
    edit::reset_current(3);edit::current.ops={{OpKind::PersonFieldSet,who,FieldTrait,7},{OpKind::PersonFieldSet,who,FieldTrait+1,159},{OpKind::PersonFieldSet,who,FieldTactic+9,131},{OpKind::PersonFieldSet,twice,FieldTrait,8},{OpKind::PersonFieldSet,twice,FieldTrait+4,8}};
    for(const Op &o:edit::current.ops)if(!apply_person_field(w,o))miss("the mock officer takes it",o.b);
    const std::vector<uint8_t> given=people(nullptr);original_clean(w,9);if(has(who,7) || has(who,159) || knows(who,131) || has(twice,8))miss("226DB0 takes it all without the opening (the rule itself)");
    people(&given);fixdefs::apply(w,edit::current);original_clean(w,9);if(!has(who,7) || !has(who,159) || knows(who,131)!=1 || has(twice,8)!=1)miss("a new game",has(who,159)*100+knows(who,131)*10+has(twice,8));
    const std::vector<uint8_t> saved=people(nullptr);hook_save(around[0].data(),0,nullptr);
    people(&plain);hook_load(around[1].data(),0,nullptr);if(trait!=2 || tactic!=1 || !edit::current.ops.empty())miss("a save of the original: its own switches",trait*100+tactic);original_clean(w,9);if(people(nullptr)!=plain)miss("nobody there loses anything");
    people(&saved);hook_load(around[0].data(),0,nullptr);if(edit::current.ops.size()!=5)miss("the file beside the save",static_cast<long long>(edit::current.ops.size()));if(trait!=(TraitOpen|2) || tactic!=3)miss("open again after the load",trait*100+tactic);
    for(unsigned turn=0;turn<3;++turn)original_clean(w,9);if(people(nullptr)!=saved)miss("what he had is what he has after the load and three turns",has(who,159)*100+knows(who,131)*10+has(twice,8));
    people(&plain);hook_load(around[1].data(),0,nullptr);if(trait!=2 || tactic!=1)miss("and the original again",trait*100+tactic);
    unsigned opened_wrong=0;for(unsigned id=1;id<=MaxTrait;++id)if(uint8_t *t=trait_at(w,id))opened_wrong+=field<uint8_t>(t,off::TraitFlags)!=(id==159?2:TraitOpen|2);if(opened_wrong)miss("another switch moved",opened_wrong);
    for(const std::string &p:path)DeleteFileW(marker_path(p).c_str());next_load=was_load;next_save=was_save;people(&before);size_t at=0;
    for(unsigned id=1;id<=MaxTrait;++id)if(uint8_t *t=trait_at(w,id))field<uint8_t>(t,off::TraitFlags)=flags[at++];for(unsigned id=1;id<=MaxTactic;++id)if(uint8_t *t=tactic_at(w,id))field<uint8_t>(t,off::TacticFlags)=flags[at++];
    fixdefs::restore();edit::current=kept;edit::undo=std::move(undo);printf("save round: officers %u and %u, %zu bytes of the officers\n",who,twice,saved.size());
}
#include "scenario_editor_extra_round.inl"   // traits1227
#include "scenario_editor_tactic_round.inl"   // traits1227-9
static void search_checks(const std::wstring &dir,ULONGLONG &now) {
    keep_ops(nullptr);
    using sedit::OpKind;const sedit::World w=game_world();
    check_scenic_rounds();
    origin::take(w);settle(now+=1000);const std::vector<uint8_t> clean=search_bytes();const size_t steps=edit::undo.size(),ops=edit::current.ops.size();
    found_table_checks(dir,now,clean);if(edit::current.ops.size()!=ops)miss("the table left edits",static_cast<long long>(edit::current.ops.size()));
    const auto pick=[&](unsigned list,int value) {
        const std::vector<int> &v=row_values[list];size_t i=0;while(i<v.size() && v[i]!=value)++i;if(i==v.size()) {miss("a row of the list",static_cast<long long>(list)<<16|value);return;}
        reveal[list]=value;++rev;settle(now+=10000);click(HRow,(list<<16)|static_cast<unsigned>(i),now+=10000);
    };
    const auto undo_to=[&](size_t n) {while(edit::undo.size()>n)undo_last();settle(now+=10000);};
    const auto said=[&](const wchar_t *t) {return session::message.find(t)!=std::wstring::npos;};
    const auto same_after_file=[&](const char *what) {
        sedit::EditSet in;unsigned skipped=0;const sedit::EditSet out=edit::current;
        if(!sedit::parse(sedit::serialize(out),in,&skipped) || skipped || in.ops.size()!=out.ops.size()) {miss(what,skipped);return;}
        for(size_t i=0;i<out.ops.size();++i) {const sedit::Op &a=out.ops[i],&b=in.ops[i];if(a.kind!=b.kind || a.a!=b.a || a.b!=b.b || (a.kind==OpKind::Text?sedit::text_of(a.c)!=sedit::text_of(b.c):a.c!=b.c)) {miss(what,static_cast<long long>(i));return;}}
    };
    const auto marks_ok=[&](const char *what) {
        for(unsigned h=0;h<sedit::HexCount;++h) {const unsigned have=sedit::field<uint8_t>(sedit::hex_at(w,h),sedit::HexScenic),want=sedit::cell_area(w,h)?sedit::scenic_on(w,h):0u;if(have!=want) {miss(what,h);return;}}
    };
    const auto put_on=[&](unsigned hex) {look(hex,46);settle(now+=1000);click_map(hex,now+=10000);};
    // the page, the way a player comes to it
    if(!m.more_on)click(HAct,ActMore,now+=10000);
    {unsigned i=0;while(i<DataPages && data_pages[i].tab!=TabSearch)++i;click(HMore,i,now+=10000);}
    click(HAct,ActMore,now+=10000);look(centre[12],46);settle(now+=10000);
    if(m.tab!=TabSearch || !m.search_all || ui_mode()!=ModeData)miss("자료 → 보물·명승지",m.tab);
    drag_checks(dir,now,clean);
    click(HAct,ActSearch0,now+=10000);if(m.search!=SkScenic || m.search_all)miss("명승지 alone",m.search);
    shot(dir,L"90_search_scenic");
    if(row_values[LScenic].size()!=sedit::MaxScenic)miss("a row for every 명승지",static_cast<long long>(row_values[LScenic].size()));
    if(label_count()!=90)miss("a name on the map for every one that can be found",static_cast<long long>(label_count()));
    // what nobody can find: one button, one step
    click(HAct,ActSearchRescue,now+=10000);
    for(unsigned k=1;k<=sedit::MaxScenic;++k)if(!sedit::scenic_area(w,k) || !sedit::scenic_place_ok(w,sedit::scenic_cell(w,k),k)) {miss("every 명승지 has land",k);break;}
    if(edit::undo.size()!=steps+1 || label_count()!=sedit::MaxScenic)miss("one step for all of them",static_cast<long long>(label_count()));
    marks_ok("the cells know what stands on them");{POINT at{};if(find_hot(HAct,ActSearchRescue,at))miss("nothing left to move");}
    undo_to(steps);if(search_bytes()!=clean)miss("되돌리기 puts them all back");
    // one 명승지
    pick(LScenic,7);if(m.scenic!=7)miss("a row opens",m.scenic);const unsigned home=sedit::scenic_cell(w,7);
    shot(dir,L"91_scenic");
    click(HAct,ActFoundPut,now+=10000);if(m.tool!=ToolSearchPut)miss("자리 고르기",m.tool);
    over_map(centre[5]);settle(now+=1000);shot(dir,L"92_scenic_pick");
    put_on(centre[5]);if(sedit::scenic_cell(w,7)!=home || m.tool!=ToolSearchPut || !said(L"놓을 수 없습니다")) {miss("not on a city",sedit::scenic_cell(w,7));tell();}
    put_on(sedit::scenic_cell(w,9));if(sedit::scenic_cell(w,7)!=home || !said(L"이미")) {miss("not on another one",sedit::scenic_cell(w,7));tell();}
    {unsigned sea=0,wall=0;for(unsigned h:sedit::hex_disc(centre[14],6)) {const unsigned t=sedit::cell_terrain(w,h);if(sedit::impassable_terrain(t))wall=h;}
     for(unsigned h=centre[1];h>sedit::MapSide && !sea;h-=sedit::MapSide)if(!sedit::cell_area(w,h) && !sedit::impassable_terrain(sedit::cell_terrain(w,h)))sea=h;
     if(wall) {put_on(wall);if(sedit::scenic_cell(w,7)!=home || !said(L"갈 수 없는 땅")) {miss("not where nobody goes",wall);tell();}}else miss("closed ground on the map");
     if(sea) {put_on(sea);if(sedit::scenic_cell(w,7)!=home || !said(L"어느 지역에도")) {miss("not outside the areas",sea);tell();}}else miss("land of nobody on the map");}
    if(edit::undo.size()!=steps)miss("a refused press is no step",static_cast<long long>(edit::undo.size()));
    unsigned good=0;for(unsigned h:sedit::hex_disc(centre[12],5))if(sedit::scenic_place_ok(w,h,7) && sedit::cell_area(w,h)==12)good=h;
    put_on(good);
    if(sedit::scenic_cell(w,7)!=good || m.tool!=ToolNone || edit::undo.size()!=steps+1) {miss("the pressed land takes it",sedit::scenic_cell(w,7));tell();}
    marks_ok("the old cell forgets it, the new one has it");shot(dir,L"93_scenic_moved");
    undo_last();settle(now+=1000);if(sedit::scenic_cell(w,7)!=home)miss("되돌리기 of a move",sedit::scenic_cell(w,7));marks_ok("the marks after 되돌리기");
    click(HAct,ActFoundPut,now+=10000);put_on(good);
    click(HAct,ActScenicFound,now+=10000);if(!sedit::scenic_found(w,7))miss("이미 발견됨");
    click(HAct,ActScenicLook0+1,now+=10000);click(HAct,ActScenicPicture0+19,now+=10000);
    {uint8_t *s=sedit::scenic_at(w,7);if(sedit::read_scenic(s,sedit::ScenicFieldLook)!=2 || sedit::read_scenic(s,sedit::ScenicFieldPicture)!=20)miss("모습·그림",sedit::read_scenic(s,sedit::ScenicFieldLook));}
    click(HName,(TfText<<8)|sedit::TextScenicName,now+=10000);if(m.text_field!=TfText)miss("the name box opens",m.text_field);m.text.clear();m.caret=0;type(L"환도산성",now+=10000);
    if(sedit::scenic_name(w,7)!=L"환도산성")miss("the name");shot(dir,L"94_scenic_edited");
    same_after_file("명승지 in the file");keep_ops("scenic edited");
    {unsigned rows=0;for(const Change &c:changes(w))rows+=c.a==7 && (c.kind==OpKind::ScenicSet || c.kind==OpKind::ScenicFound || (c.kind==OpKind::Text && c.b==sedit::TextScenicName));if(rows!=5)miss("고친 곳 names all five",rows);
     std::vector<Change> undo_these;for(const Change &c:changes(w))if(c.a==7 && c.back)undo_these.push_back(c);const size_t at=edit::undo.size();change_back(undo_these);
     if(sedit::scenic_cell(w,7)!=home || sedit::scenic_found(w,7) || edit::undo.size()!=at+1)miss("고친 곳 → 원본 값으로",sedit::scenic_cell(w,7));undo_last();
     set_tab(TabTrait);for(const Change &c:changes(w))if(c.kind==OpKind::ScenicFound) {change_go(w,c);break;}
     if(m.tab!=TabSearch || m.search!=SkScenic || m.scenic!=7)miss("고친 곳 opens it",m.scenic);settle(now+=1000);}
    click(HAct,ActFoundReset,now+=10000);
    {const unsigned looks=sedit::read_scenic(sedit::scenic_at(w,7),sedit::ScenicFieldLook);if(sedit::scenic_cell(w,7)!=home || looks!=1+7%sedit::ScenicLooks || sedit::scenic_found(w,7) || sedit::scenic_name(w,7)!=L"공묘7"){miss("원래대로",looks);printf("  cell %u home %u found %d name %u\n",sedit::scenic_cell(w,7),home,sedit::scenic_found(w,7),static_cast<unsigned>(sedit::scenic_name(w,7).size()));tell();}}
    click(HAct,ActScenicOut,now+=10000);if(sedit::scenic_area(w,7) || !said(L"뺐습니다"))miss("빼기",sedit::scenic_area(w,7));settle(now+=1000);if(label_count()!=89)miss("its name leaves the map",static_cast<long long>(label_count()));
    shot(dir,L"95_scenic_out");undo_to(steps);if(search_bytes()!=clean)miss("everything undone");
    // Esc: the list, then the page before
    push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.tab!=TabSearch || m.scenic)miss("Esc goes to the list",m.scenic);
    // a name on the map, the land itself
    {const unsigned k=12;look(sedit::scenic_cell(w,k),46);settle(now+=10000);bool seen=false;for(const map_draw::ChipRect &r:map_draw::chip_rects)seen=seen || r.key==(PlSpot|k);
     if(seen) {click(HLabel,k<<8,now+=10000);if(m.scenic!=k)miss("a name on the map opens it",m.scenic);}else miss("the name is on the screen",k);
     open_found(SkScenic,0);put_on(centre[12]);if(sedit::scenic_area(w,m.scenic)!=12 || !said(L"명승지"))miss("pressed land says what is hidden there",m.scenic);tell();}
    // 숨은 보물
    click(HAct,ActSearchBack,now+=10000);click(HAct,ActSearch0+1,now+=10000);if(m.search!=SkItem)miss("숨은 보물",m.search);shot(dir,L"96_search_items");
    click(HAct,ActSearchRescue,now+=10000);if(!search_reach(w,item_area(w,5)) || edit::undo.size()!=steps+1)miss("the lost treasure lies in land",item_area(w,5));undo_to(steps);
    pick(LHidden,8);if(m.hide!=8)miss("a treasure opens",m.hide);shot(dir,L"97_hidden_item");
    click(HAct,ActFoundPut,now+=10000);put_on(centre[9]);if(item_area(w,8)!=9 || m.tool!=ToolNone || edit::undo.size()!=steps+1) {miss("hidden in the pressed area",item_area(w,8));tell();}
    same_after_file("숨은 보물 in the file");undo_to(steps);
    click(HAct,ActHideGive,now+=10000);if(m.tab!=TabTreasure || !m.treasure_give || m.treasure!=8)miss("무장에게 주기 goes to the 명품 page",m.treasure);
    go_search(SkItem,0);settle(now+=10000);click(HAct,ActHideAll,now+=10000);shot(dir,L"98_hide_more");
    pick(LHideAll,4);if(m.hide!=4 || m.tool!=ToolSearchPut)miss("a held treasure to hide",m.hide);put_on(centre[10]);
    if(item_area(w,4)!=10 || sedit::field<uint16_t>(sedit::treasure_at(w,4),sedit::off::TreasureOwner))miss("it leaves its owner",item_area(w,4));undo_to(steps);if(search_bytes()!=clean)miss("the treasures undone");
    // 전법서
    click(HAct,ActSearchBack,now+=10000);click(HAct,ActSearch0+2,now+=10000);if(m.search!=SkBook)miss("전법서",m.search);shot(dir,L"99_search_books");
    click(HAct,ActSearchRescue,now+=10000);{const unsigned a=sedit::book_area(w,3,2);bool twice=false;for(unsigned i=0;i<5;++i)twice=twice || (i!=2 && sedit::book_area(w,3,i)==a);if(!search_reach(w,a) || twice)miss("the lost book lies in land, once",a);}undo_to(steps);
    pick(LHiddenBook,4);if(m.sbook!=4)miss("a book opens",m.sbook);const unsigned first=sedit::book_area(w,4,0);unsigned other=1;for(;;++other) {bool has=false;for(unsigned i=0;i<5;++i)has=has || sedit::book_area(w,4,i)==other;if(!has)break;}
    click(HAct,ActBookPut0+1,now+=10000);put_on(centre[first]);if(m.tool!=ToolSearchPut || !said(L"이미 숨어")) {miss("not twice in one area",first);tell();}
    shot(dir,L"99b_book_pick");put_on(centre[other]);if(sedit::book_area(w,4,1)!=other || m.tool!=ToolNone || edit::undo.size()!=steps+1)miss("the book goes there",sedit::book_area(w,4,1));
    click(HAct,ActBookClear0,now+=10000);if(sedit::book_area(w,4,0))miss("비우기",sedit::book_area(w,4,0));same_after_file("전법서 in the file");keep_ops("book moved");shot(dir,L"99c_book");
    click(HAct,ActFoundReset,now+=10000);if(sedit::book_area(w,4,0)!=first || sedit::book_area(w,4,1)==other)miss("원래대로 of a book",sedit::book_area(w,4,0));
    undo_to(steps);if(search_bytes()!=clean || edit::current.ops.size()!=ops)miss("nothing left over",static_cast<long long>(edit::current.ops.size()));
    // the first year's 천시
    set_tab(TabForce);m.force_a=2;m.force_open=true;m.force_mode=FmLeaders;settle(now+=10000);click(HAct,ActFortuneOn,now+=10000);if(!sedit::read_force_field(w,2,sedit::ForceFieldFortune))miss("천시");shot(dir,L"99d_fortune");
    same_after_file("천시 in the file");click(HAct,ActFortuneOff,now+=10000);if(sedit::read_force_field(w,2,sedit::ForceFieldFortune))miss("천시 off");undo_to(steps);
    m.search=SkScenic;m.force_open=false;m.force_mode=0;origin::ready=false;set_tab(TabBase);look(centre[12],46);settle(now+=10000);if(label_count())miss("no name of 탐색 on another page");
}
