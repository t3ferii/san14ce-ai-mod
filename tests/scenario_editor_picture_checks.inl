// audit1226-31: a picture of the player's becomes a face, a cut-in or a writing inside the editor: what a program can leave on the clipboard, the files of the two folders, the golden
// frame, 「정하기」, one 되돌리기. Included in namespace screen of scenario_editor_panel_harness.cpp before the press checks (they open the same pages). No clipboard and no folder of the PC is touched.
static size_t undo_steps(size_t from) {size_t n=0;for(size_t i=from;i<edit::undo.size();++i)n+=!edit::undo[i].joined;return n;}   // breath1229: presses of 되돌리기; a new face and how it breathes are two entries of one press
static art::Image test_person(bool empty) {   // a head and a body, on a white wall or on nothing
    art::Image one;one.size(600,900);
    for(unsigned y=0;y<900;++y)for(unsigned x=0;x<600;++x) {
        uint8_t *q=one.at(x,y);const int dx=static_cast<int>(x)-300,dy=static_cast<int>(y)-230;const bool head=dx*dx+dy*dy<8100,body=y>310 && std::abs(dx)<200;
        q[0]=head?225:body?150:255;q[1]=head?185:body?30:255;q[2]=head?150:body?40:255;q[3]=head || body || !empty?255:0;
    }
    return one;
}
static art::Image test_writing() {   // two dark strokes on white, 800 x 200
    art::Image one;one.size(800,200);for(unsigned y=0;y<200;++y)for(unsigned x=0;x<800;++x) {uint8_t *q=one.at(x,y);const bool ink=y>40 && y<160 && ((x>120 && x<300) || (x>460 && x<680));q[0]=q[1]=q[2]=ink?20:255;q[3]=255;}
    return one;
}
// The body of a CF_DIB (head 40) or a CF_DIBV5 (head 124); how 3 = with masks. The fourth byte of 32 bits is left 0, as many programs do.
static std::string test_dib(const art::Image &pic,unsigned head,unsigned bits,unsigned how,bool down=false) {
    std::string s(head,'\0');const auto put=[&](size_t at,uint32_t v) {memcpy(&s[at],&v,4);};
    put(0,head);put(4,pic.w);put(8,down?0u-pic.h:pic.h);s[12]=1;s[14]=static_cast<char>(bits);put(16,how);
    const uint32_t masks[3]={0xFF0000u,0xFF00u,0xFFu};if(head==40 && how==3)s.append(reinterpret_cast<const char *>(masks),12);
    if(head>40)for(unsigned k=0;k<3;++k)put(40+4*k,masks[k]);
    if(head>40) {put(56,0x73524742u);}
    if(bits==8)for(unsigned k=0;k<256;++k) {const char g[4]={static_cast<char>(k),static_cast<char>(k),static_cast<char>(k),0};s.append(g,4);}
    for(unsigned r=0;r<pic.h;++r) {const unsigned y=down?r:pic.h-1-r;size_t n=0;for(unsigned x=0;x<pic.w;++x) {const uint8_t *q=pic.at(x,y);if(bits==8) {s+=static_cast<char>(q[0]);++n;}else {s+=static_cast<char>(q[2]);s+=static_cast<char>(q[1]);s+=static_cast<char>(q[0]);n+=3;if(bits==32) {s+='\0';++n;}}}while(n++%4)s+='\0';}
    return s;
}
static void copy_picture(const art::Image &pic) {paste::harness_clip=paste::Clip{};paste::harness_clip.why=paste::WhyGood;paste::harness_clip.plain=true;const std::string d=test_dib(pic,40,32,0);paste::harness_clip.bytes=art::bmp_of(reinterpret_cast<const uint8_t *>(d.data()),d.size());}
static std::shared_ptr<paste::Photo> test_photo(const art::Image &pic) {auto p=std::make_shared<paste::Photo>();p->whole=pic;p->size[0]=pic.w;p->size[1]=pic.h;paste::prepare(*p);return p;}
static void picture_reset() {paste::jobs.clear();paste::done.clear();paste::looking=false;photo::close();paste::from_downloads=-1;paste::look_again();copy_picture(test_person(false));}
static void open_picture_page(unsigned step,bool tactic,const art::Image &m0,bool writing=false,unsigned of=0) {   // for the pages of the press checks
    picture_reset();const unsigned about=of?of:tactic?about_of(AbTactic,m.tactic):about_of(AbPerson,static_cast<unsigned>(m.person));
    if(step==photo::Files)photo::choose_file(about);else photo::begin(about,test_photo(m0),writing);
    photo::tick(1);photo::tick(2000);
}
struct Named {   // a name of his own for an officer of the check, as long as this stands
    uint8_t *p;std::vector<uint8_t> was;
    Named(unsigned n,const wchar_t *family,const wchar_t *given):p(sedit::person_num(game_world(),n)),was(p+0x10,p+0x60) {put_name(p,sedit::off::PersonSurname,family,7);put_name(p,sedit::off::PersonGiven,given,7);++people_epoch;}
    ~Named() {memcpy(p+0x10,was.data(),was.size());++people_epoch;}
};
static void clear_downloads() {WIN32_FIND_DATAW fd{};HANDLE h=FindFirstFileW((paste::downloads()+L"\\*.bmp").c_str(),&fd);if(h==INVALID_HANDLE_VALUE)return;do DeleteFileW((paste::downloads()+L"\\"+fd.cFileName).c_str());while(FindNextFileW(h,&fd));FindClose(h);}   // a folder of the check beside its exe
static bool test_file(const std::wstring &name,bool empty=false) {   // a small picture in the 내려받기 folder of the check
    const std::string d=test_dib(art::scaled(test_person(empty),200,300),40,24,0);return write_file(paste::downloads()+L"\\"+name,art::bmp_of(reinterpret_cast<const uint8_t *>(d.data()),d.size()));
}
static void many_page_for_presses() {   // one file with the name of the open officer, one of nobody: a press changes him alone
    picture_reset();const Named own(static_cast<unsigned>(m.person),L"김",L"유신");const std::wstring mine=person_name(game_world(),static_cast<unsigned>(m.person))+L".bmp";static bool there;if(!there) {there=true;clear_downloads();if(!test_file(mine) || !test_file(L"모르는이.bmp"))miss("the files of the check");}
    photo::open_files(about_of(AbPerson,static_cast<unsigned>(m.person)),{paste::downloads()+L"\\"+mine,paste::downloads()+L"\\모르는이.bmp"});photo::tick(1);photo::tick(2000);
}
// gamecheck1227-14: a frame and a picture for each size, and a face that is opened again as it was left.
static uint32_t face_from(const art::Image &pic) {photo::Shape f;f.all=photo::slot_of(test_photo(pic));const art::FaceFiles z=photo::files_of(f);const uint32_t n=z.good()?share::keep_made(z.part[0],z.part[2],z.part[1]):0u;if(n)photo::keep_recipe(n,f);return n;}
static void drop_face(uint32_t number) {const uint32_t tag=share::shown(number);if(!tag)return;for(unsigned k=0;k<3;++k)DeleteFileW(share::file_of(tag,k).c_str());DeleteFileW(photo::recipe_path(tag).c_str());share::loose.erase(tag);share::arts.erase(tag);}
static std::set<std::wstring> sources(const wchar_t *sub=L"") {std::set<std::wstring> out;WIN32_FIND_DATAW fd{};HANDLE h=FindFirstFileW((share::made_folder()+sub+L"\\*.png").c_str(),&fd);if(h==INVALID_HANDLE_VALUE)return out;do out.insert(fd.cFileName);while(FindNextFileW(h,&fd));FindClose(h);return out;}
static void clear_kept() {   // what the faces of the check were made of, and everything that was cleared away: folders beside its exe
    const std::wstring made=share::made_folder();for(const wchar_t *what:{L"\\*.fit",L"\\*.png",L"\\삭제됨\\*"}) {
        const std::wstring all=made+what,dir=all.substr(0,all.rfind(L'\\')+1);WIN32_FIND_DATAW fd{};HANDLE h=FindFirstFileW(all.c_str(),&fd);if(h==INVALID_HANDLE_VALUE)continue;
        do if(!(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY))DeleteFileW((dir+fd.cFileName).c_str());while(FindNextFileW(h,&fd));
        FindClose(h);
    }
}
static void again_page_for_presses(unsigned size) {   // the officer wears a face made here; it is opened again. 4: only worn
    picture_reset();static uint32_t number;if(!number || !share::shown(number)) {number=face_from(test_person(false));if(!number)miss("the face of the check");}
    live_person_field(static_cast<unsigned>(m.person),sedit::FieldFace,number);edit::undo.clear();if(size>3)return;
    photo::again(about_of(AbPerson,static_cast<unsigned>(m.person)),size);photo::tick(1);photo::tick(2000);if(m.pic!=photo::Fit)miss("the face is opened again",m.pic);
    if(size==1) {photo::resize(.4);photo::now.shape.change([](photo::Shape &f) {f.size[0].frame.cx=f.size[0].frame.cy=0;});}   // a large box fills the picture, and a press inside of it only takes hold: it lies in the corner here
}
static void one_size_for_presses(bool files) {   // the small one with a frame of its own; files: another picture for it is being chosen
    open_picture_page(photo::Fit,false,test_person(false));photo::now.size=3;photo::resize(1.4);if(files)photo::files_page();
    photo::tick(3000);
}
static void again_checks(const std::wstring &dir,ULONGLONG &t) {
    clear_kept();const sedit::World w=game_world();const auto redraw=[&] {++rev;settle(t+=10000);};const auto &f=photo::now;constexpr unsigned who=27;uint8_t *p=sedit::person_num(w,who);const unsigned was=face_of(p);const size_t steps=edit::undo.size();
    const auto bytes=[](uint32_t number) {std::vector<std::string> v(3);const uint32_t tag=share::shown(number);for(unsigned k=0;k<3;++k)if(!tag || !read_file(share::file_of(tag,k),v[k]))miss("a file of the face",k);return v;};
    const auto same=[](const art::FaceFrame &a,const art::FaceFrame &b) {return std::abs(a.cx-b.cx)<.002 && std::abs(a.cy-b.cy)<.002 && std::abs(a.side-b.side)<.002;};
    {   // a kept picture comes back as it was, what is empty too
        art::Image m0=test_person(true),read;m0.at(5,5)[0]=9;m0.at(5,5)[1]=80;m0.at(5,5)[2]=200;m0.at(5,5)[3]=77;const std::string z=art::png_of(m0);
        if(z.empty() || art::open_picture(nullptr,reinterpret_cast<const uint8_t *>(z.data()),z.size(),0,read)!=art::OpenedGood || read.w!=m0.w || read.px!=m0.px)miss("a .png there and back",static_cast<long long>(z.size()));
        if(!art::png_of(art::Image()).empty())miss("nothing makes no .png");
    }
    {   // the box one size has by the common frame is the one it starts from by itself
        for(const bool empty:{false,true})for(const auto &z:{std::pair<unsigned,unsigned>{600,900},{1100,700},{300,800}}) {
            const art::Image m0=art::scaled(test_person(empty),z.first,z.second);const bool hole=art::see_through(m0);const art::FaceFrame c=art::frame_default(m0);const art::FaceImages i=art::face_images(m0,c);
            for(unsigned k=0;k<3;++k) {const art::Image own=art::face_image(k,m0,art::frame_of(k,m0.w,m0.h,hole,c));double off=0;for(size_t n=0;n<own.px.size();n+=4)off+=std::abs(own.px[n]*own.px[n+3]-i.part[k].px[n]*i.part[k].px[n+3])/255.;
                if(own.w!=i.part[k].w || off/static_cast<double>(own.px.size()/4)>1.5)miss("its own box shows the same",static_cast<long long>(k*1000+off/static_cast<double>(own.px.size()/4)*10));}
        }
    }
    for(const bool wall:{false,true}) {   // a picture larger than what is kept of it (paste::KeepMost): the boxes are written for the smaller one. wall: a background of many colours, nothing is made empty
        art::Image big=art::scaled(test_person(false),2600,3000);if(wall)for(unsigned y=0;y<big.h;++y)for(unsigned x=0;x<big.w;++x) {uint8_t *q=big.at(x,y);if(q[0]>240 && q[1]>240 && q[2]>240) {q[0]=static_cast<uint8_t>(40+x/16);q[1]=static_cast<uint8_t>(60+y/20);q[2]=static_cast<uint8_t>(90+(x+y)/50);}}
        const auto ph=test_photo(big);photo::Shape f0;f0.all=photo::slot_of(ph);if(f0.all.keyed==wall)miss("the background of the large picture",wall);
        f0.size[0]=f0.seen(0);f0.size[0].own=true;f0.size[0].keyed=false;{const double most=std::min(3000.0,2600.0/art::fit_ratio(0));f0.size[0].frame.side=most;f0.size[0].frame.cx=most*art::fit_ratio(0)/2;f0.size[0].frame.cy=3000-most/2;}   // at its edge, with its background
        const art::FaceFiles z=photo::files_of(f0);const uint32_t n=z.good()?share::keep_made(z.part[0],z.part[2],z.part[1]):0u;if(!n) {miss("a face out of a large picture");continue;}
        photo::keep_recipe(n,f0);photo::Shape g;bool bare=true;if(!photo::own_shape(n,g,bare) || bare || !g.untouched() || !g.size[0].own || g.size[1].own || g.size[2].own) {miss("it opens as it was left",wall);drop_face(n);continue;}
        const double by=2048.0/3000;const auto off=[&](const art::FaceFrame &x,const art::FaceFrame &y) {return std::max({std::abs(x.cx*by-y.cx),std::abs(x.cy*by-y.cy),std::abs(x.side*by-y.side)});};
        if(g.all.photo->whole.h!=2048 || g.all.photo->whole.w!=1775 || off(f0.all.frame,g.all.frame)>.01 || off(f0.size[0].frame,g.size[0].frame)>.01)miss("the frames go with the kept picture",g.all.photo->whole.w);
        if(g.all.keyed==wall || g.size[0].keyed)miss("its background is as it was",wall);
        photo::now=photo::State{};photo::now.about=about_of(AbPerson,who);photo::now.size=3;photo::now.shape=g;m.pic=photo::Fit;photo::resize(.8);const art::FaceFiles y=photo::files_of(photo::now.shape);
        if(y.part[0]!=z.part[0] || y.part[1]!=z.part[1] || y.part[2]==z.part[2])miss("the small one of a large picture alone",wall);
        photo::now.size=1;photo::resize(.999);const photo::Slot e=photo::edited();const double half=e.frame.side*art::fit_ratio(0)/2;
        if(e.frame.cx-half<-1e-6 || e.frame.cx+half>1775+1e-6 || e.frame.cy-e.frame.side/2<-1e-6 || e.frame.cy+e.frame.side/2>2048+1e-6)miss("moved once more it stays inside",wall);
        {const art::Image l=photo::images_of(photo::now.shape,true).part[0];unsigned thin=0;const art::Edges &e2=art::LargeEdges;for(unsigned v=e2.top.reach();v<art::LargeHigh-e2.below.reach();++v)for(unsigned h=0;h<e2.side.reach();++h)for(const unsigned u:{h,art::LargeWide-1-h})thin+=std::abs(l.at(art::LargeLeft+u,art::LargeTop+v)[3]-255*e2.side.at(h))>2;if(!l.w || thin)miss("its sides fade as those of any picture, no empty line comes in",thin);}
        const art::FaceImages was0=photo::images_of(f0,true),now0=[&] {photo::Shape k=g;for(auto &b:k.kept)b.reset();return photo::images_of(k,true);}();   // made again out of the kept picture it looks the same
        for(unsigned k=0;k<3;++k) {double d=0;for(size_t i=0;i<was0.part[k].px.size();i+=4)d+=std::abs(was0.part[k].px[i]*was0.part[k].px[i+3]-now0.part[k].px[i]*now0.part[k].px[i+3])/255.;if(d/static_cast<double>(was0.part[k].px.size()/4)>1.5)miss("the kept picture shows the same",k);}
        m.pic=photo::None;photo::now=photo::State{};drop_face(n);clear_kept();
    }
    set_tab(TabBase);m.people_all=true;m.person=who;m.page=5;m.id_page=0;picture_reset();redraw();click(HAct,ActFaceGrid,t+=10000);
    const auto ctrl_v=[&] {unsigned a=0;if(!paste_spot(a)) {miss("Ctrl+V has a place here");return;}push(EvPress,HAct,ActPicPaste,0,false,a);settle(t+=10000);};
    copy_picture(test_person(false));ctrl_v();if(m.pic!=photo::Fit || f.size || f.again) {miss("a new face begins with the three together",f.size);return;}
    const art::FaceFiles first=photo::files_of(f.shape);
    // ---- one size by itself: the others stay byte for byte
    click(HAct,ActPicSize0+3,t+=10000);if(f.size!=3 || f.shape.size[2].own)miss("작은 그림: looking changes nothing",f.size);
    for(int i=0;i<3;++i)click(HAct,ActPicLarger,t+=10000);if(!f.shape.size[2].own || f.shape.size[0].own || f.shape.size[1].own)miss("only that one goes its own way");
    {const art::FaceFiles z=photo::files_of(f.shape);if(z.part[0]!=first.part[0] || z.part[1]!=first.part[1] || z.part[2]==first.part[2])miss("the small one alone is another");}
    shot(dir,L"9a_fit_small");const art::FaceFrame small_own=f.shape.size[2].frame;click(HAct,ActPicSize0,t+=10000);for(int i=0;i<2;++i)click(HAct,ActPicSmaller,t+=10000);if(!same(f.shape.size[2].frame,small_own))miss("the common frame leaves it alone");shot(dir,L"9b_fit_all");
    // ---- the large one, by a press on its picture, by the wheel
    click(HAct,ActPicSize0+1,t+=10000);push(EvWheel,HPhoto,0,-240,false,f.about);settle(t+=100);if(!f.shape.size[0].own || f.shape.size[0].frame.side>=900)miss("큰 그림: the wheel",static_cast<long long>(f.shape.size[0].frame.side));shot(dir,L"9c_fit_large");
    {   // with a background it stays inside the picture
        click(HAct,ActPicKey,t+=10000);if(photo::edited().keyed)miss("its background is there again");for(int i=0;i<60;++i)photo::resize(1.3);const art::FaceFrame q=photo::edited().frame;const double half=q.side*art::fit_ratio(0)/2;
        if(q.cx-half<-.01 || q.cx+half>600.01 || q.cy-q.side/2<-.01 || q.cy+q.side/2>900.01)miss("the box stays inside",static_cast<long long>(q.side));
        if(!f.shape.all.keyed || !f.shape.of(2).keyed)miss("the others are still without theirs");
    }
    click(HAct,ActPicAuto,t+=10000);if(f.shape.size[0].own)miss("함께 맞춤");
    // ---- another picture for one of them
    click(HAct,ActPicSize0+3,t+=10000);click(HAct,ActPicOther,t+=10000);if(m.pic!=photo::Files || !f.shape.all.photo)miss("이 그림만 바꾸기: the files, nothing lost",m.pic);shot(dir,L"9d_files_small");
    people_escape();redraw();if(m.pic!=photo::Fit || f.size!=3 || !same(f.shape.size[2].frame,small_own))miss("Esc: back to the face as it was",m.pic);
    const art::FaceFiles before=photo::files_of(f.shape);art::Image blue=test_person(false);for(size_t i=0;i<blue.px.size();i+=4)std::swap(blue.px[i],blue.px[i+2]);copy_picture(blue);click(HAct,ActPicOther,t+=10000);ctrl_v();
    if(m.pic!=photo::Fit || f.size!=3 || f.shape.size[2].photo==f.shape.all.photo || !f.shape.size[2].own)miss("Ctrl+V: a picture for the small one alone",m.pic);
    {const art::FaceFiles z=photo::files_of(f.shape);if(z.part[0]!=before.part[0] || z.part[1]!=before.part[1] || z.part[2]==before.part[2])miss("the other two stay as they are");const uint8_t *q=f.shown[2].at(72,76);if(q[2]<q[0]+20)miss("the small one shows the new picture",q[2]);}
    shot(dir,L"9e_fit_two");
    // ---- 정하기, and the same face again
    const photo::Shape made=f.shape;click(HAct,ActPicDone,t+=10000);const uint32_t one=face_of(p),tag=share::shown(one);if(!tag || m.pic || m.face_pick || undo_steps(steps)!=1) {miss("이 얼굴로 정하기",one);return;}
    const std::vector<std::string> file=bytes(one);if(sources().size()!=2)miss("each picture is kept once",static_cast<long long>(sources().size()));
    {std::string words;if(!read_file(photo::recipe_path(tag),words) || words.find("bmp")!=std::string::npos || words.size()>400)miss("what it was made of: numbers only",static_cast<long long>(words.size()));}
    click(HAct,ActPicAgain0,t+=10000);if(m.pic!=photo::Fit || !m.face_pick || !f.again || f.bare || !f.shape.untouched()) {miss("다시 맞추기 opens it",m.pic);return;}
    if(!same(f.shape.all.frame,made.all.frame) || !same(f.shape.size[2].frame,made.size[2].frame) || f.shape.size[0].own || !f.shape.size[2].own || f.shape.all.keyed!=made.all.keyed || f.shape.all.photo->whole.px!=made.all.photo->whole.px || f.shape.size[2].photo->whole.px!=made.size[2].photo->whole.px)miss("as it was left");
    if(!f.shown[0].w || !f.shown[2].w)miss("it shows the face he has");shot(dir,L"9f_again");
    click(HAct,ActPicDone,t+=10000);if(face_of(p)!=one || undo_steps(steps)!=1 || m.pic || m.face_pick || session::message.find(L"그대로")==std::wstring::npos)miss("nothing changed: nothing is made",face_of(p));
    click(HAct,ActPicAgain0,t+=10000);people_escape();redraw();if(m.pic || m.face_pick || face_of(p)!=one)miss("Esc: back to the officer",m.pic);
    // ---- the small one once more: a new face, the other two are the same files, one 되돌리기 goes to the face before
    photo::again(about_of(AbPerson,who),3);settle(t+=10000);if(f.size!=3)miss("a page may ask for one size",f.size);for(int i=0;i<4;++i)click(HAct,ActPicSmaller,t+=10000);click(HAct,ActPicDone,t+=10000);const uint32_t two=face_of(p);
    {const std::vector<std::string> z=bytes(two);if(two==one || !sedit::own_face_number(two) || z[0]!=file[0] || z[1]!=file[1] || z[2]==file[2])miss("only the small one was made anew",two);}
    if(sources().size()!=2)miss("no picture is kept twice",static_cast<long long>(sources().size()));
    if(undo_steps(steps)!=2)miss("a step of its own",static_cast<long long>(undo_steps(steps)));undo_last();settle(t+=10000);if(face_of(p)!=one)miss("되돌리기: the face before",face_of(p));
    {   // review1228: a press on a file while the face is being made: the face is made, and the page is not left waiting
        const size_t at=edit::undo.size();if(!test_file(L"다른그림.bmp"))miss("one more file");photo::again(about_of(AbPerson,who),3);settle(t+=10000);click(HAct,ActPicOther,t+=10000);settle(t+=10000);people_escape();redraw();
        if(paste::places.empty() || m.pic!=photo::Fit || f.size!=3)miss("a file to press",static_cast<long long>(paste::places.size()));
        for(int i=0;i<3;++i)click(HAct,ActPicLarger,t+=10000);photo::decide(f.about);photo::file_pressed(f.about,0);settle(t+=10000);settle(t+=10000);if(f.making || undo_steps(at)!=1 || m.pic)miss("a file pressed in the making",f.making);
        while(edit::undo.size()>at)undo_last();if(m.pic || m.face_pick) {people_escape();people_escape();}clear_downloads();redraw();
    }
    // ---- a face nothing is known of: its three pictures as they are, a change cuts out of the large one
    DeleteFileW(photo::recipe_path(tag).c_str());click(HAct,ActPicAgain0,t+=10000);if(m.pic!=photo::Fit || !f.bare || !f.shape.untouched() || f.shape.all.photo->whole.w!=art::LargeWide)miss("a face without a recipe opens too",m.pic);shot(dir,L"9g_again_bare");
    click(HAct,ActPicSize0+3,t+=10000);click(HAct,ActPicLarger,t+=10000);click(HAct,ActPicDone,t+=10000);const uint32_t three=face_of(p);
    {const std::vector<std::string> z=bytes(three);if(three==one || three==two || z[0]!=file[0] || z[1]!=file[1] || z[2]==file[2])miss("a face without a recipe: the small one alone",three);}
    click(HAct,ActPicAgain0,t+=10000);if(f.bare || !f.shape.size[2].own)miss("from now on it is known");people_escape();redraw();
    {   // a recipe that is spoiled or names a picture that is gone: the face opens all the same
        std::string words;const std::wstring at=photo::recipe_path(share::shown(three));read_file(at,words);bool plain=false;std::vector<photo::RecipeLine> v;for(size_t n=0;n<words.size();++n)(void)photo::recipe_lines(words.substr(0,n),plain,v);
        for(const char *bad:{"","s14fit 2 0\n","s14fit 1 0\n","s14fit 1 0\n1 0123456789abcdef 1 1 9000 0\n","s14fit 1 0\n0 ..\\..\\secret 1 1 9000 0\n","s14fit 1 0\n0 0123456789abcdef 1 1 9 0\n","s14fit 1 0\n0 0123456789abcdef 1 1 9000 0\n0 0123456789abcdef 1 1 9000 0\n"})if(photo::recipe_lines(bad,plain,v))miss("a spoiled recipe is refused",bad[0]);
        write_file(at,"s14fit 1 0\n0 0123456789abcdef 300000 300000 400000 0\n");click(HAct,ActPicAgain0,t+=10000);if(m.pic!=photo::Fit || !f.bare)miss("a picture that is gone",m.pic);people_escape();redraw();write_file(at,words);
    }
    // ---- a face of the game cannot be opened again; the button is not there, a page that asks is told why
    while(edit::undo.size()>steps)undo_last();
    settle(t+=10000);if(face_of(p)!=was)miss("all taken back",face_of(p));if(!sedit::own_face_number(was)) {photo::again(about_of(AbPerson,who),0);if(m.pic || session::message.find(L"게임에 든 얼굴")==std::wstring::npos)miss("it says why",m.pic);}
    // ---- 안 쓰는 얼굴 치우기: a picture stays as long as a face that stays names it
    live_person_field(who,sedit::FieldFace,two,true);redraw();const auto here=[](uint32_t n) {return n && GetFileAttributesW(n?photo::recipe_path(n).c_str():L"")!=INVALID_FILE_ATTRIBUTES;};const uint32_t tag2=share::shown(two),tag3=share::shown(three);const std::set<std::wstring> all=sources();
    const auto tidy_now=[&] {click(HAct,ActFaceGrid,t+=10000);click(HAct,ActFaceKind0+4,t+=10000);click(HAct,ActPicTidy,t+=10000);click(HAct,ActPicTidy,t+=100);click(HAct,ActFaceGridClose,t+=10000);};
    if(all.size()!=3 || !here(tag2) || !here(tag3))miss("three pictures are kept now",static_cast<long long>(all.size()));tidy_now();
    if(!here(tag2) || here(tag3) || share::loose.count(tag3) || sources().size()!=2 || sources(L"\\삭제됨").size()!=1)miss("the picture of the face that went goes, those of the one that stays stay",static_cast<long long>(sources().size()));
    undo_last();redraw();write_file(share::made_folder()+L"\\ffffffff.fit","not a recipe");tidy_now();if(here(tag2) || sources().size()!=2)miss("a recipe that cannot be read: the pictures stay",static_cast<long long>(sources().size()));
    DeleteFileW((share::made_folder()+L"\\ffffffff.fit").c_str());const uint32_t last=face_from(blue);tidy_now();if(share::shown(last) && share::loose.count(share::shown(last)))miss("nobody wears it");if(!sources().empty())miss("no face, no picture",static_cast<long long>(sources().size()));
    clear_kept();
    while(edit::undo.size()>steps)undo_last();
    m.face_pick=false;close_person();m.people_all=false;m.face_kind=0;picture_reset();set_tab(TabBase);redraw();
}
static void many_checks(const std::wstring &dir,ULONGLONG &now) {   // files that bear the names of officers; then the faces nobody wears
    const sedit::World w=game_world();const auto redraw=[&] {++rev;settle(now+=10000);};const auto face=[&](unsigned n) {return face_of(sedit::person_num(w,n));};
    const unsigned one=27,two=33,third=44;[[maybe_unused]] const Named names[3]={{one,L"강",L"감찬"},{two,L"이",L"순신"},{third,L"권",L"율"}};   // the world of the check has many of one name
    const std::wstring a=person_name(w,one),b=person_name(w,two),folder=paste::downloads()+L"\\";const unsigned was_a=face(one),was_b=face(two);const size_t steps=edit::undo.size();
    if(!test_file(a+L".bmp") || !test_file(b+L".bmp",true) || !test_file(b+L" .bmp") || !test_file(L"모르는이.bmp"))miss("the files of the check");
    set_tab(TabBase);m.people_all=true;m.person=static_cast<int>(one);m.page=5;m.id_page=0;picture_reset();redraw();click(HAct,ActFaceGrid,now+=10000);click(HAct,ActPicNew,now+=10000);click(HAct,ActPicFrom0+1,now+=10000);redraw();
    click(HAct,ActPicMany,now+=10000);if(m.pic!=photo::Many || !photo::batch || photo::batch->items.size()!=4 || photo::batch_fits()!=2) {miss("two of the four files are of officers",photo::batch?photo::batch_fits():99);return;}
    unsigned row=9;{unsigned again=0,nobody=0;for(size_t i=0;i<4;++i) {const photo::Item &t=photo::batch->items[i];again+=t.fits==photo::FitsAgain;nobody+=t.fits==photo::FitsNobody;if(t.fits==photo::FitsOne && t.who==one)row=static_cast<unsigned>(i);if(!t.small_.w)miss("each shows what it will look like",static_cast<long long>(i));}if(again!=1 || nobody!=1 || row>1)miss("the same officer twice, a name of nobody",again*10+nobody);}
    shot(dir,L"8q_many");click(HRow,(LPicMany<<16)|row,now+=10000);if(m.pic!=photo::Fit || photo::now.item!=static_cast<int>(row))miss("a row opens its frame",m.pic);
    for(int i=0;i<4;++i)click(HAct,ActPicLarger,now+=10000);shot(dir,L"8r_many_fit");const double side=photo::now.shape.all.frame.side;click(HAct,ActPicDone,now+=10000);if(m.pic!=photo::Many || !photo::batch->items[row].tuned || photo::batch->items[row].shape.all.frame.side!=side || edit::undo.size()!=steps)miss("이 틀로 맞추기: back to the list, nothing made yet",m.pic);
    click(HRow,(LPicMany<<16)|row,now+=10000);if(photo::now.shape.all.frame.side!=side)miss("the frame he set is there again");people_escape();redraw();if(m.pic!=photo::Many)miss("Esc: back to the list",m.pic);
    click(HAct,ActPicAll,now+=10000);const unsigned mine_a=face(one),mine_b=face(two);if(!share::made_face(mine_a) || !share::made_face(mine_b) || mine_a==mine_b || undo_steps(steps)!=1 || m.pic || m.face_pick)miss("both officers have a face, one step",mine_a);
    const uint32_t tag_a=share::shown(mine_a),tag_b=share::shown(mine_b);
    {photo::Shape open_;bool bare=true;if(!photo::own_shape(mine_a,open_,bare) || bare || std::abs(open_.all.frame.side-side)>.002)miss("one of the several can be fitted again, with the frame he set",static_cast<long long>(open_.all.frame.side));}
    undo_last();settle(now+=10000);if(face(one)!=was_a || face(two)!=was_b)miss("one 되돌리기 for both",face(two));
    {   // several files copied in the Explorer; two officers of one name
        uint8_t *o=sedit::person_num(w,third);const uint8_t *from=sedit::person_num(w,two);const std::vector<uint8_t> kept(o+0x10,o+0x60);memcpy(o+sedit::off::PersonSurname,from+sedit::off::PersonSurname,14);memcpy(o+sedit::off::PersonGiven,from+sedit::off::PersonGiven,14);++people_epoch;
        click(HAct,ActFaceGrid,now+=10000);paste::harness_clip=paste::Clip{};paste::harness_clip.why=paste::WhyGood;paste::harness_clip.files={folder+a+L".bmp",folder+b+L".bmp"};unsigned about=0;if(paste_spot(about))push(EvPress,HAct,ActPicPaste,0,false,about);settle(now+=10000);
        if(m.pic!=photo::Many || photo::batch_fits()!=1 || photo::batch->items[1].fits!=photo::FitsMany)miss("two officers of one name: nobody is chosen",photo::batch?photo::batch_fits():99);
        memcpy(o+0x10,kept.data(),kept.size());++people_epoch;people_escape();redraw();if(m.pic!=photo::Files)miss("Esc: the files",m.pic);people_escape();redraw();
    }
    // ---- 안 쓰는 얼굴 치우기: worn by an officer, named by the mark of a save, or by nobody
    const auto here=[](uint32_t tag) {return share::loose.count(tag)!=0;};if(!here(tag_a) || !here(tag_b))miss("both are there to choose");
    click(HAct,ActFaceKind0+4,now+=10000);redraw();shot(dir,L"8s_made_faces");
    const std::wstring spoiled=share_folder()+L"\\깨짐"+ShareExtension,mark=data_folder(L"saves")+L"\\시험.mark";
    write_file(spoiled,"not a scenario");click(HAct,ActPicTidy,now+=10000);click(HAct,ActPicTidy,now+=100);if(!here(tag_a) || !here(tag_b) || session::message.find(L"깨짐")==std::wstring::npos)miss("a scenario that cannot be read: nothing is moved");DeleteFileW(spoiled.c_str());
    {sedit::EditSet s;s.ops.push_back(sedit::Op{sedit::OpKind::NumberTag,3,mine_a,tag_a});if(!write_file(mark,sedit::serialize(s)))miss("the mark of the check");}
    click(HAct,ActPicTidy,now+=10000);if(!here(tag_b) || !(now<m.drop_armed))miss("the first press asks");click(HAct,ActPicTidy,now+=100);if(!here(tag_a) || here(tag_b))miss("a save wears the one, nobody the other",here(tag_a)*10+here(tag_b));
    {std::wstring gone=share::made_folder()+L"\\삭제됨\\";wchar_t n[24];for(const wchar_t *k:{L"L",L"M",L"S"}) {swprintf_s(n,L"%08x_%s.zp",tag_b,k);if(GetFileAttributesW((gone+n).c_str())==INVALID_FILE_ATTRIBUTES)miss("its files are kept aside",*k);}}
    DeleteFileW(mark.c_str());
    {std::vector<uint8_t> r(0x498);r[0x100]=static_cast<uint8_t>(mine_a);r[0x101]=static_cast<uint8_t>(mine_a>>8);people::harness_records.push_back(r);click(HAct,ActPicTidy,now+=10000);click(HAct,ActPicTidy,now+=100);if(!here(tag_a))miss("an officer he registered himself wears it");people::harness_records.clear();}
    {   // the reading stops half way: nothing is moved, and the button works again
        const std::wstring long_one=share_folder()+L"\\시험"+ShareExtension;sedit::Scenario s;s.name=L"시험";s.base=s.edits.base=1;s.edits.ops.push_back(sedit::Op{sedit::OpKind::PaletteDef,0,0,mine_a});write_file(long_one,sedit::serialize_scenario(s));std::string t;sedit::Scenario back_;if(!read_file(long_one,t) || !sedit::parse_scenario(t,back_) || back_.edits.ops.empty() || back_.edits.ops[0].c!=mine_a)miss("the colour of the check is in the file");photo::Worn found;found.files();
        if(!found.complete || found.numbers.count(mine_a))miss("a colour is no picture",static_cast<long long>(found.complete));DeleteFileW(long_one.c_str());
        photo::harness_stop=true;click(HAct,ActPicTidy,now+=10000);click(HAct,ActPicTidy,now+=100);if(!here(tag_a) || photo::tidying)miss("reading that stopped half way moves nothing");photo::harness_stop=false;
    }
    live_person_field(one,sedit::FieldFace,mine_a);click(HAct,ActPicTidy,now+=10000);click(HAct,ActPicTidy,now+=100);if(!here(tag_a))miss("an officer of this game wears it");
    undo_last();redraw();click(HAct,ActPicTidy,now+=10000);click(HAct,ActPicTidy,now+=100);if(here(tag_a))miss("now nobody does");
    clear_kept();
    for(const std::wstring &f:{a+L".bmp",b+L".bmp",b+L" .bmp",std::wstring(L"모르는이.bmp")})DeleteFileW((folder+f).c_str());
    m.face_pick=false;close_person();m.people_all=false;picture_reset();set_tab(TabBase);redraw();
}
// What the page itself asks of Windows: the clipboard and the folder of downloads. In a window station of its own, so the clipboard of whoever runs it stays as it is (h.exe <fonts> <png> clip).
static void clip_checks() {
    const std::wstring at=paste::known_downloads();const DWORD a=at.empty()?INVALID_FILE_ATTRIBUTES:GetFileAttributesW(at.c_str());if(a==INVALID_FILE_ATTRIBUTES || !(a&FILE_ATTRIBUTE_DIRECTORY))miss("the folder of downloads");
    else printf("  downloads: %zu pictures\n",paste::pictures_in(at,true).size());
    HWINSTA mine=CreateWindowStationW(nullptr,0,GENERIC_ALL,nullptr);const HWINSTA was=GetProcessWindowStation();
    if(!mine || mine==was || !SetProcessWindowStation(mine)) {printf("  no window station of its own (%lu): the clipboard is not checked\n",GetLastError());return;}
    const auto put=[](UINT form,const std::string &b) {HGLOBAL g=GlobalAlloc(GMEM_MOVEABLE,b.size());memcpy(GlobalLock(g),b.data(),b.size());GlobalUnlock(g);if(!SetClipboardData(form,g))miss("SetClipboardData",static_cast<long long>(GetLastError()));};
    const auto copy=[&](const std::function<void()> &what) {if(!OpenClipboard(nullptr)) {miss("OpenClipboard",static_cast<long long>(GetLastError()));return;}EmptyClipboard();what();CloseClipboard();};
    const auto taken=[] {auto t=std::make_shared<paste::Taken>();paste::later([t] {paste::Clip c=paste::system_clip();paste::harness_clip=std::move(c);paste::take(*t);},[] {});return t;};
    const std::string dib=test_dib(art::scaled(test_person(false),200,300),40,24,0);
    copy([] {});if(taken()->why!=paste::WhyNothing)miss("nothing was copied");
    copy([&] {put(CF_DIB,dib);});{const auto t=taken();if(t->why!=paste::WhyGood || !t->photo || t->photo->whole.w!=200 || t->photo->whole.h!=300 || t->photo->whole.at(100,250)[0]<100 || t->photo->whole.at(100,250)[2]>80)miss("a picture of a program (CF_DIB)",t->why);}
    const std::wstring file=paste::downloads()+L"\\붙여넣기.bmp";write_file(file,art::bmp_of(reinterpret_cast<const uint8_t *>(dib.data()),dib.size()));std::string raw;read_file(file,raw);
    copy([&] {put(RegisterClipboardFormatW(L"PNG"),raw);put(CF_DIB,dib);});{const auto t=taken();if(t->why!=paste::WhyGood || !t->photo || t->photo->whole.w!=200)miss("a picture of a browser",t->why);}
    const auto files=[&](const std::vector<std::wstring> &v) {std::wstring names;for(const std::wstring &f:v) {names+=f;names+=L'\0';}names+=L'\0';std::string b(20,'\0');b[0]=20;b[16]=1;b.append(reinterpret_cast<const char *>(names.data()),names.size()*2);return b;};
    copy([&] {put(CF_HDROP,files({file}));});{const auto t=taken();if(t->why!=paste::WhyGood || !t->photo || t->photo->whole.h!=300)miss("one file of the Explorer",t->why);}
    copy([&] {put(CF_HDROP,files({file,file}));});{const auto t=taken();if(t->why!=paste::WhyGood || t->files.size()!=2)miss("two files of the Explorer",t->why);}
    copy([&] {put(CF_HDROP,files({L"C:\\a.txt"}));});if(taken()->why!=paste::WhyNoFile)miss("a file that is no picture");
    copy([] {});DeleteFileW(file.c_str());SetProcessWindowStation(was);CloseWindowStation(mine);printf("  the clipboard: checked\n");
}
static void picture_checks(const std::wstring &dir,ULONGLONG &now) {
    clear_downloads();const sedit::World w=game_world();const auto redraw=[&] {++rev;settle(now+=10000);};
    const auto near_to=[](const uint8_t *q,int r,int g,int b) {return std::abs(q[0]-r)<3 && std::abs(q[1]-g)<3 && std::abs(q[2]-b)<3;};
    // ---- what a program leaves there
    const art::Image person=test_person(false);art::Image grey=person;for(size_t i=0;i<grey.px.size();i+=4)grey.px[i+1]=grey.px[i+2]=grey.px[i];
    static const struct {unsigned head,bits,how;bool down;} kinds[]={{40,24,0,false},{40,32,0,false},{40,32,3,false},{124,32,3,false},{124,32,0,true},{40,8,0,false}};
    for(const auto &k:kinds) {
        const art::Image &from=k.bits==8?grey:person;const std::string d=test_dib(from,k.head,k.bits,k.how,k.down),file=art::bmp_of(reinterpret_cast<const uint8_t *>(d.data()),d.size());art::Image got;unsigned size[2]={};const long long tag=static_cast<long long>(k.head)*100000+k.bits*100+k.how;
        if(art::open_picture(nullptr,reinterpret_cast<const uint8_t *>(file.data()),file.size(),0,got,size)!=art::OpenedGood || got.w!=600 || got.h!=900 || size[1]!=900) {miss("a copied picture is read",tag);continue;}
        art::make_full(got);for(const POINT p:{POINT{300,230},POINT{300,600},POINT{5,5},POINT{599,899}}) {const uint8_t *a=from.at(p.x,p.y),*b=got.at(p.x,p.y);if(!near_to(b,a[0],a[1],a[2]) || b[3]!=255)miss("its colours, right way up",tag);}
    }
    {const std::string d=test_dib(person,40,24,0);art::Image got;for(const size_t n:{size_t(0),size_t(20),size_t(44),size_t(2000)}) {const std::string f=art::bmp_of(reinterpret_cast<const uint8_t *>(d.data()),n);if(!f.empty())(void)art::open_picture(nullptr,reinterpret_cast<const uint8_t *>(f.data()),f.size(),0,got);}
     if(!art::bmp_of(nullptr,100).empty() || !art::bmp_of(reinterpret_cast<const uint8_t *>(d.data()),40).empty())miss("a cut-off picture is refused");
     const std::string f=art::bmp_of(reinterpret_cast<const uint8_t *>(d.data()),d.size());if(art::open_picture(nullptr,reinterpret_cast<const uint8_t *>(f.data()),f.size(),300,got)!=art::OpenedGood || got.w!=200 || got.h!=300 || !near_to(got.at(100,200),150,30,40) || !near_to(got.at(100,76),225,185,150))miss("a large one comes in smaller, its colours as they were",got.w);}
    {   // files copied in the Explorer
        std::string d(20,'\0');d[0]=20;d[16]=1;const std::wstring names=std::wstring(L"C:\\a\\하나.png")+L'\0'+L"C:\\b.txt"+L'\0'+L'\0'+L"beyond"+L'\0';d.append(reinterpret_cast<const char *>(names.data()),names.size()*2);const auto *p=reinterpret_cast<const uint8_t *>(d.data());
        const std::vector<std::wstring> v=art::dropped(p,d.size());if(v.size()!=2 || v[0]!=L"C:\\a\\하나.png" || !art::picture_name(v[0]) || art::picture_name(v[1]))miss("the names of copied files",static_cast<long long>(v.size()));
        for(size_t n=0;n<d.size();++n)(void)art::dropped(p,n);
        d[0]=static_cast<char>(200);if(!art::dropped(reinterpret_cast<const uint8_t *>(d.data()),30).empty())miss("names beyond the end");
    }
    // ---- a face
    const size_t steps=edit::undo.size();set_tab(TabBase);m.people_all=true;m.person=27;m.page=5;m.id_page=0;picture_reset();redraw();uint8_t *p=sedit::person_num(w,27);const unsigned was=face_of(p);
    unsigned about=0;click(HAct,ActFaceGrid,now+=10000);redraw();if(!paste_spot(about) || about!=about_of(AbPerson,27))miss("Ctrl+V works on the board of faces",about);
    const auto ctrl_v=[&] {unsigned a=0;if(!paste_spot(a)) {miss("Ctrl+V has a place here");return;}push(EvPress,HAct,ActPicPaste,0,false,a);settle(now+=10000);};
    paste::harness_clip=paste::Clip{};ctrl_v();if(m.pic || session::message!=paste::word(paste::WhyNothing))miss("nothing copied: it says so");
    paste::harness_clip.why=paste::WhyGood;paste::harness_clip.bytes="not a picture";ctrl_v();if(m.pic || session::message!=paste::word(paste::WhyBad))miss("something else copied: it says so");
    copy_picture(test_person(false));ctrl_v();if(m.pic!=photo::Fit || !photo::now.shape.all.photo || !photo::now.shown[3].w) {miss("Ctrl+V opens the frame over the face",m.pic);return;}
    if(!photo::now.shape.all.keyed || std::abs(photo::now.shape.all.frame.cx-300)>25 || photo::now.shape.all.frame.cy<170 || photo::now.shape.all.frame.cy>330)miss("a white wall goes away and the face is found",static_cast<long long>(photo::now.shape.all.frame.cx)*1000+static_cast<long long>(photo::now.shape.all.frame.cy));
    shot(dir,L"8k_face_fit");
    {   // the frame: a drag, the wheel, 자동 맞춤
        const art::FaceFrame f=photo::now.shape.all.frame;const unsigned head=photo::now.shown[2].at(72,76)[0];
        const auto at=[&](double x,double y) {const double px=photo::view_x*gfx::s,py=photo::view_y*gfx::s;const POINT q{static_cast<LONG>(px+(photo::now.x+x*photo::now.k)*gfx::s),static_cast<LONG>(py+(photo::now.y+y*photo::now.k)*gfx::s)};InterlockedExchange(&cursor_bx,q.x);InterlockedExchange(&cursor_by,q.y);return q;};
        push(EvPress,HPhoto,0,0,false,photo::now.about);at(f.cx,f.cy);drain(now+=100);if(m.slide!=SlidePhoto)miss("the frame is taken",m.slide);
        at(f.cx+100,f.cy+200);settle(now+=100);if(std::abs(photo::now.shape.all.frame.cx-f.cx-100)>12 || std::abs(photo::now.shape.all.frame.cy-f.cy-200)>12)miss("the frame follows",static_cast<long long>(photo::now.shape.all.frame.cx)*1000+static_cast<long long>(photo::now.shape.all.frame.cy));
        push(EvRelease);drain(now+=100);if(m.slide)miss("and is let go",m.slide);settle(now+=100);if(photo::now.shown[2].at(72,76)[0]==head && photo::now.shown[2].at(72,76)[1]>100)miss("the small picture follows the frame",head);
        const double side=photo::now.shape.all.frame.side;push(EvWheel,HPhoto,0,120,false,photo::now.about);settle(now+=100);if(photo::now.shape.all.frame.side<=side)miss("the wheel makes it larger");
        for(int i=0;i<200;++i)photo::resize(.8);if(photo::now.shape.all.frame.side<16)miss("it has a smallest size");for(int i=0;i<200;++i)photo::resize(1.3);if(photo::now.shape.all.frame.side>900*1.21)miss("and a largest one",static_cast<long long>(photo::now.shape.all.frame.side));
        click(HAct,ActPicAuto,now+=10000);if(photo::now.shape.all.frame.cx!=f.cx || photo::now.shape.all.frame.side!=f.side)miss("자동 맞춤");
    }
    {const uint32_t corner=photo::now.shown[2].at(3,3)[2];click(HAct,ActPicPlain,now+=10000);const uint8_t *q=photo::now.shown[2].at(3,3);if(!photo::now.shape.plain || !near_to(q,255,255,255) || corner==255)miss("그림 그대로: the wall stays behind the small one",q[2]);shot(dir,L"8l_face_plain");click(HAct,ActPicSky,now+=10000);
     click(HAct,ActPicKey,now+=10000);if(photo::now.shape.all.keyed || photo::now.shape.all.frame.cx!=photo::now.shape.all.photo->frame.cx)miss("배경색 지우기 off, the frame stays");click(HAct,ActPicKey,now+=10000);}
    click(HAct,ActPicDone,now+=10000);const unsigned mine=face_of(p);if(!sedit::own_face_number(mine) || !share::there(mine) || !share::made_face(mine) || m.pic || m.face_pick || undo_steps(steps)!=1)miss("이 얼굴로 정하기: one step, the officer has it",mine);
    {const uint32_t tag=share::shown(mine);for(unsigned k=0;k<3;++k) {std::string z;if(!read_file(share::file_of(tag,k),z) || !share::picture_ok(z,k))miss("three files the game opens",k);}if(share::file_of(tag,1)==share::file_of(tag,0))miss("the middle one is its own");}
    settle(now+=10000);shot(dir,L"8m_face_done");undo_last();settle(now+=10000);if(face_of(p)!=was)miss("되돌리기 brings the old face back",face_of(p));
    click(HAct,ActFaceGrid,now+=10000);click(HAct,ActFaceKind0+4,now+=10000);redraw();{bool found=false;const auto in=[&](const std::vector<HotRect> &v) {for(const HotRect &r:v)found=found || (r.id==HFaceCell && r.arg==mine);};in(hots);for(const Surface &f:surfaces)if(f.rev)in(f.hots);if(!found)miss("it stands under 신무장 그림",mine);}
    shot(dir,L"8n_made_faces");
    // ---- a file instead, out of 내려받기; Esc goes one step back at a time
    {const std::string d=test_dib(test_person(false),40,24,0);if(!write_file(paste::downloads()+L"\\얼굴.bmp",art::bmp_of(reinterpret_cast<const uint8_t *>(d.data()),d.size())) || !write_file(paste::downloads()+L"\\글.txt","text"))miss("the file of the check");}
    click(HAct,ActPicNew,now+=10000);if(m.pic!=photo::Files)miss("새 얼굴 만들기",m.pic);click(HAct,ActPicFrom0+1,now+=10000);redraw();if(paste::files.size()!=1 || row_values[LPicFiles].size()!=1)miss("only the pictures of the folder",static_cast<long long>(paste::files.size()));
    shot(dir,L"8j_face_files");reveal[LPicFiles]=NoReveal;if(!row_values[LPicFiles].empty())click(HRow,LPicFiles<<16,now+=10000);if(m.pic!=photo::Fit)miss("a press on a file opens the frame",m.pic);
    {const auto held=photo::now.shape.all.photo;people_escape();redraw();if(m.pic!=photo::Files)miss("Esc: back to the files",m.pic);people_escape();redraw();if(m.pic || !m.face_pick)miss("Esc: back to the faces",m.pic);people_escape();redraw();if(m.face_pick)miss("Esc: the board closes");}
    // a late answer is for nobody: another officer is open meanwhile
    click(HAct,ActFaceGrid,now+=10000);{unsigned a=0;if(paste_spot(a)) {push(EvPress,HAct,ActPicPaste,0,false,a);drain(now+=10);m.person=28;photo::tick(now);redraw();if(m.pic || face_of(sedit::person_num(w,28))==mine)miss("the answer for another officer is dropped",m.pic);}}
    m.person=27;m.face_pick=false;DeleteFileW((paste::downloads()+L"\\얼굴.bmp").c_str());DeleteFileW((paste::downloads()+L"\\글.txt").c_str());
    // ---- a tactic: the shape says what it is
    close_person();m.people_all=false;set_tab(TabTactic);m.tactic=31;m.look_pick=true;m.look_part=0;redraw();const auto value=[&](unsigned f) {return sedit::read_tactic(w,31,f);};
    copy_picture(test_writing());ctrl_v();if(m.pic!=photo::Show || !photo::now.writing || !photo::now.shown[0].w)miss("a wide picture is a writing",m.pic);shot(dir,L"8o_tactic_words");
    click(HAct,ActPicDone,now+=10000);const uint32_t word=value(sedit::TacticFieldLetter);if(!share::there(word) || m.pic)miss("the writing is taken",word);undo_last();settle(now+=10000);if(value(sedit::TacticFieldLetter)==word)miss("and undone");
    copy_picture(test_person(false));ctrl_v();if(m.pic!=photo::Show || photo::now.writing)miss("another one is a cut-in",m.pic);shot(dir,L"8p_tactic_cut");click(HAct,ActPicDone,now+=10000);const uint32_t cut=value(sedit::TacticFieldCutFace);if(!share::there(cut) || share::made_face(cut))miss("the cut-in is taken and is no face",cut);undo_last();settle(now+=10000);
    m.look_pick=true;m.look_part=LookLetterFile;redraw();ctrl_v();if(m.pic || session::message.find(L"컷인으로 보입니다")==std::wstring::npos)miss("a picture that is not wide is no writing",m.pic);
    m.look_part=0;m.look_pick=false;m.tactic=0;while(edit::undo.size()>steps)undo_last();picture_reset();
    for(const uint32_t n:{mine,static_cast<unsigned>(word),static_cast<unsigned>(cut)}) drop_face(n);
    share::look();set_tab(TabBase);redraw();again_checks(dir,now);many_checks(dir,now);
}
