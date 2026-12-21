#pragma once
// Reads the report window's pictures (advisor_skins.h) for native_advisor_overlay.inl. Apart from the list because wincodec.h brings rpcndr.h's
// macros (small), which the report's own files must not get (docs/MOD_DEV_LESSONS.md G24). Owned by shared-overlay.
#include <cstdio>
#include <new>
#include <vector>
#include <windows.h>
#include <wincodec.h>
#include "advisor_skins.h"
#pragma comment(lib,"ole32.lib")
#pragma comment(lib,"windowscodecs.lib")   // the WIC GUIDs only
namespace advisor_skins {
// skins.bin: "ASKN", u32 1, u32 count, count x {u32 number, u32 offset, u32 length, u32 width, u32 height}, JPEG files. number 0 = the small pictures of
// 1.. under each other (kThumbW x kThumbH each).
inline bool decode(const std::vector<unsigned char> &jpeg,unsigned want_w,unsigned want_h,std::vector<unsigned> &out) {
    IWICImagingFactory *factory=nullptr;IWICStream *stream=nullptr;IWICBitmapDecoder *decoder=nullptr;IWICBitmapFrameDecode *frame=nullptr;IWICFormatConverter *convert=nullptr;
    UINT w=0,h=0;
    bool ok=SUCCEEDED(CoCreateInstance(CLSID_WICImagingFactory,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&factory))) && SUCCEEDED(factory->CreateStream(&stream)) &&
        SUCCEEDED(stream->InitializeFromMemory(const_cast<BYTE *>(jpeg.data()),static_cast<DWORD>(jpeg.size()))) && SUCCEEDED(factory->CreateDecoderFromStream(stream,nullptr,WICDecodeMetadataCacheOnDemand,&decoder)) &&
        SUCCEEDED(decoder->GetFrame(0,&frame)) && SUCCEEDED(frame->GetSize(&w,&h)) && w==want_w && h==want_h && SUCCEEDED(factory->CreateFormatConverter(&convert)) &&
        SUCCEEDED(convert->Initialize(frame,GUID_WICPixelFormat32bppBGR,WICBitmapDitherTypeNone,nullptr,0,WICBitmapPaletteTypeCustom));
    if(ok) {
        out.resize(static_cast<size_t>(w)*h);
        ok=SUCCEEDED(convert->CopyPixels(nullptr,w*4,w*h*4,reinterpret_cast<BYTE *>(out.data())));
        for(unsigned &p:out)p|=0xff000000u;
    }
    if(convert)convert->Release();
    if(frame)frame->Release();
    if(decoder)decoder->Release();
    if(stream)stream->Release();
    if(factory)factory->Release();
    return ok;
}
// A missing, cut or foreign file is false: the caller draws 기본. Needs COM on the calling thread.
inline bool load(const wchar_t *path,unsigned number,std::vector<unsigned> &out,unsigned &w,unsigned &h) {
    FILE *f=nullptr;if(_wfopen_s(&f,path,L"rb")!=0 || !f)return false;
    unsigned head[3]{},entry[5]{};bool found=false;std::vector<unsigned char> jpeg;
    if(fread(head,4,3,f)==3 && head[0]==0x4e4b5341u && head[1]==1 && head[2]<=64)
        for(unsigned i=0;i<head[2] && !found && fread(entry,4,5,f)==5;++i)found=entry[0]==number;
    if(found && entry[2] && entry[2]<=(16u<<20) && entry[3] && entry[3]<=4096 && entry[4] && entry[4]<=4096 && fseek(f,static_cast<long>(entry[1]),SEEK_SET)==0) {
        jpeg.resize(entry[2]);if(fread(jpeg.data(),1,jpeg.size(),f)!=jpeg.size())jpeg.clear();
    }
    fclose(f);
    if(jpeg.empty() || !decode(jpeg,entry[3],entry[4],out))return false;
    w=entry[3];h=entry[4];return number || (w==static_cast<unsigned>(kThumbW) && h==static_cast<unsigned>(kThumbH)*(kCount-1));
}
// One picture is read at a time on its own short thread, so neither the game's frame nor the render thread waits for the file.
struct Loader {
    SRWLOCK lock=SRWLOCK_INIT;
    bool busy=false,thumbs_ready=false;unsigned failed=0,ready=0,w=0,h=0;   // ready = the skin in pixels, failed = a bit per number
    std::vector<unsigned> pixels,thumbs;wchar_t path[MAX_PATH]{};
    volatile LONG shown=0;   // the skin whose texture the overlay holds; written by the render thread
    struct Job {Loader *self;unsigned number;};
    static DWORD WINAPI entry(void *p) {const Job job=*static_cast<Job *>(p);delete static_cast<Job *>(p);job.self->run(job.number);return 0;}
    void request(unsigned number) {
        AcquireSRWLockExclusive(&lock);
        const bool have=number?ready==number || shown==static_cast<LONG>(number):thumbs_ready;
        if(!busy && !have && number<kCount && !(failed&(1u<<number))) {
            busy=true;
            Job *job=new(std::nothrow) Job{this,number};
            HANDLE thread=job?CreateThread(nullptr,0,&entry,job,0,nullptr):nullptr;
            if(thread)CloseHandle(thread);else {delete job;busy=false;failed|=1u<<number;}
        }
        ReleaseSRWLockExclusive(&lock);
    }
    void run(unsigned number) {
        std::vector<unsigned> got;unsigned gw=0,gh=0;bool ok=false;
        const HRESULT com=CoInitializeEx(nullptr,COINIT_MULTITHREADED);
        try {ok=load(path,number,got,gw,gh);} catch(...) {ok=false;}
        if(SUCCEEDED(com))CoUninitialize();
        AcquireSRWLockExclusive(&lock);
        if(!ok)failed|=1u<<number;
        else if(number){pixels.swap(got);w=gw;h=gh;ready=number;}
        else {thumbs.swap(got);thumbs_ready=true;}
        busy=false;
        ReleaseSRWLockExclusive(&lock);
    }
};
}
