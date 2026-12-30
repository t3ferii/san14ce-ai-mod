// traits1227: the whole way of a trait of ours (356..1355) through the DLL's own steps, with a package that is a table here: made on the page, given to officers, taken
// back, deleted; a new game, a save, its load, a save of the original after it, the package switched off. 「people 32」 of the harness, and after the pages. Not an in-game check.
static std::vector<uint8_t> extra_objects;static std::vector<sedit::ExtraCell> extra_rows;static std::vector<uint16_t> extra_bases;static unsigned extra_settles;
static int extra_make(uint32_t n,uint32_t base) {
    if(!sedit::extra_number(n) || base>255)return 0;
    uint8_t *t=&extra_objects[(n-sedit::FirstExtraTrait)*size_t{0xE8}];memset(t+0x10,0,0xD8);extra_bases[n]=static_cast<uint16_t>(base);
    if(base)if(uint8_t *o=sedit::trait_at(game_world(),base))memcpy(t+0x10,o+0x10,0xB8);
    return 1;
}
static void extra_settle(uint32_t n) {uint8_t *t=&extra_objects[(n-sedit::FirstExtraTrait)*size_t{0xE8}];t[sedit::off::TraitFlags]|=sedit::TraitOpen;t[sedit::off::TraitColor]=5;++extra_settles;}
static void extra_clear() {std::fill(extra_objects.begin(),extra_objects.end(),static_cast<uint8_t>(0));std::fill(extra_rows.begin(),extra_rows.end(),sedit::ExtraCell{0,0});std::fill(extra_bases.begin(),extra_bases.end(),static_cast<uint16_t>(0));}
static void extra_package(bool on) {
    extra_objects.assign(1000*size_t{0xE8},0);extra_rows.assign(8192*16,sedit::ExtraCell{0,0});extra_bases.assign(sedit::LastTrait+1,0);sedit::TraitRoom r;
    if(on) {r.last=sedit::LastTrait;r.objects=extra_objects.data();r.object_size=0xE8;r.rows=extra_rows.data();r.people=8192;r.cells=16;r.bases=extra_bases.data();r.make=&extra_make;r.settle=&extra_settle;}
    extra_link::harness_room=r;extra_link::harness_clear=on?&extra_clear:nullptr;
}
static void check_extra_round(const std::wstring &dir) {
    using namespace sedit;const World w=game_world();const EditSet kept=edit::current;auto undo=std::move(edit::undo);edit::undo.clear();const LoadFn was_load=next_load,was_save=next_save;
    const bool was_new=new_ui;new_ui=true;extra_package(true);fixdefs::restore();edit::reset_current(3);const unsigned misses_before=misses;
    std::vector<uint8_t> flags;for(unsigned id=1;id<=MaxTrait;++id)if(uint8_t *t=trait_at(w,id)) {uint8_t &f=field<uint8_t>(t,off::TraitFlags);flags.push_back(f);f=TraitOpen|2;}
    if(last_trait()!=LastTrait) {miss("the package is there",last_trait());return;}
    unsigned who[3]={};{unsigned n=0;each_person(w,[&](unsigned id,uint8_t *) {if(n<3 && id<4000 && person_field_allowed(w,id,FieldTrait))who[n++]=id;});if(n<3) {miss("three officers");return;}}
    const auto people=[&](const std::vector<uint8_t> *from) {std::vector<uint8_t> v;size_t at=0;each_person(w,[&](unsigned,uint8_t *p) {for(unsigned k=0;k<TraitSlots*2;++k) {uint8_t &b=p[off::PersonTraits+k];if(from)b=(*from)[at++];else v.push_back(b);}});return v;};
    const std::vector<uint8_t> first=people(nullptr);for(const unsigned n:who)for(unsigned k=0;k<TraitSlots;++k)field<uint16_t>(person_num(w,n),off::PersonTraits+k*2)=0;
    const std::vector<uint8_t> plain=people(nullptr);const auto row=[&](unsigned k) {return trait_row(person_num(w,who[k]));};const auto raw=[&](unsigned k) {return stored_trait_row(person_num(w,who[k]));};
    const auto stored_ok=[&] {unsigned bad=0;each_person(w,[&](unsigned,uint8_t *p) {const TraitRow v=stored_trait_row(p);for(unsigned k=0;k<TraitSlots;++k) {bad+=v[k]>MaxTrait;for(unsigned i=0;i<k;++i)bad+=v[k] && v[k]==v[i];}});return !bad;};
    // ---- the page: one of the original (20) copied is one of ours, its fields the same, its name another
    ULONGLONG now=GetTickCount64();set_tab(TabTrait);m.full_page=false;
    const unsigned id=trait_from(20,true);if(!extra_number(id) || trait_base(id)!=20 || extra_bases[id]!=20)miss("a copy of 20 is one of ours",id);
    for(unsigned f=0;f<TraitFieldFlags;++f)if(f!=1 && read_trait_field(trait_at(w,id),f)!=read_trait_field(trait_at(w,20),f))miss("a copy has the field of 20",f);
    const unsigned blank=trait_from(0,true);if(blank<FirstNewTrait || blank>MaxTrait)miss("from nothing: a free number of the original first",blank);undo_last();
    if(!live_people_fields({{OpKind::PersonFieldSet,who[0],FieldTrait,20},{OpKind::PersonFieldSet,who[1],FieldTrait,id}}))miss("both are given");
    if(row(0)[0]!=20 || row(1)[0]!=id || raw(1)[0]!=20)miss("two officers, the same trait, two strengths",row(1)[0]*1000+raw(1)[0]);
    {const int v=read_trait_field(trait_at(w,20),6);if(!live_keyed({{OpKind::TraitDef,id,6,static_cast<uint32_t>(v+25)}},{Piece{trait_at(w,id)+off::TraitName,0xB0}}) || read_trait_field(trait_at(w,20),6)!=v || read_trait_field(trait_at(w,id),6)!=v+25)miss("only his is stronger",read_trait_field(trait_at(w,id),6));}
    m.trait=id;++rev;settle(now+=10000);shot(dir,L"140_extra_trait");m.trait=0;++rev;settle(now+=10000);shot(dir,L"141_extra_list");
    // the same officer has both: the base stands once
    if(!live_people_fields({{OpKind::PersonFieldSet,who[1],FieldTrait+1,20}}) || row(1)[0]+row(1)[1]!=id+20 || !stored_ok())miss("both on one officer",row(1)[0]*10000+row(1)[1]);
    undo_last();if(row(1)[0]!=id || row(1)[1] || raw(1)[0]!=20)miss("taken back",row(1)[0]);
    const unsigned other=trait_from(id,true);if(!extra_number(other) || other==id || trait_base(other)!=20)miss("a copy of ours is ours too",other);
    // copied onto: another base, who has it has the other base in the slot; one step back
    live_people_fields({{OpKind::PersonFieldSet,who[2],FieldTrait,other}});m.trait=other;const std::vector<uint8_t> was(trait_at(w,other)+off::TraitName,trait_at(w,other)+off::TraitName+0xAF);
    if(!trait_from(33,false) || trait_base(other)!=33 || raw(2)[0]!=33 || row(2)[0]!=other)miss("베껴 오기 changes what it was made after",raw(2)[0]);
    undo_last();if(trait_base(other)!=20 || raw(2)[0]!=20 || row(2)[0]!=other || memcmp(&was[0],trait_at(w,other)+off::TraitName,was.size()))miss("베껴 오기 taken back",raw(2)[0]);
    drop_thing(AbTrait,other);if(!extra_made(other))miss("one that an officer has is not deleted");
    live_people_fields({{OpKind::PersonFieldSet,who[2],FieldTrait,0}});drop_thing(AbTrait,other);if(extra_made(other) || extra_in_use(other) || extra_bases[other])miss("deleted",extra_bases[other]);
    undo_last();if(!extra_made(other) || trait_base(other)!=20 || memcmp(&was[0],trait_at(w,other)+off::TraitName,was.size()))miss("지우기 taken back",trait_base(other));
    // one of ours made from nothing (no free number of the original is left): the package settles it, the player's colour stays
    const unsigned made=free_extra_trait();if(!live_keyed({{OpKind::TraitDef,made,TraitFieldBase,0},{OpKind::TraitDef,made,0,1},{OpKind::TraitDef,made,2,1},{OpKind::TraitDef,made,5,7},{OpKind::TraitDef,made,6,30},{OpKind::TraitDef,made,TraitFieldColor,3}},{Piece{trait_at(w,made)+off::TraitName,0xB0}}))miss("made from nothing",made);
    fixdefs::write_desc(w,made);if(!trait_on(trait_at(w,made)) || read_trait_field(trait_at(w,made),TraitFieldColor)!=3)miss("settled, with his colour",read_trait_field(trait_at(w,made),TraitFieldColor));
    live_people_fields({{OpKind::PersonFieldSet,who[2],FieldTrait+0,made},{OpKind::PersonFieldSet,who[2],FieldTrait+1,30}});if(raw(2)[0]+raw(2)[1]!=30 || row(2)[0]+row(2)[1]!=made+30)miss("without a base the slot is empty",raw(2)[0]*1000+raw(2)[1]);
    if(!stored_ok())miss("the slots hold the original's numbers, none twice");
    // ---- traits1227-6: a hundred and forty steps in any order, made, copied, given, taken, switched off, deleted; then every one of them taken back. Twenty-four times
    for(unsigned walk=0;walk<24;++walk) {
        struct State {size_t steps;std::vector<uint8_t> objects,slots;std::vector<ExtraCell> cells;std::vector<uint16_t> bases;std::string edits;};unsigned seed=20261227+walk*7919;const auto roll=[&](unsigned below) {seed=seed*1103515245u+12345u;return (seed>>16)%below;};
        const auto state=[&] {State s{edit::undo.size(),extra_objects,people(nullptr),extra_rows,extra_bases,serialize(edit::current)};for(unsigned q:{20u,33u,79u})if(uint8_t *o=trait_at(w,q))s.objects.push_back(field<uint8_t>(o,off::TraitFlags));return s;};
        const auto differs=[](const State &a,const State &b) {   // a cell whose base is not in the slot counts for nothing: only those that count are asked
            return a.objects!=b.objects?1u:a.slots!=b.slots?2u:a.bases!=b.bases?3u:a.edits!=b.edits?4u:0u;
        };
        std::vector<State> at;std::vector<TraitRow> stood;std::vector<unsigned> ours;edit::undo.clear();unsigned dropped=0,refused=0;
        for(unsigned step=0;step<140;++step) {
            at.push_back(state());for(unsigned k=0;k<3;++k)stood.push_back(row(k));
            const unsigned any=ours.empty()?0:ours[roll(static_cast<unsigned>(ours.size()))],person=roll(3);
            switch(roll(9)) {
            case 0:case 1:if(const unsigned copy_id=trait_from(std::array<unsigned,4>{20,33,79,any?any:20}[roll(4)],true))ours.push_back(copy_id);break;
            case 2:case 3:case 4:if(any && extra_made(any))live_people_fields({{OpKind::PersonFieldSet,who[person],FieldTrait+roll(TraitSlots),std::array<uint32_t,4>{any,any,0,20}[roll(4)]}});break;
            case 5:if(any && extra_made(any))live_keyed({{OpKind::TraitDef,any,6,roll(65536)-32768u}},{Piece{trait_at(w,any)+off::TraitName,0xB0}});break;
            case 6:if(any && extra_made(any)) {m.trait=any;trait_from(std::array<unsigned,3>{20,33,79}[roll(3)],false);}break;
            case 7: {const unsigned q=std::array<unsigned,2>{33,79}[roll(2)];if(uint8_t *o=trait_at(w,q))live_keyed({{OpKind::TraitDef,q,TraitFieldFlags,roll(2)?TraitOpen|2u:2u}},{Piece{o+off::TraitFlags,1}});break;}
            default:if(any) {const size_t before=edit::undo.size();drop_thing(AbTrait,any);if(edit::undo.size()>before)++dropped;else ++refused;}
            }
            if(edit::undo.size()==at.back().steps && differs(state(),at.back()))miss("a step that changed something can be taken back",step);
        }
        const size_t many=edit::undo.size();unsigned wrong=0;
        for(size_t i=at.size();i--;) {
            while(edit::undo.size()>at[i].steps)undo_last();
            const unsigned d=differs(state(),at[i]);bool same_rows=true;for(unsigned k=0;k<3;++k)same_rows=same_rows && row(k)==stood[i*3+k];
            if((d || !same_rows) && ++wrong<4)miss("taken back, as it was before the step",static_cast<unsigned>(i*10+(d?d:9)));
        }
        if(walk<2 || wrong)printf("extra traits: %zu steps of 140 taken back, %zu made, %u deleted, %u kept (somebody has them), wrong %u\n",many,ours.size(),dropped,refused,wrong);if(many<70)miss("the walk went somewhere",static_cast<unsigned>(many));
        m.trait=0;
    }
    // ---- the save. What the game itself does to the slots of a new game and of a load (226DB0) leaves them alone
    TraitRow want[3]={row(0),row(1),row(2)};const std::vector<uint8_t> saved=people(nullptr);original_clean(w,9);if(people(nullptr)!=saved)miss("226DB0 takes nothing");
    std::string path[2]={"C:\\Users\\x\\Documents\\save_extra_ours.s14","C:\\Users\\x\\Documents\\save_extra_plain.s14"};std::vector<uint8_t> around[2];
    for(unsigned i=0;i<2;++i) {around[i].assign(0x100,0);*reinterpret_cast<const char **>(&around[i][0x50])=path[i].c_str();*reinterpret_cast<uint64_t *>(&around[i][0x60])=path[i].size();*reinterpret_cast<uint64_t *>(&around[i][0x68])=path[i].size();}
    next_save=[](uint8_t *,int,const char *) {return 0;};next_load=[](uint8_t *,int,const char *) {return 0;};
    hook_save(around[0].data(),0,nullptr);
    const int strong=read_trait_field(trait_at(w,id),6);const auto same=[&] {return row(0)==want[0] && row(1)==want[1] && row(2)==want[2];};
    people(&plain);const unsigned heard=extra_link::harness_loaded;hook_load(around[1].data(),0,nullptr);if(extra_made(id) || extra_in_use(id) || row(1)!=TraitRow{} || row(2)!=TraitRow{})miss("a game without it has none of ours",row(1)[0]);
    if(extra_link::harness_loaded!=heard)miss("nothing for the armies of that game");
    people(&saved);hook_load(around[0].data(),0,nullptr);if(!same())miss("after the load each has what he had",row(1)[0]*10000+row(2)[0]);if(extra_link::harness_loaded!=heard+1)miss("the armies are told once",extra_link::harness_loaded-heard);
    if(read_trait_field(trait_at(w,id),6)!=strong || trait_base(id)!=20 || read_trait_field(trait_at(w,made),TraitFieldColor)!=3)miss("the traits themselves",read_trait_field(trait_at(w,id),6));
    if(people(nullptr)!=saved)miss("the slots are those of the save");original_clean(w,9);if(!same() || !stored_ok())miss("and stay so in the game");
    // ---- traits1227-6: fifty games one after the other, with ours and without
    {unsigned bad=0;for(unsigned i=0;i<50;++i) {people(&plain);hook_load(around[1].data(),0,nullptr);bad+=extra_made(id) || row(1)!=TraitRow{};people(&saved);hook_load(around[0].data(),0,nullptr);bad+=!same() || people(nullptr)!=saved || trait_base(id)!=20;}if(bad)miss("fifty games in a row",bad);}
    // ---- the package switched off, the same save: the traits of the original they were made after, no miss, no crash; on again: all there
    extra_package(false);people(&saved);hook_load(around[0].data(),0,nullptr);if(last_trait()!=MaxTrait || trait_at(w,id) || row(1)[0]!=20 || people(nullptr)!=saved)miss("without the package he has the original's",row(1)[0]);
    m.trait=id;++rev;settle(now+=10000);m.trait=0;m.person=static_cast<int>(who[1]);++rev;settle(now+=10000);m.person=-1;
    extra_package(true);people(&saved);hook_load(around[0].data(),0,nullptr);if(!same())miss("and with it again",row(1)[0]);
    for(const std::string &p:path)DeleteFileW(marker_path(p).c_str());next_load=was_load;next_save=was_save;extra_package(false);people(&first);fixdefs::restore();
    {size_t at=0;for(unsigned t=1;t<=MaxTrait;++t)if(uint8_t *o=trait_at(w,t))field<uint8_t>(o,off::TraitFlags)=flags[at++];}
    edit::current=kept;edit::undo=std::move(undo);m.trait=0;++rev;new_ui=was_new;printf("extra traits: officers %u %u %u, traits %u %u %u, misses %u\n",who[0],who[1],who[2],id,other,made,misses-misses_before);
}
