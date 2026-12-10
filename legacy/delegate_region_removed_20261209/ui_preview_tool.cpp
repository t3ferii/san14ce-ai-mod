/* Offline UI preview painter (user 2026-12-09: see the mod's windows before an install). Never attaches to a game process.
 * tools/ui_preview.py composes the original layout sprites into a 1920x1080 canvas and writes a command file; this tool draws the
 * native control texts with GDI and the mod-drawn regions with the SAME code the DLL uses (delegate_panel::render_pixels), then writes
 * the finished canvas back. Only src/delegate_region_paint.h is compiled in (no game code).
 *
 * Command file (UTF-8, one command per line, fields separated by TAB):
 *   canvas  <w> <h> <in.bgra>                       raw BGRA canvas to draw on
 *   font    <ttf path>                              private font for this process (Noto Sans KR)
 *   text    <x> <y> <w> <h> <px> <bold> <RRGGBB> <L|C|R> <text>
 *   list    <0 none|1 officers|2 bases|3 governors>
 *   tab     <0|1>
 *   query   <text>          typing <0|1>
 *   rule    <common> <s1> <s2> <s3> <s4> <s5> <governor>   (0 = 「—」, the star column follows the common value)
 *   row     <id> <cell|cell|...> <trait|trait|...>
 *   chosen  <id>
 *   scroll  <n>
 *   region  <mode 1 reward|2 pick|3 search> <x> <y> <w> <h>
 *   out     <out.bgra>
 */
#include <vector>
#include <string>
#include <stdio.h>
#include <stdlib.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "../src/delegate_region_paint.h"

static std::wstring widen(const std::string &s) {
    if(s.empty())return std::wstring();
    const int n=MultiByteToWideChar(CP_UTF8,0,s.data(),static_cast<int>(s.size()),nullptr,0);
    std::wstring w(static_cast<size_t>(n),L'\0');MultiByteToWideChar(CP_UTF8,0,s.data(),static_cast<int>(s.size()),&w[0],n);return w;
}
static std::vector<std::string> split(const std::string &s,char c) {
    std::vector<std::string> out;size_t a=0;
    for(;;){const size_t b=s.find(c,a);out.push_back(s.substr(a,b==std::string::npos?std::string::npos:b-a));if(b==std::string::npos)break;a=b+1;}
    return out;
}
static bool read_file(const std::wstring &path,std::vector<unsigned char> &out) {
    FILE *f=nullptr;if(_wfopen_s(&f,path.c_str(),L"rb") || !f)return false;
    fseek(f,0,SEEK_END);const long n=ftell(f);fseek(f,0,SEEK_SET);out.resize(static_cast<size_t>(n));
    const size_t got=n>0?fread(out.data(),1,static_cast<size_t>(n),f):0;fclose(f);return got==static_cast<size_t>(n);
}

