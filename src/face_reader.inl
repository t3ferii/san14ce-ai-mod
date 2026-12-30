#pragma once
// Reads portraits of the game files on its own worker thread (moved out of scenario_editor_faces.inl, groupmove1224, so SAN14F_info.dll can use the same reader; each DLL compiles its own copy).
// 0002\ScreenLayout.rdb and 0005\*.bin through the pure functions of advisor_face_files.h. No game memory, no game function.
#include <map>
#include "own_face.inl"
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
static void (*extra)(const std::vector<std::uint8_t> &g1t,unsigned page,std::vector<std::uint8_t> &px);   // set before start(): adds more pixels behind the two heads (group_board: the wide strip); per-dll: the group board alone adds pixels
static constexpr int OwnPack=-2;   // in the index: a file of the player's own that was there at the start (own_face.inl reads it)
static unsigned stand_in;          // set before start(): the face shown for an own number without a file, as the game does (OwnMissing); 0 = nothing
static bool (*shared_bytes)(unsigned picture,std::vector<std::uint8_t> &z);   // set before start(): numbers from ItemFace on that the index does not have (artmix1226: pictures inside an .s14art), a zp1; asked by the worker; per-dll: pictures of the editor; the group board asks for heads only
static bool (*other_page)(const std::uint8_t *g1t,size_t n,unsigned page,std::vector<std::uint8_t> &px);   // set before start(): pages that are not 512 x 512 (map1224-62: tactics); per-dll: pages of the editor; heads are always 512 x 512
static void (*more_index)(const std::map<std::uint32_t,const face_files::Entry *> &textures);            // set before start(): more pictures of ScreenLayout, under numbers from ItemFace*2; per-dll: pictures of the editor; the group board asks for heads only
static void (*more_tables)(const std::vector<face_files::Entry> &entries);   // set before start(): other pictures of the same archive, read once by the worker; per-dll: the formation pictures of the editor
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
static void index_own() {
    if(!own_folder.empty())for(unsigned n=0;n<OwnFaces;++n) {
        WIN32_FILE_ATTRIBUTE_DATA a{};if(!GetFileAttributesExW(own_path(n).c_str(),GetFileExInfoStandard,&a) || (a.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) || a.nFileSizeHigh)continue;
        Spot s;s.pack=OwnPack;s.size=a.nFileSizeLow;s.page=n;index[OwnFace+n]=s;
    }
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
    if(more_index)more_index(textures);
    if(more_tables)more_tables(entries);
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
    index_own();
}
static bool decode_raw(unsigned face,std::vector<std::uint8_t> &px,std::vector<std::uint8_t> &g1t,unsigned &page) {
    if(own_face(face)) {
        page=0;if(read_own(face,g1t) && (face_files::head_from_g1t(g1t.data(),g1t.size(),0,px) || (other_page && other_page(g1t.data(),g1t.size(),0,px))))return true;
        return stand_in && !own_face(stand_in) && decode_raw(stand_in,px,g1t,page);
    }
    const auto it=index.find(face);
    if(it==index.end()) {
        std::vector<std::uint8_t> z;page=0;
        return face>=ItemFace && shared_bytes && shared_bytes(face,z) && face_files::unpack_zp1(z.data(),z.size(),g1t) && (face_files::head_from_g1t(g1t.data(),g1t.size(),0,px) || (other_page && other_page(g1t.data(),g1t.size(),0,px)));
    }
    std::vector<std::uint8_t> raw;const Spot &s=it->second;page=s.pack>=0?0:s.page;
    if(face>=ItemFace)return read(bank(s.bank,s.sub),s.offset,s.size,raw) && face_files::decompress_entry(raw.data(),raw.size(),g1t) && (face_files::page_from_g1t(g1t.data(),g1t.size(),s.page,px) || (other_page && other_page(g1t.data(),g1t.size(),s.page,px)));
    if(s.pack>=0)return read(pack(static_cast<unsigned>(s.pack)),s.offset,s.size,raw) && face_files::unpack_zp1(raw.data(),raw.size(),g1t) && face_files::head_from_g1t(g1t.data(),g1t.size(),0,px);
    return read(bank(s.bank,s.sub),s.offset,s.size,raw) && face_files::decompress_entry(raw.data(),raw.size(),g1t) && face_files::head_from_g1t(g1t.data(),g1t.size(),s.page,px);
}
static bool decode(unsigned face,std::vector<std::uint8_t> &px) {
    std::vector<std::uint8_t> g1t;unsigned page=0;if(!decode_raw(face,px,g1t,page))return false;
    if(extra && face<ItemFace)extra(g1t,page,px);
    return true;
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
    folder=game_folder()+L"\\";own_folder=find_own_folder();
    wake=CreateEventW(nullptr,FALSE,FALSE,nullptr);HANDLE t=wake?CreateThread(nullptr,0,worker,nullptr,0,nullptr):nullptr;
    if(t)CloseHandle(t);else InterlockedExchange(&state,3);
#else
    if(folder.empty()) {wchar_t at[MAX_PATH]{};if(GetEnvironmentVariableW(L"SEDIT_FACES",at,MAX_PATH))folder=std::wstring(at)+L"\\";}   // the pictures of a check: the game folder, only read
    if(folder.empty()) {InterlockedExchange(&state,3);return;}
    index_now();
#endif
}
}
