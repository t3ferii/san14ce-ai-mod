// traits1227-9: the whole way of a tactic of ours (256..1255) through the DLL's own steps, with a package that is a table here: made on the page, given, taken back, deleted;
// a new game, a save, its load, the package switched off; a thousand of them on the screen. 「people 32」 of the harness, after the traits. Not an in-game check.
static std::vector<uint8_t> tactic_objects;static std::vector<sedit::ExtraCell> tactic_people,tactic_troops;static std::vector<uint16_t> tactic_bases;
static int tactic_made(uint32_t n,uint32_t base) {
    if(!sedit::our_tactic(n) || base>sedit::MaxTactic)return 0;
    uint8_t *t=&tactic_objects[(n-sedit::FirstExtraTactic)*size_t{0x90}];memset(t+0x10,0,0x80);tactic_bases[n]=0;if(!base)return 1;
    uint8_t *o=sedit::tactic_at(game_world(),base);if(!o)return 0;
    memcpy(t+0x10,o+0x10,0x80);memset(t+sedit::off::TacticCodes,0,0x18);tactic_bases[n]=static_cast<uint16_t>(base);return 1;
}
static void tactic_clear() {std::fill(tactic_objects.begin(),tactic_objects.end(),static_cast<uint8_t>(0));std::fill(tactic_people.begin(),tactic_people.end(),sedit::ExtraCell{0,0});std::fill(tactic_troops.begin(),tactic_troops.end(),sedit::ExtraCell{0,0});std::fill(tactic_bases.begin(),tactic_bases.end(),static_cast<uint16_t>(0));}
static void both_clear() {if(sedit::trait_room.last>sedit::MaxTrait)extra_clear();if(sedit::tactic_room.last)tactic_clear();}
static void tactic_package(bool on) {   // over the traits' package as it stands
    tactic_objects.assign(1000*size_t{0x90},0);tactic_people.assign(8192*16,sedit::ExtraCell{0,0});tactic_troops.assign(501*4,sedit::ExtraCell{0,0});tactic_bases.assign(sedit::LastTactic+1,0);sedit::TacticRoom r;
    if(on) {r.last=sedit::LastTactic;r.objects=tactic_objects.data();r.object_size=0x90;r.rows=tactic_people.data();r.people=8192;r.cells=16;r.army_rows=tactic_troops.data();r.armies=501;r.army_cells=4;r.bases=tactic_bases.data();r.make=&tactic_made;}
    extra_link::harness_tactics=r;extra_link::harness_clear=&both_clear;
}
static void check_tactic_round(const std::wstring &dir) {
    using namespace sedit;const World w=game_world();const EditSet kept=edit::current;auto undo=std::move(edit::undo);edit::undo.clear();const LoadFn was_load=next_load,was_save=next_save;
    const bool was_new=new_ui;new_ui=true;tactic_package(true);fixdefs::restore();edit::reset_current(3);const unsigned misses_before=misses;
    if(last_tactic()!=LastTactic || !tactic_room.rows) {miss("the package of the tactics is there",last_tactic());return;}
    std::vector<uint8_t> flags;for(unsigned id=1;id<=MaxTactic;++id)if(uint8_t *t=tactic_at(w,id)) {uint8_t &f=field<uint8_t>(t,off::TacticFlags);flags.push_back(f);if(!spare_tactic(id))f=id==131?uint8_t(1):uint8_t(3);}
    note_tactic_originals(w);
    unsigned who[3]={};{unsigned n=0;each_person(w,[&](unsigned id,uint8_t *) {if(n<3 && id<4000 && person_field_allowed(w,id,FieldTactic) && !keeps_locked_tactics(id))who[n++]=id;});if(n<3) {miss("three officers for the tactics");return;}}
    const auto people=[&](const std::vector<uint8_t> *from) {std::vector<uint8_t> v;size_t at=0;each_person(w,[&](unsigned,uint8_t *p) {for(unsigned k=0;k<TacticSlots;++k) {uint8_t &b=p[PersonTactics+k];if(from)b=(*from)[at++];else v.push_back(b);}});return v;};
    const std::vector<uint8_t> first=people(nullptr);for(const unsigned n:who)memset(person_num(w,n)+PersonTactics,0,TacticSlots);
    const std::vector<uint8_t> plain=people(nullptr);const auto row=[&](unsigned k) {return tactic_row(person_num(w,who[k]));};const auto raw=[&](unsigned k) {return person_num(w,who[k])+PersonTactics;};
    const auto stored_ok=[&] {unsigned bad=0;each_person(w,[&](unsigned,uint8_t *p) {for(const uint32_t v:stored_tactic_row(p))bad+=v>MaxTactic;});return !bad;};
    const auto body=[&](unsigned id) {uint8_t *t=tactic_at(w,id);return t?std::vector<uint8_t>(t+off::TacticName,t+off::TacticCodes):std::vector<uint8_t>();};
    ULONGLONG now=GetTickCount64();set_tab(TabTactic);m.full_page=false;m.tactic_kind=0;
    // ---- the page: the 22 empty numbers first, 「거점에서도 쓰기」 asks for one of them, then ours; a copy says the same as the first
    std::vector<unsigned> empty;for(unsigned k=0;k<22;++k)if(const unsigned id=tactic_from(1+k%20,true))empty.push_back(id);
    if(empty.size()!=22 || std::any_of(empty.begin(),empty.end(),[](unsigned id) {return !spare_tactic(id);}) || free_plain_tactics(w))miss("the 22 empty numbers are first",static_cast<long long>(empty.size()));
    m.tactic_base_too=true;if(tactic_from(20,true))miss("no number a base can keep is left");m.tactic_base_too=false;session::message.clear();
    const unsigned id=tactic_from(20,true);if(!our_tactic(id) || tactic_base(id)!=20 || tactic_bases[id]!=20)miss("a copy of 20 is one of ours",id);
    for(unsigned f=0;f<TacticFieldBase;++f)if(f!=TacticFieldUsable && f!=TacticFieldLook && f!=TacticFieldCut && f!=TacticFieldLetter && f!=TacticFieldFamily && f!=TacticFieldMask && f!=TacticFieldAbility && read_tactic(w,id,f)!=read_tactic(w,20,f))miss("a copy has the field of 20",f);
    if(tactic_art::id_of(tactic_at(w,id))!=id || tactic_art::id_of(tactic_at(w,20))!=20)miss("the picture code knows its record",tactic_art::id_of(tactic_at(w,id)));
    if(!tactic_art::letter_of(id,true))miss("its name is written",tactic_name(w,id).size());if(tactic_art::cut_of(id).number!=(drawn_tactic(20)?20:0))miss("the picture is that of 20",tactic_art::cut_of(id).number);
    {unsigned with=0,without=0;for(unsigned n=1;n<=MaxTactic;++n)if(!spare_tactic(n) && tactic_at(w,n) && !empty_tactic(tactic_at(w,n))) {if(drawn_tactic(n) && !with)with=n;if(!drawn_tactic(n) && !without)without=n;}
     for(const unsigned from:{with,without}) {if(!from) {miss("a tactic with a picture and one without");continue;}const unsigned copy=tactic_from(from,true),again=copy?tactic_from(copy,true):0;for(const unsigned n:{copy,again}) {const tactic_art::Pick p=tactic_art::cut_of(n);if(!our_tactic(n) || p.number!=(from==with?static_cast<int>(with):0) || (p && p.kind!=tactic_art::KindCut))miss("a copy and its copy have the picture of the first",n*1000ll+p.number);}undo_last();undo_last();}}
    if(!live_people_fields({{OpKind::PersonFieldSet,who[0],FieldTactic,20},{OpKind::PersonFieldSet,who[1],FieldTactic,id}}))miss("both tactics are given");
    if(row(0)[0]!=20 || row(1)[0]!=id || raw(1)[0]!=20)miss("two officers, the same tactic, two strengths",row(1)[0]*1000ll+raw(1)[0]);
    {const uint32_t v=read_tactic(w,20,4);if(!live_keyed({{OpKind::TacticDef,id,4,v?v-1:9}},tactic_pieces(w,id)) || read_tactic(w,20,4)!=v || read_tactic(w,id,4)!=(v?v-1:9))miss("only his is another",read_tactic(w,id,4));}
    m.tactic=id;++rev;settle(now+=10000);shot(dir,L"142_our_tactic");m.full_page=true;++rev;settle(now+=10000);shot(dir,L"143_our_tactic_full");m.full_page=false;
    click(HPick,0x200+TacticFieldBase,now+=10000);if(m.tactic_pick_field!=static_cast<int>(TacticFieldBase))miss("「바탕 전법」 opens its list",m.tactic_pick_field);++rev;settle(now+=10000);shot(dir,L"144_our_tactic_base");
    {const std::vector<int> &v=row_values[LTacticKindPick];if(v.empty() || std::any_of(v.begin(),v.end(),[&](int n) {return n<1 || n>static_cast<int>(MaxTactic) || spare_tactic(static_cast<unsigned>(n));}))miss("only the original's are there to choose",static_cast<long long>(v.size()));
     const auto steps=edit::undo.size();const auto before=body(id);size_t at=0;while(at<v.size() && v[at]!=33)++at;if(at==v.size())miss("33 is in that list");
     else {reveal[LTacticKindPick]=33;++rev;settle(now+=10000);click(HRow,(static_cast<unsigned>(LTacticKindPick)<<16)|static_cast<unsigned>(at),now+=10000);if(tactic_base(id)!=33 || raw(1)[0]!=33 || row(1)[0]!=id || body(id)!=before)miss("another base: the slot follows, its own values stay",raw(1)[0]);
        while(edit::undo.size()>steps)undo_last();if(tactic_base(id)!=20 || raw(1)[0]!=20 || body(id)!=before)miss("and taken back",raw(1)[0]);}
     m.tactic_pick_field=-1;}
    m.tactic=0;++rev;settle(now+=10000);shot(dir,L"145_our_tactics_list");
    // ---- the filter: all, the original's, those made here (the 22 too)
    {size_t n[3]={};for(unsigned k=0;k<3;++k) {click(HAct,ActTacticsAll+k,now+=10000);++rev;settle(now+=10000);n[k]=row_values[LTactics].size();}if(!n[1] || n[2]!=23 || n[0]!=n[1]+n[2])miss("원작 전법 and 새 전법 are all of them",static_cast<long long>(n[0]*1000000+n[1]*1000+n[2]));click(HAct,ActTacticsAll,now+=10000);}
    // ---- given on the officer's page, both on one officer, taken back
    if(!live_people_fields({{OpKind::PersonFieldSet,who[1],FieldTactic+1,20}}) || row(1)[0]!=id || row(1)[1]!=20 || raw(1)[1]!=20)miss("both on one officer",row(1)[0]*10000ll+row(1)[1]);
    undo_last();if(row(1)[0]!=id || row(1)[1])miss("the second is taken back",row(1)[1]);
    const unsigned other=tactic_from(id,true);if(!our_tactic(other) || other==id || tactic_base(other)!=20)miss("a copy of ours is ours too",other);
    live_people_fields({{OpKind::PersonFieldSet,who[2],FieldTactic+9,other}});m.tactic=other;const auto was=body(other);
    if(!tactic_from(33,false) || tactic_base(other)!=33 || raw(2)[9]!=33 || row(2)[9]!=other)miss("베껴 오기 changes what it was made after",raw(2)[9]);
    undo_last();if(tactic_base(other)!=20 || raw(2)[9]!=20 || row(2)[9]!=other || body(other)!=was)miss("베껴 오기 taken back",raw(2)[9]);
    drop_thing(AbTactic,other);if(!our_tactic_made(other))miss("one that an officer has is not deleted");
    live_people_fields({{OpKind::PersonFieldSet,who[2],FieldTactic+9,0}});drop_thing(AbTactic,other);if(our_tactic_made(other) || extra_tactic_in_use(other) || tactic_bases[other])miss("the tactic is deleted",tactic_bases[other]);
    undo_last();if(!our_tactic_made(other) || tactic_base(other)!=20 || body(other)!=was)miss("지우기 taken back",tactic_base(other));
    // ---- a base: only a number of the original goes there
    if(op_valid({OpKind::BaseFieldSet,3,BaseFieldTactic,id}))miss("a base cannot keep it");
    // ---- a base that is shut (the player shuts it): his slot holds an open one of the 계통, so the game does not take his ten away; opened again: the first one
    {const size_t steps=edit::undo.size();live_keyed({{OpKind::TacticDef,20,TacticFieldUsable,0}},tactic_pieces(w,20));if(raw(1)[0]==20 || !raw(1)[0] || row(1)[0]!=id)miss("a shut base stands in no slot",raw(1)[0]);
     const auto mine=row(1);original_clean(w,9);if(row(1)!=mine)miss("226DB0 leaves him his ten",row(1)[0]);while(edit::undo.size()>steps)undo_last();if(raw(1)[0]!=20 || row(1)[0]!=id)miss("open again",raw(1)[0]);}
    // ---- a hundred and forty steps in any order; then every one of them taken back. Twenty-four times
    for(unsigned walk=0;walk<24;++walk) {
        struct State {size_t steps;std::vector<uint8_t> objects,slots;std::vector<uint16_t> bases;std::string edits;};unsigned seed=20261228+walk*7919;const auto roll=[&](unsigned below) {seed=seed*1103515245u+12345u;return (seed>>16)%below;};
        const auto state=[&] {State s{edit::undo.size(),tactic_objects,people(nullptr),tactic_bases,serialize(edit::current)};for(unsigned q:{20u,33u,79u}) {const auto b=body(q);s.objects.insert(s.objects.end(),b.begin(),b.end());}return s;};
        const auto differs=[](const State &a,const State &b) {return a.objects!=b.objects?1u:a.slots!=b.slots?2u:a.bases!=b.bases?3u:a.edits!=b.edits?4u:0u;};
        std::vector<State> at;std::vector<TacticRow> stood;std::vector<unsigned> ours;edit::undo.clear();unsigned dropped=0,refused=0;
        for(unsigned step=0;step<140;++step) {
            at.push_back(state());for(unsigned k=0;k<3;++k)stood.push_back(row(k));
            const unsigned any=ours.empty()?0:ours[roll(static_cast<unsigned>(ours.size()))],person=roll(3);
            switch(roll(10)) {
            case 0:case 1:if(const unsigned copy_id=tactic_from(std::array<unsigned,4>{20,33,79,any && our_tactic_made(any)?any:20}[roll(4)],true))ours.push_back(copy_id);break;
            case 2:case 3:case 4:if(any && our_tactic_made(any))live_people_fields({{OpKind::PersonFieldSet,who[person],FieldTactic+roll(TacticSlots),std::array<uint32_t,4>{any,any,0,20}[roll(4)]}});break;
            case 5:if(any && our_tactic_made(any))live_keyed({{OpKind::TacticDef,any,4,roll(100)}},tactic_pieces(w,any));break;
            case 6:if(any && our_tactic_made(any)) {m.tactic=any;tactic_from(std::array<unsigned,3>{20,33,79}[roll(3)],false);}break;
            case 7: {const unsigned q=std::array<unsigned,3>{33,79,20}[roll(3)];live_keyed({{OpKind::TacticDef,q,TacticFieldUsable,roll(2)}},tactic_pieces(w,q));break;}
            case 8:if(any && our_tactic_made(any))live_keyed({{OpKind::TacticDef,any,TacticFieldBase,std::array<uint32_t,3>{20,33,79}[roll(3)]}},tactic_pieces(w,any));break;
            default:if(any) {const size_t before=edit::undo.size();drop_thing(AbTactic,any);if(edit::undo.size()>before)++dropped;else ++refused;}
            }
            if(edit::undo.size()==at.back().steps && differs(state(),at.back()))miss("a step with a tactic that changed something can be taken back",step);
        }
        const size_t many=edit::undo.size();unsigned wrong=0;
        for(size_t i=at.size();i--;) {
            while(edit::undo.size()>at[i].steps)undo_last();
            const unsigned d=differs(state(),at[i]);bool same_rows=true;for(unsigned k=0;k<3;++k)same_rows=same_rows && row(k)==stood[i*3+k];
            if((d || !same_rows) && ++wrong<4)miss("a tactic taken back, as it was before the step",static_cast<unsigned>(walk*10000+i*10+(d?d:9)));
        }
        if(walk<2 || wrong)printf("our tactics: %zu steps of 140 taken back, %zu made, %u deleted, %u kept (somebody has them), wrong %u\n",many,ours.size(),dropped,refused,wrong);if(many<70)miss("the walk with tactics went somewhere",static_cast<unsigned>(many));
        m.tactic=0;
    }
    // ---- a troop of his, the save, the load; what the game does to the slots at every turn leaves them alone
    live_people_fields({{OpKind::PersonFieldSet,who[2],FieldTactic+9,other}});uint8_t *troop=entry(w,off::ArmyTable,7);const uint8_t troop_was=troop?troop[ArmyTactics]:0;if(troop) {troop[ArmyTactics]=raw(1)[0];tactic_troops[7*4]={raw(1)[0],static_cast<uint16_t>(id)};}
    // one made after a tactic the original keeps shut (131): it stands in the slot and is opened, or the game writes 1 into all ten (the rule itself is asked first)
    const unsigned locked=tactic_from(131,true);if(!our_tactic(locked) || tactic_base(locked)!=131)miss("a copy of a shut one",locked);
    live_people_fields({{OpKind::PersonFieldSet,who[2],FieldTactic+5,locked}});if(raw(2)[5]!=131 || row(2)[5]!=locked)miss("the shut one stands in the slot",raw(2)[5]);
    {const auto before=people(nullptr);original_clean(w,9);if(row(2)[5]==locked)miss("the game takes the ten without the opening (the rule itself)");people(&before);
     fixdefs::apply(w,edit::current);const TacticRow has=row(2);original_clean(w,9);if(row(2)!=has || has[5]!=locked || has[9]!=other)miss("a new game leaves him the copy of a shut one",row(2)[5]*10000ll+row(2)[9]);}
    TacticRow want[3]={row(0),row(1),row(2)};const std::vector<uint8_t> saved=people(nullptr);original_clean(w,9);if(people(nullptr)!=saved)miss("226DB0 takes no tactic");
    std::string path[2]={"C:\\Users\\x\\Documents\\save_tactic_ours.s14","C:\\Users\\x\\Documents\\save_tactic_plain.s14"};std::vector<uint8_t> around[2];
    for(unsigned i=0;i<2;++i) {around[i].assign(0x100,0);*reinterpret_cast<const char **>(&around[i][0x50])=path[i].c_str();*reinterpret_cast<uint64_t *>(&around[i][0x60])=path[i].size();*reinterpret_cast<uint64_t *>(&around[i][0x68])=path[i].size();}
    next_save=[](uint8_t *,int,const char *) {return 0;};next_load=[](uint8_t *,int,const char *) {return 0;};
    hook_save(around[0].data(),0,nullptr);
    if(std::any_of(edit::current.ops.begin(),edit::current.ops.end(),[](const Op &o) {return o.kind==OpKind::TacticHeld;}))miss("who has which stands in the marker of the save alone");
    const auto own=body(id);const auto same=[&] {return row(0)==want[0] && row(1)==want[1] && row(2)==want[2] && (!troop || tactic_troops[7*4].extra==id);};
    people(&plain);hook_load(around[1].data(),0,nullptr);if(our_tactic_made(id) || extra_tactic_in_use(id) || row(1)!=TacticRow{} || row(2)!=TacticRow{} || tactic_troops[7*4].extra)miss("a game without it has none of our tactics",row(1)[0]);
    people(&saved);hook_load(around[0].data(),0,nullptr);if(!same())miss("after the load each has the tactics he had",row(1)[0]*10000ll+row(2)[9]);
    if(body(id)!=own || tactic_base(id)!=20)miss("the tactics themselves",tactic_base(id));if(people(nullptr)!=saved)miss("the slots of the tactics are those of the save");original_clean(w,9);if(!same() || !stored_ok())miss("and the tactics stay so in the game");
    // ---- he learns one from a book in the game: the ten move on by one. The save after that knows it
    {uint8_t *slot=raw(1);ExtraCell *cell=tactic_cells(who[1]);for(unsigned i=9;i;--i) {slot[i]=slot[i-1];cell[i]=cell[i-1];}slot[0]=5;cell[0]={0,0};const TacticRow moved=row(1);const auto then=people(nullptr);if(moved[0]!=5 || moved[1]!=id)miss("moved on",moved[1]);
     hook_save(around[0].data(),0,nullptr);people(&plain);hook_load(around[1].data(),0,nullptr);people(&then);hook_load(around[0].data(),0,nullptr);if(row(1)!=moved || people(nullptr)!=then)miss("a slot moved by a book",row(1)[1]);want[1]=moved;}
    const std::vector<uint8_t> last=people(nullptr);
    {unsigned bad=0;for(unsigned i=0;i<50;++i) {people(&plain);hook_load(around[1].data(),0,nullptr);bad+=our_tactic_made(id) || row(1)!=TacticRow{};people(&last);hook_load(around[0].data(),0,nullptr);bad+=!same() || people(nullptr)!=last || tactic_base(id)!=20;}if(bad)miss("fifty games in a row with our tactics",bad);}
    // ---- the package switched off, the same save: the original's; saved so, and the package on again: all there
    tactic_package(false);people(&last);hook_load(around[0].data(),0,nullptr);if(last_tactic()!=MaxTactic || tactic_at(w,id) || row(1)[1]!=20 || people(nullptr)!=last)miss("without the package he has the original's tactic",row(1)[1]);
    set_tab(TabTactic);m.tactic=id;++rev;settle(now+=10000);m.tactic=0;m.person=static_cast<int>(who[1]);++rev;settle(now+=10000);m.person=-1;
    hook_save(around[0].data(),0,nullptr);tactic_package(true);people(&last);hook_load(around[0].data(),0,nullptr);if(!same())miss("saved without the package, and with it again",row(1)[1]);
    // ---- a thousand of them: how long a frame of the list, the page and the picker takes, and how long making takes
    {const auto mark=edit::undo.size();const ULONGLONG t0=GetTickCount64();unsigned made=0;while(tactic_from(1+made%20,true) && made<1100)++made;const ULONGLONG t1=GetTickCount64();if(tactic_places_left(w) || free_tactic(w,false) || made<900)miss("every place is used",made);
     const auto frame=[&](const char *what,const auto &open) {open();++rev;settle(now+=10000);double worst=0,sum=0;for(unsigned k=0;k<20;++k) {LARGE_INTEGER a,b,q;QueryPerformanceFrequency(&q);++rev;QueryPerformanceCounter(&a);settle(now+=10000);QueryPerformanceCounter(&b);const double ms=1000.0*static_cast<double>(b.QuadPart-a.QuadPart)/static_cast<double>(q.QuadPart);sum+=ms;worst=std::max(worst,ms);}printf("  a thousand tactics, %s: %.1f ms drawn anew, worst %.1f\n",what,sum/20,worst);if(sum/20>400)miss(what,static_cast<long long>(sum/20));};
     frame("the list",[&] {set_tab(TabTactic);m.tactic=0;});shot(dir,L"146_thousand_tactics");frame("one of them",[&] {m.tactic=1255;});frame("the copy list",[&] {copy_open(CopyNewTactic);});m.copy_pick=CopyNone;
     frame("the officer",[&] {set_tab(TabPerson);m.person=static_cast<int>(who[1]);});m.person=-1;printf("  a thousand tactics: %u made in %llu ms, %zu edits\n",made,t1-t0,edit::current.ops.size());
     hook_save(around[1].data(),0,nullptr);const std::string text=serialize(edit::current);EditSet read;unsigned skipped=0;if(!parse(text,read,&skipped) || skipped || read.ops.size()!=edit::current.ops.size())miss("the file of a thousand",skipped);
     const ULONGLONG t2=GetTickCount64();people(&last);hook_load(around[1].data(),0,nullptr);printf("  a thousand tactics: a load takes %llu ms\n",GetTickCount64()-t2);if(!same() || tactic_places_left(w))miss("a thousand after the load",tactic_places_left(w));(void)mark;}
    for(const std::string &p:path)DeleteFileW(marker_path(p).c_str());next_load=was_load;next_save=was_save;if(troop)troop[ArmyTactics]=troop_was;edit::undo.clear();
    tactic_package(false);extra_link::harness_clear=nullptr;people(&first);fixdefs::restore();
    {size_t at=0;for(unsigned t=1;t<=MaxTactic;++t)if(uint8_t *o=tactic_at(w,t))field<uint8_t>(o,off::TacticFlags)=flags[at++];}
    edit::current=kept;edit::undo=std::move(undo);m.tactic=0;m.tactic_kind=0;++rev;new_ui=was_new;printf("our tactics: officers %u %u %u, tactics %u %u, misses %u\n",who[0],who[1],who[2],id,other,misses-misses_before);
}
