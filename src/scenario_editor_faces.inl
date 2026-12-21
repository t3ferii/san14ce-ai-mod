// Portraits for the scenario editor (user 2026-12-19 baseid-69·77: 초상화 줄). Included by scenario_editor_ui.inl inside namespace panel. Own worker, as in native_advisor_briefing.inl (that one lives in another DLL): it reads the original archive 0002\ScreenLayout.rdb and
// 0005\*.bin through the pure functions of advisor_face_files.h. Files are only read; no game memory, no game function on the worker.
namespace faces_read {
constexpr unsigned ItemFace=1u<<20;   // baseid-85: ItemFace + picture = a treasure's picture
struct Spot {std::uint32_t bank=0;int sub=-1;std::uint64_t offset=0,size=0;unsigned page=0;int pack=-1;};
static SRWLOCK guard=SRWLOCK_INIT;
static std::vector<unsigned> wanted;                                             // guard
static std::vector<std::pair<unsigned,std::vector<std::uint8_t>>> done;          // guard: pixels empty = no such face
static volatile LONG state;                                                      // 0 not started, 1 indexing, 2 ready, 3 failed
static std::map<unsigned,Spot> index;                                            // worker, read-only after state 2
static std::wstring folder;                                                      // game folder ending in a backslash
static HANDLE wake;
struct Bank {std::uint32_t bank;int sub;HANDLE file;};
static std::vector<Bank> banks;static HANDLE packs[face_files::kPortraitFiles];static bool pack_tried[face_files::kPortraitFiles];
static HANDLE open(const std::wstring &path) {
    HANDLE h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,FILE_FLAG_RANDOM_ACCESS,nullptr);
    return h==INVALID_HANDLE_VALUE?nullptr:h;
}
static HANDLE bank(std::uint32_t b,int sub) {
    for(const Bank &k:banks)if(k.bank==b && k.sub==sub)return k.file;
    HANDLE h=open(folder+L"0002\\"+face_files::bank_file(L"ScreenLayout",b,sub));banks.push_back({b,sub,h});return h;
}
static HANDLE pack(unsigned f) {
    if(f>=face_files::kPortraitFiles)return nullptr;
    if(!packs[f] && !pack_tried[f]) {
        pack_tried[f]=true;wchar_t name[24]={};swprintf_s(name,L"0005\\%03u.bin",f);
        packs[f]=open(folder+name);if(!packs[f])packs[f]=open(folder+L"DLC\\"+name);
    }
    return packs[f];
}
static bool read(HANDLE h,std::uint64_t offset,std::uint64_t size,std::vector<std::uint8_t> &out) {
    if(!h || !size || size>face_files::kEntryLimit)return false;
    out.resize(static_cast<size_t>(size));OVERLAPPED at{};at.Offset=static_cast<DWORD>(offset);at.OffsetHigh=static_cast<DWORD>(offset>>32);DWORD got=0;
    return ReadFile(h,out.data(),static_cast<DWORD>(size),&got,&at) && got==size;
}
static void build_index() {
    using namespace face_files;
    std::vector<std::uint8_t> bytes,raw,table;std::vector<Entry> entries;
    {
        HANDLE h=open(folder+L"0002\\ScreenLayout.rdb");LARGE_INTEGER size{};
        const bool ok=h && GetFileSizeEx(h,&size) && size.QuadPart>0 && size.QuadPart<(32ll<<20) && read(h,0,static_cast<std::uint64_t>(size.QuadPart),bytes);
        if(h)CloseHandle(h);
        if(!ok || !parse_index(bytes.data(),bytes.size(),entries))return;
    }
    std::vector<const Entry *> body;std::map<std::uint32_t,const Entry *> textures;
    for(const Entry &e:entries)if(e.body)body.push_back(&e);
    std::sort(body.begin(),body.end(),[](const Entry *a,const Entry *b) {return a->bank!=b->bank?a->bank<b->bank:a->sub!=b->sub?a->sub<b->sub:a->offset<b->offset;});
    for(const Entry *e:body)if(e->type==kTypeG1T)textures.emplace(e->ktid,e);
    std::vector<std::pair<unsigned,unsigned>> found;
    for(size_t i=1;i<body.size();++i) {   // the sprite table of a face stands right after its texture (advisor_face_files.h)
        const Entry &e=*body[i],&prev=*body[i-1];
        if(e.type!=kTypeSprite || e.dsize>4+104*4 || prev.bank!=e.bank || prev.sub!=e.sub || e.offset<prev.offset+prev.size)continue;
        const std::uint64_t gap=e.offset-(prev.offset+prev.size);const Entry *texture=prev.type==kTypeG1T && gap<16?&prev:nullptr;
        if(!texture && gap>=0x38 && gap<=kEntryLimit) {
            StoredHead head;
            if(!read(bank(e.bank,e.sub),prev.offset+prev.size,0x30,raw) || !stored_head(raw.data(),raw.size(),head) || head.type!=kTypeG1T)continue;
            const auto listed=textures.find(head.ktid);if(listed!=textures.end())texture=listed->second;
        }
        if(!texture || !read(bank(e.bank,e.sub),e.offset,e.size,raw) || !decompress_entry(raw.data(),raw.size(),table))continue;
        found.clear();sprite_faces(table.data(),table.size(),found);
        for(const auto &f:found) {Spot s;s.bank=texture->bank;s.sub=texture->sub;s.offset=texture->offset;s.size=texture->size;s.page=f.second;index[f.first]=s;}
        found.clear();sprite_items(table.data(),table.size(),found);
        for(const auto &t:found) {Spot s;s.bank=texture->bank;s.sub=texture->sub;s.offset=texture->offset;s.size=texture->size;s.page=t.second;index[ItemFace+t.first]=s;}
    }
    std::vector<Portrait> busts;
    for(unsigned f=0;f<kPortraitFiles;++f) {
        if(!read(pack(f),0,4,table))continue;
        const std::uint64_t count=u32(table.data());
        if(count>4096 || !read(pack(f),0,4+8*count,table) || !portrait_entries(table.data(),table.size(),f,busts))continue;
        for(const Portrait &b:busts) {Spot s;s.pack=static_cast<int>(f);s.offset=b.offset;s.size=b.size;index.emplace(b.face,s);}
    }
}
static bool decode(unsigned face,std::vector<std::uint8_t> &px) {
    const auto it=index.find(face);if(it==index.end())return false;
    std::vector<std::uint8_t> raw,g1t;const Spot &s=it->second;
    if(face>=ItemFace)return read(bank(s.bank,s.sub),s.offset,s.size,raw) && face_files::decompress_entry(raw.data(),raw.size(),g1t) && face_files::page_from_g1t(g1t.data(),g1t.size(),s.page,px);
    if(s.pack>=0)return read(pack(static_cast<unsigned>(s.pack)),s.offset,s.size,raw) && face_files::unpack_zp1(raw.data(),raw.size(),g1t) && face_files::head_from_g1t(g1t.data(),g1t.size(),0,px);
    return read(bank(s.bank,s.sub),s.offset,s.size,raw) && face_files::decompress_entry(raw.data(),raw.size(),g1t) && face_files::head_from_g1t(g1t.data(),g1t.size(),s.page,px);
}
static void serve() {
    for(;;) {
        unsigned face=0;
        AcquireSRWLockExclusive(&guard);const bool any=!wanted.empty();if(any) {face=wanted.back();wanted.pop_back();}ReleaseSRWLockExclusive(&guard);   // the last asked first: what is on the screen now
        if(!any)return;
        std::vector<std::uint8_t> px;if(!decode(face,px))px.clear();
        AcquireSRWLockExclusive(&guard);done.emplace_back(face,std::move(px));ReleaseSRWLockExclusive(&guard);
    }
}
static void index_now() {build_index();InterlockedExchange(&state,index.empty()?3:2);}
#ifndef SEDIT_HARNESS
static DWORD WINAPI worker(void *) {
    SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
    index_now();
    for(;;) {serve();WaitForSingleObject(wake,INFINITE);}
}
#endif
static void start() {
    if(InterlockedCompareExchange(&state,1,0)!=0)return;
#ifndef SEDIT_HARNESS
    folder=game_folder()+L"\\";
    wake=CreateEventW(nullptr,FALSE,FALSE,nullptr);HANDLE t=wake?CreateThread(nullptr,0,worker,nullptr,0,nullptr):nullptr;
    if(t)CloseHandle(t);else InterlockedExchange(&state,3);
#else
    if(folder.empty()) {wchar_t at[MAX_PATH]{};if(GetEnvironmentVariableW(L"SEDIT_FACES",at,MAX_PATH))folder=std::wstring(at)+L"\\";}   // the pictures of a check: the game folder, only read
    if(folder.empty()) {InterlockedExchange(&state,3);return;}
    index_now();
#endif
}
// ---- edit frame
struct Head {std::vector<std::uint8_t> px;unsigned used=0;bool asked=false,none=false;};
static std::unordered_map<unsigned,Head> heads;static unsigned serial,arrived;   // arrived: goes into the keys of what shows faces
static const std::uint8_t *get(unsigned face) {   // RGBA: 96 x 96, then 48 x 48; nullptr = not here (yet)
    start();
    if(!face || face==sedit::FaceNone)return nullptr;
    Head &h=heads[face];h.used=++serial;
    if(!h.asked) {h.asked=true;AcquireSRWLockExclusive(&guard);wanted.push_back(face);ReleaseSRWLockExclusive(&guard);
#ifndef SEDIT_HARNESS
        if(wake)SetEvent(wake);
#endif
    }
    return h.px.empty()?nullptr:h.px.data();
}
static void collect() {   // once a frame
#ifdef SEDIT_HARNESS
    if(InterlockedCompareExchange(&state,0,0)==2)serve();
#endif
    std::vector<std::pair<unsigned,std::vector<std::uint8_t>>> got;
    AcquireSRWLockExclusive(&guard);got.swap(done);ReleaseSRWLockExclusive(&guard);
    for(auto &g:got) {Head &h=heads[g.first];h.none=g.second.size()<face_files::kPixelBytes;if(!h.none)h.px=std::move(g.second);++arrived;}
    while(heads.size()>400) {   // about 18 MB
        auto old=heads.begin();for(auto it=heads.begin();it!=heads.end();++it)if(it->second.used<old->second.used)old=it;
        heads.erase(old);
    }
    static bool told;const LONG s=InterlockedCompareExchange(&state,0,0);
    if(!told && s>=2) {told=true;editor_log("scenario_editor_faces_index",static_cast<unsigned>(index.size()),static_cast<unsigned>(s));}
}
}
static unsigned face_of(uint8_t *p) {return sedit::field<uint16_t>(p,0xA6);}
// The officer's head in a square; the first letter of the name stands there until it is read (or when the files have none).
static void draw_picture(unsigned id,const std::wstring &word,double x,double y,double size,uint32_t edge) {
    using namespace gfx;
    fill(x,y,size,size,tone::Field);
    const std::uint8_t *px=faces_read::get(id);
    if(!px) {text(x,y,size,size,word.empty()?std::wstring():word.substr(0,1),size>=44?FHead:FSmall,tone::Muted,DT_CENTER);}
    else {
        const int n=X(size),x0=XP(x),y0=Y(y);int side=static_cast<int>(face_files::kLarge);
        if(n<=static_cast<int>(face_files::kSmall)) {px+=face_files::kLarge*face_files::kLarge*4;side=static_cast<int>(face_files::kSmall);}
        for(int j=0;j<n;++j)for(int i=0;i<n;++i) {
            const int tx=x0+i,ty=y0+j;if(tx<0 || ty<0 || tx>=width || ty>=height)continue;
            const int u0=i*side/n,v0=j*side/n,u1=std::min(side,std::max(u0+1,(i+1)*side/n)),v1=std::min(side,std::max(v0+1,(j+1)*side/n));
            unsigned r=0,g=0,b=0,a=0,k=0;
            for(int v=v0;v<v1;++v)for(int u=u0;u<u1;++u) {const std::uint8_t *c=px+(static_cast<size_t>(v)*static_cast<size_t>(side)+static_cast<size_t>(u))*4;r+=c[0];g+=c[1];b+=c[2];a+=c[3];++k;}
            if(!k)continue;
            uint32_t &to=bits[static_cast<size_t>(ty)*static_cast<size_t>(width)+static_cast<size_t>(tx)];
            to=mix(to&0xFFFFFFu,rgb24(static_cast<uint8_t>(r/k),static_cast<uint8_t>(g/k),static_cast<uint8_t>(b/k)),a/k);
        }
    }
    frame(x,y,size,size,edge,edge==tone::GoldDim?1:2);
}
static void draw_face(uint8_t *p,double x,double y,double size,uint32_t edge) {draw_picture(face_of(p),person_name_of(p),x,y,size,edge);}
// baseid-85 「명품은 이미지도 무장초상화처럼 띄워주고」: the picture number of a treasure (+0x51, the second half when +0x4F bit 4 is set; 201.. = the player's own).
static unsigned item_face(uint8_t *t) {return faces_read::ItemFace+sedit::field<uint8_t>(t,sedit::off::TreasurePicture)+((sedit::field<uint8_t>(t,0x4F)&0x10)?0xC9u:0u);}
static void draw_item(uint8_t *t,double x,double y,double size,uint32_t edge) {draw_picture(item_face(t),treasure_kind_name(sedit::treasure_kind(t)),x,y,size,edge);}
