// te1222 the terrain page of the scenario editor (docs/TERRAIN_EDIT_V3_PROPOSAL.md): 땅 칠하기 · 모양 다듬기 · 원작 지형 복사 · 한 칸 자세히.
// Included by scenario_editor_screen.inl inside namespace panel. What a press changes is scenario_editor_shape.inl (ground_edit).
namespace ge=ground_edit;namespace ts=terrain_shape;
enum GroundPage:unsigned {GpPaint=0,GpShape,GpCopy,GpCell};
// ---- pictures (scenario_editor_shapes.h), turned by `turn` radians clockwise
static const std::vector<uint32_t> &art_pixels(unsigned id) {   // ARGB
    static std::vector<uint32_t> all[editor_shapes::Count];std::vector<uint32_t> &out=all[id];
    if(out.empty()) {
        const auto digit=[](char c) {return static_cast<uint32_t>(c>='a'?c-'a'+26:c>='A'?c-'A':c>='0'?c-'0'+52:c=='+'?62:63);};
        const editor_shapes::Art &a=editor_shapes::art[id];const size_t n=static_cast<size_t>(a.w)*static_cast<size_t>(a.h);out.reserve(n);
        for(const char *q=a.px;q[0] && q[1] && q[2] && q[3] && out.size()<n;q+=4) {
            const uint32_t v=digit(q[0])<<18|digit(q[1])<<12|digit(q[2])<<6|digit(q[3]),c=(v>>16)|(v&0xFF00u);
            out.push_back((v&255u)<<24|((c>>11)*255/31)<<16|((c>>5&63u)*255/63)<<8|((c&31u)*255/31));
        }
        out.resize(n);
    }
    return out;
}
static void draw_art(unsigned id,double x,double y,double w,double h,double turn=0,unsigned strength=255) {
    if(id>=editor_shapes::Count)return;
    const std::vector<uint32_t> &px=art_pixels(id);const int aw=editor_shapes::art[id].w,ah=editor_shapes::art[id].h;
    const double cx=(x+gfx::ox+w/2)*gfx::s,cy=(y+gfx::oy+h/2)*gfx::s,dw=w*gfx::s,dh=h*gfx::s,co=std::cos(turn),si=std::sin(turn),reach=turn!=0?std::hypot(dw,dh)/2:0;
    const double rx=turn!=0?reach:dw/2,ry=turn!=0?reach:dh/2;const int sub=std::max(1,std::min(4,static_cast<int>(std::ceil(aw/std::max(1.0,dw)))+1));
    for(int j=std::max(0,static_cast<int>(cy-ry));j<=std::min(gfx::height-1,static_cast<int>(cy+ry));++j)for(int i=std::max(0,static_cast<int>(cx-rx));i<=std::min(gfx::width-1,static_cast<int>(cx+rx));++i) {
        unsigned r=0,g=0,b=0,a=0;
        for(int v=0;v<sub;++v)for(int u=0;u<sub;++u) {
            const double ax=i+(u+0.5)/sub-cx,ay=j+(v+0.5)/sub-cy,ux=(ax*co+ay*si)/dw+0.5,uy=(-ax*si+ay*co)/dh+0.5;
            if(ux<0 || uy<0 || ux>=1 || uy>=1)continue;
            const uint32_t p=px[static_cast<size_t>(uy*ah)*static_cast<size_t>(aw)+static_cast<size_t>(ux*aw)];const unsigned k=p>>24;
            r+=(p>>16&255u)*k;g+=(p>>8&255u)*k;b+=(p&255u)*k;a+=k;
        }
        if(!a)continue;
        uint32_t &to=gfx::bits[static_cast<size_t>(j)*static_cast<size_t>(gfx::width)+static_cast<size_t>(i)];
        to=gfx::mix(to&0xFFFFFFu,rgb24(static_cast<uint8_t>(r/a),static_cast<uint8_t>(g/a),static_cast<uint8_t>(b/a)),a/static_cast<unsigned>(sub*sub)*strength/255u);
    }
}
// ---- names
static const struct {const wchar_t *name,*help;} shape_words[ts::ShapeCount]={
    {L"평평",L"고른 칸을 모두 같은 높이로 평평하게 합니다."},{L"비탈",L"한쪽에서 다른 쪽으로 고르게 기웁니다."},
    {L"휜 비탈",L"위와 아래는 완만하고 가운데가 가파릅니다."},{L"절벽",L"반은 높고 반은 낮으며 그 사이가 가파르게 떨어집니다."},
    {L"산기슭",L"거의 평평하고 높은 쪽 끝만 솟아 산으로 이어집니다."},{L"벼랑 끝",L"거의 다 높고 낮은 쪽 끝에서 뚝 떨어집니다."},
    {L"내리막 능선",L"높은 쪽에서 낮은 쪽으로 뻗어 내려가는 산등성이입니다."},{L"내리막 골",L"높은 쪽에서 낮은 쪽으로 내려가는 골짜기입니다."},
    {L"산등성이",L"가운데가 길게 솟고 양옆이 낮습니다."},{L"골짜기",L"가운데가 길게 꺼지고 양옆이 높습니다."},{L"언덕",L"가운데가 둥글게 솟습니다."},{L"웅덩이",L"가운데가 둥글게 꺼집니다."},
    {L"모서리 솟음",L"한 모서리만 솟습니다."},{L"모서리 꺼짐",L"한 모서리만 꺼집니다."},{L"고갯마루",L"양옆이 높고 앞뒤로 내려가 길이 넘어가는 자리입니다."},
    {L"물가",L"한쪽은 뭍이고 다른 쪽은 물에 잠깁니다. 칸 가운데는 물 위에 남습니다."}};
static const struct {unsigned value;const wchar_t *name;unsigned terrain;uint32_t rgb;} pattern_words[16]={   // value = the material of the ground map + 1
    {0,L"자동",0,rgb24(0x55,0x45,0x35)},{1,L"풀밭",1,0},{2,L"모래",3,0},{3,L"큰길",2,0},{4,L"산길 흙",11,0},{5,L"숲 바닥",5,0},{6,L"산",9,0},{7,L"바위",19,0},{8,L"습지",4,0},{9,L"독늪",7,0},{10,L"물 바닥",13,0},
    {11,L"농지",0,rgb24(0xA8,0x94,0x4C)},{12,L"길가 흙",0,rgb24(0x9A,0x7C,0x54)},{13,L"습지 얼룩",0,rgb24(0x5C,0x68,0x48)},{14,L"자갈",0,rgb24(0x9C,0x94,0x84)},{17,L"독늪 얼룩",0,rgb24(0x58,0x50,0x60)}};
