// troops1227 부대 모양: which of our 32 models a formation of the player's is drawn with (scenario_troop_rules.h). Included by scenario_editor_ship_page.inl before body_land.
// The page opens over the formation it was asked for (m.form_shape = its number) and closes when another one is chosen. 되돌리기 takes the choice back (live_keyed).
static unsigned form_shape_now(unsigned form) {return sedit::form_shape(sedit::form_rules(),form);}
static std::wstring shape_name(unsigned shape) {return sedit::troop_shape(shape)?std::wstring(sedit::troop_row(shape).name):std::wstring(L"원작 그대로");}
static void draw_shape(unsigned shape,double x,double y,double w,double h) {   // its small picture, a box of the source for each pixel
    using namespace troop_pictures;static std::vector<uint8_t> px;if(!sedit::troop_shape(shape) || shape>kCount)return;
    if(px.empty() && !face_files::inflate_zlib(reinterpret_cast<const std::uint8_t *>(kData),kPacked,px,kBytes))px.assign(1,0);
    if(px.size()!=kBytes)return;
    const uint8_t *colors=&px[static_cast<size_t>(shape-1)*kOne],*at=colors+kColors*3;const int x0=gfx::XP(x),y0=gfx::Y(y),wide=gfx::X(w),high=gfx::X(h);if(wide<=0 || high<=0)return;
    const int W=static_cast<int>(kW),H=static_cast<int>(kH);
    for(int j=0;j<high;++j)for(int i=0;i<wide;++i) {
        const int tx=x0+i,ty=y0+j;if(tx<0 || ty<0 || tx>=gfx::width || ty>=gfx::height)continue;
        if(wide>W) {   // larger than the picture: between its four neighbours
            const double fu=std::max(0.0,(i+0.5)*W/wide-0.5),fv=std::max(0.0,(j+0.5)*H/high-0.5);const int u=static_cast<int>(fu),v=static_cast<int>(fv);double sum[4]={};
            for(int k=0;k<4;++k) {const double part=(k&1?fu-u:1-fu+u)*(k&2?fv-v:1-fv+v);const uint8_t n=at[std::min(H-1,v+(k>>1))*W+std::min(W-1,u+(k&1))];if(n<kColors) {sum[3]+=part;for(unsigned q=0;q<3;++q)sum[q]+=part*colors[n*3+q];}}
            if(sum[3]<0.004)continue;
            uint32_t &to=gfx::bits[static_cast<size_t>(ty)*static_cast<size_t>(gfx::width)+static_cast<size_t>(tx)];const auto c8=[&](unsigned q) {return static_cast<uint8_t>(std::min(255.0,sum[q]/sum[3]+0.5));};
            to=gfx::mix(to&0xFFFFFFu,rgb24(c8(0),c8(1),c8(2)),static_cast<unsigned>(std::min(255.0,sum[3]*255+0.5)));continue;
        }
        const int u0=i*W/wide,v0=j*H/high,u1=std::max(u0+1,(i+1)*W/wide),v1=std::max(v0+1,(j+1)*H/high);unsigned c[3]={},on=0,all=0;
        for(int v=v0;v<v1 && v<H;++v)for(int u=u0;u<u1 && u<W;++u) {++all;const uint8_t k=at[v*W+u];if(k<kColors) {++on;for(unsigned q=0;q<3;++q)c[q]+=colors[k*3+q];}}
        if(!on)continue;
        uint32_t &to=gfx::bits[static_cast<size_t>(ty)*static_cast<size_t>(gfx::width)+static_cast<size_t>(tx)];
        to=gfx::mix(to&0xFFFFFFu,rgb24(static_cast<uint8_t>(c[0]/on),static_cast<uint8_t>(c[1]/on),static_cast<uint8_t>(c[2]/on)),255*on/all);
    }
}
static const wchar_t *shape_trouble(unsigned shape) {   // why a chosen shape is not seen now; nullptr = it is
#ifdef SEDIT_HARNESS
    (void)shape;return nullptr;
#else
    return !shape || ship_models::shape_ready(shape)?nullptr:L"부대 모형 자료가 게임에 없어 지금은 원작 병사로 보입니다. 게임을 끄고 설치 관리자에서 「적용」을 누르면 들어갑니다.";
#endif
}
static bool shape_page(const sedit::World &w) {
    using namespace gfx;const unsigned n=m.form_shape;if(!n || n!=m.formation || !sedit::own_form(n) || !form_here(w,n))return false;
    const About about(AbFormation,n);const unsigned now=form_shape_now(n);
    text(24,234,340,30,L"「"+ship_name(w,n)+L"」의 부대 모양",FHead,tone::Title);button(376,234,80,30,L"뒤로",HAct,ActFormShapeBack);
    label(24,268,432,L"누르면 바로 바뀝니다. 능력은 그대로이고 겉모습만 바뀝니다.");
    constexpr int Across=3,Down=5,Count=static_cast<int>(sedit::TroopShapes)+1;constexpr double Wide=139,Tall=98,Top=294,High=Tall*Down+6;
    fill(24,Top,432,High,tone::Field);frame(24,Top,432,High,tone::GoldDim);hot(24,Top,432,High,HList,LShapeGrid);
    const int rows=(Count+Across-1)/Across;int &top=scroll[LShapeGrid];
    if(reveal[LShapeGrid]!=NoReveal) {top=reveal[LShapeGrid]/Across-1;reveal[LShapeGrid]=NoReveal;}
    top=std::max(0,std::min(top,rows-Down));
    for(int i=0;i<Across*Down;++i) {
        const int k=top*Across+i;if(k>=Count)break;
        const unsigned shape=static_cast<unsigned>(k),code=ActShape0+shape;const double x=28+(i%Across)*Wide,y=Top+3+(i/Across)*Tall;const bool here=shape==now,hv=hovering(HAct,code);
        if(here || hv)fill(x,y,Wide-3,Tall-3,here?tone::RowSel:tone::Row);
        frame(x,y,Wide-3,Tall-3,here?tone::Accent:hv?tone::Gold:tone::GoldDim);
        if(shape)draw_shape(shape,x+8,y+2,120,67.5);else text(x+4,y+2,Wide-11,66,L"원작 병사",FBody,tone::Muted,DT_CENTER);
        text(x+2,y+69,Wide-7,24,shape_name(shape),FSmall,here?tone::AccentHi:tone::Text,DT_CENTER);
        hot(x,y,Wide-3,Tall-3,HAct,code);if(here)chosen_spot(HAct,code);
    }
    {const double ty=Top+4,th=High-8,thumb=std::max(28.0,th*Down/rows),tx=446;fill(tx,ty,6,th,tone::Strip);fill(tx,ty+(th-thumb)*top/std::max(1,rows-Down),6,thumb,tone::GoldDim);
     hot(tx-3,ty,13,th,HBar,LShapeGrid);bars[LShapeGrid]=Bar{ty+oy,th,thumb,rows,Down,true,surface_drawn};}
    if(const wchar_t *why=shape_trouble(now)) {para(24,Top+High+6,432,BodyBottom-Top-High-6,why,FTiny,tone::Gold);return true;}
    para(24,Top+High+6,432,BodyBottom-Top-High-6,now?std::wstring(sedit::troop_row(now).brief)+(sedit::troop_row(now).shoots?L". 스스로 쏘므로 원작의 화살은 나오지 않습니다.":L".")+L" 물 위에서는 배로, 전상돌격을 쓰는 동안과 수송 부대는 원작 모습으로 보입니다.":
        std::wstring(L"모양을 고르면 이 진형을 쓰는 부대가 지도에서 그 모습으로 보입니다. 물 위에서는 배로 보입니다."),FTiny,tone::Muted);
    return true;
}
static bool shape_act(unsigned code,unsigned about) {
    if(code==ActFormShape) {if(const unsigned n=target(about,AbFormation);sedit::own_form(n)) {m.formation=m.form_shape=n;reveal[LShapeGrid]=static_cast<int>(form_shape_now(n));}return true;}
    if(code==ActFormShapeBack) {m.form_shape=0;return true;}
    if(code<ActShape0 || code>ActShapeLast)return false;
    const unsigned n=target(about,AbFormation),shape=code-ActShape0;const sedit::World w=game_world();if(!sedit::own_form(n) || !form_here(w,n) || form_shape_now(n)==shape)return true;
    ship_op_done({sedit::Op{sedit::OpKind::FormBase,n,1,shape}},{},shape?L"「"+ship_name(w,n)+L"」 부대가 「"+shape_name(shape)+L"」 모습으로 보입니다.":L"「"+ship_name(w,n)+L"」 부대가 원작 병사로 보입니다.");
    return true;
}
