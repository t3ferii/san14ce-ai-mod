// map1224-20..23: 국호, the letter of a flag, a new ruler, 군사·시정, policies. Mock world (build() of the fixture), not an in-game check.
static Fake &build_force(Fake &f) {
    build(f);World w=f.world();
    for(unsigned k=1;k<=MaxKingdom;++k)put_text(f.make(KingdomTable,k,0x90),KingdomName,4,k<FirstOwnKingdom?L"위":L"국호");
    for(unsigned k=1;k<=MaxPolicy;++k) {uint8_t *p=f.make(off::PolicyTable,k,0xA8);put_text(p,PolicyName,6,k<=8?L"원작"+std::to_wstring(k):std::wstring(L"정책"));if(k<=8) {p[PolicyEffectAt]=static_cast<uint8_t>(k);p[PolicyRowAt]=static_cast<uint8_t>((k-1)%5);}}
    for(unsigned k=1;k<=MaxPolicyEffect;++k)put_text(f.make(PolicyEffectTable,k,0xB0),PolicyEffectName,10,L"효과"+std::to_wstring(k));
    for(unsigned k=1;k<=6;++k) {uint8_t *e=f.make(PrincipleTable,k,0x90);for(unsigned r=0;r<5;++r)e[PrincipleSeats+r]=static_cast<uint8_t>(k==1?2:1);}
    for(unsigned n:{10u,11u,12u,13u,14u,20u,21u}) {uint8_t *p=P(f,n);field<uint8_t>(p,0x14C)=1;field<uint16_t>(p,0x182)=3;}
    (void)w;return f;
}
static void test_force_words() {
    CHECK(op_valid({OpKind::ForceSet,1,ForceFieldKingdom,100}) && !op_valid({OpKind::ForceSet,1,ForceFieldKingdom,101}) && !op_valid({OpKind::ForceSet,1,6,1}) && op_valid({OpKind::ForceSet,1,45,7}) && !op_valid({OpKind::ForceSet,1,49,8}));
    CHECK(op_valid({OpKind::PrincipleDef,6,9,7}) && !op_valid({OpKind::PrincipleDef,0,0,1}) && !op_valid({OpKind::PrincipleDef,7,0,1}) && !op_valid({OpKind::PrincipleDef,1,10,1}) && !op_valid({OpKind::PrincipleDef,1,0,8}) && load_level({OpKind::PrincipleDef,1,0,1}));
    CHECK(op_valid({OpKind::ForceSet,1,ForceFieldSeat+34,12}) && op_valid({OpKind::ForceSet,1,ForceFieldSeat,0}) && op_valid({OpKind::ForceSet,1,ForceFieldBook+30,99}) && !op_valid({OpKind::ForceSet,1,ForceFieldBook+31,1}));
    CHECK(op_valid({OpKind::ForceSet,1,ForceFieldPlan+79,1}) && !op_valid({OpKind::ForceSet,1,ForceFieldPlan+80,1}) && !op_valid({OpKind::ForceSet,1,ForceFieldPlan+1,2}) && !op_valid({OpKind::ForceSet,1,ForceFieldPlan,1}));
    CHECK(op_valid(text_op(49,TextKingdomName,L"신라국")) && op_valid(text_op(48,TextKingdomName,L"신라")) && !op_valid(text_op(0,TextKingdomName,L"신라")) && !op_valid(text_op(49,TextKingdomName,L"네글자다")) && load_level(text_op(49,TextKingdomName,L"신라")));
    CHECK(op_valid(text_op(9,TextPolicyName,L"다섯글자다")) && !op_valid(text_op(121,TextPolicyName,L"가")) && op_valid(text_op(9,TextPolicyDesc,std::wstring(45,L'가').c_str())) && !op_valid(text_op(9,TextPolicyDesc,std::wstring(46,L'가').c_str())));
    CHECK(op_valid({OpKind::PolicyDef,9,0,37}) && !op_valid({OpKind::PolicyDef,9,0,43}) && !op_valid({OpKind::PolicyDef,9,PolicyFieldRow,5}) && op_valid({OpKind::PolicyDef,9,PolicyFieldCost,99}));
    CHECK(op_valid({OpKind::PolicyLevel,1,9,30}) && !op_valid({OpKind::PolicyLevel,1,10,30}) && !op_valid({OpKind::PolicyLevel,14,0,30}));   // 14 is read by its level only
    CHECK(op_valid({OpKind::PolicyTrait,9,0,policy_trait_word(300,5)}) && !op_valid({OpKind::PolicyTrait,9,0,policy_trait_word(300,0)}) && !op_valid({OpKind::PolicyTrait,9,0,policy_trait_word(300,11)}) && op_valid({OpKind::PolicyTrait,9,0,0}));
    // the letter stands for the force it was made for, not for its number
    const uint32_t by_ruler=flag_word(L'산',0,10),by_name=flag_word(L'라',49,10);
    CHECK(flag_letter_of(by_ruler,0,10)==L'산' && !flag_letter_of(by_ruler,0,20) && !flag_letter_of(by_ruler,49,10) && flag_letter_of(by_name,49,20)==L'라' && !flag_letter_of(by_name,0,10) && !flag_letter_of(0,0,0));
    CHECK(op_valid({OpKind::FlagLetter,1,0,by_ruler}) && op_valid({OpKind::FlagLetter,1,0,by_name}) && !op_valid({OpKind::FlagLetter,1,0,L'산'}) && !op_valid({OpKind::FlagLetter,1,0,flag_word(0xD800,0,10)}));
    EditSet s;s.name=L"국호";s.base=3;
    for(const Op &o:{Op{OpKind::ForceSet,1,ForceFieldKingdom,49},text_op(49,TextKingdomName,L"신라"),Op{OpKind::FlagLetter,1,0,by_name},Op{OpKind::RulerSet,1,12,0},text_op(9,TextPolicyName,L"화랑도"),Op{OpKind::PolicyDef,9,0,37},Op{OpKind::PolicyLevel,1,9,40},Op{OpKind::PolicyTrait,9,0,policy_trait_word(300,5)}})CHECK(s.put(o));
    CHECK(s.put({OpKind::PolicyDef,9,0,1}) && s.ops.size()==8);   // keyed
    EditSet back;unsigned skipped=9;CHECK(parse(serialize(s),back,&skipped) && !skipped && back.ops.size()==s.ops.size());
    for(size_t i=0;i<back.ops.size() && i<s.ops.size();++i)CHECK(back.ops[i].kind==s.ops[i].kind && back.ops[i].a==s.ops[i].a && back.ops[i].b==s.ops[i].b && back.ops[i].c==s.ops[i].c);
    // the officers and traits these ops name take new numbers
    Numbers n;n.person[3150]=3149;n.trait[355]=300;
    std::vector<Op> v={{OpKind::ForceSet,1,ForceFieldSeat+1,3150},{OpKind::ForceSet,1,ForceFieldDoctrine,3150},{OpKind::FlagLetter,1,0,flag_word(L'산',0,3150)},{OpKind::FlagLetter,1,0,by_name},{OpKind::RulerSet,1,3150,0},{OpKind::PolicyTrait,9,0,policy_trait_word(355,5)}};
    renumber(v,n);
    CHECK(v[0].c==3149 && v[1].c==3150 && v[2].c==flag_word(L'산',0,3149) && v[3].c==by_name && v[4].b==3149 && v[5].c==policy_trait_word(300,5));
}
static void test_force_policy() {
    Fake f;build_force(f);World w=f.world();
    CHECK(apply_kingdom_name(w,text_op(49,TextKingdomName,L"신라")) && kingdom_name(w,49)==L"신라");
    {   // map1224-50: the description of a 국호, an original one too
        const std::wstring words=L"서라벌에서 일어난 나라";CHECK(op_valid(text_op(49,TextKingdomDesc,words.c_str())) && op_valid(text_op(5,TextKingdomDesc,words.c_str())) && !op_valid(text_op(0,TextKingdomDesc,words.c_str())));
        CHECK(apply_kingdom_name(w,text_op(49,TextKingdomDesc,words.c_str())) && kingdom_desc(w,49)==words && kingdom_name(w,49)==L"신라" && made_of({text_op(5,TextKingdomName,L"조선")},NumberKingdom).empty());
    }
    CHECK(free_policy(w,{})==9 && free_policy(w,{Op{OpKind::PolicyDef,9,0,1}})==10 && !spare_policy(w,1));
    CHECK(apply_policy(w,{OpKind::PolicyDef,9,0,37}) && apply_policy(w,{OpKind::PolicyDef,9,1,5}) && apply_policy(w,{OpKind::PolicyDef,9,2,37}));
    CHECK(read_policy(w,9,0)==0 && read_policy(w,9,1)==5 && read_policy(w,9,2)==37 && !spare_policy(w,9));   // an effect once in a policy
    CHECK(apply_policy(w,{OpKind::PolicyDef,9,PolicyFieldRow,3}) && apply_policy(w,{OpKind::PolicyDef,9,PolicyFieldCost,12}) && read_policy(w,9,PolicyFieldRow)==3 && read_policy(w,9,PolicyFieldCost)==12);
    CHECK(apply_policy_text(w,text_op(9,TextPolicyName,L"화랑도")) && policy_title(w,9)==L"화랑도" && !apply_policy_text(w,text_op(9,TextPolicyName,L"")));
    CHECK(policy_sentence(w,9,policy_trait_word(300,5),L"신속")==L"효과5，효과37，Lv5 모두 신속" && policy_sentence(w,20,0,L"")==L"효과 없음");
}
static void test_force_council() {
    Fake f;build_force(f);World w=f.world();
    for(unsigned n:{11u,12u,13u,14u})field<uint8_t>(P(f,n),0x14D)=1;   // 전투
    CHECK(council_room(w,1,0)==2);
    const auto seat=[&](unsigned k) {return read_force_field(w,1,ForceFieldSeat+k);};
    CHECK(apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldSeat,12}) && apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldSeat+1,13}) && seat(0)==12 && seat(1)==13);
    CHECK(apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldSeat+1,12}) && seat(0)==13 && seat(1)==12 && settle_council(w)==0);   // he moves, not twice, and the row has no gap
    CHECK(!apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldSeat+1,20}) && !apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldSeat+1,10}));   // another force's, the ruler
    CHECK(apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldAdvisor,12}) && read_force_field(w,1,ForceFieldAdvisor)==12 && seat(0)==13 && seat(1)==0);
    CHECK(apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldSeat,11}) && apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldSeat+1,13}) && apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldSeat+2,14}));
    CHECK(settle_council(w) && seat(0)==11 && seat(1)==13 && seat(2)==0);   // two seats only
    // a policy that is new and stands in its row only after the definitions are in: the seat waits for settle_council, which comes after them
    EditSet s;s.put({OpKind::PolicyDef,9,PolicyFieldRow,3});s.put({OpKind::PersonFieldSet,14,FieldPolicy,9});s.put({OpKind::ForceSet,1,ForceFieldSeat+21,14});
    CHECK(apply_structure(w,s).applied==2 && seat(21)==14 && has_council_ops(s.ops));
    for(const Op &o:s.ops)if(o.kind==OpKind::PolicyDef)apply_policy(w,o);
    CHECK(settle_council(w)==0 && seat(21)==14);
    CHECK(apply_policy(w,{OpKind::PolicyDef,9,PolicyFieldRow,0}) && settle_council(w)==1 && seat(21)==0);
    CHECK(apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldBook+4,7}) && read_force_field(w,1,ForceFieldBook+4)==7 && apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldPlan+9,1}) && force_at(w,1)[ForcePlanBits+1]==1 && read_force_field(w,1,ForceFieldPlan+9)==1);
    CHECK(apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldPlan+9,0}) && force_at(w,1)[ForcePlanBits+1]==0 && apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldDoctrine,1234}) && read_force_field(w,1,ForceFieldDoctrine)==1234);
}
static void test_principle_seats() {   // map1224-24: the seats come from the ruler's 주의; what a force opened stays its own, and a row never has more than seven
    Fake f;build_force(f);World w=f.world();uint8_t *o=force_at(w,1);
    for(unsigned n:{11u,12u,13u})field<uint8_t>(P(f,n),0x14D)=1;
    CHECK(force_principle(w,1)==1 && council_room(w,1,0)==2 && council_room(w,1,4)==2 && read_principle(w,1,0)==2 && read_principle(w,0,0)==0);
    CHECK(apply_principle(w,{OpKind::PrincipleDef,1,0,3}) && council_room(w,1,0)==3 && council_room(w,1,1)==2 && read_principle(w,2,0)==1);
    CHECK(apply_principle(w,{OpKind::PrincipleDef,1,5,6}) && read_principle(w,1,5)==6 && council_room(w,1,0)==3);
    CHECK(apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldOpened,5}) && read_force_field(w,1,ForceFieldOpened)==5 && o[CouncilExtraAt]==5 && o[CouncilExtraAt+CouncilStep]==0);
    CHECK(settle_council(w)==1 && o[CouncilExtraAt]==4 && council_room(w,1,0)==7 && settle_council(w)==0);
    for(unsigned k=0;k<3;++k)CHECK(apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldSeat+k,11+k}));
    CHECK(settle_council(w)==0 && apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldOpened,0}) && apply_principle(w,{OpKind::PrincipleDef,1,0,1}));
    CHECK(settle_council(w)==2 && read_force_field(w,1,ForceFieldSeat)==11 && read_force_field(w,1,ForceFieldSeat+1)==0);
    EditSet s,back;unsigned skipped=9;s.put({OpKind::PrincipleDef,5,2,4});s.put({OpKind::PrincipleDef,5,2,6});
    CHECK(s.ops.size()==1 && has_council_ops(s.ops) && parse(serialize(s),back,&skipped) && !skipped && back.ops.size()==1 && back.ops[0].kind==OpKind::PrincipleDef && back.ops[0].c==6);
}
static void test_force_plan_wait() {   // a 방책 the game left waiting for the next turn: giving it here ends the wait, its neighbours keep theirs
    Fake f;build_force(f);World w=f.world();uint8_t *o=force_at(w,1);
    for(unsigned k=0;k<ForcePlanFields;++k)f.make(PlanTable,k,0x50);
    for(unsigned k=1;k<ForcePlanFields;++k)field<uint8_t *>(w.root,PlansByNumber+k*8)=entry(w,PlanTable,k);
    entry(w,PlanTable,10)[PlanNext]=11;entry(w,PlanTable,10)[PlanNext+5]=79;entry(w,PlanTable,9)[PlanNext]=2;
    o[ForcePlanWait+1]=0xFF;o[ForcePlanBits+1]=0x01;   // number 9 has bit 8
    CHECK(read_force_field(w,1,ForceFieldPlan+9)==1 && read_force_field(w,1,ForceFieldPlan+8)==0);
    CHECK(apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldPlan+10,1}) && o[ForcePlanBits+1]==0x03 && o[ForcePlanWait+1]==0xFD);
    CHECK(o[ForcePlanOpen]==0x03 && o[ForcePlanOpen+1]==0x04 && o[ForcePlanOpen+9]==0x40);   // the first, 2, 11, 79
    CHECK(apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldPlan+9,0}) && o[ForcePlanBits+1]==0x02 && o[ForcePlanWait+1]==0xFC && o[ForcePlanWait]==0 && o[ForcePlanBits]==0);
    CHECK(o[ForcePlanOpen]==0x01 && o[ForcePlanOpen+1]==0x04);   // 9 opened 2
}
static void test_new_ruler() {
    Fake f;build_force(f);World w=f.world();
    field<uint16_t>(base_at(w,1),off::BaseGovernor)=10;field<uint8_t>(P(f,14),off::PersonCorps)=2;field<uint8_t>(P(f,14),off::PersonPost)=7;field<uint8_t>(P(f,14),0x14C)=2;
    field<uint8_t>(P(f,13),0x14D)=1;council_seat(force_at(w,1),0,0)=13;council_seat(force_at(w,1),0,1)=14;force_at(w,1)[CouncilExtraAt]=2;
    CHECK(!apply_structure_op(w,{OpKind::RulerSet,1,20,0}) && !apply_structure_op(w,{OpKind::RulerSet,1,10,0}) && !apply_structure_op(w,{OpKind::RulerSet,1,11,0}) && !apply_structure_op(w,{OpKind::RulerSet,1,30,0}));
    CHECK(apply_structure_op(w,{OpKind::RulerSet,1,14,0}));uint8_t *now=P(f,14),*was=P(f,10);
    CHECK(field<uint16_t>(force_at(w,1),off::ForceRuler)==14 && field<uint8_t>(now,off::PersonStatus)==StRuler && field<uint8_t>(was,off::PersonStatus)==StPlain);
    CHECK(field<uint16_t>(now,off::PersonHome)==1 && field<uint16_t>(now,off::PersonLocation)==1 && field<uint8_t>(now,off::PersonCorps)==1 && person_force_of(w,was)==1 && field<uint8_t>(was,off::PersonPost)==7);
    CHECK(field<uint16_t>(corps_at(w,1),off::CorpsLeader)==14 && field<uint16_t>(base_at(w,1),off::BaseGovernor)==14 && field<uint16_t>(corps_at(w,2),off::CorpsLeader)==11 && field<uint16_t>(base_at(w,52),off::BaseGovernor)==11);
    CHECK(council_seat(force_at(w,1),0,1)==0 && council_seat(force_at(w,1),0,0)==13 && force_at(w,1)[CouncilExtraAt]==0);   // another 주의: the seats opened later are gone
    IntegrityRule r[IntegrityRules];integrity(w,r);CHECK(!r[3].bad && !r[5].bad);
}
static void test_policy_traits() {
    Fake f;build_force(f);World w=f.world();uint32_t words[MaxPolicy+1]={};uint16_t out[4]={};const auto none=[](uint8_t *) {return 0u;};
    words[9]=policy_trait_word(300,5);
    CHECK(force_policy_traits(w,1,words,none,out,4)==0);
    for(unsigned n:{10u,13u})field<uint8_t>(P(f,n),0x14D)=9;
    CHECK(force_policy_traits(w,1,words,none,out,4)==0);   // the ruler alone: Lv 3
    council_seat(force_at(w,1),0,0)=13;CHECK(force_policy_traits(w,1,words,none,out,4)==1 && out[0]==300 && force_policy_traits(w,2,words,none,out,4)==0);   // 3 + 3
    council_wait(force_at(w,1),0,0)=100;CHECK(force_policy_traits(w,1,words,none,out,4)==0);   // still on his way
    CHECK(force_policy_traits(w,1,words,[](uint8_t *) {return 2u;},out,4)==1);   // merit levels count
}
static void test_council_rules() {   // map1224-33: the seats of one force alone
    Fake f;build_force(f);World w=f.world();clear_council_rules();
    CHECK(op_valid({OpKind::CouncilRule,1,0,council_word(3,7)}) && op_valid({OpKind::CouncilRule,1,4,council_word(0,0)}) && !op_valid({OpKind::CouncilRule,1,5,council_word(1,1)}) && !op_valid({OpKind::CouncilRule,0,0,council_word(1,1)}));
    CHECK(!op_valid({OpKind::CouncilRule,1,0,council_word(4,3)}) && !op_valid({OpKind::CouncilRule,1,0,council_word(1,8)}) && !op_valid({OpKind::CouncilRule,1,0,0}) && load_level({OpKind::CouncilRule,1,0,council_word(1,1)}) && keyed(OpKind::CouncilRule));
    EditSet s;s.name=L"칸";s.base=3;CHECK(s.put({OpKind::CouncilRule,1,0,council_word(2,3)}) && s.put({OpKind::CouncilRule,1,0,council_word(5,7)}) && s.put({OpKind::CouncilRule,2,3,council_word(0,4)}) && s.ops.size()==2);
    EditSet back;unsigned skipped=9;CHECK(parse(serialize(s),back,&skipped) && !skipped && back.ops.size()==2 && back.ops[0].c==council_word(5,7) && back.ops[1].b==3);
    // two forces of one 주의: only the one with the rule changes
    field<uint8_t>(P(f,20),0x14C)=1;for(unsigned r=0;r<5;++r)principle_at(w,1)[PrincipleSeats+5+r]=4;
    CHECK(force_principle(w,1)==1 && force_principle(w,2)==1 && council_room(w,2,0)==2 && council_limit(w,2,0)==4);
    CHECK(apply_council_rule({OpKind::CouncilRule,1,0,council_word(5,7)}) && council_room(w,1,0)==5 && council_limit(w,1,0)==7 && council_room(w,1,1)==2 && council_limit(w,1,1)==4 && council_room(w,2,0)==2 && council_limit(w,2,0)==4);
    CHECK(principle_at(w,1)[PrincipleSeats]==2 && principle_at(w,1)[PrincipleSeats+5]==4);
    uint8_t view[0x90];memcpy(view,principle_at(w,1),sizeof(view));CHECK(council_view(view,1) && view[PrincipleSeats]==5 && view[PrincipleSeats+5]==7 && view[PrincipleSeats+1]==2 && !memcmp(view,principle_at(w,1),PrincipleSeats));
    memcpy(view,principle_at(w,1),sizeof(view));CHECK(!council_view(view,2) && !memcmp(view,principle_at(w,1),sizeof(view)));
    // the 시정 screen hands in a copy of the record
    std::vector<uint8_t> copy(force_at(w,1),force_at(w,1)+0x1F0);CHECK(council_force(w,force_at(w,1))==1 && council_force(w,copy.data())==1 && council_force(w,force_at(w,2))==2 && !council_force(w,nullptr));
    // a seat the game opens later comes on top, up to the most
    uint8_t *o=force_at(w,1);o[CouncilExtraAt]=2;CHECK(council_room(w,1,0)==7 && settle_council(w)==0);o[CouncilExtraAt]=4;CHECK(council_room(w,1,0)==7 && settle_council(w)==1 && o[CouncilExtraAt]==2);o[CouncilExtraAt]=0;
    // the officers in the added seats stay when the rule stands before the council is settled (new game and load: fixdefs::apply), and go without it
    for(unsigned n:{11u,12u,13u,14u})field<uint8_t>(P(f,n),0x14D)=1;
    for(unsigned k=0;k<4;++k)CHECK(apply_structure_op(w,{OpKind::ForceSet,1,ForceFieldSeat+k,11+k}));
    CHECK(settle_council(w)==0 && council_seat(o,0,3)==14 && has_council_ops({Op{OpKind::CouncilRule,1,0,council_word(5,7)}}));
    // a new ruler of another 주의 keeps the rule of his force
    CHECK(apply_structure_op(w,{OpKind::RulerSet,1,14,0}));field<uint8_t>(P(f,14),0x14C)=2;CHECK(force_principle(w,1)==2 && council_room(w,1,0)==5 && council_room(w,1,1)==1);
    CHECK(probe_value(w,Probe{PrCouncil,0,1},nullptr)==council_word(5,7) && !probe_value(w,Probe{PrCouncil,0,2},nullptr));
    clear_council_rules();CHECK(council_room(w,1,0)==1 && settle_council(w));
    // a preset names the force by its ruler
    std::vector<Drop> drops;const std::vector<Op> to=fit_ops(w,{Op{OpKind::CouncilRule,7,0,council_word(1,2)}},{{7u,20u}},drops);CHECK(drops.empty() && to.size()==1 && to[0].a==2);
    CHECK(preset_kind({OpKind::CouncilRule,1,0,council_word(1,2)})==PresetScene);
}
static void test_force_edits() {test_council_rules();test_force_words();test_force_policy();test_force_council();test_principle_seats();test_force_plan_wait();test_new_ruler();test_policy_traits();}
