// map1224-85·87: what the DLL itself does to the scenic places and the books around a game with edits (hook_new_game, hook_load: fixdefs::restore, fixdefs::apply,
// settle_scenic). Mock world of the panel harness; the game's own part (the state of the file or the save, 243370's marks) is played by hand. Not an in-game check.
static std::vector<uint8_t> scenic_all(const sedit::World &w) {
    std::vector<uint8_t> v;
    for(unsigned k=1;k<=sedit::MaxScenic;++k)if(const uint8_t *s=sedit::scenic_at(w,k))v.insert(v.end(),s,s+0x78);
    for(unsigned k=1;k<=sedit::MaxHiddenBook;++k)if(const uint8_t *b=sedit::book_at(w,k))v.insert(v.end(),b,b+sedit::BookThere+sedit::BookPlaces);
    for(unsigned h=0;h<sedit::HexCount;++h)if(const uint8_t *x=sedit::hex_at(w,h))v.push_back(x[sedit::HexScenic]);
    return v;
}
// what a scenario file or a save keeps of them: the state byte and the books
static std::vector<uint8_t> scenic_saved(const sedit::World &w,const std::vector<uint8_t> *back=nullptr) {
    std::vector<uint8_t> v;size_t at=0;
    const auto part=[&](uint8_t *p,size_t n) {if(back) {memcpy(p,back->data()+at,n);at+=n;}else v.insert(v.end(),p,p+n);};
    for(unsigned k=1;k<=sedit::MaxScenic;++k)if(uint8_t *s=sedit::scenic_at(w,k))part(s+sedit::ScenicState,1);
    for(unsigned k=1;k<=sedit::MaxHiddenBook;++k)if(uint8_t *b=sedit::book_at(w,k))part(b+sedit::BookArea,sedit::BookThere+sedit::BookPlaces-sedit::BookArea);
    return v;
}
static void check_scenic_rounds() {
    using namespace sedit;
    const World w=harness_world();fixdefs::restore();settle_scenic(true);
    const std::vector<uint8_t> original=scenic_all(w),scene=scenic_saved(w);
    const auto miss=[](const char *what) {printf("MISS scenic round: %s\n",what);++total_misses;};
    std::vector<unsigned> free;const std::vector<uint8_t> land=areas_with_land(w);
    for(unsigned h=1;h<HexCount && free.size()<3;++h)if(scenic_place_ok(w,h,1) && (free.empty() || h>free.back()+40))free.push_back(h);
    unsigned dry=0;for(unsigned a=1;a<=MaxArea && !dry;++a)if(land[a] && book_area(w,4,0)!=a)dry=a;
    if(free.size()!=3 || !dry || !book_at(w,4) || !scenic_at(w,1) || !scenic_at(w,100) || scenic_cell(w,1)==0 || scenic_cell(w,100)==0) {miss("the mock world has no room");return;}
    EditSet s;s.base=3;const unsigned who[3]={1,7,100};
    for(unsigned i=0;i<3;++i) {
        s.put({OpKind::ScenicSet,who[i],ScenicFieldCell,free[i]});s.put({OpKind::ScenicSet,who[i],ScenicFieldLook,read_scenic(scenic_at(w,who[i]),ScenicFieldLook)%8+1});
        s.put({OpKind::ScenicSet,who[i],ScenicFieldPicture,read_scenic(scenic_at(w,who[i]),ScenicFieldPicture)%20+1});s.put({OpKind::Text,who[i],TextScenicName,intern_text(L"환도산성")});
    }
    s.put({OpKind::ScenicFound,7,0,1});s.put({OpKind::BookPlace,4,0,dry});
    EditSet file;if(!parse(serialize(s),file) || file.ops.size()!=s.ops.size()) {miss("the file");return;}
    const std::vector<Op> kept=edit::current.ops;
    // the game's part of a new game or a load: the state and the books of the file, and a mark on the cell of each as the common data stand now
    const auto game=[&](const std::vector<uint8_t> &from) {scenic_saved(w,&from);for(unsigned k=1;k<=MaxScenic;++k)if(uint8_t *x=hex_at(w,scenic_cell(w,k)))x[HexScenic]=static_cast<uint8_t>(k);};
    const auto placed=[&] {
        for(unsigned i=0;i<3;++i)if(scenic_cell(w,who[i])!=free[i] || hex_at(w,free[i])[HexScenic]!=who[i] || scenic_name(w,who[i])!=L"환도산성" || read_scenic(scenic_at(w,who[i]),ScenicFieldLook)!=s.ops[i*4+1].c ||
            read_scenic(scenic_at(w,who[i]),ScenicFieldPicture)!=s.ops[i*4+2].c)return false;
        return true;
    };
    const auto new_game=[&](const EditSet *e) {
        game(scene);fixdefs::restore();
        if(e) {for(const Op &o:e->ops)if(!load_level(o))apply_structure_op(w,o);fixdefs::apply(w,*e);}
        settle_scenic(e!=nullptr);
    };
    const auto load=[&](const std::vector<uint8_t> &save,const EditSet *e) {game(save);fixdefs::restore();if(e)fixdefs::apply(w,*e);settle_scenic(e!=nullptr);};
    {   // only the editor was opened (an original scenario, nothing saved), then an original game: the new game marks the moved places before they are put back
        const LONG asked=InterlockedExchange(&session::requested,0);scenic_edited=false;game(scene);settle_scenic(false);
        if(scenic_edited)miss("a process without the editor is touched");
        InterlockedExchange(&session::requested,1);settle_scenic(false);InterlockedExchange(&session::requested,0);
        for(const Op &o:file.ops)if(o.kind==OpKind::ScenicSet)fixdefs::write_op(w,o);
        scenic_marks(w);new_game(nullptr);if(scenic_all(w)!=original)miss("the original scenario after the editor alone");
        InterlockedExchange(&session::requested,asked);
    }
    for(unsigned turn=0;turn<2;++turn) {   // twice: what one game leaves must not reach the second
        new_game(&file);
        if(!placed() || !scenic_found(w,7) || book_area(w,4,0)!=dry)miss("a new game of the edited scenario");
        // found in play: number 98 (not from the start in this world), and the book taken where the editor had put it
        if(scenic_found(w,98))miss("98 is found from the start");scenic_at(w,98)[ScenicState]|=1;book_at(w,4)[BookThere]=0;const std::vector<uint8_t> save=scenic_saved(w);
        new_game(nullptr);
        if(scenic_all(w)!=original)miss("the original scenario after an edited game");
        load(save,&file);
        if(!placed() || !scenic_found(w,7) || !scenic_found(w,98) || book_area(w,4,0) || scenic_saved(w)!=save)miss("a save of the edited game, loaded after the original");
        load(scene,nullptr);
        if(scenic_all(w)!=original)miss("a save without edits after an edited one");
        load(save,&file);new_game(&file);
        if(scenic_found(w,98) || book_area(w,4,0)!=dry || !placed())miss("the edited scenario anew after its save");
    }
    new_game(nullptr);edit::current.ops=kept;
    if(scenic_all(w)!=original)miss("the end");
    printf("scenic rounds: %u places, book area %u\n",3u,dry);
}