int wmain(int argc,wchar_t **argv) {
    if(argc<2){fprintf(stderr,"usage: ui_preview_tool <commands.txt>\n");return 2;}
    std::vector<unsigned char> raw;if(!read_file(argv[1],raw)){fprintf(stderr,"cannot read commands\n");return 2;}
    const std::string text(raw.begin(),raw.end());
    int W=0,H=0;std::vector<unsigned> canvas;HDC dc=nullptr;HBITMAP bmp=nullptr;unsigned *bits=nullptr;
    delegate_panel::Model m;m.settings=true;m.native=true;
    int drawn=0;
    for(const std::string &line0:split(text,'\n')) {
        std::string line=line0;if(!line.empty() && line.back()=='\r')line.pop_back();
        if(line.empty() || line[0]=='#')continue;
        const std::vector<std::string> f=split(line,'\t');const std::string &k=f[0];
        auto I=[&](size_t i){return i<f.size()?atoi(f[i].c_str()):0;};
        auto S=[&](size_t i){return i<f.size()?widen(f[i]):std::wstring();};
        if(k=="canvas") {
            W=I(1);H=I(2);std::vector<unsigned char> px;
            if(W<=0 || H<=0 || !read_file(S(3),px) || px.size()!=static_cast<size_t>(W)*H*4){fprintf(stderr,"bad canvas\n");return 3;}
            dc=CreateCompatibleDC(nullptr);
            BITMAPINFO info={};info.bmiHeader.biSize=sizeof(BITMAPINFOHEADER);info.bmiHeader.biWidth=W;info.bmiHeader.biHeight=-H;
            info.bmiHeader.biPlanes=1;info.bmiHeader.biBitCount=32;
            bmp=CreateDIBSection(dc,&info,DIB_RGB_COLORS,reinterpret_cast<void **>(&bits),nullptr,0);
            if(!bmp || !bits){fprintf(stderr,"no dib\n");return 3;}
            SelectObject(dc,bmp);memcpy(bits,px.data(),px.size());
        } else if(k=="font") {
            if(AddFontResourceExW(S(1).c_str(),FR_PRIVATE,nullptr)>0)delegate_panel::face=L"Noto Sans KR";
        } else if(k=="text" && dc) {
            const int px=I(5),bold=I(6);const unsigned rgb=static_cast<unsigned>(strtoul(f.size()>7?f[7].c_str():"FFFFFF",nullptr,16));
            const UINT align=f.size()>8 && f[8]=="L"?DT_LEFT:f.size()>8 && f[8]=="R"?DT_RIGHT:DT_CENTER;
            HFONT font=CreateFontW(-px,0,0,0,bold?FW_BOLD:FW_NORMAL,FALSE,FALSE,FALSE,HANGUL_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,
                                   ANTIALIASED_QUALITY,DEFAULT_PITCH,delegate_panel::face);
            HGDIOBJ of=SelectObject(dc,font);SetBkMode(dc,TRANSPARENT);SetTextColor(dc,RGB((rgb>>16)&255,(rgb>>8)&255,rgb&255));
            RECT r{I(1),I(2),I(1)+I(3),I(2)+I(4)};const std::wstring t=S(9);
            DrawTextW(dc,t.c_str(),-1,&r,align|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX|DT_END_ELLIPSIS);
            SelectObject(dc,of);DeleteObject(font);
        } else if(k=="list")m.list=I(1);
        else if(k=="tab")m.tab=I(1);
        else if(k=="query")m.query=S(1);
        else if(k=="typing")m.typing=I(1)!=0;
        else if(k=="scroll")m.scroll=I(1);
        else if(k=="rule") {
            m.rule.common=I(1);for(int i=0;i<5;++i){const int v=I(2+static_cast<size_t>(i));m.rule.stars[i]=v?v:auto_commands_policy::kCommon;}
            m.rule.governor=I(7);
        } else if(k=="row") {
            delegate_panel::Row r;r.id=static_cast<unsigned>(I(1));
            for(const std::string &c:split(f.size()>2?f[2]:"",'|'))r.cells.push_back(widen(c));
            if(f.size()>3 && !f[3].empty())for(const std::string &t:split(f[3],'|'))r.traits.push_back(widen(t));
            m.rows.push_back(r);
        } else if(k=="chosen") {
            if(m.list==1)m.officers.push_back(static_cast<unsigned short>(I(1)));
            else if(m.list==2)m.bases.push_back(static_cast<unsigned char>(I(1)));
            else m.governors.push_back(static_cast<unsigned char>(I(1)));
        } else if(k=="region" && dc) {
            const int mode=I(1),x=I(2),y=I(3),w=I(4),h=I(5);
            delegate_panel::RegionRect rr{x,y,w,h};
            if(mode!=2){m.reward_r=rr;m.native_pick=false;}else{m.pick_r=rr;m.native_pick=true;}
            if(delegate_panel::region_mode(m)!=mode){fprintf(stderr,"region %d not shown by region_mode (list %d tab %d)\n",mode,m.list,m.tab);return 4;}
            std::vector<unsigned> px;
            if(!delegate_panel::render_pixels(static_cast<unsigned>(w),static_cast<unsigned>(h),1.0,mode,m,px)){fprintf(stderr,"render failed\n");return 4;}
            GdiFlush();
            for(int j=0;j<h;++j)for(int i=0;i<w;++i)if(x+i>=0 && x+i<W && y+j>=0 && y+j<H)bits[static_cast<size_t>(y+j)*W+x+i]=px[static_cast<size_t>(j)*w+i];
            ++drawn;
        } else if(k=="out" && dc) {
            GdiFlush();
            for(int i=0;i<W*H;++i)bits[i]|=0xff000000u;
            FILE *o=nullptr;if(_wfopen_s(&o,S(1).c_str(),L"wb") || !o){fprintf(stderr,"cannot write\n");return 5;}
            fwrite(bits,4,static_cast<size_t>(W)*H,o);fclose(o);
        }
    }
    printf("{\"status\":\"ui_preview_painted\",\"regions\":%d}\n",drawn);
    return 0;
}
