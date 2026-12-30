// 성·관문·항구 in 집중 편집 (edui1227-5, 7, 11, scenario_editor_places_table.inl): names, numbers, several rows at once, the walls, one 되돌리기 each, the card beside the table.
// Included in namespace screen of scenario_editor_panel_harness.cpp after scenario_editor_drag_checks.inl.
static void places_checks(const std::wstring &dir,ULONGLONG &now) {
    using namespace sedit;const World w=game_world();const size_t steps=edit::undo.size();const auto step=[&] {settle(now+=10000);};
    const auto all_back=[&] {while(edit::undo.size()>steps)undo_last();step();};
    const auto show=[&](unsigned a) {reveal[LTable]=static_cast<int>(a);++rev;step();};
    const auto cell=[&](unsigned a,unsigned code) {show(a);click(place_table_number(code)?HNumCell:HCell,(a<<8)|code,now+=10000);};
    const auto write=[&](const wchar_t *t) {m.text.clear();m.caret=0;for(const wchar_t *c=t;*c;++c)push(EvChar,static_cast<unsigned>(*c));step();};
    const auto enter=[&] {push(EvNameCommit,VK_RETURN);step();};const auto key=[&](unsigned k) {push(EvKey,k);step();};
    const auto one=[&](const char *what,size_t from) {if(edit::undo.size()!=from+1)miss(what,static_cast<long long>(edit::undo.size())-static_cast<long long>(from));};
    go_home();m.home=false;step();click(HAct,ActTable,now+=10000);click(HAct,ActKindPlaces,now+=10000);
    // every place of the map is a row, cities first
    unsigned places=0,kinds[4]={},first[4]={};for(unsigned a=1;a<=MaxArea;++a)if(const unsigned k=area_at(w,a)?area_kind_now(w,a):0u) {++places;const unsigned i=k==TerrainCity?0:k==TerrainGate?1:k==TerrainTown?2:3;++kinds[i];if(!first[i])first[i]=a;}
    if(!places_on() || table_rows.size()!=places)miss("every place is a row",static_cast<long long>(table_rows.size())-places);if(!table_rows.empty() && kinds[0] && area_kind_now(w,table_rows[0])!=TerrainCity)miss("cities first",table_rows[0]);
    shot(dir,L"160_places");for(unsigned k=1;k<5;++k) {click(HTView,k,now+=10000);if(table_rows.size()!=kinds[k-1])miss("only one kind",k*1000+static_cast<long long>(table_rows.size()));}click(HTView,0,now+=10000);
    for(const TableCol &c:place_cols())if(c.code!=PcCheck) {click(HTSort,c.code,now+=10000);click(HTSort,c.code,now+=10000);if(table_rows.size()!=places)miss("sorting loses rows",c.code);}
    {const unsigned c=PcNum+BaseFieldTroops;click(HTSort,c,now+=10000);click(HTSort,c,now+=10000);long long was=-1;bool wrong=false;for(const unsigned a:table_rows) {const unsigned pl=place_of_area(w,a);if(!place_field_on(w,pl,BaseFieldTroops))continue;const long long v=chip_value(w,pl,BaseFieldTroops);if(was>=0 && (m.t_desc?v>was:v<was))wrong=true;was=v;}if(wrong)miss("sorted by the troops");}
    click(HAct,ActKindOfficers,now+=10000);click(HAct,ActKindPlaces,now+=10000);
    // a city with walls and one more, a gate, a town
    std::vector<unsigned> cities;unsigned gate=0,town=0;for(const unsigned a:table_rows) {const unsigned b=area_place_base(w,a);if(b && building_at(w,b)) {if(city_number(b))cities.push_back(a);else if(!gate)gate=a;}else if(!b && !town && area_home_base(w,a))town=a;}
    if(cities.size()<3 || !town) {miss("places to try",static_cast<long long>(cities.size()));return;}
    const unsigned a0=cities[0],a1=cities[1],a2=cities[2],b0=area_place_base(w,a0),b1=area_place_base(w,a1),b2=area_place_base(w,a2);
    // the name: a press writes, Tab goes to the next row, Enter is done, Esc leaves it
    const std::wstring old_name=place_shown_name(w,a0);cell(a0,PcName);if(m.text_field!=TfPlace || m.text_about!=about_of(AbArea,a0))miss("a press on the name writes",m.text_field);if(m.base_detail!=b0)miss("its card is open beside it",m.base_detail);
    write(L"새이름");shot(dir,L"161_places_name");const int row0=table_row_of(a0);key(VK_TAB);if(place_shown_name(w,a0)!=L"새이름")miss("the new name");const unsigned next=table_rows[static_cast<size_t>(row0+1)];if(m.text_field!=TfPlace || m.text_about!=about_of(AbArea,next))miss("Tab: the next row's name",m.text_about&0xFFFFFF);
    push(EvNameCancel);step();one("one 되돌리기 for a name",steps);undo_last();step();if(place_shown_name(w,a0)!=old_name)miss("the old name again");all_back();
    {const std::wstring was=place_shown_name(w,town);cell(town,PcName);write(L"새마을");enter();if(place_shown_name(w,town)!=L"새마을" || m.place_sel!=town)miss("the name of a town",m.place_sel);all_back();if(place_shown_name(w,town)!=was)miss("the town's old name");}
    // a number: typed, Enter = the next row that has it, Tab = the next column
    const unsigned cap=PcNum+BaseFieldGateCap,wall=PcNum+BaseFieldDurability;const long long cap_was=chip_value(w,b0,BaseFieldGateCap),wall_was=chip_value(w,b0,BaseFieldDurability);
    cell(a0,cap);if(m.t_cell!=((a0<<8)|cap)+1)miss("typing starts in the cell",m.t_cell);write(L"7777");shot(dir,L"162_places_number");enter();if(chip_value(w,b0,BaseFieldGateCap)!=7777)miss("최대 내구 typed",chip_value(w,b0,BaseFieldGateCap));if(!m.t_cell || (m.t_cell-1)>>8==a0)miss("Enter goes on in the next row",m.t_cell);
    push(EvNameCancel);step();cell(a0,wall);write(L"7000");key(VK_TAB);if(chip_value(w,b0,BaseFieldDurability)!=7000)miss("내구 typed",chip_value(w,b0,BaseFieldDurability));if(m.t_cell!=((a0<<8)|cap)+1)miss("Tab: the next column",m.t_cell);push(EvNameCancel);step();
    cell(a0,wall);write(L"-1000");enter();push(EvNameCancel);step();if(chip_value(w,b0,BaseFieldDurability)!=6000)miss("−1000 takes away",chip_value(w,b0,BaseFieldDurability));
    all_back();if(chip_value(w,b0,BaseFieldGateCap)!=cap_was || chip_value(w,b0,BaseFieldDurability)!=wall_was)miss("the walls as before",chip_value(w,b0,BaseFieldGateCap));
    {const unsigned pop=PcNum+ChipSum+AreaFieldPopulation;const long long was=chip_value(w,PlaceTown|town,ChipSum+AreaFieldPopulation);cell(town,pop);write(L"12345");enter();push(EvNameCancel);step();if(chip_value(w,PlaceTown|town,ChipSum+AreaFieldPopulation)!=12345)miss("the people of a town",chip_value(w,PlaceTown|town,ChipSum+AreaFieldPopulation));all_back();if(chip_value(w,PlaceTown|town,ChipSum+AreaFieldPopulation)!=was)miss("the people as before");}
    show(town);{POINT p{};if(find_hot(HNumCell,(town<<8)|(PcNum+BaseFieldTroops),p))miss("a town has no troops to write");}
    // several rows: one number for all, each within its own limit, one 되돌리기
    cell(a0,PcCheck);if(!table_on(a0))miss("a box chooses the row",a0);cell(a0,PcIcon);cell(a1,PcCheck);cell(a2,PcCheck);if(m.t_count!=3 || m.base_detail)miss("three rows chosen",m.t_count);shot(dir,L"163_places_bulk");
    const long long gold[3]={chip_value(w,b0,BaseFieldGold),chip_value(w,b1,BaseFieldGold),chip_value(w,b2,BaseFieldGold)};
    cell(a1,PcNum+BaseFieldGold);write(L"4567");enter();push(EvNameCancel);step();for(const unsigned b:{b0,b1,b2})if(chip_value(w,b,BaseFieldGold)!=4567)miss("the number for all three",b);one("one 되돌리기 for three",steps);if(m.t_count!=3)miss("they stay chosen",m.t_count);
    all_back();if(chip_value(w,b0,BaseFieldGold)!=gold[0] || chip_value(w,b1,BaseFieldGold)!=gold[1] || chip_value(w,b2,BaseFieldGold)!=gold[2])miss("the gold as before");
    // the page beside it: 최대 내구 for all, by the size, full
    click(HAct,ActPlacesCaps,now+=10000);if(m.t_place!=BaseFieldGateCap || m.t_count!=3)miss("최대 내구 한 번에 keeps the chosen ones",m.t_count);m.t_put=8000;++rev;step();click(HAct,ActBulkSet,now+=10000);for(const unsigned b:{b0,b1,b2})if(chip_value(w,b,BaseFieldGateCap)!=8000)miss("최대 내구 for all",b);one("one 되돌리기 for the walls",steps);
    click(HAct,ActPlacesFull,now+=10000);for(const unsigned b:{b0,b1,b2})if(chip_value(w,b,BaseFieldDurability)!=8000)miss("full walls",b);shot(dir,L"164_places_caps");
    m.t_put=500;++rev;step();click(HAct,ActBulkAdd,now+=10000);if(chip_value(w,b1,BaseFieldGateCap)!=8500)miss("더하기",chip_value(w,b1,BaseFieldGateCap));click(HAct,ActBulkSub,now+=10000);click(HAct,ActBulkSub,now+=10000);if(chip_value(w,b1,BaseFieldGateCap)!=7500 || chip_value(w,b1,BaseFieldDurability)>7500)miss("빼기: the wall goes down with it",chip_value(w,b1,BaseFieldDurability));
    {const size_t before=edit::undo.size();const long long c1=chip_value(w,b1,BaseFieldGateCap),d1=chip_value(w,b1,BaseFieldDurability);click(HAct,ActWallBySize,now+=10000);for(const unsigned b:{b0,b1,b2})if(chip_value(w,b,BaseFieldGateCap)>5000 || chip_value(w,b,BaseFieldDurability)>chip_value(w,b,BaseFieldGateCap))miss("규모대로",chip_value(w,b,BaseFieldGateCap));
     undo_last();step();if(edit::undo.size()!=before || chip_value(w,b1,BaseFieldGateCap)!=c1 || chip_value(w,b1,BaseFieldDurability)!=d1)miss("규모대로 goes back at once",static_cast<long long>(edit::undo.size())-static_cast<long long>(before));}
    click(HAct,ActSize4,now+=10000);for(const unsigned b:{b0,b1,b2})if(read_base_field(w,b,BaseFieldSize)!=4)miss("거대 for all",b);all_back();if(chip_value(w,b0,BaseFieldGateCap)!=cap_was || chip_value(w,b0,BaseFieldDurability)!=wall_was)miss("all as before",chip_value(w,b0,BaseFieldGateCap));
    // the owner: one, several; a town follows its city
    {const unsigned was0=base_force(w,b0),was1=base_force(w,b1),was2=base_force(w,b2);unsigned to=0;for(unsigned f=1;f<=MaxForce && !to;++f)if(force_alive(w,f) && f!=was0 && f!=was1 && f!=was2 && !tribe_force_number(f))to=f;
     click(HAct,ActOwnerPick,now+=10000);if(!m.owner_target)miss("the page of the owners",m.owner_target);shot(dir,L"165_places_owner");const auto pick_force=[&] {const std::vector<int> &v=row_values[LForces];const auto i=std::find(v.begin(),v.end(),static_cast<int>(to));if(i==v.end()) {reveal[LForces]=static_cast<int>(to);++rev;step();}const std::vector<int> &r=row_values[LForces];const auto k=std::find(r.begin(),r.end(),static_cast<int>(to));if(k==r.end())miss("the force in the list",to);else click(HRow,(LForces<<16)|static_cast<unsigned>(k-r.begin()),now+=10000);};
     pick_force();unsigned given=0;for(const unsigned b:{b0,b1,b2})given+=base_force(w,b)==to;if(!given || m.owner_target || m.tool!=ToolNone || !places_on())miss("several cities for a force",given);undo_last();step();if(edit::undo.size()!=steps)miss("one 되돌리기 for the owners",static_cast<long long>(edit::undo.size())-static_cast<long long>(steps));all_back();if(base_force(w,b0)!=was0 || base_force(w,b1)!=was1 || base_force(w,b2)!=was2)miss("the owners as before",base_force(w,b0));
     cell(town,PcOwner);if(m.owner_target)miss("a town has no owner of its own",m.owner_target);}
    // the filters
    push(EvKey,VK_ESCAPE);step();if(m.t_count)miss("Esc lets the rows go",m.t_count);cell(a0,PcNum+BaseFieldGold);write(L"3210");enter();push(EvNameCancel);step();
    std::vector<uint8_t> edited;places_edited(w,edited);size_t marked=0;for(const uint8_t e:edited)marked+=e;click(HAct,ActTableOnly,now+=10000);if(table_rows.size()!=marked || !marked || marked>9 || table_row_of(a0)<0)miss("고친 곳만",static_cast<long long>(table_rows.size()));click(HAct,ActTableOnly,now+=10000);all_back();
    {const unsigned f=base_force(w,b0);m.pforce=static_cast<int>(f);++table_serial;++rev;step();bool wrong=table_rows.empty();for(const unsigned a:table_rows) {const unsigned h=area_home_base(w,a),b=area_place_base(w,a);wrong=wrong || (b?base_force(w,b):h?base_force(w,h):0u)!=f;}if(wrong)miss("only one force's",f);shot(dir,L"166_places_force");m.pforce=-1;++table_serial;++rev;step();}
    search[LTable]=place_shown_name(w,a1);++rev;step();if(table_row_of(a1)<0 || table_rows.size()>=places)miss("found by the name",static_cast<long long>(table_rows.size()));search[LTable].clear();++rev;step();
    // all walls full with nothing chosen
    if(m.t_count)click(HAct,ActTableNone,now+=10000);live_tail(Op{OpKind::BaseFieldSet,b0,BaseFieldDurability,10});if(gate)live_tail(Op{OpKind::BaseFieldSet,area_place_base(w,gate),BaseFieldDurability,10});++rev;step();shot(dir,L"167_places_low");click(HAct,ActPlacesFull,now+=10000);
    bool low=false;for(const unsigned a:table_rows)if(const unsigned b=area_place_base(w,a))low=low || (building_at(w,b) && chip_value(w,b,BaseFieldDurability)<chip_value(w,b,BaseFieldGateCap));if(low)miss("every wall is full");all_back();
    click(HAct,ActPlacesCaps,now+=10000);if(m.t_count<cities.size())miss("최대 내구 한 번에 takes every city and gate",m.t_count);click(HAct,ActTableNone,now+=10000);if(m.t_count || m.base_detail)miss("고르기 풀기",m.t_count);
    // the card beside the table and the way to the map and back
    cell(town,PcKind);if(m.place_sel!=town)miss("the card of a town",m.place_sel);shot(dir,L"168_places_town");click(HAct,ActPlatePeople,now+=10000);{const unsigned home=area_home_base(w,town);if(!places_on() || m.base_detail!=home || !table_on(base_area_of(w,home)) || m.t_count!=1)miss("the row follows the card",m.base_detail);}shot(dir,L"169_places_city");
    cell(a0,PcIcon);click(HAct,ActTableMap,now+=10000);if(m.table || m.base_detail!=b0)miss("지도에서 보기",m.base_detail);click(HAct,ActGoBack,now+=10000);if(!places_on() || !table_on(a0))miss("back in the table with the same row",m.t_kind);
    cell(town,PcIcon);click(HAct,ActMenuMove,now+=10000);if(m.table || m.tool!=ToolAreaMove)miss("자리 옮기기 brings the map",m.tool);push(EvKey,VK_ESCAPE);step();
    if(!m.table)click(HAct,ActTable,now+=10000);click(HAct,ActKindPlaces,now+=10000);key(VK_DOWN);key(VK_DOWN);if(m.t_count!=1 || table_row_of(table_chosen()[0])!=1)miss("the arrows go through the rows",m.t_count);
    // review1228: a chosen row is a place here and an officer in the other table: none of it stays on the way out and in again
    if(!places_on()) {if(!m.table)click(HAct,ActTable,now+=10000);click(HAct,ActKindPlaces,now+=10000);}
    cell(a0,PcKind);if(m.t_count!=1)miss("one row to leave with",m.t_count);click(HAct,ActTable,now+=10000);if(m.table)miss("out of the table");click(HAct,ActTable,now+=10000);
    if(!m.table || m.t_kind || m.t_count || m.person>=0)miss("a chosen place is no chosen officer",m.t_count*10000ll+m.person);
    // an officer made from the card of a place: his card opens, no place gets his number
    click(HAct,ActKindPlaces,now+=10000);cell(a0,PcKind);{const std::wstring words[3]={L"새",L"무장",L""};const unsigned id=person_from(0,b0,0,words);step();
     if(!id)miss("an officer made beside the places");else if(m.person!=static_cast<int>(id) || m.place_sel>MaxArea || table_on(id))miss("the new officer's card",static_cast<long long>(m.place_sel)*10000+m.person);
     const auto before=rev;step();step();if(rev!=before)miss("the table is quiet",static_cast<long long>(rev)-static_cast<long long>(before));}
    all_back();if(!places_on()) {if(!m.table)click(HAct,ActTable,now+=10000);click(HAct,ActKindPlaces,now+=10000);}
    click(HAct,ActKindOfficers,now+=10000);if(m.t_count || m.t_kind || table_rows.size()<100)miss("the officers again",m.t_count);set_tab(TabBase);step();if(edit::undo.size()!=steps)miss("nothing is left",static_cast<long long>(edit::undo.size())-static_cast<long long>(steps));
}