static const wchar_t *pattern_name(unsigned value) {for(const auto &p:pattern_words)if(p.value==value)return p.name;return L"";}
static std::wstring over_water(float h) {return std::isfinite(h)?height_text(static_cast<int>(std::lround(h))):std::wstring(L"?");}
// ---- map places. A map unit is 1/100 of a height map pixel; the scene has its own scale (map_draw::grid).
static bool rows_down() {   // a higher row lies lower on the screen
    float mat[16],a[3],b[3];const unsigned c=sedit::MapSide*100+100;
    if(!map_draw::read_camera(mat) || !map_draw::cell_world(c,a) || !map_draw::cell_world(c+sedit::MapSide,b))return true;
    const map_draw::P2 p=map_draw::project(mat,{a[0],a[1],a[2]},1,1),q=map_draw::project(mat,{b[0],b[1],b[2]},1,1);return !p.ok || !q.ok || q.y>=p.y;
}
static map_draw::P3 scene_place(ts::Point p,float y) {
    const map_draw::Grid &g=map_draw::grid();const ts::Point o=ts::centre_of(0u);
    return {g.x0+static_cast<float>((p.x-o.x)/702.0)*g.dx,y,g.z0+(g.even_down?g.dz/2:0.0f)+static_cast<float>((p.z-o.z)/ts::RowStep)*g.dz};
}
static ts::Point map_place(float x,float z) {
    const map_draw::Grid &g=map_draw::grid();const ts::Point o=ts::centre_of(0u);
    return {o.x+(x-g.x0)/g.dx*702.0,o.z+(z-g.z0-(g.even_down?g.dz/2:0.0f))/g.dz*ts::RowStep};
}
static bool cursor_place(unsigned hex,ts::Point &out) {   // the ground under the cursor, on the level of the cell under it
    if(hex>=sedit::HexCount)return false;
    out=ts::centre_of(hex);float mat[16],at[3];int bw=0,bh=0;
    AcquireSRWLockShared(&lock);bw=buffer_w;bh=buffer_h;ReleaseSRWLockShared(&lock);
    if(bw<1 || bh<1 || !map_draw::grid().ok || !map_draw::read_camera(mat) || !map_draw::cell_world(hex,at))return true;
    const double nx=(InterlockedCompareExchange(&cursor_bx,0,0)+0.5)/bw*2-1,ny=1-(InterlockedCompareExchange(&cursor_by,0,0)+0.5)/bh*2,y=at[1];
    const double a=mat[0]-nx*mat[3],b=mat[8]-nx*mat[11],c=nx*(y*mat[7]+mat[15])-(y*mat[4]+mat[12]);
    const double d=mat[1]-ny*mat[3],e=mat[9]-ny*mat[11],f=ny*(y*mat[7]+mat[15])-(y*mat[5]+mat[13]),det=a*e-b*d;
    if(std::fabs(det)<1e-9)return true;
    const ts::Point p=map_place(static_cast<float>((c*e-b*f)/det),static_cast<float>((a*f-c*d)/det));
    if(ts::cell_at(p.x,p.z)==static_cast<int>(hex))out=p;   // the cell the game says is the one that counts
    return true;
}
// ---- sliders: a press or a drag on the bar, the number beside it is typed or stepped with the wheel
enum SlideId:unsigned {SlDifference=0,SlLift,SlRough,SlSeam,SlHandle,SlStep,SlLevel,Slides};
static void turn_to(double degrees);
struct Track {double x=0,w=0;int lo=0,hi=0,step=1;bool on=false;};
static Track tracks[Slides];
static float detail_h[ts::Handles];static bool detail_ok;
static int slide_value(unsigned id) {
    const ge::Values &v=ge::picked.v;
    switch(id) {
    case SlDifference:return v.difference;case SlLift:return v.lift;
    case SlRough:return v.rough>=0?v.rough:static_cast<int>(ts::RoughNormal);case SlSeam:return v.seam>=0?v.seam:static_cast<int>(ts::SeamNormal);
    case SlHandle:return detail_ok?static_cast<int>(std::lround(detail_h[m.handle])):0;
    case SlStep:return m.brush_step;default:return m.brush_level;
    }
}
static bool heavy() {return ge::picked.cells.size()>40;}   // then a drag shows its result when the mouse rests or lets go
static bool slide_due;
static void picked_changed() {   // the values of the page went over: at once, or inside the open drag
    ++rev;++map_rev;
    if(m.slide && heavy()) {slide_due=true;return;}
    if(m.slide)ge::picked_apply();else {end_stroke();ge::picked_apply();end_stroke();}
}
static void slide_set(unsigned id,int value) {
    if(id>=Slides)return;
    static const int lo[Slides]={-3000,-6000,0,0,-450,10,-450},hi[Slides]={3000,6000,static_cast<int>(ts::RoughSteps),static_cast<int>(ts::SeamSteps)-1,6450,1000,6450};
    value=std::max(lo[id],std::min(hi[id],value));if(value==slide_value(id))return;
    if(id<=SlSeam && !ge::picked_fresh())return;
    ge::Values &v=ge::picked.v;++rev;
    switch(id) {
    case SlDifference:v.difference=value;if(v.shape>=0)picked_changed();break;
    case SlLift:v.lift=value;picked_changed();break;
    case SlRough:v.rough=value;picked_changed();break;
    case SlSeam:v.seam=value;picked_changed();break;
    case SlHandle:
        if(!m.slide)end_stroke();
        ge::set_handle(m.detail,m.handle,value);
        if(!m.slide)end_stroke();
        detail_ok=ge::handles_of(m.detail,detail_h);++map_rev;break;
    case SlStep:m.brush_step=value;break;
    default:m.brush_level=value;break;
    }
}
static void slide(double y,const wchar_t *name,unsigned id,int lo,int hi,int step,const std::wstring &value_text,bool enabled,const wchar_t *left=nullptr,const wchar_t *right=nullptr) {
    using namespace gfx;
    text(24,y,82,28,name,FSmall,enabled?tone::Text:tone::Off);
    const bool ends=left!=nullptr;const double x=ends?146:108,w=ends?196:266;const int v=slide_value(id);const double at=std::max(0.0,std::min(1.0,static_cast<double>(v-lo)/(hi-lo)));
    if(ends) {text(104,y,40,28,left,FTiny,tone::Muted,DT_RIGHT);text(x+w+4,y,40,28,right,FTiny,tone::Muted);}
    fill(x,y+11,w,6,enabled?tone::Field:tone::Row);frame(x,y+11,w,6,enabled?tone::GoldDim:tone::Row);
    if(lo<0 && hi>0)fill(x+w*(-lo)/(hi-lo),y+7,1,14,tone::GoldDim);   // where 0 is
    tracks[id]=Track{x,w,lo,hi,step,enabled};
    if(enabled) {draw_art(editor_shapes::Knob,x+w*at-7,y,14,28);hot(x-6,y,w+12,28,HSlide,id);}
    if(ends)text(388,y,68,28,value_text,FNum,enabled?tone::Text:tone::Off,DT_CENTER);
    else num_box(384,y,72,SlideArg+id,v,lo,hi,enabled,value_text,FNum);
}
static void slide_follow() {   // while the button is down
    if(!m.slide)return;
    AcquireSRWLockShared(&lock);const int px=pix_x,py=pix_y;ReleaseSRWLockShared(&lock);
    if(gfx::s<=0)return;
    const double cx=(InterlockedCompareExchange(&cursor_bx,0,0)-px)/gfx::s,cy=(InterlockedCompareExchange(&cursor_by,0,0)-py)/gfx::s;
    if(m.slide==SlidePhoto && fit_view_on()) {photo::hand(InterlockedCompareExchange(&cursor_bx,0,0),InterlockedCompareExchange(&cursor_by,0,0));return;}   // edui1227
    if(m.slide==SlidePhoto) {if(!photo::now.held) {photo::now.held=true;photo::grab(cx,cy);} else photo::follow(cx,cy);return;}   // audit1226-31
    if(m.slide==SlideWall) {wall_follow(cx);return;}   // edui1227-5
    if(m.slide==SlidePenta) {penta_follow(cx,cy);return;}
    if(m.slide==SlideYears) {years_follow(cx);return;}
    if(m.slide<=Slides) {
        const unsigned id=m.slide-1;const Track &t=tracks[id];if(!t.on)return;
        const double f=std::max(0.0,std::min(1.0,(cx-t.x)/t.w));slide_set(id,static_cast<int>(std::lround((t.lo+f*(t.hi-t.lo))/t.step))*t.step);
    } else if(m.slide==SlideDial) {
        const double dx=cx-dial_x,dy=cy-dial_y;if(std::hypot(dx,dy)>8)turn_to(std::atan2(rows_down()?dy:-dy,dx)*180/3.14159265358979323846);
    } else if(m.slide==SlideHandle)slide_set(SlHandle,m.slide_from+static_cast<int>(std::lround((m.slide_y-cy)*0.6))*10);
    if(slide_due) {
        static LONG lx,ly;static ULONGLONG since;const LONG x=InterlockedCompareExchange(&cursor_bx,0,0),y=InterlockedCompareExchange(&cursor_by,0,0);const ULONGLONG now=now_ms();
        if(x!=lx || y!=ly) {lx=x;ly=y;since=now;} else if(now-since>200) {slide_due=false;ge::picked_apply();}
    }
}
static void slide_end() {   // let go, a window over the editor, another page
    if(!m.slide)return;
    if(slide_due) {slide_due=false;ge::picked_apply();}
    if(m.slide==SlidePhoto) {m.slide=0;photo::now.held=false;++rev;return;}
    if(m.slide==SlideWall) {m.slide=0;wall_let_go();++rev;return;}
    if(m.slide==SlidePenta || m.slide==SlideYears) {const unsigned was=m.slide;m.slide=0;card_let_go(was);++rev;return;}
    m.slide=0;end_stroke();++rev;
}
static void turn_to(double degrees) {   // the high side, in steps of 15
    double a=std::round(degrees/15)*15;while(a<0)a+=360;while(a>=360)a-=360;
    if(!ge::picked_fresh() || a==ge::picked.v.angle)return;
    ge::picked.v.angle=a;if(ge::picked.v.shape>=0)picked_changed();else {++rev;++map_rev;}
}
static void choose_shape(int shape,bool fit) {
    if(ge::picked.cells.empty()) {m.tool=ToolPick;session::say(L"「칸 고르기」를 켰습니다. 지도에서 다듬을 칸을 고른 뒤 모양을 누르세요.");return;}
    if(!ge::picked_fresh()) {session::say(L"이 지도의 원작 높이를 아직 읽지 못했습니다. 잠시 뒤에 다시 누르세요.");return;}
    ge::Values &v=ge::picked.v;v.shape=shape;v.fit=fit;v.equal=false;v.like=ts::NoSource;m.shape_like.clear();picked_changed();
    if(fit)m.shape_like=ge::picked_like(5);
}
// ---- the page
static ts::Point picked_middle() {
    ts::Point p{0,0};for(unsigned h:ge::picked.cells) {const ts::Point c=ts::centre_of(h);p.x+=c.x;p.z+=c.z;}
    const double n=static_cast<double>(std::max<size_t>(1,ge::picked.cells.size()));return {p.x/n,p.z/n};
}
static const wchar_t *side_word(double angle,bool down) {   // on the screen
    static const wchar_t *const words[8]={L"오른쪽",L"오른쪽 아래",L"아래쪽",L"왼쪽 아래",L"왼쪽",L"왼쪽 위",L"위쪽",L"오른쪽 위"};
    const double a=down?angle:360-angle;return words[static_cast<unsigned>(std::lround(a/45))%8u];
}
static double ground_height_of() {
    switch(m.ground) {
    case GpShape:return 822;case GpCopy:return 560;case GpCell:return 700;
    default:return m.natural_mode?530:712;
    }
}
static void cell_picture(unsigned hex,double x,double y,double w,double h) {   // an original cell seen from above, lit from the upper left
    constexpr unsigned N=40;struct Pic {float h[N*N];uint8_t mat[N*N];bool ok=false;};static std::map<unsigned,Pic> kept;if(kept.size()>200)kept.clear();
    auto it=kept.find(hex);
    if(it==kept.end()) {
        it=kept.emplace(hex,Pic{}).first;const San14TerrainMarksV2Shape *t=marks::shape_link();
        it->second.ok=t && t->original_picture && t->original_picture(hex,N,it->second.h,it->second.mat);
    }
    const Pic &p=it->second;gfx::fill(x,y,w,h,tone::Row);if(!p.ok) {kept.erase(it);return;}
    static const uint32_t colours[17]={rgb24(0x8E,0x9A,0x58),rgb24(0xC8,0xB4,0x7C),rgb24(0xB0,0x96,0x68),rgb24(0xA0,0x86,0x5C),rgb24(0x56,0x70,0x3C),rgb24(0x86,0x7C,0x58),rgb24(0x8A,0x82,0x74),rgb24(0x66,0x74,0x50),
        rgb24(0x60,0x58,0x68),rgb24(0x7C,0x78,0x60),rgb24(0xA8,0x94,0x4C),rgb24(0x9A,0x7C,0x54),rgb24(0x5C,0x68,0x48),rgb24(0x9C,0x94,0x84),rgb24(0x80,0x80,0x70),rgb24(0x80,0x80,0x70),rgb24(0x58,0x50,0x60)};
    const bool down=rows_down();const int x0=gfx::XP(x),y0=gfx::Y(y),n=gfx::X(w),k=gfx::X(h);
    for(int j=0;j<k;++j)for(int i=0;i<n;++i) {
        const int px=x0+i,py=y0+j;if(px<0 || py<0 || px>=gfx::width || py>=gfx::height)continue;
        const double fx=(i+0.5)/n*(N-1),fz=(down?(j+0.5)/k:1-(j+0.5)/k)*(N-1);const unsigned u=std::min(N-2,static_cast<unsigned>(fx)),v=std::min(N-2,static_cast<unsigned>(fz));const float a=static_cast<float>(fx-u),b=static_cast<float>(fz-v);
        const float *q=p.h+v*N+u;const float here=(q[0]*(1-a)+q[1]*a)*(1-b)+(q[N]*(1-a)+q[N+1]*a)*b,sx=(q[1]-q[0])*(1-b)+(q[N+1]-q[N])*b,sz=((q[N]-q[0])*(1-a)+(q[N+1]-q[1])*a)*(down?1.0f:-1.0f);
        const float light=std::max(0.35f,std::min(1.55f,1.0f+(sx+sz)/70.0f));uint32_t c=colours[p.mat[static_cast<unsigned>(fz+0.5)*N+static_cast<unsigned>(fx+0.5)]%17];
        const auto lit=[&](unsigned s) {return static_cast<uint8_t>(std::min(255.0f,static_cast<float>(c>>s&255u)*light));};c=rgb24(lit(16),lit(8),lit(0));
        if(here<ge::SeaLevel)c=gfx::mix(c,rgb24(0x34,0x62,0x8C),170);
        gfx::bits[static_cast<size_t>(py)*static_cast<size_t>(gfx::width)+static_cast<size_t>(px)]=c;
    }
}
static void body_ground_paint() {
    using namespace gfx;
    button(24,118,212,32,L"지형 골라 칠하기",HAct,ActGroundTile,true,!m.natural_mode);button(244,118,212,32,L"어울림 땅",HAct,ActGroundNatural,true,m.natural_mode);
    if(m.natural_mode) {oy=-74;bottom=BodyBottom;body_natural();return;}
    unsigned count=0;const sedit::BrushGroup *groups=sedit::brush_groups(count);unsigned i=0;
    for(unsigned g=0;g<count;++g)for(unsigned k=0;k<3;++k)if(const unsigned id=groups[g].ids[k]) {
        const double x=24+(i%6)*72.0,y0=160+(i/6)*86.0;const bool sel=m.terrain==id && m.tool==ToolTerrain,hv=hovering(HSwatch,id);++i;   // baseid-76: pictures, 6 in a row
        if(sel)fill(x+1,y0-1,70,84,tone::RowSel);
        if(!terrain_picture(id,x+4,y0+2,64,sel?tone::AccentHi:hv?tone::Gold:tone::GoldDim,sel?3:hv?2:1))fill(x+4,y0+2,64,55,sedit::terrain_info(id).rgb);
        text(x,y0+59,72,22,sedit::terrain_info(id).name,FSmall,sel?tone::AccentHi:hv?tone::Title:tone::Text,DT_CENTER);
        hot(x+1,y0-1,70,84,HSwatch,id);if(sel)chosen_spot(HSwatch,id);
    }
    const double y=160+((i+5)/6)*86.0+8;
    radius_row(y);look_row(y+44);
    {const Why why(L"들고 있는 붓이 없습니다. 위에서 지형을 고르면 붓을 듭니다.");button(24,y+92,432,34,L"붓 내려놓기",HTool,ToolNone,m.tool!=ToolNone);}
    para(24,y+134,432,700-(y+134),L"지형을 고르고 지도를 누른 채 끄세요. 칠한 칸은 높이와 물가까지 새 땅에 맞게 다시 만들어집니다. Alt+클릭은 그 칸의 지형을 가져옵니다.",FSmall,tone::Muted);
}
static void body_shape_tab() {
    using namespace gfx;
    const bool have=!ge::picked.cells.empty();const ge::Values &v=ge::picked.v;const Why why(L"먼저 지도에서 다듬을 칸을 고르세요.");
    for(unsigned k=0;k<18;++k) {   // 자동, 그대로, then the sixteen
        const double x=24+(k%6)*72.0,y=378+(k/6)*68.0;const bool sel=have && (k==0?v.fit:k==1?!v.fit && v.shape<0:v.shape==static_cast<int>(k)-2),hv=hovering(HShape,k);
        fill(x+1,y,70,66,sel?tone::RowSel:tone::Row);frame(x+1,y,70,66,sel?tone::AccentHi:hv?tone::Gold:tone::GoldDim,sel?2:1);
        if(k<2)draw_icon(k?editor_icons::ChangeGround:editor_icons::EdgeSoft,x+18,y+6,36,have?tone::Accent:tone::Off);else draw_art(k-2,x+6,y,60,48,0,have?255:110);
        text(x+1,y+46,70,18,k==0?L"둘레에 맞춤":k==1?L"원래 모양":shape_words[k-2].name,FTiny,!have?tone::Off:sel?tone::Title:tone::Text,DT_CENTER);
        hot(x+1,y,70,66,HShape,k);if(sel)chosen_spot(HShape,k);   // with no cell chosen it turns 「칸 고르기」 on
    }
    if(have && v.fit) {
        text(24,590,432,24,L"비슷한 원작 땅 (누르면 그 땅의 굴곡을 씁니다)",FSmall,tone::Text);
        for(size_t i=0;i<m.shape_like.size() && i<5;++i) {
            const double x=24+static_cast<double>(i)*88.0;const bool sel=v.like==m.shape_like[i] || (v.like==ts::NoSource && !i),hv=hovering(HLike,static_cast<unsigned>(i));
            cell_picture(m.shape_like[i],x,618,80,70);frame(x,618,80,70,sel?tone::AccentHi:hv?tone::Gold:tone::GoldDim,sel?3:1);hot(x,618,80,70,HLike,static_cast<unsigned>(i));
        }
        if(m.shape_like.empty())text(24,618,432,28,L"비슷한 원작 땅을 찾지 못했습니다.",FSmall,tone::Muted);
        return;
    }
    const bool turning=have && v.shape>=0 && ts::turns(static_cast<unsigned>(v.shape)),down=rows_down();
    dial_x=79;dial_y=645;draw_art(editor_shapes::Dial,24,590,110,110,0,turning?255:90);
    if(turning) {const double a=(down?v.angle:-v.angle)*3.14159265358979323846/180;draw_art(editor_shapes::Arrow,dial_x-34,dial_y-34,68,68,a+3.14159265358979323846/2);hot(24,590,110,110,HDial,0);}
    else locked(24,590,110,110,have?L"이 모양에는 방향이 없습니다.":L"먼저 지도에서 다듬을 칸을 고르세요.");
    text(150,590,306,24,turning?std::wstring(L"높은 쪽: ")+side_word(v.angle,down):std::wstring(L"높은 쪽"),FSmall,turning?tone::Text:tone::Off);
    text(150,616,120,28,L"높이 차",FSmall,have && v.shape>0?tone::Text:tone::Off);
    {   // the slider beside the dial is narrower
        const bool on=have && v.shape>0;const double x=212,w=162;const int lo=-1000,hi=1000;const double at=std::max(0.0,std::min(1.0,static_cast<double>(v.difference-lo)/(hi-lo)));
        fill(x,627,w,6,on?tone::Field:tone::Row);frame(x,627,w,6,on?tone::GoldDim:tone::Row);fill(x+w/2,623,1,14,tone::GoldDim);tracks[SlDifference]=Track{x,w,lo,hi,10,on};
        if(on) {draw_art(editor_shapes::Knob,x+w*at-7,616,14,28);hot(x-6,616,w+12,28,HSlide,SlDifference);}
        const Why flat(have?L"이 모양에는 높이 차가 없습니다.":L"먼저 지도에서 다듬을 칸을 고르세요.");num_box(384,616,72,SlideArg+SlDifference,v.difference,-3000,3000,on,std::to_wstring(v.difference),FNum);
    }
    para(150,648,306,54,turning?L"방향판을 끌거나, 지도에서 고른 칸을 누른 채 높은 쪽으로 끄세요.":L"칸을 고르고 모양을 누르면 고른 칸 전체가 한 모양이 됩니다.",FSmall,tone::Muted);
}
static void body_height_tab() {
    using namespace gfx;
    const bool have=!ge::picked.cells.empty();const ge::Values &v=ge::picked.v;const bool own=v.shape<0 && !v.fit;
    {const Why why(have?L"「모양」에서 고른 모양을 쓰는 중입니다. 「원래 모양」으로 바꾸면 고를 수 있습니다.":L"먼저 지도에서 다듬을 칸을 고르세요.");
     button(24,380,212,34,L"모양 그대로 움직이기",HAct,ActKeepForm,have && own,have && own && !v.equal);button(244,380,212,34,L"모두 같은 높이로",HAct,ActEqualForm,have && own,have && own && v.equal);}
    const Why none(L"먼저 지도에서 다듬을 칸을 고르세요.");
    slide(424,L"올리고 내리기",SlLift,-1000,1000,10,height_text(v.lift),have);
    static const wchar_t *const seams[5]={L"아주 좁게",L"좁게",L"보통",L"넓게",L"아주 넓게"};const int rough=slide_value(SlRough),seam=slide_value(SlSeam);
    slide(460,L"칸 안 굴곡",SlRough,0,static_cast<int>(ts::RoughSteps),1,rough==10?std::wstring(L"원래"):std::to_wstring(rough*10)+L"%",have,L"평평",L"거칠게");
    slide(496,L"이음새",SlSeam,0,static_cast<int>(ts::SeamSteps)-1,1,seams[std::max(0,std::min(4,seam))],have,L"좁게",L"넓게");
    fill(24,538,432,1,tone::GoldDim);text(24,546,432,26,L"거점 자리",FHead,tone::Title);
    icon_button(24,578,432,38,editor_icons::CastlePad,pads_off()?L"옮긴 거점 자리 자동 평탄화: 끔":L"옮긴 거점 자리 자동 평탄화: 켬",HAct,ActPadsTurn,true,!pads_off(),false);
    icon_button(24,622,432,38,editor_icons::CastleProtect,L"거점 골라 평평하게",HAct,ActPadPick,true,m.tool==ToolPadPick,false);
}
static void body_pattern_tab() {
    using namespace gfx;
    static const wchar_t *const how[3]={L"칸 전체",L"여섯 조각",L"작은 붓"};static const unsigned acts[3]={ActPatternCell,ActPatternSixth,ActPatternBrush};
    for(unsigned k=0;k<3;++k)button(grid_x(3,k),380,grid_w(3),34,how[k],HAct,acts[k],true,m.pattern_how==k);
    for(unsigned k=0;k<16;++k) {
        const auto &p=pattern_words[k];const double x=24+(k%4)*109.0,y=424+(k/4)*44.0;const bool sel=m.tool==ToolPattern && m.pattern==p.value;
        button(x,y,105,40,L"",HPattern,p.value,true,sel);if(!p.terrain || !terrain_picture(p.terrain,x+5,y+8,28,tone::GoldDim,1)) {fill(x+6,y+9,24,22,p.rgb);frame(x+6,y+9,24,22,tone::GoldDim);}
        text(x+36,y,68,40,p.name,FTiny,sel?tone::Title:tone::Text);
    }
    para(24,606,432,88,L"무늬만 바뀌고 지형·이동력은 그대로입니다. 「자동」은 직접 칠한 무늬를 지우고 땅에 맞는 무늬로 돌립니다. 작은 붓은 붓 크기에 따라 굵어집니다.",FSmall,tone::Muted);
}
static void body_ground_shape() {
    using namespace gfx;
    if(!edit::stroke_open)ge::picked_fresh();   // after 되돌리기 or a brush: the values count from the ground as it is now
    static const struct {unsigned icon;const wchar_t *word;} brushes[ge::Brushes]={{editor_icons::Flatten,L"평평하게"},{editor_icons::Raise,L"올리기"},{editor_icons::Lower,L"내리기"},{editor_icons::HeightPick,L"높이 칠하기"},{editor_icons::Smooth,L"부드럽게"}};
    for(unsigned k=0;k<ge::Brushes;++k)icon_button(24+k*87.0,116,84,60,brushes[k].icon,brushes[k].word,HAct,ActBrushFlatten+k,true,m.tool==ToolShape && m.shape==k,true);
    if(m.tool==ToolShape && m.shape==ge::BrushHeight)slide(182,L"칠할 높이",SlLevel,-450,3000,10,height_text(m.brush_level),true);
    else {const Why why(L"「올리기」나 「내리기」 붓을 고르면 정할 수 있습니다.");slide(182,L"한 번에",SlStep,10,1000,10,std::to_wstring(m.brush_step),m.tool==ToolShape && (m.shape==ge::BrushRaise || m.shape==ge::BrushLower));}
    radius_row(216);
    fill(24,256,432,1,tone::GoldDim);
    const size_t n=ge::picked.cells.size();
    text(24,262,250,28,L"칸을 골라 다듬기",FHead,tone::Title);text(236,262,220,28,n?L"고른 칸 "+std::to_wstring(n)+L"개":std::wstring(L"고른 칸 없음"),FSmall,n?tone::AccentHi:tone::Muted,DT_RIGHT);
    icon_button(24,294,212,36,editor_icons::Hex,L"칸 고르기",HAct,ActPickCells,true,m.tool==ToolPick,false);
    {const Why why(L"고른 칸이 없습니다.");button(244,294,212,36,L"고른 칸 풀기",HAct,ActUnpick,n!=0);}
    static const wchar_t *const tabs[3]={L"모양",L"높이·굴곡",L"바닥 무늬"};for(unsigned k=0;k<3;++k)button(grid_x(3,k),338,grid_w(3),32,tabs[k],HAct,ActShapeTab0+k,true,m.shape_tab==k);
    if(m.shape_tab==0)body_shape_tab();else if(m.shape_tab==1)body_height_tab();else body_pattern_tab();
    fill(24,706,432,1,tone::GoldDim);
    {const Why why(L"먼저 지도에서 다듬을 칸을 고르세요.");icon_button(24,714,212,38,editor_icons::RetouchAll,L"처음 모습으로",HAct,ActFirstForm,n!=0,false,false);}
    const size_t bad=ge::amiss_cells().size();
    {const Why why(L"땅과 그림이 어긋난 칸이 없습니다.");icon_button(244,714,212,38,editor_icons::JoinCells,bad?L"어긋난 칸 맞추기 "+std::to_wstring(bad):std::wstring(L"어긋난 칸 맞추기"),HAct,ActSettle,bad!=0,false,false);}
    para(24,760,432,46,L"높이는 수면이 0입니다. 평지는 약 +350, 중산은 약 +1000입니다. Alt+클릭은 그 칸의 높이를 가져옵니다.",FSmall,tone::Muted);
}
static void body_ground_copy() {
    using namespace gfx;
    const bool have=copy_source<sedit::HexCount;
    icon_button(24,118,212,64,editor_icons::CopyRegion,L"원작 지형 가져오기",HAct,ActCopyPickTool,true,m.tool==ToolCopyPick,true);
    {const Why why(L"먼저 「원작 지형 가져오기」로 가져올 곳을 고르세요.");icon_button(244,118,212,64,editor_icons::PasteRegion,L"붙이기",HAct,ActCopyPasteTool,have,m.tool==ToolCopyPaste,true);}
    std::wstring where=L"아직 가져온 곳이 없습니다. 「원작 지형 가져오기」를 누르고 지도에서 가져올 곳을 누르세요.";
    if(have) {
        const sedit::World w=game_world();uint8_t *h=sedit::hex_at(w,copy_source);const unsigned a=h?sedit::field<uint16_t>(h,sedit::off::HexArea):0u;
        where=(a?L"가져온 곳: 「"+area_label(w,a)+L"」 · ":std::wstring(L"가져온 곳: "))+sedit::terrain_info(original_terrain_of(w,copy_source)).name;
        if(ge::originals())where+=L" · 높이 "+over_water(ge::original_map.centre[copy_source]-ge::SeaLevel);
        cell_picture(copy_source,24,192,92,80);frame(24,192,92,80,tone::Gold);
    }
    para(have?128:24,194,have?328:432,76,where,FSmall,have?tone::Text:tone::Muted);
    radius_row(284);look_row(328);
    button(24,378,432,36,m.copy_fit?L"둘레 높이에 맞추기: 켬":L"둘레 높이에 맞추기: 끔 (원작 높이 그대로)",HAct,ActCopyFit,true,m.copy_fit);
    para(24,424,432,124,L"원작의 높이·물 깊이·바닥 무늬·지형을 그대로 옮깁니다. 붙인 칸은 원작과 같고, 바깥 한 칸만 둘레와 이어지게 바뀝니다. 붙이기 전에 옮겨질 지형이 색으로 보입니다. 마을·성·관문·항구는 옮기지 않습니다.",FSmall,tone::Muted);
}
static void handle_place(unsigned k,double &x,double &y) {   // on the page
    const bool down=rows_down();constexpr double R=148;x=240+(k<6?ts::CornerX[k]/ts::Radius*R:0);y=288+(k<6?ts::CornerZ[k]/ts::Radius*R*(down?1:-1):0);
}
static void body_ground_cell() {
    using namespace gfx;
    detail_ok=m.detail<sedit::HexCount && ge::handles_of(m.detail,detail_h);const bool can=detail_ok && ge::shape_allowed(m.detail);
    if(!detail_ok) {
        para(24,120,432,80,m.detail<sedit::HexCount?L"이 칸의 높이를 아직 읽지 못했습니다. 잠시 뒤 다시 눌러 주세요.":L"지도에서 자세히 고칠 칸을 누르세요. 모서리 여섯 곳과 가운데의 높이를 따로 정할 수 있습니다.",FBody,tone::Text);return;
    }
    const bool down=rows_down();constexpr double R=148;
    const int x0=XP(240-R),y0=Y(288-R*0.8660254),w=X(2*R),h=X(2*R*0.8660254);float lo=1e9f,hi=-1e9f;for(float v:detail_h) {lo=std::min(lo,v);hi=std::max(hi,v);}
    for(int j=0;j<h;++j)for(int i=0;i<w;++i) {   // the cell from above: brown = land, the higher the lighter; blue = under the water
        const int px=x0+i,py=y0+j;if(px<0 || py<0 || px>=width || py>=height)continue;
        const double u=((i+0.5)/w*2-1),v=((j+0.5)/h*2-1)*0.8660254;if(std::fabs(v)*0.5+std::fabs(u)*0.8660254>0.8660254)continue;
        const auto at=[&](double a,double b) {return ts::surface(detail_h,a*ts::Radius,(down?b:-b)*ts::Radius);};const double here=at(u,v),slope=(at(u+0.03,v)-here)+(at(u,v+0.03)-here);
        const double t=std::max(0.0,std::min(1.0,(here-lo)/std::max(200.0f,hi-lo))),light=std::max(0.6,std::min(1.35,1+slope/60));
        const auto part=[&](double a,double b) {return static_cast<uint8_t>(std::min(255.0,(a+(b-a)*t)*light));};
        bits[static_cast<size_t>(py)*static_cast<size_t>(width)+static_cast<size_t>(px)]=here<0?rgb24(part(30,70),part(60,120),part(95,165)):rgb24(part(92,226),part(72,196),part(44,130));
    }
    for(unsigned k=0;k<ts::Handles;++k) {
        double x,y;handle_place(k,x,y);const bool sel=m.handle==k,hv=hovering(HHandle,k);
        draw_art(editor_shapes::Corner,x-24,y-24,48,48);if(sel || hv)frame(x-24,y-24,48,48,sel?tone::AccentHi:tone::Gold,2);
        fill(x-34,y+25,68,20,sel?tone::RowSel:tone::Row);text(x-34,y+25,68,20,over_water(detail_h[k]),FTiny,sel?tone::Title:tone::Text,DT_CENTER);
        if(can) {hot(x-24,y-24,48,69,HHandle,k);if(sel)chosen_spot(HHandle,k);}
        else locked(x-24,y-24,48,69,L"거점이나 부대가 있는 칸은 모양을 바꿀 수 없습니다.");
    }
    const sedit::World world=game_world();
    text(24,478,432,26,std::wstring(L"칸 ")+std::to_wstring(m.detail%sedit::MapSide)+L","+std::to_wstring(m.detail/sedit::MapSide)+L" · "+sedit::terrain_info(sedit::cell_terrain(world,m.detail)).name,FHead,tone::Title);
    const Why taken(L"거점이나 부대가 있는 칸은 모양을 바꿀 수 없습니다.");slide(510,m.handle==6?L"가운데 높이":L"모서리 높이",SlHandle,-450,3000,10,over_water(detail_h[m.handle]),can);
    {const Why why(L"거점이나 부대가 있는 칸은 모양을 바꿀 수 없습니다.");icon_button(24,552,212,38,editor_icons::RetouchAll,L"처음 모습으로",HAct,ActFirstForm,can,false,false);
     icon_button(244,552,212,38,editor_icons::ShapeHands,L"이 칸 모양 고르기",HAct,ActCellShape,can,false,false);}
    para(24,600,432,92,L"둥근 손잡이를 누른 채 위아래로 끌면 그곳이 높아지고 낮아집니다. 모서리는 맞닿은 칸과 함께 쓰므로 옆 칸도 같이 이어집니다. 칸 사이의 땅은 저절로 채워집니다.",FSmall,tone::Muted);
}
static void body_ground() {
    icon_button(24,72,104,38,editor_icons::ChangeGround,L"땅 칠하기",HAct,ActGroundTile,true,m.ground==GpPaint,false);
    icon_button(132,72,104,38,editor_icons::ShapeHands,L"모양",HAct,ActGroundHeight,true,m.ground==GpShape,false);
    icon_button(240,72,104,38,editor_icons::CopyRegion,L"원작 복사",HAct,ActGroundCopy,true,m.ground==GpCopy,false);
    icon_button(348,72,108,38,editor_icons::CellDetail,L"한 칸",HAct,ActGroundCell,true,m.ground==GpCell,false);
    switch(m.ground) {
    case GpShape:body_ground_shape();break;case GpCopy:body_ground_copy();break;case GpCell:body_ground_cell();break;default:body_ground_paint();break;
    }
}
static void ground_page(unsigned page) {   // with the tool the page is for
    slide_end();m.ground=page;m.natural_mode=false;++map_rev;
    m.tool=page==GpShape?(ge::picked.cells.empty()?ToolShape:ToolPick):page==GpCopy?(copy_source<sedit::HexCount?ToolCopyPaste:ToolCopyPick):page==GpCell?ToolDetail:ToolNone;
    if(page==GpCell && m.detail>=sedit::HexCount && !ge::picked.cells.empty())m.detail=ge::picked.cells[0];
}
// ---- the guide line
static const wchar_t *ground_help(unsigned act) {   // what a button does, while the mouse is over it (user te1221 「설명이 좀 더 자세해야해」)
    switch(act) {
    case ActGroundTile:return L"땅 칠하기: 고른 지형으로 칸을 칠합니다. 높이·물 깊이·바닥 무늬가 새 땅에 맞게 다시 만들어지고, 몇 번을 칠해도 결과가 같습니다.";
    case ActGroundNatural:return L"어울림 땅: 칸을 누르면 둘레 땅에 어울리는 지형을 알아서 놓습니다.";
    case ActGroundHeight:return L"모양 다듬기: 땅 종류는 그대로 두고 높이와 모양만 바꿉니다. 끄는 붓 다섯 개와, 칸을 골라 모양 열여섯 가지를 입히는 단추가 있습니다.";
    case ActGroundCopy:return L"원작 지형 복사: 원작 지도의 한 곳을 다른 곳에 그대로 옮깁니다. 높이와 물 깊이까지 원작 값 그대로입니다.";
    case ActGroundCell:return L"한 칸 자세히: 칸 하나의 모서리 여섯 곳과 가운데 높이를 따로 정합니다.";
    case ActBrushFlatten:return L"평평하게: 처음 누른 칸(금색 테두리)의 높이로, 끌고 지나간 칸을 모두 평평하게 합니다. 칸 안의 굴곡도 없어집니다.";
    case ActBrushFlatten+ge::BrushRaise:return L"올리기: 끌고 지나간 칸이 「한 번에」 값만큼 높아집니다. 한 번 끄는 동안 같은 칸은 한 번만 바뀝니다. 더 올리려면 다시 끄세요.";
    case ActBrushFlatten+ge::BrushLower:return L"내리기: 끌고 지나간 칸이 「한 번에」 값만큼 낮아집니다. 땅은 수면 아래로 내려가지 않습니다.";
    case ActBrushFlatten+ge::BrushHeight:return L"높이 칠하기: 끌고 지나간 칸을 정한 높이로 맞춥니다. 수면이 0입니다. Alt+클릭으로 다른 칸의 높이를 가져올 수 있습니다.";
    case ActBrushFlatten+ge::BrushSmooth:return L"부드럽게: 끌고 지나간 칸의 이음새를 둘레와 고르게 해, 계단진 곳을 완만하게 합니다.";
    case ActPickCells:return L"칸 고르기: 지도에서 칸을 누르거나 끌어 고릅니다. Shift를 누르면 고른 칸에 더하거나 뺍니다. 여러 칸을 고르면 한 모양이 전체에 걸쳐 만들어집니다.";
    case ActUnpick:return L"고른 칸 풀기: 고른 표시만 지웁니다. 바꾼 땅은 그대로입니다.";
    case ActKeepForm:return L"모양 그대로 움직이기: 고른 칸들의 높낮이 차이는 그대로 두고 함께 올리거나 내립니다.";
    case ActEqualForm:return L"모두 같은 높이로: 고른 칸들을 한 높이로 맞춘 뒤 올리거나 내립니다.";
    case ActFirstForm:return L"처음 모습으로: 지형이 원작 그대로인 칸은 원작의 높이와 무늬로 돌아갑니다. 지형을 바꾼 칸은 방금 칠한 모습으로 돌아갑니다.";
    case ActSettle:return L"어긋난 칸 맞추기: 땅인데 물에 잠겼거나 물인데 솟은 칸(빨간 테두리)을 지금 지형에 맞게 다시 만듭니다. 되돌리기 한 번으로 돌아갑니다.";
    case ActCellShape:return L"이 칸 모양 고르기: 모양 화면으로 가서 이 칸에 비탈·절벽 같은 모양을 입힙니다.";
    case ActPadsTurn:return L"옮긴 거점 자리 자동 평탄화: 켜 두면 새로 세우거나 옮긴 거점 자리를 평평하게 깎아 건물이 비탈에 묻히거나 뜨지 않게 합니다. 원래 있던 거점은 건드리지 않습니다.";
    case ActPadPick:return L"거점 골라 평평하게: 누른 뒤 지도에서 거점을 누르면, 원래 있던 거점이라도 그 자리를 평평하게 맞춥니다.";
    case ActLookRules:return L"판정만 바꾸기: 이동·전투에 쓰이는 지형만 바뀌고 지도 그림은 그대로 남습니다. 예: 그림은 숲인데 평지처럼 지나가게 할 때. 다시 누르면 꺼집니다.";
    case ActLookPicture:return L"그림만 바꾸기: 지도 그림만 바뀌고 지형 판정은 그대로입니다. 예: 지나갈 수 있는 평지에 경치용 산을 그릴 때. 다시 누르면 꺼집니다.";
    case ActCopyPickTool:return L"원작 지형 가져오기: 지도에서 가져올 곳을 누릅니다. 지금까지 편집한 것과 상관없이 원작의 땅을 가져옵니다. 가져오면 바로 「붙이기」가 켜집니다.";
    case ActCopyPasteTool:return L"붙이기: 처음 누른 칸에 가져온 칸이 오고, 끌면 둘레도 원작과 같은 자리로 따라옵니다. 되돌리기 한 번으로 돌아갑니다.";
    case ActCopyFit:return L"둘레 높이에 맞추기: 켜면 가져온 땅 전체를 붙일 곳 높이만큼 올리거나 내립니다. 끄면 원작 높이 그대로입니다.";
    case ActPatternCell:return L"칸 전체: 칸 하나를 한 무늬로 칠합니다.";
    case ActPatternSixth:return L"여섯 조각: 칸을 여섯 조각으로 나눠 누른 조각만 칠합니다.";
    case ActPatternBrush:return L"작은 붓: 칸과 상관없이 마우스가 지나간 자리만 칠합니다.";
    default:return nullptr;
    }
}
static std::wstring ground_guide() {   // empty: nothing of the terrain page to say
    const unsigned id=static_cast<unsigned>(hover_now>>32),arg=static_cast<unsigned>(hover_now);
    if(id==HAct)if(const wchar_t *s=ground_help(arg))return s;
    if(id==HShape)return arg==0?L"둘레에 맞춤: 둘레 칸의 높이를 이어 고른 칸을 저절로 메웁니다. 비슷한 원작 땅의 굴곡을 씁니다.":arg==1?L"원래 모양: 입힌 모양을 벗기고 칸을 고를 때의 모양으로 돌립니다.":
        arg<18?std::wstring(shape_words[arg-2].name)+L": "+shape_words[arg-2].help:std::wstring();
    if(id==HDial)return L"높은 쪽 방향입니다. 누른 채 돌리세요.";
    if(id==HPhoto && photo::now.airing)return L"선이나 점을 끌어서 옮기세요. 선을 두 번 누르면 점이 생기고, 점을 두 번 누르면 없어집니다.";
    if(id==HPhoto)return L"누른 채 끌면 틀이 움직이고, 휠을 돌리면 틀의 크기가 바뀝니다.";
    if(id==HHandle)return L"누른 채 위로 끌면 높아지고 아래로 끌면 낮아집니다.";
    switch(m.tool) {
    case ToolTerrain:return std::wstring(L"누른 채 끌면 「")+sedit::terrain_info(m.terrain).name+L"」 지형으로 칠합니다.";
    case ToolShape:
        switch(m.shape) {
        case ge::BrushFlatten:return map_down?L"처음 누른 칸 높이 "+over_water(ge::stroke.target-ge::SeaLevel)+L"에 맞춰 평평하게 하는 중입니다.":std::wstring(L"기준이 될 칸을 누른 채 끄세요. 지나간 칸이 그 높이로 평평해집니다.");
        case ge::BrushRaise:return L"누른 채 끌면 지나간 칸이 "+std::to_wstring(m.brush_step)+L"만큼 높아집니다.";
        case ge::BrushLower:return L"누른 채 끌면 지나간 칸이 "+std::to_wstring(m.brush_step)+L"만큼 낮아집니다.";
        case ge::BrushHeight:return L"누른 채 끌면 지나간 칸의 높이가 "+height_text(m.brush_level)+L"이 됩니다.";
        default:return L"누른 채 끌면 지나간 칸이 둘레와 매끄럽게 이어집니다.";
        }
    case ToolPadPick:return L"평평하게 할 마을·성·관문·항구를 누르세요. 다 했으면 단추를 한 번 더 누르세요.";
    case ToolCopyPick:return L"지도에서 원작 땅을 가져올 곳을 누르세요.";
    case ToolCopyPaste:return std::wstring(L"붙일 곳을 누르거나 끄세요. 처음 누른 칸에 가져온 칸이 옵니다.")+(m.look==1?L" 지금은 판정만 옮깁니다.":m.look==2?L" 지금은 그림만 옮깁니다.":L"");
    case ToolPick:
        if(ge::picked.cells.empty())return L"다듬을 칸을 누르거나 끌어 고르세요. 여러 칸을 함께 고를 수 있습니다.";
        return ge::picked.v.shape>=0 && ts::turns(static_cast<unsigned>(ge::picked.v.shape))?L"고른 칸을 누른 채 끌면 그쪽이 높아집니다. 다른 칸을 누르면 새로 고릅니다.":L"왼쪽에서 모양이나 높이를 고르세요. 다른 칸을 누르면 새로 고르고, Shift를 누르면 더하거나 뺍니다.";
    case ToolPattern:return std::wstring(L"누른 채 끌면 바닥을 「")+pattern_name(m.pattern)+L"」 무늬로 칠합니다.";
    case ToolDetail:return L"자세히 고칠 칸을 누르세요.";
    case ToolNatural:return L"칸을 누르면 그 둘레에 어울리는 땅을 놓습니다.";
    default:return m.ground==GpPaint?L"왼쪽에서 지형을 고르고 지도를 칠하세요. Alt+클릭은 그 칸의 지형을 가져옵니다.":L"왼쪽에서 붓이나 단추를 고르세요.";
    }
}
// ---- the map
static void ground_overlay(map_draw::Scene &s,map_draw::Heights &heights,unsigned hex) {
    constexpr uint32_t Gold=rgb24(0xFF,0xC8,0x3C),Red=rgb24(0xE8,0x3A,0x2A),White=rgb24(255,255,255),Pale=rgb24(0xFF,0xE2,0xB4);
    const auto border=[&](const std::vector<unsigned> &cells,uint32_t colour,float half) {
        static std::vector<uint8_t> in;in.assign(sedit::HexCount,0);std::vector<int> all;for(unsigned h:cells)if(h<sedit::HexCount) {in[h]=1;all.push_back(static_cast<int>(h));}
        const auto inside=[&](int c) {return in[static_cast<size_t>(c)]!=0;};map_draw::outline(s,heights,all,inside,0,half+2.6f,0.4f);map_draw::outline(s,heights,all,inside,colour,half,1);
    };
    const auto ring=[&](const map_draw::P3 &at,float r,uint32_t colour) {
        map_draw::Line l;l.colour=colour;l.half=2.4f;const float gx=std::fabs(map_draw::grid().dx);for(int i=0;i<12;++i) {const float a=static_cast<float>(i)*0.5235988f;l.p.push_back({at.x+std::cos(a)*r*gx,at.y,at.z+std::sin(a)*r*gx});}
        s.lines.push_back(std::move(l));
    };
    if(!map_down && !m.slide) {const std::vector<unsigned> &bad=ge::amiss_cells();if(!bad.empty() && bad.size()<3000)border(bad,Red,2);}
    if(!ge::picked.cells.empty() && (m.ground==GpShape)) {
        for(unsigned h:ge::picked.cells)map_draw::fill(s,heights,static_cast<int>(h),Gold,0.16f);
        border(ge::picked.cells,Gold,2.6f);
        const ge::Values &v=ge::picked.v;
        if(v.shape>=0 && ts::turns(static_cast<unsigned>(v.shape))) {   // an arrow to the high side
            const ts::Point c=picked_middle();const double a=v.angle*3.14159265358979323846/180,ux=std::cos(a),uz=std::sin(a),r=500+240*std::sqrt(static_cast<double>(ge::picked.cells.size()));
            float y=0;for(unsigned h:ge::picked.cells)y=std::max(y,heights.at(static_cast<int>(h)));
            static const double shape[7][2]={{-1,-0.07},{0.45,-0.07},{0.45,-0.26},{1,0},{0.45,0.26},{0.45,0.07},{-1,0.07}};map_draw::Line l;l.colour=Gold;l.half=2.4f;
            for(const auto &q:shape)l.p.push_back(scene_place({c.x+(ux*q[0]-uz*q[1])*r,c.z+(uz*q[0]+ux*q[1])*r},y));
            map_draw::Line dark=l;dark.colour=0;dark.half=5;dark.alpha=0.45f;s.lines.push_back(std::move(dark));s.lines.push_back(std::move(l));
        }
    }
    if(m.ground==GpCell && m.detail<sedit::HexCount) {
        border({m.detail},Gold,2.6f);const ts::Point c=ts::centre_of(m.detail);const float y=heights.at(static_cast<int>(m.detail));
        for(unsigned k=0;k<ts::Handles;++k)ring(scene_place({c.x+(k<6?ts::CornerX[k]:0),c.z+(k<6?ts::CornerZ[k]:0)},y),k==m.handle?0.2f:0.09f,k==m.handle?White:Gold);
    }
    if(map_down && m.tool==ToolShape && m.shape==ge::BrushFlatten && ge::stroke.first<sedit::HexCount)border({ge::stroke.first},Gold,4);
    if(hex>=sedit::HexCount || m.turning)return;
    if(m.tool==ToolCopyPaste && copy_source<sedit::HexCount) {   // what comes where, before it is put
        const unsigned first=map_down && ge::stroke.first<sedit::HexCount?ge::stroke.first:hex;const sedit::World w=game_world();const std::vector<unsigned> cells=sedit::hex_disc(hex,m.radius);
        for(unsigned c:cells) {
            const unsigned from=sedit::hex_translate(copy_source,first,c),t=from<sedit::HexCount?original_terrain_of(w,from):0u;const bool ok=t && sedit::repaintable_terrain(t) && !(t>=15 && t<=18) && ge::shape_allowed(c);
            map_draw::fill(s,heights,static_cast<int>(c),ok?sedit::terrain_info(t).rgb:Red,ok?0.7f:0.45f);
        }
        border(cells,White,1.6f);return;
    }
    if(m.tool==ToolPattern && m.pattern_how) {
        if(m.pattern_at.x!=0)ring(scene_place(m.pattern_at,heights.at(static_cast<int>(hex))),m.pattern_how==1?0.12f:static_cast<float>((1.0+m.radius*1.2)*100/702),White);
        return;
    }
    if(m.tool==ToolTerrain || m.tool==ToolShape || m.tool==ToolNatural || m.tool==ToolPattern || m.tool==ToolPick || m.tool==ToolCopyPick || m.tool==ToolDetail) {
        unsigned kinds=0;const sedit::NaturalKind *nk=sedit::natural_kinds(kinds);
        const uint32_t colour=m.tool==ToolTerrain?sedit::terrain_info(m.terrain).rgb:m.tool==ToolNatural && m.natural<kinds?sedit::terrain_info(nk[m.natural].ids[0]).rgb:Pale;
        const std::vector<unsigned> cells=sedit::hex_disc(hex,m.tool==ToolNatural?m.natural_radius:m.tool==ToolDetail?0u:m.radius);
        for(unsigned h:cells)map_draw::fill(s,heights,static_cast<int>(h),colour,m.tool==ToolNatural?0.3f:m.tool==ToolPick?0.25f:0.5f);
        border(cells,White,1.6f);
    }
}
static void ground_num(unsigned id,int dir,bool shift) {   // typed, or the wheel over the number
    if(id<Slides)slide_set(id,pick(slide_value(id)+dir*tracks[id].step*(shift?10:1)));
}
static bool ground_tool() {return m.tool==ToolTerrain || m.tool==ToolShape || m.tool==ToolCopyPaste || m.tool==ToolPick || m.tool==ToolPattern;}   // a tool that is dragged over the map
static void ground_step(unsigned hex) {   // one move of the pressed mouse, a new cell under it
    const std::vector<unsigned> over=ge::passed(last_hex,hex,m.radius);
    if(m.tool==ToolTerrain)ge::paint_same(over,m.terrain,m.look);
    else if(m.tool==ToolShape)ge::brush(hex,over,m.shape,m.brush_step,m.brush_level);
    else if(m.tool==ToolCopyPaste) {
        unsigned refused=0;if(!ge::copy_step(hex,over,copy_source,m.look,m.copy_fit,refused) && refused)session::say(L"이 칸에는 붙일 수 없습니다 (마을·성·관문·항구, 시설·부대가 있는 칸, 지도 밖, 거점 자리를 가져온 칸).");
    }
    else if(m.tool==ToolPick) {if(!m.turning)ge::pick_cells(over,last_hex>=sedit::HexCount && !m.pick_how?0:m.pick_how<0?-1:1);}
    else if(m.tool==ToolPattern && !m.pattern_how)ge::pattern_step(over,{},0,m.radius,m.pattern);
    m.stroke_cells=static_cast<unsigned>(ge::stroke.cells.size());
}
static void ground_drag(unsigned hex) {   // every frame of a pressed mouse over the map
    if(m.turning) {
        ts::Point p;if(!cursor_place(hex,p))return;
        const ts::Point c=picked_middle();if(std::hypot(p.x-c.x,p.z-c.z)<300)return;
        turn_to(std::atan2(p.z-c.z,p.x-c.x)*180/3.14159265358979323846);return;
    }
    if(m.tool!=ToolPattern || !m.pattern_how)return;
    ts::Point p;if(!cursor_place(hex,p))return;
    std::vector<ts::Point> way;const double far_=m.pattern_on?std::hypot(p.x-m.pattern_last.x,p.z-m.pattern_last.z):0;const int n=std::min(400,static_cast<int>(far_/80)+1);
    if(m.pattern_on && far_<20)return;
    for(int i=1;i<=n;++i) {const double f=static_cast<double>(i)/n;way.push_back(m.pattern_on?ts::Point{m.pattern_last.x+(p.x-m.pattern_last.x)*f,m.pattern_last.z+(p.z-m.pattern_last.z)*f}:p);}
    m.pattern_last=p;m.pattern_on=true;if(ge::pattern_step({},way,m.pattern_how,m.radius,m.pattern))++map_rev;
}
static void ground_hover(unsigned hex) {   // where the small brush would paint
    if(m.tool!=ToolPattern || !m.pattern_how)return;
    ts::Point p{0,0};cursor_place(hex,p);if(std::hypot(p.x-m.pattern_at.x,p.z-m.pattern_at.z)>15) {m.pattern_at=p;++map_rev;}
}
static void ground_release() {   // the mouse let go, or another window came over
    m.turning=m.pattern_on=false;slide_end();
}
static unsigned ground_map_press(unsigned hex) {   // 0 = the common path
    if(key_down(VK_MENU)) {   // 스포이트
        if(m.ground==GpShape) {
            const float h=ge::height_of(hex);if(!std::isfinite(h)) {session::say(L"이 칸의 높이를 읽지 못했습니다.");return 2;}
            m.brush_level=static_cast<int>(std::lround(h));m.tool=ToolShape;m.shape=ge::BrushHeight;session::say(L"높이 "+height_text(m.brush_level)+L"을 가져왔습니다. 「높이 칠하기」로 칠하세요.");return 2;
        }
        if(m.ground==GpCopy) {m.tool=ToolCopyPick;click_tool(hex);return 2;}
        if(m.ground==GpCell)return 0;
        m.natural_mode=false;m.tool=ToolTerrainPick;click_tool(hex);
        if(m.tool==ToolTerrainPick)m.tool=ToolNone;else if(m.tool==ToolTerrain)session::say(std::wstring(L"「")+sedit::terrain_info(m.terrain).name+L"」 지형을 가져왔습니다.");
        return 2;
    }
    if(m.tool==ToolNone) {session::say(m.ground==GpPaint?L"왼쪽에서 지형을 먼저 고르세요.":L"왼쪽에서 붓이나 단추를 먼저 고르세요.");return 3;}
    if(!ground_tool())return 0;
    end_stroke();m.pattern_on=false;m.turning=false;m.pick_how=0;
    if(m.tool==ToolPick) {
        const std::vector<unsigned> &c=ge::picked.cells;const bool in=std::find(c.begin(),c.end(),hex)!=c.end(),shift=key_down(VK_SHIFT);
        if(in && !shift) {
            const int shape=ge::picked.v.shape;if(shape<0 || !ts::turns(static_cast<unsigned>(shape)))return 3;   // chosen already
            m.turning=true;m.slide=SlideTurn;
        } else if(shift)m.pick_how=in?-1:1;
    }
    map_down=true;last_hex=sedit::HexCount;m.stroke_cells=0;stroke_step(hex);ground_drag(hex);return 1;
}
static bool ground_press(const Event &e) {   // true = done here
    switch(e.id) {
    case HShape:if(e.arg<18)choose_shape(e.arg<2?-1:static_cast<int>(e.arg)-2,e.arg==0);return true;
    case HLike:if(e.arg<m.shape_like.size() && ge::picked_fresh()) {ge::picked.v.fit=true;ge::picked.v.like=m.shape_like[e.arg];picked_changed();}return true;
    case HPattern:m.pattern=e.arg;m.tool=ToolPattern;return true;
    case HSlide:if(e.arg<Slides) {end_stroke();m.slide=e.arg+1;slide_follow();}return true;
    case HDial:end_stroke();m.slide=SlideDial;slide_follow();return true;
    case HHandle:
        if(e.arg<ts::Handles) {
            end_stroke();m.handle=e.arg;m.slide_from=slide_value(SlHandle)/10*10;m.slide=SlideHandle;
            AcquireSRWLockShared(&lock);m.slide_y=gfx::s>0?(InterlockedCompareExchange(&cursor_by,0,0)-pix_y)/gfx::s:0;ReleaseSRWLockShared(&lock);++map_rev;
        }
        return true;
    case HAct:break;
    default:return false;
    }
    switch(e.arg) {
    case ActGroundTile:ground_page(GpPaint);return true;
    case ActGroundNatural:ground_page(GpPaint);m.natural_mode=true;m.tool=ToolNatural;return true;
    case ActGroundHeight:ground_page(GpShape);return true;
    case ActGroundCopy:ground_page(GpCopy);return true;
    case ActGroundCell:ground_page(GpCell);return true;
    case ActPickCells:m.tool=m.tool==ToolPick?ToolNone:ToolPick;return true;
    case ActUnpick:ge::unpick();m.shape_like.clear();++map_rev;return true;
    case ActShapeTab0:case ActShapeTab1:case ActShapeTab2:m.shape_tab=e.arg-ActShapeTab0;m.tool=m.shape_tab==2?ToolPattern:m.tool==ToolPattern?ToolPick:m.tool;return true;
    case ActKeepForm:case ActEqualForm:if(ge::picked_fresh()) {ge::picked.v.equal=e.arg==ActEqualForm;picked_changed();}return true;
    case ActFirstForm: {
        const std::vector<unsigned> cells=m.ground==GpCell?std::vector<unsigned>(m.detail<sedit::HexCount?1:0,m.detail):ge::picked.cells;
        if(!ge::back_to_first(cells))session::say(L"이미 처음 모습입니다.");
        m.shape_like.clear();++map_rev;return true;
    }
    case ActSettle: {
        const size_t n=ge::amiss_cells().size();
        session::say(ge::settle_amiss()?L"어긋난 칸 "+std::to_wstring(n)+L"개를 지금 지형에 맞게 다시 만들었습니다.":std::wstring(L"맞출 칸이 없습니다."));++map_rev;return true;
    }
    case ActCellShape:if(m.detail<sedit::HexCount) {ge::pick_cells({m.detail},0);ground_page(GpShape);m.shape_tab=0;}return true;
    case ActCopyFit:m.copy_fit=!m.copy_fit;return true;
    case ActPatternCell:case ActPatternSixth:case ActPatternBrush:m.pattern_how=e.arg-ActPatternCell;m.tool=ToolPattern;++map_rev;return true;
    default:break;
    }
    if(e.arg>=ActBrushFlatten && e.arg<ActBrushFlatten+ge::Brushes) {m.shape=e.arg-ActBrushFlatten;m.tool=ToolShape;return true;}
    return false;
}
