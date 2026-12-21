// encircle_panel.h (mock check, not in-game): every place of the window answers its own hit, at three screen heights; the scroll grip
// reaches both ends; with a folder argument it writes the pictures as BMP.
#include "../src/encircle_panel.h"
#include <cstdio>
using namespace encircle_panel;
static int failed;
#define CHECK(x) do{if(!(x)){std::printf("FAILED %d: %s\n",__LINE__,#x);++failed;}}while(0)
static void save(const char *dir,const char *name,const std::vector<unsigned> &p,Size s) {
    if(!dir)return;
    char path[MAX_PATH];sprintf_s(path,"%s/%s.bmp",dir,name);FILE *f=nullptr;fopen_s(&f,path,"wb");if(!f)return;
    BITMAPFILEHEADER h={0x4D42,static_cast<DWORD>(54+p.size()*4),0,0,54};
    BITMAPINFOHEADER i={40,s.w,-s.h,1,32,BI_RGB,0,0,0,0,0};
    fwrite(&h,1,14,f);fwrite(&i,1,40,f);fwrite(p.data(),4,p.size(),f);fclose(f);
}
int main(int argc,char **argv) {
    const char *dir=argc>1?argv[1]:nullptr;
    CHECK(load_fonts({L"..\\..\\distribution\\fonts\\",L"distribution\\fonts\\"}));
    Model m;m.have[0][0]=6;m.have[0][1]=16;m.have[1][0]=1;m.have[1][1]=4;m.count=1;m.selected=0;
    const wchar_t *a[]={L"노(소패) + 하구(하비)",L"유수항(수춘) + 역양(수춘)",L"맹진항(낙양) + 포판항(낙양)",L"해릉항(광릉) + 해서항(하비)",L"탕(소패) + 창읍(복양)",L"합비(수춘)",L"고당항(평원) + 양신항(남피)",L"소패(성)"};
    for(int i=0;i<16;++i)m.rows.push_back({a[i%8],L"포위 "+std::to_wstring(1+i/2)+L"곳",Plain});
    m.note=L"노, 하구를 모두 점령하면 테두리 안 22곳을 포위점령합니다. 거점만 점령하면 되고 점령률은 상관없습니다.";
    for(int h:{720,1080,1440}) {
        const float k=scale(h);std::vector<unsigned> p;Size s{};
        CHECK(paint(m,k,p,s) && p.size()==static_cast<size_t>(s.w)*s.h);
        const auto at=[&](int x,int y) {return hit(m,k,px(k,x),px(k,y));};
        CHECK(at(100,30)==Title && at(4,4)==Title && at(kW-kF-15,kF+15)==Close);
        for(int t=0;t<3;++t)CHECK(at(kF+kIn*(2*t+1)/6,kTabY+16)==TabAt+t);
        CHECK(at(50,kSubY+20)==CountAt && at(250,kSubY+20)==CountAt+1);
        for(int i=0;i<kRows;++i)CHECK(at(60,kListY+i*kRow+13)==RowAt+i);
        CHECK(at(kW-kF-10,kListY+40)==Bar && at(60,kH-40)==Inside && at(3,kListY+40)==Inside && hit(m,k,s.w,10)==None && hit(m,k,-1,10)==None);
        if(h==1080)save(dir,"attack",p,s);
        if(h==720)save(dir,"attack720",p,s);
    }
    int y,g;m.scroll=max_scroll(m);grip(m,y,g);CHECK(y+g==kListH);CHECK(scroll_at(m,static_cast<float>(y))==m.scroll && scroll_at(m,0)==0);
    std::vector<unsigned> p;Size s{};
    Model q;q.tab=Pick;q.rows={{L"수춘(성)",L"찍은 곳",Target},{L"합비(수춘)",L"찍은 곳",Target},{L"1 거소(여강)",L"점령",Take},{L"2 하채(수춘)",L"점령",Take},{L"3 유수항(수춘)",L"점령",Take}};
    q.note=L"번호가 붙은 3곳을 모두 점령하면 테두리 안 7곳을 포위점령합니다.";
    CHECK(paint(q,1,p,s));save(dir,"pick",p,s);CHECK(hit(q,1,50,kSubY+20)==PickMode && hit(q,1,250,kSubY+20)==PickClear);
    Model d;d.tab=Danger;d.have[1][0]=2;d.selected=1;d.rows={{L"조조: 해릉항(광릉) + 서평창(평원)",L"4곳 잃음",Plain},{L"손책: 거소(여강)",L"2곳 잃음",Plain}};
    d.note=L"손책이 여강을 점령하면 우리 지역 2곳을 포위점령으로 더 잃습니다. 번호가 붙은 곳을 지키세요.";
    CHECK(paint(d,1,p,s));save(dir,"danger",p,s);
    q.tint=vivid(RGB(40,60,160));CHECK(GetBValue(q.tint)>200);
    CHECK(paint_label(L"노(소패)",1,q.tint,1,p,s));save(dir,"label",p,s);CHECK(paint_label(L"합비(수춘)",0,q.tint,1,p,s));
    for(int i=0;i<2;++i) {char n[16];sprintf_s(n,"badge%d",i);paint_badge(i==1,2,p,s);save(dir,n,p,s);}
    for(int c=0;c<216;++c) {   // the land gained and the regions to take never look alike
        const COLORREF take=vivid(RGB(c%6*51,c/6%6*51,c/36*51)),land=land_colour(take);
        CHECK(std::abs(GetRValue(land)-GetRValue(take))+std::abs(GetGValue(land)-GetGValue(take))+std::abs(GetBValue(land)-GetBValue(take))>=100);
    }
    {
        Toggle tog;tog.mouse(true,false,0);CHECK(!tog.open);tog.mouse(true,true,200);CHECK(tog.open);      // the mouse on the button opens it
        tog.click(300);CHECK(tog.open);                                                             // the click that came with it
        tog.mouse(false,true,5000);tog.zoom(true);tog.zoom(false);CHECK(tog.open);                      // neither the mouse nor the zoom closes it
        tog.click(6000);CHECK(!tog.open);tog.mouse(true,true,6100);CHECK(!tog.open);                    // a click closes it, though the mouse is still there
        tog.mouse(false,true,6200);tog.zoom(true);CHECK(!tog.open);                                   // closed by hand: the zoom leaves it
        tog.mouse(true,true,7000);CHECK(tog.open);tog.zoom(false);CHECK(tog.open);
        Toggle zoomed;zoomed.zoom(true);CHECK(zoomed.open);zoomed.zoom(false);CHECK(zoomed.open);zoomed.close();CHECK(!zoomed.open);
    }
    CHECK(kBallR==kCapR);   // as large as the half circle around 패도 (user 2026-12-18)
    unsigned table[62]={0xFFE82828u,0xFF007838u,0xFF3606C9u};table[60]=~0u;COLORREF got=0;   // as in the running game; the flags on the user's screenshot:
    CHECK(force_rgb(table,0,got) && got==RGB(40,40,232));                               // 조조 blue
    CHECK(force_rgb(table,1,got) && got==RGB(56,120,0));                                // green
    CHECK(force_rgb(table,2,got) && got==RGB(201,6,54));                                // red
    table[0]=0x2828E8FFu;table[2]=0xC90636FFu;CHECK(force_rgb(table,2,got) && got==RGB(201,6,54));   // as in the file
    CHECK(!force_rgb(table,60,got));table[60]=0;CHECK(!force_rgb(table,2,got));
    CHECK(!on_badge(kCapX,kCapY,0) && !on_badge(kCapX+kCapR-8,kCapY,1));              // the game's own circle stays the game's
    CHECK(on_badge(kCapX+kCapR+kPeep-2,kCapY,0) && !on_badge(kCapX+kCapR+kPeep+12,kCapY,0));   // only the crescent
    CHECK(on_badge(ball_x(1),kCapY,1) && on_badge(kCapX+kCapR+8,kCapY,1));              // no gap on the way out
    CHECK(on_cap(kCapX,kCapY) && on_cap(kCapX-40,kCapY) && !on_cap(kCapX-70,kCapY) && !on_cap(kCapX,kCapY+70));   // the 패도 circle brings it out
    CHECK(dock_step(1,0.3f,0.001f)==0.3f && dock_step(0.5f,0,0)==0);          // goes with the game's panel at once
    CHECK(dock_step(0,1,0.012f)>0.09f && dock_step(0,1,0.012f)<0.11f && dock_step(0,1,10)<0.45f && dock_step(0.2f,0.25f,0.05f)==0.25f);   // never appears in one frame
    CHECK(std::fabs(cap_edge(kCapY)-(kCapX+kCapR))<0.01f && cap_edge(kCapY+kCapR+1)<0);
    for(int i=0;i<100;++i)CHECK(ball_x((i+1)/100.0f)>=ball_x(i/100.0f) && ball_x((i+1)/100.0f)-ball_x(i/100.0f)<2);                  // no step on the way
    LARGE_INTEGER a0,a1,fr;QueryPerformanceFrequency(&fr);paint(m,1,p,s);QueryPerformanceCounter(&a0);for(int i=0;i<20;++i)paint(m,1,p,s);QueryPerformanceCounter(&a1);
    std::printf("repaint us %lld\n",(a1.QuadPart-a0.QuadPart)*1000000/fr.QuadPart/20);
    std::printf("{\"ok\":%s}\n",failed?"false":"true");return failed?1:0;
}
