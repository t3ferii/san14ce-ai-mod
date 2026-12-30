// map1224-85, 86: 명승지, 숨은 보물, 전법서, 천시 and 사실/가상 of the body. Mock world (build() of the fixture), not an in-game check.
static void test_scenic() {
    CHECK(op_valid({OpKind::ScenicSet,1,0,1}) && op_valid({OpKind::ScenicSet,100,1,8}) && op_valid({OpKind::ScenicSet,100,2,20}) && !op_valid({OpKind::ScenicSet,0,0,1}) && !op_valid({OpKind::ScenicSet,101,0,1}));
    CHECK(!op_valid({OpKind::ScenicSet,1,0,0}) && !op_valid({OpKind::ScenicSet,1,0,HexCount}) && !op_valid({OpKind::ScenicSet,1,1,0}) && !op_valid({OpKind::ScenicSet,1,1,9}) && !op_valid({OpKind::ScenicSet,1,2,21}) && !op_valid({OpKind::ScenicSet,1,3,1}));
    CHECK(op_valid({OpKind::ScenicFound,1,0,1}) && !op_valid({OpKind::ScenicFound,1,0,2}) && !op_valid({OpKind::ScenicFound,1,1,1}) && op_valid({OpKind::BookPlace,30,4,MaxArea}) && op_valid({OpKind::BookPlace,1,0,0}));
    CHECK(!op_valid({OpKind::BookPlace,31,0,1}) && !op_valid({OpKind::BookPlace,1,5,1}) && !op_valid({OpKind::BookPlace,1,0,MaxArea+1}));
    CHECK(op_valid(text_op(1,TextScenicName,L"환도산성")) && !op_valid(text_op(101,TextScenicName,L"환도산성")));
    // the place and the name are common data (every load); what was found and what is left in the land are the save's own (once)
    CHECK(load_level({OpKind::ScenicSet,1,0,1}) && load_level(text_op(1,TextScenicName,L"가")) && !load_level({OpKind::ScenicFound,1,0,1}) && !load_level({OpKind::BookPlace,1,0,1}));
    for(const Op &o:{Op{OpKind::ScenicSet,1,0,1},Op{OpKind::ScenicFound,1,0,1},Op{OpKind::BookPlace,1,0,1},text_op(1,TextScenicName,L"가")})CHECK(preset_kind(o)==PresetPlaces);
    {   // the file; keyed
        EditSet s;s.name=L"탐색";s.base=3;
        for(const Op &o:{Op{OpKind::ScenicSet,7,0,4321},Op{OpKind::ScenicSet,7,1,2},Op{OpKind::ScenicFound,7,0,1},Op{OpKind::BookPlace,30,4,12},text_op(7,TextScenicName,L"환도산성"),Op{OpKind::ForceSet,1,ForceFieldFortune,1}})CHECK(s.put(o));
        CHECK(s.put({OpKind::ScenicSet,7,0,5000}) && s.ops.size()==6);
        EditSet back;unsigned skipped=9;CHECK(parse(serialize(s),back,&skipped) && !skipped && back.ops.size()==6);
        for(size_t i=0;i<back.ops.size() && i<s.ops.size();++i)CHECK(back.ops[i].kind==s.ops[i].kind && back.ops[i].a==s.ops[i].a && back.ops[i].b==s.ops[i].b && back.ops[i].c==s.ops[i].c);
    }
    Fake f;build(f);World w=f.world();
    for(unsigned k=1;k<=MaxScenic;++k) {uint8_t *s=f.make(ScenicTable,k,0x78);put_text(s,ScenicNameAt,18,L"태산");field<uint16_t>(s,ScenicCell)=static_cast<uint16_t>(200+k*3);s[ScenicLook]=2;s[ScenicState]=2;s[ScenicPicture]=3;}
    for(unsigned k=1;k<=MaxHiddenBook;++k) {uint8_t *b=f.make(BookTable,k,0x60);for(unsigned i=0;i<BookPlaces;++i)b[BookThere+i]=1;}
    CHECK(scenic_marks(w)==MaxScenic && field<uint8_t>(hex_at(w,203),HexScenic)==1 && scenic_marks(w)==0);
    // where one may stand
    field<uint8_t>(hex_at(w,500),off::HexTerrain)=TerrainTown;field<uint8_t>(hex_at(w,501),off::HexTerrain)=TerrainCity;field<uint8_t>(hex_at(w,502),off::HexTerrain)=22;field<uint16_t>(hex_at(w,505),off::HexArea)=0;
    CHECK(!scenic_place_ok(w,500,1) && !scenic_place_ok(w,501,1) && !scenic_place_ok(w,502,1) && !scenic_place_ok(w,505,1) && !scenic_place_ok(w,0,1) && !scenic_place_ok(w,HexCount,1) && !scenic_place_ok(w,206,1) && scenic_place_ok(w,206,2) && scenic_place_ok(w,1000,1));
    // the move: the cell, the mark of the old and the new one; the model, the picture and the bit beside "found" stay
    CHECK(apply_scenic(w,{OpKind::ScenicSet,1,0,1000}) && scenic_cell(w,1)==1000 && scenic_area(w,1)==2 && scenic_marks(w)==2 && !field<uint8_t>(hex_at(w,203),HexScenic) && field<uint8_t>(hex_at(w,1000),HexScenic)==1);
    CHECK(apply_structure_op(w,{OpKind::ScenicFound,1,0,1}) && scenic_found(w,1) && field<uint8_t>(scenic_at(w,1),ScenicState)==3 && apply_structure_op(w,{OpKind::ScenicFound,1,0,0}) && field<uint8_t>(scenic_at(w,1),ScenicState)==2);
    CHECK(read_scenic(scenic_at(w,1),ScenicFieldLook)==2 && read_scenic(scenic_at(w,1),ScenicFieldPicture)==3);
    CHECK(put_scenic_name(w,1,L"환도산성") && scenic_name(w,1)==L"환도산성" && field<uint16_t>(scenic_at(w,1),ScenicReading)==L'환' && scenic_cell(w,1)==1000 && !put_scenic_name(w,1,L""));
    // land taken off the map: no mark, and scenic_rescue finds each its own land, not a building, not twice the same cell
    CHECK(scenic_rescue(w).empty());
    for(unsigned k=2;k<=6;++k)field<uint16_t>(hex_at(w,200+k*3),off::HexArea)=0;
    CHECK(scenic_marks(w)==5 && !scenic_area(w,2));
    {const std::vector<Op> l=scenic_rescue(w);CHECK(l.size()==5);for(const Op &o:l)CHECK(o.kind==OpKind::ScenicSet && !o.b && scenic_place_ok(w,o.c,o.a) && apply_scenic(w,o));CHECK(scenic_rescue(w).empty() && scenic_marks(w)==5);}
    // 전법서: a place set is one where it lies; an area without land is found and given the nearest that has
    field<uint8_t>(book_at(w,4),BookThere+1)=0;field<uint16_t>(book_at(w,4),BookArea+2)=2;
    CHECK(!book_area(w,4,1) && apply_structure_op(w,{OpKind::BookPlace,4,1,2}) && book_area(w,4,1)==2 && field<uint8_t>(book_at(w,4),BookThere+1)==1 && !book_area(w,4,5) && !book_area(w,31,0));
    CHECK(hidden_rescue(w,true).empty() && apply_structure_op(w,{OpKind::BookPlace,4,0,3}));   // area 3 has no cell in this world
    {const std::vector<Op> l=hidden_rescue(w,true);CHECK(l.size()==1 && l[0].kind==OpKind::BookPlace && l[0].a==4 && l[0].b==0 && l[0].c==1);}   // not 2: the book is there already
    {uint8_t *t=treasure_at(w,5);if(!t)t=f.make(off::TreasureTable,5,0x100);t[off::TreasureKind]=1;t[off::TreasureState]=2;field<uint16_t>(t,off::TreasureLocation)=3;
     const std::vector<Op> l=hidden_rescue(w,false);CHECK(l.size()==1 && l[0].kind==OpKind::TreasureOwner && l[0].a==5 && l[0].c>=TreasureHidden+1 && l[0].c<=TreasureHidden+2);
     if(l.size()==1)CHECK(apply_structure_op(w,l[0]) && t[off::TreasureState]==2 && hidden_rescue(w,false).empty());}
    // 천시: bit 3 of force +0x12, no other
    uint8_t &marks=field<uint8_t>(force_at(w,1),ForceMarks);marks=0x36;
    CHECK(!read_force_field(w,1,ForceFieldFortune) && apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldFortune,1}) && marks==0x3E && read_force_field(w,1,ForceFieldFortune)==1 && apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldFortune,0}) && marks==0x36);
    CHECK(!op_valid({OpKind::ForceSet,1,ForceFieldFortune,2}));
    // 사실/가상 of the body: off always, on only where the scenario is one of history (kind 1); what is not the known layout stays as it is
    for(uint32_t kind:{0u,1u,2u,3u})for(uint32_t was:{0u,1u,7u})for(int want:{-1,0,1}) {
        std::vector<uint8_t> d(0x80,0);field<uint32_t>(d.data(),off::WorldKind)=kind;field<uint32_t>(d.data(),off::WorldFact)=was;patch_world_data(d.data(),L"",0,194,0,0,want);
        const uint32_t now=field<uint32_t>(d.data(),off::WorldFact);const bool may=kind<=2 && was<=1 && (want==0 || (want==1 && kind==1));CHECK(now==(may?static_cast<uint32_t>(want):was));
    }
}
