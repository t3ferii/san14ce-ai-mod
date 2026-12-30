// audit1226-31: the pictures a player brings into the editor without moving a file: what he copied (Ctrl+V), the folder his browser saves into and our own folder of pictures.
// Looked at, read and made by one worker, so a large photo never holds the game; what comes out is handed back in the edit frame (tick). Files are only read. No game memory and no
// game function on the worker. The names of the player's files are never logged. Included by scenario_editor_dll.cpp after scenario_editor_tactic_art.inl. docs/SCENARIO_EDITOR.md.
#include <functional>
#include <memory>
#include <sstream>
namespace paste {
// ---- one worker; `then` runs in the edit frame whatever happened (a job that failed leaves its answer empty)
struct Job {std::function<void()> work,then;};
static SRWLOCK gate=SRWLOCK_INIT;static std::vector<Job> jobs;static std::vector<std::function<void()>> done;static bool working;
#ifdef SEDIT_HARNESS
static CONDITION_VARIABLE rested=CONDITION_VARIABLE_INIT;   // working went off
#endif
static void run_one(Job &j) {
    try {if(j.work)j.work();} catch(...) {editor_log("scenario_editor_paste_failed",0,0);}
    j.work=nullptr;AcquireSRWLockExclusive(&gate);if(j.then)done.push_back(std::move(j.then));ReleaseSRWLockExclusive(&gate);
}
static DWORD WINAPI serve(void *) {
#ifndef SEDIT_HARNESS   // the check does nothing but wait for it
    SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
#endif
    for(;;) {
        Job j;AcquireSRWLockExclusive(&gate);
        if(jobs.empty()) {
            working=false;
#ifdef SEDIT_HARNESS
            WakeAllConditionVariable(&rested);
#endif
            ReleaseSRWLockExclusive(&gate);return 0;
        }
        j=std::move(jobs.front());jobs.erase(jobs.begin());ReleaseSRWLockExclusive(&gate);run_one(j);
    }
}
static void later(std::function<void()> work,std::function<void()> then,bool first=false) {   // first: before the small pictures of a folder
    AcquireSRWLockExclusive(&gate);jobs.insert(first?jobs.begin():jobs.end(),Job{std::move(work),std::move(then)});
    if(!working) {HANDLE h=CreateThread(nullptr,0,&serve,nullptr,0,nullptr);if(h) {working=true;CloseHandle(h);}}
    ReleaseSRWLockExclusive(&gate);
#ifdef SEDIT_HARNESS
    // the check goes the way of the game, over the worker, and waits for it: asleep (edui1228-33; Sleep(0) over and over took longer than the work). A worker that does not end is a failed check
    AcquireSRWLockExclusive(&gate);const ULONGLONG until=GetTickCount64()+180000;
    while(working) {const ULONGLONG at=GetTickCount64();if(at>=until) {printf("MISS the worker of the pictures does not end\n");fflush(nullptr);_exit(9);}SleepConditionVariableSRW(&rested,&gate,static_cast<DWORD>(until-at),0);}
    ReleaseSRWLockExclusive(&gate);
#endif
}
static void answers() {std::vector<std::function<void()>> now;AcquireSRWLockExclusive(&gate);now.swap(done);ReleaseSRWLockExclusive(&gate);for(auto &f:now)f();}   // edit frame
// ---- the folders. A place = a file by its whole path; the list of them only grows, so a place always means the same file
struct Seen {std::wstring path;share::Stamp stamp;};
static std::vector<std::wstring> places;static std::map<std::wstring,unsigned> place_at;
static unsigned place_of_file(const std::wstring &path) {const auto was=place_at.find(path);if(was!=place_at.end())return was->second;places.push_back(path);return place_at[path]=static_cast<unsigned>(places.size()-1);}
static std::wstring name_of(const std::wstring &path) {return path.substr(path.find_last_of(L"\\/")+1);}
static std::wstring known_downloads() {   // empty = not known
    std::wstring at;
    using Known=HRESULT(WINAPI *)(const GUID &,DWORD,HANDLE,PWSTR *);static const GUID id={0x374DE290,0x123F,0x4565,{0x91,0x64,0x39,0xC4,0x92,0x5E,0x46,0x7B}};
    HMODULE shell=LoadLibraryExW(L"shell32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);const auto ask=shell?reinterpret_cast<Known>(reinterpret_cast<void *>(GetProcAddress(shell,"SHGetKnownFolderPath"))):nullptr;
    PWSTR path=nullptr;if(ask && SUCCEEDED(ask(id,0,nullptr,&path)) && path)at=path;
    if(path)CoTaskMemFree(path);
    return at;
}
static std::wstring downloads() {
    static std::wstring at;static bool asked;if(asked)return at;asked=true;
#ifdef SEDIT_HARNESS
    at=game_folder()+L"\\DOWNLOADS";CreateDirectoryW(at.c_str(),nullptr);   // the check never looks into the folders of whoever runs it
#else
    at=known_downloads();
#endif
    return at;
}
constexpr DWORD NotHere=FILE_ATTRIBUTE_DIRECTORY|FILE_ATTRIBUTE_HIDDEN|FILE_ATTRIBUTE_SYSTEM|FILE_ATTRIBUTE_OFFLINE|FILE_ATTRIBUTE_RECALL_ON_OPEN|FILE_ATTRIBUTE_RECALL_ON_DATA_ACCESS;   // the last two: a file that lies in a cloud only and would be fetched
constexpr size_t NewestMost=60,FolderMost=2000;
static std::vector<Seen> pictures_in(const std::wstring &dir,bool newest) {   // newest first and the newest only; else by name
    struct One {Seen s;uint64_t when;};std::vector<One> all;std::vector<Seen> out;if(dir.empty())return out;
    WIN32_FIND_DATAW fd{};HANDLE h=FindFirstFileW((dir+L"\\*").c_str(),&fd);if(h==INVALID_HANDLE_VALUE)return out;
    const auto time=[](const FILETIME &t) {return static_cast<uint64_t>(t.dwHighDateTime)<<32|t.dwLowDateTime;};
    do {
        if((fd.dwFileAttributes&NotHere) || !art::picture_name(fd.cFileName) || (!fd.nFileSizeLow && !fd.nFileSizeHigh))continue;
        One o;o.s.path=dir+L"\\"+fd.cFileName;o.s.stamp.size=static_cast<uint64_t>(fd.nFileSizeHigh)<<32|fd.nFileSizeLow;o.s.stamp.time=time(fd.ftLastWriteTime);o.when=std::max(o.s.stamp.time,time(fd.ftCreationTime));all.push_back(std::move(o));
    } while(all.size()<20000 && FindNextFileW(h,&fd));
    FindClose(h);
    std::sort(all.begin(),all.end(),[newest](const One &a,const One &b) {return newest && a.when!=b.when?a.when>b.when:a.s.path<b.s.path;});
    if(all.size()>(newest?NewestMost:FolderMost))all.resize(newest?NewestMost:FolderMost);
    for(One &o:all)out.push_back(std::move(o.s));
    return out;
}
// what is shown now (edit frame)
static int from_downloads=-1;   // -1: nobody chose; our own folder when there is something in it
static std::vector<unsigned> files;static std::map<unsigned,share::Stamp> stamps;static bool files_read;static ULONGLONG looked_at;static bool looking;
struct Small {art::Image px;bool asked=false,read=false;};static std::map<unsigned,Small> thumbs;static bool news;   // news: the page has to be drawn again
static std::wstring source() {return from_downloads==1?downloads():tactic_art::folder();}
static void look_again() {looked_at=0;files_read=false;files.clear();}
static void look(ULONGLONG now) {   // about once a second while a page shows the files: a picture that is saved meanwhile comes by itself
    if(looking || (files_read && now-looked_at<1000))return;
    if(from_downloads<0)from_downloads=pictures_in(tactic_art::folder(),false).empty()?1:0;
    looking=true;looked_at=now;const std::wstring dir=source();const bool newest=from_downloads==1;auto got=std::make_shared<std::vector<Seen>>();
    later([got,dir,newest] {*got=pictures_in(dir,newest);},[got,dir] {
        looking=false;if(dir!=source()) {looked_at=0;return;}
        news=news || !files_read;files_read=true;std::vector<unsigned> list;
        for(const Seen &s:*got) {const unsigned at=place_of_file(s.path);list.push_back(at);const auto was=stamps.find(at);if(was==stamps.end() || !(was->second==s.stamp)) {stamps[at]=s.stamp;thumbs.erase(at);news=true;}}
        news=news || list!=files;files.swap(list);
    });
}
static const Small &thumb(unsigned place) {   // read when it is first looked at
    if(thumbs.size()>300 && !thumbs.count(place))thumbs.clear();
    Small &s=thumbs[place];if(s.asked)return s;
    s.asked=true;const std::wstring path=place<places.size()?places[place]:std::wstring();auto got=std::make_shared<art::Image>();
    later([got,path] {art::Image m;if(!path.empty() && art::open_picture(path.c_str(),nullptr,0,192,m)==art::OpenedGood)*got=std::move(m);},[got,place] {   // a file that changed meanwhile was asked again: its answer comes after this one
        const auto it=thumbs.find(place);if(it==thumbs.end())return;
        it->second.px=std::move(*got);it->second.read=true;news=true;
    });
    return s;
}
// ---- a picture to work with
constexpr unsigned WorkMost=3072,ViewMost=512;
struct Photo {
    art::Image whole,keyed,view,view_keyed;   // keyed: the background of one colour made empty (nothing in it when it has none). view: for the page
    art::FaceFrame frame;bool hole=false,keyed_hole=false,light=false,faint=false;std::wstring name;std::string stored;unsigned size[2]={};   // stored: its name among the kept ones (Source). hole: it came with an empty background; keyed_hole: so has the keyed one. light: its colour is a light one. faint: too few pixels
};
enum Why:unsigned {WhyGood=0,WhyNothing,WhyBusy,WhyBad,WhyBig,WhyNoFile};
static std::wstring word(unsigned why) {
    switch(why) {
    case WhyNothing:return L"복사한 그림이 없습니다. 그림을 복사한 뒤 다시 Ctrl+V를 누르세요.";
    case WhyBusy:return L"다른 프로그램이 복사한 것을 쓰고 있습니다. 잠시 뒤에 다시 누르세요.";
    case WhyBig:return L"그림이 너무 큽니다. 가로와 세로가 8192 픽셀 안이어야 합니다.";
    case WhyNoFile:return L"복사한 파일에 그림이 없습니다. PNG나 JPG 파일을 복사하세요.";
    default:return L"그림 파일을 읽지 못했습니다. PNG나 JPG 파일인지 확인하세요.";
    }
}
static art::Image view_of(const art::Image &m) {const double k=std::min(1.0,static_cast<double>(ViewMost)/std::max(1u,std::max(m.w,m.h)));return art::scaled(m,std::max(1u,static_cast<unsigned>(m.w*k+.5)),std::max(1u,static_cast<unsigned>(m.h*k+.5)));}
static void prepare(Photo &p) {   // worker
    p.hole=art::see_through(p.whole);p.faint=std::min(p.size[0],p.size[1])<256;
    if(!p.hole) {p.keyed=p.whole;if(art::key_out(p.keyed)) {const uint8_t *a=p.whole.at(0,0);p.light=std::min({a[0],a[1],a[2]})>=200;p.view_keyed=view_of(p.keyed);p.keyed_hole=art::see_through(p.keyed);} else p.keyed=art::Image{};}
    p.view=view_of(p.whole);p.frame=art::frame_default(p.keyed.w?p.keyed:p.whole);
}
static unsigned why_of(unsigned opened) {return opened==art::OpenedGood?WhyGood:opened==art::OpenedTooBig?WhyBig:WhyBad;}
static unsigned photo_from(const std::wstring &path,Photo &p,unsigned most=WorkMost) {   // worker
    p.name=name_of(path);const unsigned r=art::open_picture(path.c_str(),nullptr,0,most,p.whole,p.size);if(r==art::OpenedGood)prepare(p);
    return why_of(r);
}
// ---- gamecheck1227-14 (user 2026-12-27 「한번 골라도 또 수정가능하게」): the picture a face was made of stays beside the face, under a name that comes from what is in it, so several faces out of one picture
// keep it once. scenario_editor_picture_page.inl, keep_recipe. It never goes into the shared file (share::write_art takes the three sizes only).
constexpr unsigned KeepMost=2048;
struct Source {std::string name,png;double by=1;};   // by: how much smaller it is kept. png empty: it lies there already
static std::wstring source_path(const std::string &name) {return share::made_folder()+L"\\"+std::wstring(name.begin(),name.end())+L".png";}
static bool source_name(const std::string &name) {return name.size()==16 && name.find_first_not_of("0123456789abcdef")==std::string::npos;}
static Source source_of(const Photo &p) {   // worker; no name = it could not be made
    Source s;if(!p.stored.empty() && GetFileAttributesW(source_path(p.stored).c_str())!=INVALID_FILE_ATTRIBUTES) {s.name=p.stored;return s;}
    s.by=std::min(1.0,static_cast<double>(KeepMost)/std::max(1u,std::max(p.whole.w,p.whole.h)));
    s.png=art::png_of(s.by<1?art::scaled(p.whole,std::max(1u,static_cast<unsigned>(p.whole.w*s.by+.5)),std::max(1u,static_cast<unsigned>(p.whole.h*s.by+.5))):p.whole);if(s.png.empty())return s;
    char name[20];sprintf_s(name,"%08x%08x",sedit::tag_hash(s.png.data(),s.png.size()),sedit::tag_hash(s.png.data(),s.png.size(),0x9E3779B9u));s.name=name;return s;
}
// ---- the clipboard (worker). Bytes are copied and it is given back at once
struct Clip {unsigned why=WhyNothing;std::string bytes;bool plain=false;std::vector<std::wstring> files;};   // plain: a CF_DIB, whose fourth byte means nothing
static bool clip_bytes(UINT form,std::string &out) {
    const HANDLE h=IsClipboardFormatAvailable(form)?GetClipboardData(form):nullptr;if(!h)return false;
    const SIZE_T n=GlobalSize(h);const void *p=n && n<(1u<<30)?GlobalLock(h):nullptr;if(!p)return false;
    out.assign(static_cast<const char *>(p),n);GlobalUnlock(h);return true;
}
static Clip system_clip() {
    Clip c;bool open=false;for(int i=0;i<8 && !open;++i) {open=OpenClipboard(nullptr)!=0;if(!open)Sleep(30);}
    if(!open) {c.why=WhyBusy;return c;}
    try {
        std::string b;
        if(clip_bytes(CF_HDROP,b)) {
            for(const std::wstring &f:art::dropped(reinterpret_cast<const uint8_t *>(b.data()),b.size()))if(art::picture_name(f))c.files.push_back(f);
            c.why=c.files.empty()?WhyNoFile:WhyGood;
        } else {
            for(const wchar_t *name:{L"PNG",L"image/png"})if(c.why!=WhyGood)if(const UINT form=RegisterClipboardFormatW(name))if(clip_bytes(form,c.bytes))c.why=WhyGood;
            for(const UINT form:{static_cast<UINT>(CF_DIBV5),static_cast<UINT>(CF_DIB)})if(c.why!=WhyGood && clip_bytes(form,b)) {c.bytes=art::bmp_of(reinterpret_cast<const uint8_t *>(b.data()),b.size());if(!c.bytes.empty()) {c.plain=true;c.why=WhyGood;}}
        }
    } catch(...) {c.why=WhyBad;}
    CloseClipboard();return c;
}
#ifdef SEDIT_HARNESS
static Clip harness_clip;   // what the check copied: the clipboard of whoever runs it is not touched. system_clip: tests/scenario_editor_picture_checks.inl, clip_checks
static Clip clip() {return harness_clip;}
#else
static Clip clip() {return system_clip();}
#endif
struct Taken {unsigned why=WhyBad;std::shared_ptr<Photo> photo;std::vector<std::wstring> files;};   // files: more than one was copied
static void take(Taken &t) {   // worker
    Clip c=clip();t.why=c.why;if(c.why!=WhyGood)return;
    if(c.files.size()>1) {t.files=std::move(c.files);return;}
    auto p=std::make_shared<Photo>();
    if(!c.files.empty())t.why=photo_from(c.files[0],*p);
    else {
        const unsigned r=art::open_picture(nullptr,reinterpret_cast<const uint8_t *>(c.bytes.data()),c.bytes.size(),WorkMost,p->whole,p->size);
        if(r==art::OpenedGood) {if(c.plain)art::make_full(p->whole);prepare(*p);}
        t.why=why_of(r);
    }
    if(t.why==WhyGood)t.photo=std::move(p);
}
}
