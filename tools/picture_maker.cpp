// audit1226-11: the player's own picture made into what the game reads: a face (large, middle, small) or the cut-in of a tactic (large, small).
// Runs on the maker's PC (tools/picture_maker.py builds and calls it); not in any package. The sizes and the packing are the editor's own code.
//   picture_maker face <picture> <folder> <preview.png> [--frame cx,cy,side] [--key]
//   picture_maker cut  <picture> <folder> <preview.png> [--key]
// Prints: tag, the frame it took. The files are <folder>\<tag>_L.zp, _M.zp, _S.zp: the folder `made` of the scenario editor.
#define NOMINMAX
#include "../src/scenario_editor_model.h"
#include "../src/scenario_editor_face_art.h"
#include <cstdio>
#include <cwchar>
#pragma comment(lib,"user32.lib")
#pragma comment(lib,"shell32.lib")
#include <shellapi.h>
static bool save_png(const std::wstring &path,const art::Image &m) {
    const HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);IWICImagingFactory *f=nullptr;IWICStream *s=nullptr;IWICBitmapEncoder *e=nullptr;IWICBitmapFrameEncode *r=nullptr;IPropertyBag2 *bag=nullptr;
    std::vector<uint8_t> px(m.px);for(size_t i=0;i<px.size();i+=4)std::swap(px[i],px[i+2]);
    WICPixelFormatGUID form=GUID_WICPixelFormat32bppBGRA;
    const bool ok=SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&f))) && SUCCEEDED(f->CreateStream(&s)) && SUCCEEDED(s->InitializeFromFilename(path.c_str(),GENERIC_WRITE)) &&
        SUCCEEDED(f->CreateEncoder(GUID_ContainerFormatPng,nullptr,&e)) && SUCCEEDED(e->Initialize(s,WICBitmapEncoderNoCache)) && SUCCEEDED(e->CreateNewFrame(&r,&bag)) && SUCCEEDED(r->Initialize(bag)) &&
        SUCCEEDED(r->SetSize(m.w,m.h)) && SUCCEEDED(r->SetPixelFormat(&form)) && form==GUID_WICPixelFormat32bppBGRA && SUCCEEDED(r->WritePixels(m.h,m.w*4,static_cast<UINT>(px.size()),px.data())) && SUCCEEDED(r->Commit()) && SUCCEEDED(e->Commit());
    if(bag)bag->Release();
    if(r)r->Release();
    if(e)e->Release();
    if(s)s->Release();
    if(f)f->Release();
    if(SUCCEEDED(com))CoUninitialize();
    return ok;
}
static void lay(art::Image &to,const art::Image &m,unsigned left) {   // over the page, by what can be seen
    for(unsigned y=0;y<m.h && y<to.h;++y)for(unsigned x=0;x<m.w && left+x<to.w;++x) {uint8_t *q=to.at(left+x,y);const uint8_t *p=m.at(x,y);for(unsigned c=0;c<3;++c)q[c]=static_cast<uint8_t>((p[c]*p[3]+q[c]*(255-p[3]))/255);}
}
static bool write(const std::wstring &path,const std::string &b) {
    HANDLE h=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);if(h==INVALID_HANDLE_VALUE)return false;
    DWORD n=0;const bool ok=WriteFile(h,b.data(),static_cast<DWORD>(b.size()),&n,nullptr) && n==b.size();CloseHandle(h);if(!ok)DeleteFileW(path.c_str());return ok;
}
int main() {
    int n=0;LPWSTR *v=CommandLineToArgvW(GetCommandLineW(),&n);SetConsoleOutputCP(CP_UTF8);
    if(!v || n<5 || (wcscmp(v[1],L"face") && wcscmp(v[1],L"cut"))) {printf("picture_maker face|cut <picture> <folder> <preview.png> [--frame cx,cy,side] [--key]\n");return 2;}
    const bool face=!wcscmp(v[1],L"face");art::Image m;if(!art::load(v[2],m)) {printf("그림을 읽지 못했습니다. PNG, JPG, BMP로 가로와 세로가 8192픽셀 이하여야 합니다.\n");return 3;}
    bool key=false,given=false;art::FaceFrame f;
    for(int i=5;i<n;++i) {if(!wcscmp(v[i],L"--key"))key=true;else if(!wcscmp(v[i],L"--frame") && i+1<n && swscanf_s(v[++i],L"%lf,%lf,%lf",&f.cx,&f.cy,&f.side)==3)given=true;else {printf("모르는 인자입니다.\n");return 2;}}
    if(key && !art::key_out(m)) {printf("배경이 한 가지 색이 아니라서 지울 수 없습니다.\n");return 4;}
    if(!given)f=art::frame_default(m);
    std::string part[3];art::Image page;page.size(face?512u*3u:1024u+512u,face?512u:1024u);for(size_t i=0;i<page.px.size();i+=4) {page.px[i]=38;page.px[i+1]=42;page.px[i+2]=52;page.px[i+3]=255;}
    if(face) {
        const art::FaceImages x=art::face_images(m,f);const art::FaceFiles z=art::face_parts(x);if(!z.good()) {printf("세 크기를 만들지 못했습니다.\n");return 5;}
        for(unsigned k=0;k<3;++k) {part[k]=z.part[k];lay(page,k<2?art::scaled(x.part[k],512,512):x.part[k],k*512);}
    } else {
        const art::Parts p=art::cut_parts(m);if(!p.good()) {printf("컷인을 만들지 못했습니다.\n");return 5;}
        part[0]=p.large;part[2]=p.small_;const art::Image big=art::fitted(m,1024,1024,1024,true);lay(page,big,0);lay(page,art::scaled(big,512,512),1024);
    }
    uint32_t checks[3]={};for(unsigned k=0;k<3;++k)if(!part[k].empty())checks[k]=sedit::tag_hash(part[k].data(),part[k].size());
    const uint32_t tag=sedit::face_tag(checks);const std::wstring dir=v[3];CreateDirectoryW(dir.c_str(),nullptr);
    for(unsigned k:{1u,2u,0u}) {   // the large one last: the editor looks for it
        if(part[k].empty())continue;
        wchar_t name[32];swprintf_s(name,L"\\%08x_%c.zp",tag,L"LMS"[k]);if(!write(dir+name,part[k])) {printf("파일을 쓰지 못했습니다.\n");return 6;}
    }
    if(!save_png(v[4],page)) {printf("미리 보기를 쓰지 못했습니다.\n");return 7;}
    printf("tag %08x\nframe %.0f,%.0f,%.0f\npicture %u %u\nbytes %zu %zu %zu\n",tag,f.cx,f.cy,f.side,m.w,m.h,part[0].size(),part[1].size(),part[2].size());return 0;
}
