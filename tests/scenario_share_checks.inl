// map1224-46/47: docs/SCENARIO_SHARE_DESIGN.md section 5, the PC that opens a shared scenario. Mock worlds; not an in-game check.
struct Player {   // the officers and traits the player keeps in the game's own lists: number -> tag, put into a world as 20BBC0 does
    struct One {unsigned number;std::wstring surname,given;unsigned birth,war,trait,face;};std::vector<One> officers;
    static uint32_t tag(const One &o) {return officer_tag(o.surname,o.given,L"",0,o.birth);}
    void put(const World &w,const One &o) const {
        uint8_t *p=new_person_slot(w,o.number);blank_person(p);field<uint16_t>(p,off::PersonNumber)=static_cast<uint16_t>(o.number);put_units(p+0x12,7,o.surname);put_units(p+0x20,7,o.given);write_whole_name(p);
        field<uint16_t>(p,off::PersonAppear)=200;field<uint16_t>(p,off::PersonBirth)=static_cast<uint16_t>(o.birth);field<uint16_t>(p,off::PersonDeath)=250;for(unsigned k=0;k<5;++k) {field<uint8_t>(p,0xEC+k)=static_cast<uint8_t>(o.war);field<uint16_t>(p,0xF8+k*2)=100;}
        field<uint16_t>(p,0x118)=static_cast<uint16_t>(o.trait);field<uint16_t>(p,0xA6)=static_cast<uint16_t>(o.face);field<uint8_t>(p,off::PersonStatus)=StFree;field<uint16_t>(p,off::PersonHome)=1;field<uint16_t>(p,off::PersonLocation)=1;field<uint16_t>(p,off::PersonClan)=static_cast<uint16_t>(o.number);field<uint16_t>(p,0x182)=1;field<uint8_t>(p,off::PersonPost)=static_cast<uint8_t>(FreePost);
        *reinterpret_cast<uint8_t **>(w.root+off::PersonNumbers+static_cast<size_t>(o.number)*8)=p;
    }
    uint32_t tag_of(unsigned kind,uint32_t v) const {if(kind==NumberPerson)for(const One &o:officers)if(o.number==v)return tag(o);return 0;}
    // hook_new_game, then 206760: his own ones come after the edits, the places of the scenario's are left out (hook_fill)
    Numbers open(const World &w,EditSet &s) const {
        Numbers n;for(const unsigned kind:{static_cast<unsigned>(NumberTrait),static_cast<unsigned>(NumberPerson)}) {
            const Tags t=tags_of(s.ops,kind);
            place_numbers_of(s.ops,n,kind,[&](unsigned k,uint32_t v) {return tag_of(k,v)!=0;},[](unsigned,uint32_t) {return false;},[&](unsigned k,uint32_t v)->uint32_t {const uint32_t g=tag_at(t,v);if(g && k==NumberPerson)for(const One &o:officers)if(tag(o)==g)return o.number;return 0;},true);
        }
        renumber(s.ops,n);keep_numbers(s,n);
        for(const Op &o:s.ops)if(o.kind!=OpKind::NumberMap && !map_level(o.kind) && !load_level(o))apply_structure_op(w,o);
        const std::set<uint32_t> made=made_of(s.ops,NumberPerson);for(const One &o:officers)if(!made.count(o.number))put(w,o);
        return n;
    }
};
static unsigned stand(const World &w,const wchar_t *given) {unsigned n=0;for(unsigned v=FirstNewPerson;v<=last_new_person();++v)if(uint8_t *p=new_person_slot(w,v))n+=person_number(p) && person_text(p,TextGiven)==given;return n;}
static uint8_t *who_is(const World &w,const wchar_t *given) {for(unsigned v=FirstNewPerson;v<=last_new_person();++v)if(uint8_t *p=new_person_slot(w,v))if(person_number(p) && person_text(p,TextGiven)==given)return p;return nullptr;}
static uint32_t next_random() {static uint32_t s=99;s=s*1664525u+1013904223u;return s;}
static uint32_t no_face(uint32_t) {return 0;}
static Scenario read_again(const std::vector<Op> &ops) {Scenario s,r;s.name=L"공유";s.base=2;s.edits.base=2;s.edits.ops=ops;unsigned bad=9;CHECK(parse_scenario(serialize_scenario(s),r,&bad) && !bad && r.edits.ops.size()==ops.size());return r;}
static void test_share_embed_and_open() {
    Player maker;maker.officers={{3001,L"새",L"하나",170,91,300,7003},{3002,L"새",L"둘",175,62,0,12},{3003,L"새",L"안씀",180,40,0,12}};
    std::vector<Op> shared;
    {
        Fake f;build_people(f,205);World w=f.world();for(const auto &o:maker.officers)maker.put(w,o);
        uint8_t *t=trait_at(w,300);field<uint8_t>(t,off::TraitEffect)=6;field<int16_t>(t,off::TraitEffect+2)=4;field<uint16_t>(t,off::TraitName)=L'힘';
        field<uint16_t>(person_num(w,3001),relation_offset(RelFather))=3003;field<uint16_t>(person_num(w,3001),relation_offset(RelSworn))=3002;field<uint16_t>(person_num(w,3001),off::PersonClan)=3003;
        std::vector<Op> ops={{OpKind::PersonFieldSet,3001,FieldStat,95},{OpKind::PersonMove,3001,1,1},{OpKind::PersonRelation,13,2,3002}};apply_structure_op(w,ops[0]);
        CHECK(named_not_made(w,ops,NumberPerson).size()==2);
        const auto bio=[](unsigned v) {return v==3001?std::wstring(L"만든 사람의 글"):std::wstring();};
        CHECK(embed_own(w,ops,bio,[&](unsigned k,uint32_t v) {return maker.tag_of(k,v);})==3);   // two officers and the trait of one; nobody the scenario does not name
        CHECK(made_of(ops,NumberPerson).size()==2 && made_of(ops,NumberTrait).size()==1 && !embed_own(w,ops,bio,[](unsigned,uint32_t) {return 0u;}));
        CHECK(give_tags(ops,next_random,[](uint32_t v) {return v==7003?555u:0u;})==2 && tag_at(tags_of(ops,NumberPerson),3001)==Player::tag(maker.officers[0]) && tag_at(tags_of(ops,NumberFace),7003)==555);
        CHECK(!give_tags(ops,next_random,no_face));for(const Op &o:ops)CHECK(op_valid(o));
        bool father=false,sworn=false,clan=false;for(const Op &o:ops) {father=father || (o.kind==OpKind::PersonRelation && o.b==RelFather);sworn=sworn || (o.kind==OpKind::PersonRelation && o.a==3001 && o.b==RelSworn && o.c==3002);clan=clan || (o.kind==OpKind::PersonFieldSet && o.a==3001 && o.b==FieldClan && o.c==3001);}
        CHECK(!father && sworn && clan);shared=ops;
    }
    const auto right=[&](const World &w) {
        uint8_t *p=who_is(w,L"하나"),*q=who_is(w,L"둘");CHECK(p && q && stand(w,L"하나")==1 && stand(w,L"둘")==1);if(!p || !q)return;
        CHECK(field<uint8_t>(p,0xEC)==95 && field<uint8_t>(p,0xED)==91 && field<uint8_t>(q,0xEC)==62 && field<uint16_t>(p,relation_offset(RelSworn))==person_number(q) && field<uint16_t>(person_num(w,13),relation_offset(2))==person_number(q));
        CHECK(field<uint8_t>(trait_at(w,field<uint16_t>(p,0x118)),off::TraitEffect)==6 && person_num(w,person_number(p))==p && person_num(w,person_number(q))==q);
    };
    const auto text=read_again(shared);
    // 1. the PC that opens it has none, some, the very same ones, or a full list
    for(unsigned round=0;round<5;++round) {
        Player other;
        if(round==1)other.officers={{3001,L"남",L"첫째",160,11,0,12},{3150,L"남",L"끝",161,12,0,12}};
        if(round==2)other.officers={{3077,L"새",L"하나",170,33,0,12},{3002,L"남",L"첫째",160,11,0,12}};   // the same man under another number, with other values
        if(round==3)other=maker;
        if(round==4)for(unsigned v=3001;v<=LastOldPerson;++v)other.officers.push_back({v,L"남",L"꽉"+std::to_wstring(v),160,11,0,12});
        Fake f;build_people(f,205);World w=f.world();EditSet s=text.edits;const Numbers n=other.open(w,s);right(w);
        if(round==1)CHECK(stand(w,L"첫째")==1 && stand(w,L"끝")==1);
        if(round==2)CHECK(person_number(who_is(w,L"하나"))==3077 && stand(w,L"첫째")==1);
        if(round==3)CHECK(n.person.empty() && stand(w,L"안씀")==1);
        if(round==4) {unsigned there=0;for(const auto &o:other.officers)there+=stand(w,o.given.c_str());CHECK(there==148);}   // the scenario's stand, two of his do not appear in this game
        // 5. saved, then he added officers of his own, then loaded: everybody stays who he is
        EditSet mark;CHECK(parse(serialize(s),mark));const unsigned was=person_number(who_is(w,L"하나"));field<uint8_t>(who_is(w,L"하나"),0xEC)=99;
        const Followed r=follow_scenario(w,mark,text.edits);CHECK(!r.made && !r.no_place && person_number(who_is(w,L"하나"))==was && field<uint8_t>(who_is(w,L"하나"),0xEC)==99);
    }
    // 4. he opens it, adds an officer of his own list and one made in the editor, saves; the maker opens that
    std::vector<Op> second;Player other;other.officers={{3001,L"남",L"첫째",160,11,0,12},{3002,L"남",L"둘째",161,12,0,12}};
    {
        Fake f;build_people(f,205);World w=f.world();EditSet s=text.edits;other.open(w,s);drop_maps(s.ops);
        const unsigned made=free_new_person(w);for(const Op &o:{Op{OpKind::PersonNew,made,0,1},text_op(made,TextSurname,L"새"),text_op(made,TextGiven,L"편집기"),Op{OpKind::PersonFieldSet,3001,FieldStat,44}}) {CHECK(apply_structure_op(w,o));s.put(o);}
        CHECK(embed_own(w,s.ops,[](unsigned) {return std::wstring();},[&](unsigned k,uint32_t v) {return other.tag_of(k,v);})==1);give_tags(s.ops,next_random,no_face);second=s.ops;
        CHECK(made_of(second,NumberPerson).size()==4 && tags_of(second,NumberPerson).size()==4);
    }
    {Fake f;build_people(f,205);World w=f.world();EditSet s=read_again(second).edits;maker.open(w,s);right(w);CHECK(stand(w,L"첫째")==1 && stand(w,L"편집기")==1 && stand(w,L"안씀")==1 && !stand(w,L"둘째") && person_number(who_is(w,L"하나"))==3001);
     // a game begun with the first file goes on with the second: who is new comes in, nobody twice
     Fake g;build_people(g,205);World x=g.world();EditSet m=text.edits;maker.open(x,m);const Followed r=follow_scenario(x,m,read_again(second).edits);
     CHECK(r.made==2 && !r.no_place && stand(x,L"첫째")==1 && stand(x,L"편집기")==1 && stand(x,L"안씀")==1);right(x);
     const Followed again=follow_scenario(x,m,read_again(second).edits);CHECK(!again.made && !again.no_place);right(x);}
    // the old marker without tags: the kept numbers still say who is who
    {Fake f;build_people(f,205);World w=f.world();EditSet m=text.edits;other.open(w,m);m.ops.erase(std::remove_if(m.ops.begin(),m.ops.end(),[](const Op &o) {return o.kind==OpKind::NumberTag;}),m.ops.end());
     const Followed r=follow_scenario(w,m,text.edits);CHECK(!r.made && !r.no_place && tags_of(m.ops,NumberPerson).size()==2);right(w);}
    // 6. the list as a preset: into a scenario with a stranger on the same number, then once more; before the tags the name decides
    {
        Fake f;build_people(f,205);World w=f.world();std::vector<Op> now={{OpKind::PersonNew,3001,0,1},text_op(3001,TextGiven,L"먼저"),{OpKind::NumberTag,NumberPerson,3001,4242}};for(const Op &o:now)apply_structure_op(w,o);
        const auto all=[](uint32_t) {return true;};
        for(unsigned round=0;round<2;++round) {
            unsigned lost=9;std::vector<Op> v=shared;const Numbers n=merge_numbers(w,now,v,all,lost);renumber(v,n);CHECK(!lost && n.to(NumberPerson,3001)!=3001);
            for(const Op &o:v) {if(o.kind==OpKind::PersonNew && person_num(w,o.a))continue;if(!load_level(o))apply_structure_op(w,o);if(!round)now.push_back(o);}
            right(w);CHECK(stand(w,L"먼저")==1);
        }
        unsigned lost=9;std::vector<Op> v=shared;v.erase(std::remove_if(v.begin(),v.end(),[](const Op &o) {return o.kind==OpKind::NumberTag;}),v.end());renumber(v,merge_numbers(w,now,v,all,lost));
        CHECK(person_text(person_num(w,3001),TextGiven)==L"먼저" && !lost);
    }
}
static void test_share_big_room() {   // the 1000 places: 3151.. stand in the longer table (native_officer_room.inl)
    Fake f;build_people(f,205);World w=f.world();
    std::vector<std::vector<uint8_t>> more(850,std::vector<uint8_t>(0x200,0));std::vector<uint8_t *> table(2701,nullptr);
    for(unsigned k=0;k<1851;++k)table[k]=*reinterpret_cast<uint8_t **>(f.root.data()+off::PersonTable+k*8);for(unsigned k=0;k<850;++k)table[1851+k]=more[k].data();
    const PersonRoom was=person_room;
    const size_t at=(f.root.size()+15)&~size_t(15);std::vector<uint8_t> root(at+2701*8);memcpy(root.data(),f.root.data(),f.root.size());memcpy(root.data()+at,table.data(),2701*8);w.root=root.data();
    person_room.last_slot=2700;person_room.last_new=4000;person_room.table=static_cast<unsigned>(at);
    Player other;for(unsigned v=3001;v<=3150;++v)other.officers.push_back({v,L"남",L"꽉"+std::to_wstring(v),160,11,0,12});
    std::vector<Op> ops;for(unsigned v=3001;v<=3300;++v) {ops.push_back({OpKind::PersonNew,v,0,1});ops.push_back(text_op(v,TextGiven,(L"공"+std::to_wstring(v)).c_str()));}give_tags(ops,next_random,no_face);
    EditSet s=read_again(ops).edits;other.open(w,s);unsigned mine=0,his=0;for(unsigned v=3001;v<=3300;++v)mine+=stand(w,(L"공"+std::to_wstring(v)).c_str());for(const auto &o:other.officers)his+=stand(w,o.given.c_str());
    CHECK(mine==300 && his==150 && free_new_person(w)!=0);
    person_room=was;
    // the same kind of list where the 1000 places are not in (the hooks were refused): high numbers come down to the 150, what has no place does not come
    for(const unsigned many:{100u,300u}) {
        Fake g;build_people(g,205);World x=g.world();std::vector<Op> high;for(unsigned k=0;k<many;++k) {high.push_back({OpKind::PersonNew,3501+k,0,1});high.push_back(text_op(3501+k,TextGiven,(L"높"+std::to_wstring(k)).c_str()));if(!k)high.push_back({OpKind::PersonRelation,13,2,3501});high.push_back({OpKind::NumberTag,NumberPerson,3501+k,9000+k});}
        EditSet h=read_again(high).edits;Player none;none.open(x,h);unsigned n=0;for(unsigned k=0;k<many;++k)n+=stand(x,(L"높"+std::to_wstring(k)).c_str());CHECK(n==(many<150?many:150u));
    }
}
static void test_share_faces() {
    FaceBook b;const auto no=[](uint32_t) {return false;};const auto yes=[](uint32_t) {return true;};
    CHECK(b.number_for(11,7000,no,no)==7000 && b.number_for(22,7000,no,no)==7999 && b.number_for(11,7000,no,no)==7000 && b.number_for(22,7001,no,no)==7999);   // two pictures of one number, each its own; the same one stays
    CHECK(b.number_for(33,7005,yes,yes)==7005 && !b.at.count(7005));   // the maker's own PC: his own picture, nothing of ours
    CHECK(b.number_for(44,7005,no,[](uint32_t v) {return v==7005 || v==7998;})==7997);   // his 7005 is another picture
    CHECK(b.number_for(11,7000,no,[](uint32_t v) {return v==7000;})==7998 && !b.number_for(0,7000,no,no));   // he added one there since
    FaceBook c;c.read(b.text());CHECK(c.at==b.at);c.read("7000 5\n7001 5\n12 9\n7002 x");CHECK(c.at.size()==1 && c.at[7000]==5);
    FaceBook full;for(uint32_t v=7000;v<=7999;++v)CHECK(full.number_for(v,v,no,no)==v);CHECK(!full.number_for(5,7000,no,no));
    std::vector<ArtPart> parts;std::string data;for(uint32_t f=0;f<3;++f) {uint32_t sums[3];ArtPart p[3];for(uint32_t k=0;k<3;++k) {const std::string s(100+f*10+k,static_cast<char>('a'+f));data+=s;p[k].part=k;p[k].size=static_cast<uint32_t>(s.size());sums[k]=p[k].check=tag_hash(s.data(),s.size());}for(auto &x:p) {x.tag=face_tag(sums);parts.push_back(x);}}
    std::string file=art_head(parts)+data;std::vector<ArtPart> got;CHECK(art_read(file,file.size(),got) && got.size()==9);for(const ArtPart &p:got)CHECK(tag_hash(file.data()+p.at,p.size)==p.check);
    CHECK(!art_read(file,300,got) && !art_read(file.substr(0,40),40,got) && !art_read("",0,got) && !art_read("S14ART1",7,got));   // cut off, empty
    std::string bad=file;bad[ArtHead+20]^=1;CHECK(art_read(bad,bad.size(),got) && got.size()==6);bad=file;bad[ArtHead+8]=static_cast<char>(0xFF);bad[ArtHead+15]=static_cast<char>(0xFF);CHECK(art_read(bad,bad.size(),got) && got.size()==6);
    bad=file;bad[8]=bad[9]=bad[10]=static_cast<char>(0xFF);CHECK(!art_read(bad,bad.size(),got));
}
static void test_scenario_share() {test_share_embed_and_open();test_share_big_room();test_share_faces();}
