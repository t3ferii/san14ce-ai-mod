// breath1229 「숨쉬기」 of 「얼굴 맞추기」 (user 2026-12-29 「가로선이아니라 원작처럼 곡선으로 따는 기능이 있으면」, 「내가 그림을 곡선으로 나눌 수 있게」): the middle picture with two curves at the
// left, the face breathing at the right. What a curve does: scenario_editor_breath.h; how it gets into the game: scenario_editor_breathing.inl. Included
// by scenario_editor_face_view.inl. The pictures are made by the worker, one at a time.
namespace photo {
constexpr double AirW=600,AirH=849,AirX=620,AirPanelW=668,AirK=BoxFitH/breath::High;   // the breathing face, the words beside it, a pixel of the middle picture at the left
constexpr uint32_t air_ink[breath::Lines]={rgb24(0xFF,0xE0,0x4A),rgb24(0x55,0xD6,0xFF)};
constexpr unsigned GraspCurve=0x40;   // the arg of HPhoto
struct AirMade {std::shared_ptr<const art::Image> of;breath::Curve curve;unsigned w=0,h=0;bool tinted=false;std::shared_ptr<const breath::Pieces> pieces;};
static struct {AirMade have;art::Image face,flat;unsigned face_rev=0,flat_rev=0;bool busy=false,flat_done=false,still_done=false;ULONGLONG next=0;} air;
static struct {breath::Hit hit;breath::Curve from;double x=0,y=0,last_x=0,last_y=0;ULONGLONG last=0;bool moved=false;} pull;
static void air_drop() {if(air.have.of || air.face.w) {const bool busy=air.busy;air={};air.busy=busy;}}
static art::Image tinted_face(const art::Image &face,const breath::Curve &c,bool tint,unsigned w,unsigned h) {   // worker: the picture at the left; which piece is where
    art::Image o=art::scaled(face,w,h);if(!tint)return o;
    static constexpr int ink[3][3]={{70,190,120},{70,130,230},{235,190,60}};const breath::Bounds b=breath::bounds(c);
    for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x) {
        uint8_t *q=o.at(x,y);if(!q[3])continue;
        float k[3];breath::parts_at(b,std::min(breath::Wide-1,static_cast<int>((x+.5)*breath::Wide/w)),static_cast<int>((y+.5)*breath::High/h),k);const float all=std::max(.01f,k[0]+k[1]+k[2]);
        for(int i=0;i<3;++i)q[i]=static_cast<uint8_t>(q[i]*.5f+.5f*(k[0]*ink[0][i]+k[1]*ink[1][i]+k[2]*ink[2][i])/all);
    }
    return o;
}
static void air_ask() {   // edit frame, with every picture of the screen
    if(!now.middle || air.busy)return;
    const breath::Curve c=curve_now(now.shape);const unsigned w=static_cast<unsigned>(gfx::X(AirW)),h=static_cast<unsigned>(gfx::X(AirH)),fw=static_cast<unsigned>(gfx::X(breath::Wide*AirK)),fh=static_cast<unsigned>(gfx::X(breath::High*AirK));
    AirMade want{now.middle,c,w,h,now.tinted && c.on,nullptr};want.curve.on=true;const bool same=air.have.of==want.of && air.have.curve==want.curve && air.have.w==w && air.have.h==h;
    const bool flat=!air.flat_done || air.have.of!=want.of || air.have.tinted!=want.tinted || air.have.w!=w || (want.tinted && !same);const ULONGLONG t=now_ms();
    if(!flat && same && (c.on?t<air.next:air.still_done))return;
    if(same)want.pieces=air.have.pieces;
    air.busy=true;air.next=t+30;const double in=c.on?breath::breath_at(static_cast<double>(t%1000000)/1000):0;const bool still=!c.on;
    struct Out {std::shared_ptr<const breath::Pieces> pieces;art::Image face,flat;};auto out=std::make_shared<Out>();const unsigned mine=turn;
    paste::later([=] {
        out->pieces=want.pieces;if(!out->pieces)out->pieces=std::make_shared<const breath::Pieces>(breath::pieces_of(*want.of,want.curve,w,h));
        out->face.size(w,h);for(unsigned y=0;y<h;++y)for(unsigned x=0;x<w;++x) {uint8_t *q=out->face.at(x,y);const unsigned v=y*26/std::max(1u,h);q[0]=static_cast<uint8_t>(58+v);q[1]=static_cast<uint8_t>(68+v);q[2]=static_cast<uint8_t>(84+v);q[3]=255;}
        breath::draw(out->face,*out->pieces,in);if(flat)out->flat=tinted_face(*want.of,want.curve,want.tinted,fw,fh);
    },[=] {
        air.busy=false;if(mine!=turn || !now.airing || now.middle!=want.of)return;
        air.have=want;air.have.pieces=out->pieces;air.still_done=still;air.face=std::move(out->face);++air.face_rev;if(flat) {air.flat=std::move(out->flat);air.flat_done=true;++air.flat_rev;}
        paste::news=true;
    });
}
static void curve_set(const breath::Curve &c) {if(now.marked!=gesture) {now.marked=gesture;mark();}const bool still=now.shape.still;now.shape.line=c;now.shape.curved=true;now.shape.still=still;++rev;}
static void curve_hand(double x,double y) {   // the button is down; places of the view
    if(now.shape.still)return;   // breath1229-8: 「숨쉬기 없음」 is the picture in one piece: no curves in sight or in reach; they are kept
    const double u=(x-BoxX)/AirK,v=(y-BoxY)/AirK;
    if(!now.held) {
        now.held=true;++gesture;const ULONGLONG t=now_ms();breath::Curve c=curve_now(now.shape);
        if(t-pull.last<450 && std::hypot(u-pull.last_x,v-pull.last_y)<14) {
            pull.last=0;pull.hit={};const breath::Twice did=breath::pressed_twice(c,u,v);
            if(did==breath::Twice::Added || did==breath::Twice::Gone) {curve_set(c);session::say(did==breath::Twice::Added?L"점을 더했습니다. 끌어서 선을 휘게 하세요.":L"점을 없앴습니다.");}
            else if(did==breath::Twice::Full)session::say(L"한 선에는 점을 여덟 개까지 둘 수 있습니다.");else if(did==breath::Twice::Tight)session::say(L"옆 점과 너무 가깝습니다. 조금 떨어진 곳을 두 번 누르세요.");
            else if(did==breath::Twice::End)session::say(L"양 끝의 점은 없앨 수 없습니다.");
            return;
        }
        pull.last=t;pull.last_x=u;pull.last_y=v;pull.x=u;pull.y=v;pull.from=c;pull.hit=breath::hit(c,u,v);pull.moved=false;return;
    }
    if(pull.hit.line<0 || (!pull.moved && std::hypot(u-pull.x,v-pull.y)<2))return;
    pull.moved=true;const breath::Curve c=breath::moved(pull.from,pull.hit,u-pull.x,v-pull.y);if(c!=curve_now(now.shape))curve_set(c);
}
static bool air_act(unsigned code) {   // false = none of these
    switch(code) {
    case ActPicBreath:now.airing=!now.airing;big=-1;pull={};session::message.clear();if(now.airing)draw_again();else air_drop();++rev;return true;
    case ActPicBreathOn:case ActPicBreathOff:
        if(!breathing::install() && code==ActPicBreathOn) {session::say(L"게임의 얼굴 그리는 곳에 연결하지 못했습니다. 다른 모드가 같은 자리를 쓰고 있을 수 있습니다.");return true;}
        if(now.shape.still!=(code==ActPicBreathOff)) {mark();now.shape.still=code==ActPicBreathOff;pull={};session::message.clear();++rev;}return true;
    case ActPicBreathFirst:if(now.shape.curved) {mark();now.shape.curved=false;++rev;session::say(L"두 선을 처음 자리에 놓았습니다.");}else session::say(L"두 선은 이미 처음 자리에 있습니다.");return true;
    case ActPicBreathTint:now.tinted=!now.tinted;++rev;return true;
    default:return false;
    }
}
static void curve_view() {   // the box at the left
    using namespace gfx;ox=-BoxX;oy=-BoxY;const About about(AbPerson,now.about&0xFFFFFFu);
    for(int v=0;v*24<BoxFitH;++v)for(int u=0;u*24<BoxW;++u)fill(BoxX+u*24,BoxY+v*24,std::min(24.0,BoxW-u*24),std::min(24.0,BoxFitH-v*24),(u+v)&1?rgb24(0x1D,0x23,0x2D):rgb24(0x25,0x2C,0x38));
    if(air.flat.w)blit(air.flat.px.data(),static_cast<int>(air.flat.w),static_cast<int>(air.flat.h),BoxX,BoxY,breath::Wide*AirK,breath::High*AirK);else text(BoxX,BoxY,BoxW,BoxFitH,L"그리는 중",FSmall,tone::Muted,DT_CENTER);
    hot(BoxX,BoxY,BoxW,BoxFitH,HPhoto,GraspCurve);
    const breath::Curve c=curve_now(now.shape);const breath::Bounds b=breath::bounds(c);const bool held=m.slide==SlidePhoto && grip.what==GraspCurve;
    for(unsigned l=0;l<breath::Lines && c.on;++l) {
        const double thick=held && pull.hit.line==static_cast<int>(l)?4:3;
        for(const bool under:{true,false}) {double was=b.y[l][0]*AirK;for(double x=0;x<breath::Wide*AirK;x+=1) {const double y=b.y[l][std::min(breath::Wide-1,static_cast<int>(x/AirK))]*AirK,lo=std::min(y,was)-thick/2,hi=std::max(y,was)+thick/2;fill(BoxX+x,BoxY+lo-(under?1:0),1,hi-lo+(under?2:0),under?tone::Ink:air_ink[l]);was=y;}}
        for(size_t i=0;i<c.line[l].size();++i) {const double x=BoxX+breath::shown_x(c.line[l][i])*AirK,y=BoxY+c.line[l][i].y*AirK;const bool at=held && pull.hit.line==static_cast<int>(l) && pull.hit.point==static_cast<int>(i);const double r=at?9:7;fill(x-r-1,y-r-1,2*r+2,2*r+2,tone::Ink);fill(x-r,y-r,2*r,2*r,at?tone::White:air_ink[l]);}
    }
    ox=oy=0;frame(0,0,BoxW,BoxFitH,tone::GoldDim);
}
static void air_face() {using namespace gfx;if(air.face.w)lay_pixels(air.face,0,0,AirW,AirH);else {fill(0,0,AirW,AirH,tone::Strip);text(0,0,AirW,AirH,L"그리는 중",FSmall,tone::Muted,DT_CENTER);}frame(0,0,AirW,AirH,tone::GoldDim);}
static void air_panel() {
    using namespace gfx;const About about(AbPerson,now.about&0xFFFFFFu);const double w=AirPanelW;fill(0,0,w,856,tone::PaperLow);
    text(0,0,w,40,L"숨쉬기",FTitle,tone::Title);
    para(0,46,w,60,L"없음: 그림을 나누지 않습니다. 얼굴이 멈춰 있습니다.\n켬: 원작 무장처럼 숨쉽니다. 무장 정보, 대화, 보고 화면에서 움직입니다.",FSmall,tone::Text);
    const bool on=!now.shape.still;button(0,120,200,44,L"숨쉬기 없음",HAct,ActPicBreathOff,true,!on);button(208,120,200,44,L"숨쉬기 켬",HAct,ActPicBreathOn,true,on);
    fill(0,196,w,1,tone::GoldDim);
    if(!on) {para(0,208,w,120,L"선을 맞출 필요가 없습니다. 오른쪽 위의 「이 얼굴로 하기」를 누르면 끝납니다.\n「숨쉬기 켬」을 누르면 얼굴을 나누는 두 선이 나옵니다.",FSmall,tone::Text);return;}
    fill(0,222,44,6,air_ink[0]);text(58,208,w-58,34,L"노란 선 위: 머리와 어깨. 숨을 쉴 때 조금 올라갑니다.",FSmall,tone::Text);
    fill(0,262,44,6,air_ink[1]);text(58,248,w-58,34,L"두 선 사이: 가슴. 조금 부풀어 오릅니다. 파란 선 아래는 멈춰 있습니다.",FSmall,tone::Text);
    para(0,300,w,130,L"선을 끌면 선 전체가 움직입니다.\n점을 끌면 선이 휩니다.\n선을 두 번 누르면 점이 생기고, 점을 두 번 누르면 없어집니다.\n노란 선을 턱보다 아래에 두세요. 선이 얼굴을 지나가면 얼굴이 갈라져 보일 수 있습니다.",FSmall,tone::Muted);
    button(0,452,200,38,L"처음 모양",HAct,ActPicBreathFirst,now.shape.curved,false,SPlain,FSmall);button(208,452,200,38,L"조각 색 보기",HAct,ActPicBreathTint,true,now.tinted,SPlain,FSmall);
    para(0,506,w,60,L"가운데 그림의 움직임이 게임에서 보이는 크기입니다.",FTiny,tone::Muted);
    if(now.had && now.again)para(0,560,w,60,L"숨쉬기만 고치면 같은 얼굴을 쓰는 다른 무장에게도 바로 적용됩니다.",FTiny,tone::Muted);
}
static void air_bar() {
    using namespace gfx;const About about(AbPerson,now.about&0xFFFFFFu);fill(0,0,RightW,112,tone::PaperLow);button(0,0,208,38,L"아홉 화면 보기",HAct,ActPicBreath,true,false,SPlain,FSmall);
    {const Why none(L"아직 바꾼 것이 없습니다.");button(216,0,208,38,L"되돌리기 (Ctrl+Z)",HAct,ActPicUndo,!now.steps.empty(),false,SPlain,FSmall);}
    para(0,46,900,44,now.shape.still?L"오른쪽 위의 단추를 누르면 멈춘 얼굴로 정해집니다.":L"선을 맞춘 뒤 오른쪽 위의 단추를 누르면 게임에서도 숨을 쉽니다.\n시나리오를 저장하면 함께 저장되고, 공유받은 사람의 게임에서도 움직입니다.",FTiny,tone::Muted);
}
}
