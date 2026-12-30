// traits1227-9: the tactics 256..1255 in the editor's model, with a package that is a table in this file (the real one: tests/extra_tactics_fixture.cpp and the bench).
// The ends of the numbers, ten of ours on one officer, a base that is shut, a save and its load after the game moved the slots, no package, another game. Not an in-game check.
struct TacticPackage {
    std::vector<uint8_t> objects=std::vector<uint8_t>(1000*0x90,0);std::vector<ExtraCell> rows=std::vector<ExtraCell>(8192*16),armies=std::vector<ExtraCell>(501*4);std::vector<uint16_t> bases=std::vector<uint16_t>(LastTactic+1,0);World w{};unsigned made=0;
};
static TacticPackage *tactic_package;
static int tactic_make(uint32_t n,uint32_t base) {   // native_extra_tactics.inl make
    if(!our_tactic(n) || base>MaxTactic)return 0;
    uint8_t *t=&tactic_package->objects[(n-FirstExtraTactic)*0x90];memset(t+0x10,0,0x80);tactic_package->bases[n]=0;++tactic_package->made;if(!base)return 1;
    uint8_t *o=tactic_at(tactic_package->w,base);if(!o)return 0;
    memcpy(t+0x10,o+0x10,0x80);memset(t+off::TacticCodes,0,0x18);tactic_package->bases[n]=static_cast<uint16_t>(base);return 1;
}
static void tactics_on(TacticPackage &k,const World &w) {
    tactic_package=&k;k.w=w;std::fill(k.objects.begin(),k.objects.end(),static_cast<uint8_t>(0));std::fill(k.rows.begin(),k.rows.end(),ExtraCell{0,0});std::fill(k.armies.begin(),k.armies.end(),ExtraCell{0,0});std::fill(k.bases.begin(),k.bases.end(),static_cast<uint16_t>(0));
    TacticRoom r;r.last=LastTactic;r.objects=k.objects.data();r.object_size=0x90;r.rows=k.rows.data();r.people=8192;r.cells=16;r.army_rows=k.armies.data();r.armies=501;r.army_cells=4;r.bases=k.bases.data();r.make=&tactic_make;tactic_room=r;
}
static void tactics_off() {tactic_room=TacticRoom{};learn_extra_tactics({});tactic_package=nullptr;}
static void tactic_world(Fake &f) {   // as the original has them: 계통 1..6, 101..135 and 170..183 shut, the 22 empty
    build_people(f,200);const World w=f.world();
    for(unsigned id=1;id<=MaxTactic;++id) {
        uint8_t *t=tactic_at(w,id);if(!t)continue;
        memset(t+off::TacticName,0,off::TacticCodes-off::TacticName);if(spare_tactic(id)) {field<uint8_t>(t,off::TacticFlags)=0;continue;}
        field<uint16_t>(t,off::TacticName)=static_cast<uint16_t>(0xAC00+id);field<uint8_t>(t,off::TacticFamily)=static_cast<uint8_t>(1+id%6);
        const bool shut=(id>=101 && id<=135) || (id>=170 && id<=183);field<uint8_t>(t,off::TacticFlags)=static_cast<uint8_t>(shut?0:TacticUsable);
        for(unsigned c=0;c<9;++c)t[off::TacticFlags+0x1E+c]=0;
        apply_tactic_plain(w,{OpKind::TacticDef,id,0,1+id%20});apply_tactic_plain(w,{OpKind::TacticDef,id,4,id});
    }
    note_tactic_originals(w);
}
static bool tactic_ops(const World &w,const std::vector<Op> &ops) {   // as live_keyed and the start do it
    admit_extra_tactics(ops);bool all=true;
    for(const Op &o:ops) {const bool ok=op_valid(o) && (o.kind==OpKind::TacticDef?apply_tactic_plain(w,o):o.kind==OpKind::Text && o.b==TextTacticName?apply_tactic_name(w,o):o.kind==OpKind::PersonFieldSet?apply_person_field(w,o):true);all=all && ok;}
    refresh_extra_tactics(w);return all;
}
static Op learns(unsigned n,unsigned slot,uint32_t t) {return Op{OpKind::PersonFieldSet,n,FieldTactic+slot,t};}
static Op like(unsigned n,unsigned base) {return Op{OpKind::TacticDef,n,TacticFieldBase,base};}
static bool slots_original(const World &w) {bool ok=true;each_person(w,[&](unsigned,uint8_t *p) {for(const uint32_t v:stored_tactic_row(p))ok=ok && v<=MaxTactic;});return ok;}
static void test_tactic_numbers() {
    tactics_off();CHECK(last_tactic()==MaxTactic && !extra_tactic_object(256) && !our_tactic_made(256) && next_tactic(200)>last_tactic());
    // ---- the ends: 1, 200, 201, 255, 256, 1255, 1256
    for(const unsigned n:{1u,200u,256u,1255u})CHECK(op_valid(learns(13,9,n)) && tactic_number(n));
    for(const unsigned n:{201u,254u,255u,1256u,1355u,65535u})CHECK(!op_valid(learns(13,9,n)) && !tactic_number(n) && !op_valid(like(n,1)) && !op_valid({OpKind::TacticDef,n,0,1}));
    CHECK(op_valid(like(256,1)) && op_valid(like(1255,200-17)) && !op_valid(like(256,0)) && !op_valid(like(256,27)) && !op_valid(like(256,174)) && !op_valid(like(256,184)) && !op_valid(like(256,201)) && !op_valid(like(256,256)) && !op_valid(like(5,1)) && !op_valid(like(27,1)));
    CHECK(op_valid({OpKind::TacticDef,700,TacticFieldUsable,1}) && !op_valid({OpKind::TacticDef,700,TacticFieldUsable,0}) && op_valid({OpKind::TacticDef,5,TacticFieldUsable,0}) && !op_valid(Op{OpKind::TacticDef,700,TacticFields,1}));
    CHECK(op_valid({OpKind::BaseFieldSet,3,BaseFieldTactic,200}) && !op_valid({OpKind::BaseFieldSet,3,BaseFieldTactic,256}) && !op_valid({OpKind::BaseFieldSet,3,BaseFieldTactic,201}));   // 거점 전법: a byte of the base
    CHECK(op_valid({OpKind::TacticHeld,13,9|(1u<<8),256}) && op_valid({OpKind::TacticHeld,ArmyHeld+500,2|(200u<<8),1255}) && !op_valid({OpKind::TacticHeld,13,10|(1u<<8),256}) && !op_valid({OpKind::TacticHeld,ArmyHeld+1,3|(1u<<8),256}) && !op_valid({OpKind::TacticHeld,ArmyHeld+501,1u<<8,256}) && !op_valid({OpKind::TacticHeld,13,1u<<8,200}) && !op_valid({OpKind::TacticHeld,13,0,256}));
    unsigned n=0,seen=0;for(unsigned id=1;id<=last_tactic();id=next_tactic(id))++n;CHECK(n==200);
    Fake f;tactic_world(f);const World w=f.world();TacticPackage k;tactics_on(k,w);learn_extra_tactics({});
    n=0;for(unsigned id=1;id<=last_tactic();id=next_tactic(id)) {++n;seen+=id>200 && id<256;}CHECK(n==1200 && !seen && k.made==0 && tactic_places_left(w)==1022 && free_plain_tactics(w)==22);
    CHECK(free_tactic(w)==27 && free_tactic(w,true)==174 && free_plain_tactic(w)==174);
    // ---- the order of the places: the 22 first; when those with a cut-in are gone ours come before 27..30 for a copy with one
    std::vector<unsigned> got;for(unsigned i=0;i<22;++i) {const unsigned id=free_plain_tactic(w);CHECK(spare_tactic(id));got.push_back(id);CHECK(tactic_ops(w,{{OpKind::TacticDef,id,TacticFieldFamily,1},{OpKind::TacticDef,id,0,1}}));if(i==17)CHECK(free_tactic(w,true)==256 && free_tactic(w)==27);}
    CHECK(std::set<unsigned>(got.begin(),got.end()).size()==22 && !free_plain_tactic(w) && free_tactic(w)==256 && free_tactic(w,true)==256);
    // ---- all of the thousand, each after another one; the thousand-and-first has no place; one deleted is the next free one
    std::vector<Op> all;for(unsigned id=FirstExtraTactic;id<=LastTactic;++id) {unsigned b=1+(id*7)%200;while(spare_tactic(b))b=b%200+1;all.push_back(like(id,b));all.push_back({OpKind::TacticDef,id,4,id%256});}
    CHECK(tactic_ops(w,all) && !free_tactic(w) && !free_tactic(w,true) && !tactic_places_left(w) && k.made==1000);
    unsigned wrong=0;for(unsigned i=0;i<all.size();i+=2) {const unsigned id=all[i].a,b=all[i].c;uint8_t *t=tactic_at(w,id);wrong+=k.bases[id]!=b || tactic_name(w,id)!=tactic_name(w,b) || !(field<uint8_t>(t,off::TacticFlags)&TacticUsable) || read_tactic_field(t,4)!=id%256 || read_tactic_field(t,0)!=read_tactic_field(tactic_at(w,b),0);}CHECK(!wrong);
    CHECK(shaped_tactic(256)==own_shape(stored_tactic(256)) && read_tactic(w,1255,TacticFieldBase)==tactic_base(1255) && !read_tactic(w,5,TacticFieldBase));
    std::vector<Op> without;for(const Op &o:all)if(o.a!=777)without.push_back(o);learn_extra_tactics(without);CHECK(free_tactic(w)==777 && !extra_tactic_in_use(777) && !k.bases[777] && tactic_places_left(w)==1 && k.made==1001);
    const unsigned before=k.made;learn_extra_tactics(without);CHECK(k.made==before);   // nothing to do is nothing done
    tactics_off();
}
static void test_tactic_slots() {
    Fake f;tactic_world(f);const World w=f.world();TacticPackage k;tactics_on(k,w);learn_extra_tactics({});uint8_t *a=P(f,13),*b=P(f,14),*c=P(f,21);
    for(uint8_t *p:{a,b,c})memset(p+PersonTactics,0,TacticSlots);
    // ---- the same tactic, another strength for one officer
    std::vector<Op> list={learns(13,0,40),like(256,40),{OpKind::TacticDef,256,4,99},learns(14,0,256)};CHECK(tactic_ops(w,list));
    CHECK(tactic_row(a)[0]==40 && tactic_row(b)[0]==256 && b[PersonTactics]==40 && read_tactic_field(tactic_at(w,40),4)==40 && read_tactic_field(tactic_at(w,256),4)==99);
    // ---- the original's own shut ones as a base, and 136: the slot holds it (GivenSpecials opens it), our record is on
    for(const unsigned base:{101u,135u,170u,183u,136u}) {const unsigned id=300+base;CHECK(tactic_ops(w,{like(id,base),learns(21,0,id)}) && c[PersonTactics]==base && tactic_row(c)[0]==id && (field<uint8_t>(tactic_at(w,id),off::TacticFlags)&TacticUsable));}
    // ---- ten of ours on one officer, three of them after the same one, 1255 among them
    std::vector<Op> ten;const unsigned ids[10]={400,401,402,403,404,405,406,407,408,1255},bases[10]={50,50,50,1,2,3,150,101,200-17,99};
    for(unsigned i=0;i<10;++i) {ten.push_back(like(ids[i],bases[i]));ten.push_back(learns(21,i,ids[i]));}CHECK(tactic_ops(w,ten));
    for(unsigned i=0;i<10;++i)CHECK(tactic_row(c)[i]==ids[i] && c[PersonTactics+i]==bases[i]);
    CHECK(slots_original(w));list.insert(list.end(),ten.begin(),ten.end());
    // ---- the player shuts a base: the first open one of its 계통 stands in the slot, nobody's name changes; on again: back
    const unsigned other=[&] {for(unsigned id=1;id<=MaxTactic;++id)if(id!=50 && !spare_tactic(id) && field<uint8_t>(tactic_at(w,id),off::TacticFamily)==field<uint8_t>(tactic_at(w,50),off::TacticFamily) && (field<uint8_t>(tactic_at(w,id),off::TacticFlags)&TacticUsable))return id;return 0u;}();
    CHECK(tactic_ops(w,{{OpKind::TacticDef,50,TacticFieldUsable,0}}) && c[PersonTactics]==other && c[PersonTactics+1]==other && c[PersonTactics+2]==other && tactic_row(c)[0]==400 && tactic_row(c)[2]==402 && tactic_base(400)==50 && stored_tactic(400)==other && k.bases[400]==other);
    CHECK(read_tactic_field(tactic_at(w,400),4)==50 && tactic_name(w,400)==tactic_name(w,50));   // its own values stay when the record moves to another base
    CHECK(tactic_ops(w,{{OpKind::TacticDef,50,TacticFieldUsable,1}}) && c[PersonTactics]==50 && tactic_row(c)[1]==401 && k.bases[400]==50);
    {std::vector<Op> shut;for(unsigned id=1;id<=MaxTactic;++id)if(!spare_tactic(id))shut.push_back({OpKind::TacticDef,id,TacticFieldUsable,0});CHECK(tactic_ops(w,shut) && c[PersonTactics]==1 && c[PersonTactics+9]==1 && tactic_row(c)[9]==1255);   // every one of them shut: number 1
     for(Op &o:shut)o.c=1;CHECK(tactic_ops(w,shut) && c[PersonTactics+9]==99);}
    // ---- a number nobody made, one deleted that he has: the original it was made after
    CHECK(!tactic_ops(w,{learns(13,3,900)}) && !tactic_row(a)[3]);
    {std::vector<Op> left;for(const Op &o:list)if(!names_number(o,NumberTactic,404))left.push_back(o);learn_extra_tactics(left);refresh_extra_tactics(w);CHECK(tactic_row(c)[4]==2 && tactic_row(c)[5]==405);learn_extra_tactics(list);CHECK(tactic_ops(w,{learns(21,4,404)}) && tactic_row(c)[4]==404);}
    // ---- a troop: made by the game from his slots with the cells (2D4C80); a line of the save says it too
    uint8_t *troop=f.make(off::ArmyTable,7,0x200);troop[ArmyTactics]=50;troop[ArmyTactics+1]=50;troop[ArmyTactics+2]=99;k.armies[7*4]={50,400};k.armies[7*4+1]={50,0};k.armies[7*4+2]={99,1255};
    // ---- a save: who had which one where
    const TacticRow want=tactic_row(c),want_b=tactic_row(b);std::vector<Op> held=tactics_held(w);CHECK(held.size()==1+10+2);for(const Op &o:held)CHECK(op_valid(o));
    EditSet mark;mark.name=L"전법";mark.base=2;for(const Op &o:list)CHECK(mark.put(o));mark.ops.insert(mark.ops.end(),held.begin(),held.end());
    EditSet read;unsigned skipped=9;CHECK(parse(serialize(mark),read,&skipped) && !skipped && read.ops.size()==mark.ops.size());
    std::vector<Op> back=take_held(read.ops);CHECK(back.size()==held.size() && std::none_of(read.ops.begin(),read.ops.end(),[](const Op &o){return o.kind==OpKind::TacticHeld;}));
    unsigned lost=9;tactics_on(k,w);learn_extra_tactics({});CHECK(tactic_row(c)[0]==50);learn_extra_tactics(read.ops);CHECK(give_back_tactics(w,back,&lost)==13 && !lost && !refresh_extra_tactics(w) && tactic_row(c)==want && tactic_row(b)==want_b && k.armies[7*4].extra==400 && !k.armies[7*4+1].extra && k.armies[7*4+2].extra==1255);
    // ---- in the game he learned one from a book: all ten are written anew, his moved on by one. The save after that says where they stand now
    {uint8_t raw[10];memcpy(raw,c+PersonTactics,10);ExtraCell *r=tactic_cells(21);std::vector<ExtraCell> old(r,r+10);c[PersonTactics]=60;r[0]={0,0};for(unsigned i=1;i<10;++i) {c[PersonTactics+i]=raw[i-1];r[i]=old[i-1];}
     TacticRow moved=tactic_row(c);CHECK(moved[0]==60 && moved[1]==400 && moved[9]==408);held=tactics_held(w);learn_extra_tactics({});tactics_on(k,w);learn_extra_tactics(read.ops);CHECK(tactics_held(w).empty() && give_back_tactics(w,held,&lost)==12 && !lost && tactic_row(c)==moved);
     // the game has put another one into a slot since the save was written (nobody does): what stands there stays
     c[PersonTactics+3]=77;tactics_on(k,w);learn_extra_tactics(read.ops);CHECK(give_back_tactics(w,held,&lost)==11 && lost==1 && tactic_row(c)[3]==77 && tactic_row(c)[4]==403);
     memcpy(c+PersonTactics,raw,10);}
    // ---- no lines (a save of a game without the package): what the edits gave and is still there
    tactics_on(k,w);learn_extra_tactics(read.ops);CHECK(give_back_tactics(w,tactics_said(w,read.ops),&lost)==11 && tactic_row(c)==want && tactic_row(b)==want_b);
    // ---- the package gone: the original's in every slot, its data untouched, and giving one there gives what it was made after
    tactic_room=TacticRoom{};learn_extra_tactics(read.ops);CHECK(last_tactic()==MaxTactic && !tactic_at(w,256) && tactic_row(b)[0]==40 && tactic_row(c)[9]==99 && tactics_held(w).empty() && !give_back_tactics(w,held) && slots_original(w));
    CHECK(tactic_ops(w,{learns(12,0,1255)}) && P(f,12)[PersonTactics]==99 && !tactic_ops(w,{{OpKind::TacticDef,256,4,5}}) && tactics_said(w,{like(1255,99),learns(12,0,1255)}).size()==1);
    // ---- another game after this one: nothing of ours is left
    tactics_on(k,w);learn_extra_tactics({});CHECK(!our_tactic_made(256) && !extra_tactic_in_use(256) && tactic_row(c)[0]==50 && tactics_held(w).empty() && !refresh_extra_tactics(w) && free_extra_tactic()==256);
    tactics_off();
}
static void test_tactic_moves() {   // a preset, a shared file, a save that goes on with the scenario changed since
    Fake f;tactic_world(f);const World w=f.world();TacticPackage k;tactics_on(k,w);learn_extra_tactics({});for(unsigned id=1;id<=3;++id)f.make(off::TreasureTable,id,0x80);
    for(const unsigned n:{12u,13u,14u,21u})memset(P(f,n)+PersonTactics,0,TacticSlots);
    std::vector<Op> here={like(256,40),{OpKind::TacticDef,256,4,99},learns(14,0,256),{OpKind::TacticDef,27,0,5},{OpKind::TacticDef,27,TacticFieldFamily,2}};CHECK(tactic_ops(w,here));
    std::vector<Op> come={like(256,79),{OpKind::Text,256,TextTacticName,intern_text(L"남의것")},{OpKind::TacticDef,256,4,3},learns(21,0,256),{OpKind::Text,27,TextTacticName,intern_text(L"빈칸것")},{OpKind::TacticDef,27,TacticFieldFamily,3},learns(21,1,27)};
    unsigned lost=9;const Numbers n=merge_numbers(w,here,come,[](uint32_t){return true;},lost);renumber(come,n);
    CHECK(!lost && our_tactic(come[0].a) && come[0].a!=256 && come[0].c==79 && come[1].a==come[0].a && come[2].a==come[0].a && come[3].c==come[0].a && come[4].a!=27 && spare_tactic(come[4].a) && come[6].c==come[4].a);
    CHECK(tactic_ops(w,come) && tactic_row(P(f,21))[0]==come[0].a && P(f,21)[PersonTactics]==79 && tactic_row(P(f,14))[0]==256 && tactic_name(w,come[0].a)==L"남의것");
    {std::vector<Op> file={learns(21,0,come[0].a)};embed_own(w,file,[](unsigned){return std::wstring();},[](unsigned,uint32_t){return 0u;});for(const Op &o:file)CHECK(op_valid(o));}
    // without the package the number stays, and he has the original's
    {tactic_room=TacticRoom{};std::vector<Op> plain=come;const Numbers m=merge_numbers(w,here,plain,[](uint32_t){return true;},lost);renumber(plain,m);CHECK(our_tactic(plain[0].a));learn_extra_tactics(plain);CHECK(apply_person_field(w,plain[3]) && P(f,21)[PersonTactics]==79);}
    // ---- the save and the file: 257 is another one's in each; the save's stays, the file's new one gets a place; one the file has no more stays with who has it
    tactics_on(k,w);learn_extra_tactics({});for(const unsigned who:{12u,13u,14u,21u})memset(P(f,who)+PersonTactics,0,TacticSlots);
    EditSet mark;mark.name=L"C";mark.base=2;mark.file=L"C.s14scn";for(const Op &o:{like(256,40),Op{OpKind::TacticDef,256,4,45},learns(14,0,256),Op{OpKind::NumberTag,NumberTactic,256,701},like(257,33),learns(13,0,257),Op{OpKind::NumberTag,NumberTactic,257,702}})CHECK(mark.put(o));
    CHECK(tactic_ops(w,mark.ops));
    EditSet now;now.name=L"C";now.base=2;now.file=mark.file;for(const Op &o:{like(256,40),Op{OpKind::TacticDef,256,4,60},learns(14,0,256),Op{OpKind::NumberTag,NumberTactic,256,701},like(257,44),Op{OpKind::TacticDef,257,4,9},learns(21,0,257),Op{OpKind::NumberTag,NumberTactic,257,703}})CHECK(now.put(o));
    EditSet live=mark;follow_scenario(w,live,now);learn_extra_tactics(live.ops);refresh_extra_tactics(w);
    for(const Op &o:live.ops)CHECK(op_valid(o));
    tactic_ops(w,live.ops);CHECK(tactic_row(P(f,14))[0]==256 && read_tactic_field(tactic_at(w,256),4)==60 && tactic_row(P(f,13))[0]==257 && tactic_base(257)==33);
    unsigned there=0;for(const Op &o:live.ops)if(o.kind==OpKind::TacticDef && o.b==TacticFieldBase && o.c==44)there=o.a;CHECK(our_tactic(there) && there!=256 && there!=257 && read_tactic_field(tactic_at(w,there),4)==9);
    tactics_off();
}
static void test_tactic_guests() {   // officers of another scenario bring theirs, whatever the names are
    Fake f;World w;guest_world(f,w);TacticPackage k;tactics_on(k,w);note_tactic_originals(w);learn_extra_tactics({});for(unsigned id=1;id<=3;++id)f.make(off::TreasureTable,id,0x80);
    const std::wstring strike=tactic_name(w,40);std::vector<Op> there;
    for(const Op &o:{like(300,40),text_op(300,TextTacticName,strike.c_str()),Op{OpKind::TacticDef,300,4,77},Op{OpKind::NumberTag,NumberTactic,300,501},like(301,33),text_op(301,TextTacticName,L"남의둘"),Op{OpKind::TacticDef,301,4,78},like(302,140),Op{OpKind::TacticDef,302,4,79},
        text_op(184,TextTacticName,L"남의셋"),Op{OpKind::TacticDef,184,TacticFieldFamily,1},Op{OpKind::TacticDef,184,TacticFieldLook,140},Op{OpKind::TacticDef,184,4,80}})there.push_back(o);
    const Guest a=guest_man(600,L"가",L"나",{{FieldTactic,300},{FieldTactic+1,301},{FieldTactic+2,40},{FieldTactic+3,184},{FieldTactic+4,302},{FieldTactic+9,300}});
    for(const bool full:{false,true}) {   // with the 22 empty numbers free, and with ours alone
        std::vector<Op> mine;if(full)for(unsigned id=1;id<=MaxTactic;++id)if(spare_tactic(id)) {mine.push_back({OpKind::TacticDef,id,TacticFieldFamily,1});mine.push_back(text_op(id,TextTacticName,(L"칸"+std::to_wstring(id)).c_str()));}
        CHECK(tactic_ops(w,mine));const GuestPlan p=guest_plan({&a},there,2,guest_host(w));CHECK(p.came.size()==1 && p.tactics==4 && p.no_tactic.empty() && !p.lost);for(const Op &o:p.ops)CHECK(op_valid(o));
        EditSet e;for(const Op &o:mine)e.put(o);std::vector<Op> all=mine;all.insert(all.end(),p.ops.begin(),p.ops.end());admit_extra_tactics(all);CHECK(guest_put(w,e,p.ops));learn_extra_tactics(e.ops);refresh_extra_tactics(w);
        const TacticRow r=tactic_row(person_num(w,p.came[0].second));
        CHECK(made_tactic(r[0]) && r[0]!=40 && !r[5] && !r[9] && r[2]==40 && made_tactic(r[1]) && made_tactic(r[3]) && made_tactic(r[4]) && std::set<uint32_t>(r.begin(),r.begin()+5).size()==5);
        CHECK(read_tactic(w,r[0],4)==77 && tactic_name(w,r[0])==strike && read_tactic(w,r[1],4)==78 && read_tactic(w,40,4)!=77 && read_tactic(w,r[3],4)==80 && read_tactic(w,r[4],4)==79 && tactic_name(w,r[4])==tactic_name(w,140));
        if(full)CHECK(our_tactic(r[0]) && tactic_base(r[0])==40 && tactic_base(r[1])==33 && tactic_base(r[3])==140 && tactic_base(r[4])==140 && person_num(w,p.came[0].second)[PersonTactics]==40);
        const GuestPlan again=guest_plan({&a},there,2,guest_host(w));CHECK(!again.tactics && again.came.size()==1);   // once more: what came is known by its name
        for(const Op &o:p.ops)if(o.kind==OpKind::PersonFieldSet && o.b>=FieldTactic && o.b<FieldTactic+TacticSlots)apply_person_field(w,{o.kind,o.a,o.b,0});
        for(const Op &o:e.ops)if(o.kind==OpKind::TacticDef && spare_tactic(o.a))memset(tactic_at(w,o.a)+off::TacticName,0,off::TacticCodes-off::TacticName);learn_extra_tactics({});
    }
    // two of theirs with one name that do not hit alike, two nobody named, and one after a tactic they renamed: each stays itself, now, the next time and when he comes alone
    std::vector<Op> twins;for(const Op &o:{like(400,40),text_op(400,TextTacticName,L"쌍둥이"),Op{OpKind::TacticDef,400,4,81},Op{OpKind::NumberTag,NumberTactic,400,601},like(401,40),text_op(401,TextTacticName,L"쌍둥이"),Op{OpKind::TacticDef,401,4,82},Op{OpKind::NumberTag,NumberTactic,401,602},
        like(402,41),Op{OpKind::TacticDef,402,4,83},Op{OpKind::NumberTag,NumberTactic,402,603},like(403,41),Op{OpKind::TacticDef,403,4,84},Op{OpKind::NumberTag,NumberTactic,403,604},text_op(42,TextTacticName,L"바꾼이름"),like(404,42),Op{OpKind::TacticDef,404,4,85},Op{OpKind::NumberTag,NumberTactic,404,605}})twins.push_back(o);
    const Guest both=guest_man(601,L"다",L"라",{{FieldTactic,400},{FieldTactic+1,401},{FieldTactic+2,402},{FieldTactic+3,403},{FieldTactic+4,404}}),second=guest_man(602,L"마",L"바",{{FieldTactic,401}}),first=guest_man(603,L"사",L"아",{{FieldTactic,400}});
    for(const bool tagged:{true,false})for(const bool alone:{false,true}) {
        std::vector<Op> from;for(const Op &o:twins)if(tagged || o.kind!=OpKind::NumberTag)from.push_back(o);
        EditSet e;const auto host=[&]{GuestHost h=guest_host(w);h.tactic_tags=tags_of(e.ops,NumberTactic);return h;};
        const auto come=[&](const Guest &g) {const GuestPlan p=guest_plan({&g},from,2,host());std::vector<Op> all=e.ops;all.insert(all.end(),p.ops.begin(),p.ops.end());admit_extra_tactics(all);CHECK(!p.lost && guest_put(w,e,p.ops));learn_extra_tactics(e.ops);refresh_extra_tactics(w);return p;};
        const auto force=[&](const GuestPlan &p,unsigned i) {return read_tactic(w,tactic_row(person_num(w,p.came[0].second))[i],4);};
        if(alone) {const GuestPlan p=come(second);CHECK(p.tactics==1 && force(p,0)==82);const GuestPlan q=come(first);if(tagged)CHECK(q.tactics==1 && force(q,0)==81);const GuestPlan r=come(second);CHECK(!r.tactics && force(r,0)==82);}
        else {
            const GuestPlan p=come(both);CHECK(p.tactics==5);for(unsigned i=0;i<5;++i)CHECK(force(p,i)==81+i);
            const TacticRow r=tactic_row(person_num(w,p.came[0].second));CHECK(tactic_name(w,r[0])==L"쌍둥이" && tactic_name(w,r[1])==L"쌍둥이" && tactic_name(w,r[2])==tactic_name(w,41) && tactic_name(w,r[4])==L"바꾼이름");
            const GuestPlan q=come(both);CHECK(!q.tactics);for(unsigned i=0;i<5;++i)CHECK(force(q,i)==81+i);
            if(tagged) {const GuestPlan t=come(second);CHECK(!t.tactics && force(t,0)==82);}
        }
        for(const Op &o:e.ops)if(o.kind==OpKind::PersonFieldSet && tactic_field(o.b))apply_person_field(w,{o.kind,o.a,o.b,0});
        for(const Op &o:e.ops)if(o.kind==OpKind::TacticDef && spare_tactic(o.a))memset(tactic_at(w,o.a)+off::TacticName,0,off::TacticCodes-off::TacticName);learn_extra_tactics({});
    }
    // nothing free: said by its name
    std::vector<Op> all;for(unsigned id=1;id<=last_tactic();id=next_tactic(id))if(made_tactic(id)) {if(our_tactic(id))all.push_back(like(id,1));else all.push_back({OpKind::TacticDef,id,TacticFieldFamily,1});all.push_back(text_op(id,TextTacticName,(L"칸"+std::to_wstring(id%1000)).c_str()));}
    CHECK(tactic_ops(w,all));{const GuestPlan p=guest_plan({&a},there,2,guest_host(w));CHECK(p.came.size()==1 && !p.tactics && p.no_tactic.size()==4);}
    tactics_off();
}
