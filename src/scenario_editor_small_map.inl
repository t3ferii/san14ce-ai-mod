// map1223-62 (user 2026-12-23 「시나리오 시작할때 그 군주고르는 화면이나 작은 중국지도? 그것도 프리셋 지도에 맞게 수정되어야해」): the small map
// (CCmnMapS 146EA40) of the force, corps, city, gate, unit, officer and save windows. The original places 46 city and 10 gate marks from a table in the
// EXE and paints a finished picture under them. Here: every mark goes where its base stands now (85C4F0, the original's own way to place a mark
// again), a city or gate numbered 62.. gets a mark of its own (84F900, made and removed with the map like the original's), and the renderer redraws the
// picture (terrain.marks small_map). The save window shows other games than the running one: a save made in an edited game keeps its picture and its
// bases next to its marker (.map), found by the save's own time in its head, so every save shows its own map. A save without that
// file shows the shipped map. Without edits nothing differs from the original. Game UI thread only.
namespace small_map {
using Obj=uint8_t *;
static constexpr unsigned PictureBytes=58368,Marks=61;
static constexpr unsigned TribeFirst=47,TribeLast=51;   // no mark in the original
struct Placed {uint16_t cell;uint8_t gate,colour;};     // cell 0xFFFF = none
struct Head {uint32_t magic,version;long long from,to;uint8_t owners[52];uint8_t spare[4];Placed bases[sedit::LastCity+1];};
static_assert(sizeof(Head)==24+56+512,"small map file head");
static constexpr uint32_t Magic=0x504D4D53u;   // SMMP
static constexpr uint8_t NoOwner=60;
static std::unordered_map<Obj,std::vector<std::pair<unsigned,Obj>>> extras;   // map -> the marks added to it, by base number
static std::unordered_map<Obj,bool> save_maps;                              // the maps of save windows
static Obj mark_of(Obj map,unsigned n) {return *reinterpret_cast<Obj *>(map+0x178+8ull*n);}
static uint32_t table_cell(unsigned n) {return fn<const uint32_t *>(GA_1469DD4)[n-1];}
template<class F> static F slot(Obj o,unsigned at) {return *reinterpret_cast<F *>(*reinterpret_cast<Obj *>(o)+at);}
static void show(Obj mark,int on) {slot<void(__fastcall *)(Obj,int)>(mark,200)(mark,on);}
static void place(Obj map,Obj mark,const Placed &p) {
    fn<void(__fastcall *)(Obj,Obj,unsigned,int,unsigned)>(GA_85C4F0)(map,mark,p.cell,p.gate?6:5,p.colour);
}
static Obj add(Obj map,const Placed &p) {
    Obj mark=fn<Obj(__fastcall *)(Obj,unsigned,int)>(GA_84F900)(map,p.cell,p.gate?6:5);
    if(mark) {show(mark,1);place(map,mark,p);}
    return mark;
}
// The running world: where its bases stand, and the colour number of each owner (85BA70: 60 = nobody's).
static void read_world(Placed (&out)[sedit::LastCity+1]) {
    for(Placed &p:out)p={0xFFFF,0,NoOwner};
    const sedit::World w=game_world();if(!w.root)return;
    for(unsigned b=1;b<=sedit::LastCity;++b) {
        uint8_t *o=sedit::base_at(w,b);if(!o)continue;
        const unsigned cell=sedit::base_cell(w,b);if(cell>=sedit::HexCount)continue;
        const unsigned force=sedit::base_force(w,b);uint8_t *f=force?sedit::entry(w,sedit::off::ForceTable,force):nullptr;
        out[b]={static_cast<uint16_t>(cell),static_cast<uint8_t>(sedit::city_number(b)?0:1),f?f[0x49]:NoOwner};
    }
}
static bool ready;   // the hooks stand
static bool table_ok() {return ready;}
// ---- the picture (Convenience's renderer; without it the shipped picture stays)
static unsigned picture(void *bytes,unsigned how) {
    const San14TerrainMarksV2Small *t=san14_terrain_marks_small(marks::terrain_table());
    return t && t->small_map?t->small_map(bytes,bytes?PictureBytes:0u,how):0u;
}
// ---- a save's own map
static long long now_seconds() {   // local time, as the save's head has it (31CFE0)
    SYSTEMTIME s;GetLocalTime(&s);FILETIME f;return SystemTimeToFileTime(&s,&f)?static_cast<long long>((static_cast<unsigned long long>(f.dwHighDateTime)<<32|f.dwLowDateTime)/10000000ull):0;
}
static long long head_seconds(const uint8_t *h) {
    auto v=[&](unsigned at) {return *reinterpret_cast<const uint16_t *>(h+at);};
    SYSTEMTIME s{};s.wYear=v(0xAA);s.wMonth=v(0xAC);s.wDay=v(0xB0);s.wHour=v(0xB2);s.wMinute=v(0xB4);s.wSecond=v(0xB6);
    FILETIME f;return SystemTimeToFileTime(&s,&f)?static_cast<long long>((static_cast<unsigned long long>(f.dwHighDateTime)<<32|f.dwLowDateTime)/10000000ull):0;
}
static const wchar_t *const Extension=L".map";
static bool differs(const Placed (&now)[sedit::LastCity+1]) {
    for(unsigned b=1;b<=sedit::LastCity;++b) {
        if(b>Marks) {if(now[b].cell!=0xFFFF)return true;}
        else if((b<TribeFirst || b>TribeLast) && now[b].cell!=0xFFFF && now[b].cell!=table_cell(b))return true;
    }
    return false;
}
// after a save: from = the time before the game wrote it
static void keep(const std::wstring &marker,long long from) {
    const std::wstring file=marker+Extension;std::string out(sizeof(Head)+PictureBytes,'\0');Head &h=*reinterpret_cast<Head *>(&out[0]);
    if(table_ok())read_world(h.bases);
    const bool drawn=table_ok() && picture(&out[sizeof(Head)],0);
    if(!table_ok() || (!drawn && !differs(h.bases))) {DeleteFileW(file.c_str());return;}
    h.magic=Magic;h.version=1;h.from=from;h.to=now_seconds();
    for(unsigned b=1;b<=sedit::MaxForce;++b)h.owners[b]=h.bases[b].cell==0xFFFF?NoOwner:h.bases[b].colour;
    h.spare[0]=drawn?1:0;   // 0: only bases moved, the picture is the shipped one
    write_file(file,out);
}
static std::vector<std::pair<std::wstring,Head>> kept;   // the heads, read when a save window opens
static void read_kept() {
    kept.clear();const std::wstring dir=data_folder(L"saves");WIN32_FIND_DATAW fd{};HANDLE f=FindFirstFileW((dir+L"\\*"+Extension).c_str(),&fd);
    if(f==INVALID_HANDLE_VALUE)return;
    do {
        const std::wstring path=dir+L"\\"+fd.cFileName;HANDLE q=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
        if(q==INVALID_HANDLE_VALUE)continue;
        Head h;DWORD got=0;if(ReadFile(q,&h,sizeof(h),&got,nullptr) && got==sizeof(h) && h.magic==Magic && h.version==1)kept.push_back({path,h});
        CloseHandle(q);
    } while(FindNextFileW(f,&fd));
    FindClose(f);
}
static const std::pair<std::wstring,Head> *find(const uint8_t *head) {
    const long long at=head_seconds(head);if(!at)return nullptr;
    for(const auto &k:kept)if(at>=k.second.from-1 && at<=k.second.to+1)return &k;
    return nullptr;
}
static void remove(Obj map,void *arg) {   // like 860250: the mark's closing (+0x28), then its destructor with 1
    auto i=extras.find(map);if(i==extras.end())return;
    for(auto &e:i->second) {slot<void(__fastcall *)(Obj,void *)>(e.second,0x28)(e.second,arg);slot<void(__fastcall *)(Obj,int)>(e.second,0)(e.second,1);}
    extras.erase(i);
}
// ---- hooks
using CreateFn=uint64_t(__fastcall *)(Obj,void *,void *,Obj,int);using CloseFn=void(__fastcall *)(Obj,void *);using ShowFn=void(__fastcall *)(Obj);
using OwnersFn=void(__fastcall *)(Obj,const uint8_t *);
static CreateFn next_create;static CloseFn next_close;static ShowFn next_show,next_hide;static OwnersFn next_owners;
static bool foreign;   // the picture on the screen is a save's
static uint64_t __fastcall hook_create(Obj map,void *x,void *y,Obj parent,int world) {
    const uint64_t r=next_create(map,x,y,parent,world);
    extras.erase(map);save_maps.erase(map);
    if(!table_ok())return r;
    EditGuard guard;
    if(!world) {save_maps[map]=true;read_kept();foreign=picture(nullptr,2)!=0;return r;}   // the save window (owners come later) and the title's 명승 감상: the shipped map
    Placed now[sedit::LastCity+1];read_world(now);unsigned moved=0;
    for(unsigned b=1;b<=Marks;++b)if(Obj mark=mark_of(map,b))if(now[b].cell!=0xFFFF && now[b].cell!=table_cell(b)) {place(map,mark,now[b]);++moved;}
    auto &own=extras[map];
    for(unsigned b=Marks+1;b<=sedit::LastCity;++b)if(now[b].cell!=0xFFFF)if(Obj mark=add(map,now[b]))own.push_back({b,mark});
    if(moved || !own.empty())editor_log("scenario_editor_small_map",moved,static_cast<unsigned>(own.size()));
    if(own.empty())extras.erase(map);
    return r;
}
static void __fastcall hook_owners(Obj map,const uint8_t *owners) {   // 557C59: the picked save; owners = its head + 0xD8
    next_owners(map,owners);
    if(!table_ok() || !save_maps.count(map))return;
    EditGuard guard;
    const auto *k=find(owners-0xD8);unsigned moved=0;
    std::string data;const bool whole=k && k->second.spare[0] && read_file(k->first,data) && data.size()==sizeof(Head)+PictureBytes;
    foreign=picture(whole?&data[sizeof(Head)]:nullptr,whole?1u:2u)!=0 || foreign;
    for(unsigned b=1;b<sedit::FirstGate;++b)if(Obj mark=mark_of(map,b)) {   // 85BB60 shows cities only
        Placed p={static_cast<uint16_t>(table_cell(b)),0,owners[b]};
        if(k) {if(k->second.bases[b].cell==0xFFFF) {show(mark,0);continue;} p.cell=k->second.bases[b].cell;}
        place(map,mark,p);moved+=p.cell!=table_cell(b);
    }
    auto &own=extras[map];for(auto &e:own)show(e.second,0);
    if(k)for(unsigned b=Marks+1;b<=sedit::LastCity;++b) {
        const Placed &p=k->second.bases[b];if(p.cell==0xFFFF || p.gate)continue;
        auto e=std::find_if(own.begin(),own.end(),[&](const auto &v) {return v.first==b;});
        if(e!=own.end()) {show(e->second,1);place(map,e->second,p);} else if(Obj mark=add(map,p))own.push_back({b,mark});
    }
    editor_log("scenario_editor_small_map_save",(k?1u:0u)|(whole?2u:0u),moved|(static_cast<unsigned>(own.size())<<16));
}
static void __fastcall hook_close(Obj map,void *arg) {
    next_close(map,arg);remove(map,arg);
    if(save_maps.erase(map) && save_maps.empty() && foreign) {foreign=false;picture(nullptr,3);}   // the running world's picture again
}
static void __fastcall hook_show(Obj map) {next_show(map);auto i=extras.find(map);if(i!=extras.end())for(auto &e:i->second)slot<ShowFn>(e.second,0x38)(e.second);}
static void __fastcall hook_hide(Obj map) {next_hide(map);auto i=extras.find(map);if(i!=extras.end())for(auto &e:i->second)slot<ShowFn>(e.second,0x40)(e.second);}
// map1225-10 (user 2026-12-25 「이거 11/12? 리스트 목록이 밀린다. 안밀리게」): the page number under the list of scenarios (「%d/%d」, 4E4190) stands in a box 60 wide,
// made for 「1/9」. With ten pages (scenarios of the player's own, map packs) 「11/11」 went on in a second line. The box grows to 90 about the same
// middle (the two arrows leave that room), and the number is written again, for 932940 on a text node drops what was written in the same frame.
namespace pages {
using ListFn=void(__fastcall *)(Obj,Obj,unsigned,unsigned,Obj,int);
static ListFn next_list;static constexpr const char *Owner="scenario_editor_page_number";static constexpr int Narrow=60,Wide=90;
static int count(Obj list) {const long long n=(*reinterpret_cast<long long *>(list+8)-*reinterpret_cast<long long *>(list))>>3;return n>0?static_cast<int>((n-1)/9)+1:0;}
static Obj child(Obj box,int id) {return box?fn<Obj(__fastcall *)(Obj,int)>(GA_92F390)(box+0x130,id):nullptr;}
static void widen(Obj screen,Obj list) {
    const int all=list?count(list):0,page=*reinterpret_cast<int *>(screen+0x188)+1;if(all<10 || page<1 || page>all)return;   // one figure each: as the original has it
    Obj foot=child(child(screen,3),0x1E);if(!foot)return;
    Obj box=foot+0x130,nodes=*reinterpret_cast<Obj *>(box+8);if(!nodes || *reinterpret_cast<int *>(box+0x10)<=2)return;
    Obj node=reinterpret_cast<Obj *>(nodes)[2];if(!node || node[0x112]!=2 || *reinterpret_cast<short *>(node+0xF0)!=Narrow)return;
    const Obj at=*reinterpret_cast<Obj *>(node+0xE8);if(!at)return;
    const int high=*reinterpret_cast<short *>(node+0xF2);const float px=*reinterpret_cast<float *>(node+0xF4),py=*reinterpret_cast<float *>(node+0xF8);
    const float x=*reinterpret_cast<float *>(at+0x30)-static_cast<float>((node[0x10C]>>4)*Narrow)*px*.5f,y=-*reinterpret_cast<float *>(at+0x34)-static_cast<float>((node[0x10C]&15)*high)*py*.5f;   // its top left corner, as 932590 takes it
    fn<void(__fastcall *)(Obj,int,int)>(GA_932940)(node,Wide,high);
    fn<void(__fastcall *)(Obj,int,int)>(GA_932590)(node,static_cast<int>(std::lround(x-static_cast<float>(Wide-Narrow)*px*.5f)),static_cast<int>(std::lround(y)));
    wchar_t text[24];swprintf_s(text,L"%d/%d",page,all);
    fn<void(__fastcall *)(Obj,int,const wchar_t *)>(GA_9332B0)(box,2,text);
    editor_log("scenario_editor_page_number",static_cast<unsigned>(page),static_cast<unsigned>(all));
}
static void __fastcall hook_list(Obj screen,Obj a,unsigned b,unsigned c,Obj list,int d) {next_list(screen,a,b,c,list,d);EditGuard guard;widen(screen,list);}
static void install() {
    for(unsigned id:{GA_506CBE,GA_4E4190,GA_92F390,GA_932940,GA_932590,GA_9332B0})if(!GA(id)) {editor_log("scenario_editor_page_number_unresolved",id,0);return;}
    next_list=fn<ListFn>(GA_4E4190);
    const int ok=layout->hook_call(Owner,GA(GA_506CBE),GA(GA_4E4190),reinterpret_cast<void *>(&hook_list),reinterpret_cast<void **>(&next_list),LAYOUT_CHAIN_OK|LAYOUT_ALL_OR_NONE);
    editor_log("scenario_editor_page_number_init",ok>0?1u:0u,0);
}
}
// Own owner: another mod on the small map must not take the editor down with it.
static const char *const MapOwner="scenario_editor_small_map";
static void install() {
    pages::install();
    for(unsigned id:{GA_146EA40,GA_8532C0,GA_860250,GA_84ED00,GA_84FDF0,GA_557C59,GA_85BB60,GA_1469DD4,GA_84F900,GA_85C4F0})
        if(!GA(id)) {editor_log("scenario_editor_small_map_unresolved",id,0);return;}
    const uint32_t flags=LAYOUT_CHAIN_OK|LAYOUT_ALL_OR_NONE;unsigned ok=0;
    next_create=fn<CreateFn>(GA_8532C0);next_close=fn<CloseFn>(GA_860250);next_show=fn<ShowFn>(GA_84ED00);next_hide=fn<ShowFn>(GA_84FDF0);next_owners=fn<OwnersFn>(GA_85BB60);
    ok+=layout->hook_vtable(MapOwner,GA(GA_146EA40)+0x188,GA(GA_8532C0),reinterpret_cast<void *>(&hook_create),reinterpret_cast<void **>(&next_create),flags)>0;
    ok+=layout->hook_vtable(MapOwner,GA(GA_146EA40)+0x28,GA(GA_860250),reinterpret_cast<void *>(&hook_close),reinterpret_cast<void **>(&next_close),flags)>0;
    ok+=layout->hook_vtable(MapOwner,GA(GA_146EA40)+0x38,GA(GA_84ED00),reinterpret_cast<void *>(&hook_show),reinterpret_cast<void **>(&next_show),flags)>0;
    ok+=layout->hook_vtable(MapOwner,GA(GA_146EA40)+0x40,GA(GA_84FDF0),reinterpret_cast<void *>(&hook_hide),reinterpret_cast<void **>(&next_hide),flags)>0;
    ok+=layout->hook_call(MapOwner,GA(GA_557C59),GA(GA_85BB60),reinterpret_cast<void *>(&hook_owners),reinterpret_cast<void **>(&next_owners),flags)>0;
    ready=ok==5;editor_log("scenario_editor_small_map_init",ok,5);
}
}
