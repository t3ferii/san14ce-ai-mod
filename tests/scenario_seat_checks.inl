// map1224-39: a force of another scenario takes a city here (src/scenario_seat.h). Mock worlds and made-up files; not an in-game check.
static std::wstring seat_name(uint8_t *p) {return L"무장"+std::to_wstring(person_number(p));}
static bool seat_run(const World &w,EditSet &e,const std::vector<Op> &ops) {bool all=true;for(const Op &o:ops)if(!live_op(w,e,o)) {all=false;printf("   seat op %s %u %u %u refused\n",op_word(o.kind),o.a,o.b,o.c);}return all;}
static void test_seat_roster() {
    LateHold hold;Fake f;World w;late_world(f,w);const Roster r=roster_of(w,seat_name);CHECK(r.size()>=2);
    size_t total=0;for(const SeatForce &s:r) {
        SeatForce b;CHECK(read_roster_line(roster_line(s),b) && b.ruler==s.ruler && b.color==s.color && b.rank==s.rank && b.kingdom==s.kingdom && b.city==s.city && b.name==s.name && b.people.size()==s.people.size());
        for(size_t i=0;i<b.people.size() && i<s.people.size();++i)CHECK(b.people[i].number==s.people[i].number && b.people[i].status==s.people[i].status && b.people[i].post==s.people[i].post && b.people[i].loyalty==s.people[i].loyalty);
        total+=s.people.size();CHECK(force_led_by(w,s.ruler) && !force_led_by(w,109));
    }
    CHECK(total>=6);
    SeatForce x;for(const char *bad:{"","10","10 1 0 0 1","10 1 0 0 1 ","10 1 0 0 1 11:4:73:90 가","10 1 0 0 1 10:1:73:90,10:4:73:90 가","10 1 0 0 1 10:1:73","10 1 0 0 1 10:9:73:90 가","10 1 0 0 1 10:1:73:90x","a 1 0 0 1 10:1:73:90","10 1 99 0 1 10:1:73:90 가","10 1 0 999 1 10:1:73:90 가","-1 1 0 0 1 10:1:73:90 가"})CHECK(!read_roster_line(bad,x));
    CHECK(read_roster_line("10 1 0 0 1 10:1:73:90",x) && x.name.empty() && x.people.size()==1);
    Scenario s,b;s.name=L"명단";s.base=2;for(const SeatForce &one:r)s.roster.push_back(roster_line(one));unsigned skipped=9;
    CHECK(parse_scenario(serialize_scenario(s),b,&skipped) && !skipped && b.roster==s.roster);
}
static std::string seat_file() {   // tables 1..4 and the officers, as in a scenario file
    using namespace seat_body;std::string b(668563,'\0');const auto u32=[&](size_t at,uint32_t v){memcpy(&b[at],&v,4);};const auto u16=[&](size_t at,uint32_t v){memcpy(&b[at],&v,2);};
    size_t at=Chain;const unsigned n[4]={52,11,52,52};size_t start[4];
    for(unsigned t=0;t<4;++t) {u32(at,t+1);u32(at+4,n[t]);start[t]=at+8;at+=8+static_cast<size_t>(n[t])*Rows[t];}
    u32(PersonAt-8,10);u32(PersonAt-4,PersonRows);
    for(unsigned k=0;k<PersonRows;++k) {u16(PersonAt+k*PersonRow+0x96,k);b[PersonAt+k*PersonRow+0xA1]=static_cast<char>(StFree);}
    for(const auto &x:{std::array<unsigned,3>{3,500,20},std::array<unsigned,3>{7,700,30}}) {u16(start[2]+x[0]*329,x[1]);b[start[2]+x[0]*329+0x36]=5;b[start[2]+x[0]*329+0x38]=static_cast<char>(x[2]);}
    b[start[3]+9*4]=3;b[start[3]+10*4]=3;b[start[3]+11*4]=7;   // corps 9 and 10 serve force 3, corps 11 force 7
    const auto man=[&](unsigned who,unsigned corps,unsigned st,unsigned home){const size_t p=PersonAt+who*PersonRow;b[p+0x9C]=static_cast<char>(corps);b[p+0x9D]=static_cast<char>(home);b[p+0xA1]=static_cast<char>(st);b[p+0xA2]=static_cast<char>(FreePost);b[p+0xA3]=88;};
    man(500,9,StRuler,4);man(501,9,StPlain,4);man(502,10,StViceroy,5);man(700,11,StPlain,6);man(701,11,StPlain,6);   // 700: named as a ruler, does not rule
    u16(PersonAt+500*PersonRow,L'유');u16(PersonAt+500*PersonRow+0x0E,L'비');
    return b;
}
static void test_seat_body() {
    using namespace seat_body;const std::string original=seat_file();const Roster r=roster_from_body(original);
    CHECK(r.size()==1);if(r.size()!=1)return;
    CHECK(r[0].ruler==500 && r[0].color==20 && r[0].rank==5 && r[0].city==4 && r[0].name==L"유비" && r[0].people.size()==3 && r[0].people[2].number==502 && r[0].people[1].loyalty==88);
    CHECK(roster_from_body("").empty() && roster_from_body(original.substr(0,original.size()/2)).empty());std::string broken=original;broken[Chain]=9;CHECK(roster_from_body(broken).empty());
    // what an imported scenario changed of them
    std::string mine=original;const size_t p=PersonAt+501*PersonRow,q=PersonAt+900*PersonRow;
    mine[p+0xA6+1]=99;mine[p+0xB0]=static_cast<char>(0x2C);mine[p+0xB1]=1;mine[p+0xC6]=static_cast<char>(174);mine[p+0x114]=static_cast<char>(0xFB);mine[p+0x115]=static_cast<char>(0xFF);mine[p+0xE8]=static_cast<char>(0xF4);mine[p+0xE9]=1;mine[p+0x0E]=static_cast<char>(L'갑'&0xFF);mine[p+0x0F]=static_cast<char>(L'갑'>>8);mine[q+0xA6]=77;
    std::vector<Op> ops={{OpKind::TraitDef,300,2,3},{OpKind::TraitDef,301,2,3},{OpKind::TacticDef,174,0,3},{OpKind::PersonFieldSet,502,FieldStat,50},{OpKind::PersonFieldSet,502,FieldLoyalty,10},{OpKind::PersonFieldSet,900,FieldStat,51},{OpKind::BaseOwner,4,3,0},{OpKind::NumberTag,NumberTrait,300,77},{OpKind::NumberTag,NumberTrait,301,78},{OpKind::PersonRelation,502,0,3009}};
    unsigned lost=9;const std::vector<Op> d=seat_data(ops,mine,original,{500,501,502},0,lost);
    const auto has=[&](const Op &o){return std::any_of(d.begin(),d.end(),[&](const Op &e){return e.kind==o.kind && e.a==o.a && e.b==o.b && e.c==o.c;});};
    CHECK(!lost && has({OpKind::PersonFieldSet,501,FieldStat+1,99}) && has({OpKind::PersonFieldSet,501,FieldTrait,300}) && has({OpKind::PersonFieldSet,501,FieldTactic,174}) && has({OpKind::PersonFieldSet,501,50,15}) && has({OpKind::PersonRelation,501,0,500}));
    CHECK(has({OpKind::TraitDef,300,2,3}) && has({OpKind::NumberTag,NumberTrait,300,77}) && has({OpKind::TacticDef,174,0,3}) && has({OpKind::PersonFieldSet,502,FieldStat,50}));
    bool named=false;for(const Op &o:d) {named=named || (o.kind==OpKind::Text && o.a==501 && o.b==TextGiven && text_of(o.c)==L"갑");CHECK(o.a!=900 && o.a!=301 && o.kind!=OpKind::BaseOwner && !(o.kind==OpKind::PersonFieldSet && o.b==FieldLoyalty) && !(o.kind==OpKind::PersonRelation && o.c==3009));}
    CHECK(named && seat_data({},original,original,{500,501},0,lost).empty() && !lost);
}
static std::vector<uint8_t *> seat_forces;   // the game's own check (331780) calls a force without a ruler dead; a mock without it hid map1224-68
static bool seat_valid(uint8_t *o) {return std::find(seat_forces.begin(),seat_forces.end(),o)==seat_forces.end() || field<uint16_t>(o,off::ForceRuler)!=0;}
static void seat_like_game(World &w) {seat_forces.clear();for(unsigned f=1;f<=MaxForce;++f)if(uint8_t *o=*reinterpret_cast<uint8_t **>(w.root+off::ForceTable+static_cast<size_t>(f)*8))seat_forces.push_back(o);w.valid=&seat_valid;}
// map1224-67: a scenario file changed by hand. Who serves whom and where he stands is the same after it, and a second time finds nothing.
static void test_tidy() {
    Fake f;build(f);World w=f.world();const auto post=[&](unsigned n)->uint8_t & {return field<uint8_t>(P(f,n),off::PersonPost);};
    for(unsigned n:{10u,11u,12u,13u,14u,20u,21u})post(n)=static_cast<uint8_t>(FreePost);post(12)=post(13)=5;
    field<uint8_t>(force_at(w,1),off::ForceFriendBase+2)=40;field<uint8_t>(force_at(w,1),off::ForceAllianceBase+2)=0;   // 2 -> 1 is 80 with an alliance
    field<uint16_t>(base_at(w,2),off::BaseGovernor)=0;
    uint8_t *dead=P(f,40);field<uint8_t>(dead,off::PersonStatus)=StDead;field<uint16_t>(dead,off::PersonHome)=field<uint16_t>(dead,off::PersonLocation)=2;field<uint16_t>(P(f,13),off::PersonLikes)=40;field<uint16_t>(P(f,14),off::PersonSpouse)=21;
    field<uint16_t>(P(f,21),relation_offset(RelFather))=40;uint8_t *sword=f.make(off::TreasureTable,7,0x80);field<uint8_t>(sword,off::TreasureState)=1;field<uint8_t>(sword,off::TreasureKind)=1;field<uint16_t>(sword,off::TreasureOwner)=40;
    // force 3 is only a name: its ruler serves 1 and its corps holds a city without people
    field<uint16_t>(force_at(w,3),off::ForceRuler)=13;uint8_t *c=corps_at(w,4);field<uint8_t>(c,off::CorpsForce)=3;field<uint8_t>(c,off::CorpsOrder)=1;field<uint16_t>(c,off::CorpsLeader)=13;
    field<uint8_t>(base_at(w,3),off::BaseCorps)=4;field<uint8_t>(building_at(w,3),off::BuildingOwner)=3;
    std::vector<unsigned> was;each_person(w,[&](unsigned n,uint8_t *p) {if(field<uint8_t>(p,off::PersonStatus)!=StDead) {was.push_back(n);was.push_back(person_force_of(w,p));was.push_back(field<uint16_t>(p,off::PersonHome));was.push_back(field<uint16_t>(p,off::PersonLocation));}});
    const Op tidy{OpKind::Tidy,0,0,0};CHECK(op_valid(tidy) && !op_valid({OpKind::Tidy,1,0,0}) && structural_op(OpKind::Tidy) && apply_structure_op(w,tidy));
    std::vector<unsigned> now;each_person(w,[&](unsigned n,uint8_t *p) {if(field<uint8_t>(p,off::PersonStatus)!=StDead) {now.push_back(n);now.push_back(person_force_of(w,p));now.push_back(field<uint16_t>(p,off::PersonHome));now.push_back(field<uint16_t>(p,off::PersonLocation));}});
    CHECK(was==now);
    CHECK(post(12)==5 && post(13)==FreePost);
    CHECK(read_diplo(w,1,2,DiploFriend)==80 && read_diplo(w,2,1,DiploFriend)==80 && read_diplo(w,1,2,DiploAlliance)==1 && read_diplo(w,2,1,DiploAlliance)==1);
    CHECK(field<uint16_t>(base_at(w,2),off::BaseGovernor)==20 && !field<uint16_t>(dead,off::PersonHome) && !field<uint16_t>(dead,off::PersonLocation) && !field<uint16_t>(P(f,13),off::PersonLikes));
    CHECK(field<uint16_t>(P(f,21),off::PersonSpouse)==14 && field<uint16_t>(sword,off::TreasureOwner)==21 && field<uint8_t>(sword,off::TreasureState)==1);
    CHECK(!force_alive(w,3) && !corps_force(w,4) && base_force(w,3)==1 && field<uint8_t>(building_at(w,3),off::BuildingOwner)==1);
    CHECK(!tidy_world(w).all() && !settle_world(w).all());
    EditSet s;CHECK(s.put(tidy) && s.put(tidy) && s.ops.size()==1);EditSet back;unsigned bad=9;CHECK(parse(serialize(s),back,&bad) && !bad && back.ops.size()==1 && back.ops[0].kind==OpKind::Tidy);
}
// audit1226-3: 간웅 is one force with everything and an empty one, which keeps the game from being over on its second turn (429F90). The empty one stays, however often
// it is put straight; the tribes do not count as rivals.
static void test_tidy_last_rival() {
    for(unsigned tribe=0;tribe<2;++tribe) {
        Fake f;build(f);World w=f.world();
        for(unsigned n:{20u,21u}) {field<uint8_t>(P(f,n),off::PersonStatus)=StPlain;field<uint8_t>(P(f,n),off::PersonCorps)=1;}   // everybody of force 2 serves 1; its name and its city stay
        if(tribe) {   // a tribe with its own ruler
            field<uint16_t>(force_at(w,FirstTribeForce),off::ForceRuler)=40;uint8_t *c=corps_at(w,5),*p=P(f,40);field<uint8_t>(c,off::CorpsForce)=static_cast<uint8_t>(FirstTribeForce);field<uint8_t>(c,off::CorpsOrder)=1;
            field<uint16_t>(c,off::CorpsLeader)=40;field<uint8_t>(p,off::PersonCorps)=5;field<uint8_t>(p,off::PersonStatus)=StRuler;
        }
        CHECK(person_force_of(w,force_ruler(w,2))==1 && base_force(w,2)==2);
        for(unsigned again=0;again<2;++again) {CHECK(!tidy_world(w).forces);settle_world(w);CHECK(force_alive(w,1) && force_alive(w,2) && base_force(w,2)==2 && force_alive(w,FirstTribeForce)==(tribe!=0));}
    }
}
// audit1226-30: an officer of force 2 lives in a city of force 1. The game moves him as soon as it has read the file (226DB0), so he is seen as one of force 1 here:
// the post he shares with one of its own goes to the one who was there, whatever the numbers and 통솔 say. A ruler is left where he is.
static void test_tidy_foreign_home() {
    for(unsigned first=0;first<2;++first) {
        Fake f;build(f);World w=f.world();const auto post=[&](unsigned n)->uint8_t & {return field<uint8_t>(P(f,n),off::PersonPost);};
        for(unsigned n:{10u,11u,12u,13u,14u,20u,21u})post(n)=static_cast<uint8_t>(FreePost);
        const unsigned guest=21,own=first?14u:12u,seat=field<uint16_t>(P(f,own),off::PersonHome);post(guest)=post(own)=5;field<uint8_t>(P(f,guest),0xEC)=99;field<uint8_t>(P(f,own),0xEC)=10;
        CHECK(person_force(w,guest)==2 && person_force(w,own)==1 && base_force(w,seat)==1);
        field<uint8_t>(P(f,guest),off::PersonStatus)=StPlain;field<uint16_t>(P(f,guest),off::PersonHome)=field<uint16_t>(P(f,guest),off::PersonLocation)=static_cast<uint16_t>(seat);
        const uint8_t king=field<uint8_t>(P(f,20),off::PersonCorps);const Tidied t=tidy_world(w);settle_world(w);
        CHECK(t.moved==1 && t.posts==1 && person_force(w,guest)==1 && field<uint8_t>(P(f,guest),off::PersonCorps)==field<uint8_t>(base_at(w,seat),off::BaseCorps));
        CHECK(post(own)==5 && post(guest)==FreePost && field<uint16_t>(P(f,guest),off::PersonHome)==seat && field<uint8_t>(P(f,20),off::PersonCorps)==king);
        CHECK(!tidy_world(w).all() && !settle_world(w).all());
    }
}
static void test_free_forces() {
    LateHold hold;Fake f;World w;late_world(f,w);for(unsigned k=1;k<=MaxForce;++k)if(!*reinterpret_cast<uint8_t **>(w.root+off::ForceTable+static_cast<size_t>(k)*8))f.make(off::ForceTable,k);
    seat_like_game(w);unsigned alive=0;for(unsigned k=1;k<=MaxForce;++k)alive+=!tribe_force_number(k) && k<MaxForce && force_alive(w,k);
    CHECK(alive>=2 && free_forces(w)==45-alive);
    std::vector<uint8_t *> filled;for(unsigned k=1;k<=45;++k)if(uint8_t *o=*reinterpret_cast<uint8_t **>(w.root+off::ForceTable+static_cast<size_t>(k)*8))if(!field<uint16_t>(o,off::ForceRuler)) {field<uint16_t>(o,off::ForceRuler)=1;filled.push_back(o);}
    CHECK(!free_forces(w));field<uint16_t>(filled.at(0),off::ForceRuler)=0;CHECK(free_forces(w)==1);   // full, then one ended: there is room again
}
static void test_seat_world() {
    for(const bool dead:{false,true}) {   // a new force in a city without an owner: its officers come from three places, two stay where they lead
        LateHold hold;Fake f;World w;late_world(f,w);seat_like_game(w);EditSet e;late_state().reset();
        SeatForce s;s.ruler=109;s.color=33;s.rank=3;s.name=L"새 군주";for(unsigned n:{109u,110u,118u,120u,24u,20u})s.people.push_back(SeatPerson{n,n==109?unsigned(StRuler):unsigned(StPlain),FreePost,77});
        if(dead) {field<uint8_t>(person_num(w,120),off::PersonStatus)=StDead;field<uint8_t>(person_num(w,120),off::PersonCorps)=0;field<uint16_t>(person_num(w,120),off::PersonDeath)=190;}
        const unsigned before=free_forces(w);std::vector<Op> prep;CHECK(!new_force_prep(w,109,6,200,prep) && prep.size()==2 && seat_run(w,e,prep) && new_force_allowed(w,109,6));
        CHECK(live_op(w,e,Op{OpKind::NewForce,109,6,33}));const unsigned nf=force_led_by(w,109);CHECK(nf && base_force(w,6)==nf && free_forces(w)+1==before);
        std::vector<Drop> out;const std::vector<Op> ops=seat_people(w,s,nf,6,200,out);CHECK(seat_run(w,e,ops));
        CHECK(out.size()==2 && out[0].why==DropLeads && out[1].why==DropLeads && out[0].op.a==24 && out[1].op.a==20);
        for(unsigned n:{110u,118u,120u}) {uint8_t *p=person_num(w,n);CHECK(person_force_of(w,p)==nf && field<uint16_t>(p,off::PersonHome)==6 && field<uint8_t>(p,off::PersonLoyalty)==77);}
        if(dead)CHECK(field<uint16_t>(person_num(w,120),off::PersonDeath)>200);else CHECK(!late_replay(w,e));   // the world made again has no dead one
        // the same force once more: it stands, so only its officers would go, and they are there
        out.clear();const std::vector<Op> again=seat_people(w,s,nf,6,200,out);for(const Op &o:again)CHECK(o.kind==OpKind::PersonFieldSet);
        // the last city of someone, a ruler, a viceroy, no city
        prep.clear();CHECK(new_force_prep(w,20,7,200,prep)==ForceBusy && new_force_prep(w,24,7,200,prep)==ForceBusy && new_force_prep(w,110,99,200,prep)==ForceNoOne && prep.empty());
    }
    {   // numbers move together: the ruler is a made officer whose number is taken here
        SeatForce s;s.ruler=3001;s.kingdom=49;s.people={SeatPerson{3001,StRuler,FreePost,100},SeatPerson{3002,StPlain,FreePost,80}};Numbers n;n.person[3001]=3055;n.of(NumberKingdom)[49]=51;renumber_seat(s,n);
        CHECK(s.ruler==3055 && s.people[0].number==3055 && s.people[1].number==3002 && s.kingdom==51);
    }
}
// 「관도대전 편집 23」 into an enlarged battle: the owner of a gate the map takes away is written behind the 새 세력.
static void test_gate_owner_after_force() {
    const auto run=[](const std::vector<Op> &late,bool trial,size_t &left) {
        LateHold hold;Fake f;World w;late_world(f,w);EditSet s;s.ops.push_back(Op{OpKind::BaseOwner,55,0,0});s.ops.push_back(Op{OpKind::NewForce,109,4,0});for(const Op &o:late)s.ops.push_back(o);
        const Plant p=plant_places(w,s,{Op{OpKind::BaseVoid,55,2,0}},{},std::vector<uint8_t>(HexCount,1),std::vector<uint16_t>(HexCount,1),[](const Op &){return true;},trial);left=s.ops.size();return p.failed==0 && p.why==DropAfterForce;
    };
    size_t left=0;
    CHECK(run({Op{OpKind::PersonMove,104,2,55}},true,left));   // someone is put into it: still told
    CHECK(!run({Op{OpKind::BaseOwner,55,2,0},Op{OpKind::BaseFieldSet,55,BaseFieldGold,10}},true,left) && left==4);   // a trial run leaves the list alone
    CHECK(!run({Op{OpKind::BaseOwner,55,2,0},Op{OpKind::BaseFieldSet,55,BaseFieldGold,10},Op{OpKind::BaseOwner,56,2,0}},false,left));
}
static void test_real_packs() {   // local730: the lists were written with another seed than file_check has, and the editor gave none of the 33. The real files, with the code the DLL runs.
    CHECK(file_check("san14")==0xbc49d5d9436a67f2ull);   // tools/scenario_packs.py asserts the same number
    const auto read=[](const std::wstring &p,std::string &out) {std::ifstream f(p.c_str(),std::ios::binary);if(!f)return false;out.assign(std::istreambuf_iterator<char>(f),{});return true;};
    const struct {const wchar_t *folder;size_t files;} packs[]={{L"battles",20},{L"seungrii",23}};   // 2026-12-30: nine more battles (v20.2)
    for(const auto &k:packs) {
        const std::string here=__FILE__;const size_t cut=here.find_last_of("\\/");const std::wstring dir=(cut==std::string::npos?std::wstring(L"."):std::wstring(here.begin(),here.begin()+static_cast<std::ptrdiff_t>(cut)))+L"\\..\\assets\\scenarios\\"+k.folder+L"\\";std::string text;
        if(!read(dir+L"list.txt",text)) {printf("scenario pack not here, not checked: %ls\n",k.folder);continue;}   // assets are not in the repository
        const auto rows=parse_pack(text,false);CHECK(rows.size()==k.files);
        for(const PackRow &r:rows) {std::string b;Scenario s;unsigned skipped=0;CHECK(read(dir+r.file,b) && file_check(b)==r.check && parse_scenario(b,s,&skipped) && !skipped && s.name.size()<=8 && s.name+L".s14scn"==r.file);}
    }
}
static void test_scenario_packs() {   // map1224-57·59
    const PackRow a{L"battles",L"관도대전 확대.s14scn",0x0123456789abcdefull},b{L"seungrii",L"간웅 v1.s14scn",7};
    const auto back=parse_pack(pack_text({a,b}),true);CHECK(back.size()==2 && back[0].pack==a.pack && back[0].file==a.file && back[0].check==a.check && back[1].check==7);
    CHECK(parse_pack("san14-scenario-pack 1\n0123456789abcdef x.s14scn\n0123456789abcdef ..\\x.s14scn\n012 y.s14scn\n0123456789abcdef z.txt\n",false).size()==1 && parse_pack("junk\n0123456789abcdef x.s14scn\n",false).empty() && parse_pack("",true).empty());
    // map1225-27: three versions of a scenario on a folder, as packs::look does it
    std::map<std::wstring,std::string> folder;std::vector<PackRow> given;
    const std::wstring file=a.file,near1=L"새 관도대전 확대.s14scn",near2=L"새2 관도대전 확대.s14scn";
    const auto version=[](unsigned n){return "san14-scenario 2\nname 관도대전 확대\nintro "+std::to_string(n)+"\n";};
    const auto give=[&](unsigned n) {
        const std::string fresh=version(n);PackRow r;r.pack=L"battles";r.file=file;r.check=file_check(fresh);
        if(const PackRow *was=pack_row(given,r.pack,r.file))if(was->check==r.check)return std::wstring(L"-");
        const std::wstring at=pack_target(given,r,[&](const std::wstring &f,uint64_t &c){const auto i=folder.find(f);if(i==folder.end())return false;c=file_check(i->second);return true;});
        const auto note=[&](const std::wstring &f,uint64_t c){if(PackRow *g=pack_row(given,r.pack,f))g->check=c;else {PackRow x=r;x.file=f;x.check=c;given.push_back(x);}};
        if(!at.empty()) {const std::string put=at==r.file?fresh:pack_titled(fresh,at);folder[at]=put;note(at,file_check(put));}
        note(r.file,r.check);given=parse_pack(pack_text(given),true);return at;};
    const auto reset=[&]{folder.clear();given.clear();};
    CHECK(give(1)==file && give(1)==L"-" && give(2)==file && folder.size()==1 && folder[file]==version(2));   // not touched: one file, the new one
    reset();give(1);folder.erase(file);CHECK(give(2).empty() && give(3).empty() && folder.empty());           // taken away: stays away
    reset();folder[file]="his";CHECK(give(1).empty() && folder[file]=="his" && folder.size()==1);              // his own of that name, never given
    reset();give(1);folder[file]="changed";                                                                  // changed: his stays, the new one beside it, and that one follows
    CHECK(give(2)==near1 && folder[file]=="changed" && folder[near1]=="san14-scenario 2\nname 새 관도대전 확대\nintro 2\n" && give(2)==L"-");
    CHECK(give(3)==near1 && folder.size()==2 && folder[near1].find("intro 3")!=std::string::npos);
    folder[near1]="changed too";CHECK(give(4)==near2 && folder.size()==3 && folder[near1]=="changed too" && folder[near2].find("name 새2 관도대전 확대\n")!=std::string::npos);
    folder.erase(near2);CHECK(give(5).empty() && folder.size()==2);
    reset();give(1);folder[file]="changed";give(2);folder.erase(file);                                        // audit1226-5: his changed one is gone, the new one beside it is still his to use
    CHECK(give(3)==near1 && folder.size()==1 && folder[near1].find("intro 3")!=std::string::npos);            // it follows the mod, and the one he took away does not come back
    folder[near1]="changed too";CHECK(give(4)==near2 && !folder.count(file) && folder[near1]=="changed too");
    folder.clear();CHECK(give(5).empty() && folder.empty());
    reset();give(1);folder[file]="changed";folder[near1]="his other";CHECK(give(2)==near2 && folder[near1]=="his other");   // a file of his has the place already
    {Scenario s;unsigned skipped=0;CHECK(parse_scenario(pack_titled("san14-scenario 2\r\nname 가\r\nintro 나\r\nbase 4\r\n",near1),s,&skipped) && s.name==L"새 관도대전 확대" && s.intro==L"나" && s.base==4);}
}
static void test_scenario_seat() {test_real_packs();test_scenario_packs();test_tidy();test_tidy_last_rival();test_tidy_foreign_home();test_free_forces();test_seat_roster();test_seat_body();test_seat_world();test_gate_owner_after_force();}
