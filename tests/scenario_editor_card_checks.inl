// The cards of the places and what lies on the map beside them (edui1227): numbers of every kind of place, the walls, the names, the switch; one 되돌리기 each.
static unsigned town_of(unsigned kind,unsigned home=0) {const sedit::World w=game_world();for(unsigned a=1;a<=Places;++a)if(sedit::area_kind_now(w,a)==kind && area_home_base(w,a) && (!home || area_home_base(w,a)==home))return a;return 0;}
static bool in_picture(unsigned key) {for(const map_draw::ChipRect &r:map_draw::chip_rects)if(r.key==key)return true;return false;}
static void card_checks(const std::wstring &dir,ULONGLONG &now) {
    const sedit::World w=game_world();const size_t steps=edit::undo.size();
    const auto one_step=[&](const char *what) {if(edit::undo.size()!=steps+1)miss(what,static_cast<long long>(edit::undo.size()-steps));while(edit::undo.size()>steps)undo_last();settle(now+=10000);};
    set_tab(TabBase);look(centre[5],46);click_map(centre[5],now+=10000);
    // the open city: its name to write in, its four buttons, the walls as two numbers
    for(const unsigned key:{PlNumbers|5u,PlWall|5u,PlName|5u})if(!in_picture(key))miss("beside the open city",key>>16);
    {POINT p{};for(const unsigned act:{static_cast<unsigned>(ActPlatePeople),static_cast<unsigned>(ActPlateLand)})if(!find_hot(HAct,act,p))miss("a button of the open city",act);}
    {const uint32_t was=sedit::read_base_field(w,5,sedit::BaseFieldGateCap);click(HChip,(5u<<8)|sedit::BaseFieldGateCap,now+=10000);type(L"4321",now+=10000);
     if(sedit::read_base_field(w,5,sedit::BaseFieldGateCap)!=4321 || sedit::read_base_field(w,5,sedit::BaseFieldDurability)>4321)miss("최대 내구 on the map",sedit::read_base_field(w,5,sedit::BaseFieldGateCap));
     shot(dir,L"110_wall_on_map");one_step("최대 내구 is one 되돌리기");if(sedit::read_base_field(w,5,sedit::BaseFieldGateCap)!=was)miss("최대 내구 undone");}
    // the bar in the card: held, dragged, let go = one step; 가득, 규모대로
    {click(HChip,(5u<<8)|sedit::BaseFieldDurability,now+=10000);type(L"500",now+=10000);const size_t at=edit::undo.size();const long long cap=sedit::read_base_field(w,5,sedit::BaseFieldGateCap);POINT p{};
     if(!find_hot(HWall,5,p))miss("the bar of the walls");
     else {
        const HotRect *bar=nullptr;for(const HotRect &r:hots)if(r.id==HWall)bar=&r;const int x0=pix_x+bar->x0,x1=pix_x+bar->x1;
        mouse(WM_MOUSEMOVE,p);mouse(WM_LBUTTONDOWN,p);edit_frame(now);mouse(WM_MOUSEMOVE,POINT{x0+(x1-x0)*3/4,p.y});edit_frame(now);settle(now);shot(dir,L"111_wall_drag");mouse(WM_LBUTTONUP,POINT{x0+(x1-x0)*3/4,p.y});settle(now+=10000);
        const long long v=sedit::read_base_field(w,5,sedit::BaseFieldDurability);if(std::llabs(v-cap*3/4)>cap/20 || edit::undo.size()!=at)miss("the bar dragged",v);   // the same value changed again and again is one 되돌리기
        click(HAct,ActWallFull,now+=10000);if(static_cast<long long>(sedit::read_base_field(w,5,sedit::BaseFieldDurability))!=cap || edit::undo.size()!=at)miss("가득",sedit::read_base_field(w,5,sedit::BaseFieldDurability));
     }
     click(HChip,(5u<<8)|sedit::BaseFieldGateCap,now+=10000);type(L"8000",now+=10000);click(HAct,ActWallFull,now+=10000);click(HAct,ActWallBySize,now+=10000);
     if(sedit::city_caps()[5] || static_cast<long long>(sedit::read_base_field(w,5,sedit::BaseFieldGateCap))!=cap || static_cast<long long>(sedit::read_base_field(w,5,sedit::BaseFieldDurability))>cap)miss("규모대로",sedit::read_base_field(w,5,sedit::BaseFieldGateCap));
     // another size: the walls go up to the new number (the limit stayed at the old one until edui1227)
     const uint32_t size=sedit::read_base_field(w,5,sedit::BaseFieldSize);click(HAct,ActSize1+(size==4?2:3),now+=10000);click(HAct,ActWallFull,now+=10000);
     if(sedit::read_base_field(w,5,sedit::BaseFieldDurability)!=sedit::read_base_field(w,5,sedit::BaseFieldGateCap))miss("the walls of the new size",sedit::read_base_field(w,5,sedit::BaseFieldDurability));
     while(edit::undo.size()>steps)undo_last();settle(now+=10000);}
    // the name: on the map and in the card, Tab goes on to the next one
    {const unsigned own=base_area_of(w,5);const std::wstring was=place_shown_name(w,own);POINT p{};const unsigned arg=static_cast<unsigned>(TfPlace)<<8;
     bool there=false;for(const map_draw::ChipRect &r:map_draw::chip_rects)if(r.key==(PlName|5u) && r.hots)for(const HotRect &h:*r.hots)if(h.id==HName && h.arg==arg) {p={r.x+(h.x0+h.x1)/2,r.y+(h.y0+h.y1)/2};there=true;}
     if(!there)miss("the name on the map is to write in");
     else {
        mouse(WM_MOUSEMOVE,p);mouse(WM_LBUTTONDOWN,p);edit_frame(now);mouse(WM_LBUTTONUP,p);settle(now+=1000);if(m.text_field!=TfPlace)miss("a press on the name starts writing",m.text_field);
        shot(dir,L"112_name_on_map");for(size_t i=was.size()+1;i-->0;)push(EvKey,VK_BACK);type(L"새낙양",now+=10000);
        if(place_shown_name(w,own)!=L"새낙양" || base_name(w,5)!=L"새낙양")miss("the name written on the map");one_step("a name is one 되돌리기");if(place_shown_name(w,own)!=was)miss("the name undone");
        click(HName,arg,now+=10000);const unsigned about=m.text_about;push(EvKey,VK_TAB);settle(now+=10000);if(m.text_field!=TfPlace || m.text_about==about)miss("Tab goes to the next name",m.text_field);push(EvKey,VK_ESCAPE);settle(now+=10000);if(edit::undo.size()!=steps)miss("Tab alone changes nothing");
     }}
    // a town and a port: a press opens the card; 산출 on the map, the kind, the city it belongs to
    for(const unsigned kind:{static_cast<unsigned>(sedit::TerrainTown),static_cast<unsigned>(sedit::TerrainPort)}) {
        const unsigned a=town_of(kind),pl=PlaceTown|a;if(!a) {miss("a town of this world",kind);continue;}
        look(centre[a],46);click_map(centre[a],now+=10000);if(m.place_sel!=a || m.base_detail || ui_mode()!=ModeOfficers) {miss("a town opens its card",m.place_sel);continue;}
        shot(dir,kind==sedit::TerrainTown?L"113_town":L"114_port");
        for(const unsigned f:{static_cast<unsigned>(sedit::AreaFieldCommerce),static_cast<unsigned>(sedit::AreaFieldPopulation)}) {
            const uint32_t was=sedit::read_area_field(w,a,f);click(HChip,(pl<<8)|(ChipSum+f),now+=10000);type(L"777",now+=10000);if(sedit::read_area_field(w,a,f)!=777)miss("산출 of a town on the map",sedit::read_area_field(w,a,f));one_step("산출 is one 되돌리기");if(sedit::read_area_field(w,a,f)!=was)miss("산출 undone");}
        click(HName,(static_cast<unsigned>(TfNum)<<24)|(0x420+sedit::AreaFieldFarm),now+=10000);type(L"345",now+=10000);if(sedit::read_area_field(w,a,sedit::AreaFieldFarm)!=345)miss("산출 in the card",sedit::read_area_field(w,a,sedit::AreaFieldFarm));one_step("the card's number");
        click(HAct,kind==sedit::TerrainTown?ActKindPort:ActKindTown,now+=10000);settle(now+=1000);const unsigned to=sedit::area_kind_now(w,a);if(edit::undo.size()>steps) {if(to==kind || m.place_sel!=a)miss("another kind",to);while(edit::undo.size()>steps)undo_last();settle(now+=10000);}
        click(HAct,ActPlatePeople,now+=10000);if(!m.base_detail || m.base_detail!=area_home_base(w,a))miss("back to its city",m.base_detail);
    }
    {look(centre[5],46);settle(now+=10000);click_map(centre[5],now+=10000);click(HMode,25,now+=10000);shot(dir,L"115_city_places");const std::vector<unsigned> all=card_lands(w,5);POINT p{};
     if(all.empty() || !find_hot(HAct,ActPlateOpen,p))miss("the places of a city",static_cast<long long>(all.size()));else {click(HAct,ActPlateOpen,now+=10000);if(std::find(all.begin(),all.end(),m.place_sel?m.place_sel:base_area_of(w,m.base_detail))==all.end())miss("열기",m.place_sel);
        const unsigned open=m.place_sel;if(open) {click(HTab,TabArea,now+=10000);if(m.area!=open)miss("the land of the open town",m.area);click(HTab,TabBase,now+=10000);if(m.place_sel!=open)miss("and back to its card",m.place_sel);click(HAct,ActPlatePeople,now+=10000);if(m.base_detail!=5)miss("back to the city",m.base_detail);}}
     click(HMode,24,now+=10000);if(m.base_lower)miss("the officers again",m.base_lower);}
    // the switch: what stands beside the names, remembered for the two groups of pages
    look(centre[12],46);settle(now+=10000);
    click(HAct,ActNumsYield,now+=10000);shot(dir,L"116_yields");
    {unsigned towns=0,gates=0,cities=0;for(const map_draw::ChipRect &r:map_draw::chip_rects)if((r.key&~PlacePart)==PlNumbers && r.hots) {const unsigned pl=r.key&PlacePart;bool gives=false;for(const HotRect &h:*r.hots)gives=gives || (h.id==HChip && (h.arg&255u)==ChipSum+sedit::AreaFieldBarracks);if(!gives)miss("산출 stands there",pl);towns+=(pl&PlaceTown)!=0;gates+=!(pl&PlaceTown) && !sedit::city_number(pl);cities+=sedit::city_number(pl);}
     if(!towns || !gates || !cities)miss("산출 of every kind of place",towns*100+gates*10+cities);}
    click(HTab,TabArea,now+=10000);if(view::now()!=view::NumsOff)miss("the land pages keep their own choice",view::now());settle(now+=1000);for(const map_draw::ChipRect &r:map_draw::chip_rects)if(r.key>=PlNumbers)miss("nothing beside the names",r.key);
    click(HAct,ActNumsHave,now+=10000);{POINT p{};const unsigned area=m.area;std::vector<unsigned> seen;for(unsigned c=1;c<62;++c)if(find_hot(HChip,(c<<8)|sedit::BaseFieldTroops,p))seen.push_back(c);
     if(seen.empty())miss("numbers on the land page");else {click(HChip,(seen[0]<<8)|sedit::BaseFieldTroops,now+=10000);type(L"6543",now+=10000);if(sedit::read_base_field(w,seen[0],sedit::BaseFieldTroops)!=6543 || ui_mode()!=ModeArea || m.area!=area)miss("a number changes and the page stays",m.area);while(edit::undo.size()>steps)undo_last();}}
    click(HAct,ActNumsOff,now+=10000);click(HTab,TabBase,now+=10000);if(view::now()!=view::NumsYield)miss("the choice of the first pages",view::now());click(HAct,ActNumsOff,now+=10000);
    for(const map_draw::ChipRect &r:map_draw::chip_rects)if((r.key&~PlacePart)==PlNumbers && r.hots)for(const HotRect &h:*r.hots)if(h.id==HChip && (h.arg&255u)!=sedit::BaseFieldGateCap && (h.arg&255u)!=sedit::BaseFieldDurability)miss("끄기 leaves no numbers",r.key);   // the open place keeps its four buttons
    {bool wall=false;for(const map_draw::ChipRect &r:map_draw::chip_rects)wall=wall || (r.key&~PlacePart)==PlWall;if(!wall)miss("the walls stay");}
    click(HAct,ActNumsHave,now+=10000);
    if(edit::undo.size()!=steps)miss("everything undone",static_cast<long long>(edit::undo.size()-steps));
}
