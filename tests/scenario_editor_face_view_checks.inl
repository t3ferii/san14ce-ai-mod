// edui1227: 「얼굴 맞추기」 over the whole screen (scenario_editor_face_view.inl). The frames of the three sizes and the faces in the nine windows are dragged with the mouse; what goes along and what
// stays, 되돌리기, one window large, and that nothing of the editor below can be pressed. SEDIT_GAME = the folder of the game, SEDIT_FACE = a picture: only for looking at the page.
static void face_view_checks(const std::wstring &dir,ULONGLONG &t) {
    const auto redraw=[&] {++rev;settle(t+=10000);};const auto &f=photo::now;const sedit::World w=game_world();constexpr unsigned who=27;uint8_t *p=sedit::person_num(w,who);const unsigned was=face_of(p);const size_t steps=edit::undo.size();
    const auto set_from=[](const wchar_t *name) {wchar_t v[MAX_PATH]{};const DWORD n=GetEnvironmentVariableW(name,v,MAX_PATH);return n && n<MAX_PATH?std::wstring(v):std::wstring();};
    photo::harness_game=set_from(L"SEDIT_GAME");art::Image one=test_person(false);{const std::wstring own=set_from(L"SEDIT_FACE");art::Image m0;if(!own.empty() && art::load(own.c_str(),m0))one=std::move(m0);}
    set_tab(TabBase);m.people_all=true;m.person=who;m.page=5;m.id_page=0;m.face_pick=false;picture_reset();redraw();click(HAct,ActFaceGrid,t+=10000);
    copy_picture(one);{unsigned a=0;if(!paste_spot(a)) {miss("Ctrl+V has a place here");return;}const DWORD from=GetTickCount();push(EvPress,HAct,ActPicPaste,0,false,a);settle(t+=10000);if(!photo::harness_game.empty())printf("  the page and its nine windows: %lu ms\n",GetTickCount()-from);}
    if(m.pic!=photo::Fit || !fit_view_on() || !panel_off) {miss("the page lies over the screen",m.pic);return;}
    // ---- it covers everything
    unsigned open_=0;for(const unsigned id:{SurfFit,SurfFitPic,SurfFitRow0,SurfFitRowLast,SurfFitBar})open_+=surfaces[id].rev!=0;if(open_!=5 || surfaces[SurfFit].w!=W || surfaces[SurfFit].h!=H || surfaces[SurfFitBig].rev)miss("the surfaces of the page",open_);
    for(int y=4;y<H;y+=H/9)for(int x=4;x<W;x+=W/16) {const Hit h=hit_test(POINT{x,y},RECT{0,0,W,H});if(!h.in || h.surface<static_cast<LONG>(SurfFit))miss("something of the editor can be pressed through it",static_cast<long long>(x)*10000+y);}
    for(unsigned n=0;n<face_screens::Looks;++n)if(!photo::tile[n].w || static_cast<int>(photo::tile[n].w)!=gfx::X(photo::TileW))miss("a window is painted",n);
    shot(dir,L"140_fit");
    // ---- the mouse
    const auto grab=[&](POINT at) {mouse(WM_MOUSEMOVE,at);mouse(WM_LBUTTONDOWN,at);settle(t+=100);};
    const auto drag=[&](POINT at,int dx,int dy) {grab(at);at.x+=dx;at.y+=dy;mouse(WM_MOUSEMOVE,at);settle(t+=100);mouse(WM_LBUTTONUP,at);settle(t+=100);if(m.slide)miss("let go",m.slide);};
    const auto on=[&](double x,double y) {return POINT{static_cast<LONG>((photo::view_x+x)*gfx::s+.5),static_cast<LONG>((photo::view_y+y)*gfx::s+.5)};};
    const auto same=[](const art::FaceFrame &a,const art::FaceFrame &b) {return std::abs(a.cx-b.cx)<.02 && std::abs(a.cy-b.cy)<.02 && std::abs(a.side-b.side)<.02;};
    const auto window=[&](unsigned n) {POINT at{};if(!find_hot(HPhoto,photo::GraspWindow+n,at))miss("a window to take hold of",n);return at;};
    const auto alone=[&] {unsigned b=0;for(unsigned k=0;k<3;++k)b|=f.shape.size[k].own?1u<<k:0u;return b;};
    {   // the picture: inside a frame all go along, a corner makes it larger
        const art::FaceFrame a=f.shape.all.frame;drag(on(f.x+a.cx*f.k,f.y+a.cy*f.k),30,20);const art::FaceFrame b=f.shape.all.frame;const double per=1/(f.k*gfx::s);
        if(std::abs(b.cx-a.cx-30*per)>2*per || std::abs(b.cy-a.cy-20*per)>2*per || b.side!=a.side || alone() || f.size)miss("the frame goes with the hand",static_cast<long long>((b.cx-a.cx)*1000));
        const photo::Box q=photo::frame_box(2);drag(on(q.r,q.b),-24,-24);if(f.shape.all.frame.side>=b.side || alone())miss("a corner makes it smaller",static_cast<long long>(f.shape.all.frame.side));
        if(std::abs(f.shape.all.frame.cx-b.cx)>.02)miss("and its middle stays",static_cast<long long>(f.shape.all.frame.cx*1000));
        if(f.steps.size()!=2)miss("a drag is one step",static_cast<long long>(f.steps.size()));
        push(EvKey,'Z');settle(t+=100);if(!same(f.shape.all.frame,b))miss("Ctrl+Z: the size");click(HAct,ActPicUndo,t+=100);if(!same(f.shape.all.frame,a) || !f.steps.empty())miss("되돌리기: the place");push(EvKey,'Z');settle(t+=100);if(edit::undo.size()!=steps || !same(f.shape.all.frame,a))miss("nothing of the scenario is undone here",static_cast<long long>(edit::undo.size()));
    }
    if(!photo::harness_game.empty()) {LARGE_INTEGER a{},b{},q{};QueryPerformanceFrequency(&q);QueryPerformanceCounter(&a);for(int i=0;i<10;++i) {photo::draw_again();photo::tick(t);}QueryPerformanceCounter(&b);printf("  one step of a drag in the worker: %.0f ms\n",static_cast<double>(b.QuadPart-a.QuadPart)*100/static_cast<double>(q.QuadPart));QueryPerformanceCounter(&a);for(int i=0;i<10;++i) {++photo::board.rev;++photo::tile_rev[0];++photo::tile_rev[3];++photo::tile_rev[6];photo::view_surfaces(w,W,H);}QueryPerformanceCounter(&b);printf("  and in the frame: %.0f ms\n",static_cast<double>(b.QuadPart-a.QuadPart)*100/static_cast<double>(q.QuadPart));}
    for(const unsigned n:{0u,3u,6u,8u}) {   // the face in a window goes with the hand: its frame goes the other way, by what a pixel of that window is worth
        const art::FaceFrame a=f.shape.all.frame;const unsigned k=n/3;const double high=face_screens::face_place(n).h*photo::TileH*(k?1.0:1020.0/1024),per=f.shape.seen(k).frame.side/high/gfx::s;const unsigned was_rev=photo::tile_rev[n];
        drag(window(n),-12,-6);const art::FaceFrame b=f.shape.all.frame;if(std::abs(b.cx-a.cx-12*per)>per+.1 || std::abs(b.cy-a.cy-6*per)>per+.1 || alone() || f.size)miss("the face in a window goes with the hand",static_cast<long long>(n)*100000+static_cast<long long>((b.cx-a.cx)*10));
        if(photo::tile_rev[n]==was_rev)miss("and the window is painted again",n);
        click(HAct,ActPicUndo,t+=100);if(!same(f.shape.all.frame,a))miss("and back",n);
    }
    {   // the wheel: over a window the face gets larger, over the picture the frame
        const double a=f.shape.all.frame.side;const POINT at=window(7);mouse(WM_MOUSEMOVE,at);mouse(WM_MOUSEWHEEL,at,120);settle(t+=100);const double b=f.shape.all.frame.side;if(b>=a)miss("the wheel over a window",static_cast<long long>(b));
        const POINT q=on(300,500);mouse(WM_MOUSEMOVE,q);mouse(WM_MOUSEWHEEL,q,120);settle(t+=100);if(f.shape.all.frame.side<=b)miss("the wheel over the picture",static_cast<long long>(f.shape.all.frame.side));
    }
    // ---- 「이 그림만 맞추기」
    click(HAct,ActPicSize0+2,t+=100);if(f.size!=2 || alone())miss("중간 그림: nothing changes yet",f.size);const photo::Shape before=f.shape;drag(window(4),10,0);if(alone()!=2 || !same(f.shape.all.frame,before.all.frame) || !same(f.shape.seen(0).frame,before.seen(0).frame) || !same(f.shape.seen(2).frame,before.seen(2).frame))miss("the middle one alone",alone());
    shot(dir,L"141_fit_middle");
    drag(window(6),10,0);if(f.size!=3 || alone()!=6)miss("the hand on another window: that one",static_cast<long long>(f.size)*10+alone());
    click(HAct,ActPicSize0,t+=100);{const photo::Shape a=f.shape;drag(window(0),8,0);if(f.size || alone()!=6 || same(f.shape.all.frame,a.all.frame) || !same(f.shape.size[1].frame,a.size[1].frame) || !same(f.shape.size[2].frame,a.size[2].frame))miss("the three together: those alone stay",alone());}
    shot(dir,L"142_fit_alone");
    drag(window(3),8,0);if(f.size!=2)miss("one that goes alone is taken by itself",f.size);
    click(HAct,ActPicSize0+3,t+=100);click(HAct,ActPicAuto,t+=100);if(alone()!=2)miss("함께 맞춤",alone());
    click(HAct,ActPicSize0,t+=100);
    {   // the slider
        const double lo=photo::size_at();POINT at{};if(!find_hot(HPhoto,photo::GraspSize,at))miss("the slider");else {const Surface &b=surfaces[SurfFitBar];grab(POINT{b.x+static_cast<LONG>((photo::SizeX+photo::SizeW-9)*gfx::s),at.y});mouse(WM_LBUTTONUP,at);settle(t+=100);if(photo::size_at()<.97 || photo::size_at()<=lo)miss("얼굴 크기 to its end",static_cast<long long>(photo::size_at()*1000));}
        const double top=photo::size_at();click(HAct,ActPicLarger,t+=100);if(photo::size_at()>=top)miss("−: a smaller face");click(HAct,ActPicSmaller,t+=100);
    }
    click(HAct,ActPicAuto,t+=100);
    // ---- one window large
    click(HAct,ActPicBig0+5,t+=100);if(photo::big!=5 || !surfaces[SurfFitBig].rev || surfaces[SurfFitRow0].rev || !photo::tile[photo::Windows-1].w)miss("크게",photo::big);shot(dir,L"143_fit_big");
    {POINT at{};if(!find_hot(HPhoto,photo::GraspBig,at))miss("the large window can be taken");else {const photo::Shape a=f.shape;drag(at,40,0);if(same(f.shape.seen(1).frame,a.seen(1).frame))miss("its face goes with the hand");}}
    click(HAct,ActPicBig0+face_screens::Looks,t+=100);if(photo::big>=0 || surfaces[SurfFitBig].rev || !surfaces[SurfFitRow0].rev)miss("아홉 화면 보기",photo::big);
    // ---- the other picture, out of the row of the newest ones; F and the find box stay shut
    push(EvKey,'F');settle(t+=100);if(m.text_field)miss("F under the page",m.text_field);
    click(HAct,ActPicOther,t+=100);if(m.pic!=photo::Files || fit_view_on() || panel_off || surfaces[SurfFit].rev)miss("다른 그림 파일: the files",m.pic);people_escape();redraw();if(!fit_view_on() || !photo::tile[8].w)miss("Esc: the page again",m.pic);
    // ---- and out of it
    people_escape();redraw();people_escape();redraw();if(m.pic || fit_view_on() || panel_off || surfaces[SurfFit].rev || surfaces[SurfFitBar].rev || photo::stage || photo::tile[0].w || photo::board.of)miss("the page is closed and nothing of it is kept",m.pic);
    if(face_of(p)!=was || edit::undo.size()!=steps)miss("nothing was changed",face_of(p));
    m.face_pick=false;m.person=-1;m.people_all=false;photo::harness_game.clear();picture_reset();redraw();
}
