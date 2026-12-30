// audit1226-31: faces for several officers at once out of files that bear their names, and the faces nobody wears taken out of the way (a thousand added pictures is all there is room for).
// Included by scenario_editor_people_pages.inl after scenario_editor_picture_page.inl.
namespace photo {
enum Fits:unsigned {FitsOne=0,FitsNobody,FitsMany,FitsAgain};
struct Item {unsigned place=0,who=0,fits=FitsNobody;bool tuned=false,asked=false,bad=false;Shape shape;art::Image small_;};   // tuned: the player set the frame himself; shape: without the picture (dressed)
struct Batch {std::vector<Item> items;volatile LONG made=0,stop=0;LONG shown=0;unsigned all=0;};
static std::shared_ptr<Batch> batch;constexpr size_t BatchMost=200;
static Shape dressed(Shape f,bool tuned,const std::shared_ptr<const paste::Photo> &p) {   // a row and its picture: what he set, or what a picture gets by itself
    if(!tuned) {Shape s;s.all=slot_of(p);return s;}
    f.all.photo=p;for(Slot &s:f.size)if(s.own)s.photo=p;
    return f;
}
static void batch_drop() {if(batch)InterlockedExchange(&batch->stop,1);batch.reset();}
static void batch_tick() {if(batch && batch->all)if(const LONG n=InterlockedCompareExchange(&batch->made,0,0);n!=batch->shown) {batch->shown=n;++rev;}}
static std::wstring plain_name(std::wstring t) {t.erase(std::remove_if(t.begin(),t.end(),[](wchar_t c) {return c==L' ' || c==0x3000 || c==L'\t';}),t.end());return t;}
static std::vector<Item> match(const std::vector<unsigned> &places) {   // the name of the file without its ending = the family name and the name; of two officers a new one goes first
    std::map<std::wstring,std::vector<unsigned>> named;sedit::each_person(game_world(),[&](unsigned n,uint8_t *p) {named[plain_name(person_name_of(p))].push_back(n);});
    std::vector<Item> out;std::set<unsigned> taken;
    for(const unsigned at:places) {
        Item i;i.place=at;std::wstring name=paste::name_of(paste::places[at]);name=plain_name(name.substr(0,name.rfind(L'.')));
        const auto f=named.find(name);std::vector<unsigned> who=f!=named.end() && !name.empty()?f->second:std::vector<unsigned>();
        if(who.size()>1) {std::vector<unsigned> made;for(const unsigned n:who)if(sedit::new_person_number(n))made.push_back(n);if(made.size()==1)who=made;}
        if(who.size()==1) {i.who=who[0];i.fits=taken.insert(who[0]).second?FitsOne:FitsAgain;}else i.fits=who.empty()?FitsNobody:FitsMany;
        out.push_back(std::move(i));if(out.size()>=BatchMost)break;
    }
    std::stable_sort(out.begin(),out.end(),[](const Item &a,const Item &b) {return (a.fits==FitsOne)>(b.fits==FitsOne);});   // those that will be done first
    return out;
}
static unsigned batch_fits() {unsigned n=0;if(batch)for(const Item &i:batch->items)n+=i.fits==FitsOne && !i.bad;return n;}
static void open_many(unsigned about,const std::vector<unsigned> &places) {
    batch_drop();now=State{};now.about=about;++turn;m.pic=Many;batch=std::make_shared<Batch>();batch->items=match(places);scroll[LPicMany]=0;++rev;const unsigned n=batch_fits();
    session::say(places.size()>BatchMost?L"앞에서부터 200장만 읽었습니다.":n?L"이름이 맞는 무장이 "+std::to_wstring(n)+L"명 있습니다. 줄을 누르면 얼굴 틀을 고칠 수 있습니다.":std::wstring(L"이름이 맞는 무장이 없습니다. 파일 이름을 「이순신.png」처럼 무장 이름으로 바꾸세요."));
}
static void open_files(unsigned about,const std::vector<std::wstring> &paths) {std::vector<unsigned> v;for(const std::wstring &p:paths)v.push_back(paste::place_of_file(p));open_many(about,v);}
static void back_to_many() {const unsigned about=now.about;now=State{};now.about=about;++turn;m.pic=Many;++rev;}
static void ask_small(size_t at) {   // what the lists will show of it
    Item &i=batch->items[at];if(i.asked)return;
    i.asked=true;const std::weak_ptr<Batch> of=batch;const std::wstring path=paste::places[i.place];const bool tuned=i.tuned;const Shape shape=i.shape;auto out=std::make_shared<art::Image>();
    paste::later([=] {
        if(of.expired())return;
        const auto p=std::make_shared<paste::Photo>();if(paste::photo_from(path,*p,tuned?paste::WorkMost:1024)!=paste::WhyGood)return;
        const art::FaceImages f=images_of(dressed(shape,tuned,p),true);if(f.part[2].w)*out=art::cut(f.part[2],0,0,art::FaceSmallWide,art::FaceSmall,144,152);
    },[=] {const auto b=of.lock();if(!b || at>=b->items.size() || !b->items[at].asked)return;b->items[at].small_=std::move(*out);b->items[at].bad=!b->items[at].small_.w;paste::news=true;});
}
static void many_pressed(unsigned about,unsigned at) {   // a row: its frame
    if(!batch || m.pic!=Many || now.making || now.about!=about || at>=batch->items.size())return;
    const unsigned mine=++turn;const std::wstring path=paste::places[batch->items[at].place];auto one=std::make_shared<paste::Photo>();auto why=std::make_shared<unsigned>(paste::WhyBad);session::say(L"「"+paste::name_of(path)+L"」을 읽고 있습니다.");
    paste::later([=] {*why=paste::photo_from(path,*one);},[=] {
        if(mine!=turn || about!=open_board() || !batch || at>=batch->items.size())return;
        if(*why!=paste::WhyGood) {session::say(paste::word(*why));return;}
        const Item was=batch->items[at];begin(about,one,false);now.item=static_cast<int>(at);
        if(was.tuned) {now.shape=dressed(was.shape,true,one);draw_again();}
        session::say(L"틀을 맞춘 뒤 「이 틀로 맞추기」를 누르세요. 목록으로 돌아갑니다.");
    },true);
}
static void keep_frame() {   // 「이 틀로 맞추기」
    const size_t at=static_cast<size_t>(now.item);if(!batch || at>=batch->items.size()) {close();return;}
    Item &i=batch->items[at];i.tuned=true;i.shape=now.shape;i.shape.all.photo.reset();for(Slot &s:i.shape.size)s.photo.reset();
    i.asked=false;i.bad=false;back_to_many();session::say(L"틀을 맞췄습니다. 다른 줄도 고치거나 아래 단추로 모두 입히세요.");
}
static void dress_all(unsigned about) {
    if(!batch || m.pic!=Many || now.making || now.about!=about || !batch_fits())return;
    struct One {unsigned who;std::wstring path;bool tuned;Shape shape;uint32_t number;breath::Curve curve;};auto list=std::make_shared<std::vector<One>>();auto why=std::make_shared<std::wstring>();
    for(const Item &i:batch->items)if(i.fits==FitsOne && !i.bad)list->push_back(One{i.who,paste::places[i.place],i.tuned,i.shape,0,{}});
    std::sort(list->begin(),list->end(),[](const One &a,const One &b) {return a.who<b.who;});
    now.making=true;batch->all=static_cast<unsigned>(list->size());InterlockedExchange(&batch->made,0);batch->shown=0;++rev;const unsigned mine=turn;const auto b=batch;auto count=std::make_shared<unsigned>(0);
    paste::later([=] {
        const unsigned used=share::numbers_used();if(used+list->size()>1000) {*why=L"추가 그림을 넣을 자리가 "+std::to_wstring(1000-std::min(used,1000u))+L"장 남았습니다. 파일을 줄이거나 「안 쓰는 얼굴 치우기」를 먼저 누르세요.";return;}
        for(One &o:*list) {
            if(InterlockedCompareExchange(&b->stop,0,0))return;
            const auto p=std::make_shared<paste::Photo>();if(paste::photo_from(o.path,*p)==paste::WhyGood) {
                const Shape f=dressed(o.shape,o.tuned,p);const art::FaceFiles z=files_of(f);
                if(z.good())o.number=share::keep_made(z.part[0],z.part[2],z.part[1],why.get());
                if(o.number) {keep_recipe(o.number,f);o.curve=curve_now(f);}
            }
            InterlockedIncrement(&b->made);
        }
        *count=share::numbers_used();
    },[=] {
        if(mine!=turn || about!=open_board() || batch!=b)return;
        now.making=false;b->all=0;++rev;std::vector<sedit::Op> ops;for(const One &o:*list)if(o.number)ops.push_back(sedit::Op{sedit::OpKind::PersonFieldSet,o.who,sedit::FieldFace,o.number});
        std::vector<sedit::Op> breaths;for(const One &o:*list)if(o.number) {breath::Curve was;const breath::Curve c=o.curve;if(c.on || breathing::curve_of(o.number,was))for(const sedit::Op &x:breathing::news(o.number,c))breaths.push_back(x);}
        editor_log("scenario_editor_pictures_made",static_cast<unsigned>(list->size()),static_cast<unsigned>(ops.size()));
        if(ops.empty()) {session::say(why->empty()?std::wstring(L"그림을 만들지 못했습니다."):*why);return;}
        const unsigned done=live_people_fields(ops);if(done)breathe_too(breaths);const size_t lost=list->size()-ops.size();close();m.face_pick=false;
        session::say(L"무장 "+std::to_wstring(done)+L"명에게 얼굴을 입혔습니다."+(lost?L" "+std::to_wstring(lost)+L"장은 만들지 못했습니다.":std::wstring())+L" 「되돌리기」 한 번으로 모두 돌아옵니다. (추가 그림 "+std::to_wstring(*count)+L"/1000)");
    },true);
}
static bool many_page() {
    if(!batch)return false;
    using namespace gfx;text(24,194,344,30,L"여러 얼굴 한꺼번에",FHead,tone::Title);button(376,194,80,30,L"뒤로",HAct,ActPicCancel);
    para(24,228,432,40,L"파일 이름이 「이순신.png」처럼 무장 이름과 같으면 저절로 맞춥니다.\n줄을 누르면 얼굴 틀을 고칠 수 있습니다.",FTiny,tone::Muted);
    const sedit::World w=game_world();const std::vector<Item> &v=batch->items;std::vector<int> &values=row_values[LPicMany];values.clear();for(size_t i=0;i<v.size();++i)values.push_back(static_cast<int>(i));
    tile_box(LPicMany,272,534,1,7,v.size(),[&](size_t at,double x,double y,double wide,bool hv) {
        ask_small(at);const Item &i=batch->items[at];const bool good=i.fits==FitsOne && !i.bad;fill(x,y,wide,70,hv?tone::RowSel:tone::Row);
        const paste::Small &t=paste::thumb(i.place);fill(x+4,y+3,64,64,tone::Strip);if(t.px.w) {const double k=std::min(64.0/t.px.w,64.0/t.px.h);blit(t.px.px.data(),static_cast<int>(t.px.w),static_cast<int>(t.px.h),x+4+(64-t.px.w*k)/2,y+3+(64-t.px.h*k)/2,t.px.w*k,t.px.h*k);}
        fit_text(x+78,y+6,wide-154,28,paste::name_of(paste::places[i.place]),FBody,good?tone::Text:tone::Muted,DT_LEFT);
        fit_text(x+78,y+36,wide-154,26,i.bad?std::wstring(L"그림을 읽지 못했습니다"):i.fits==FitsOne?person_name(w,i.who)+L" (#"+std::to_wstring(i.who)+L")"+(i.tuned?L" · 틀 맞춤":L""):i.fits==FitsMany?std::wstring(L"같은 이름의 무장이 둘 이상"):i.fits==FitsAgain?std::wstring(L"같은 무장의 그림이 또 있음"):std::wstring(L"맞는 무장 없음"),FSmall,good?tone::Accent:tone::Danger,DT_LEFT);
        draw_part(i.small_,x+wide-66,y+3,61,64);frame(x,y,wide,70,hv?tone::Gold:tone::GoldDim);
    });
    const unsigned n=batch_fits();const Why why(now.making?L"그림을 만들고 있습니다. 잠시 기다리세요.":L"이름이 맞는 무장이 없습니다. 파일 이름을 무장 이름으로 바꾸세요.");
    button(24,814,432,34,now.making?L"만드는 중 "+std::to_wstring(batch->shown)+L"/"+std::to_wstring(batch->all):n?L"맞은 "+std::to_wstring(n)+L"명에게 입히기":std::wstring(L"맞은 무장이 없습니다"),HAct,ActPicAll,n && !now.making,false,SPrimary);
    return true;
}
static_assert(sizeof(sedit::Op)<=32,"Worn::op takes a copy");
// ---- 「안 쓰는 얼굴 치우기」. Whatever names a picture keeps it: this game, its 되돌리기, every scenario in the folder (the deleted ones too), the marks of the saves. One that cannot be read = nothing is moved.
struct Worn {   // the numbers and the tags that are named somewhere; one too many only keeps a picture
    std::set<uint32_t> numbers,tags;std::wstring unread;bool complete=false;   // complete: every file was read to the end; without it nothing may be moved
    void number(uint32_t n) {if(sedit::own_face_number(n))numbers.insert(n);}
    void op(sedit::Op o) {if(o.kind==sedit::OpKind::NumberTag)tags.insert(o.c);else if(o.kind!=sedit::OpKind::FaceBreath)sedit::each_number(o,[&](unsigned kind,uint32_t &v) {if(kind==sedit::NumberFace)number(v);});}   // not every value of 7000 and more: a map of 240000 edits has them all
    void ops(const std::vector<sedit::Op> &v) {for(const sedit::Op &o:v)op(o);}
    void bytes(const std::vector<uint8_t> &v) {for(size_t i=0;i+1<v.size();++i)number(static_cast<uint32_t>(v[i]|v[i+1]<<8));}   // whatever could be such a number
    void here() {   // the edit frame
        sedit::each_person(game_world(),[&](unsigned,uint8_t *p) {number(face_of(p));});for(unsigned i=1;i<=sedit::last_tactic();i=sedit::next_tactic(i)) {const sedit::TacticArt &a=sedit::tactic_arts()[i];number(a.cut);number(a.face);number(a.letter);}
        for(const int f:session::faces)if(f>=0)number(static_cast<uint32_t>(f));
        ops(edit::current.ops);
        for(const edit::Undo &u:edit::undo) {
            bytes(u.person_bytes);for(const auto &k:u.people)bytes(k.bytes);if(u.shot)bytes(u.shot->bytes);if(u.raw)bytes(u.raw->bytes);
            ops(u.all_ops);op(u.tail_prev);op(u.tail_key);op(u.move_prev);for(const auto &c:u.cells)op(c.prev);for(const auto &k:u.keyed)op(k.prev);
        }
        people::each_own_record([&](const uint8_t *r,size_t n) {bytes(std::vector<uint8_t>(r,r+n));});   // the officers he has registered in the game himself
        const share::Guard hold;for(const auto &f:share::art_files)for(const sedit::ArtPart &p:f.second.parts)tags.insert(p.tag);
    }
    template<class Read> bool each(const std::wstring &dir,const std::wstring &ending,const Read &read) {
        WIN32_FIND_DATAW fd{};HANDLE h=FindFirstFileW((dir+L"\\*"+ending).c_str(),&fd);if(h==INVALID_HANDLE_VALUE) {const DWORD e=GetLastError();if(e==ERROR_FILE_NOT_FOUND || e==ERROR_PATH_NOT_FOUND)return true;unread=dir.substr(dir.rfind(L'\\')+1);return false;}
        bool ok=true;do {if(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)continue;std::string t;if(!read_file(dir+L"\\"+fd.cFileName,t) || !read(t)) {unread=fd.cFileName;ok=false;}} while(ok && FindNextFileW(h,&fd));
        if(ok && GetLastError()!=ERROR_NO_MORE_FILES) {unread=dir.substr(dir.rfind(L'\\')+1);ok=false;}
        FindClose(h);return ok;
    }
    void files() {   // worker: 111 files of a real folder took 2 s (2026-12-27). Not library::parsed: that would push out what the list of scenarios keeps read
        const auto scenario=[&](const std::string &t) {
            sedit::Scenario s;if(!sedit::parse_scenario(t,s))return false;
            ops(s.edits.ops);for(unsigned i=0;i<sedit::HeaderFaces;++i) {if(s.faces[i]>=0)number(static_cast<uint32_t>(s.faces[i]));if(s.face_tags[i])tags.insert(s.face_tags[i]);}
            return true;};
        for(const wchar_t *sub:{L"",L"\\프리셋",L"\\삭제됨",L"\\프리셋\\삭제됨"})if(!each(share_folder()+sub,ShareExtension,scenario))return;
        complete=each(data_folder(L"saves"),L".mark",[&](const std::string &t) {sedit::EditSet s;if(!sedit::parse(t,s))return false;ops(s.ops);return true;});
    }
};
static std::vector<uint32_t> idle(Worn w) {   // the faces made here that nobody wears; w: what the files name
    share::look();w.here();std::vector<uint32_t> out;const share::Guard hold;
    for(const uint32_t n:w.numbers)if(const uint32_t t=share::shown(n))w.tags.insert(t);
    for(const auto &a:share::loose)if(a.second.part[1].size && !w.tags.count(a.first))out.push_back(a.first);
    return out;
}
static void sweep_sources(const std::wstring &dir) {   // what faces were made of (gamecheck1227-14): a picture goes when no face names it any more. A recipe that cannot be read = every picture stays. The caller holds share::Guard
    std::set<std::wstring> named,here;WIN32_FIND_DATAW fd{};const std::wstring made=share::made_folder();
    HANDLE h=FindFirstFileW((made+L"\\*.fit").c_str(),&fd);
    if(h!=INVALID_HANDLE_VALUE) {
        bool ok=true;do {std::string t;bool plain=false;std::vector<RecipeLine> v;ok=read_file(made+L"\\"+fd.cFileName,t) && recipe_lines(t,plain,v);for(const RecipeLine &l:v)named.insert(std::wstring(l.name.begin(),l.name.end())+L".png");} while(ok && FindNextFileW(h,&fd));
        ok=ok && GetLastError()==ERROR_NO_MORE_FILES;FindClose(h);if(!ok)return;
    } else if(GetLastError()!=ERROR_FILE_NOT_FOUND)return;
    h=FindFirstFileW((made+L"\\????????????????.png").c_str(),&fd);if(h==INVALID_HANDLE_VALUE)return;
    do {const std::wstring f=fd.cFileName;if(f.size()==20 && f.find_first_not_of(L"0123456789abcdef")==16 && !named.count(f))here.insert(f);} while(FindNextFileW(h,&fd));
    FindClose(h);for(const std::wstring &f:here)MoveFileExW((made+L"\\"+f).c_str(),(dir+L"\\"+f).c_str(),MOVEFILE_REPLACE_EXISTING);
}
constexpr unsigned TidyKey=0xFF000001u;static bool tidying;
#ifdef SEDIT_HARNESS
static bool harness_stop;   // the reading stops half way
#endif
static std::shared_ptr<Worn> filed;   // filed: of the first press; what changed since is in this game or its 되돌리기
static void tidy(ULONGLONG t) {
    if(tidying)return;
    const bool sure=filed && t<m.drop_armed && m.drop_for==TidyKey;m.drop_armed=0;m.drop_for=0;
    if(!sure) {
        tidying=true;filed.reset();++rev;session::say(L"시나리오와 세이브가 쓰는 얼굴을 확인하고 있습니다.");auto w=std::make_shared<Worn>();
        paste::later([w] {
#ifdef SEDIT_HARNESS
            if(harness_stop)throw 1;
#endif
            w->files();},[w] {
            tidying=false;++rev;if(!m.face_pick)return;
            if(!w->unread.empty()) {session::say(L"「"+w->unread+L"」을 읽지 못해서 치우지 않았습니다. 이 파일이 쓰는 얼굴을 알 수 없습니다.");return;}
            if(!w->complete) {session::say(L"시나리오와 세이브를 끝까지 읽지 못해서 치우지 않았습니다. 잠시 뒤에 다시 누르세요.");return;}
            const size_t n=idle(*w).size();if(!n) {session::say(L"안 쓰는 얼굴이 없습니다. 시나리오와 세이브가 쓰는 얼굴은 남깁니다.");return;}
            filed=w;m.drop_armed=ticked+6000;m.drop_for=TidyKey;session::say(L"아무도 안 쓰는 얼굴이 "+std::to_wstring(n)+L"장 있습니다. 한 번 더 누르면 치웁니다.");
        },true);
        return;
    }
    const std::vector<uint32_t> v=idle(*filed);filed.reset();
    const std::wstring dir=share::made_folder()+L"\\삭제됨";CreateDirectoryW(dir.c_str(),nullptr);unsigned moved=0;
    {const share::Guard hold;for(const uint32_t tag:v) {
        const auto a=share::loose.find(tag);if(a==share::loose.end())continue;
        bool ok=true;for(unsigned k=0;k<sedit::FaceParts;++k) {const std::wstring &f=a->second.file[k];ok=!f.empty() && MoveFileExW(f.c_str(),(dir+f.substr(f.rfind(L'\\'))).c_str(),MOVEFILE_REPLACE_EXISTING) && ok;}   // the large one first: without it nobody finds the others
        {const std::wstring f=recipe_path(tag);if(ok)MoveFileExW(f.c_str(),(dir+f.substr(f.rfind(L'\\'))).c_str(),MOVEFILE_REPLACE_EXISTING);}
        moved+=ok;const auto b=share::arts.find(tag);if(b!=share::arts.end() && b->second.loose)share::arts.erase(b);share::loose.erase(a);}
     sweep_sources(dir);}
    share::look();++rev;editor_log("scenario_editor_pictures_tidied",static_cast<unsigned>(v.size()),moved);
    session::say(L"안 쓰는 얼굴 "+std::to_wstring(moved)+L"장을 치웠습니다. 파일은 made\\삭제됨 폴더에 남아 있습니다.");
}
}
