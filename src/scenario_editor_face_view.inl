// edui1227 「얼굴 맞추기」 over the whole screen (user 2026-12-27 「원작 UI에서 큰그림 중간그림 작은그림 부르는 화면을 한화면에 호출해서 시안으로 보여주면」, 「그림한장의 큰그림 작은그림 조절하면
// 원작 UI에서 어떻게 변하는지 interactive하게 조절하면 진짜 편집하기 편할거같아」): at the left the picture with the frames of the three sizes, at the right nine windows of the game with the face in them
// (scenario_editor_face_screens.h). A frame, one of its corners or the face in a window can be dragged; everything else follows. What is changed and how it is kept: scenario_editor_picture_page.inl
// (photo::now). The old panel keeps its page (fit_page). Included by scenario_editor_people_pages.inl after the picture pages; design units of 1920 x 1080 in the middle of the window.
namespace photo {
constexpr double ViewW=1920,ViewH=1080,BoxX=20,BoxY=126,BoxW=568,BoxH=802,BoxFitH=BoxH,BoxRim=28,RightX=612,RightY=72,RightW=1288,RowStep=290,BarH=34,TileW=424,TileH=238,TileStep=432,BigH=724;
constexpr uint32_t size_ink[art::FaceSizes]={rgb24(0xFF,0xB9,0x38),rgb24(0x4F,0xD0,0xD8),rgb24(0xFF,0x86,0xB4)};
static const wchar_t *const size_where[art::FaceSizes]={L"격파 연출, 고유 전법, 일기토, 세력 선택, 시정",L"무장 정보, 보고, 대화, 도시와 세력 정보",L"무장 목록, 부대 요약, 출진 편성, 지도 깃발"};
enum Grasp:unsigned {GraspPicture=0,GraspWindow,GraspBig=GraspWindow+face_screens::Looks,GraspSize};   // the arg of HPhoto
// ---- the windows. The files and what is painted belong to the worker (one job after another); the frame has only the pictures that came out
struct Stage {
    face_screens::Files files;bool tried=false;face_screens::Shown shown[Windows];int which[Windows];art::Image face[art::FaceSizes],low[art::FaceSizes];
    Stage() {for(int &w:which)w=-1;}
};
static Stage *stage;static volatile LONG stage_turn;
static art::Image tile[Windows];static unsigned tile_rev[Windows],stage_w,stage_h;
#ifdef SEDIT_HARNESS
static std::wstring harness_game;   // empty: a PC where the files of the game cannot be read
static std::wstring stage_game() {return harness_game;}
#else
static std::wstring stage_game() {return game_folder();}
#endif
static art::Image corner_of(const art::Image &g,unsigned w,unsigned h) {
    art::Image o;if(g.w<w || g.h<h)return o;
    o.size(w,h);for(unsigned y=0;y<h;++y)memcpy(o.at(0,y),g.at(0,y),static_cast<size_t>(w)*4);
    return o;
}
static art::Image halved(const art::Image &g) {   // for the small windows: a quarter of the pixels to add up
    art::Image o;o.size(g.w/2,g.h/2);
    for(unsigned y=0;y<o.h;++y)for(unsigned x=0;x<o.w;++x) {
        const uint8_t *a=g.at(x*2,y*2),*b=g.at(x*2,y*2+1);const unsigned all=a[3]+a[7]+b[3]+b[7];uint8_t *q=o.at(x,y);q[3]=static_cast<uint8_t>((all+2)/4);
        if(all)for(unsigned c=0;c<3;++c)q[c]=static_cast<uint8_t>((a[c]*a[3]+a[c+4]*a[7]+b[c]*b[3]+b[c+4]*b[7]+all/2)/all);
    }
    return o;
}
static art::Image dressed_window(unsigned at) {   // worker
    const int n=stage->which[at];const unsigned size=static_cast<unsigned>(face_screens::looks[n].size);const art::Image &f=at==Windows-1?stage->face[size]:stage->low[size];
    return face_screens::with_face(stage->shown[at],static_cast<unsigned>(n),f);
}
static void stage_dress(const art::FaceImages &i,art::Image (&out)[Windows]) {   // worker: the three pages as the game shows them, into every window that is painted
    if(!stage)stage=new Stage;
    stage->face[0]=i.part[0];stage->face[1]=corner_of(i.part[1],636,900);stage->face[2]=corner_of(i.part[2],art::FaceSmallWide,art::FaceSmall);for(unsigned k=0;k<art::FaceSizes;++k)stage->low[k]=halved(stage->face[k]);
    for(unsigned at=0;at<Windows;++at)if(stage->which[at]>=0)out[at]=dressed_window(at);
}
static void stage_take(art::Image (&got)[Windows]) {for(unsigned at=0;at<Windows;++at)if(got[at].w && (at<Windows-1 || big>=0) && stage_w) {tile[at]=std::move(got[at]);++tile_rev[at];}}
static void window_ask(unsigned at,int n,unsigned w,unsigned h) {
    const LONG mine=InterlockedCompareExchange(&stage_turn,0,0);const std::wstring game=stage_game();auto out=std::make_shared<art::Image>();
    paste::later([=] {
        if(InterlockedCompareExchange(&stage_turn,0,0)!=mine)return;
        if(!stage)stage=new Stage;
        if(!stage->tried) {stage->tried=true;const bool there=!game.empty() && stage->files.open(game);editor_log("scenario_editor_face_windows",there?static_cast<unsigned>(stage->files.raw.size()):0u,stage->files.font.empty()?0u:1u);}
        stage->shown[at]=face_screens::paint(stage->files,static_cast<unsigned>(n),w,h);stage->which[at]=n;*out=dressed_window(at);
    },[=] {
        if(InterlockedCompareExchange(&stage_turn,0,0)!=mine || (at==Windows-1 && big!=n))return;
        tile[at]=std::move(*out);++tile_rev[at];paste::news=true;
    },true);
}
static void stage_ask(unsigned w,unsigned h) {   // edit frame; nine jobs, so that a face that is dragged meanwhile does not wait for all of them
    if(w==stage_w && h==stage_h)return;
    stage_w=w;stage_h=h;InterlockedIncrement(&stage_turn);for(art::Image &t:tile)t=art::Image{};
    for(int n=static_cast<int>(face_screens::Looks)-1;n>=0;--n)window_ask(static_cast<unsigned>(n),n,w,h);
}
static void big_open(int n) {
    big=n>=0 && n<static_cast<int>(face_screens::Looks)?n:-1;tile[Windows-1]=art::Image{};++tile_rev[Windows-1];++rev;
    if(big>=0)window_ask(Windows-1,big,static_cast<unsigned>(gfx::X(RightW)),static_cast<unsigned>(gfx::X(BigH)));
}
// ---- the picture at the left, as large as its box
static struct {std::shared_ptr<const paste::Photo> of;bool keyed=false;unsigned w=0,h=0,rev=0;art::Image px;} board;
static void board_ask(const Slot &s,unsigned w,unsigned h) {
    if(board.of==s.photo && board.keyed==s.keyed && board.w==w && board.h==h)return;
    board.of=s.photo;board.keyed=s.keyed;board.w=w;board.h=h;board.px=art::Image{};++board.rev;
    const auto p=s.photo;const bool keyed=s.keyed;auto out=std::make_shared<art::Image>();
    paste::later([=] {*out=art::scaled(picture(*p,keyed),w,h);},[=] {if(board.of==p && board.keyed==keyed && board.w==w && board.h==h) {board.px=std::move(*out);++board.rev;paste::news=true;}},true);
}
static void stage_drop() {   // the page is closed: nothing of the files stays
    if(board.of)board={};
    if(!stage_w)return;
    stage_w=stage_h=0;InterlockedIncrement(&stage_turn);for(art::Image &t:tile)t=art::Image{};
    paste::later([] {delete stage;stage=nullptr;},[] {},true);
}
static bool view_on() {return new_ui && m.pic==Fit && now.shape.all.photo && now.about>>24==AbPerson && now.about==open_board() && !session::blocked;}
// ---- the hand. Places are design units of the view
static double view_x,view_y;   // where the view begins in the window
static struct {unsigned what=0;bool corner=false;Slot base;double x=0,y=0,cx=0,cy=0,far_=1,per=0,ratio=1;} grip;
static bool on_board(unsigned k) {return now.shape.seen(k).photo==edited().photo;}
struct Box {double l,t,r,b;};
static Box frame_box(unsigned k) {const art::FaceFrame f=now.shape.seen(k).frame;const double x=now.x+f.cx*now.k,y=now.y+f.cy*now.k,h=f.side*now.k/2,w=h*art::fit_ratio(k);return {x-w,y-h,x+w,y+h};}
static void choose(unsigned k) {if(now.size?now.size!=k+1:now.shape.size[k].own) {now.size=k+1;++rev;}}   // the hand is on that size: alone, unless it goes with the others
static bool loose(unsigned k) {return now.size?now.size==k+1:on_board(k);}   // its frame can be taken now
static void size_range(const Slot &s,double &lo,double &hi) {Slot a=s,b=s;a.frame.side=0;b.frame.side=1e9;keep_in(a);keep_in(b);lo=a.frame.side;hi=std::max(lo*1.001,b.frame.side);}
static double size_at() {const Slot s=edited();double lo=1,hi=2;size_range(s,lo,hi);return std::max(0.0,std::min(1.0,std::log(hi/s.frame.side)/std::log(hi/lo)));}   // 0: the face as small as it gets, 1: as large
constexpr double SizeX=140,SizeW=236;   // the slider in its bar
static void size_follow(double x) {
    Slot s=edited();double lo=1,hi=2;size_range(s,lo,hi);const double at=std::max(0.0,std::min(1.0,(x-RightX-SizeX-8)/(SizeW-16))),was=s.frame.side;s.frame.side=hi*std::pow(lo/hi,at);keep_in(s);if(std::fabs(s.frame.side-was)>=.01)set(s);
}
static void view_grab(double x,double y) {
    ++gesture;grip.corner=false;grip.x=x;grip.y=y;
    if(grip.what==GraspSize) {size_follow(x);return;}
    if(grip.what>=GraspWindow && grip.what<GraspSize) {
        const int n=grip.what==GraspBig?big:static_cast<int>(grip.what-GraspWindow);if(n<0) {grip.what=GraspSize+1;return;}
        const unsigned k=static_cast<unsigned>(face_screens::looks[n].size);choose(k);grip.base=edited();const double high=face_screens::face_place(static_cast<unsigned>(n)).h*(grip.what==GraspBig?BigH:TileH);
        grip.per=now.shape.seen(k).frame.side/(k?high:high*art::LargeHigh/art::FaceSide);return;
    }
    for(const unsigned k:{2u,1u,0u})if(loose(k)) {   // a corner
        const Box b=frame_box(k);if((std::fabs(x-b.l)>11 && std::fabs(x-b.r)>11) || (std::fabs(y-b.t)>11 && std::fabs(y-b.b)>11) || x<b.l-11 || x>b.r+11 || y<b.t-11 || y>b.b+11)continue;
        choose(k);grip.corner=true;grip.base=edited();grip.cx=(b.l+b.r)/2;grip.cy=(b.t+b.b)/2;grip.ratio=art::fit_ratio(k);grip.far_=std::max(4.0,std::max(std::fabs(x-grip.cx)/grip.ratio,std::fabs(y-grip.cy)));return;
    }
    if(!now.size) {   // inside one of them: those that go together before one that goes alone; beside all of them they come to the hand
        int alone=-1;bool together=false;for(const unsigned k:{2u,1u,0u})if(loose(k)) {const Box b=frame_box(k);if(x<b.l || x>b.r || y<b.t || y>b.b)continue;if(!now.shape.size[k].own)together=true;else if(alone<0)alone=static_cast<int>(k);}
        if(!together && alone>=0)choose(static_cast<unsigned>(alone));
        if(together) {const art::FaceFrame f=edited().frame;now.dx=now.x+f.cx*now.k-x;now.dy=now.y+f.cy*now.k-y;return;}
    }
    grab(x,y);
}
static void view_follow(double x,double y) {
    if(grip.what==GraspSize) {size_follow(x);return;}
    if(grip.what>GraspSize)return;
    if(!grip.what && !grip.corner) {follow(x,y);return;}
    Slot s=grip.base;
    if(grip.corner)s.frame.side*=std::max(.02,std::max(std::fabs(x-grip.cx)/grip.ratio,std::fabs(y-grip.cy))/grip.far_);
    else {s.frame.cx-=(x-grip.x)*grip.per;s.frame.cy-=(y-grip.y)*grip.per;}   // the face goes along with the hand, so its frame goes the other way
    keep_in(s);const Slot is=edited();if(std::fabs(s.frame.cx-is.frame.cx)>=.01 || std::fabs(s.frame.cy-is.frame.cy)>=.01 || std::fabs(s.frame.side-is.frame.side)>=.01)set(s);
}
static void lay_pixels(const art::Image &i,double x,double y,double w,double h) {   // made for this very box: as it is
    if(static_cast<int>(i.w)==gfx::X(w) && static_cast<int>(i.h)==gfx::X(h)) {
        const int x0=gfx::XP(x),y0=gfx::Y(y);
        for(int v=std::max(0,-y0);v<static_cast<int>(i.h) && y0+v<gfx::height;++v) {const uint8_t *q=i.at(0,static_cast<unsigned>(v));uint32_t *to=gfx::bits+static_cast<size_t>(y0+v)*static_cast<size_t>(gfx::width)+x0;for(int u=0;u<static_cast<int>(i.w) && x0+u<gfx::width;++u)to[u]=rgb24(q[4*u],q[4*u+1],q[4*u+2]);}
    } else blit(i.px.data(),static_cast<int>(i.w),static_cast<int>(i.h),x,y,w,h);
}
}
#include "scenario_editor_breath_view.inl"   // breath1229: needs the hand above; the view below shows it
namespace photo {
static void hold(unsigned what) {grip.what=what;now.held=false;}
static void hand(double bx,double by) {   // the button is down; the cursor in pixels of the window
    const double x=bx/gfx::s-view_x,y=by/gfx::s-view_y;if(now.airing) {if(grip.what==GraspCurve)curve_hand(x,y);return;}
    if(now.held)view_follow(x,y);else {now.held=true;view_grab(x,y);}
}
static void wheel(unsigned what,int turns) {   // over the picture the frame gets larger, over a window the face does
    if(now.airing)return;
    static ULONGLONG at;const ULONGLONG t=now_ms();if(t-at>700)++gesture;at=t;
    if(!view_on() || !what) {resize(std::pow(1.08,turns/120.0));return;}
    if(what==GraspSize) {resize(std::pow(1.08,-turns/120.0));return;}
    const int n=what==GraspBig?big:static_cast<int>(what-GraspWindow);if(n<0 || n>=static_cast<int>(face_screens::Looks))return;
    choose(static_cast<unsigned>(face_screens::looks[n].size));resize(std::pow(1.08,-turns/120.0));
}
// ---- the view
static void view_head(const std::wstring &who,double wide,double high) {
    using namespace gfx;fill(0,0,wide,high,tone::PaperLow);ox=view_x;oy=view_y;
    const std::wstring title=L"「"+who+L"」 얼굴 맞추기";const double tw=text_width(title,FTitle)/s;text(BoxX,14,tw+4,42,title,FTitle,tone::Title);
    const double gx=BoxX+tw+24,gw=1480-gx;const std::wstring own=[] {std::wstring v;for(unsigned k=0;k<art::FaceSizes;++k)if(now.shape.size[k].own)v+=(v.empty()?L"":L"·")+std::wstring(k==0?L"큰":k==1?L"중간":L"작은");return v;}();
    fit_text(gx,12,gw,22,now.airing?std::wstring(now.shape.still?L"숨쉬기를 넣을지 고르세요. 지금은 숨쉬기가 없습니다.":L"두 선으로 얼굴을 나누세요. 노란 선은 턱 아래, 파란 선은 배 쪽에 둡니다."):now.size?std::wstring(L"지금은 「")+size_name[now.size]+L"」만 움직입니다. 다른 두 그림은 그대로입니다.":std::wstring(L"그림의 틀이나 오른쪽 화면 속 얼굴을 끌어서 옮기세요. 휠이나 틀의 모서리로 크기를 바꿉니다."),FBody,tone::Text,DT_LEFT);
    const std::wstring note=!session::message.empty()?session::message:now.airing?std::wstring(now.shape.still?L"그림을 나누지 않고 그대로 씁니다.":L"오른쪽에서 게임 속 움직임을 바로 봅니다. 선이나 점을 끌면 바로 바뀝니다."):now.bare && (now.size?now.shape.kept[now.size-1]!=nullptr:now.shape.untouched())?std::wstring(L"지금 얼굴을 그대로 보여 줍니다. 움직이면 큰 그림에서 새로 잘라 냅니다. 다른 그림 파일을 넣어도 됩니다."):
        !own.empty()?L"따로 맞춘 "+own+L" 그림은 다른 그림을 따라 움직이지 않습니다. 「함께 맞춤」을 누르면 다시 따릅니다.":std::wstring(L"그림을 하나씩 맞추려면 그 줄의 「이 그림만 맞추기」를 누르세요.");
    fit_text(gx,36,gw,22,note,FSmall,session::message.empty()?tone::Muted:tone::AccentHi,DT_LEFT);
    button(1492,14,152,42,now.airing?L"화면 보기":now.shape.still?L"숨쉬기: 없음":L"숨쉬기: 켬",HAct,ActPicBreath,!now.making,now.airing);
    button(1652,14,116,42,now.item>=0?L"목록으로":L"그만두기",HAct,ActPicCancel,!now.making);
    {const Why why(L"그림을 만들고 있습니다. 잠시 기다리세요.");button(1776,14,124,42,now.making?L"만드는 중":now.item>=0?L"이 틀로 하기":L"이 얼굴로 하기",HAct,ActPicDone,!now.making,false,SPrimary);}
    for(unsigned k=0;k<=art::FaceSizes;++k) {button(BoxX+144.0*k,72,136,46,size_name[k],HAct,ActPicSize0+k,true,!now.airing && now.size==k);if(k)fill(BoxX+144.0*k+1,113,134,4,size_ink[k-1]);}
    fill(BoxX,940,ViewW-2*BoxX,1,tone::GoldDim);
    if(now.item<0) {   // the newest pictures of the folder that was looked at last
        const std::vector<int> &v=row_values[LPicFiles];
        for(unsigned i=0;i<6 && i<v.size();++i) {
            const double x=BoxX+96.0*i,y=952;fill(x,y,88,88,tone::Strip);
            const paste::Small &t=paste::thumb(static_cast<unsigned>(v[i]));const bool hv=hovering(HRow,(static_cast<unsigned>(LPicFiles)<<16)|i);
            if(t.px.w) {const double k=std::min(88.0/t.px.w,88.0/t.px.h);blit(t.px.px.data(),static_cast<int>(t.px.w),static_cast<int>(t.px.h),x+(88-t.px.w*k)/2,y+(88-t.px.h*k)/2,t.px.w*k,t.px.h*k);}
            frame(x,y,88,88,hv?tone::White:tone::GoldDim,hv?2:1);hot(x,y,88,88,HRow,(static_cast<unsigned>(LPicFiles)<<16)|i);
        }
        fit_text(BoxX,v.empty()?956:1042,BoxW,22,v.empty()?std::wstring(L"그림 폴더나 내려받기 폴더에 그림을 넣으면 여기에 나옵니다."):now.size?std::wstring(L"그림을 누르면 「")+size_name[now.size]+L"」만 그 그림으로 바꿉니다.":std::wstring(L"그림을 누르면 그 그림으로 바꿉니다."),FTiny,tone::Muted,DT_LEFT);
    } else para(BoxX,956,BoxW,80,L"여러 명을 한꺼번에 만드는 중입니다. 맞춘 틀은 목록에 남고, 얼굴은 목록의 아래 단추로 모두 함께 입힙니다.",FSmall,tone::Muted);
    ox=oy=0;
}
static void view_picture() {   // the box with the picture and the three frames
    using namespace gfx;const Slot at=edited();const paste::Photo &p=*at.photo;ox=-BoxX;oy=-BoxY;
    for(int v=0;v*24<BoxH;++v)for(int u=0;u*24<BoxW;++u)fill(BoxX+u*24,BoxY+v*24,std::min(24.0,BoxW-u*24),std::min(24.0,BoxH-v*24),(u+v)&1?rgb24(0x1D,0x23,0x2D):rgb24(0x25,0x2C,0x38));
    const double w=p.whole.w*now.k,h=p.whole.h*now.k;const art::Image &v=at.keyed && p.view_keyed.w?p.view_keyed:p.view,&i=board.px.w?board.px:v;blit(i.px.data(),static_cast<int>(i.w),static_cast<int>(i.h),now.x,now.y,w,h);
    const About about(AbPerson,now.about&0xFFFFFFu);hot(BoxX,BoxY,BoxW,BoxH,HPhoto,GraspPicture);
    const auto line=[](double x,double y,double wide,double high,uint32_t c) {const double l=std::max(x,BoxX),t=std::max(y,BoxY),r=std::min(x+wide,BoxX+BoxW),b=std::min(y+high,BoxY+BoxH);if(r>l && b>t)fill(l,t,r-l,b-t,c);};
    for(const unsigned k:{0u,1u,2u}) {
        if(!on_board(k))continue;
        const Box b=frame_box(k);const bool live=loose(k),held=m.slide==SlidePhoto && live;const uint32_t c=live?size_ink[k]:mix(tone::Strip,size_ink[k],150);const double d=live?held?4:3:2,fw=b.r-b.l,fh=b.b-b.t;
        for(const double o:{1.0,0.0}) {const uint32_t q=o>0?tone::Ink:c;line(b.l-o,b.t-o,fw+2*o,d+2*o,q);line(b.l-o,b.b-d-o,fw+2*o,d+2*o,q);line(b.l-o,b.t-o,d+2*o,fh+2*o,q);line(b.r-d-o,b.t-o,d+2*o,fh+2*o,q);}
        if(live)for(const double x:{b.l,b.r-d})for(const double y:{b.t,b.b-d}) {line(x-6,y-6,d+12,d+12,tone::Ink);line(x-5,y-5,d+10,d+10,c);}
    }
    for(const unsigned k:{0u,1u,2u}) {   // the names lie over all the lines
        if(!on_board(k))continue;
        const Box b=frame_box(k);const uint32_t c=loose(k)?size_ink[k]:mix(tone::Strip,size_ink[k],150);const wchar_t *const name=size_name[k+1];const double tw=text_width(name,FSmall)/s+14;   // the large one above its left corner, the middle one above its middle, the small one inside at the lower right
        const double tx=k==0?b.l+12:k==1?(b.l+b.r-tw)/2:b.r-tw-12,ty=k==2?b.b-28:b.t-24,nx=std::max(BoxX+2,std::min(BoxX+BoxW-tw-2,tx)),ny=std::max(BoxY+2,std::min(BoxY+BoxH-26,ty));
        const bool hv=hovering(HAct,ActPicSize0+k+1);fill(nx,ny,tw,24,hv?tone::White:c);text(nx,ny,tw,24,name,FSmall,tone::Ink,DT_CENTER);hot(nx,ny,tw,24,HAct,ActPicSize0+k+1);
    }
    ox=oy=0;frame(0,0,BoxW,BoxH,tone::GoldDim);
}
static void draw_window(unsigned at,int n,double x,double y,double w,double h,unsigned grasp) {
    using namespace gfx;const art::Image &i=tile[at];const unsigned k=static_cast<unsigned>(face_screens::looks[n].size);
    if(i.w)lay_pixels(i,x,y,w,h);else {fill(x,y,w,h,tone::Strip);text(x,y,w,h,L"그리는 중",FSmall,tone::Muted,DT_CENTER);}
    const bool held=m.slide==SlidePhoto && grip.what==grasp,hv=hovering(HPhoto,grasp);frame(x,y,w,h,held || hv?size_ink[k]:tone::GoldDim,held || hv?2:1);
    const std::wstring name=face_screens::looks[n].name;const double tw=text_width(name,FSmall)/s+16;fill(x+2,y+h-28,tw,26,tone::Paper);text(x+2,y+h-28,tw,26,name,FSmall,tone::Text,DT_CENTER);
    hot(x,y,w,h,HPhoto,grasp);
}
static void view_row(unsigned k) {
    using namespace gfx;const About about(AbPerson,now.about&0xFFFFFFu);
    fill(0,0,RightW,BarH,tone::Row);fill(0,0,10,BarH,size_ink[k]);const std::wstring name=size_name[k+1];const double tw=text_width(name,FHead)/s;text(22,0,tw+4,BarH,name,FHead,size_ink[k]);
    const bool own=now.shape.size[k].own;fit_text(22+tw+16,0,1138-(22+tw+16)-8,BarH,std::wstring(size_where[k])+(own?on_board(k)?L"   ·   따로 맞춤":L"   ·   다른 그림으로 따로 맞춤":L""),FSmall,own?tone::Text:tone::Muted,DT_LEFT);
    button(1138,2,150,30,L"이 그림만 맞추기",HAct,ActPicSize0+k+1,true,now.size==k+1,SPlain,FSmall);
    for(unsigned i=0;i<3;++i) {const unsigned n=k*3+i;const double x=TileStep*i,y=BarH+4;draw_window(n,static_cast<int>(n),x,y,TileW,TileH,GraspWindow+n);button(x+TileW-62,y+6,56,28,L"크게",HAct,ActPicBig0+n,true,false,SPlain,FSmall);}
}
static void view_big() {
    using namespace gfx;const About about(AbPerson,now.about&0xFFFFFFu);const unsigned k=static_cast<unsigned>(face_screens::looks[big].size);
    fill(0,0,RightW,856,tone::PaperLow);fill(0,0,RightW,BarH,tone::Row);fill(0,0,10,BarH,size_ink[k]);const std::wstring name=std::wstring(size_name[k+1])+L" · "+face_screens::looks[big].name;text(22,0,700,BarH,name,FHead,size_ink[k]);
    button(1138,2,150,30,L"아홉 화면 보기",HAct,ActPicBig0+static_cast<unsigned>(face_screens::Looks),true,false,SPlain,FSmall);
    draw_window(Windows-1,big,0,BarH+4,RightW,BigH,GraspBig);
    para(0,BarH+BigH+16,RightW,60,L"이 화면에서도 얼굴을 끌어서 옮기고 휠로 크기를 바꿀 수 있습니다.",FBody,tone::Text);
}
static void view_bar() {
    using namespace gfx;const About about(AbPerson,now.about&0xFFFFFFu);const Slot at=edited();fill(0,0,RightW,112,tone::PaperLow);
    text(0,0,88,38,L"얼굴 크기",FSmall,tone::Text);button(92,0,40,38,L"−",HAct,ActPicLarger);button(384,0,40,38,L"+",HAct,ActPicSmaller);
    {const double x=SizeX+8,w=SizeW-16,px=x+w*size_at();const bool hv=(m.slide==SlidePhoto && grip.what==GraspSize) || hovering(HPhoto,GraspSize);fill(x,16,w,6,tone::GoldDim);fill(x,16,px-x,6,tone::Accent);plate(px-7,8,14,22,tone::Accent,tone::Gold,hv?tone::White:tone::PlateEdge);hot(SizeX,0,SizeW,38,HPhoto,GraspSize);}
    {const Why why(L"이 그림은 이미 「세 장 함께」의 그림과 틀을 따릅니다.");button(432,0,208,38,now.size?L"함께 맞춤":L"자동 맞춤",HAct,ActPicAuto,!now.size || at.own,false,SPlain,FSmall);}
    key_button(648,0,208,38);
    const Slot &low=now.shape.of(2);const Why why(low.photo->hole?L"이 그림에는 살릴 배경이 없습니다.":L"배경색을 지웠을 때만 고를 수 있습니다. 지금은 그림 그대로 나옵니다.");const bool can=low.keyed && low.photo->keyed.w;
    text(864,0,136,38,L"작은 그림의 배경",FSmall,tone::Text);button(1004,0,138,38,L"하늘",HAct,ActPicSky,can,can && !now.shape.plain,SPlain,FSmall);button(1150,0,138,38,L"그림 그대로",HAct,ActPicPlain,can,can && now.shape.plain,SPlain,FSmall);
    if(now.item>=0) {const Why no(L"여기서는 이 파일의 틀만 맞춥니다. 다른 그림은 얼굴을 입힌 뒤 「다시 맞추기」에서 넣으세요.");button(0,46,208,38,L"다른 그림 파일",HAct,ActPicOther,false,false,SPlain,FSmall);button(216,46,208,38,L"붙여넣기 (Ctrl+V)",HAct,ActPicPaste,false,false,SPlain,FSmall);}
    else {button(0,46,208,38,now.size?L"이 그림만 바꾸기":L"다른 그림 파일",HAct,ActPicOther,!now.making,false,SPlain,FSmall);button(216,46,208,38,L"붙여넣기 (Ctrl+V)",HAct,ActPicPaste,!now.making,false,SPlain,FSmall);}
    {const Why none(L"아직 바꾼 것이 없습니다.");button(432,46,208,38,L"되돌리기 (Ctrl+Z)",HAct,ActPicUndo,!now.steps.empty(),false,SPlain,FSmall);}
    para(648,46,640,44,L"오른쪽 화면은 이 PC의 게임 자료로 편집기가 다시 그린 것입니다.\n정한 뒤에도 「다시 맞추기」로 고칩니다. 「되돌리기」로 전 얼굴을 되찾습니다.",FTiny,tone::Muted);
}
static void view_surfaces(const sedit::World &w,int bw,int bh) {
    using namespace gfx;static const unsigned all[]={SurfFit,SurfFitPic,SurfFitRow0,SurfFitRow0+1,SurfFitRow0+2,SurfFitBar,SurfFitBig};
    if(!view_on()) {for(const unsigned id:all)hide_surface(id);if(!m.pic || now.about>>24!=AbPerson) {stage_drop();air_drop();}return;}
    if(now.airing)air_ask();
    const double dw=bw/s,dh=bh/s;view_x=std::max(0.0,(dw-ViewW)/2);view_y=std::max(0.0,(dh-ViewH)/2);const auto px=[&](double x) {return X(view_x+x);};const auto py=[&](double y) {return X(view_y+y);};
    const Slot at=edited();const paste::Photo &p=*at.photo;now.k=std::min((BoxW-2*BoxRim)/p.whole.w,(BoxH-2*BoxRim)/p.whole.h);now.x=BoxX+(BoxW-p.whole.w*now.k)/2;now.y=BoxY+(BoxH-p.whole.h*now.k)/2;
    board_ask(at,static_cast<unsigned>(std::max(1,X(p.whole.w*now.k))),static_cast<unsigned>(std::max(1,X(p.whole.h*now.k))));stage_ask(static_cast<unsigned>(X(TileW)),static_cast<unsigned>(X(TileH)));
    {std::vector<int> &v=row_values[LPicFiles];v.clear();for(const unsigned f:paste::files)if(v.size()<6)v.push_back(static_cast<int>(f));}
    const unsigned id=now.about&0xFFFFFFu;uint8_t *o=sedit::person_num(w,id);const std::wstring who=o?person_name_of(o):std::wstring(L"이 무장");const auto bits_of=[&] {unsigned b=now.size|(now.making?8u:0u)|(now.item>=0?16u:0u)|(now.bare?32u:0u)|(now.shape.plain?64u:0u)|(at.keyed?128u:0u)|(now.shape.untouched()?256u:0u)|(now.steps.empty()?512u:0u);for(unsigned k=0;k<art::FaceSizes;++k)b|=(now.shape.size[k].own?1024u:0u)<<k|(on_board(k)?8192u:0u)<<k|(now.shape.kept[k]?65536u:0u)<<k|(k==2 && now.shape.of(2).keyed?1u<<20:0u);return b;}();
    const auto key=[&] {Hasher h;h.add(u64(now.about)).add(u64(bits_of)).add(u64((now.shape.still?1u:0u)|(now.airing?2u:0u)|(now.tinted?4u:0u)|(now.shape.curved?16u:0u)|(now.had?32u:0u)));return h;};const bool taken_=m.slide==SlidePhoto;
    {
        Hasher h=key();h.add(who).add(session::message);for(const int f:row_values[LPicFiles])h.add(u64(static_cast<unsigned>(f))).add(u64(paste::thumb(static_cast<unsigned>(f)).px.w));
        put_surface(SurfFit,dw,dh,0,0,h,[&] {const About about(AbPerson,id);view_head(who,dw,dh);},0u);
    }
    if(now.airing) {   // breath1229
        const breath::Curve c=curve_now(now.shape);uint32_t v[breath::Cells];breath::to_cells(c,v);Hasher h=key();h.add(u64(air.flat_rev)).add(u64(taken_?1u+static_cast<unsigned>(pull.hit.line+1)*16u+static_cast<unsigned>(pull.hit.point+1):0u));for(const uint32_t x:v)h.add(u64(x));
        put_surface(SurfFitPic,BoxW,BoxFitH,px(BoxX),py(BoxY),h,[&] {curve_view();},0u);
        put_surface(SurfFitRow0,AirW,AirH,px(RightX),py(RightY),key().add(u64(air.face_rev)),[&] {air_face();},0u);hide_surface(SurfFitRow0+1);hide_surface(SurfFitRow0+2);
        put_surface(SurfFitBig,AirPanelW,856,px(RightX+AirX),py(RightY),key(),[&] {air_panel();},0u);put_surface(SurfFitBar,RightW,112,px(RightX),py(952),key().add(u64(now.steps.empty()?0u:1u)),[&] {air_bar();},0u);return;
    }
    {
        Hasher h=key();h.add(u64(board.rev)).add(u64(taken_));for(unsigned k=0;k<art::FaceSizes;++k) {const Box b=frame_box(k);for(const double v:{b.l,b.t,b.r,b.b})h.add(static_cast<uint64_t>(static_cast<int64_t>(std::floor(v*s+.5))));}
        put_surface(SurfFitPic,BoxW,BoxH,px(BoxX),py(BoxY),h,[&] {view_picture();},0u);
    }
    for(unsigned k=0;k<art::FaceSizes;++k) {
        if(big>=0) {hide_surface(SurfFitRow0+k);continue;}
        Hasher h=key();h.add(u64(taken_?grip.what:99u));for(unsigned i=0;i<3;++i)h.add(u64(tile_rev[k*3+i]));
        put_surface(SurfFitRow0+k,RightW,BarH+4+TileH,px(RightX),py(RightY+RowStep*k),h,[&] {view_row(k);},0u);
    }
    if(big>=0)put_surface(SurfFitBig,RightW,856,px(RightX),py(RightY),key().add(u64(static_cast<unsigned>(big))).add(u64(tile_rev[Windows-1])).add(u64(taken_)),[&] {view_big();},0u);else hide_surface(SurfFitBig);
    put_surface(SurfFitBar,RightW,112,px(RightX),py(952),key().add(u64(static_cast<unsigned>(size_at()*1000))).add(u64(taken_)),[&] {view_bar();},0u);
}
}
static bool fit_view_on() {return photo::view_on();}
