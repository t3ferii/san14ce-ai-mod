// audit1226-31: a picture of the player's becomes a face, a cut-in or the writing of a tactic without leaving the editor (user 2026-12-26 「손쉽게 만들게 하고싶어」): Ctrl+V or a press on a
// file, a golden frame over the face, one button. Everything heavy is done by the worker of scenario_editor_paste.inl; the files are written and the number is taken only by 「정하기」.
// What is made here goes the way of every other picture afterwards (number, 되돌리기, .s14art). Included by scenario_editor_people_pages.inl.
// gamecheck1227-14 (user 2026-12-27 「큰그림 작은그림 그림별로 선택가능하게하고 한번 골라도 또 수정가능하게」): each of the three sizes may have a frame and a picture of its own (Shape), and what a
// face was made of stays beside it (keep_recipe), so again() opens it as it was left. Fitting it again makes a new face with a new number: the old one is named by 되돌리기, saves and scenarios.
namespace photo {
enum Step:unsigned {None=0,Files,Fit,Show,Many};   // m.pic: choosing a file for a face; the frame over the face; one look at the picture of a tactic; files for several officers
static const art::Image &picture(const paste::Photo &p,bool keyed) {return keyed && p.keyed.w?p.keyed:p.whole;}
static bool empty_of(const paste::Photo &p,bool keyed) {return keyed && p.keyed.w?p.keyed_hole:p.hole;}
struct Slot {std::shared_ptr<const paste::Photo> photo;art::FaceFrame frame;bool keyed=false,own=false;};   // own: this size does not go by the frame of the three
struct Shape {   // what a face is made of. Everything that makes one goes through images_of / files_of
    Slot all,size[art::FaceSizes];bool plain=false;std::shared_ptr<const std::string> kept[art::FaceSizes];breath::Curve line;bool curved=false,still=false;   // breath1229: line = the curves he drew (curved), else they go by the frames (curve_now); still = it does not breathe. plain: the small one keeps its background. kept: the file the face has now; it stays byte for byte until something of that size is changed
    const Slot &of(unsigned k) const {return size[k].own?size[k]:all;}
    Slot seen(unsigned k) const {   // its picture and the box it shows, whoever says it
        if(size[k].own)return size[k];
        Slot s=all;if(s.photo)s.frame=art::frame_of(k,s.photo->whole.w,s.photo->whole.h,empty_of(*s.photo,s.keyed),s.frame);
        return s;
    }
    bool untouched() const {return kept[0] && kept[1] && kept[2];}
    template<class F> void change(const F &by) {
        Slot was[art::FaceSizes];for(unsigned k=0;k<art::FaceSizes;++k)was[k]=seen(k);
        const bool ground=plain;by(*this);if(!of(2).keyed)plain=false;
        for(unsigned k=0;k<art::FaceSizes;++k) {const Slot t=seen(k);if(t.photo!=was[k].photo || t.keyed!=was[k].keyed || t.frame.cx!=was[k].frame.cx || t.frame.cy!=was[k].frame.cy || t.frame.side!=was[k].frame.side || (k==2 && plain!=ground))kept[k].reset();}
    }
};
static Slot slot_of(std::shared_ptr<const paste::Photo> p) {Slot s;s.photo=std::move(p);s.frame=s.photo->frame;s.keyed=s.photo->light && s.photo->keyed.w;return s;}
static art::FaceImages images_of(const Shape &f,bool look) {   // worker. look: a kept one as it is; else it stays empty
    art::FaceImages o,all;bool drawn=false;
    for(unsigned k=0;k<art::FaceSizes;++k) {
        if(f.kept[k]) {std::vector<uint8_t> g;if(look && face_files::unpack_zp1(reinterpret_cast<const uint8_t *>(f.kept[k]->data()),f.kept[k]->size(),g))art::read_page(g.data(),g.size(),0,o.part[k]);continue;}
        const Slot &s=f.of(k);if(!s.photo)return {};
        const art::Image *under=f.plain?&s.photo->whole:nullptr;
        if(s.own) {o.part[k]=art::face_image(k,picture(*s.photo,s.keyed),s.frame,under);continue;}
        if(!drawn) {drawn=true;all=art::face_images(picture(*s.photo,s.keyed),s.frame,under);}
        o.part[k]=std::move(all.part[k]);
    }
    return o;
}
static breath::Curve curve_now(const Shape &f) {   // of the face as it is made now
    breath::Curve c=breath::first_curve();const Slot small_=f.seen(2),middle=f.seen(1);
    if(f.curved && breath::good(f.line))c=f.line;else if(!f.kept[1] && small_.photo && small_.photo==middle.photo)c=breath::curve_for(small_.frame,middle.frame);
    c.on=!f.still;return c;
}
static art::FaceFiles files_of(const Shape &f) {art::FaceFiles z=art::face_parts(images_of(f,false));for(unsigned k=0;k<art::FaceSizes;++k)if(f.kept[k])z.part[k]=*f.kept[k];return z;}
struct State {
    unsigned about=0,size=0;Shape shape;bool again=false,bare=false,writing=false,making=false,held=false;int item=-1;   // size: 0 = the three together, else the one that is being fitted. again: a face he has already; bare: nothing is known of what it was made of. item: a row of the several (scenario_editor_picture_many.inl)
    art::Image shown[4];double x=0,y=0,k=0,dx=0,dy=0;std::vector<std::pair<unsigned,Shape>> steps;unsigned marked=0;bool airing=false,tinted=false,had=false;breath::Curve first;std::shared_ptr<const art::Image> middle;   // large, middle, small, head; where the picture stands in the panel; airing.. (breath1229): the page of the breathing, had / first = what the scenario said of the face he has, middle = what the game shows of the middle one; from the cursor to the middle of the frame while it is dragged
};
static State now;static unsigned gesture=1;static volatile LONG drawing;static unsigned turn;   // drawing: the pictures of the latest frame count; turn: a late answer of the worker is for nobody
static unsigned open_board() {return m.tab==TabFormation && (m.form_over==OvMark || m.form_over==OvFiles)?about_of(AbFormation,m.formation):m.face_pick && m.person>0?about_of(AbPerson,static_cast<unsigned>(m.person)):m.look_pick && m.tactic?about_of(AbTactic,m.tactic):0u;}
constexpr unsigned Windows=10;static void stage_dress(const art::FaceImages &i,art::Image (&out)[Windows]);static void stage_take(art::Image (&got)[Windows]);static bool view_on();static void big_open(int n);static int big=-1;   // scenario_editor_face_view.inl: nine windows of the game, and one of them large
static void air_drop();static bool air_act(unsigned code);   // scenario_editor_breath_view.inl
static ULONGLONG ticked;static void batch_drop();static void batch_tick();static void open_files(unsigned about,const std::vector<std::wstring> &paths);static void open_many(unsigned about,const std::vector<unsigned> &places);static void back_to_many();static void keep_frame();
static void dress_all(unsigned about);static bool many_page();static void tidy(ULONGLONG t);   // scenario_editor_picture_many.inl
static void close() {batch_drop();m.pic=None;big=-1;now=State{};air_drop();++turn;InterlockedIncrement(&drawing);++rev;}
static bool files_shown() {return m.pic==Files || (m.pic==None && m.tab==TabFormation && m.form_over==OvFiles) || (m.pic==None && m.look_pick && (m.look_part==LookCutFile || m.look_part==LookLetterFile));}
static void tick(ULONGLONG t) {   // once a frame
    if(m.pic?now.about!=open_board():now.shape.all.photo!=nullptr)close();   // another officer or tactic, another page
    ticked=t;if(files_shown() || view_on())paste::look(t);paste::answers();batch_tick();if(paste::news) {paste::news=false;++rev;}
}
// ---- what it will look like
static art::Image round_head(const art::Image &low) {   // as our lists show it: the middle of the small one (face_files::head_from_g1t)
    art::Image o=art::cut(low,64,0,384,384,112,112);
    for(unsigned y=0;y<o.h;++y)for(unsigned x=0;x<o.w;++x) {const double d=std::hypot(x+.5-56,y+.5-56);if(d>55)o.at(x,y)[3]=d<56?static_cast<uint8_t>(255*(56-d)):0;}
    return o;
}
static void draw_again() {
    const LONG serial=InterlockedIncrement(&drawing);const Shape f=now.shape;if(!f.all.photo)return;
    const bool writing=now.writing,face=now.about>>24==AbPerson;const bool formation=now.about>>24==AbFormation;const size_t letters=now.about>>24==AbTactic?sedit::tactic_name(game_world(),now.about&0xFFFFFFu).size():0u;
    auto out=std::make_shared<std::vector<art::Image>>();struct Tiles {art::Image px[Windows];};auto tiles=std::make_shared<Tiles>();const bool windows=face && new_ui,airing=face && now.airing;auto middle=std::make_shared<art::Image>();
    paste::later([=] {
        if(InterlockedCompareExchange(&drawing,0,0)!=serial)return;
        const art::Image &m0=picture(*f.all.photo,f.all.keyed);std::vector<art::Image> v(4);
        if(face) {
            const art::FaceImages i=images_of(f,true);if(!i.part[0].w || !i.part[1].w || !i.part[2].w)return;
            v[0]=art::cut(i.part[0],art::LargeLeft,art::LargeTop,art::LargeWide,art::LargeHigh,296,387);v[1]=art::cut(i.part[1],art::MiddleLeft,0,art::MiddleWide,art::MiddleHigh,144,212);v[2]=art::cut(i.part[2],0,0,art::FaceSmallWide,art::FaceSmall,144,152);v[3]=round_head(i.part[2]);
            if(windows)stage_dress(i,tiles->px);
            if(airing)*middle=art::cut(i.part[1],0,0,breath::Wide,breath::High,breath::Wide,breath::High);
        } else if(formation) {   // what was given, and what the game shows of it
            v[0]=art::fitted(m0,416,416,416,true);form_art::Cover c;if(form_art::cover_of(m0,c))for(unsigned k=0;k<2;++k) {
                const unsigned n=k?form_art::Small:form_art::Big;art::Image &i=v[k+1];i.size(n,n);
                for(unsigned at=0;at<n*n;++at) {uint8_t *q=&i.px[at*4];const uint8_t grey=k?c.small_[at*2]:255;q[0]=q[1]=q[2]=grey;q[3]=k?c.small_[at*2+1]:c.big[at];}
            }
        } else v[0]=writing?art::scaled(art::writing_look(m0,letters),864,216):art::fitted(m0,864,864,864,true);
        *out=std::move(v);
    },[=] {
        if(InterlockedCompareExchange(&drawing,0,0)!=serial || out->size()!=4)return;
        for(unsigned k=0;k<4;++k)now.shown[k]=std::move((*out)[k]);
        if(windows)stage_take(tiles->px);
        if(middle->w)now.middle=middle;
        paste::news=true;
    },true);
}
static const wchar_t *const size_name[4]={L"세 장 함께",L"큰 그림",L"중간 그림",L"작은 그림"};
static void begin(unsigned about,std::shared_ptr<const paste::Photo> p,bool writing) {
    const bool again=now.again && now.about==about,had=again && now.had;const breath::Curve first=now.first;now=State{};now.about=about;now.again=again;now.had=had;if(had) {now.first=first;now.shape.still=!first.on;}
    now.shape.all=slot_of(std::move(p));now.writing=writing;m.pic=about>>24==AbPerson?Fit:Show;++rev;draw_again();const Slot &s=now.shape.all;
    session::say(s.photo->faint?L"그림이 작아서 흐리게 나옵니다. 그래도 만들 수 있습니다.":s.keyed?L"그림의 밝은 배경을 지웠습니다. 그대로 두려면 「배경색 지우기」를 끄세요.":new_ui && !writing && m.pic==Fit?L"그림을 읽었습니다. 마음에 들면 오른쪽 위의 「이 얼굴로 하기」를 누르세요.":L"그림을 읽었습니다. 마음에 들면 아래의 「정하기」 단추를 누르세요.");
}
static void mark() {now.steps.emplace_back(now.size,now.shape);if(now.steps.size()>40)now.steps.erase(now.steps.begin());}   // before a change: 되돌리기 goes back to here
static void put(std::shared_ptr<const paste::Photo> p) {   // another picture while a face is being fitted: for the one size that is open, or for all three
    mark();if(!now.size) {auto steps=std::move(now.steps);begin(now.about,std::move(p),false);now.steps=std::move(steps);return;}
    const unsigned k=now.size-1;Slot s=slot_of(std::move(p));s.own=true;s.frame=art::frame_of(k,s.photo->whole.w,s.photo->whole.h,empty_of(*s.photo,s.keyed),s.frame);
    now.shape.change([&](Shape &f) {f.size[k]=s;});m.pic=Fit;++rev;draw_again();session::say(std::wstring(L"「")+size_name[now.size]+L"」만 새 그림으로 바꿨습니다. 다른 두 그림은 그대로입니다."+(s.photo->faint?L" 그림이 작아서 흐리게 나옵니다.":L""));
}
static void taken(unsigned about,unsigned why,std::shared_ptr<const paste::Photo> p) {
    if(why!=paste::WhyGood || !p) {session::say(paste::word(why));return;}
    if(about>>24==AbPerson) {if(now.about==about && now.shape.all.photo)put(std::move(p));else begin(about,std::move(p),false);return;}
    if(about>>24==AbFormation) {m.form_over=OvFiles;begin(about,std::move(p),false);return;}   // edui1228-6
    // a tactic: on the page with both its shape says what it is for
    const bool wide=p->whole.w>=p->whole.h*3,words=m.look_part==LookLetterTactic || m.look_part==LookLetterShared || m.look_part==LookLetterFile;
    if(words && !wide) {session::say(L"이 그림은 컷인으로 보입니다. 글씨로 쓰려면 가로로 긴 그림이 필요합니다.");return;}
    begin(about,std::move(p),words || (wide && !m.look_part));
}
static void paste_now(unsigned about) {
    if(!about || about!=open_board() || now.making)return;
    if(now.item>=0) {session::say(L"여기서는 이 파일의 틀만 맞춥니다. 다른 그림은 얼굴을 입힌 뒤 「다시 맞추기」에서 넣으세요.");return;}
    const unsigned mine=++turn;session::say(L"복사한 그림을 읽고 있습니다.");auto t=std::make_shared<paste::Taken>();
    paste::later([t] {paste::take(*t);},[t,about,mine] {
        if(mine!=turn || about!=open_board())return;
        if(!t->files.empty()) {if(about>>24==AbPerson && !now.shape.all.photo)open_files(about,t->files);else session::say(L"그림을 한 장만 복사하세요.");return;}
        taken(about,t->why,t->photo);
    },true);
}
static void file_pressed(unsigned about,unsigned place) {   // a file for a face
    if(place>=paste::places.size() || about!=open_board() || now.making)return;   // review1228: a new turn would leave the face that is being made without its answer
    const unsigned mine=++turn;const std::wstring path=paste::places[place];session::say(L"「"+paste::name_of(path)+L"」을 읽고 있습니다.");auto one=std::make_shared<paste::Photo>();auto why=std::make_shared<unsigned>(paste::WhyBad);
    paste::later([one,why,path] {*why=paste::photo_from(path,*one);},[one,why,about,mine] {if(mine==turn && about==open_board())taken(about,*why,one);},true);
}
// ---- the frame
static Slot edited() {return now.size?now.shape.seen(now.size-1):now.shape.all;}
static double ratio() {return art::fit_ratio(now.size?now.size-1:2);}
static void set(const Slot &s) {if(now.marked!=gesture) {now.marked=gesture;mark();}now.shape.change([&](Shape &f) {if(now.size) {f.size[now.size-1]=s;f.size[now.size-1].own=true;}else f.all=s;});++rev;draw_again();}
static void keep_in(Slot &s) {   // the large and the middle one stay inside a picture that has a background: its edge would stand in the face as a line. The small one has the sky behind it
    const double w=s.photo->whole.w,h=s.photo->whole.h,least=std::min(w,h),r=ratio();art::FaceFrame &f=s.frame;const bool bound=(now.size==1 || now.size==2) && !empty_of(*s.photo,s.keyed);
    const double most=bound?std::min(h,w/r):std::max(w,h)*1.2;f.side=std::min(most,std::max(std::max(16.0,least*.06),f.side));
    const double u=bound?f.side*r/2:0,v=bound?f.side/2:0;f.cx=std::max(u,std::min(w-u,f.cx));f.cy=std::max(v,std::min(h-v,f.cy));
}
static bool resize(double by) {   // false = it was at its end
    if(!now.shape.all.photo || m.pic!=Fit)return false;
    Slot s=edited();const double was=s.frame.side;s.frame.side*=by;keep_in(s);if(std::fabs(s.frame.side-was)<.01)return false;
    set(s);return true;
}
static void undo() {   // of what was done on this page
    if(m.pic!=Fit || now.making)return;
    if(now.steps.empty()) {session::say(L"이 화면에서 바꾼 것이 없습니다.");return;}
    now.size=now.steps.back().first;now.shape=now.steps.back().second;now.steps.pop_back();now.marked=0;++rev;draw_again();session::say(L"바로 전으로 되돌렸습니다.");
}
static void to(double x,double y) {   // the middle of the frame to that place of the panel
    if(!now.shape.all.photo || now.k<=0)return;
    Slot s=edited();const art::FaceFrame was=s.frame;s.frame.cx=(x-now.x)/now.k;s.frame.cy=(y-now.y)/now.k;keep_in(s);
    if(std::fabs(s.frame.cx-was.cx)<.01 && std::fabs(s.frame.cy-was.cy)<.01)return;
    set(s);
}
static void follow(double x,double y) {to(x+now.dx,y+now.dy);}
static void grab(double x,double y) {   // inside the frame it goes along; beside it the frame comes to the cursor first
    if(!now.shape.all.photo || now.k<=0 || m.pic!=Fit)return;
    const art::FaceFrame f=edited().frame;const double fx=now.x+f.cx*now.k,fy=now.y+f.cy*now.k,half=f.side*now.k/2;now.dx=fx-x;now.dy=fy-y;
    if(std::fabs(now.dx)>half*ratio() || std::fabs(now.dy)>half) {now.dx=now.dy=0;to(x,y);}
}
// ---- what a face was made of: made\<tag>.fit, words and whole numbers (thousandths of a pixel), and the pictures it names. No name of a file of the player's is in it.
static std::wstring recipe_path(uint32_t tag) {wchar_t name[24];swprintf_s(name,L"\\%08x.fit",tag);return share::made_folder()+name;}
static void keep_recipe(uint32_t number,const Shape &f) {   // worker. Without it the face can still be fitted again, out of its own large one
    const uint32_t tag=share::shown(number);if(!tag)return;
    std::string t="s14fit 1 "+std::to_string(f.plain?1:0)+"\n";std::vector<paste::Source> list;std::map<const paste::Photo *,size_t> had;
    for(unsigned k=0;k<=art::FaceSizes;++k) {
        const Slot &s=k?f.size[k-1]:f.all;if(k && !s.own)continue;
        if(!had.count(s.photo.get())) {had[s.photo.get()]=list.size();list.push_back(paste::source_of(*s.photo));}
        const paste::Source &from=list[had[s.photo.get()]];if(from.name.empty()) {editor_log("scenario_editor_picture_unkept",tag,k);return;}
        t+=std::to_string(k)+" "+from.name;for(const double v:{s.frame.cx,s.frame.cy,s.frame.side})t+=" "+std::to_string(static_cast<long long>(std::floor(v*from.by*1000+.5)));
        t+=s.keyed?" 1\n":" 0\n";
    }
    const share::Guard hold;   // the clearing away looks at both together
    bool ok=true;for(const paste::Source &s:list)if(!s.png.empty() && GetFileAttributesW(paste::source_path(s.name).c_str())==INVALID_FILE_ATTRIBUTES)ok=write_file(paste::source_path(s.name),s.png) && ok;
    if(!ok || !write_file(recipe_path(tag),t))editor_log("scenario_editor_picture_unkept",tag,9);
}
struct RecipeLine {unsigned size;std::string name;art::FaceFrame frame;bool keyed;};
static bool recipe_lines(const std::string &t,bool &plain,std::vector<RecipeLine> &out) {
    std::istringstream in(t);std::string head;unsigned version=0,ground=0;out.clear();if(!(in>>head>>version>>ground) || head!="s14fit" || version!=1 || ground>1)return false;
    plain=ground!=0;RecipeLine l{};long long v[3]={};unsigned keyed=0;
    while(in>>l.size) {
        if(!(in>>l.name>>v[0]>>v[1]>>v[2]>>keyed) || l.size!=(out.empty()?0u:std::max(out.back().size+1,l.size)) || l.size>art::FaceSizes || !paste::source_name(l.name) || keyed>1)return false;
        for(const long long n:v)if(n<-100000000 || n>100000000)return false;
        l.frame={v[0]/1000.0,v[1]/1000.0,v[2]/1000.0};l.keyed=keyed!=0;if(l.frame.side<4)return false;
        out.push_back(l);
    }
    return in.eof() && !out.empty();
}
static bool read_recipe(uint32_t tag,Shape &f) {   // worker; false = there is none, or a picture it names is gone: f stays as it was
    std::string t;std::vector<RecipeLine> lines;bool plain=false;if(!tag || !read_file(recipe_path(tag),t) || !recipe_lines(t,plain,lines))return false;
    Shape got;std::map<std::string,std::shared_ptr<const paste::Photo>> had;
    for(const RecipeLine &l:lines) {
        std::shared_ptr<const paste::Photo> &p=had[l.name];
        if(!p) {auto one=std::make_shared<paste::Photo>();if(paste::photo_from(paste::source_path(l.name),*one,paste::KeepMost)!=paste::WhyGood)return false;one->stored=l.name;p=std::move(one);}
        Slot s;s.photo=p;s.frame=l.frame;s.keyed=l.keyed && p->keyed.w;s.own=l.size!=0;(l.size?got.size[l.size-1]:got.all)=s;
    }
    for(unsigned k=0;k<art::FaceSizes;++k)got.kept[k]=f.kept[k];
    got.plain=plain && got.of(2).keyed;f=std::move(got);return true;
}
// ---- 「다시 맞추기」: size 0 = the three together, 1..3 = the large, the middle or the small one. For any page that shows an officer.
static bool can_again(unsigned face,std::wstring &why) {
    if(!sedit::own_face_number(face)) {why=L"게임에 든 얼굴은 다시 맞출 수 없습니다. 「얼굴 고르기」에서 새 얼굴을 만들면 언제든 다시 맞출 수 있습니다.";return false;}
    if(!share::tag_of(face)) {why=L"이 얼굴의 그림 파일이 이 컴퓨터에 없습니다.";return false;}
    return true;
}
static bool own_shape(unsigned face,Shape &f,bool &bare) {   // worker: the face as it is now, and what it was made of
    for(unsigned k=0;k<art::FaceSizes;++k) {
        std::string z;const uint32_t ours=share::shown(face);if(ours?!share::art_bytes(ours,k,z) && !read_file(share::file_of(ours,k),z):!read_file(share::own_file(face,k),z))z.clear();
        if(!z.empty() && share::picture_ok(z,k))f.kept[k]=std::make_shared<const std::string>(std::move(z));
    }
    bare=false;if(read_recipe(share::tag_of(face),f))return true;
    if(!f.kept[0])return false;
    bare=true;const art::Image large=images_of(f,true).part[0];auto p=std::make_shared<paste::Photo>();if(large.w!=art::FaceSide || large.h!=art::FaceSide)return false;
    p->whole=art::cut(large,art::LargeLeft,art::LargeTop,art::LargeWide,art::LargeHigh,art::LargeWide,art::LargeHigh);p->size[0]=art::LargeWide;p->size[1]=art::LargeHigh;paste::prepare(*p);
    f.all=slot_of(std::move(p));f.all.keyed=false;return true;
}
static void again(unsigned about,unsigned size) {
    const unsigned n=target(about,AbPerson);uint8_t *o=n?sedit::person_num(game_world(),n):nullptr;if(!o || size>art::FaceSizes || now.making)return;
    const unsigned face=face_of(o);std::wstring why;if(!can_again(face,why)) {session::say(why);return;}
    const unsigned mine=++turn;struct Opened {Shape shape;bool good=false,bare=false;};auto got=std::make_shared<Opened>();session::say(L"얼굴을 열고 있습니다.");
    paste::later([=] {got->good=own_shape(face,got->shape,got->bare);},[=] {
        if(mine!=turn || m.person<=0 || about!=about_of(AbPerson,static_cast<unsigned>(m.person)))return;
        if(!got->good) {session::say(L"이 얼굴의 그림을 읽지 못했습니다.");return;}
        batch_drop();m.face_pick=true;now=State{};now.about=about;now.size=size;now.again=true;now.bare=got->bare;now.shape=std::move(got->shape);
        now.had=breathing::curve_of(face,now.first);now.shape.still=!now.first.on;if(now.had) {now.shape.line=now.first;now.shape.curved=true;}
        m.pic=Fit;++rev;draw_again();editor_log("scenario_editor_picture_again",about,(now.bare?16u:0u)|size);
        session::say(now.bare?L"지금 얼굴을 열었습니다. 고칠 그림을 누르세요.":L"맞춰 둔 대로 열었습니다. 고칠 그림을 누르세요.");
    },true);
}
// ---- 「정하기」
static void breathe_too(const std::vector<sedit::Op> &ops) {if(!ops.empty() && live_keyed(ops,{})) {edit::undo.back().joined=true;--edit::dirty;}}   // breath1229: with the face that was just put on: one 되돌리기
struct Made {uint32_t number=0;unsigned count=0;std::wstring why=L"그림을 만들지 못했습니다.";};
static void decide(unsigned about) {
    if(!now.shape.all.photo || now.making || now.about!=about || about!=open_board())return;
    if(now.item>=0) {keep_frame();return;}
    if(now.again && now.shape.untouched()) if(uint8_t *o=sedit::person_num(game_world(),about&0xFFFFFFu)) {   // breath1229: the pictures are as they were, so the face keeps its number
        const breath::Curve c=curve_now(now.shape);const std::vector<sedit::Op> ops=!now.had && !c.on?std::vector<sedit::Op>():breathing::news(face_of(o),c);
        if(!ops.empty()) {
            const std::wstring who=person_name_of(o);const bool done=live_keyed(ops,{});close();m.face_pick=false;
            session::say(!done?L"이 값은 바꿀 수 없습니다.":!c.on?L"「"+who+L"」의 얼굴에서 숨쉬기를 없앴습니다.":breathing::works()?L"「"+who+L"」의 얼굴이 숨을 쉽니다. 시나리오를 저장하면 함께 저장됩니다.":std::wstring(L"숨쉬기를 적었지만 이 게임에서는 움직이지 않습니다. 다른 모드가 같은 자리를 쓰고 있을 수 있습니다."));return;
        }
    }
    if(now.again && now.shape.untouched()) {close();m.face_pick=false;session::say(L"바꾼 것이 없어서 얼굴을 그대로 두었습니다.");return;}
    now.making=true;++rev;const unsigned mine=turn;const Shape f=now.shape;const bool again=now.again,writing=now.writing,face=about>>24==AbPerson;const size_t letters=about>>24==AbTactic?sedit::tactic_name(game_world(),about&0xFFFFFFu).size():0u;
    auto out=std::make_shared<Made>();
    paste::later([=] {
        const art::Image &m0=picture(*f.all.photo,f.all.keyed);
        if(face) {const art::FaceFiles z=files_of(f);if(z.good())out->number=share::keep_made(z.part[0],z.part[2],z.part[1],&out->why);if(out->number)keep_recipe(out->number,f);out->count=share::numbers_used();return;}
        const art::Parts z=writing?art::writing_parts(m0,letters):art::cut_parts(m0);if(z.good())out->number=share::keep_made(z.large,z.small_,std::string(),&out->why);
        out->count=share::numbers_used();
    },[=] {
        if(mine!=turn || about!=open_board() || now.about!=about)return;   // he went on to something else: the picture stays among those to choose
        now.making=false;++rev;editor_log("scenario_editor_picture_made",about,out->number);
        if(!out->number) {session::say(out->why.empty()?std::wstring(L"그림을 만들지 못했습니다."):out->why);return;}
        const unsigned id=about&0xFFFFFFu;const std::wstring count=L" (추가 그림 "+std::to_wstring(out->count)+L"/1000)";
        if(face) {
            uint8_t *o=sedit::person_num(game_world(),id);const std::wstring who=o?person_name_of(o):std::wstring(L"이 무장");
            if(!live_person_field(id,sedit::FieldFace,out->number,true)) {session::say(L"이 값은 바꿀 수 없습니다.");return;}
            {const breath::Curve c=curve_now(f);if(c.on || breathing::curve_of(out->number,now.first))breathe_too(breathing::news(out->number,c));}
            close();m.face_pick=false;session::say(again?L"「"+who+L"」의 얼굴을 다시 맞췄습니다. 「되돌리기」를 누르면 바로 전 얼굴로 돌아갑니다."+count:L"얼굴을 만들어 「"+who+L"」에게 입혔습니다. 「다시 맞추기」로 언제든 고칩니다."+count);return;
        }
        if(about>>24==AbFormation) {   // edui1228-6
            close();m.form_over=OvNone;
            if(live_keyed({sedit::Op{sedit::OpKind::FormBase,id,sedit::FormBaseMark,out->number}},{}))session::say(L"「"+sedit::ship_text_now(game_world(),id,sedit::TextShipName)+L"」의 그림을 넣었습니다. 시나리오를 저장하면 공유 파일에 함께 들어갑니다."+count);else session::say(L"이 값은 바꿀 수 없습니다.");
            return;
        }
        close();m.look_part=0;if(writing)set_tactic_art(id,{{sedit::TacticFieldLetter,out->number}});else set_tactic_art(id,{{sedit::TacticFieldCutFace,out->number}});
        session::say((writing?std::wstring(L"글씨를 넣었습니다."):std::wstring(L"컷인 그림을 넣었습니다."))+L" 시나리오를 저장하면 공유 파일에 함께 들어갑니다."+count);
    },true);
}
// ---- pages
static void draw_part(const art::Image &i,double x,double y,double w,double h) {
    using namespace gfx;fill(x,y,w,h,tone::Strip);
    if(i.w)blit(i.px.data(),static_cast<int>(i.w),static_cast<int>(i.h),x,y,w,h);else text(x,y,w,h,L"…",FSmall,tone::Muted,DT_CENTER);
    frame(x,y,w,h,tone::GoldDim);
}
static void key_button(double x,double y,double w,double h=30) {
    const Slot s=edited();const Why why(s.photo->hole?L"이 그림은 배경이 이미 비어 있습니다.":L"배경이 한 가지 색이 아니라서 지울 수 없습니다. 배경이 투명한 PNG를 쓰세요.");
    button(x,y,w,h,L"배경색 지우기",HAct,ActPicKey,s.photo->keyed.w!=0,s.keyed,SPlain,gfx::FSmall);
}
static void size_part(unsigned k,double x,double y,double w,double h,const wchar_t *word,double below) {   // one of the three; a press opens it
    draw_part(now.shown[k],x,y,w,h);const bool sel=now.size==k+1;if(sel || hovering(HAct,ActPicSize0+k+1))gfx::frame(x-1,y-1,w+2,h+2,sel?tone::Accent:tone::Gold,2);
    hot(x,y,w,h,HAct,ActPicSize0+k+1);gfx::text(x-6,y+h+below,w+12,20,std::wstring(word)+(now.shape.size[k].own?L" · 따로":L""),gfx::FTiny,sel?tone::Text:tone::Muted,DT_CENTER);
}
static std::wstring fit_word() {   // what the frame does now
    const std::wstring drag=L"끌면 옮기고 휠로 크기를 바꿉니다.",name=size_name[now.size];
    if(now.bare && (now.size?now.shape.kept[now.size-1]!=nullptr:now.shape.untouched()))return L"지금 얼굴을 그대로 보여 줍니다. 틀을 움직이면 큰 그림에서 새로 잘라 냅니다.\n아래 단추로 다른 그림 파일을 넣어도 됩니다.";
    if(now.size)return L"금색 틀 안이 "+name+L"이 됩니다. "+drag+L"\n다른 두 그림은 바뀌지 않습니다.";
    std::wstring own;for(unsigned k=0;k<art::FaceSizes;++k)if(now.shape.size[k].own)own+=(own.empty()?L"":L"·")+std::wstring(k==0?L"큰":k==1?L"중간":L"작은");
    return L"금색 틀을 얼굴에 맞추세요. "+drag+(own.empty()?std::wstring(L"\n그림을 하나씩 따로 맞추려면 위의 이름이나 오른쪽 그림을 누르세요."):L"\n따로 맞춘 "+own+L" 그림은 이 틀을 따르지 않습니다.");
}
static void fit_page(const std::wstring &who) {   // a face
    using namespace gfx;const Slot at=edited();const paste::Photo &p=*at.photo;
    fit_text(24,194,344,30,who+(now.again?L" · 얼굴 다시 맞추기":L" · 얼굴 맞추기"),FHead,tone::Title,DT_LEFT);button(376,194,80,30,L"취소",HAct,ActPicCancel);
    for(unsigned k=0;k<=art::FaceSizes;++k)button(24+109.0*k,228,105,30,size_name[k],HAct,ActPicSize0+k,true,now.size==k,SPlain,FSmall);
    para(24,262,432,40,fit_word(),FTiny,tone::Muted);
    constexpr double Px=24,Py=304,Pw=272,Ph=360;fill(Px,Py,Pw,Ph,tone::Strip);
    const art::Image &v=at.keyed && p.view_keyed.w?p.view_keyed:p.view;const double k=std::min((Pw-4)/p.whole.w,(Ph-4)/p.whole.h),w=p.whole.w*k,h=p.whole.h*k,x=Px+(Pw-w)/2,y=Py+(Ph-h)/2;
    blit(v.px.data(),static_cast<int>(v.w),static_cast<int>(v.h),x,y,w,h);now.x=x+ox;now.y=y+oy;now.k=k;
    {   // the frame, cut off where the box ends
        const double fh=at.frame.side*k,fw=fh*ratio(),l=std::max(Px+2,x+at.frame.cx*k-fw/2),t=std::max(Py+2,y+at.frame.cy*k-fh/2),r=std::min(Px+Pw-2,x+at.frame.cx*k+fw/2),b=std::min(Py+Ph-2,y+at.frame.cy*k+fh/2);
        if(r-l>4 && b-t>4) {frame(l-1,t-1,r-l+2,b-t+2,tone::Ink);frame(l,t,r-l,b-t,m.slide==SlidePhoto || hovering(HPhoto,0)?tone::Title:tone::Accent,2);if(r-l>10 && b-t>10)frame(l+2,t+2,r-l-4,b-t-4,tone::Ink);}
    }
    frame(Px,Py,Pw,Ph,tone::GoldDim);hot(Px,Py,Pw,Ph,HPhoto,0);
    size_part(0,318,304,128,167,L"큰 그림",1);size_part(1,308,498,72,106,L"중간",1);size_part(2,384,498,72,76,L"작은",1);
    if(now.shown[3].w)blit(now.shown[3].px.data(),112,112,394,598,48,48);
    text(384,646,72,20,L"목록",FTiny,tone::Muted,DT_CENTER);
    button(24,672,86,30,L"틀 크게",HAct,ActPicLarger,true,false,SPlain,FSmall);button(117,672,86,30,L"틀 작게",HAct,ActPicSmaller,true,false,SPlain,FSmall);
    {const Why why(L"이 그림은 이미 「세 장 함께」의 그림과 틀을 따릅니다.");button(210,672,86,30,now.size?L"함께 맞춤":L"자동 맞춤",HAct,ActPicAuto,!now.size || at.own,false,SPlain,FSmall);}
    key_button(308,672,148);
    text(24,710,120,30,L"작은 그림의 배경",FSmall,tone::Muted);
    {const Slot &low=now.shape.of(2);const Why why(low.photo->hole?L"이 그림에는 살릴 배경이 없습니다.":L"배경색을 지웠을 때만 고를 수 있습니다. 지금은 그림 그대로 나옵니다.");const bool can=low.keyed && low.photo->keyed.w;
     button(150,710,146,30,L"하늘",HAct,ActPicSky,can,can && !now.shape.plain,SPlain,FSmall);button(308,710,148,30,L"그림 그대로",HAct,ActPicPlain,can,can && now.shape.plain,SPlain,FSmall);}
    para(24,748,432,58,now.item>=0?L"큰 그림은 전법·일기토, 중간은 무장 정보·대화, 작은 그림은 목록·깃발에 나옵니다.\n맞춘 틀은 목록에 남습니다. 얼굴은 목록의 아래 단추로 모두 함께 입힙니다.":L"큰 그림은 전법·일기토, 중간은 무장 정보·대화, 작은 그림은 목록·깃발에 나옵니다.\n정한 뒤에도 「다시 맞추기」로 고칩니다. 「되돌리기」로 전 얼굴을 되찾습니다.",FTiny,tone::Muted);
    const Why why(L"그림을 만들고 있습니다. 잠시 기다리세요.");button(24,814,280,34,now.making?L"만드는 중":now.item>=0?L"이 틀로 맞추기":L"이 얼굴로 정하기",HAct,ActPicDone,!now.making,false,SPrimary);button(312,814,144,34,now.item>=0?L"목록으로":now.size?L"이 그림만 바꾸기":L"다른 그림",HAct,ActPicOther,!now.making,false,SPlain,FSmall);
}
static void form_show_page(const std::wstring &name) {   // edui1228-6: a formation: the picture that was given, and the white one the game shows
    using namespace gfx;const bool good=now.shown[1].w!=0;
    fit_text(24,194,344,30,name+L" · 그림 확인",FHead,tone::Title,DT_LEFT);button(376,194,80,30,L"취소",HAct,ActPicCancel);
    para(24,228,432,40,L"게임의 진형 그림처럼 흰 그림으로 다듬었습니다. 출진 창, 목록, 깃발에 이렇게 나옵니다.",FTiny,tone::Muted);
    draw_part(now.shown[0],24,276,208,208);text(24,488,208,24,L"고른 그림",FSmall,tone::Muted,DT_CENTER);
    if(good || !now.shown[0].w) {draw_part(now.shown[1],248,276,208,208);text(248,488,208,24,L"게임에 나오는 그림",FSmall,tone::Text,DT_CENTER);}
    else {fill(248,276,208,208,tone::Strip);para(258,300,188,160,L"이 그림에서 모양을 찾지 못했습니다. 배경이 투명하거나 한 가지 색인 그림을 쓰세요.",FSmall,tone::Muted);frame(248,276,208,208,tone::GoldDim);}
    if(good) {
        fill(24,524,432,72,tone::Strip);frame(24,524,432,72,tone::GoldDim);text(36,524,110,72,L"실제 크기",FSmall,tone::Muted);
        blit(now.shown[1].px.data(),form_art::Big,form_art::Big,160,536,48,48);text(214,524,90,72,L"출진 창",FTiny,tone::Muted);blit(now.shown[2].px.data(),form_art::Small,form_art::Small,320,548,24,24);text(352,524,90,72,L"깃발",FTiny,tone::Muted);
    }
    key_button(24,608,208);para(24,650,432,60,L"배경이 비어 있거나 한 가지 색이면 잘 나옵니다. 굵고 단순한 그림이 작은 크기에서도 잘 보입니다.",FTiny,tone::Muted);
    const Why why(now.making?L"그림을 만들고 있습니다. 잠시 기다리세요.":L"이 그림에서는 모양을 찾지 못했습니다.");button(24,814,280,34,now.making?L"만드는 중":L"이 그림으로 정하기",HAct,ActPicDone,!now.making && good,false,SPrimary);
    button(312,814,144,34,L"다른 그림",HAct,ActPicOther,!now.making,false,SPlain,FSmall);
}
static void show_page(const std::wstring &name) {   // a tactic
    using namespace gfx;const bool words=now.writing;
    fit_text(24,194,344,30,name+(words?L" · 글씨 확인":L" · 컷인 그림 확인"),FHead,tone::Title,DT_LEFT);button(376,194,80,30,L"취소",HAct,ActPicCancel);
    para(24,228,432,40,words?L"전투에서 이 전법을 쓸 때 이렇게 나옵니다. 글자는 한 자씩 차례로 나옵니다.":L"전투에서 이 전법을 쓸 때 크게 나옵니다. 배경이 비어 있으면 원작처럼 보입니다.",FTiny,tone::Muted);
    const double h=words?108:432;
    if(words && !now.shown[0].w) {fill(24,272,432,h,tone::Strip);para(38,290,404,72,L"이 그림에서 글씨를 찾지 못했습니다. 배경이 투명하거나 한 가지 색인 그림을 쓰세요.",FSmall,tone::Muted);frame(24,272,432,h,tone::GoldDim);}
    else draw_part(now.shown[0],24,272,432,h);
    key_button(24,272+h+10,208);
    const Why why(now.making?L"그림을 만들고 있습니다. 잠시 기다리세요.":L"이 그림에서는 글씨를 찾지 못했습니다.");button(24,814,280,34,now.making?L"만드는 중":words?L"이 글씨로 정하기":L"이 그림으로 정하기",HAct,ActPicDone,!now.making && (!words || now.shown[0].w),false,SPrimary);
    button(312,814,144,34,L"다른 그림",HAct,ActPicOther,!now.making,false,SPlain,FSmall);
}
enum For:unsigned {ForFace=0,ForCut,ForWriting,ForForm};
static void source_box(unsigned what,double y) {   // from y down: what is copied, or a file
    using namespace gfx;const bool newest=paste::from_downloads==1,writing=what==ForWriting;const unsigned one=what==ForFace && now.shape.all.photo?now.size:0u;
    para(24,y,432,40,one?std::wstring(L"「")+size_name[one]+L"」에만 쓸 그림을 고르세요. 다른 두 그림은 그대로입니다.\n그림을 복사하고 Ctrl+V를 누르거나, 아래에서 고르세요.":what==ForFace?L"그림 한 장으로 얼굴 세 장을 만듭니다.\n그림을 복사하고 Ctrl+V를 누르거나, 아래에서 고르세요.":writing?L"글씨 그림을 복사하고 Ctrl+V를 누르거나, 아래에서 고르세요.\n가로로 긴 그림이 맞고, 크기는 맞춰 넣습니다.":
        what==ForForm?L"그림을 복사하고 Ctrl+V를 누르거나, 아래에서 고르세요.\n흰 진형 그림으로 다듬어 넣습니다. 배경이 투명한 PNG가 좋습니다.":
        L"그림을 복사하고 Ctrl+V를 누르거나, 아래에서 고르세요.\n크기가 달라도 맞춰 넣습니다.",FTiny,tone::Muted);
    button(24,y+44,432,38,L"붙여넣기 (Ctrl+V)",HAct,ActPicPaste,true,false,SPrimary);
    button(24,y+88,212,30,L"내려받기 폴더",HAct,ActPicFrom0+1,true,newest,SPlain,FSmall);button(244,y+88,212,30,L"그림 폴더",HAct,ActPicFrom0,true,!newest,SPlain,FSmall);
    search_box(LPicFiles,24,y+124,432);
    std::vector<Row> rows;for(const unsigned at:paste::files) {Row r;r.text=paste::name_of(paste::places[at]);r.key=r.text;r.value=static_cast<int>(at);r.order=static_cast<unsigned>(rows.size());rows.push_back(r);}
    filter_rows(LPicFiles,rows);std::vector<int> &values=row_values[LPicFiles];values.clear();for(const Row &r:rows)values.push_back(r.value);
    const double top=y+162,high=806-top;const int across=writing?2:4,down=writing?5:3;const double box=(high-8)/down-28;
    tile_box(LPicFiles,top,high,across,down,rows.size(),[&](size_t at,double x,double ty,double wide,bool hv) {
        const paste::Small &t=paste::thumb(static_cast<unsigned>(rows[at].value));fill(x,ty,wide,box,tone::Strip);
        if(t.px.w) {const double k=std::min(wide/t.px.w,box/t.px.h);blit(t.px.px.data(),static_cast<int>(t.px.w),static_cast<int>(t.px.h),x+(wide-t.px.w*k)/2,ty+(box-t.px.h*k)/2,t.px.w*k,t.px.h*k);}
        else text(x,ty,wide,box,t.read?L"그림이 아님":L"읽는 중",FTiny,tone::Muted,DT_CENTER);
        frame(x,ty,wide,box,hv?tone::Gold:tone::GoldDim,hv?2:1);fit_text(x,ty+box,wide,24,rows[at].text,FTiny,hv?tone::Text:tone::Muted,DT_CENTER);
    });
    if(rows.empty())para(38,top+14,404,high-28,!paste::files_read?std::wstring(L"폴더를 보고 있습니다."):!query_of(LPicFiles).empty()?std::wstring(L"맞는 파일이 없습니다."):newest?
        std::wstring(L"내려받기 폴더에 그림이 없습니다.\n\n브라우저에서 그림을 저장하면 저절로 여기에 나옵니다. 그림을 복사하고 Ctrl+V를 눌러도 됩니다."):
        std::wstring(L"아직 넣은 그림이 없습니다.\n\n1. 아래 「그림 폴더 열기」를 누르세요.\n2. 열린 폴더에 PNG나 JPG 파일을 넣으세요. 배경이 투명한 PNG를 쓰면 원작처럼 나옵니다.\n3. 저절로 여기에 나옵니다. 그림을 누르세요."),FSmall,tone::Muted);
    button(24,814,212,34,L"그림 폴더 열기",HAct,ActArtFolder,true,false,SPlain,FSmall);
    if(what==ForFace && !now.shape.all.photo) {const Why why(L"그림이 두 장 이상일 때 씁니다. 파일 이름이 무장 이름과 같으면 저절로 맞춥니다.");button(244,814,212,34,L"여러 명 한꺼번에",HAct,ActPicMany,rows.size()>1,false,SPlain,FSmall);}
    else text(244,814,212,34,newest?L"새 그림부터 60장까지 보입니다.":L"파일을 넣으면 저절로 나옵니다.",FTiny,tone::Muted,DT_RIGHT);
}
static bool page(const std::wstring &name) {   // over the board of faces or the pages of a tactic
    if(!m.pic || !about_now || now.about!=about_now)return false;
    if(m.pic==Files) {fit_text(24,194,344,30,name+(now.shape.all.photo?now.size?std::wstring(L" · ")+size_name[now.size]+L" 고르기":std::wstring(L" · 다른 그림 고르기"):std::wstring(L" · 새 얼굴 만들기")),gfx::FHead,tone::Title,DT_LEFT);button(376,194,80,30,L"뒤로",HAct,ActPicCancel);source_box(ForFace,228);return true;}
    if(m.pic==Many)return many_page();
    if(!now.shape.all.photo)return false;
    if(m.pic==Fit && view_on())para(24,228,432,60,L"「얼굴 맞추기」가 화면 전체에 열려 있습니다.",gfx::FBody,tone::Muted);
    else if(m.pic==Fit)fit_page(name);else if(now.about>>24==AbFormation)form_show_page(name);else show_page(name);
    return true;
}
static void files_page() {m.pic=Files;scroll[LPicFiles]=0;search[LPicFiles].clear();paste::look_again();++rev;}
static void choose_file(unsigned about) {batch_drop();big=-1;now=State{};now.about=about;++turn;files_page();}
static bool back() {   // one step: from the files to the face that is being fitted, or out of a face he had already. false = neither
    if(now.airing && m.pic==Fit && now.shape.all.photo)return air_act(ActPicBreath);
    if(!now.shape.all.photo || now.item>=0 || now.about>>24!=AbPerson)return false;
    if(m.pic==Files) {++turn;m.pic=Fit;++rev;return true;}
    if(m.pic!=Fit || !now.again)return false;
    close();m.face_pick=false;return true;
}
static bool act(unsigned code,unsigned about,ULONGLONG t) {
    if(code>=ActPicFrom0 && code<=ActPicFromLast) {paste::from_downloads=static_cast<int>(code-ActPicFrom0);paste::look_again();scroll[LPicFiles]=0;++rev;return true;}
    const bool mine=now.shape.all.photo && now.about==about && !now.making;
    if(code>=ActPicSize0 && code<=ActPicSizeLast) {if(mine && m.pic==Fit) {if(now.airing)air_act(ActPicBreath);now.size=code-ActPicSize0;++rev;}return true;}
    if(code>=ActPicBreath && code<=ActPicBreathLast) {++gesture;if(mine && m.pic==Fit)air_act(code);return true;}
    if(code>=ActPicAgain0 && code<=ActPicAgainLast) {again(about,code-ActPicAgain0);return true;}
    if(code>=ActPicBig0 && code<=ActPicBigLast) {if(mine && view_on())big_open(static_cast<int>(code-ActPicBig0));return true;}
    ++gesture;
    switch(code) {
    case ActPicNew:if(target(about,AbPerson))choose_file(about);return true;
    case ActPicPaste:paste_now(about);return true;
    case ActPicCancel:if(back())return true;if(m.pic==Many)choose_file(now.about);else if(now.item>=0)back_to_many();else close();return true;
    case ActPicMany:if(target(about,AbPerson)) {std::vector<unsigned> v;for(const int at:row_values[LPicFiles])if(at>=0 && static_cast<size_t>(at)<paste::places.size())v.push_back(static_cast<unsigned>(at));open_many(about,v);}return true;
    case ActPicAll:dress_all(about);return true;
    case ActPicTidy:tidy(t);return true;
    case ActPicOther:
        if(!mine)return true;
        if(now.item>=0)back_to_many();
        else if(about>>24==AbPerson) {++turn;files_page();}else if(about>>24==AbFormation)close();else {const bool words=now.writing;close();m.look_part=words?LookLetterFile:LookCutFile;scroll[LPicFiles]=0;search[LPicFiles].clear();paste::look_again();}
        return true;
    case ActPicLarger:if(mine && !resize(1.08))session::say(L"틀을 더 크게 할 수 없습니다.");return true;
    case ActPicSmaller:if(mine && !resize(1/1.08))session::say(L"틀을 더 작게 할 수 없습니다.");return true;
    case ActPicUndo:if(mine)undo();return true;
    case ActPicAuto:
        if(!mine || (now.size && !now.shape.size[now.size-1].own))return true;
        mark();
        if(now.size) {now.shape.change([](Shape &f) {f.size[now.size-1]=Slot{};});session::say(std::wstring(L"「")+size_name[now.size]+L"」이 다시 「세 장 함께」의 그림과 틀을 따릅니다.");}
        else {now.shape.change([](Shape &f) {f.all.frame=f.all.photo->frame;});session::say(L"틀을 얼굴이 있을 만한 곳에 놓았습니다. 맞지 않으면 끌어서 옮기세요.");}
        draw_again();return true;
    case ActPicKey:if(mine) {Slot s=edited();if(s.photo->keyed.w) {s.keyed=!s.keyed;keep_in(s);set(s);}}return true;
    case ActPicSky:case ActPicPlain:if(mine && now.shape.of(2).keyed && now.shape.plain!=(code==ActPicPlain)) {mark();now.shape.change([&](Shape &f) {f.plain=code==ActPicPlain;});draw_again();}return true;
    case ActPicDone:decide(about);return true;
    default:return false;
    }
}
static bool escape() {   // one step back
    if(!m.pic)return false;
    if(back())return true;
    if(m.pic==Fit && now.item>=0)back_to_many();else if((m.pic==Fit && now.shape.all.photo) || m.pic==Many)choose_file(now.about);else close();
    return true;
}
}
