// te1222 the terrain page of the scenario editor (docs/TERRAIN_EDIT_V3_PROPOSAL.md): what each button does to the edit list, with the editor's own
// engine and a made-up renderer (fake_ground). Included by scenario_editor_panel_harness.cpp inside namespace screen. A mock check, not the game.
using OpKey=std::tuple<int,uint32_t,uint32_t,uint32_t>;
static std::multiset<OpKey> op_set() {std::multiset<OpKey> s;for(const sedit::Op &o:edit::current.ops)s.insert(OpKey{static_cast<int>(o.kind),o.a,o.b,o.c});return s;}
static unsigned count_of(sedit::OpKind k) {unsigned n=0;for(const sedit::Op &o:edit::current.ops)n+=o.kind==k;return n;}
static void engine_checks(unsigned home) {
    namespace ge=ground_edit;namespace ts=terrain_shape;const sedit::World w=game_world();
    std::vector<unsigned> land;for(unsigned h:sedit::hex_disc(home,8))if(ge::shape_allowed(h) && !ts::water(ge::rule_of(h)))land.push_back(h);
    if(land.size()<60) {miss("land to work on",static_cast<long long>(land.size()));return;}
    const size_t presses=edit::undo.size();const std::multiset<OpKey> clean=op_set();
    const auto undone=[&](const char *what) {end_stroke();while(edit::undo.size()>presses)undo_last();if(op_set()!=clean)miss(what,static_cast<long long>(edit::current.ops.size()));};
    const auto once=[&](const char *what) {end_stroke();if(edit::undo.size()!=presses+1)miss(what,static_cast<long long>(edit::undo.size())-static_cast<long long>(presses));};
    const std::vector<unsigned> some(land.begin(),land.begin()+24);
    // one stroke in other steps and another order gives the same edits
    for(unsigned tool=0;tool<ge::Brushes+2;++tool) {
        std::multiset<OpKey> first;
        for(unsigned way=0;way<4;++way) {
            std::vector<unsigned> c=some;if(way&1)std::reverse(c.begin()+1,c.end());if(way==3)c.insert(c.end(),some.begin(),some.end());
            const size_t step=way==0?c.size():way==1?1:5;
            for(size_t i=0;i<c.size();i+=step) {
                const std::vector<unsigned> part(c.begin()+static_cast<std::ptrdiff_t>(i),c.begin()+static_cast<std::ptrdiff_t>(std::min(c.size(),i+step)));
                if(tool<ge::Brushes)ge::brush(c[0],part,tool,100,250);else ge::paint_same(part,tool==ge::Brushes?13u:9u,0);
            }
            once("one stroke, one press");
            if(!way)first=op_set();else if(op_set()!=first)miss("the way of the mouse changes the edits",tool*10+way);
            if(op_set()==clean)miss("the stroke changes something",tool);
            undone("되돌리기 of a stroke");
        }
    }
    {   // painted twice = painted once, and what an earlier edit left there goes
        ge::brush(some[0],some,ge::BrushRaise,300,0);end_stroke();ge::paint_same(some,1,0);end_stroke();const auto one=op_set();
        ge::paint_same(some,9,0);end_stroke();ge::paint_same(some,1,0);end_stroke();{auto two=op_set();for(const OpKey &k:one)two.erase(k);   // a cell painted back to its own ground may keep an op that says so
            for(const OpKey &k:two)if(std::get<0>(k)!=static_cast<int>(sedit::OpKind::Terrain) || std::get<3>(k) || original_terrain_of(w,std::get<1>(k))!=std::get<2>(k)) {miss("paint over paint",std::get<1>(k));break;}
            if(op_set().size()!=one.size()+two.size())miss("paint over paint left something out");}
        undone("되돌리기 of four strokes");
    }
    // land keeps its middle over the water, water its bed under it
    ge::brush(some[0],some,ge::BrushHeight,0,-400);end_stroke();for(unsigned h:some)if(ge::height_of(h)<0) {miss("land under water",h);break;}
    ge::paint_same(some,13,0);end_stroke();for(unsigned h:some)if(ge::height_of(h)>0) {miss("a river over the water",h);break;}
    ge::brush(some[0],some,ge::BrushHeight,0,500);end_stroke();for(unsigned h:some)if(ge::height_of(h)>0) {miss("a raised river",h);break;}
    undone("되돌리기 of heights");
    // flat is flat: the middle and every corner on one height, without small relief
    ge::brush(some[0],some,ge::BrushFlatten,0,0);end_stroke();
    {const float to=ge::height_of(some[0]);for(unsigned h:some) {float v[7];ge::handles_of(h,v);bool near_place=false;for(unsigned n:sedit::hex_disc(h,1))near_place=near_place || ge::place_cell(n);
        if(std::fabs(ge::height_of(h)-to)>1)miss("flat middle",h);if(!near_place)for(float x:v)if(std::fabs(x-v[6])>1) {miss("flat corner",h);break;}}}
    if(count_of(sedit::OpKind::TerrainFine)<some.size())miss("the relief inside goes too",count_of(sedit::OpKind::TerrainFine));
    undone("되돌리기 of flat");
    {   // the corners of a town stay where they are, whatever is done beside it
        unsigned town=sedit::HexCount;for(unsigned h:sedit::hex_disc(home,20))if(ge::place_cell(h)) {town=h;break;}
        float was[7]={},now[7]={};std::vector<unsigned> round;if(town<sedit::HexCount)for(unsigned h:sedit::hex_disc(town,1))if(h!=town && ge::shape_allowed(h))round.push_back(h);
        if(round.empty())miss("a town with ground beside it");
        else {
            fake_ground::handles(town,was);ge::paint_same(round,9,0);end_stroke();ge::brush(round[0],round,ge::BrushRaise,400,0);end_stroke();ge::brush(round[0],round,ge::BrushSmooth,0,0);end_stroke();fake_ground::handles(town,now);
            for(unsigned k=0;k<7;++k)if(std::fabs(was[k]-now[k])>0.5f)miss("the ground of a town moved",k);
            undone("되돌리기 beside a town");
        }
    }
    // chosen cells: a shape turned and set in one drag is one press; the values count from the ground before
    ge::pick_cells({some[0],some[1]},0);if(!ge::picked_fresh())miss("cells chosen");
    ge::picked.v.shape=ts::ShapeSlope;ge::picked.v.difference=400;ge::picked_apply();ge::picked.v.angle=90;ge::picked_apply();ge::picked.v.difference=200;ge::picked_apply();once("a drag of the values");
    const auto turned=op_set();undone("되돌리기 of a shape");
    ge::pick_cells({some[0]},0);ge::pick_cells({some[0],some[1]},0);ge::picked_fresh();ge::picked.v.shape=ts::ShapeSlope;ge::picked.v.angle=90;ge::picked.v.difference=200;ge::picked_apply();end_stroke();
    if(op_set()!=turned)miss("the same values, the same ground");
    ge::back_to_first({some[0],some[1]});if(op_set()!=clean)miss("처음 모습으로",static_cast<long long>(op_set().size()));
    undone("되돌리기 of 처음 모습으로");ge::unpick();
    {   // a copy brings the terrain of the source; a second time the same
        unsigned refused=0;const unsigned from=some[5],to=some[20];const unsigned was=ge::rule_of(to);(void)was;
        ge::copy_step(to,{to},from,0,false,refused);once("a copy");if(ge::rule_of(to)!=ge::original_map.terrain[from])miss("the terrain of the source",ge::rule_of(to));
        const auto one=op_set();ge::copy_step(to,{to},from,0,false,refused);end_stroke();if(op_set()!=one)miss("the same copy twice");undone("되돌리기 of a copy");
    }
    {   // a pattern painted and taken off
        ge::pattern_step(some,{},0,0,3);once("a pattern");if(count_of(sedit::OpKind::TerrainPaint)!=some.size())miss("patterns of cells",count_of(sedit::OpKind::TerrainPaint));undone("되돌리기 of a pattern");
        const ts::Point p=ts::centre_of(some[3]);ge::pattern_step({},{p},2,0,3);once("a small brush");if(!count_of(sedit::OpKind::TerrainDab))miss("the small brush paints");undone("되돌리기 of the small brush");
    }
    {   // a bundle (preset) over an edit: twice the same, and one 되돌리기 leaves the edit
        ge::paint_same(some,9,0);end_stroke();const auto edit_x=op_set();const std::vector<sedit::Op> file=edit::current.ops;undone("되돌리기 before a bundle");
        ge::brush(some[0],{some[0],some[1],some[2]},ge::BrushRaise,200,0);end_stroke();const auto mine=op_set();const size_t at=edit::undo.size();
        unsigned refused=0;live_bundle(file,refused);const auto on=op_set();undo_last();if(op_set()!=mine)miss("a preset goes with one press");live_bundle(file,refused);live_bundle(file,refused);if(op_set()!=on)miss("a preset twice");
        for(const OpKey &k:edit_x)if(!on.count(k)) {miss("an op of the preset is missing",std::get<0>(k));break;}
        while(edit::undo.size()>at)undo_last();if(op_set()!=mine)miss("the edit before a preset is left");
        live_bundle({},refused,nullptr,true);
        undone("되돌리기 of a preset");
    }
    {   // an old preset (terrain with a height) over a shaped cell: the height of the file
        ge::brush(some[0],{some[0]},ge::BrushRaise,200,0);end_stroke();unsigned refused=0;live_bundle({sedit::Op{sedit::OpKind::Terrain,some[0],9,500u}},refused);
        if(sedit::op_height(*std::find_if(edit::current.ops.begin(),edit::current.ops.end(),[&](const sedit::Op &o){return o.kind==sedit::OpKind::Terrain && o.a==some[0];}))!=500)miss("the height of an old preset");
        if(count_of(sedit::OpKind::TerrainCell))miss("no shape over an old preset",count_of(sedit::OpKind::TerrainCell));
        undone("되돌리기 of an old preset");
    }
    {   // many ops: one stroke over a big map stays quick
        std::vector<unsigned> all;for(unsigned h=0;h<sedit::HexCount && all.size()<12000;++h)if(ge::shape_allowed(h))all.push_back(h);
        LARGE_INTEGER f,a,b,c,d;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&a);
        unsigned refused=0;std::vector<sedit::Op> big;for(unsigned h:all) {big.push_back(sedit::Op{sedit::OpKind::TerrainCell,h,0,ts::cell_word(700,h,false)});for(unsigned k=0;k<2;++k)big.push_back(sedit::Op{sedit::OpKind::TerrainCorner,ts::corner_of(h,k),0,700});big.push_back(sedit::Op{sedit::OpKind::TerrainFine,h,0,ts::fine_word(0,2)});}
        live_bundle(big,refused);QueryPerformanceCounter(&b);const size_t n=edit::current.ops.size();
        const std::vector<unsigned> mid(all.begin()+5000,all.begin()+5007);ge::brush(mid[0],mid,ge::BrushRaise,50,0);end_stroke();QueryPerformanceCounter(&c);undo_last();QueryPerformanceCounter(&d);
        const auto ms=[&](LARGE_INTEGER x,LARGE_INTEGER y) {return static_cast<double>(y.QuadPart-x.QuadPart)*1000.0/static_cast<double>(f.QuadPart);};
        printf("ground %zu ops: bundle %.0f ms, a stroke %.1f ms, back %.1f ms\n",n,ms(a,b),ms(b,c),ms(c,d));
        if(ms(b,c)>150 || ms(c,d)>150)miss("a stroke over many edits is slow",static_cast<long long>(ms(b,c)));
        undone("되돌리기 of a big bundle");
    }
}
// The page itself: the tools through the window's own presses, and the pictures.
static void ground_checks(const std::wstring &dir,ULONGLONG &now,unsigned home) {
    namespace ge=ground_edit;const sedit::World w=game_world();const size_t presses=edit::undo.size();const auto clean=op_set();
    unsigned spot=sedit::HexCount;for(unsigned h:sedit::hex_disc(home,6)) {bool ok=true;for(unsigned n:sedit::hex_disc(h,1))ok=ok && ge::shape_allowed(n);if(ok) {spot=h;break;}}
    if(spot>=sedit::HexCount) {miss("open ground");return;}
    const unsigned side=sedit::hex_step(spot,0);
    set_tab(TabTerrain);settle(now+=10000);m.radius=0;
    click(HAct,ActGroundHeight,now+=10000);if(m.ground!=GpShape || m.tool!=ToolShape)miss("모양 opens with a brush",m.tool);
    click(HAct,ActBrushRaise,now+=10000);const float was=ge::height_of(spot);click_map(spot,now+=10000);
    if(std::fabs(ge::height_of(spot)-was-static_cast<float>(m.brush_step))>1)miss("올리기 raises by one step",static_cast<long long>(ge::height_of(spot)-was));
    if(edit::undo.size()!=presses+1)miss("올리기 is one press",static_cast<long long>(edit::undo.size()-presses));
    shot(dir,L"19_height");undo_last();
    click(HAct,ActPickCells,now+=10000);if(m.tool!=ToolPick)miss("칸 고르기",m.tool);
    click_map(spot,now+=10000);if(ge::picked.cells.size()!=1 || ge::picked.cells[0]!=spot)miss("a cell chosen",static_cast<long long>(ge::picked.cells.size()));
    click(HShape,0,now+=10000);if(m.shape_like.empty())miss("원작 땅 후보");shot(dir,L"19a_fit");
    for(unsigned k=2;k<18;++k) {click(HShape,k,now+=10000);if(ge::picked.v.shape!=static_cast<int>(k)-2)miss("a shape",k);if(k==5 || k==12) {wchar_t name[32];swprintf(name,32,L"19b_shape%u",k);shot(dir,name);}}
    click(HShape,3,now+=10000);const size_t before=edit::undo.size();const double angle=ge::picked.v.angle;
    {   // the arrow on the map: press the cell, pull to its neighbour's side
        over_map(spot);mouse(WM_LBUTTONDOWN,on_screen(spot));edit_frame(now);over_map(sedit::hex_step(sedit::hex_step(spot,2),2));for(int i=0;i<4;++i)edit_frame(now+=20);over_map(sedit::hex_step(sedit::hex_step(spot,4),4));for(int i=0;i<4;++i)edit_frame(now+=20);
        mouse(WM_LBUTTONUP,on_screen(spot));settle(now+=10000);
        if(ge::picked.v.angle==angle)miss("the arrow turns the shape");if(edit::undo.size()!=before+1)miss("a turn is one press",static_cast<long long>(edit::undo.size()-before));if(m.turning || m.slide)miss("the turn ends");shot(dir,L"19c_turned");
    }
    click(HAct,ActShapeTab1,now+=10000);shot(dir,L"19d_heights");click(HAct,ActShapeTab2,now+=10000);if(m.tool!=ToolPattern)miss("무늬 붓",m.tool);shot(dir,L"19e_pattern");
    click(HPattern,3,now+=10000);click_map(side,now+=10000);if(!count_of(sedit::OpKind::TerrainPaint))miss("a pattern on the cell");
    click(HAct,ActGroundCell,now+=10000);click_map(spot,now+=10000);if(m.detail!=spot)miss("한 칸 of the pressed cell",m.detail);shot(dir,L"19f_cell");
    click(HAct,ActGroundCopy,now+=10000);shot(dir,L"19g_copy_none");m.tool=ToolCopyPick;click_map(side,now+=10000);if(copy_source!=side || m.tool!=ToolCopyPaste)miss("the source of the copy",copy_source);over_map(spot);settle(now+=1000);shot(dir,L"19h_copy");
    click_map(spot,now+=10000);
    end_stroke();while(edit::undo.size()>presses)undo_last();ge::unpick();if(op_set()!=clean)miss("the terrain page undone",static_cast<long long>(edit::current.ops.size()));
    (void)w;engine_checks(home);m.tool=ToolNone;ground_page(GpPaint);settle(now+=10000);
}
// te1222 (user 「자료에 있는 세력을 12시 패널에 세력버튼을 추가하고. 관문도 빈세력으로 만들기」)
// A gate made here (62, stood up by hand: the game's own maker is not in the harness): its button and its line of the map menu, there and back.
static void new_gate_checks(const std::wstring &dir,ULONGLONG &now,unsigned area) {
    using namespace sedit;const World w=game_world();const std::vector<Op> before=edit::current.ops;const auto clean=op_set();const size_t presses=edit::undo.size();
    const unsigned home=area_city(w,area),cell=field<uint16_t>(area_at(w,area),off::AreaCenter);if(!base_force(w,home)) {miss("a town of a city with an owner",home);return;}
    static uint8_t block[0x200];memset(block,0,sizeof block);uint8_t *const old_block=base_ext_hooks::gate_block;const auto finder=extra_base;const auto old_made=base_ext_hooks::made;
    fake.make(off::BuildingTable,62,0x40);uint8_t *x=hex_at(w,cell);const uint8_t ground=field<uint8_t>(x,off::HexTerrain);const uint16_t stood=field<uint16_t>(x,off::HexFacility);
    const Op op=base_create_op(62,0,cell,0,area);base_create(w,op,block,true);field<uint16_t>(x,off::HexFacility)=62;field<uint8_t>(x,off::HexTerrain)=TerrainGate;
    base_ext_hooks::gate_block=block;extra_base=[](unsigned b)->uint8_t * {return b==62?block:nullptr;};base_ext_hooks::made.assign(1,{62,op});edit::current.ops.push_back(op);
    const unsigned owner=base_force(w,62);unsigned man=0;each_person(w,[&](unsigned n,uint8_t *p){if(!man && field<uint8_t>(p,off::PersonStatus)==StPlain && person_force_of(w,p)==owner)man=n;});
    if(area_place_base(w,area)!=62 || owner!=base_force(w,home) || !man)miss("gate 62 stands with an officer to put in",man);
    else {
        if(!live_structure_ops({Op{OpKind::PersonMove,man,owner,62}}))miss("an officer goes in",man);
        const auto numbers=[&]{return std::array<unsigned,4>{field<uint32_t>(block,off::BaseTroops),field<uint8_t>(block,off::BaseMorale),base_force(w,62),field<uint8_t>(person_num(w,man),off::PersonStatus)};};
        const auto held=numbers();const auto with=op_set();const size_t at=edit::undo.size();
        set_tab(TabArea);choose_area(area);settle(now+=10000);shot(dir,L"29_new_gate");click(HAct,ActGateFree,now+=10000);shot(dir,L"30_new_gate_free");
        if(numbers()!=std::array<unsigned,4>{0,0,0,StFree} || !gate_free(edit::current.ops,62) || edit::undo.size()!=at+1)miss("주인 없이 두기 of a new gate",numbers()[0]);
        for(unsigned h=0;h<HexCount;++h)if(cell_area(w,h)==area && field<uint8_t>(hex_at(w,h),off::HexOwner)) {miss("the ground of a new gate is nobody's",h);break;}
        undo_last();if(numbers()!=held || op_set()!=with)miss("되돌리기 of 주인 없이 두기",numbers()[0]);
        look(cell,46);over_map(cell);mouse(WM_RBUTTONUP,on_screen(cell));settle(now+=10000);shot(dir,L"31_new_gate_menu");click(HAct,ActGateFree,now+=10000);
        if(!gate_free(edit::current.ops,62) || base_force(w,62))miss("주인 없이 두기 of the map menu",base_force(w,62));
        const auto free_ops=op_set();choose_area(area);settle(now+=10000);click(HAct,ActGateFree,now+=10000);
        if(numbers()!=std::array<unsigned,4>{held[0],held[1],owner,StFree} || gate_free(edit::current.ops,62) || edit::undo.size()!=at+2)miss("성 소속으로 되돌리기",numbers()[0]);
        const std::vector<Op> &ops=edit::current.ops;if(ops.empty() || ops.back().kind!=OpKind::PersonRevive || ops.back().a!=man || ops.back().b!=62)miss("who stays 재야 is written down",man);
        undo_last();if(op_set()!=free_ops || numbers()!=std::array<unsigned,4>{0,0,0,StFree})miss("되돌리기 of 성 소속으로",numbers()[0]);
        while(edit::undo.size()>presses)undo_last();
        if(numbers()[2]!=owner)miss("all taken back",numbers()[2]);
    }
    field<uint16_t>(x,off::HexFacility)=stood;field<uint8_t>(x,off::HexTerrain)=ground;base_ext_hooks::made=old_made;base_ext_hooks::gate_block=old_block;extra_base=finder;
    *reinterpret_cast<uint8_t **>(fake.root.data()+off::BuildingTable+62*8)=nullptr;edit::current.ops=before;if(op_set()!=clean)miss("the edits as before");
    choose_area(0);settle(now+=10000);
}
static void force_gate_checks(const std::wstring &dir,ULONGLONG &now,unsigned gate_area) {
    const sedit::World w=game_world();const size_t presses=edit::undo.size();const auto clean=op_set();
    click(HTab,TabForce,now+=10000);if(m.tab!=TabForce)miss("세력 opens from the bar",m.tab);shot(dir,L"26_force");
    for(const DataPage &p:data_pages)if(p.tab==TabForce)miss("세력 is not among 자료");
    set_tab(TabArea);choose_area(gate_area);settle(now+=10000);shot(dir,L"27_gate");
    const unsigned b=area_place_base(w,gate_area),was=sedit::base_force(w,b);if(!b || !was) {miss("a gate with an owner",b);return;}
    click(HAct,ActMenuOwner,now+=10000);if(m.owner_target!=b)miss("the owner of a gate is chosen here",m.owner_target);shot(dir,L"28_gate_owner");
    m.owner_force=0;apply_base_owner(w,b);settle(now+=10000);
    if(sedit::base_force(w,b))miss("the gate is nobody's",sedit::base_force(w,b));
    for(unsigned h=0;h<sedit::HexCount;++h)if(sedit::cell_area(w,h)==gate_area && sedit::field<uint8_t>(sedit::hex_at(w,h),sedit::off::HexOwner)) {miss("its ground is nobody's",h);break;}
    unsigned held=0;sedit::each_person(w,[&](unsigned,uint8_t *p) {const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);held+=sedit::field<uint16_t>(p,sedit::off::PersonHome)==b && st>=sedit::StRuler && st<=sedit::StPlain;});if(held)miss("officers of a gate nobody holds",held);
    while(edit::undo.size()>presses)undo_last();if(op_set()!=clean || sedit::base_force(w,b)!=was)miss("되돌리기 of an empty gate",sedit::base_force(w,b));
    new_gate_checks(dir,now,19);choose_area(0);set_tab(TabTerrain);settle(now+=10000);
}
