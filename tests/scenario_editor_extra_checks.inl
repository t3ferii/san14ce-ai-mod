// traits1227: the traits 356..1355 in the editor's model, with a package that is a table in this file (the real one: tests/extra_traits_fixture.cpp and the bench).
// A new game, a save and a load of it, the package gone, another game after it, a step taken back. Not an in-game check.
struct Package {
    std::vector<uint8_t> objects=std::vector<uint8_t>(1000*0xE8,0);std::vector<ExtraCell> rows=std::vector<ExtraCell>(8192*16);std::vector<uint16_t> bases=std::vector<uint16_t>(LastTrait+1,0);World w{};unsigned made=0,settled=0;
};
static Package *package;
static int package_make(uint32_t n,uint32_t base) {
    if(!extra_number(n) || base>255)return 0;
    uint8_t *t=&package->objects[(n-FirstExtraTrait)*0xE8];memset(t+0x10,0,0xD8);field<uint16_t>(t,8)=static_cast<uint16_t>(n);package->bases[n]=static_cast<uint16_t>(base);++package->made;
    if(base)if(uint8_t *o=trait_at(package->w,base))memcpy(t+0x10,o+0x10,0xB8);
    return 1;
}
static void package_settle(uint32_t n) {uint8_t *t=&package->objects[(n-FirstExtraTrait)*0xE8];field<uint8_t>(t,off::TraitFlags)|=TraitOpen;++package->settled;}
static void package_on(Package &k,const World &w) {   // as the DLL does it at a start and a load: clear, then the table
    package=&k;k.w=w;std::fill(k.objects.begin(),k.objects.end(),static_cast<uint8_t>(0));std::fill(k.rows.begin(),k.rows.end(),ExtraCell{0,0});std::fill(k.bases.begin(),k.bases.end(),static_cast<uint16_t>(0));
    trait_room=TraitRoom{};trait_room.last=LastTrait;trait_room.objects=k.objects.data();trait_room.object_size=0xE8;trait_room.rows=k.rows.data();trait_room.people=8192;trait_room.cells=16;trait_room.bases=k.bases.data();trait_room.make=&package_make;trait_room.settle=&package_settle;
}
static void package_off() {trait_room=TraitRoom{};learn_extra_traits({});package=nullptr;}
static void extra_world(Fake &f) {
    build_people(f,200);const World w=f.world();
    for(unsigned t=1;t<=255;++t) {
        uint8_t *o=trait_at(w,t);field<uint8_t>(o,off::TraitFlags)=TraitOpen|2;field<uint8_t>(o,off::TraitColor)=static_cast<uint8_t>(1+t%3);field<uint16_t>(o,off::TraitName)=static_cast<uint16_t>(0xAC00+t);
        if(t!=79) {field<uint8_t>(o,off::TraitCond)=static_cast<uint8_t>(t%40);field<uint8_t>(o,off::TraitEffect)=static_cast<uint8_t>(1+t%100);field<int16_t>(o,off::TraitEffect+2)=static_cast<int16_t>(t);}   // 79 works by its number
    }
}
static bool extra_ops(const World &w,const std::vector<Op> &ops) {   // as live_keyed and the start do it
    admit_extra_traits(ops);bool all=true;
    for(const Op &o:ops) {const bool ok=op_valid(o) && (o.kind==OpKind::TraitDef?apply_trait_def(w,o):o.kind==OpKind::TraitName?apply_trait_name(w,o):o.kind==OpKind::PersonFieldSet?apply_person_field(w,o):true);all=all && ok;}
    return all;
}
static std::vector<uint16_t> stored_all(const World &w) {std::vector<uint16_t> v;for(unsigned n=1;n<=MaxPerson;++n)if(uint8_t *p=person_num(w,n))for(const uint32_t t:stored_trait_row(p))v.push_back(static_cast<uint16_t>(t));return v;}
static Op give(unsigned n,unsigned slot,uint32_t t) {return Op{OpKind::PersonFieldSet,n,FieldTrait+slot,t};}
static Op after(unsigned n,unsigned base) {return Op{OpKind::TraitDef,n,TraitFieldBase,base};}
static void test_extra_traits() {
    package_off();CHECK(last_trait()==MaxTrait && extra_trait_object(356)==nullptr && !extra_made(356));
    CHECK(op_valid(after(356,79)) && op_valid(after(1355,0)) && op_valid(after(1355,255)) && !op_valid(after(1356,1)) && !op_valid(after(356,256)) && !op_valid(after(355,1)) && !op_valid(after(5,1)));
    CHECK(op_valid(give(13,8,1355)) && !op_valid(give(13,0,1356)) && op_valid({OpKind::TraitDef,700,TraitFieldFlags,0x1F}) && !op_valid({OpKind::TraitDef,300,TraitFieldFlags,0x1F}));
    CHECK(!op_valid({OpKind::PostTrait,3,0,356}) && !op_valid({OpKind::TreasureTrait,3,0,356}) && !op_valid({OpKind::PolicyTrait,3,1,356}));   // what a post, a treasure or a policy gives stays among the original's
    Fake f;extra_world(f);const World w=f.world();Package k;package_on(k,w);learn_extra_traits({});
    CHECK(last_trait()==LastTrait && k.made==0 && free_extra_trait()==356 && free_new_trait(w,79)==356 && free_new_trait(w,0)==355 && free_new_trait(w,300)==355);
    // ---- the same trait, another strength for one officer: 13 has 20 as the game knows it, 14 has 356 (made after 20, 45% instead of 20%), 21 has 79 made anew
    std::vector<Op> list={give(13,0,20),after(356,20),{OpKind::TraitDef,356,6,45},give(14,0,356),after(357,79),{OpKind::TraitName,357,0,0xB098u|(0xB2E4u<<16)},give(21,0,357),after(358,0),{OpKind::TraitDef,358,2,7},{OpKind::TraitDef,358,6,12},give(21,1,358),give(21,2,30)};
    CHECK(extra_ops(w,list));
    uint8_t *a=P(f,13),*b=P(f,14),*c=P(f,21);
    CHECK(trait_row(a)[0]==20 && trait_row(b)[0]==356 && trait_row(c)[0]==357 && trait_row(c)[1]==358 && trait_row(c)[2]==30);
    CHECK(stored_trait_row(a)[0]==20 && stored_trait_row(b)[0]==20 && stored_trait_row(c)[0]==79 && stored_trait_row(c)[1]==0 && stored_trait_row(c)[2]==30);
    CHECK(field<int16_t>(trait_at(w,20),off::TraitEffect+2)==20 && field<int16_t>(trait_at(w,356),off::TraitEffect+2)==45 && field<uint8_t>(trait_at(w,356),off::TraitEffect)==field<uint8_t>(trait_at(w,20),off::TraitEffect));
    CHECK(trait_holders(w,20)==std::vector<unsigned>{13} && trait_holders(w,356)==std::vector<unsigned>{14} && trait_holders(w,358)==std::vector<unsigned>{21} && trait_holders(w,79).empty());
    CHECK(trait_name(w,357).substr(0,2)==L"\uB098\uB2E4" && trait_name(w,356)==trait_name(w,20) && trait_base(356)==20 && trait_base(357)==79 && !settled_trait(357) && settled_trait(358) && settled_trait(300) && !settled_trait(20));
    CHECK(free_new_trait(w,357)==359 && free_new_trait(w,358)==355 && !extra_ops(w,{give(13,3,900)}) && trait_row(a)[3]==0);   // 900: nobody made it
    for(const uint16_t v:stored_all(w))CHECK(v<=MaxTrait);
    // ---- 226DB0: a number twice empties all nine. The trait and what was made after it side by side
    CHECK(extra_ops(w,{give(13,1,356)}) && trait_row(a)[0]==20 && trait_row(a)[1]==356 && stored_trait_row(a)[1]==0);
    CHECK(extra_ops(w,{after(360,20),give(13,2,360)}) && trait_row(a)[2]==360 && stored_trait_row(a)[2]==0);
    CHECK(extra_ops(w,{give(13,0,0)}) && trait_row(a)[0]==0 && trait_row(a)[1]==356 && trait_row(a)[2]==360 && stored_trait_row(a)[1]==20 && stored_trait_row(a)[2]==0);   // the first of them holds the base now
    list.insert(list.end(),{after(360,20),give(13,0,0),give(13,1,356),give(13,2,360)});
    // ---- a base the player switches off is not stored either (bit 4 of a held trait off empties all nine too)
    CHECK(extra_ops(w,{{OpKind::TraitDef,79,TraitFieldFlags,2}}) && refresh_extra_rows(w)==1 && stored_trait_row(c)[0]==0 && trait_row(c)[0]==357 && trait_row(c)[2]==30);
    CHECK(extra_ops(w,{{OpKind::TraitDef,79,TraitFieldFlags,0x12}}) && refresh_extra_rows(w)==1 && stored_trait_row(c)[0]==79 && trait_row(c)[0]==357 && refresh_extra_rows(w)==0);
    // ---- a save and its load: the stored numbers alone come back, the edits are in the file beside them
    EditSet mark;mark.name=L"추가";mark.base=2;for(const Op &o:list)CHECK(mark.put(o));
    EditSet read;unsigned skipped=9;CHECK(parse(serialize(mark),read,&skipped) && !skipped && read.ops.size()==mark.ops.size());
    const TraitRow want[3]={trait_row(a),trait_row(b),trait_row(c)};
    const auto load=[&](bool with) {if(with)package_on(k,w);else trait_room=TraitRoom{};learn_extra_traits({});learn_extra_traits(read.ops);};
    load(true);CHECK(trait_row(b)[0]==20 && trait_row(c)[0]==79);unsigned lost=9;
    CHECK(rebuild_extra_rows(w,read.ops,9,&lost)==5 && !lost && trait_row(a)==want[0] && trait_row(b)==want[1] && trait_row(c)==want[2]);
    CHECK(rebuild_extra_rows(w,read.ops,9,&lost)==5 && trait_row(c)==want[2]);   // once more is the same
    // the game gave him other traits meanwhile: what stands there now stays, ours come where their base or an empty slot is
    field<uint16_t>(c,off::PersonTraits)=44;field<uint16_t>(c,off::PersonTraits+6)=79;field<uint16_t>(b,off::PersonTraits)=0;load(true);
    CHECK(rebuild_extra_rows(w,read.ops,9,&lost)==4 && lost==1);
    CHECK(trait_row(c)[0]==44 && trait_row(c)[3]==357 && trait_row(c)[1]==358 && trait_row(c)[2]==30 && trait_row(b)[0]==0);
    field<uint16_t>(c,off::PersonTraits)=79;field<uint16_t>(c,off::PersonTraits+6)=0;field<uint16_t>(b,off::PersonTraits)=20;
    // ---- no package (switched off, DLL taken away): the traits of the original they were made after, the original's own data untouched
    load(false);CHECK(trait_at(w,356)==nullptr && trait_row(b)[0]==20 && trait_row(c)[0]==79 && trait_row(c)[1]==0 && trait_row(c)[2]==30 && rebuild_extra_rows(w,read.ops,9)==0 && refresh_extra_rows(w)==0);
    CHECK(extra_ops(w,{give(12,0,356)}) && trait_row(P(f,12))[0]==20 && !extra_ops(w,{{OpKind::TraitDef,356,6,45}}) && extra_ops(w,{give(12,0,0)}));   // a new game without it
    CHECK(free_new_trait(w,20)==355);
    // ---- another game after this one: nothing of ours is left
    package_on(k,w);learn_extra_traits({});CHECK(!extra_made(356) && !extra_in_use(356) && trait_row(b)[0]==20 && rebuild_extra_rows(w,{},9)==0 && free_extra_trait()==356);
    // ---- a step taken back: the bytes return, then the edits that are left are learned
    learn_extra_traits(read.ops);std::vector<uint8_t> kept(trait_at(w,356),trait_at(w,356)+0xE8);const uint16_t base=k.bases[356];std::vector<Op> without;for(const Op &o:read.ops)if(!names_number(o,NumberTrait,356))without.push_back(o);
    memset(trait_at(w,356)+off::TraitName,0,0xB0);learn_extra_traits(without);CHECK(!extra_made(356) && !extra_in_use(356) && k.bases[356]==0);
    memcpy(trait_at(w,356)+off::TraitName,&kept[off::TraitName],0xB0);learn_extra_traits(read.ops);CHECK(extra_made(356) && k.bases[356]==base && !memcmp(trait_at(w,356)+off::TraitName,&kept[off::TraitName],0xB0));
    package_off();
}
// The words of the screen for one of ours: what the game does for the number of the original is said for the copy.
static void test_extra_words() {
    Fake f;extra_world(f);const World w=f.world();Package k;package_on(k,w);learn_extra_traits({});
    CHECK(extra_ops(w,{after(400,79),after(401,25),after(402,0),{OpKind::TraitDef,402,0,9},{OpKind::TraitDef,402,1,5},{OpKind::TraitDef,402,2,7},after(403,20),{OpKind::TraitDef,403,0,9},{OpKind::TraitDef,403,1,4}}));
    CHECK(!names::new_trait(400) && names::new_trait(402) && names::new_trait(300) && !names::new_trait(20) && names::id_coded_trait(400)==names::id_coded_trait(79) && names::id_coded_trait(401)==names::id_coded_trait(25) && !names::id_coded_trait(402));
    CHECK(names::radius_from_value(402,9) && names::radius_from_value(403,9) && names::radius_from_value(300,10) && !names::radius_from_value(20,9));
    uint8_t *t=trait_at(w,400);CHECK(names::trait_problems(names::trait_view(t,400)).size()==names::trait_problems(names::trait_view(trait_at(w,79),79)).size());
    package_off();
}
static void test_extra_moves() {   // a preset, a shared file: the numbers find another place, the base goes with them
    Fake f;extra_world(f);const World w=f.world();Package k;package_on(k,w);learn_extra_traits({});
    const std::vector<Op> here={after(356,20),{OpKind::TraitDef,356,6,45},give(14,0,356)};CHECK(extra_ops(w,here));
    std::vector<Op> come={after(356,79),{OpKind::TraitName,356,0,0xB098},{OpKind::TraitDef,356,6,3},give(21,0,356)};Numbers n;
    const unsigned lost=find_places(come,n,[&](unsigned kind,uint32_t v) {return kind==NumberTrait?extra_number(v)?extra_made(v):trait_in_use(w,v):new_person_in_use(w,v);},[](unsigned,uint32_t) {return 0u;});renumber(come,n);
    CHECK(!lost && come[0].a!=356 && extra_number(come[0].a) && come[0].c==79 && come[1].a==come[0].a && come[2].a==come[0].a && come[3].c==come[0].a);
    CHECK(extra_ops(w,come) && trait_row(P(f,21))[0]==come[0].a && stored_trait_row(P(f,21))[0]==79 && trait_row(P(f,14))[0]==356 && trait_base(356)==20);
    // the maker's file: base and fields are in it
    std::vector<Op> file={give(21,0,come[0].a)};embed_own(w,file,[](unsigned) {return std::wstring();},[](unsigned,uint32_t) {return 0u;});
    const Op *base=nullptr;for(const Op &o:file)if(o.kind==OpKind::TraitDef && o.b==TraitFieldBase)base=&o;CHECK(base && base->c==79);for(const Op &o:file)CHECK(op_valid(o));
    // the same scenario on a PC without the package: the number stays, the officer has the original's
    package_off();std::vector<Op> plain=come;Numbers m;find_places(plain,m,[&](unsigned kind,uint32_t v) {return kind==NumberTrait?trait_in_use(w,v):new_person_in_use(w,v);},[](unsigned,uint32_t) {return 0u;});renumber(plain,m);
    CHECK(plain[0].a==come[0].a);learn_extra_traits(plain);CHECK(apply_person_field(w,plain[3]) && trait_row(P(f,21))[0]==79);
    package_off();
}
static void test_extra_follow() {   // a save goes on with the scenario changed since
    Fake f;extra_world(f);const World w=f.world();Package k;package_on(k,w);learn_extra_traits({});for(unsigned id=1;id<=3;++id)f.make(off::TreasureTable,id,0x80);
    EditSet mark;mark.name=L"C";mark.base=2;mark.file=L"C.s14scn";for(const Op &o:{after(356,20),Op{OpKind::TraitDef,356,6,45},give(14,0,356),after(357,30),give(13,0,357)})CHECK(mark.put(o));
    CHECK(extra_ops(w,mark.ops));
    EditSet now;now.name=L"C";now.base=2;now.file=mark.file;for(const Op &o:{after(356,20),Op{OpKind::TraitDef,356,6,60},give(14,0,356),after(358,40),Op{OpKind::TraitDef,358,6,9},give(21,0,358)})CHECK(now.put(o));
    learn_extra_traits(mark.ops);rebuild_extra_rows(w,mark.ops,9);EditSet live=mark;follow_scenario(w,live,now);learn_extra_traits(live.ops);refresh_extra_rows(w);extra_ops(w,live.ops);
    CHECK(trait_row(P(f,14))[0]==356 && field<int16_t>(trait_at(w,356),off::TraitEffect+2)==60);
    const uint32_t got=trait_row(P(f,21))[0];CHECK(extra_number(got) && trait_base(got)==40 && got!=357 && field<int16_t>(trait_at(w,got),off::TraitEffect+2)==9 && stored_trait_row(P(f,21))[0]==40);
    CHECK(trait_row(P(f,13))[0]==357 && trait_base(357)==30);   // the file does not have it any more, the officer of the save does
    for(const Op &o:live.ops)CHECK(op_valid(o));
    package_off();
}
