// breath1229: OpKind::FaceBreath in the file, in another number, in a shared file, with an officer who goes to another scenario. Included by scenario_editor_people_checks.inl after scenario_guest_checks.inl.
static void test_face_breath() {
    const auto op=[](uint32_t a,uint32_t b,uint32_t c) {return Op{OpKind::FaceBreath,a,b,c};};const auto at=[](uint32_t x,uint32_t y) {return x<<16|y;};
    CHECK(op_valid(op(7000,0,1)) && op_valid(op(7999,0,0)) && !op_valid(op(6999,0,1)) && !op_valid(op(8000,0,1)) && !op_valid(op(7000,0,2)) && !op_valid(op(7000,17,0)) && op_valid(op(7000,16,at(0,5))));
    CHECK(op_valid(op(7000,1,at(636,895))) && !op_valid(op(7000,1,at(637,895))) && !op_valid(op(7000,1,at(636,896))) && !op_valid(op(7000,1,at(0,4))) && op_valid(op(7000,1,0)) && !op_valid(op(7000,1,0xFFFFFFFFu)));
    CHECK(keyed(OpKind::FaceBreath) && load_level(op(7000,0,1)) && !ground_bound(op(7000,0,1)) && preset_kind(op(7000,0,1))==PresetData && !picture_op(op(7000,0,1)));
    std::vector<Op> ops;for(const uint32_t f:{7000u,7003u,7999u})for(uint32_t b=0;b<BreathCells;++b)ops.push_back(op(f,b,!b?1:b<4 || (b>8 && b<12)?at((b-1)%8*318,400+b*20):0));
    Scenario s;s.name=L"숨";s.base=3;for(const Op &o:ops)CHECK(s.edits.put(o));for(const Op &o:ops)CHECK(s.edits.put(o));CHECK(s.edits.ops.size()==3*BreathCells);
    Scenario r;unsigned lost=9;CHECK(parse_scenario(serialize_scenario(s),r,&lost) && !lost && r.edits.ops.size()==ops.size());for(size_t i=0;i<ops.size() && i<r.edits.ops.size();++i)CHECK(r.edits.ops[i].kind==ops[i].kind && r.edits.ops[i].a==ops[i].a && r.edits.ops[i].b==ops[i].b && r.edits.ops[i].c==ops[i].c);
    Numbers n;n.face[7000]=7050;std::vector<Op> v=ops;renumber(v,n);CHECK(v[0].a==7050 && v[1].a==7050 && v[1].c==ops[1].c && v[BreathCells].a==7003);
    CHECK(made_of(ops,NumberFace)==(std::set<uint32_t>{7000,7003,7999}));
    std::vector<Op> d=ops;d.push_back({OpKind::PersonFieldSet,13,FieldFace,7000});drop_breath(d,[](uint32_t f) {return f==7999;});CHECK(d.size()==2*BreathCells+1 && made_of(d,NumberFace)==(std::set<uint32_t>{7000,7999}));
    Fake f;World w;guest_world(f,w);std::vector<Op> there=ops;there.push_back({OpKind::NumberTag,NumberFace,7000,400});Guest a=guest_man(600,L"이",L"순신",{{FieldFace,7000}}),b=guest_man(601,L"",L"원균",{{FieldFace,12}});a.picture=400;
    const GuestPlan p=guest_plan({&a,&b},there,2,guest_host(w));unsigned came=0;for(const Op &o:p.ops)if(o.kind==OpKind::FaceBreath) {++came;CHECK(o.a==7000 && op_valid(o));}CHECK(came==BreathCells);
}
