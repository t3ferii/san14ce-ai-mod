// edui1227-34: the officers of another scenario come here as new ones (src/scenario_guests.h). A mock world; the files of the second half are real when they are on this PC. Not an in-game check.
static void guest_world(Fake &f,World &w) {   // the traits and tactics have names, colours and effects; force 1 and 2 with their officers
    build_people(f,205);w=f.world();
    for(unsigned t=1;t<FirstNewTrait;++t) {EditSet e;for(const Op &o:trait_name_ops(t,L"원"+std::to_wstring(t)))CHECK(apply_trait_name(w,o));field<uint8_t>(trait_at(w,t),off::TraitColor)=static_cast<uint8_t>(1+t%3);field<uint8_t>(trait_at(w,t),off::TraitEffect)=static_cast<uint8_t>(1+t%50);}
    for(unsigned t=1;t<=MaxTactic;++t)if(!spare_tactic(t)) {uint8_t *a=tactic_at(w,t);const std::wstring n=L"전"+std::to_wstring(t);for(unsigned i=0;i<n.size();++i)field<uint16_t>(a,off::TacticName+i*2)=static_cast<uint16_t>(n[i]);
        field<uint8_t>(a,off::TacticFamily)=1;field<uint32_t>(a,off::TacticMask)=0x7E;}
}
struct GuestSeen {std::vector<std::vector<uint8_t>> people,traits,tactics;};
static GuestSeen guest_seen(const World &w) {
    GuestSeen s;const auto row=[](uint8_t *p,size_t n) {return p?std::vector<uint8_t>(p,p+n):std::vector<uint8_t>();};
    for(unsigned n=1;n<=MaxPersonNumber;++n)s.people.push_back(row(person_num(w,n),0x1C8));for(unsigned t=1;t<=MaxTrait;++t)s.traits.push_back(row(trait_at(w,t),0xC4));for(unsigned t=1;t<=MaxTactic;++t)s.tactics.push_back(row(tactic_at(w,t),0x60));return s;
}
static bool guest_put(const World &w,EditSet &e,const std::vector<Op> &ops) {   // as live_bundle does it
    bool all=true;for(const Op &o:ops) {
        const bool ok=!op_valid(o)?false:o.kind==OpKind::PersonFieldSet?person_field_allowed(w,o.a,o.b) && apply_person_field(w,o):o.kind==OpKind::TacticDef?apply_tactic_plain(w,o):o.kind==OpKind::Text && o.b==TextTacticName?apply_tactic_name(w,o):o.kind==OpKind::TraitShow || (o.kind==OpKind::Text && (o.b==TextTraitDesc || o.b==TextTacticDesc || o.b==TextBio))?true:apply_structure_op(w,o);
        if(!ok) {all=false;printf("   guest op %s %u %u %u refused\n",op_word(o.kind),o.a,o.b,o.c);}
        e.put(o);
    }
    return all;
}
// What has to hold after any of them came: nobody and nothing that stood here changed, the new ones serve nobody.
static void guest_kept(const World &w,const GuestSeen &was,const GuestPlan &p,unsigned city,const char *name) {
    const GuestSeen now=guest_seen(w);std::set<unsigned> people,traits,tactics;for(const auto &c:p.came)people.insert(c.second);
    for(const Op &o:p.ops) {if(o.kind==OpKind::TraitDef || o.kind==OpKind::TraitName)traits.insert(o.a);if(o.kind==OpKind::TacticDef || (o.kind==OpKind::Text && o.b==TextTacticName))tactics.insert(o.a);}
    unsigned changed=0;for(unsigned n=1;n<=MaxPersonNumber;++n)changed+=!people.count(n) && now.people[n-1]!=was.people[n-1];for(unsigned t=1;t<=MaxTrait;++t)changed+=!traits.count(t) && now.traits[t-1]!=was.traits[t-1];for(unsigned t=1;t<=MaxTactic;++t)changed+=!tactics.count(t) && now.tactics[t-1]!=was.tactics[t-1];
    if(changed)printf("   %s: %u things that stood here changed\n",name,changed);
    CHECK(!changed && traits.size()==p.traits && tactics.size()==p.tactics);
    for(const unsigned t:traits)CHECK(new_trait_number(t));for(const unsigned t:tactics)CHECK(spare_tactic(t));
    for(const Op &o:p.ops)CHECK(op_valid(o) && preset_kind(o)==PresetData && o.kind!=OpKind::PersonMove && o.kind!=OpKind::PersonRelation && o.kind!=OpKind::TreasureOwner && !(o.kind==OpKind::PersonFieldSet && (o.b==FieldLoyalty || o.b==FieldPost || o.b==FieldClan)));
    for(const unsigned n:people) {uint8_t *q=person_num(w,n);CHECK(q && field<uint8_t>(q,off::PersonStatus)==StFree && !person_force_of(w,q) && field<uint16_t>(q,off::PersonHome)==city && traits_in_order(w,q));}
}
static void test_guest_reading() {
    const std::string original=seat_file();std::string mine=original;const auto u16=[&](unsigned n,size_t at,unsigned v) {const uint16_t x=static_cast<uint16_t>(v);memcpy(&mine[seat_body::PersonAt+n*seat_body::PersonRow+at],&x,2);};
    const auto u8=[&](unsigned n,size_t at,unsigned v) {mine[seat_body::PersonAt+n*seat_body::PersonRow+at]=static_cast<char>(v);};
    u16(600,0,L'이');u16(600,0x0E,L'순');u16(600,0x10,L'신');u16(600,0x94,7000);u8(600,0xD1,12);u8(600,0xA6,97);   // another man on the number
    u8(500,0xA3,3);u8(500,0x9D,9);                                                                                   // only his loyalty and his home: not one of them
    u16(501,0,L'가');u8(501,0xA7,80);                                                                                 // his 무력
    const std::vector<Op> ops={{OpKind::NumberTag,NumberFace,7000,555},{OpKind::PersonNew,3150,0,4},text_op(3150,TextSurname,L"신"),text_op(3150,TextGiven,L"무장"),{OpKind::PersonFieldSet,3150,FieldFace,7001},{OpKind::NumberTag,NumberFace,7001,556},
        {OpKind::NumberTag,NumberPerson,3150,77},{OpKind::PersonFieldSet,500,FieldTrait,12},text_op(600,TextBio,L"바다를 지킨 장수"),{OpKind::PersonFieldSet,502,FieldLoyalty,3},{OpKind::BaseOwner,3,1,0}};
    const auto g=guests_of(ops,mine,original);CHECK(g.size()==4);if(g.size()!=4)return;
    CHECK(g[0].number==3150 && g[0].made && g[0].picture==556 && g[0].tag==77 && g[0].called()==L"신무장" && g[0].value.size()==1);
    CHECK(g[1].number==600 && !g[1].made && g[1].pictured && g[1].picture==555 && g[1].called()==L"이순신" && g[1].get(FieldVoice)==12 && g[1].get(FieldStat)==97 && g[1].bio==L"바다를 지킨 장수" && g[1].tag);
    CHECK((g[2].number==500 || g[2].number==501) && !g[2].pictured && !g[3].pictured);
    CHECK(guests_of({},original,original).empty() && guests_of({},"","").empty() && guests_of(ops,"","").size()==1);
    auto other=g[1];other.value[FieldStat]=96;CHECK(guest_tag(other)!=guest_tag(g[1]) && guest_tag(g[1])==g[1].tag);
}
static Guest guest_man(unsigned n,const wchar_t *a,const wchar_t *b,std::initializer_list<std::pair<const unsigned,uint32_t>> v) {Guest g;g.number=n;g.name[0]=a;g.name[1]=b;g.value=v;g.tag=guest_tag(g);return g;}
static void test_guest_plan() {
    Fake f;World w;guest_world(f,w);EditSet e;e.base=3;const GuestSeen was=guest_seen(w);
    // there: trait 7 is called something else, 8 has the same name with another effect, 300 is one of its own, 40 and 184 are tactics it names itself, 41 only works otherwise
    std::vector<Op> there=trait_name_ops(7,L"거북선");there.push_back({OpKind::TraitDef,7,5,33});there.push_back({OpKind::TraitDef,7,TraitFieldColor,3});there.push_back({OpKind::TraitDef,8,5,40});for(const Op &o:trait_name_ops(300,L"새개성"))there.push_back(o);
    for(const Op &o:std::vector<Op>{{OpKind::TraitDef,300,5,20},{OpKind::TraitDef,300,TraitFieldColor,2},text_op(300,TextTraitDesc,L"설명"),{OpKind::NumberTag,NumberTrait,300,901},text_op(40,TextTacticName,L"학익진"),{OpKind::TacticDef,40,0,9},{OpKind::TacticDef,41,0,9},
        text_op(184,TextTacticName,L"새전법"),{OpKind::TacticDef,184,TacticFieldLetter,7003},{OpKind::NumberTag,NumberFace,7003,403},{OpKind::NumberTag,NumberFace,7000,400},{OpKind::TraitShip,7,0,3}})there.push_back(o);
    const Guest a=guest_man(600,L"이",L"순신",{{FieldStat,97},{FieldTrait,8},{FieldTrait+1,7},{FieldTrait+2,300},{FieldTactic,40},{FieldTactic+1,41},{FieldTactic+3,184},{FieldFace,7000},{FieldVoice,12}}),b=guest_man(601,L"",L"원균",{{FieldTrait,300},{FieldTactic,184}});
    Guest a2=a;a2.picture=400;const GuestPlan p=guest_plan({&a2,&b},there,2,guest_host(w));
    CHECK(p.came.size()==2 && p.traits==2 && p.tactics==2 && !p.lost && p.no_trait.empty() && p.no_tactic.empty() && p.ships.size()==1 && p.ships[0]==L"거북선");
    CHECK(guest_put(w,e,p.ops));guest_kept(w,was,p,2,"mock");
    uint8_t *q=person_num(w,p.came[0].second),*r=person_num(w,p.came[1].second);CHECK(q && r);if(!q || !r)return;
    CHECK(person_text(q,TextSurname)==L"이" && person_text(q,TextGiven)==L"순신" && person_text(r,TextSurname)==L"원균" && field<uint8_t>(q,0xEC)==97 && field<uint8_t>(q,0x14E)==12 && field<uint16_t>(q,0xA6)==7000);
    const TraitRow row=trait_row(q);CHECK(row[0]==8 && trait_name(w,row[1])==L"거북선" && new_trait_number(row[1]) && trait_name(w,row[2])==L"새개성" && !row[3]);   // the two 황금 ones (8 is one here), then the 적색 one
    std::set<std::wstring> names;for(const uint32_t t:row)if(t)names.insert(trait_name(w,t));CHECK(names==(std::set<std::wstring>{L"거북선",L"원8",L"새개성"}));
    CHECK(read_trait_field(trait_at(w,row[1]),5)==33 && read_trait_field(trait_at(w,row[1]),TraitFieldColor)==3 && read_trait_field(trait_at(w,8),5)!=40 && trait_row(r)[0] && trait_name(w,trait_row(r)[0])==L"새개성");
    std::vector<std::wstring> arts;for(unsigned k=0;k<TacticSlots;++k)if(const unsigned t=field<uint8_t>(q,0x130+k))arts.push_back(tactic_name(w,t));CHECK(arts==(std::vector<std::wstring>{L"학익진",L"전41",L"새전법"}) && field<uint8_t>(r,0x130)==field<uint8_t>(q,0x132));
    CHECK(number_with(tags_of(e.ops,NumberPerson),a.tag)==p.came[0].second && guest_here(tags_of(e.ops,NumberPerson),b)==p.came[1].second);
    // the file it is saved in makes the same officers in a new game
    {Fake f2;World w2;guest_world(f2,w2);EditSet back;unsigned skipped=9;CHECK(parse(serialize(e),back,&skipped) && !skipped);EditSet kept;CHECK(guest_put(w2,kept,back.ops));
     for(const auto &c:p.came)CHECK(person_num(w2,c.second) && !memcmp(person_num(w,c.second)+off::PersonNumber,person_num(w2,c.second)+off::PersonNumber,0x190-off::PersonNumber));}
    // the same two again: the traits and tactics that came are taken, none is added
    const GuestSeen then=guest_seen(w);const GuestPlan again=guest_plan({&a2,&b},there,2,guest_host(w));CHECK(!again.traits && !again.tactics && again.came.size()==2);CHECK(guest_put(w,e,again.ops));guest_kept(w,then,again,2,"mock again");
    // no room: what has no place is told and left out, an officer without a place does not come
    GuestHost full=guest_host(w);full.traits.clear();full.tactics.clear();full.people.resize(1);for(auto *h:{&full.trait_here,&full.tactic_here}) {const auto was_here=*h;*h=[was_here](unsigned id) {const std::wstring s=was_here(id);return s==L"거북선" || s==L"새개성" || s==L"학익진" || s==L"새전법"?std::wstring():s;};}
    const GuestPlan none=guest_plan({&a2,&b},there,2,full);CHECK(none.came.size()==1 && none.no_trait.size()==2 && none.no_tactic.size()==2 && !none.traits && !none.tactics);
    for(const Op &o:none.ops)CHECK(o.kind!=OpKind::TraitDef && o.kind!=OpKind::TacticDef);
    GuestHost plain=guest_host(w);plain.colors=false;plain.trait_here=[](unsigned) {return std::wstring();};for(const Op &o:guest_plan({&a2},there,2,plain).ops)CHECK(o.kind!=OpKind::TraitDef || o.b!=TraitFieldColor);
}
static void test_guest_policies() {   // review1228: his 시정 policy comes by its name; the number of the other scenario was somebody else's policy here
    Fake f;World w;guest_world(f,w);std::vector<std::vector<uint8_t>> rows(MaxPolicy+1,std::vector<uint8_t>(0x100,0));
    for(unsigned id=1;id<=MaxPolicy;++id) {*reinterpret_cast<uint8_t **>(f.root.data()+off::PolicyTable+id*8)=rows[id].data();put_text(rows[id].data(),PolicyName,PolicyNameChars+1,new_policy_place(id)?L"정책":L"원정"+std::to_wstring(id));if(!new_policy_place(id))rows[id][PolicyEffectAt]=1;}
    CHECK(new_policy_place(9) && !new_policy_place(8) && !new_policy_place(10) && new_policy_place(MaxPolicy) && !new_policy_place(0) && !new_policy_place(MaxPolicy+1) && spare_policy(w,9) && !spare_policy(w,8));
    const auto make=[&](unsigned id,const wchar_t *name,unsigned effect) {CHECK(apply_policy_text(w,text_op(id,TextPolicyName,name)) && apply_policy(w,{OpKind::PolicyDef,id,0,effect}));};
    make(120,L"여기것",7);make(9,L"같은것",8);const std::vector<uint8_t> mine=rows[120],same=rows[9];
    // there: 120 is another new one with a trait of theirs, 60 is called like the one that is 9 here, 5 has another name, 6 is as the game has it
    std::vector<Op> there{text_op(120,TextPolicyName,L"저기것"),{OpKind::PolicyDef,120,0,3},{OpKind::PolicyDef,120,2,4},{OpKind::PolicyDef,120,PolicyFieldRow,2},{OpKind::PolicyDef,120,PolicyFieldCost,7},text_op(120,TextPolicyDesc,L"설명"),{OpKind::PolicyTrait,120,0,policy_trait_word(300,4)},{OpKind::NumberTag,NumberPolicy,120,77},
        text_op(60,TextPolicyName,L"같은것"),{OpKind::PolicyDef,60,0,2},text_op(5,TextPolicyName,L"고친것"),{OpKind::PolicyDef,5,PolicyFieldCost,9}};for(const Op &o:trait_name_ops(300,L"새개성"))there.push_back(o);there.push_back({OpKind::TraitDef,300,5,20});
    std::vector<Guest> men;for(const unsigned p:{120u,60u,5u,6u,0u})men.push_back(guest_man(700+p,L"정",(L"책"+std::to_wstring(p)).c_str(),{{FieldPolicy,p},{FieldPolicyLevel,3}}));std::vector<const Guest *> who;for(const Guest &g:men)who.push_back(&g);
    EditSet e;const auto take=[&](const GuestPlan &p) {for(const Op &o:p.ops) {CHECK(op_valid(o));if(o.kind==OpKind::PolicyDef)CHECK(apply_policy(w,o));else if(o.kind==OpKind::Text && o.b==TextPolicyName)CHECK(apply_policy_text(w,o));else if(o.kind!=OpKind::PolicyTrait && !(o.kind==OpKind::Text && o.b==TextPolicyDesc))CHECK(guest_put(w,e,{o}));e.put(o);}};
    const GuestPlan p=guest_plan(who,there,2,guest_host(w));CHECK(p.came.size()==5 && p.policies==2 && p.traits==1 && p.no_policy.empty() && !p.lost);take(p);
    const auto of=[&](const GuestPlan &g,unsigned k) {return static_cast<unsigned>(field<uint8_t>(person_num(w,g.came[k].second),0x14D));};
    CHECK(policy_title(w,of(p,0))==L"저기것" && of(p,0)!=120 && read_policy(w,of(p,0),0)==3 && read_policy(w,of(p,0),2)==4 && read_policy(w,of(p,0),PolicyFieldRow)==2 && read_policy(w,of(p,0),PolicyFieldCost)==7 && number_with(tags_of(e.ops,NumberPolicy),77)==of(p,0));
    CHECK(of(p,1)==9 && policy_title(w,of(p,2))==L"고친것" && of(p,2)!=5 && read_policy(w,of(p,2),0)==1 && read_policy(w,of(p,2),PolicyFieldCost)==9 && of(p,3)==6 && rows[120]==mine && rows[9]==same && policy_title(w,5)==L"원정5");
    {const Op *t=e.find_keyed(OpKind::PolicyTrait,of(p,0),0);CHECK(t && policy_trait_level(t->c)==4 && trait_name(w,policy_trait_number(t->c))==L"새개성");}
    const GuestPlan again=guest_plan(who,there,2,guest_host(w));CHECK(!again.policies && !again.traits);take(again);CHECK(of(again,0)==of(p,0) && of(again,2)==of(p,2));
    GuestHost full=guest_host(w);full.policies.clear();const auto here=full.policy_here;full.policy_here=[here](unsigned id) {const std::wstring s=here(id);return s==L"저기것"?std::wstring():s;};
    const GuestPlan none=guest_plan({who[0]},there,2,full);CHECK(none.no_policy.size()==1 && !none.policies);for(const Op &o:none.ops)CHECK(o.kind!=OpKind::PolicyDef && !(o.kind==OpKind::PersonFieldSet && o.b==FieldPolicy));
    // a preset: a new policy finds a place beside mine, one of the original stays where it is (moved, it had only the values its maker changed)
    unsigned lost=9;const Numbers n=merge_numbers(w,{text_op(120,TextPolicyName,L"여기것"),{OpKind::NumberTag,NumberPolicy,120,5},text_op(5,TextPolicyName,L"내이름"),{OpKind::NumberTag,NumberPolicy,5,6}},there,[](uint32_t) {return true;},lost);
    CHECK(!lost && n.to(NumberPolicy,120)!=120 && n.to(NumberPolicy,5)==5);
}
static void test_guest_files() {   // the scenarios of this PC, read only. Every officer of each comes into a mock world, twice, and the file it is saved in is read again.
    char *given=nullptr;size_t given_size=0;_dupenv_s(&given,&given_size,"SAN14_GUEST_FILES");const std::string dir=given?given:"";free(given);if(dir.empty()) {printf("scenario files not given, not checked (SAN14_GUEST_FILES)\n");return;}
    const auto read=[](const std::string &p) {std::ifstream f(std::filesystem::u8path(p),std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});};std::map<int,std::string> bodies;std::ifstream list(dir+"/list.txt");std::string line;unsigned files=0,officers=0;
    for(std::string row;std::getline(list,row);) {   // <base>|<body file or empty>|<scenario file>
        const size_t p=row.find('|'),q=row.find('|',p+1);if(p==std::string::npos || q==std::string::npos)continue;
        const std::string at=row.substr(q+1);Scenario s;unsigned skipped=0;const std::string text=read(at);if(!parse_scenario(text,s,&skipped)) {printf("   not a scenario: %s\n",at.c_str());continue;}
        const std::string original=read(row.substr(p+1,q-p-1));std::string mine=original;if(original.empty())continue;
        if(!s.body.empty() && scenario_body::apply_line(mine,s.body)!=scenario_body::Good) {printf("   another original: %s\n",at.c_str());continue;}
        const auto guests=guests_of(s.edits.ops,mine,original);++files;officers+=static_cast<unsigned>(guests.size());unsigned made=0,pictured=0,tagged=0;for(const Guest &g:guests) {made+=g.made;pictured+=g.pictured;tagged+=g.picture!=0;CHECK(!g.called().empty() && g.tag);}
        Fake f;World w;guest_world(f,w);EditSet e;const GuestSeen was=guest_seen(w);std::vector<const Guest *> who;for(const Guest &g:guests)who.push_back(&g);
        const GuestPlan first=guest_plan(who,s.edits.ops,2,guest_host(w));CHECK(first.came.size()==std::min<size_t>(guests.size(),150));CHECK(guest_put(w,e,first.ops));guest_kept(w,was,first,2,at.c_str());
        {const Tags here=tags_of(e.ops,NumberPerson);unsigned lost=0;for(size_t i=0;i<first.came.size();++i)lost+=guest_here(here,guests[i])==0;CHECK(!lost);}
        {   // every trait and tactic of every officer: it came under its name, or it is told that there was no place for it
            const GuestHost h=guest_host(w);using namespace guest_plan_part;std::map<unsigned,const Guest *> there;for(const Guest &g:guests)there[g.number]=&g;unsigned missing=0,several=0;
            const std::set<std::wstring> no_t(first.no_trait.begin(),first.no_trait.end()),no_a(first.no_tactic.begin(),first.no_tactic.end());std::map<std::wstring,std::set<unsigned>> ids[2];
            for(const auto &c:first.came) {
                const Guest &g=*there[c.first];uint8_t *here=person_num(w,c.second);std::set<std::wstring> had,has;const TraitRow mine_now=trait_row(here);for(const auto t:mine_now)if(t)has.insert(trait_name(w,t));
                for(unsigned k=0;k<TraitSlots;++k)if(const uint32_t t=g.get(FieldTrait+k)) {const std::wstring n=trait_word(s.edits.ops,t,h);if(!n.empty()) {ids[0][n].insert(t);if(!no_t.count(n))had.insert(n);}}
                missing+=had!=has;had.clear();has.clear();for(unsigned k=0;k<TacticSlots;++k)if(const unsigned t=field<uint8_t>(here,0x130+k))has.insert(tactic_name(w,t));
                for(unsigned k=0;k<TacticSlots;++k)if(const uint32_t t=g.get(FieldTactic+k)) {const std::wstring n=tactic_word(s.edits.ops,t,h);if(!n.empty()) {ids[1][n].insert(t);if(!no_a.count(n))had.insert(n);}}
                missing+=had!=has;
            }
            for(unsigned k=0;k<2;++k)for(const auto &n:ids[k])if(n.second.size()>1) {
                ++several;printf("   %s: %zu %s of one name:",at.substr(at.find_last_of("/\\")+1).c_str(),n.second.size(),k?"tactics":"traits");for(const unsigned id:n.second) {unsigned set=0;for(const Op &o:s.edits.ops)set+=o.a==id && o.kind==(k?OpKind::TacticDef:OpKind::TraitDef);printf(" %u (%u values)",id,set);}printf("\n");
            }
            if(missing || several)printf("   %u officers without something, %u names of several numbers\n",missing,several);CHECK(!missing);
        }
        EditSet back;CHECK(parse(serialize(e),back,&skipped) && !skipped && back.ops.size()==e.ops.size());
        printf("   %-40s officers %3zu (made %3u, other face %3u, picture %3u) came %3zu, new traits %2u, new tactics %2u, no room %zu + %zu, lost %u\n",at.substr(at.find_last_of("/\\")+1).c_str(),guests.size(),made,pictured,tagged,first.came.size(),first.traits,first.tactics,first.no_trait.size(),first.no_tactic.size(),first.lost);
    }
    CHECK(files>0);printf("   %u files, %u officers\n",files,officers);
}
static void test_guest_twins() {   // traits1227-9: two traits of theirs with one name and another effect, and one nobody named (it has its base's name): each stays itself, the next time and alone too
    std::vector<Op> there;for(const unsigned t:{300u,301u}) {for(const Op &o:trait_name_ops(t,L"쌍둥이"))there.push_back(o);there.push_back({OpKind::TraitDef,t,5,t-270});there.push_back({OpKind::NumberTag,NumberTrait,t,t+500});}
    there.push_back({OpKind::TraitDef,400,TraitFieldBase,12});there.push_back({OpKind::TraitDef,400,5,44});
    const Guest both=guest_man(600,L"가",L"나",{{FieldTrait,300},{FieldTrait+1,301},{FieldTrait+2,400}}),second=guest_man(601,L"다",L"라",{{FieldTrait,301}}),first=guest_man(602,L"마",L"바",{{FieldTrait,300}});
    for(const bool tagged:{true,false})for(const bool alone:{false,true}) {
        Fake f;World w;guest_world(f,w);EditSet e;e.base=3;std::vector<Op> from;for(const Op &o:there)if(tagged || o.kind!=OpKind::NumberTag)from.push_back(o);
        const auto come=[&](const Guest &g) {GuestHost h=guest_host(w);h.trait_tags=tags_of(e.ops,NumberTrait);const GuestPlan p=guest_plan({&g},from,2,h);CHECK(!p.lost && p.no_trait.empty() && guest_put(w,e,p.ops));return p;};
        const auto does=[&](const GuestPlan &p) {std::multiset<unsigned> s;for(const uint32_t t:trait_row(person_num(w,p.came[0].second)))if(t)s.insert(static_cast<unsigned>(read_trait_field(trait_at(w,t),5)));return s;};
        using Does=std::multiset<unsigned>;
        if(alone) {const GuestPlan p=come(second);CHECK(p.traits==1 && does(p)==Does{31});const GuestPlan q=come(first);if(tagged)CHECK(q.traits==1 && does(q)==Does{30});const GuestPlan r=come(second);CHECK(!r.traits && does(r)==Does{31});continue;}
        const GuestPlan p=come(both);CHECK(p.traits==3 && does(p)==(Does{30,31,44}));bool named=false;for(const uint32_t t:trait_row(person_num(w,p.came[0].second)))named|=t>=FirstNewTrait && trait_name(w,t)==trait_name(w,12);CHECK(named);
        const GuestPlan q=come(both);CHECK(!q.traits && does(q)==(Does{30,31,44}));if(tagged) {const GuestPlan t=come(second);CHECK(!t.traits && does(t)==Does{31});}
    }
}
static void test_scenario_guests() {test_guest_reading();test_guest_plan();test_guest_twins();test_guest_policies();test_guest_files();}
