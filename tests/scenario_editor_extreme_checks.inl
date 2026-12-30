// traits1227-6 (user 2026-12-27 「뭐야 극한조건 테스트나 경계값 테스트도 해야지」): the traits 356..1355 and 진형 상성 at their limits, in the editor's model. With the real DLLs and the
// original's own code: tests/bench/extra_trait_extremes.py and form_extremes.py. Not an in-game check.
#define CHECK_AT(c,at) do{++checks;if(!(c)){++failures;printf("FAIL %s:%d %s at %u\n",__FILE__,__LINE__,#c,static_cast<unsigned>(at));}}while(0)
struct Dice {unsigned seed;unsigned operator()(unsigned below) {seed=seed*1103515245u+12345u;return (seed>>16)%below;}};
// What the original asks of an officer's nine slots (226DB0): its own numbers, none twice, none that is switched off.
static bool lawful(const World &w,uint8_t *p) {
    const TraitRow v=stored_trait_row(p);
    for(unsigned k=0;k<TraitSlots;++k) {
        if(!v[k])continue;
        if(v[k]>MaxTrait || !(field<uint8_t>(trait_at(w,v[k]),off::TraitFlags)&TraitOpen))return false;
        for(unsigned j=0;j<k;++j)if(v[j]==v[k])return false;
    }
    return true;
}
static void test_extreme_numbers() {
    Fake f;extra_world(f);const World w=f.world();Package k;package_on(k,w);learn_extra_traits({});
    // ---- all thousand of them, and the one after. Four have no base (0, 256 ..): an empty record is what they start with, the package has nothing to make
    std::vector<Op> all;
    for(unsigned i=0;i<1000;++i) {const unsigned id=free_extra_trait();CHECK_AT(id==356+i,i);CHECK(extra_ops(w,{after(id,i%256),{OpKind::TraitName,id,0,0xAC00u+i}}));all.push_back(after(id,i%256));all.push_back({OpKind::TraitName,id,0,0xAC00u+i});}
    CHECK(!free_extra_trait() && k.made==996 && free_new_trait(w,79)==355 && free_new_trait(w,0)==355);
    for(unsigned id=1;id<=355;++id)field<uint16_t>(trait_at(w,id),off::TraitName)=0x4E00,field<uint8_t>(trait_at(w,id),off::TraitEffect)=1;
    CHECK(!free_new_trait(w,79) && !free_new_trait(w,0) && !free_new_trait(w,1355));                       // nothing is left: said, not a number that is somebody's
    // one more comes with a file: no place, and nobody's trait is taken for it
    {std::vector<Op> come={after(356,20),give(21,0,356)};Numbers n;const unsigned lost=find_places(come,n,[&](unsigned kind,uint32_t v) {return kind==NumberTrait?extra_number(v)?extra_made(v):trait_in_use(w,v):new_person_in_use(w,v);},[](unsigned,uint32_t) {return 0u;});CHECK(lost);}
    // ---- the numbers at both ends of everything
    for(const uint32_t n:{0u,356u-1,1355u+1,0x7FFFu,0xFFFFu,0x10000u,0x7FFFFFFFu,0x80000000u,0xFFFFFFFFu}) {
        CHECK_AT(!extra_made(n) && !extra_number(n) && !op_valid(after(n,1)) && (n<=355 || (!op_valid(give(13,0,n)) && !trait_at(w,n))),n);
        CHECK_AT(n<256 || trait_base(n)==0,n);CHECK_AT(n==0 || n==355 || !stored_trait(n),n);
    }
    CHECK(trait_at(w,356) && trait_at(w,1355) && extra_made(356) && extra_made(1355) && trait_base(1355)==999%256);
    // ---- every field of the first and the last, at the ends of what it takes: read back whole, and the record beside it untouched
    const uint32_t ends[]={0u,1u,2u,99u,100u,126u,127u,128u,254u,255u,256u,720u,721u,32767u,32768u,65535u,65536u,0x7FFFFFFFu,0x80000000u,static_cast<uint32_t>(-1),static_cast<uint32_t>(-128),static_cast<uint32_t>(-32768),static_cast<uint32_t>(-32769),0xFFFFFFFEu};
    unsigned taken=0,refused=0;
    for(const unsigned id:{356u,357u,1354u,1355u})for(unsigned b=0;b<TraitFields;++b)if(b!=TraitFieldBase)for(const uint32_t v:ends) {
        const Op o{OpKind::TraitDef,id,b,v};const std::vector<uint8_t> was=k.objects;
        if(!op_valid(o)) {++refused;continue;}
        const bool ok=apply_trait_def(w,o);CHECK_AT(ok,id*100+b);++taken;
        const size_t at=(id-356)*size_t{0xE8};bool beside=true;for(size_t i=0;i<was.size();++i)if((i<at+off::TraitName || i>=at+0xE8) && k.objects[i]!=was[i])beside=false;
        CHECK_AT(beside,id*100+b);
        CHECK_AT(read_trait_field(trait_at(w,id),b)==as_signed(v),id*100+b);
    }
    CHECK(taken>200 && refused>200);
    // ---- the longest name, and one with nothing in it
    for(const unsigned id:{356u,1355u}) {
        for(unsigned i=0;i<4;++i) {const Op o{OpKind::TraitName,id,i,0xAC01AC00u};CHECK(op_valid(o)==(i<3));apply_trait_name(w,o);}
        CHECK(trait_name(w,id)==L"\uAC00\uAC01\uAC00\uAC01\uAC00");
    }
    CHECK(trait_name(w,357).size()<=off::TraitNameChars && k.objects.size()==1000u*0xE8);
    // ---- the file of a thousand: written, read, a thousand made again, nothing of it left for the next game
    EditSet mark;mark.name=L"\uCC9C";mark.base=2;for(const Op &o:all)CHECK(mark.put(o));
    const std::string text=serialize(mark);EditSet read;unsigned skipped=9;CHECK(parse(text,read,&skipped) && !skipped && read.ops.size()==2000);
    k.made=0;
    for(unsigned round=0;round<200;++round) {
        package_on(k,w);learn_extra_traits(round%2?read.ops:std::vector<Op>{});unsigned made=0;for(unsigned id=356;id<=1355;++id)made+=extra_made(id);
        CHECK_AT(made==(round%2?1000u:0u) && k.made==(round%2?996u:0u),round);if(!(round%2))for(const uint8_t b:k.objects)if(b) {CHECK_AT(false,round);break;}
        k.made=0;
    }
    package_off();
}
// Every slot of every officer changed at random, thousands of times: what he shows is what was given, what is stored stays lawful, a save brings all of it back.
static void test_extreme_rows() {
    Fake f;extra_world(f);const World w=f.world();Package k;package_on(k,w);learn_extra_traits({});Dice roll{20261227};
    EditSet set;set.name=L"R";set.base=2;
    const auto put=[&](const Op &o) {const bool ok=op_valid(o) && set.put(o);CHECK(ok);return ok;};
    std::vector<Op> first;for(unsigned id=356;id<=1355;++id)first.push_back(after(id,roll(3)?1+roll(40):0));      // forty originals under seven hundred copies: many of one base
    for(const unsigned id:{5u,9u})first.push_back({OpKind::TraitDef,id,TraitFieldFlags,2});                                                                                        // two of them switched off
    for(const Op &o:first)put(o);CHECK(extra_ops(w,first));refresh_extra_rows(w);
    std::vector<uint8_t *> people;std::vector<unsigned> number;for(unsigned n=1;n<=MaxPerson;++n)if(uint8_t *p=person_num(w,n)) {if(!person_field_allowed(w,n,FieldTrait)) {if(n%4)continue;field<uint8_t>(p,off::PersonStatus)=StPlain;}people.push_back(p);number.push_back(n);}
    CHECK(people.size()>=150);std::vector<TraitRow> want(people.size());for(size_t i=0;i<people.size();++i)want[i]=trait_row(people[i]);
    unsigned full=0;
    for(unsigned round=0;round<30000;++round) {
        const unsigned i=roll(static_cast<unsigned>(people.size())),slot=roll(TraitSlots);uint32_t t=roll(5)?356+roll(1000):roll(3)?1+roll(255):0;
        if(t && t<356 && (t==5 || t==9))t=0;                                                                 // the page does not offer who is switched off
        if(t && std::find(want[i].begin(),want[i].end(),t)!=want[i].end())t=0;                               // nor one he has
        const Op o=give(number[i],slot,t);if(!op_valid(o))continue;
        put(o);extra_ops(w,{o});want[i][slot]=t;
        CHECK_AT(trait_row(people[i])==want[i],round);CHECK_AT(lawful(w,people[i]),round);
    }
    for(size_t i=0;i<people.size();++i)full+=std::count(want[i].begin(),want[i].end(),0u)==0;
    CHECK(full>people.size()/4);
    // a save and its load, five times over; then the same game without the package and with it again
    EditSet read;unsigned skipped=9;CHECK(parse(serialize(set),read,&skipped) && !skipped && read.ops.size()==set.ops.size());
    for(unsigned round=0;round<5;++round) {
        package_on(k,w);learn_extra_traits(read.ops);unsigned lost=9;rebuild_extra_rows(w,read.ops,9,&lost);CHECK_AT(!lost,round);
        unsigned wrong=0;for(size_t i=0;i<people.size();++i)wrong+=trait_row(people[i])!=want[i] || !lawful(w,people[i]);CHECK_AT(!wrong,round*1000+wrong);
        trait_room=TraitRoom{};learn_extra_traits({});for(uint8_t *p:people)for(const uint32_t t:trait_row(p))CHECK(t<=MaxTrait);
    }
    // cells of rubbish: nobody has a trait that nobody made, and nothing outside the tables is read
    package_on(k,w);learn_extra_traits(read.ops);
    for(unsigned round=0;round<2000;++round) {
        ExtraCell *c=extra_cells(number[roll(static_cast<unsigned>(number.size()))]);for(unsigned i=0;i<TraitSlots;++i)c[i]={static_cast<uint16_t>(roll(0x8000)*2+roll(2)),static_cast<uint16_t>(roll(0x8000)*2+roll(2))};
    }
    CHECK(!extra_cells(8192) && !extra_cells(0xFFFFFFFFu) && extra_cells(8191));
    rebuild_extra_rows(w,read.ops,9);refresh_extra_rows(w);for(uint8_t *p:people)for(const uint32_t t:trait_row(p))CHECK(t<=LastTrait);
    package_off();
}
// Files somebody wrote by hand or that broke on the way: whatever is read may be used, the rest is counted.
static void test_extreme_files() {
    Dice roll{7};EditSet set;set.name=L"\uD30C\uC77C";set.base=2;
    for(unsigned i=0;i<60;++i) {set.put(after(356+i*7,i%256));set.put({OpKind::TraitDef,356+i*7,6,i*500});set.put(give(1+i,i%9,356+i*7));set.put({OpKind::FormMatch,1+i%10,match_b(1+(i*3)%10,i%3),i%3?i*16:i*6});}
    const std::string text=serialize(set);EditSet whole;unsigned skipped=9;CHECK(parse(text,whole,&skipped) && !skipped && whole.ops.size()==set.ops.size());
    static const char *const words[]={"-1","0","99999999999","4294967295","4294967296","-2147483648","","x","1e9","0x10"," ","\t","\r","\n","formmatch","traitdef","1355","1356","356","355","401","1000"};
    unsigned came=0,left=0;
    for(unsigned round=0;round<6000;++round) {
        std::string t=text;
        for(unsigned hits=1+roll(6);hits--;) {
            const size_t at=30+roll(static_cast<unsigned>(t.size()-31));
            switch(roll(5)) {
            case 0:t[at]=static_cast<char>(roll(256));break;
            case 1:t.erase(at,1+roll(40));break;
            case 2:t.insert(at,words[roll(static_cast<unsigned>(sizeof(words)/sizeof(*words)))]);break;
            case 3:t.resize(at);break;
            default:{const size_t a=t.find(' ',at),b=a==std::string::npos?a:t.find_first_of(" \n",a+1);if(b!=std::string::npos)t.replace(a+1,b-a-1,words[roll(11)]);}
            }
            if(t.size()<64)break;
        }
        EditSet r;unsigned lost=0;if(!parse(t,r,&lost))continue;
        bool good=true;for(const Op &o:r.ops)good=good && op_valid(o);CHECK_AT(good,round);came+=static_cast<unsigned>(r.ops.size());left+=lost;
        EditSet again;unsigned none=9;CHECK_AT(parse(serialize(r),again,&none) && !none && again.ops.size()==r.ops.size(),round);
    }
    CHECK(came>100000 && left>1000);
}
// Every value of every kind of 상성 against damages and troops at their ends, by the rule written out once more: more than one soldier stays one soldier, and the order of the edits is all the same.
static void test_extreme_match() {
    static FormRules r;reset_form_tables(r);Dice roll{99};
    const auto put=[&](uint32_t a,uint32_t d,uint32_t kind,uint32_t v) {const Op o{OpKind::FormMatch,a,match_b(d,kind),v};CHECK(op_valid(o));put_match(r,a,d,kind,v);};
    const int damages[]={-32768,-1,0,1,2,99,100,101,999,1000,5000,9998,9999,10000,32767,65535};const int men[]={0,1,2,999,1000,9998,9999,10000,65535};
    for(const uint32_t share:{0u,1u,50u,99u,100u,101u,399u,400u})for(const uint32_t more:{0u,1u,998u,999u})for(const uint32_t less:{0u,1u,998u,999u}) {
        put(1,2,MatchShare,share);put(1,2,MatchMore,more);put(1,2,MatchLess,less);
        for(const int d:damages)for(const int m:men) {
            const int64_t raw=static_cast<int64_t>(d)*share/100+more-less;const int most=std::min(m>0?m:9999,9999);
            const int want=d<=0 || (share==100 && !more && !less)?d:static_cast<int>(std::max<int64_t>(1,std::min<int64_t>(raw,most)));
            CHECK_AT(matched(r,1,2,d,m)==want,share*100000+more*100+less%100);CHECK(matched(r,2,1,d,m)==d);
        }
    }
    // the whole table at once, in two orders, and taken back to nothing
    std::vector<Op> ops;std::vector<uint32_t> forms;for(uint32_t n=1;n<=LastForm;++n)if(match_form(n))forms.push_back(n);
    for(const uint32_t a:forms)for(const uint32_t d:forms)for(uint32_t kind=0;kind<MatchKinds;++kind)ops.push_back({OpKind::FormMatch,a,match_b(d,kind),1+roll(match_most(kind))});
    for(uint32_t bad:{0u,19u,20u,LastForm+1u,127u,128u,255u,256u,0xFFFFFFFFu})CHECK(!match_form(bad) || bad==0xFFFFFFFFu || bad>LastForm || !op_valid({OpKind::FormMatch,bad,match_b(1,0),50}));
    reset_form_tables(r);for(const Op &o:ops)put_match(r,o.a,match_to(o.b),match_kind(o.b),o.c);const unsigned many=r.matches;std::vector<int> one;for(const uint32_t a:forms)for(const uint32_t d:forms)one.push_back(matched(r,a,d,700,6000));
    reset_form_tables(r);for(size_t i=ops.size();i--;)put_match(r,ops[i].a,match_to(ops[i].b),match_kind(ops[i].b),ops[i].c);std::vector<int> two;for(const uint32_t a:forms)for(const uint32_t d:forms)two.push_back(matched(r,a,d,700,6000));
    CHECK(many==r.matches && many>forms.size()*forms.size() && one==two);
    for(const int v:one)CHECK(v>=1 && v<=6000);
    for(const Op &o:ops)put_match(r,o.a,match_to(o.b),match_kind(o.b),match_kind(o.b)==MatchShare?100u:0u);CHECK(!r.matches && matched(r,forms[0],forms[1],700,6000)==700);
    EditSet t;t.name=L"M";t.base=2;for(const Op &o:ops)CHECK(t.put(o));EditSet b;unsigned lost=9;
    size_t ours=0;for(const Op &o:ops)ours+=own_form(o.a) || own_form(match_to(o.b));CHECK(parse(serialize(t),b,&lost) && !lost && b.ops.size()==ops.size()-ours);   // edui1228-20: of formations nobody made nothing stays
    for(uint32_t n=FirstOwnForm;n<=LastForm;++n)CHECK(t.put({OpKind::FormBase,n,0,1}));CHECK(parse(serialize(t),b,&lost) && !lost && b.ops.size()==ops.size()+LastForm-FirstOwnForm+1);
    for(const Op &o:{Op{OpKind::FormMatch,1,match_b(2,3),1},Op{OpKind::FormMatch,1,match_b(2,MatchShare),401},Op{OpKind::FormMatch,1,match_b(2,MatchMore),1000},Op{OpKind::FormMatch,1,match_b(2,MatchLess),0xFFFFFFFFu}})CHECK(!op_valid(o));
    reset_form_tables(r);
}
