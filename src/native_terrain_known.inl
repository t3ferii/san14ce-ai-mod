// The whole map's picture without working it out again (inside terrain_render, included by native_terrain_render.inl). 2026-12-23 map1223-50 /
// 53 / 56 (user 「원작 지도는 빠르게 로딩하는데 왜 수정한 우리 프리셋 지도는 느리게 읽지? … 캐시는 중복해서 쌓이면 안되고 시나리오 파일당 1개씩」).
// A drawn map is a pure function of the marks and the original assets, so the same marks give the same three arrays: ground pattern, heights,
// river depths. Three sources, asked only when a whole map is worked out:
// - no mark at all (a map that was left): the original assets themselves;
// - the scenario's quick map file, when the key of the marks and of the assets is the same as when it was made;
// - `memo`: the heights end_batch() worked out for the game, for the same marks' Present.
// A file is only believed after a sample of it was worked out and compared. The season's paint is no part of it: cells next to a
// season cell are always worked out. A file of another build is not read (the module's time stamp is in it).
static float carve_change(const WaterMask &m,unsigned x,unsigned z);
static bool flushed_locked();   // no stamped pixel waits for its upload
namespace quick_map {
struct Picture {uint64_t key=0,asset=0,mask_asset=0;bool depth_on=false;std::vector<unsigned> height,ctrl,depth;};   // floats as their bits
struct Sources {const float *height=nullptr;const unsigned *ctrl=nullptr;const float *depth=nullptr;bool sure=false;};   // sure = every pixel is there
constexpr unsigned kParts=16,kSampleHeights=2048,kSampleCells=48;
static uint64_t memo_key;static std::vector<float> memo;   // NaN = not worked out
static std::shared_ptr<Picture> held;static bool believed,depth_ready;   // depth_ready: the mask was there to compare its key (it is fitted at the first Present)
static std::wstring path;static unsigned make;   // make: 0 no, 1 when the map is drawn, 2 it is being drawn now
struct Job {std::wstring path;std::shared_ptr<Picture> out;HANDLE done=nullptr;~Job(){if(done)CloseHandle(done);}};
static std::shared_ptr<Job> job;
static unsigned used,depth_used;   // drawings from a file (the fixture reads it)
static SRWLOCK file_lock=SRWLOCK_INIT;

// The diagnostic build's line. what: 0 no file that can be read, 1 used, 2 / 3 / 7 its heights / cells / depths are wrong, 4 made for other marks, 5 / 6 made
// after the first drawing / at a save (a = 1 done).
static void tell(unsigned what,unsigned a=0,unsigned b=0) {
#ifndef NO_RUNTIME_LOG
    log_event("terrain_quick_map",what,a,b);
#else
    (void)what;(void)a;(void)b;
#endif
}
static uint64_t mix(uint64_t a,uint64_t v) {a=(a^v)*0x9E3779B97F4A7C15ull;return a^(a>>32);}
static uint64_t bits(float v) {uint32_t u;memcpy(&u,&v,4);return u;}
static uint64_t words_hash(const void *data,size_t words) {   // 32-bit words, in equal parts side by side
    const auto *p=static_cast<const uint32_t *>(data);uint64_t part[64];
    spread(64,[&](unsigned i) {
        uint64_t h=i;size_t at=words*i/64;const size_t end=words*(i+1)/64;
        for(;at+1<end;at+=2)h=mix(h,p[at]|(static_cast<uint64_t>(p[at+1])<<32));
        if(at<end)h=mix(h,p[at]);
        part[i]=h;
    });
    uint64_t h=words;for(uint64_t v:part)h=mix(h,v);return h;
}
// A cell as the original has it: marked or not makes no difference to the picture.
static bool plain(unsigned h) {
    return (!has_goal[h] || goals[h]==RestoreOriginal) && height_delta[h]==0.0f && carve_delta[h]==0.0f && !cliff[h] && ice_flag[h]==0.0f && !fill_on[h] &&
        !pad_on[h] && !reshape_on[h] && !copy_on[h] && !mark_flags[h] && !mark_offset[h] && !shape_word[h] && !cell_paint[h];
}
static bool clean_locked(unsigned *edited=nullptr) {
    unsigned n=0;for(unsigned h=0;h<HexCount;++h)if(!plain(h)) {++n;if(!edited)return false;}
    if(edited)*edited=n;
    return !n && !shapes_live && !hand_live;
}
static uint64_t state_key_locked() {   // everything height_at, write_cell (without the season) and carve_change read of the marks
    uint64_t k=natural_edges?2u:1u;   // not shapes_live / hand_live: they stay on after the last shape is taken back, and the picture is the same (map1223-58)
    for(unsigned h=0;h<HexCount;++h) {
        if(plain(h)) {k=mix(k,base_terrain[h]);continue;}
        const uint64_t flags=(has_goal[h]?1u:0u)|(cliff[h]?2u:0u)|(fill_on[h]?4u:0u)|(pad_on[h]?8u:0u)|(reshape_on[h]?16u:0u)|(copy_on[h]?32u:0u)|64u;
        k=mix(k,flags|(static_cast<uint64_t>(static_cast<uint8_t>(goals[h]))<<8)|(static_cast<uint64_t>(base_terrain[h])<<16)|(static_cast<uint64_t>(mark_terrain[h])<<24)|
            (static_cast<uint64_t>(mark_flags[h])<<32)|(static_cast<uint64_t>(shape_fine[h])<<40)|(static_cast<uint64_t>(static_cast<uint16_t>(mark_offset[h]))<<48));
        k=mix(k,bits(height_delta[h])|(bits(carve_delta[h])<<32));
        k=mix(k,shape_word[h]|(static_cast<uint64_t>(cell_paint[h])<<32));
        if(ice_flag[h]!=0.0f)k=mix(k,bits(ice_flag[h]));
        if(pad_on[h])k=mix(k,bits(pad_level[h]));
        if(copy_on[h])k=mix(k,bits(copy_level[h])|(static_cast<uint64_t>(copy_src[h])<<32));
    }
    if(shapes_live)for(size_t i=0;i<corner_set.size();++i)if(corner_set[i]>=0)k=mix(k,(static_cast<uint64_t>(i)<<16)|static_cast<uint16_t>(corner_set[i]));
    for(size_t i=0;i<dabs.size();++i)if(dabs[i])k=mix(k,(static_cast<uint64_t>(i)<<32)|dabs[i]);
    return k;
}
static uint64_t asset_key_locked() {return mix(words_hash(original_ctrl.data(),original_ctrl.size()),words_hash(original_height.data(),original_height.size()));}
static WaterMask *mask_locked() {
    if(!mask_ready || mask_selected<0)return nullptr;
    WaterMask &m=water_masks[mask_selected];return m.original.size()==static_cast<size_t>(MaskSize)*MaskSize && m.shadow.size()==m.original.size()?&m:nullptr;
}
static uint64_t mask_key_locked(const WaterMask &m) {
    return mix(mix(words_hash(m.original.data(),m.original.size()),bits(mask_scale)),(static_cast<uint64_t>(static_cast<uint32_t>(mask_offset_x))<<32)|static_cast<uint32_t>(mask_offset_z));
}
static bool near_season(unsigned hex) {
    const int row=static_cast<int>(hex/220),col=static_cast<int>(hex%220);
    for(int r=row-1;r<=row+1;++r)for(int k=col-1;k<=col+1;++k)if(r>=0 && r<220 && k>=0 && k<220 && season_has[r*220+k])return true;
    return false;
}
// ---- the file: header, sizes, then three arrays (each word XOR the original asset's) in parts, XPRESS + Huffman from the system's cabinet.dll
struct Header {char magic[8];uint32_t build,depth_on;uint64_t key,asset,mask_asset,check;uint32_t size[3*kParts];};
constexpr char kMagic[8]={'S','1','4','Q','M','A','P','1'};
static uint32_t build_stamp() {
    HMODULE self=nullptr;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<LPCWSTR>(&build_stamp),&self) || !self)return 0;
    const auto *base=reinterpret_cast<const unsigned char *>(self);
    return reinterpret_cast<const IMAGE_NT_HEADERS *>(base+reinterpret_cast<const IMAGE_DOS_HEADER *>(base)->e_lfanew)->FileHeader.TimeDateStamp;
}
struct Packer {
    using Open=BOOL(WINAPI *)(DWORD,void *,HANDLE *);using Run=BOOL(WINAPI *)(HANDLE,const void *,SIZE_T,void *,SIZE_T,SIZE_T *);using Close=BOOL(WINAPI *)(HANDLE);
    Open open=nullptr;Run run=nullptr;Close close=nullptr;
    explicit Packer(bool pack) {
        HMODULE lib=LoadLibraryExW(L"cabinet.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);if(!lib)return;
        open=reinterpret_cast<Open>(reinterpret_cast<void *>(GetProcAddress(lib,pack?"CreateCompressor":"CreateDecompressor")));
        run=reinterpret_cast<Run>(reinterpret_cast<void *>(GetProcAddress(lib,pack?"Compress":"Decompress")));
        close=reinterpret_cast<Close>(reinterpret_cast<void *>(GetProcAddress(lib,pack?"CloseCompressor":"CloseDecompressor")));
    }
    bool ready() const {return open && run && close;}
    bool part(const void *in,size_t size,void *out,size_t room,size_t &made) const {
        HANDLE h=nullptr;if(!open(4,nullptr,&h))return false;   // COMPRESS_ALGORITHM_XPRESS_HUFF
        SIZE_T n=0;const bool ok=run(h,in,size,out,room,&n)!=0;close(h);made=n;return ok;
    }
};
static std::vector<unsigned> &array_of(Picture &p,unsigned i) {return i==0?p.height:i==1?p.ctrl:p.depth;}
static size_t words_of(unsigned i) {return i==2?static_cast<size_t>(MaskSize)*MaskSize:static_cast<size_t>(CtrlSize)*CtrlSize;}
static uint64_t check_of(Picture &p) {uint64_t h=1;for(unsigned i=0;i<3;++i)h=mix(h,words_hash(array_of(p,i).data(),array_of(p,i).size()));return h;}
static bool write_all(HANDLE f,const void *data,size_t size) {DWORD n=0;return WriteFile(f,data,static_cast<DWORD>(size),&n,nullptr) && n==size;}
static bool store(Picture &p,const std::wstring &to) {   // any thread, no game lock; the old file stays until the new one is whole
    const Packer pack(true);if(!pack.ready() || to.empty())return false;
    Header head={};memcpy(head.magic,kMagic,8);head.build=build_stamp();head.depth_on=p.depth_on?1u:0u;head.key=p.key;head.asset=p.asset;head.mask_asset=p.mask_asset;head.check=check_of(p);
    std::vector<std::vector<unsigned char>> parts(3*kParts);std::atomic<bool> ok{true};
    spread(3*kParts,[&](unsigned i) {
        const auto &a=array_of(p,i/kParts);const size_t from=a.size()*(i%kParts)/kParts,to_=a.size()*(i%kParts+1)/kParts,size=(to_-from)*4;if(!size)return;
        size_t made=0;try {parts[i].resize(size+size/8+4096);} catch(...) {ok=false;return;}
        if(!pack.part(a.data()+from,size,parts[i].data(),parts[i].size(),made)) {ok=false;return;}
        parts[i].resize(made);head.size[i]=static_cast<uint32_t>(made);
    });
    if(!ok)return false;
    AcquireSRWLockExclusive(&file_lock);
    const std::wstring temp=to+L".tmp";
    HANDLE f=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);bool done=f!=INVALID_HANDLE_VALUE;
    if(done) {
        done=write_all(f,&head,sizeof(head));for(const auto &part:parts)if(done && !part.empty())done=write_all(f,part.data(),part.size());
        CloseHandle(f);
        if(done)done=MoveFileExW(temp.c_str(),to.c_str(),MOVEFILE_REPLACE_EXISTING)!=0;
        if(!done)DeleteFileW(temp.c_str());
    }
    ReleaseSRWLockExclusive(&file_lock);
    return done;
}
static std::shared_ptr<Picture> fetch(const std::wstring &from) {   // any thread, no game lock; nullptr = none, broken, or another build's
    std::vector<unsigned char> raw;Header head={};
    AcquireSRWLockShared(&file_lock);
    HANDLE f=CreateFileW(from.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_FLAG_SEQUENTIAL_SCAN,nullptr);bool ok=f!=INVALID_HANDLE_VALUE;
    if(ok) {
        LARGE_INTEGER size={};DWORD n=0;ok=GetFileSizeEx(f,&size) && size.QuadPart>static_cast<long long>(sizeof(head)) && size.QuadPart<100000000;
        if(ok)ok=ReadFile(f,&head,sizeof(head),&n,nullptr) && n==sizeof(head) && !memcmp(head.magic,kMagic,8) && head.build==build_stamp();
        if(ok) {
            try {raw.resize(static_cast<size_t>(size.QuadPart)-sizeof(head));} catch(...) {ok=false;}
            if(ok)ok=ReadFile(f,raw.data(),static_cast<DWORD>(raw.size()),&n,nullptr) && n==raw.size();
        }
        CloseHandle(f);
    }
    ReleaseSRWLockShared(&file_lock);
    if(!ok)return nullptr;
    const Packer unpack(false);if(!unpack.ready())return nullptr;
    std::shared_ptr<Picture> p;size_t at[3*kParts+1]={};
    for(unsigned i=0;i<3*kParts;++i)at[i+1]=at[i]+head.size[i];
    if(at[3*kParts]!=raw.size())return nullptr;
    try {p=std::make_shared<Picture>();for(unsigned i=0;i<3;++i)if(i<2 || head.depth_on)array_of(*p,i).resize(words_of(i));} catch(...) {return nullptr;}
    p->key=head.key;p->asset=head.asset;p->mask_asset=head.mask_asset;p->depth_on=head.depth_on!=0;std::atomic<bool> good{true};
    spread(3*kParts,[&](unsigned i) {
        auto &a=array_of(*p,i/kParts);const size_t from_=a.size()*(i%kParts)/kParts,to=a.size()*(i%kParts+1)/kParts,size=(to-from_)*4;if(!size)return;
        size_t made=0;if(!unpack.part(raw.data()+at[i],head.size[i],a.data()+from_,size,made) || made!=size)good=false;
    });
    return good && check_of(*p)==head.check?p:nullptr;
}
static void with_original(std::vector<unsigned> &a,const void *original) {   // XOR: both ways
    const auto *o=static_cast<const unsigned *>(original);
    spread(kParts,[&](unsigned i) {for(size_t k=a.size()*i/kParts,end=a.size()*(i+1)/kParts;k<end;++k)a[k]^=o[k];});
}
static void let_go() {held.reset();believed=depth_ready=false;}
static void drop() {let_go();job.reset();}
static void read_file() {   // on the thread pool: the marks are taken over meanwhile
    drop();if(path.empty())return;
    std::shared_ptr<Job> j;try {j=std::make_shared<Job>();j->path=path;} catch(...) {return;}
    j->done=CreateEventW(nullptr,TRUE,FALSE,nullptr);if(!j->done)return;
    auto *arg=new(std::nothrow) std::shared_ptr<Job>(j);if(!arg)return;
    if(!TrySubmitThreadpoolCallback([](PTP_CALLBACK_INSTANCE,void *p) {
        auto *own=static_cast<std::shared_ptr<Job> *>(p);try {(*own)->out=fetch((*own)->path);} catch(...) {}
        SetEvent((*own)->done);delete own;
    },arg,nullptr)) {delete arg;return;}
    job=j;
}
static bool sample_heights_locked(const float *height) {
    unsigned r=1;for(unsigned i=0;i<kSampleHeights;++i) {
        r=r*1664525u+1013904223u;const unsigned x=(r>>8)%CtrlSize;r=r*1664525u+1013904223u;const unsigned z=(r>>8)%CtrlSize;
        const float v=height_at(x,z);if(memcmp(&v,height+static_cast<size_t>(z)*CtrlSize+x,4))return false;
    }
    return true;
}
static bool sample_cells_locked(const unsigned *known) {   // the cells are written again if one differs
    unsigned r=7;for(unsigned i=0;i<kSampleCells;++i) {
        r=r*1664525u+1013904223u;const unsigned hex=(r>>8)%HexCount;if(outer_cell(hex) || near_season(hex))continue;
        write_cell(shadow_ctrl,original_ctrl,hex,cell_goal(hex));const D3D11_BOX b=ctrl_box(hex);
        for(unsigned z=b.top;z<b.bottom;++z)for(unsigned x=b.left;x<b.right;++x)if(ctrl_owns(hex,static_cast<int>(x),static_cast<int>(z))) {
            const size_t at=static_cast<size_t>(z)*CtrlSize+x;if(shadow_ctrl[at]!=known[at])return false;
        }
    }
    return true;
}
static bool sample_depths_locked(const WaterMask &m,const float *height,const float *depth) {
    unsigned r=3;for(unsigned i=0;i<kSampleHeights;++i) {
        r=r*1664525u+1013904223u;const unsigned x=(r>>8)%MaskSize;r=r*1664525u+1013904223u;const unsigned z=(r>>8)%MaskSize;
        const int gx=static_cast<int>(x)+mask_offset_x,gz=static_cast<int>(z)+mask_offset_z;if(gx<0 || gz<0 || gx>=static_cast<int>(CtrlSize) || gz>=static_cast<int>(CtrlSize))continue;
        const size_t at=static_cast<size_t>(z)*MaskSize+x,g=static_cast<size_t>(gz)*CtrlSize+gx;
        const float offset=height[g]-original_height[g]+carve_change(m,static_cast<unsigned>(gx),static_cast<unsigned>(gz)),v=offset!=0.0f?m.original[at]+offset*mask_scale:m.original[at];
        if(memcmp(&v,depth+at,4))return false;
    }
    return true;
}
static uint64_t looked_key;   // of the last sources_locked that was not the original map
static Sources sources_locked(bool pattern) {   // pattern: the ground pattern may be asked too (both assets are there)
    Sources s;looked_key=0;if(original_height.empty())return s;
    WaterMask *const m=mask_locked();
    if(clean_locked()) {s.height=original_height.data();if(!original_ctrl.empty())s.ctrl=original_ctrl.data();if(m)s.depth=m->original.data();s.sure=true;return s;}
    const uint64_t key=looked_key=state_key_locked();
    if(job) {   // the file's thread is nearly always done by now
#ifndef NO_RUNTIME_LOG
        LARGE_INTEGER from,now,hz;QueryPerformanceCounter(&from);
#endif
        WaitForSingleObject(job->done,INFINITE);let_go();held=job->out;job.reset();
#ifndef NO_RUNTIME_LOG
        QueryPerformanceCounter(&now);QueryPerformanceFrequency(&hz);log_event("terrain_quick_wait",0,static_cast<unsigned>((now.QuadPart-from.QuadPart)*1000000/hz.QuadPart),0);   // map1223-80
#endif
        if(!held)tell(0);
    }
    if(held && !believed && held->key==key && !original_ctrl.empty()) {   // the marks may still be coming: another key keeps the file for the next ask
        if(held->asset!=asset_key_locked())let_go();
        else {
            with_original(held->height,original_height.data());with_original(held->ctrl,original_ctrl.data());believed=sample_heights_locked(reinterpret_cast<const float *>(held->height.data()));
            tell(believed?1:2,held->depth_on?1:0);
            if(!believed)let_go();
        }
    }
    if(held && held->key==key && believed) {
        s.height=reinterpret_cast<const float *>(held->height.data());s.sure=true;
        if(pattern)s.ctrl=held->ctrl.data();
        if(held->depth_on && m && !depth_ready) {
            if(held->mask_asset==mask_key_locked(*m)) {with_original(held->depth,m->original.data());depth_ready=true;}
            else {held->depth_on=false;std::vector<unsigned>().swap(held->depth);}
        }
        if(depth_ready && m)s.depth=reinterpret_cast<const float *>(held->depth.data());
        return s;
    }
    if(memo_key==key && !memo.empty())s.height=memo.data();
    return s;
}
static float *memo_begin_locked() {   // the heights worked out now, kept for the Present of the same marks
    if(!looked_key)return nullptr;
    try {memo.assign(static_cast<size_t>(CtrlSize)*CtrlSize,std::numeric_limits<float>::quiet_NaN());} catch(...) {memo.clear();return nullptr;}
    memo_key=looked_key;return memo.data();
}
static float height_of(const Sources &s,unsigned x,unsigned z) {
    if(s.height) {const float v=s.height[static_cast<size_t>(z)*CtrlSize+x];if(v==v)return v;}
    return height_at(x,z);
}
static bool worth_locked() {unsigned edited=0;clean_locked(&edited);return edited>=kBulkCells;}
// The picture as it stands; nullptr = not whole yet.
static std::shared_ptr<Picture> take_locked() {
    if(!ctrl_texture || !height_texture || render_failed || world_transition || resync_needed || dirty_count || !flushed_locked() || !natural_edges || original_height.empty() || original_ctrl.empty() ||
       shadow_ctrl.size()!=original_ctrl.size() || shadow_height.size()!=original_height.size())return nullptr;
    std::shared_ptr<Picture> p;
    try {
        p=std::make_shared<Picture>();p->height.resize(shadow_height.size());memcpy(p->height.data(),shadow_height.data(),shadow_height.size()*4);p->ctrl=shadow_ctrl;
        WaterMask *const m=mask_locked();
        if(m) {p->depth.resize(m->shadow.size());memcpy(p->depth.data(),m->shadow.data(),m->shadow.size()*4);p->depth_on=true;p->mask_asset=mask_key_locked(*m);}
        std::vector<unsigned> cells;for(unsigned h=0;h<HexCount;++h)if(near_season(h))cells.push_back(h);
        if(!cells.empty()) {   // without the season's paint
            static bool kept[HexCount];memcpy(kept,season_has,sizeof(kept));memset(season_has,0,sizeof(season_has));
            for(unsigned h:cells)write_cell(p->ctrl,original_ctrl,h,cell_goal(h));
            memcpy(season_has,kept,sizeof(kept));
        }
    } catch(...) {return nullptr;}
    p->key=state_key_locked();p->asset=asset_key_locked();with_original(p->height,original_height.data());with_original(p->ctrl,original_ctrl.data());
    if(p->depth_on)with_original(p->depth,mask_locked()->original.data());
    return p;
}
static void after_draw_locked() {   // the first drawing of a scenario whose file was not there or not right
    if(held && !believed)tell(4,static_cast<unsigned>(held->key),static_cast<unsigned>(looked_key));
    if(make!=2 || dirty_count)return;
    make=0;if(!worth_locked())return;
    auto p=take_locked();if(!p)return;
    struct Write {std::shared_ptr<Picture> p;std::wstring to;};
    auto *w=new(std::nothrow) Write{p,path};if(!w)return;
    if(!TrySubmitThreadpoolCallback([](PTP_CALLBACK_INSTANCE,void *a) {
        auto *own=static_cast<Write *>(a);bool ok=false;try {ok=store(*own->p,own->to);} catch(...) {}
        tell(5,ok?1:0);delete own;
    },w,nullptr))delete w;
}
static void drawn_locked() {std::vector<float>().swap(memo);memo_key=0;if(!dirty_count)let_go();}   // 48 MB no longer needed
static void check_depths_locked(Sources &s) {   // the heights of the frame are done, the depths not yet
    if(!s.depth || !held || s.depth!=reinterpret_cast<const float *>(held->depth.data()))return;
    if(sample_depths_locked(*mask_locked(),shadow_height.data(),s.depth)) {++depth_used;return;}
    tell(7);s.depth=nullptr;depth_ready=false;held->depth_on=false;
}
// The editor's calls (game UI thread). file = the scenario's quick map. how: 0 = another world without one, 1 = use it (a save), 2 = use it, and
// make it when it was not right (a new game), 3 = make it now (the scenario was saved). Returns for 3: 2 = made, 1 = after the next drawing, 0 = not.
static unsigned call(const wchar_t *file,unsigned how) {
    std::shared_ptr<Picture> p;std::wstring to;
    AcquireSRWLockExclusive(&ctrl_lock);
    path=file && how?file:L"";make=0;
    if(!active() || path.empty() || how<3) {if(path.empty() || !active())drop();else {read_file();make=how==2?1u:0u;}ReleaseSRWLockExclusive(&ctrl_lock);return 0;}
    drop();if(!worth_locked()) {ReleaseSRWLockExclusive(&ctrl_lock);DeleteFileW(file);return 0;}
    p=take_locked();to=path;if(!p)make=2;
    ReleaseSRWLockExclusive(&ctrl_lock);
    if(!p)return 1;
    bool ok=false;try {ok=store(*p,to);} catch(...) {}
    tell(6,ok?1:0);
    return ok?2:0;
}
}
