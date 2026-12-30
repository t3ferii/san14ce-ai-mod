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
    for(int c=0;c<216;++c) {   // the land gained and the regions to take never look alike
        const COLORREF take=vivid(RGB(c%6*51,c/6%6*51,c/36*51)),land=land_colour(take);
        CHECK(std::abs(GetRValue(land)-GetRValue(take))+std::abs(GetGValue(land)-GetGValue(take))+std::abs(GetBValue(land)-GetBValue(take))>=100);
    }
    {
        Toggle tog;tog.click();CHECK(tog.open);tog.zoom(true);tog.zoom(false);CHECK(tog.open);              // the button opens it; the zoom never closes it
        tog.click();CHECK(!tog.open);tog.zoom(true);tog.zoom(false);tog.zoom(true);CHECK(!tog.open);     // closed by hand: the zoom leaves it
        tog.click();CHECK(tog.open);tog.close();CHECK(!tog.open);
        Toggle zoomed;zoomed.zoom(true);CHECK(zoomed.open);zoomed.zoom(false);CHECK(zoomed.open);zoomed.click();CHECK(!zoomed.open);   // open by the zoom: the first click closes
    }
    for(float wide:{1440.0f,1728.0f,1920.0f,2560.0f}) {   // the lower right, whole, clear of the line about the ground and of the lord's buttons on the left
        CHECK(home_x(wide)+kW+kEdge==wide && home_x(wide)>620 && home_y()+kH<=1005 && home_y()>450);
        for(float x=wide-508;x<wide-20;x+=20)CHECK(original_place(x,30,wide));                          // the whole row of buttons, ours first
        CHECK(!original_place(wide/2,300,wide) && !original_place(wide-600,30,wide));
    }
    {   // uiview1226-14: every force colour of the map table (1A29690, 1a4a447d) stays apart from the land; what was violet before still is
        static const unsigned all[60]={0x2828E8,0x387800,0xD1153B,0xA67121,0x200070,0x8C8585,0x49B8B8,0xCCC73F,0xF59BB1,0x90D387,0x576466,0xF26C24,
            0xA285AC,0x5B1646,0x8F0017,0x89C731,0xC44395,0x8591B9,0xC5FF81,0x009979,0x8C5B07,0x423A80,0xBFBFBF,0x8C7A50,
            0x005B9D,0xAA2B4F,0xF25151,0xC8A826,0xE68B19,0xC2A054,0x932B77,0x770094,0xAD5A26,0x008059,0xFEA878,0x12495C,
            0x866BB7,0x008EC3,0x1F994B,0xFE5E75,0xFFCD80,0xF89B88,0x70B577,0x005A48,0xE5BC75,0xB4CC29,0x89810D,0xDB37DB,
            0x929C51,0xBD8CAD,0x7FA5CB,0x006FA8,0xB3801D,0x6EB7A6,0x32FF32,0x9EF216,0x71FFFB,0xB34230,0xFF876F,0xAE86FF};
        int violet=0;float least=1000;
        for(int i=0;i<60;++i) {
            const COLORREF f=vivid(RGB(all[i]>>16&255,all[i]>>8&255,all[i]&255)),land=land_colour(f);least=(std::min)(least,apart(f,land));
            const int off=std::abs(GetRValue(f)-255)+std::abs(GetGValue(f)-140)+std::abs(GetBValue(f)-32);const bool is=land==RGB(196,112,255);violet+=is;
            const bool added=i==7 || i==14 || i==23 || i==29 || i==40 || i==44 || i==57;
            CHECK(is==(off<130 || added));
        }
        CHECK(violet==12+7 && least>=55);std::printf("force colours: %d violet, least distance %.1f\n",violet,least);
    }
    unsigned table[62]={0xFFE82828u,0xFF007838u,0xFF3606C9u};table[60]=~0u;COLORREF got=0;   // as in the running game; the flags on the user's screenshot:
    CHECK(force_rgb(table,0,got) && got==RGB(40,40,232));                               // 조조 blue
    CHECK(force_rgb(table,1,got) && got==RGB(56,120,0));                                // green
    CHECK(force_rgb(table,2,got) && got==RGB(201,6,54));                                // red
    table[0]=0x2828E8FFu;table[2]=0xC90636FFu;CHECK(force_rgb(table,2,got) && got==RGB(201,6,54));   // as in the file
    CHECK(!force_rgb(table,60,got));table[60]=0;CHECK(!force_rgb(table,2,got));
    LARGE_INTEGER a0,a1,fr;QueryPerformanceFrequency(&fr);paint(m,1,p,s);QueryPerformanceCounter(&a0);for(int i=0;i<20;++i)paint(m,1,p,s);QueryPerformanceCounter(&a1);
    std::printf("repaint us %lld\n",(a1.QuadPart-a0.QuadPart)*1000000/fr.QuadPart/20);
    std::printf("{\"ok\":%s}\n",failed?"false":"true");return failed?1:0;
}
