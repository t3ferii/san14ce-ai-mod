#pragma once
// map1223-79/82 (user 2026-12-23 「네모 주위로 지형이 자연스럽게 연결되면 되잖아」): a scenario's own painted picture for the screens before a game, from the
// text of its `picture` line: "<JPEG, base64> <PNG, base64>" - the colours, and how much of the 3D map they cover (grey, 255 = all). Made by
// tools/map_mock/backdrop_picture.py. Read by native_start_backdrop.inl on a pool thread; no game call, no file.
#include <string>
#include <vector>
#include <windows.h>
#include <wincodec.h>
#ifdef small
#undef small   // rpcndr.h
#endif
#pragma comment(lib,"ole32.lib")
#pragma comment(lib,"windowscodecs.lib")   // the WIC GUIDs only
namespace start_picture {
constexpr unsigned Wide=2000,High=1500,CoverWide=1000,CoverHigh=750;
struct Picture {std::vector<unsigned> colour;std::vector<unsigned char> cover;};   // colour: 0x00RRGGBB
inline bool bytes_of(const char *text,size_t size,std::vector<unsigned char> &out) {
    out.clear();out.reserve(size*3/4);unsigned bits=0,have=0;
    while(size && text[size-1]=='=')--size;
    for(size_t i=0;i<size;++i) {
        const char c=text[i];const int d=c>='A' && c<='Z'?c-'A':c>='a' && c<='z'?c-'a'+26:c>='0' && c<='9'?c-'0'+52:c=='+'?62:c=='/'?63:-1;if(d<0)return false;
        bits=bits<<6|static_cast<unsigned>(d);have+=6;if(have>=8) {have-=8;out.push_back(static_cast<unsigned char>(bits>>have&255u));}
    }
    return !out.empty();
}
inline bool pixels_of(std::vector<unsigned char> &file,unsigned wide,unsigned high,std::vector<unsigned> &out) {   // needs COM on this thread
    IWICImagingFactory *factory=nullptr;IWICStream *stream=nullptr;IWICBitmapDecoder *decoder=nullptr;IWICBitmapFrameDecode *frame=nullptr;IWICFormatConverter *convert=nullptr;UINT w=0,h=0;
    bool ok=SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))) && SUCCEEDED(factory->CreateStream(&stream)) &&
        SUCCEEDED(stream->InitializeFromMemory(file.data(),static_cast<DWORD>(file.size()))) && SUCCEEDED(factory->CreateDecoderFromStream(stream,nullptr,WICDecodeMetadataCacheOnDemand,&decoder)) &&
        SUCCEEDED(decoder->GetFrame(0,&frame)) && SUCCEEDED(frame->GetSize(&w,&h)) && w==wide && h==high && SUCCEEDED(factory->CreateFormatConverter(&convert)) &&
        SUCCEEDED(convert->Initialize(frame,GUID_WICPixelFormat32bppBGR,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
    if(ok) {out.resize(static_cast<size_t>(w)*h);ok=SUCCEEDED(convert->CopyPixels(nullptr,w*4,w*h*4,reinterpret_cast<BYTE *>(out.data())));}
    if(convert)convert->Release();
    if(frame)frame->Release();
    if(decoder)decoder->Release();
    if(stream)stream->Release();
    if(factory)factory->Release();
    return ok;
}
inline bool read(const std::string &text,Picture &out) {   // false: not such a picture, the caller draws without it
    const size_t gap=text.find(' ');if(gap==std::string::npos)return false;
    std::vector<unsigned char> colour,cover;if(!bytes_of(text.data(),gap,colour) || !bytes_of(text.data()+gap+1,text.size()-gap-1,cover))return false;
    const HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);std::vector<unsigned> grey;bool ok=false;
    try {ok=pixels_of(colour,Wide,High,out.colour) && pixels_of(cover,CoverWide,CoverHigh,grey);} catch(...) {ok=false;}
    if(SUCCEEDED(com))CoUninitialize();
    if(!ok)return false;
    out.cover.resize(grey.size());for(size_t i=0;i<grey.size();++i)out.cover[i]=static_cast<unsigned char>(grey[i]&255u);
    return true;
}
}
