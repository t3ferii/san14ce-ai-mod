// te1223: texts, new officers, new numbers, the new fields of traits / tactics / officers. Mock world, not an in-game check.
static uint8_t *blank_slot(Fake &f,unsigned n) {   // the slots 1401.. of the game: number 0, the number table points at them all the same
    const unsigned s=NewPersonSlot+n-FirstNewPerson;uint8_t *p=entry(f.world(),off::PersonTable,s);
    memset(p,0,0x200);*reinterpret_cast<uint8_t **>(f.root.data()+off::PersonNumbers+static_cast<size_t>(s)*8)=nullptr;   // build() put the slot under its own number
    *reinterpret_cast<uint8_t **>(f.root.data()+off::PersonNumbers+static_cast<size_t>(n)*8)=p;return p;
}
static void build_people(Fake &f,unsigned year) {
    build(f);for(unsigned n=FirstNewPerson;n<=LastOldPerson;++n)blank_slot(f,n);
    for(unsigned t=1;t<=MaxTrait;++t)f.make(off::TraitTable,t,0x100);
    for(unsigned t=1;t<=MaxTactic;++t)f.make(off::TacticTable,t,0x90);
    uint8_t *d=f.make(off::WorldData,0,0x100);field<uint16_t>(d,off::WorldNowYear)=static_cast<uint16_t>(year);
}
static Op text_op(uint32_t a,unsigned kind,const wchar_t *s) {return Op{OpKind::Text,a,kind,intern_text(s)};}
static void test_texts() {
    CHECK(intern_text(L"가나")==intern_text(L"가나") && intern_text(L"가나")!=intern_text(L"가다") && text_of(0).empty() && !text_known(0) && !text_known(0xFFFFFFFFu));
    const std::wstring *kept=&text_of(intern_text(L"그대로"));for(int i=0;i<4000;++i)intern_text(L"칸"+std::to_wstring(i));CHECK(*kept==L"그대로" && kept==&text_of(intern_text(L"그대로")));
    EditSet s;s.name=L"글";s.base=3;
    CHECK(s.put(text_op(300,TextTraitDesc,L"공군이 크게 오른다  두 칸, 끝")) && s.put(text_op(13,TextBio,L"첫 줄\n둘째 줄 \\n 은 그대로")) && s.put(text_op(28,TextTacticName,L"천지개벽")) && s.put(text_op(13,TextGiven,L"운")));
    CHECK(s.put(text_op(300,TextTraitDesc,L"다시 쓴 글")) && s.ops.size()==4);   // keyed: one text of a kind
    CHECK(s.put(text_op(13,TextStyle,L"")) && s.ops.size()==5);   // an empty text is a text
    CHECK(!s.put(text_op(28,TextTacticName,L"다섯글자다")) && !s.put(text_op(300,TextTraitDesc,std::wstring(51,L'가').c_str())) && s.put(text_op(300,TextTraitDesc,std::wstring(50,L'가').c_str())));
    CHECK(!s.put(text_op(300,8,L"가")) && !s.put(text_op(0,TextBio,L"가")) && !s.put(text_op(LastTrait+1,TextTraitDesc,L"가")) && !s.put(Op{OpKind::Text,13,TextBio,0}));
    EditSet back;unsigned skipped=9;CHECK(parse(serialize(s),back,&skipped) && !skipped && back.ops.size()==s.ops.size());
    for(size_t i=0;i<s.ops.size() && i<back.ops.size();++i)CHECK(back.ops[i].a==s.ops[i].a && back.ops[i].b==s.ops[i].b && back.ops[i].c==s.ops[i].c);
    CHECK(text_of(back.find_keyed(OpKind::Text,13,TextBio)->c)==L"첫 줄\n둘째 줄 \\n 은 그대로");
    Scenario sc;sc.edits=s;sc.name=L"글";sc.base=3;Scenario sb;CHECK(parse_scenario(serialize_scenario(sc),sb) && sb.edits.ops.size()==s.ops.size() && sb.edits.ops.back().c==s.ops.back().c);
    CHECK(load_level(text_op(300,TextTraitDesc,L"가")) && load_level(text_op(13,TextBio,L"가")) && !load_level(text_op(13,TextGiven,L"가")) && follows_save(text_op(13,TextGiven,L"가")));
}
static void test_number_kinds() {
    for(int k=1;k<=OpKindLast;++k) {   // a new op kind has to say which of its values are officers or traits (scenario_editor_people.h)
        if(!*op_word(static_cast<OpKind>(k)))continue;
        Op o{static_cast<OpKind>(k),3100,3100,3100};CHECK(each_number(o,[](NumberKind,uint32_t &) {}));
    }
    Numbers n;n.person[3150]=3149;n.trait[355]=300;
    std::vector<Op> v={{OpKind::PersonNew,3150,0,2},{OpKind::PersonFieldSet,3150,FieldTrait,355},{OpKind::PersonFieldSet,13,FieldTrait+2,355},{OpKind::PersonFieldSet,13,FieldStat,90},{OpKind::PersonRelation,13,2,3150},
        {OpKind::TraitDef,355,6,355},{OpKind::TreasureOwner,4,2,3150},{OpKind::PostTrait,3,0,355},{OpKind::CorpsNew,1,3150,2},{OpKind::GovernorSet,2,3150,0},{OpKind::NewForce,3150,2,1},{OpKind::Text,355,TextTraitDesc,1},{OpKind::Text,3150,TextBio,1},
        {OpKind::Text,28,TextTacticName,1},{OpKind::PersonFieldSet,3150,FieldClan,3150},{OpKind::PersonFieldSet,13,FieldClan,355},{OpKind::TreasureTrait,3150,0,355}};
    renumber(v,n);
    CHECK(v[0].a==3149 && v[0].c==2 && v[1].a==3149 && v[1].c==300 && v[2].c==300 && v[3].c==90 && v[4].c==3149 && v[5].a==300 && v[5].c==355 && v[6].a==4 && v[6].c==3149 && v[7].c==300 && v[8].b==3149 && v[9].b==3149 && v[10].a==3149);
    CHECK(v[11].a==300 && v[12].a==3149 && v[13].a==28 && v[14].a==3149 && v[14].c==3149 && v[15].c==355 && v[16].a==3150 && v[16].c==300);
    // three new ones, two of the numbers are the player's own here
    std::vector<Op> ops={{OpKind::PersonNew,3150,0,2},{OpKind::PersonNew,3149,0,2},{OpKind::PersonNew,3140,0,2},{OpKind::TraitDef,355,6,1}};
    Numbers got;CHECK(!find_places(ops,got,[](unsigned k,uint32_t x) {return k==NumberPerson && (x==3150 || x==3148);},[](unsigned,uint32_t) {return false;}));
    CHECK(got.person.size()==1 && got.person[3150]==3147 && got.trait.empty());
    Numbers full;CHECK(find_places(ops,full,[](unsigned,uint32_t) {return true;},[](unsigned,uint32_t) {return false;})==4 && full.empty());
    EditSet m;keep_numbers(m,got);CHECK(m.ops.size()==1 && m.ops[0].kind==OpKind::NumberMap);const Numbers again=kept_numbers(m.ops);CHECK(again.person==got.person);
    EditSet r;CHECK(parse(serialize(m),r) && kept_numbers(r.ops).person==got.person);
}
static void test_new_person() {
    Fake f;build_people(f,200);World w=f.world();
    CHECK(free_new_person(w)==3150 && !person_num(w,3150));
    CHECK(!apply_structure_op(w,{OpKind::PersonNew,3150,0,60}) && !op_valid({OpKind::PersonNew,3000,0,2}) && op_valid({OpKind::PersonNew,3151,0,2}) && !op_valid({OpKind::PersonNew,4001,0,2}));
    CHECK(apply_structure_op(w,{OpKind::PersonNew,3150,0,2}));uint8_t *p=person_num(w,3150);CHECK(p && p==entry(w,off::PersonTable,1550));
    if(!p)return;
    CHECK(field<uint8_t>(p,off::PersonStatus)==StFree && field<uint16_t>(p,off::PersonLocation)==2 && field<uint16_t>(p,off::PersonHome)==2 && field<uint16_t>(p,off::PersonBirth)==180 && field<uint16_t>(p,off::PersonDeath)==240);
    CHECK(!apply_structure_op(w,{OpKind::PersonNew,3150,0,2}) && free_new_person(w)==3149);   // the number is taken now
    for(unsigned id=0;id<=FieldEnd;++id)if(const PersonField *x=person_field(id)) {const uint32_t v=read_person_field(p,*x);CHECK((v>=x->min && v<=x->max) || id==FieldPost || id==FieldGovernorFirst);}   // every field the screen shows starts inside its range
    CHECK(person_text(p,TextSurname)==L"신" && person_text(p,TextGiven)==L"무장" && wide_units(p+PersonWholeName,19)==L"신무장");   // 230990 shows nothing for an empty 성
    {   // a save of local704: 성 empty, 명 「신무장」
        put_units(p+0x12,7,L"");put_units(p+0x20,7,L"신무장");const std::vector<Op> made{Op{OpKind::PersonNew,3150,0,1}};
        CHECK(fit_new_names(w,{})==0 && fit_new_names(w,made)==1 && person_text(p,TextSurname)==L"신무장" && person_text(p,TextGiven).empty() && wide_units(p+PersonWholeName,19)==L"신무장" && fit_new_names(w,made)==0);
    }
    CHECK(apply_structure_op(w,text_op(3150,TextSurname,L"조")) && apply_structure_op(w,text_op(3150,TextGiven,L"운")) && apply_structure_op(w,text_op(3150,TextStyle,L"자룡")));
    CHECK(wide_units(p+PersonWholeName,19)==L"조운자룡" && person_text(p,TextGiven)==L"운");
    CHECK(apply_structure_op(w,text_op(3150,TextStyle,L"")) && wide_units(p+PersonWholeName,19)==L"조운");
    CHECK(!apply_structure_op(w,text_op(3149,TextGiven,L"운")));   // nobody there
    // the year he appears decides whether he is there
    CHECK(apply_structure_op(w,{OpKind::PersonFieldSet,3150,FieldYear,210}) && field<uint8_t>(p,off::PersonStatus)==StHidden);
    CHECK(apply_structure_op(w,{OpKind::PersonFieldSet,3150,FieldYear,199}) && field<uint8_t>(p,off::PersonStatus)==StFree);
    CHECK(apply_structure_op(w,{OpKind::PersonMove,3150,1,1}) && field<uint8_t>(p,off::PersonStatus)==StPlain && person_force_of(w,p)==1);
    CHECK(apply_structure_op(w,{OpKind::PersonFieldSet,3150,FieldYear,210}) && field<uint8_t>(p,off::PersonStatus)==StPlain);   // he serves somebody: the edit put him there
    // face, sex, voices, caps, clan, death
    for(const Op &o:{Op{OpKind::PersonFieldSet,3150,FieldFace,1234},Op{OpKind::PersonFieldSet,3150,FieldGender,1},Op{OpKind::PersonFieldSet,3150,FieldVoice,9},Op{OpKind::PersonFieldSet,3150,FieldOwnVoice,30},Op{OpKind::PersonFieldSet,3150,FieldCap+1,120},Op{OpKind::PersonFieldSet,3150,FieldClan,5},Op{OpKind::PersonFieldSet,3150,FieldCause,1}})CHECK(apply_structure_op(w,o));
    CHECK(field<uint16_t>(p,0xA6)==1234 && field<uint8_t>(p,0xA9)==1 && field<uint8_t>(p,0x14E)==9 && field<uint8_t>(p,0x150)==9 && field<uint8_t>(p,0x14F)==30 && field<uint16_t>(p,0xFA)==120 && field<uint16_t>(p,0xB2)==5 && field<uint8_t>(p,0xB0)==1);
    CHECK(!op_valid({OpKind::PersonFieldSet,3150,FieldOwnVoice,26}) && !op_valid({OpKind::PersonFieldSet,3150,FieldVoice,26}) && !op_valid({OpKind::PersonFieldSet,3150,FieldGender,2}));
    // a whole list, a NewForce in the middle: the new officer is there before it, his ops keep the order
    {Fake g;build_people(g,200);World x=g.world();EditSet s;
     for(const Op &o:{Op{OpKind::NewForce,13,1,3},Op{OpKind::PersonNew,3150,0,2},Op{OpKind::PersonMove,3150,1,1}})s.put(o);
     apply_structure(x,s,first_deferred(s));CHECK(person_num(x,3150)!=nullptr);}
}
static void test_trait_order() {   // edui1227-32: 황금, 청, 적, the others, the empty slots
    Fake f;build_people(f,200);World w=f.world();unsigned n=0;each_person(w,[&](unsigned id,uint8_t *p) {if(!n && person_field_allowed(w,id,FieldTrait) && field<uint8_t>(p,off::PersonStatus)==StPlain)n=id;});uint8_t *p=person_num(w,n);CHECK(p!=nullptr);if(!p)return;
    const auto paint=[&](unsigned id,unsigned c) {field<uint8_t>(trait_at(w,id),off::TraitColor)=static_cast<uint8_t>(c);};paint(5,2);paint(6,1);paint(7,3);paint(8,2);paint(9,5);paint(10,0);paint(11,3);
    const auto put=[&](std::initializer_list<unsigned> v) {unsigned k=0;for(const unsigned t:v)field<uint16_t>(p,off::PersonTraits+k++*2)=static_cast<uint16_t>(t);for(;k<TraitSlots;++k)field<uint16_t>(p,off::PersonTraits+k*2)=0;};
    const auto is=[&](std::initializer_list<unsigned> v) {TraitRow want{};unsigned k=0;for(const unsigned t:v)want[k++]=t;return trait_row(p)==want;};
    const auto run=[&](std::vector<Op> ops) {ops=with_traits_in_order(w,ops);for(const Op &o:ops)if(!apply_person_field(w,o))return static_cast<size_t>(99);return ops.size();};
    put({5,0,9,6,10,8,7,0,11});CHECK(!traits_in_order(w,p) && trait_order(w,trait_row(p))==(TraitRow{7,11,6,5,8,9,10,0,0}));   // of one colour the first stays first
    std::vector<Op> ops;trait_row_ops(n,p,trait_order(w,trait_row(p)),ops);for(const Op &o:ops)CHECK(apply_person_field(w,o));CHECK(is({7,11,6,5,8,9,10}) && traits_in_order(w,p));
    put({6,5});CHECK(run({{OpKind::PersonFieldSet,n,FieldTrait+2,7}})==3 && is({7,6,5}));                         // the golden one goes to the top
    CHECK(run({{OpKind::PersonFieldSet,n,FieldTrait+3,8}})==1 && is({7,6,5,8}));                                  // in order already: one slot
    CHECK(run({{OpKind::PersonFieldSet,n,FieldTrait+1,0}})==3 && is({7,5,8}));                                    // taken away: no hole
    CHECK(run({{OpKind::PersonFieldSet,n,FieldTrait+1,11}})==1 && is({7,11,8}));                                  // in the place of another
    CHECK(run({{OpKind::PersonFieldSet,n,FieldStat,55},{OpKind::PersonFieldSet,n,FieldTactic,31}})==2 && is({7,11,8}));   // nothing of his traits: they stay as they are
    put({5,7});CHECK(run({{OpKind::PersonFieldSet,n,FieldStat,56}})==1 && is({5,7}));
    CHECK(run({{OpKind::PersonFieldSet,n,FieldTrait,LastTrait+1}})==99 && run({{OpKind::PersonFieldSet,n,FieldTrait,MaxTrait+1}})==99 && is({5,7}));                              // no trait of that number: refused where it always was
    for(unsigned k=0;k<TraitSlots;++k)ops.push_back({OpKind::PersonFieldSet,n,FieldTrait+k,0});put({5,7,6});ops.clear();for(unsigned k=0;k<TraitSlots;++k)ops.push_back({OpKind::PersonFieldSet,n,FieldTrait+k,0});CHECK(run(ops)==3 && is({}));
}
static void test_forms_learned() {   // edui1228-7: who gets a trait that speaks of a formation learns the place it stands in, as far as five places go
    Fake f;build_people(f,200);World w=f.world();FormRules &r=form_rules();const auto was=std::make_unique<FormRules>();memcpy(was.get(),&r,sizeof(r));memset(&r,0,sizeof(r));r.on=1;r.trait_land[5][4]=21;r.trait_land[5][14]=22;r.trait_land[6][2]=21;r.trait[7]=16;r.trait_land[LastTrait][1]=21;
    const auto who=[&](unsigned n) {unsigned k=0;for(unsigned id=1;id<200;++id)if(uint8_t *p=person_num(w,id))if(person_field_allowed(w,id,FieldFormation) && person_field_allowed(w,id,FieldTrait) && k++==n)return id;return 0u;};const unsigned a=who(0),b=who(1);CHECK(a && b && a!=b);
    const auto mask=[&](unsigned n,uint32_t v) {field<uint32_t>(person_num(w,n),0x12C)=v;};const auto traits=[&](unsigned n,std::initializer_list<unsigned> v) {TraitRow t{};unsigned k=0;for(const unsigned x:v)t[k++]=x;put_trait_row(person_num(w,n),t);};
    const auto give=[](unsigned n,unsigned slot,unsigned t) {return Op{OpKind::PersonFieldSet,n,FieldTrait+slot,t};};FormsLearned said;const auto last=[](const std::vector<Op> &v) {return v.back();};
    traits(a,{});traits(b,{});mask(a,1u<<1);mask(b,0);
    std::vector<Op> v=with_forms_learned(w,{give(a,0,5)},said);CHECK(v.size()==2 && last(v).b==FieldFormation && last(v).c==(1u<<1|1u<<4|1u<<14) && said.officers==1 && !said.full && said.places==2);
    v=with_forms_learned(w,{give(a,0,9)},said);CHECK(v.size()==1 && !said.officers);                                                  // no word of a formation
    v=with_forms_learned(w,{give(a,0,7)},said);CHECK(v.size()==1 && !said.officers);                                                  // a ship needs no place
    mask(a,1u<<4|1u<<14);v=with_forms_learned(w,{give(a,0,5)},said);CHECK(v.size()==1 && !said.officers && !said.full);               // knows them
    mask(a,1u<<1|1u<<2|1u<<3|1u<<5|1u<<6);v=with_forms_learned(w,{give(a,0,5)},said);CHECK(v.size()==1 && !said.officers && said.full==1 && said.person==a && land_place(said.full_place));   // no room: his own stay
    mask(a,1u<<1|1u<<2|1u<<3|1u<<5);v=with_forms_learned(w,{give(a,0,5)},said);CHECK(v.size()==2 && last(v).c==(1u<<1|1u<<2|1u<<3|1u<<4|1u<<5) && said.officers==1 && said.full==1);   // room for one of the two
    traits(a,{5,9});mask(a,1u<<1);v=with_forms_learned(w,{give(a,1,8)},said);CHECK(v.size()==1);                                      // a trait he had already teaches nothing now
    v=with_forms_learned(w,{give(a,0,9),give(a,1,5)},said);CHECK(v.size()==2 && !said.officers);                                      // the same trait in another slot
    v=with_forms_learned(w,{give(a,0,0)},said);CHECK(v.size()==1);                                                                     // taken away: what he learned stays
    traits(a,{});v=with_forms_learned(w,{give(a,0,5),give(a,0,0)},said);CHECK(v.size()==2 && !said.officers);                         // given and taken in one list
    v=with_forms_learned(w,{give(a,0,5),give(a,1,6)},said);CHECK(v.size()==3 && last(v).c==(1u<<1|1u<<2|1u<<4|1u<<14) && said.officers==1 && said.places==3);
    v=with_forms_learned(w,{give(a,0,5),give(b,0,6),give(b,1,9)},said);CHECK(v.size()==5 && v[1].a==a && v[1].b==FieldFormation && v[4].a==b && v[4].c==1u<<2 && said.officers==2);   // officer by officer
    v=with_forms_learned(w,{Op{OpKind::PersonFieldSet,a,FieldFormation,1u<<3},give(a,0,5)},said);CHECK(v.size()==3 && last(v).c==(1u<<3|1u<<4|1u<<14));                              // on top of what the list says
    v=with_forms_learned(w,{give(a,0,LastTrait)},said);CHECK(v.size()==1 && !said.officers);                                          // he knows that place
    mask(a,0);v=with_forms_learned(w,{give(a,0,LastTrait)},said);CHECK(v.size()==2 && last(v).c==1u<<1);CHECK(with_forms_learned(w,{give(a,0,LastTrait+1)},said).size()==1 && with_forms_learned(w,{give(a,0,0xFFFFFFFFu)},said).size()==1);
    CHECK(with_forms_learned(w,{},said).empty() && with_forms_learned(w,{Op{OpKind::TraitForm,5,4,21},Op{OpKind::PersonFieldSet,4999,FieldTrait,5}},said).size()==2);   // no officer, nobody there
    for(const unsigned n:{a,b})for(uint32_t m=0;m<0x8000u;m+=2) {mask(n,m);v=with_forms_learned(w,{give(n,0,5),give(n,1,6)},said);const uint32_t to=v.back().b==FieldFormation?v.back().c:m;   // whatever he knows: never more than five, never less than before
        const uint32_t had=formation_mask_fit(w,m);if(v.back().b==FieldFormation?formation_mask_fit(w,to)!=to || (to&had)!=had || !op_valid(v.back()):(had&(1u<<2|1u<<4|1u<<14))!=(1u<<2|1u<<4|1u<<14) && !said.full) {CHECK(!"any mask");break;}}
    for(unsigned x=0;x<=LastForm;++x)for(unsigned y=0;y<=LastForm;++y) {   // leader_first says what leader_form does with the two
        const bool wx=ship_number(x),wy=ship_number(y);if((x && !wx && !land_place(x) && !own_form(x)) || (y && !wy && !land_place(y) && !own_form(y)) || (x && y && wx!=wy))continue;
        const unsigned place=wx || wy?unsigned(ShipFirst):4u;memset(&r,0,sizeof(r));r.on=1;for(const unsigned k:{x,y})if(own_form(k))r.defs[k].base=1;
        r.worn_now=0;uint32_t n=0;if(x)r.worn[0][n++]=1u|((wx?0u:place)<<16)|(x<<24);if(y)r.worn[0][n++]=2u|((wy?0u:place)<<16)|(y<<24);r.worn_n[0]=n;if((x && !form_fits(place,x)) || (y && !form_fits(place,y)))continue;
        if(leader_form(r,place,[](unsigned) {return true;})!=leader_first(x,y)) {CHECK(!"which of two goes first");return;}}
    memcpy(&r,was.get(),sizeof(r));
}
static void test_gone_forms() {   // edui1228-20: the lines of a formation that was taken away, as local781 and older leave them, are no edits of anybody
    const auto read=[](const std::string &lines) {EditSet s;unsigned bad=9;CHECK(parse("san14-scenario-edit 2\nname x\nbase 1\n"+lines,s,&bad) && !bad);return s.ops;};
    CHECK(read("formbase 21 0 1\nformbase 21 0 0\nformbase 21 1 0\nformbase 21 2 0\nformation 21 0 30\nshipdef 21 0 0\ntext 21 15 a\n").empty());
    const std::vector<Op> v=read("formbase 21 0 0\nformation 21 0 30\nformation 5 0 31\nformbase 22 0 3\nformation 22 0 32\ntext 22 15 b\ntext 5 15 c\nforceform 2 4 21\nforceform 2 5 22\ntraitform 5 4 21\ntraitform 5 5 22\n");
    CHECK(v.size()==7);for(const Op &o:v)CHECK(!names_number(o,NumberForm,21));
    EditSet s;s.ops={Op{OpKind::FormBase,30,0,1},Op{OpKind::FormMatch,30,match_b(4,MatchMore),7},Op{OpKind::FormMatch,4,match_b(31,MatchMore),7},Op{OpKind::FormMatch,31,match_b(30,MatchMore),7},Op{OpKind::FormMatch,4,match_b(5,MatchMore),7},Op{OpKind::FormFacing,31,0,5},Op{OpKind::FormFacing,30,0,5}};
    forget_gone_forms(s.ops);CHECK(s.ops.size()==4 && s.ops[1].a==30 && s.ops[2].a==4 && match_to(s.ops[2].b)==5 && s.ops[3].a==30);
    std::vector<Op> none;forget_gone_forms(none);CHECK(none.empty());std::vector<Op> all;for(unsigned id=FirstOwnForm;id<=LastForm;++id) {all.push_back({OpKind::FormBase,id,0,1+id%6});all.push_back({OpKind::FormationDef,id,0,9});}
    const size_t n=all.size();forget_gone_forms(all);CHECK(all.size()==n);all.push_back({OpKind::FormBase,LastForm,0,0});forget_gone_forms(all);CHECK(all.size()==n-2);
}
static void test_locked_given() {   // edui1227-34: 226DB0 takes everything from an officer who has one of the original's own special traits / tactics
    Fake f;build_people(f,200);World w=f.world();for(unsigned id=1;id<=MaxTrait;++id)if(uint8_t *t=trait_at(w,id))field<uint8_t>(t,off::TraitFlags)=TraitOpen|2;for(unsigned id=1;id<=MaxTactic;++id)if(uint8_t *t=tactic_at(w,id))field<uint8_t>(t,off::TacticFlags)=2;
    field<uint8_t>(trait_at(w,159),off::TraitFlags)=2;field<uint8_t>(trait_at(w,161),off::TraitFlags)=0;field<uint8_t>(trait_at(w,300),off::TraitFlags)=0;field<uint8_t>(tactic_at(w,131),off::TacticFlags)=1;field<uint8_t>(tactic_at(w,138),off::TacticFlags)=0;
    const auto person=[](unsigned n,unsigned field_id,uint32_t v) {return Op{OpKind::PersonFieldSet,n,field_id,v};};
    const auto is=[](const std::vector<Op> &v,std::initializer_list<Op> want) {return v.size()==want.size() && std::equal(v.begin(),v.end(),want.begin(),[](const Op &a,const Op &b) {return a.kind==b.kind && a.a==b.a && a.b==b.b && a.c==b.c;});};
    CHECK(locked_given(w,{}).empty() && locked_given(w,{person(13,FieldTrait,5),person(13,FieldTactic,31),person(13,FieldStat,159)}).empty());                    // ordinary ones, and a number that is no trait
    CHECK(is(locked_given(w,{person(13,FieldTrait+8,159),person(14,FieldTrait,159),person(13,FieldTactic+9,131)}),{{OpKind::TraitDef,159,TraitFieldFlags,TraitOpen|2},{OpKind::TacticDef,131,TacticFieldUsable,1}}));   // its other switches stay, once each
    CHECK(locked_given(w,{person(13,FieldTrait,159),person(13,FieldTrait,5),person(13,FieldTactic,131),person(13,FieldTactic,0)}).empty());                       // taken away again
    CHECK(locked_given(w,{person(5101,FieldTrait,159),person(5200,FieldTactic,131),person(4101,FieldTactic,131),person(4200,FieldTactic,131)}).empty());          // whom the original passes over
    CHECK(locked_given(w,{person(4101,FieldTrait,161),person(5100,FieldTactic,131)}).size()==2 && locked_given(w,{person(13,FieldTrait,300)}).empty());           // no trait of theirs for 41xx; those of 256.. are the game's
    CHECK(locked_given(w,{person(13,FieldTrait,159),{OpKind::TraitDef,159,TraitFieldFlags,2}}).empty() && locked_given(w,{person(13,FieldTactic,131),{OpKind::TacticDef,131,TacticFieldUsable,0}}).empty());   // the player's own word
    if(uint8_t *b=book_at(w,3)) {field<uint8_t>(b,BookTactic)=138;CHECK(locked_given(w,{person(13,FieldTactic,138)}).empty());field<uint8_t>(b,BookTactic)=0;CHECK(locked_given(w,{person(13,FieldTactic,138)}).size()==1);}
    for(const Op &o:locked_given(w,{person(13,FieldTrait,159),person(13,FieldTactic,131)}))CHECK(op_valid(o) && load_level(o) && (o.kind==OpKind::TraitDef?apply_trait_def(w,o):apply_tactic_plain(w,o)));
    CHECK(field<uint8_t>(trait_at(w,159),off::TraitFlags)==(TraitOpen|2) && field<uint8_t>(tactic_at(w,131),off::TacticFlags)==3 && locked_given(w,{person(13,FieldTrait,159),person(13,FieldTactic,131)}).empty());
}
static void test_given_traits_in_order() {   // edui1228-22: a scenario that says a trait slot by slot, at a new game; and once more from the list it leaves
    for(unsigned n=1;n<15;++n) {static const unsigned icon[15]={0,1,2,3,4,6,7,5,8,9,10,11,12,13,15};CHECK(form_icon_number(n)==icon[n]);}CHECK(form_icon_number(0)==0 && form_icon_number(15)==0);   // 8AB5E0
    {unsigned long long seen=0;std::vector<int> days;int last=-1;unsigned floods=0;const auto begin=[&](int d) {days.push_back(d);if(d!=last) {last=d;++floods;}};   // edui1228-24: BED0 floods only for another day here
     for(const unsigned long long edits:{0ull,0ull,5ull,5ull,(1ull<<32)|5ull})begin_outline(seen,edits,30,begin);
     CHECK(days==(std::vector<int>{30,30,31,30,30,31,30}) && floods==5 && last==30);}
    const auto put=[](const World &w,unsigned n,std::initializer_list<unsigned> v) {TraitRow r{};unsigned k=0;for(const unsigned t:v)r[k++]=t;put_trait_row(person_num(w,n),r);};
    const auto is=[](const World &w,unsigned n,std::initializer_list<unsigned> v) {TraitRow r{};unsigned k=0;for(const unsigned t:v)r[k++]=t;return trait_row(person_num(w,n))==r;};
    const auto fresh=[&](Fake &f) {build_people(f,200);World w=f.world();for(unsigned id=1;id<=MaxTrait;++id)if(uint8_t *t=trait_at(w,id))field<uint8_t>(t,off::TraitColor)=static_cast<uint8_t>(id<20?3:id<40?1:id<60?2:0);
        for(unsigned n=13;n<18;++n)field<uint8_t>(person_num(w,n),off::PersonStatus)=StPlain;
        put(w,13,{21,22,41,42});put(w,14,{41,21});put(w,15,{41,1});put(w,16,{70,41,42,43,21,22,23,1});put(w,17,{41,21});return w;};
    const auto person=[](unsigned n,unsigned k,uint32_t v) {return Op{OpKind::PersonFieldSet,n,FieldTrait+k,v};};
    const std::vector<Op> said{person(13,4,23),{OpKind::PersonFieldSet,13,FieldStat,90},person(14,2,2),person(16,8,3),{OpKind::PersonFieldSet,15,FieldStat,80},person(17,2,5)};
    std::vector<Op> ops=said;
    for(unsigned round=0;round<3;++round) {   // the file, then twice what the list says by then: always onto the original's row
        Fake f;const World w=fresh(f);for(const Op &o:ops)if(o.a!=17)CHECK(apply_person_field(w,o));
        CHECK(order_given_traits(w,ops,{person(17,2,5)})==(round?0u:3u));   // 17 waits; the list it left gives the order by itself
        CHECK(is(w,13,{21,22,23,41,42}) && is(w,14,{2,21,41}) && is(w,15,{41,1}) && is(w,16,{1,3,21,22,23,41,42,43,70}) && is(w,17,{41,21}));   // 15: the scenario gives him none
        CHECK(ops.size()==said.size()-3+3*TraitSlots && std::count_if(ops.begin(),ops.end(),[](const Op &o){return o.a==17;})==1);
        CHECK(order_given_traits(w,ops,{person(17,2,5)})==0u && ops.size()==said.size()-3+3*TraitSlots);
        for(const Op &o:ops)if(o.a==17)CHECK(apply_person_field(w,o));
        std::vector<Op> late=ops;CHECK(order_given_traits(w,late)==1u && is(w,17,{5,21,41}));
    }
    {Fake f;const World w=fresh(f);std::vector<Op> one=ops;one.push_back(person(14,1,50));for(const Op &o:one)if(o.a==14)CHECK(apply_person_field(w,o));CHECK(is(w,14,{2,50,41}));}   // one slot changed later: nobody else comes back or goes
    {Fake f;const World w=fresh(f);std::vector<Op> none;CHECK(order_given_traits(w,none)==0u && none.empty());std::vector<Op> gone{person(13,0,0)};CHECK(apply_person_field(w,gone[0]) && order_given_traits(w,gone)==1u && is(w,13,{22,41,42}) && gone.size()==TraitSlots);
     std::vector<Op> odd{person(6000,0,5),person(65535,0,5)};CHECK(order_given_traits(w,odd)==0u && odd.size()==2u);}
}
static void test_follow_ordered_traits() {   // edui1228-22: a save of a scenario whose lines were put in order, and that scenario as its file still has it
    Fake f;build_people(f,200);const World w=f.world();uint8_t *p=person_num(w,13);field<uint8_t>(p,off::PersonStatus)=StPlain;
    const auto row=[](std::initializer_list<unsigned> v) {TraitRow r{};unsigned k=0;for(const unsigned t:v)r[k++]=t;return r;};
    const auto lines=[&](EditSet &s,const TraitRow &r) {for(unsigned k=0;k<TraitSlots;++k)s.ops.push_back(Op{OpKind::PersonFieldSet,13,FieldTrait+k,r[k]});};
    const auto follow=[&](EditSet &mark,const EditSet &file) {return follow_scenario(w,mark,file).officers;};
    const auto held=[&](const EditSet &s) {return trait_lines(s.ops).at(13);};
    EditSet mark,raw;mark.base=raw.base=2;lines(mark,row({21,22,23,41,42}));raw.ops.push_back({OpKind::PersonFieldSet,13,FieldTrait+4,23});raw.ops.push_back({OpKind::PersonFieldSet,13,FieldTrait+2,41});
    put_trait_row(p,row({21,22,23,41,42,50}));   // 50: won in the game
    for(unsigned k=0;k<2;++k) {const Counts c=follow(mark,raw);CHECK(!c.applied && !c.refused && trait_row(p)==row({21,22,23,41,42,50}) && held(mark).v==row({21,22,23,41,42}));}   // the same traits in other slots: nothing
    {EditSet m=mark,more=raw;more.ops.push_back({OpKind::PersonFieldSet,13,FieldTrait+5,60});const Counts c=follow(m,more);CHECK(c.applied==1 && trait_row(p)==row({21,22,23,41,42,50,60}) && held(m).whole() && held(m).v==row({21,22,23,41,42,60}));
     const Counts again=follow(m,more);CHECK(!again.applied && !again.refused);}
    {EditSet m=mark,whole;whole.base=2;lines(whole,row({2,21,23,41}));put_trait_row(p,row({21,22,23,41,42,50}));const Counts c=follow(m,whole);CHECK(c.applied==1 && trait_row(p)==row({2,21,23,41,50}) && held(m).v==row({2,21,23,41}));   // the editor saved the scenario
     const Counts again=follow(m,whole);CHECK(!again.applied && !again.refused && trait_row(p)==row({2,21,23,41,50}));}
    {EditSet m=mark,none;none.base=2;lines(none,row({}));put_trait_row(p,row({21,22,23,41,42,50}));CHECK(follow(m,none).applied==1 && trait_row(p)==row({50}) && held(m).v==row({}));}
    {EditSet m=mark,full;full.base=2;lines(full,row({21,22,23,41,42,61}));put_trait_row(p,row({21,22,23,41,42,50,51,52,53}));const Counts c=follow(m,full);CHECK(c.refused==1 && trait_row(p)==row({21,22,23,41,42,50,51,52,53}));}   // no room: the ones he won stay
    {EditSet m=mark,gone=raw;gone.ops.push_back({OpKind::PersonFieldSet,13,FieldTrait+5,60});field<uint8_t>(p,off::PersonStatus)=0;const Counts c=follow(m,gone);CHECK(!c.applied && c.refused==1 && held(m).v==row({21,22,23,41,42}));field<uint8_t>(p,off::PersonStatus)=StPlain;}   // asked again at the next load
    for(unsigned k=0;k<2;++k) {   // a save from before (one line of him, or none), the scenario saved by the editor since
        EditSet m,whole;m.base=whole.base=2;lines(whole,row({21,22,23,41,42}));if(k)m.ops.push_back({OpKind::PersonFieldSet,13,FieldTrait+4,23});
        put_trait_row(p,k?row({41,21,42,22,23,50}):row({41,21,42,22,50}));const Counts c=follow(m,whole);CHECK(!c.refused && c.applied==1 && trait_row(p)==row({21,22,23,41,42,50}) && held(m).v==row({21,22,23,41,42}));   // 50 stays
        const Counts again=follow(m,whole);CHECK(!again.applied && !again.refused && trait_row(p)==row({21,22,23,41,42,50}));
    }
    {EditSet m,now;m.base=now.base=2;m.ops.push_back({OpKind::PersonFieldSet,13,FieldTrait+1,22});now.ops.push_back({OpKind::PersonFieldSet,13,FieldTrait+1,24});put_trait_row(p,row({21,22,41}));CHECK(follow(m,now).applied==1 && trait_row(p)==row({21,24,41}));}   // a save from before: slot by slot, as it was
}
static void test_readable_traits() {   // edui1227-34: 226DB0 empties all nine for a trait that stands there twice and for more of them than the game reads
    Fake f;build_people(f,200);World w=f.world();for(unsigned id=1;id<=MaxTrait;++id)if(uint8_t *t=trait_at(w,id))field<uint8_t>(t,off::TraitColor)=static_cast<uint8_t>(id<20?3:id<40?1:2);
    const auto put=[&](unsigned n,std::initializer_list<unsigned> v) {unsigned k=0;for(const unsigned t:v)field<uint16_t>(person_num(w,n),off::PersonTraits+k++*2)=static_cast<uint16_t>(t);while(k<TraitSlots)field<uint16_t>(person_num(w,n),off::PersonTraits+k++*2)=0;};
    const auto is=[&](unsigned n,std::initializer_list<unsigned> v) {const TraitRow r=trait_row(person_num(w,n));unsigned k=0;for(const unsigned t:v)if(r[k++]!=t)return false;while(k<TraitSlots)if(r[k++])return false;return true;};
    const std::vector<Op> ops{{OpKind::PersonFieldSet,13,FieldTrait+3,41},{OpKind::PersonFieldSet,13,FieldTrait,41},{OpKind::PersonFieldSet,14,FieldTrait+8,1},{OpKind::PersonFieldSet,15,FieldStat,9}};
    put(13,{41,21,41,2});put(14,{50,51,21,22,52,1,23,24,25});put(15,{60,60});CHECK(!readable_traits(person_num(w,14),5) && readable_traits(person_num(w,14),9) && readable_traits(person_num(w,13),4));
    CHECK(keep_readable_traits(w,ops,9)==1 && is(13,{41,21,0,2}) && is(14,{50,51,21,22,52,1,23,24,25}) && is(15,{60,60}));   // only who the edits gave traits to, only what has to go
    CHECK(keep_readable_traits(w,ops,9)==0 && keep_readable_traits(w,ops,5)==1 && is(14,{1,21,22,23,24}) && is(13,{41,21,0,2}) && keep_readable_traits(w,ops,5)==0);   // five: the golden ones first
    put(13,{41,21});const auto run=[&](std::vector<Op> list) {for(const Op &o:with_traits_in_order(w,list))CHECK(apply_person_field(w,o));};run({{OpKind::PersonFieldSet,13,FieldTrait+4,41}});CHECK(is(13,{21,41}));
}
static void test_new_definitions() {
    Fake f;build_people(f,200);World w=f.world();
    CHECK(apply_trait_def(w,{OpKind::TraitDef,300,TraitFieldColor,3}) && field<uint8_t>(trait_at(w,300),0xBE)==3 && read_trait_field(trait_at(w,300),TraitFieldColor)==3 && !op_valid({OpKind::TraitDef,300,TraitFieldColor,6}));
    CHECK(load_level({OpKind::TraitDef,300,TraitFieldColor,3}) && !load_level({OpKind::TraitDef,300,6,3}));
    CHECK(free_new_trait(w)==355);field<uint8_t>(trait_at(w,355),off::TraitEffect)=5;CHECK(free_new_trait(w)==354);
    unsigned spare=0;for(unsigned id=1;id<=MaxTactic;++id)spare+=spare_tactic(id);CHECK(spare==22 && free_tactic(w)==27);
    field<uint8_t>(tactic_at(w,27),off::TacticFlags)=2;
    for(const Op &o:{Op{OpKind::TacticDef,27,TacticFieldFamily,3},Op{OpKind::TacticDef,27,TacticFieldWait,48},Op{OpKind::TacticDef,27,TacticFieldSiege,1},Op{OpKind::TacticDef,27,TacticFieldAbility,2},Op{OpKind::TacticDef,27,TacticFieldLook,31}})CHECK(apply_tactic_plain(w,o));
    uint8_t *t=tactic_at(w,27);CHECK(t[0x40]==3 && field<uint16_t>(t,0x42)==48 && t[0x44]==3 && t[0x6A]==2 && tactic_looks()[27]==31 && free_tactic(w)==28);
    CHECK(!op_valid({OpKind::TacticDef,27,TacticFieldBase,1}));for(unsigned k=0;k<TacticFieldBase;++k) {const Op o{OpKind::TacticDef,27,k,read_tactic(w,27,k)};if(k!=TacticFieldMask)CHECK(op_valid(o));Probe p;uint32_t v;CHECK(op_fixed_value(o,p,v) && probe_value(w,p,nullptr)==v);}
    CHECK(apply_tactic_plain(w,{OpKind::TacticDef,27,TacticFieldUsable,0}) && t[0x44]==1);tactic_looks()[27]=0;
    // map1224-62: the pictures of a tactic: values, who they belong to, and the numbers they move with
    for(const Op &o:{Op{OpKind::TacticDef,184,TacticFieldCut,31},Op{OpKind::TacticDef,184,TacticFieldCutFace,7003},Op{OpKind::TacticDef,184,TacticFieldLetter,7999}})CHECK(op_valid(o) && apply_tactic_plain(w,o) && read_tactic(w,184,o.b)==o.c);
    for(const Op &o:{Op{OpKind::TacticDef,184,TacticFieldCut,5},Op{OpKind::TacticDef,184,TacticFieldCut,185},Op{OpKind::TacticDef,184,TacticFieldCutFace,8000},Op{OpKind::TacticDef,184,TacticFieldLetter,3},Op{OpKind::TacticDef,184,TacticFieldLetter,8000}})CHECK(!op_valid(o));
    {std::vector<Op> ops{{OpKind::TacticDef,184,TacticFieldCutFace,7003},{OpKind::TacticDef,184,TacticFieldLetter,7999},{OpKind::TacticDef,184,TacticFieldCut,31}};const std::set<uint32_t> made=made_of(ops,NumberFace);CHECK(made.size()==2 && made.count(7003) && made.count(7999));
     Numbers n;n.face[7003]=7500;renumber(ops,n);CHECK(ops[0].c==7500 && ops[1].c==7999 && ops[2].c==31);}
    CHECK(own_shape(31) && own_shape(130) && !own_shape(131) && !own_shape(139) && own_shape(140) && own_shape(200) && !own_shape(30) && drawn_tactic(31) && !drawn_tactic(184));
    CHECK(free_tactic(w,true)==174 && free_tactic(w,false)==28);tactic_arts()[184]=TacticArt{};
    CHECK(apply_tactic_name(w,text_op(27,TextTacticName,L"천지개벽")) && tactic_name(w,27)==L"천지개벽" && t[0x1A]==0 && apply_tactic_name(w,text_op(27,TextTacticName,L"파")) && tactic_name(w,27)==L"파");
    CHECK(tactic_code_entry(TacticFieldAbility)==9 && tactic_code_key(TacticFieldAbility)==7 && tactic_code_entry(TacticFieldSiege)==0 && tactic_code_key(TacticFieldUsable)==1 && !tactic_coded(TacticFieldWait) && !tactic_coded(TacticFieldFamily) && !tactic_coded(TacticFieldMask) && tactic_coded(3));
}
static void test_newcomers() {   // the scenario got a new officer and a new trait after the save was made
    Fake f;build_people(f,205);World w=f.world();
    EditSet mark;mark.base=2;mark.name=L"B";mark.file=L"B.s14scn";CHECK(mark.put({OpKind::PersonFieldSet,13,FieldStat,90}));
    field<uint8_t>(P(f,13),0xEC)=90;
    // the player's own new officer and new trait sit on the numbers the scenario uses
    field<uint16_t>(new_person_slot(w,3150),off::PersonNumber)=3150;field<uint8_t>(new_person_slot(w,3150),off::PersonStatus)=StPlain;put_units(new_person_slot(w,3150)+0x20,7,L"내무장");
    field<uint8_t>(trait_at(w,355),off::TraitEffect)=9;field<uint16_t>(trait_at(w,355),off::TraitName)=L'내';
    EditSet file=mark;
    for(const Op &o:{Op{OpKind::TraitDef,355,5,6},Op{OpKind::TraitDef,355,6,4},Op{OpKind::TraitDef,355,TraitFieldColor,3},Op{OpKind::PersonNew,3150,0,2},text_op(3150,TextGiven,L"새별"),Op{OpKind::PersonFieldSet,3150,FieldYear,201},
        Op{OpKind::PersonFieldSet,3150,FieldStat,97},Op{OpKind::PersonFieldSet,3150,FieldTrait,355},Op{OpKind::PersonFieldSet,3150,FieldLoyalty,33},Op{OpKind::PersonMove,3150,1,1},Op{OpKind::PersonRelation,3150,2,13},text_op(3150,TextBio,L"새 무장의 열전")})CHECK(file.put(o));
    EditSet live=mark;Followed r=follow_scenario(w,live,file);
    CHECK(r.made==1 && !r.no_place);uint8_t *p=person_num(w,3149);CHECK(p!=nullptr);if(!p)return;
    CHECK(person_text(new_person_slot(w,3150),TextGiven)==L"내무장" && field<uint8_t>(trait_at(w,355),off::TraitEffect)==9);   // the player's own stay
    CHECK(person_text(p,TextGiven)==L"새별" && field<uint8_t>(p,0xEC)==97 && field<uint16_t>(p,0x118)==354 && field<uint8_t>(trait_at(w,354),off::TraitEffect)==6 && field<uint16_t>(p,off::PersonAppear)==201);
    CHECK(field<uint8_t>(p,off::PersonStatus)==StFree && field<uint16_t>(p,off::PersonLocation)==1 && field<uint8_t>(p,off::PersonLoyalty)!=33 && person_force_of(w,p)==0);   // 재야 in the town the edits left him in
    {bool bio=false,color=false;for(const Op &o:live.ops) {bio=bio || (o.kind==OpKind::Text && o.a==3149 && o.b==TextBio);color=color || (o.kind==OpKind::TraitDef && o.a==354 && o.b==TraitFieldColor);}CHECK(bio && color);}   // the common data of the marker is in this game's numbers
    // the next load: the same numbers, nothing written again, the player's play stays
    field<uint8_t>(p,0xEC)=99;field<uint8_t>(p,off::PersonStatus)=StPlain;field<uint16_t>(p,off::PersonLocation)=52;
    {EditSet back;CHECK(parse(serialize(live),back));r=follow_scenario(w,back,file);CHECK(!r.made && !r.any() && field<uint8_t>(p,0xEC)==99 && field<uint16_t>(p,off::PersonLocation)==52 && !person_num(w,3148));
     file.put({OpKind::PersonFieldSet,3150,FieldStat,98});r=follow_scenario(w,back,file);CHECK(r.officers.applied==1 && field<uint8_t>(p,0xEC)==100);   // 97 -> 98, he grew 2 himself
     // taken out of the scenario: the officer stays in the game that has him
     r=follow_scenario(w,back,mark);CHECK(person_num(w,3149)==p && field<uint8_t>(p,off::PersonStatus)==StPlain);}
    // a save that was started with him: his number is his own, whatever happened to him
    {Fake g;build_people(g,205);World x=g.world();EditSet m=file;for(const Op &o:m.ops)if(!load_level(o) && !map_level(o.kind))apply_structure_op(x,o);
     field<uint8_t>(person_num(x,3150),off::PersonStatus)=StDead;const Followed q=follow_scenario(x,m,file);CHECK(!q.made && !q.any() && field<uint8_t>(person_num(x,3150),off::PersonStatus)==StDead && !person_num(x,3149));}
    // he appears later than now, and a full table: no place, no harm
    {Fake g;build_people(g,205);World x=g.world();EditSet n;n.base=2;n.put({OpKind::PersonNew,3150,0,2});n.put({OpKind::PersonFieldSet,3150,FieldYear,230});EditSet m;m.base=2;follow_scenario(x,m,n);
     CHECK(field<uint8_t>(person_num(x,3150),off::PersonStatus)==StHidden);
     for(unsigned k=FirstNewPerson;k<=LastOldPerson;++k) {uint8_t *q=new_person_slot(x,k);field<uint16_t>(q,off::PersonNumber)=static_cast<uint16_t>(k);field<uint8_t>(q,0xEC)=11;}
     EditSet m2;m2.base=2;const Followed q=follow_scenario(x,m2,n);CHECK(!q.made && q.no_place==1);for(unsigned k=FirstNewPerson;k<=LastOldPerson;++k)CHECK(field<uint8_t>(new_person_slot(x,k),0xEC)==11);}
}
// map1224-46/47: who a number is, where it goes; the body of a scenario made by writing into the game's own file.
static void test_shared_numbers() {
    const std::vector<Op> ops={{OpKind::PersonNew,3150,0,2},{OpKind::PersonNew,3149,0,2},{OpKind::PersonFieldSet,3150,FieldFace,7000},{OpKind::PersonFieldSet,13,FieldFace,7001},{OpKind::Text,28,TextTacticName,intern_text(L"가")},
        {OpKind::PersonFieldSet,3150,FieldTactic,28},{OpKind::NumberTag,NumberPerson,3150,77},{OpKind::NumberTag,NumberFace,7000,88}};
    for(const Op &o:ops)CHECK(op_valid(o));
    CHECK(!op_valid({OpKind::NumberTag,NumberPerson,3150,0}) && !op_valid({OpKind::NumberTag,NumberPerson,300,1}) && !op_valid({OpKind::NumberTag,0,3150,1}) && !op_valid({OpKind::NumberTag,7,3150,1}));
    CHECK(made_of(ops,NumberPerson).size()==2 && made_of(ops,NumberFace).size()==2 && made_of(ops,NumberTactic).size()==1);
    const auto none=[](unsigned,uint32_t){return 0u;};const auto no=[](unsigned,uint32_t){return false;};const auto all=[](unsigned,uint32_t){return true;};
    {   // the same officer stands here under another number, his neighbour's own number is held by a stranger
        Numbers n;CHECK(!place_numbers_of(ops,n,NumberPerson,[](unsigned,uint32_t v){return v==3149 || v==3005;},no,[](unsigned,uint32_t v){return v==3150?3005u:0u;},false));
        CHECK(n.person[3150]==3005 && n.person[3149]==3148);
        CHECK(!place_numbers_of(ops,n,NumberFace,[](unsigned,uint32_t v){return v==7000;},no,none,false) && n.face[7000]==7999 && !n.face.count(7001));
        std::vector<Op> v=ops;renumber(v,n);CHECK(v[0].a==3005 && v[1].a==3148 && v[2].a==3005 && v[2].c==7999 && v[3].c==7001 && v[6].b==3005 && v[7].b==7999);
        EditSet m;keep_numbers(m,n);const Numbers k=kept_numbers(m.ops);CHECK(k.person==n.person && k.face.at(7000)==7999);
        const Numbers was=n;CHECK(!place_numbers_of(ops,n,NumberPerson,no,no,none,false) && n.person==was.person);   // a place once given stays
    }
    {Numbers n;CHECK(place_numbers_of(ops,n,NumberPerson,all,no,none,false)==2 && n.person.empty());}
    {Numbers n;CHECK(place_numbers_of(ops,n,NumberPerson,all,no,none,true)==2);std::vector<Op> v=ops;renumber(v,n);CHECK(v[0].a!=v[1].a && op_valid(v[0]) && op_valid(v[1]));}   // the scenario's officers come first, never two on one place
    unsigned seed=7;const auto roll=[&](unsigned n){seed=seed*1103515245u+12345u;return (seed>>16)%n;};
    for(unsigned round=0;round<400;++round) {   // any mix: everybody has a place of his own, nobody of the player's is touched while there is room
        std::vector<Op> v;std::set<uint32_t> mine,theirs;std::map<uint32_t,uint32_t> twin;
        for(unsigned i=roll(75);i--;)theirs.insert(3001+roll(150));
        for(unsigned i=roll(75);i--;) {const uint32_t x=3001+roll(150);if(mine.insert(x).second)v.push_back({OpKind::PersonNew,x,0,2});}
        std::set<uint32_t> used;for(uint32_t x:mine)if(!theirs.empty() && !roll(4)) {auto i=theirs.begin();std::advance(i,roll(static_cast<unsigned>(theirs.size())));if(used.insert(*i).second)twin[x]=*i;}
        Numbers n;const unsigned lost=place_numbers_of(v,n,NumberPerson,[&](unsigned,uint32_t x){return theirs.count(x)!=0;},no,[&](unsigned,uint32_t x){const auto i=twin.find(x);return i==twin.end()?0u:i->second;},false);
        std::set<uint32_t> out;bool good=!lost;for(uint32_t x:mine) {const uint32_t y=n.to(NumberPerson,x);good=good && out.insert(y).second && y>=3001 && y<=3150 && (twin.count(x)?y==twin[x]:!theirs.count(y));}CHECK(good);
    }
}
static void test_joined_and_flags() {   // map1224-50: 임관, 발동 방식
    Fake f;build_people(f,205);World w=f.world();unsigned serving=0,free_one=0;
    each_person(w,[&](unsigned n,uint8_t *p) {const unsigned st=field<uint8_t>(p,off::PersonStatus);if(st>=StRuler && st<=StPlain && !serving)serving=n;if(st==StFree && !free_one)free_one=n;});
    CHECK(serving && free_one && person_field_allowed(w,serving,FieldJoined) && !person_field_allowed(w,free_one,FieldJoined));
    const Op joined{OpKind::PersonFieldSet,serving,FieldJoined,199};CHECK(op_valid(joined) && apply_person_field(w,joined) && field<uint16_t>(person_num(w,serving),0x166)==199);
    CHECK(op_valid({OpKind::PersonFieldSet,serving,FieldJoined,0}) && preset_kind(joined)==PresetScene && !person_field_follows(FieldJoined) && person_field_follows(FieldCause));
    uint8_t *t=trait_at(w,7);const Op flags{OpKind::TraitDef,7,TraitFieldFlags,26};
    CHECK(op_valid(flags) && !op_valid({OpKind::TraitDef,7,TraitFieldFlags,32}) && !op_valid({OpKind::TraitDef,300,TraitFieldFlags,1}) && load_level(flags));
    CHECK(apply_trait_def(w,flags) && read_trait_field(t,TraitFieldFlags)==26 && field<uint8_t>(t,0xBF)==26);
}
static void test_scenario_body() {
    std::string body;for(unsigned i=0;i<30000;++i)body+=static_cast<char>(i%7?i%251:0);
    const std::string file=scenario_body::pack("head",body);size_t head=0;std::string back;CHECK(scenario_body::unpack(file,head,back) && head==4 && back==body && file.size()<body.size()*2);
    std::string mine=body;mine[0]=9;mine[500]=1;mine[503]=2;mine[29999]=5;const std::string line=scenario_body::make_line(body,mine);
    CHECK(!line.empty() && scenario_body::make_line(body,body).empty() && scenario_body::make_line(body,"a").empty());
    std::string b=body;CHECK(scenario_body::apply_line(b,line)==scenario_body::Good && b==mine && scenario_body::apply_line(b,line)==scenario_body::Good && b==mine);
    b=body;b[7]=3;CHECK(scenario_body::apply_line(b,line)==scenario_body::OtherOriginal && b[0]==body[0]);
    b=body;CHECK(scenario_body::apply_line(b,line.substr(0,line.size()-2))==scenario_body::BadResult && b==body && scenario_body::apply_line(b,"x")==scenario_body::BadLine && scenario_body::apply_line(b,line+",ffffff:00")==scenario_body::BadLine && b==body);
    std::string cut=file;cut.resize(cut.size()-20);CHECK(!scenario_body::unpack(cut,head,back));
}
#include "scenario_share_checks.inl"
#include "scenario_import_checks.inl"
#include "scenario_seat_checks.inl"   // map1224-39
#include "scenario_guest_checks.inl"   // edui1227-34
#include "scenario_breath_checks.inl"   // breath1229
static void test_people_te1223() {test_scenario_import();test_scenario_seat();test_scenario_guests();test_trait_order();test_forms_learned();test_gone_forms();test_locked_given();test_readable_traits();test_given_traits_in_order();test_follow_ordered_traits();test_shared_numbers();test_scenario_share();test_joined_and_flags();test_scenario_body();test_texts();test_number_kinds();test_new_person();test_new_definitions();test_newcomers();}
