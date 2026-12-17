// SAN14_ScenarioEditor.dll: scenario editor (user 2026-12-02 new DLL exception; v2 design = docs/SCENARIO_EDITOR.md).
// Independent of the AI modules: the loader loads it after SAN14_Layout.dll (hook manager). No original file is written.
// v2 flow (user 2026-12-02 「추천대로 구현해」), entry changed by v3 (user 2026-12-02 「B안: 실제 게임 지도」):
//  - entry: the title row 「시나리오 편집」 (Convenience native_ccz_title.inl) calls SAN14EditorTitleRequest and the original new game
//    handler 4A6140 -> original scenario list. Only the list opened right after that call starts the chain (list enter hook); the
//    request is dropped by a later list (a normal 새로시작) and when the title menu stays idle for 2 s (SAN14EditorTitleIdle).
//  - picking a scenario: the original loader runs (338630 -> 338390), then the original setup screens follow (무장설정
//    CNewPersonManageState, CNewItemManageState, 세력선택 CPersonSelectState, 통상 모드 CSetUpScenarioState, 설정확인
//    CConfirmSetUpState). Each one is passed once with its own 결정 (the value its footer button sets, 120 ms after it is the top
//    state), so the original setup work runs as in a normal start: player force = first live force of the scenario's force order,
//    settings = the values the 통상 screen shows (the last used ones). The original game start follows (522AE0).
//  - edit session: the first player state of that game (CUserStrategyState, vtable 13D9430) hosts the panel on the real strategy
//    map. Its left menu (CUserStrategyLayout +0x478) and the 진행 button are hidden, the turn end flags and menu commands are cleared
//    before its update (no time passes), edits are written into the running world at once (부동산 개발 refusal rule for terrain).
//    끝내기 = the original title return of the game state (44D210 mode 1).
//  - 「시나리오로 저장」: one small text file per scenario in AI_TacticsMod\시나리오 (sedit::Scenario, no game data). The list numbers
//    105..149 are given on this PC (numbers.txt); each gets a cache copy of the original scenario file with only the header number /
//    name / intro changed (body untouched: G+0x48 stays the original id, so its events keep working). The scenario path builder
//    32F4D0 is redirected at its two call sites (list 32F795, load 33843C) to that copy, so the entry shows in the original list.
//  - starting a game from such an entry (normal 새로시작): the new game hook applies its edits right after the original read the body
//    and before the original rebuild 331FE0. Saves carry a marker file (map ops are reloaded from the resource on every load).
// v4 (user 2026-12-02 「ui가 왜이렇게 허접해.. FRONTEND로 만들라니까」 -> 「추천대로 구현」, plus 「무장편집 무장개성편집등 그런게 내가 첨부했던
//    에디터수준으로」 and 「시나리오 저장할때 시나리오 이름도 바꿀 수 있으면」): the panel is drawn by this DLL inside the game frame
//    (scenario_editor_ui.inl), every left click in the session goes to the editor, the original strategy-screen parts are hidden, officer
//    fields and the original new-force call are edit ops, painted cells are redrawn through Convenience (terrain.marks).
// v6 (user 2026-12-03 「이대로 진행」, then 「바로 해」 for formations / officer formations / 정책): area list and area-to-area cell transfer
//    (adjacency recomputed for the edited game only, fixdefs), base values, 등장 도시, treasures, formation stats (plain byte + encoded
//    vector entry checked by the original getter), scenario intro / year / 사실·가상 (cache header + CWorldData at a new game), and the
//    held-key read of the camera (3F64F0 at 3F6704) answers "not held" for letter keys while a text field has the focus.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <imm.h>
#include <d3d11.h>
#include <dxgi.h>
#include <dinput.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <algorithm>
#include <map>
#include <memory>
#include <string>
#include <vector>
#include "game_addresses.h"
#include "layout_api.h"
#include "host_links.h"   // service_contracts.h: terrain.marks v2 (taken), editor.session / title.menu / item.extra_trait (offered)
#include "scenario_editor_model.h"
#include "scenario_editor_search.h"
#include "scenario_editor_names.h"
using Obj=uint8_t *;
static Obj image;
static HMODULE self_module;
static const San14LayoutApiV1 *layout;
static const char *const Owner="scenario_editor";
static void editor_log(const char *event,unsigned a=0,unsigned b=0) {if(layout && layout->log)layout->log(Owner,event,a,b);}
static Obj pointer(Obj p,unsigned off) {return *reinterpret_cast<Obj *>(p+off);}
static uint32_t &dword(Obj p,unsigned off) {return *reinterpret_cast<uint32_t *>(p+off);}
template<class T> static T fn(unsigned id) {return reinterpret_cast<T>(image+GA(id));}
static void *vslot(Obj o,unsigned off) {return pointer(pointer(o,0),off);}
#ifdef SEDIT_HARNESS   // tests/scenario_editor_panel_harness.cpp: the panel raster on a fake world (no game process)
static bool valid_object(uint8_t *obj) {return obj!=nullptr;}
static sedit::World harness_world();
static sedit::World game_world() {return harness_world();}
static std::vector<std::wstring> font_dirs();
#else
static bool valid_object(uint8_t *obj) {return obj && fn<int(__fastcall *)(Obj)>(GA_331780)(obj)!=0;}
static sedit::World game_world() {return sedit::World{image?pointer(image,GA(GA_2780F60)):nullptr,&valid_object};}
#endif
// v8 ability cap (user 2026-12-03 「편집기에서도 200상한 뚫게해줘」): 200 while the modpack stats200 patch stands in the image, else 120.
// The ability read clamp GA_20B7C5 is `mov edx,100` in the original and `mov edx,200` once the Layout manager installed owner "stats200"
// (one all-or-none transaction, modpack_tables.h row 15), so one 5-byte compare tells the live cap; an unresolved id keeps 120.
// Read again at each edit session start and before each replay, so the edit time and the replay clamp alike.
static void refresh_stat_cap() {
#ifndef SEDIT_HARNESS
    static const unsigned char wide[]={0xBA,0xC8,0x00,0x00,0x00};
    const unsigned at=image?GA(GA_20B7C5):0u;
    const unsigned cap=at && !ga::mcmp_at(image,at,wide,sizeof(wide))?sedit::StatCapWide:sedit::StatCapBase;
    if(sedit::live_stat_cap()!=cap)editor_log("scenario_editor_stat_cap",cap,at?1u:0u);
    sedit::live_stat_cap()=cap;
#endif
}
static bool key_down(int vk) {return (GetAsyncKeyState(vk)&0x8000)!=0;}
static ULONGLONG now_ms() {return GetTickCount64();}
// ---- files
static std::wstring game_folder() {
    wchar_t path[MAX_PATH]{};
    if(!GetModuleFileNameW(self_module,path,MAX_PATH))return L"";
    wchar_t *slash=wcsrchr(path,L'\\');if(slash)*slash=0;
    return path;
}
// <game>\AI_TacticsMod\data\scenario_editor\<sub>: numbers.txt, cache copies (ASCII names: the game opens them through a char path),
// save markers.
static std::wstring data_folder(const wchar_t *sub) {
    std::wstring root=game_folder()+L"\\AI_TacticsMod\\data";CreateDirectoryW(root.c_str(),nullptr);
    root+=L"\\scenario_editor";CreateDirectoryW(root.c_str(),nullptr);
    if(sub && *sub) {root+=L"\\";root+=sub;CreateDirectoryW(root.c_str(),nullptr);}
    return root;
}
// <game>\AI_TacticsMod\시나리오: the share files (user 「공유하기 편한형태」).
static std::wstring share_folder() {
    std::wstring root=game_folder()+L"\\AI_TacticsMod\\시나리오";CreateDirectoryW(root.c_str(),nullptr);
    return root;
}
static bool read_handle(HANDLE f,std::string &out) {
    if(f==INVALID_HANDLE_VALUE)return false;
    LARGE_INTEGER size{};bool ok=GetFileSizeEx(f,&size) && size.QuadPart<64*1024*1024;
    if(ok) {out.resize(static_cast<size_t>(size.QuadPart));DWORD got=0;ok=!size.QuadPart || (ReadFile(f,&out[0],static_cast<DWORD>(out.size()),&got,nullptr) && got==out.size());}
    CloseHandle(f);return ok;
}
static bool read_file(const std::wstring &path,std::string &out) {
    out.clear();
    return read_handle(CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr),out);
}
static bool read_file_a(const std::string &path,std::string &out) {   // a path the original builds (char, its own encoding)
    out.clear();
    return read_handle(CreateFileA(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr),out);
}
static bool write_file(const std::wstring &path,const std::string &text) {
    std::wstring temp=path+L".tmp";
    HANDLE f=CreateFileW(temp.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)return false;
    DWORD wrote=0;bool ok=WriteFile(f,text.data(),static_cast<DWORD>(text.size()),&wrote,nullptr) && wrote==text.size();
    CloseHandle(f);
    if(ok)ok=MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING)!=0;
    if(!ok)DeleteFileW(temp.c_str());
    return ok;
}
// File names come from scenario names: keep letters (any script), digits, space, '-', '_'.
static std::wstring safe_name(const std::wstring &name) {
    std::wstring out;
    for(wchar_t c:name) {
        if(out.size()>=40)break;
        bool ok=(c>=L'0' && c<=L'9') || (c>=L'A' && c<=L'Z') || (c>=L'a' && c<=L'z') || c==L'-' || c==L'_' || c==L' ' || c>=0xAC00 || (c>=0x3131 && c<=0x318E) || (c>=0x4E00 && c<=0x9FFF);
        out+=ok?c:L'_';
    }
    while(!out.empty() && out.back()==L' ')out.pop_back();
    return out.empty()?std::wstring(L"시나리오"):out;
}
static const wchar_t *const ShareExtension=L".s14scn";
static bool blocked_base(int base) {return base==8 || base==25 || base==63;}   // 영웅집결 (user: not editable)
// ---- original scenario files
using PathFn=long long(__fastcall *)(unsigned,char *,unsigned *);
static long long original_path(unsigned id,std::string &path,unsigned *key) {
    char buffer[0x1000]{};unsigned k=0;
    long long r=fn<PathFn>(GA_32F4D0)(id,buffer,&k);
    buffer[sizeof(buffer)-1]=0;path=buffer;
    if(key)*key=k;
    return r;
}
static bool read_original(int base,std::string &bytes) {
    std::string path;original_path(static_cast<unsigned>(base),path,nullptr);
    return !path.empty() && read_file_a(path,bytes) && sedit::scenario_header_ok(bytes);
}
// <root>/<folder>/scedaexceNNN.s14 of the original -> <root>/AI_TacticsMod/data/scenario_editor/cache/scedaexceNNN.s14 with the same root,
// separators and encoding (the copy is opened by the original through this char path).
static bool cache_path_from(const char *original,unsigned id,std::string &out) {
    std::string s(original?original:"");
    size_t a=s.find_last_of("/\\");if(a==std::string::npos || a==0)return false;
    size_t b=s.find_last_of("/\\",a-1);if(b==std::string::npos)return false;
    const char sep=s[a];char tail[128];
    snprintf(tail,sizeof(tail),"AI_TacticsMod%cdata%cscenario_editor%ccache%cscedaexce%u.s14",sep,sep,sep,sep,id);
    out=s.substr(0,b+1)+tail;
    return out.size()<0xF00;
}
// ---- DirectInput mouse filter: the game reads the mouse through DirectInput, so a window message filter cannot keep an edit click on
// the map from also clicking the original screen (a city, a unit, a top button). While the edit screen is in front and the cursor is on
// the map (not on our panel) button 0 is cleared for the game; the editor reads the button itself (GetAsyncKeyState). Wheel summing
// (wheel_on) is off since v3: the wheel stays with the original camera. Installed on first use, chained through the device table slots
// 9 / 10; never removed.
namespace mouse_filter {
using StateFn=HRESULT(STDMETHODCALLTYPE *)(void *,DWORD,LPVOID);
using DataFn=HRESULT(STDMETHODCALLTYPE *)(void *,DWORD,LPDIDEVICEOBJECTDATA,LPDWORD,DWORD);
struct Table {void **table;StateFn state;DataFn data;IUnknown *device;IUnknown *input;};
static Table tables[2];
static volatile LONG state_flag;   // 0 not tried, 1 installing, 2 installed, 3 failed
// Clicks are blocked only while the edit frame keeps renewing this deadline: when it stops (dialog, other screen) the game gets its
// button back within 200 ms by itself. v4: the wheel is dropped while the cursor is over the panel (its lists scroll instead); key_block
// 1 drops every key while the scenario name has the focus (typed letters never reach the game's keys), 2 drops Esc only (the editor's
// tool stop / exit key, never the original system menu); both also end with the deadline.
static volatile LONG64 block_until;
static volatile LONG wheel_block,key_block;
static bool blocking() {return static_cast<ULONGLONG>(InterlockedCompareExchange64(&block_until,0,0))>GetTickCount64();}
struct Known {void *device;bool mouse;};
static Known known[32];
static SRWLOCK known_lock=SRWLOCK_INIT;
// Keyboard and mouse devices share the device class table; buffered keyboard data uses scan codes as offsets (DIMOFS_BUTTON0 = 12 =
// DIK_MINUS), so the device kind is asked once per device and remembered.
static bool is_mouse(void *device) {
    AcquireSRWLockShared(&known_lock);
    for(const Known &k:known)if(k.device==device) {bool m=k.mouse;ReleaseSRWLockShared(&known_lock);return m;}
    ReleaseSRWLockShared(&known_lock);
    DIDEVCAPS caps{};caps.dwSize=sizeof(caps);
    bool mouse=SUCCEEDED(static_cast<IDirectInputDevice8W *>(device)->GetCapabilities(&caps)) && GET_DIDEVICE_TYPE(caps.dwDevType)==DI8DEVTYPE_MOUSE;
    AcquireSRWLockExclusive(&known_lock);
    for(Known &k:known)if(!k.device) {k={device,mouse};break;}
    ReleaseSRWLockExclusive(&known_lock);
    return mouse;
}
static const Table *table_of(void *device) {
    void **t=*reinterpret_cast<void ***>(device);
    for(const Table &x:tables)if(x.table==t)return &x;
    return nullptr;
}
static HRESULT STDMETHODCALLTYPE filtered_state(void *device,DWORD bytes,LPVOID data) {
    const Table *t=table_of(device);if(!t)return DIERR_GENERIC;
    HRESULT r=t->state(device,bytes,data);
    if(SUCCEEDED(r) && data && blocking()) {
        if((bytes==sizeof(DIMOUSESTATE) || bytes==sizeof(DIMOUSESTATE2)) && is_mouse(device)) {
            DIMOUSESTATE *m=static_cast<DIMOUSESTATE *>(data);
            m->rgbButtons[0]=0;
            if(InterlockedCompareExchange(&wheel_block,0,0))m->lZ=0;
        } else if(bytes==256 && !is_mouse(device)) {
            const LONG keys=InterlockedCompareExchange(&key_block,0,0);
            if(keys==1)memset(data,0,256);else if(keys==2)static_cast<uint8_t *>(data)[DIK_ESCAPE]=0;
        }
    }
    return r;
}
static HRESULT STDMETHODCALLTYPE filtered_data(void *device,DWORD bytes,LPDIDEVICEOBJECTDATA data,LPDWORD count,DWORD flags) {
    const Table *t=table_of(device);if(!t)return DIERR_GENERIC;
    DWORD capacity=count?*count:0;
    HRESULT r=t->data(device,bytes,data,count,flags);
    if(SUCCEEDED(r) && data && count && *count<=capacity && bytes==sizeof(DIDEVICEOBJECTDATA) && blocking()) {
        if(is_mouse(device)) {
            const bool wheel=InterlockedCompareExchange(&wheel_block,0,0)!=0;
            for(DWORD i=0;i<*count;++i) {
                if(data[i].dwOfs==DIMOFS_BUTTON0)data[i].dwData=0;
                else if(data[i].dwOfs==DIMOFS_Z && wheel)data[i].dwData=0;
            }
        } else if(const LONG keys=InterlockedCompareExchange(&key_block,0,0)) {   // key up for every key (1) or for Esc (2)
            for(DWORD i=0;i<*count;++i)if(keys==1 || data[i].dwOfs==DIK_ESCAPE)data[i].dwData=0;
        }
    }
    return r;
}
using Create=HRESULT(WINAPI *)(HINSTANCE,DWORD,REFIID,LPVOID *,LPUNKNOWN);
template<class Input,class Device> static bool install_one(Create create,unsigned kind) {
    const GUID iid={kind==0?0xBF798030u:0xBF798031u,0x483A,0x4DA2,{0xAA,0x99,0x5D,0x64,0xED,0x36,0x97,0x00}};
    const GUID mouse={0x6F1D2B60,0xD5A0,0x11CF,{0xBF,0xC7,0x44,0x45,0x53,0x54,0x00,0x00}};
    Input *input=nullptr;Device *device=nullptr;
    if(FAILED(create(GetModuleHandleW(nullptr),0x0800,iid,reinterpret_cast<void **>(&input),nullptr)) || !input)return false;
    bool ok=false;
    if(SUCCEEDED(input->CreateDevice(mouse,&device,nullptr)) && device) {
        void **table=*reinterpret_cast<void ***>(device);
        bool have=false;for(const Table &t:tables)if(t.table==table)have=true;
        if(have)ok=true;
        else if(!tables[kind].table && table[9]!=reinterpret_cast<void *>(&filtered_state)) {
            DWORD prior=0;
            if(VirtualProtect(table+9,2*sizeof(void *),PAGE_READWRITE,&prior)) {
                tables[kind]={table,reinterpret_cast<StateFn>(table[9]),reinterpret_cast<DataFn>(table[10]),device,input};
                InterlockedExchangePointer(table+9,reinterpret_cast<void *>(&filtered_state));
                InterlockedExchangePointer(table+10,reinterpret_cast<void *>(&filtered_data));
                DWORD ignored;VirtualProtect(table+9,2*sizeof(void *),prior,&ignored);
                device=nullptr;input=nullptr;ok=true;   // kept for the process lifetime with the table
            }
        }
    }
    if(device)device->Release();
    if(input)input->Release();
    return ok;
}
static void install() {
    if(InterlockedCompareExchange(&state_flag,1,0)!=0)return;
    HMODULE proxy=GetModuleHandleW(L"dinput8.dll");
    auto create=proxy?reinterpret_cast<Create>(GetProcAddress(proxy,"DirectInput8Create")):nullptr;
    bool a=create && install_one<IDirectInput8A,IDirectInputDevice8A>(create,0);
    bool w=create && install_one<IDirectInput8W,IDirectInputDevice8W>(create,1);
    InterlockedExchange(&state_flag,(a||w)?2:3);
    editor_log("scenario_editor_mouse_filter",a?1:0,w?1:0);
}
}
// ---- scenario library: share files -> list numbers -> cache copies. Scanned at the start of every list build (the list builder calls
// the path hook once per id in a burst) and after a save / delete; the load site only reads the table.
namespace library {
struct Slot {bool used=false;int base=0;std::wstring file,name;};
static Slot slots[sedit::LastNumber+1];
static SRWLOCK slot_lock=SRWLOCK_INIT;
static CRITICAL_SECTION scan_lock;
static volatile LONG64 last_scan;
static uint64_t cache_sig[sedit::LastNumber+1];
static unsigned scans;
static std::wstring cache_file(unsigned n) {wchar_t t[40];swprintf_s(t,L"\\scedaexce%u.s14",n);return data_folder(L"cache")+t;}
static std::wstring numbers_path() {return data_folder(nullptr)+L"\\numbers.txt";}
static uint64_t base_stamp(int base) {   // size + write time of the original file: a changed original rebuilds the copy
    std::string path;original_path(static_cast<unsigned>(base),path,nullptr);
    WIN32_FILE_ATTRIBUTE_DATA a{};
    if(path.empty() || !GetFileAttributesExA(path.c_str(),GetFileExInfoStandard,&a) || (a.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY))return 0;
    return (static_cast<uint64_t>(a.ftLastWriteTime.dwHighDateTime)<<32 ^ a.ftLastWriteTime.dwLowDateTime)*31+a.nFileSizeLow+1;
}
static bool build_cache(const sedit::Scenario &s,unsigned n,const std::wstring &target,std::wstring &name) {
    std::string bytes;
    if(!read_original(s.base,bytes))return false;
    if(s.base_check && sedit::file_check(bytes)!=s.base_check)editor_log("scenario_editor_base_changed",n,static_cast<unsigned>(s.base));
    name=s.name.empty()?sedit::header_name(bytes):s.name;
    std::wstring intro=s.intro.empty()?sedit::header_intro(bytes):s.intro;
    if(!sedit::patch_scenario_header(bytes,n,name,intro,s.year,s.fact,s.faces))return false;   // v6: year, 사실/가상 in the list; local403 portraits
    if(s.faces[0]>=0 || s.faces[1]>=0 || s.faces[2]>=0) {   // local403: the list header holds the chosen portraits (a = number | wrong << 16)
        unsigned wrong=0;for(unsigned i=0;i<sedit::HeaderFaces;++i)if(s.faces[i]>=0 && sedit::header_face(bytes,i)!=static_cast<unsigned>(s.faces[i]))++wrong;
        editor_log("scenario_editor_faces",n|(wrong<<16),static_cast<unsigned>(sedit::header_face(bytes,0))|(static_cast<unsigned>(sedit::header_face(bytes,1))<<16));
    }
    return write_file(target,bytes);
}
static void scan() {
    EnterCriticalSection(&scan_lock);
    InterlockedExchange64(&last_scan,static_cast<LONG64>(now_ms()));
    struct Found {std::wstring file;sedit::Scenario s;uint64_t check=0;};
    std::vector<Found> found;unsigned unreadable=0,missing=0,overflow=0,written=0;
    const std::wstring dir=share_folder();
    WIN32_FIND_DATAW fd{};
    HANDLE h=FindFirstFileW((dir+L"\\*"+ShareExtension).c_str(),&fd);
    if(h!=INVALID_HANDLE_VALUE) {
        do {
            if(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)continue;
            Found f;f.file=fd.cFileName;std::string text;
            if(read_file(dir+L"\\"+f.file,text) && sedit::parse_scenario(text,f.s) && !blocked_base(f.s.base)) {f.check=sedit::file_check(text);found.push_back(std::move(f));}
            else ++unreadable;
        } while(FindNextFileW(h,&fd));
        FindClose(h);
    }
    std::sort(found.begin(),found.end(),[](const Found &a,const Found &b){return a.file<b.file;});
    std::vector<std::wstring> names;std::vector<size_t> visible;std::vector<uint64_t> stamps;
    for(size_t i=0;i<found.size();++i) {
        uint64_t stamp=base_stamp(found[i].s.base);
        if(!stamp) {++missing;continue;}   // its original scenario is not on this PC (DLC): hidden
        visible.push_back(i);names.push_back(found[i].file);stamps.push_back(stamp);
    }
    std::string number_text;read_file(numbers_path(),number_text);
    const std::vector<unsigned> numbers=sedit::assign_numbers(names,sedit::parse_numbers(number_text));
    std::unique_ptr<Slot[]> fresh(new Slot[sedit::LastNumber+1]);
    std::vector<std::pair<unsigned,std::wstring>> rows;
    for(size_t k=0;k<visible.size();++k) {
        const unsigned n=numbers[k];if(!n) {++overflow;continue;}
        const Found &f=found[visible[k]];
        const uint64_t sig=(f.check^stamps[k])*1099511628211ull+n;
        const std::wstring target=cache_file(n);
        std::wstring name=f.s.name;
        bool ok=cache_sig[n]==sig && GetFileAttributesW(target.c_str())!=INVALID_FILE_ATTRIBUTES;
        if(!ok) {ok=build_cache(f.s,n,target,name);if(ok)++written;}
        if(!ok) {cache_sig[n]=0;++missing;continue;}
        cache_sig[n]=sig;
        Slot &s=fresh[n];s.used=true;s.base=f.s.base;s.file=f.file;s.name=name;
        rows.push_back({n,f.file});
    }
    const std::string out=sedit::serialize_numbers(rows);
    if(out!=number_text)write_file(numbers_path(),out);
    for(unsigned n=sedit::FirstNumber;n<=sedit::LastNumber;++n)if(!fresh[n].used) {cache_sig[n]=0;DeleteFileW(cache_file(n).c_str());}
    AcquireSRWLockExclusive(&slot_lock);
    for(unsigned n=0;n<=sedit::LastNumber;++n)slots[n]=fresh[n];
    ReleaseSRWLockExclusive(&slot_lock);
    ++scans;
    editor_log("scenario_editor_scan",static_cast<unsigned>(rows.size())|(written<<16),unreadable|(missing<<8)|(overflow<<16));
    LeaveCriticalSection(&scan_lock);
}
static void maybe_rescan() {
    if(now_ms()-static_cast<ULONGLONG>(InterlockedCompareExchange64(&last_scan,0,0))>1500)scan();
}
static bool lookup(unsigned n,Slot &out) {
    if(n<sedit::FirstNumber || n>sedit::LastNumber)return false;
    AcquireSRWLockShared(&slot_lock);
    bool ok=slots[n].used;if(ok)out=slots[n];
    ReleaseSRWLockShared(&slot_lock);
    return ok;
}
static std::vector<std::wstring> names() {
    std::vector<std::wstring> out;
    AcquireSRWLockShared(&slot_lock);
    for(unsigned n=sedit::FirstNumber;n<=sedit::LastNumber;++n)if(slots[n].used)out.push_back(slots[n].name);
    ReleaseSRWLockShared(&slot_lock);
    return out;
}
static unsigned number_of(const std::wstring &file) {
    unsigned found=0;
    AcquireSRWLockShared(&slot_lock);
    for(unsigned n=sedit::FirstNumber;n<=sedit::LastNumber;++n)if(slots[n].used && slots[n].file==file) {found=n;break;}
    ReleaseSRWLockShared(&slot_lock);
    return found;
}
static void rename_entry(const std::wstring &from,const std::wstring &to) {   // local385: the list number (and so the saves' scenario id) stays
    EnterCriticalSection(&scan_lock);
    std::string text;read_file(numbers_path(),text);
    std::vector<std::pair<unsigned,std::wstring>> rows=sedit::parse_numbers(text);
    if(sedit::rename_number(rows,from,to))write_file(numbers_path(),sedit::serialize_numbers(rows));
    LeaveCriticalSection(&scan_lock);
}
}
// ---- edit state (game threads; one lock for the hooks and the edit frame)
static CRITICAL_SECTION edit_lock;
struct EditGuard {EditGuard(){EnterCriticalSection(&edit_lock);} ~EditGuard(){LeaveCriticalSection(&edit_lock);} EditGuard(const EditGuard &)=delete;EditGuard &operator=(const EditGuard &)=delete;};
// Snapshot of every world field a structural edit may write (sedit model), so 되돌리기 restores a structural edit exactly.
namespace snap {
struct Piece {uint8_t *at;uint16_t len;};
struct Shot {std::vector<Piece> pieces;std::vector<uint8_t> bytes,owners;};
static void add(Shot &s,uint8_t *o,unsigned off,unsigned len) {
    if(!o)return;
    s.pieces.push_back({o+off,static_cast<uint16_t>(len)});
    s.bytes.insert(s.bytes.end(),o+off,o+off+len);
}
static void take(const sedit::World &w,Shot &s) {
    using namespace sedit;
    for(unsigned f=1;f<=MaxForce;++f) {
        uint8_t *o=force_at(w,f);
        add(s,o,off::ForceRuler,off::ForceKingdom+1-off::ForceRuler);   // ruler, favour row, rank, kingdom
        add(s,o,off::ForceAdvisor,2);add(s,o,off::ForceAllianceBase,MaxForce+1);add(s,o,off::ForceBooks,31*2);
    }
    for(unsigned c=1;c<=MaxCorps;++c)add(s,corps_raw(w,c),off::CorpsForce,0x1B);   // local391: dead records too (a new corps takes one)   // v11: the whole record a new corps clears (+0x10..+0x2A)
    // v6: gold .. morale (빈 성으로 empties troops, wounded, morale); building owner + durability (+0x13..+0x15)
    for(unsigned b=1;b<=MaxBase;++b) {uint8_t *o=base_at(w,b);add(s,o,off::BaseGovernor,3);add(s,o,off::BaseGold,off::BaseMorale+1-off::BaseGold);}
    for(unsigned id=1;id<=MaxBuilding;++id)add(s,building_at(w,id),off::BuildingOwner,3);
    for(unsigned id=1;id<=MaxTreasure;++id)add(s,treasure_at(w,id),off::TreasureOwner,off::TreasurePicture-off::TreasureOwner);   // owner .. state
    for(unsigned a=1;a<=MaxArea;++a) {uint8_t *o=area_at(w,a);add(s,o,off::AreaInitBase,2);add(s,o,off::AreaInitialForce,1);}   // local378: +0x34 and +0x35
    for(unsigned slot=0;slot<=MaxPerson;++slot) {   // v5: the years too (a revive may fix them in the same step)
        add(s,person_slot(w,slot),off::PersonCorps,off::PersonLoyalty+1-off::PersonCorps);add(s,person_slot(w,slot),off::PersonAppear,6);
        add(s,person_slot(w,slot),PersonFlags,1);   // v11 【태수우선】 bit (GovernorSet)
    }
    s.owners.resize(HexCount);
    for(unsigned h=0;h<HexCount;++h) {uint8_t *x=hex_at(w,h);s.owners[h]=x?field<uint8_t>(x,off::HexOwner):0;}
}
static void restore(const sedit::World &w,const Shot &s) {
    size_t at=0;
    for(const Piece &p:s.pieces) {memcpy(p.at,&s.bytes[at],p.len);at+=p.len;}
    for(unsigned h=0;h<sedit::HexCount && h<s.owners.size();++h)if(uint8_t *x=sedit::hex_at(w,h))sedit::field<uint8_t>(x,sedit::off::HexOwner)=s.owners[h];
}
}
namespace edit {
static sedit::EditSet current;      // edits of the running world: the started entry (play) or the edit session
static int scenario=-1;              // list id of the last scenario the original loaded (338390)
static int entry_base=-1;            // original scenario under it
static std::wstring entry_file;      // share file of the loaded entry, empty for an original scenario
struct UndoCell {sedit::OpKind kind;uint32_t target,old;bool had;sedit::Op prev;};
// v4 officer field: the person's field bytes before the first press and the op the field edit replaced at the tail. v5: from +0xAA
// (등장·생년·졸년, 혈연, 친애·혐오, 신분 ... 전법 +0x139). v6: to +0x183 (진형 +0x12C, 주의 +0x14C, 정책 +0x14D, 정책 Lv +0x182).
constexpr unsigned PersonBytesFrom=0xAA,PersonBytesTo=0x184,PersonMeritBytes=8;   // +0x1BC..+0x1C3: rank, merit, bonus choices
// v5 keyed step (definitions, relations): the raw bytes it wrote (pieces) and the ops it replaced in the edit set.
struct KeyedPrev {sedit::OpKind kind;uint32_t a,b;bool had;sedit::Op prev;};
struct Undo {std::vector<UndoCell> cells;std::unique_ptr<snap::Shot> shot;size_t ops_before=0;size_t ops_added=1;
    int person=-1;unsigned field=0;std::vector<uint8_t> person_bytes;uint8_t person_merit[PersonMeritBytes]={};bool tail_had=false;sedit::Op tail_prev{};
    std::unique_ptr<snap::Shot> raw;std::vector<KeyedPrev> keyed;
    bool tail=false;sedit::Op tail_key{};};   // v6 tail-joined value step (거점 값, 등장 도시, 명품 주인): raw bytes + tail_had / tail_prev
static std::vector<Undo> undo;
static bool stroke_open;
static unsigned dirty;               // edits since the last save
static void reset_current(int id) {current=sedit::EditSet();current.name=L"";current.base=id;undo.clear();stroke_open=false;dirty=0;}
}
// ---- edit session (the player state of the started game)
namespace session {
static volatile LONG requested;      // title row pressed; consumed by the session start, dropped at title idle / by a normal list
static volatile LONG64 requested_at;
static volatile LONG stage;          // 0 waiting for the list, 1 list opened by the title row (setup screens are passed), 2 game starting
static Obj state;                    // the CUserStrategyState being edited (nullptr = none)
static int scenario=-1,base=-1;
static std::wstring file,title;      // share file being edited (empty = not saved yet), shown name
static bool name_edited;             // v4: the name field was changed in this session (wins over the file's name on save)
static std::wstring edit_name;
// v6 scenario info (「시나리오 설명도 바꿀 수 있어야하고 시나리오 년도랑 사실/가상」): the original header values and the session's choice
// (year 0 / fact -1 = the original's); a share file keeps its own values until the panel changes them.
static std::wstring base_intro,edit_intro;
static bool intro_edited;
static unsigned base_year,year;
static int base_fact=-1,fact=-1;
static int faces[sedit::HeaderFaces]={-1,-1,-1};static unsigned base_faces[sedit::HeaderFaces]={sedit::FaceNone,sedit::FaceNone,sedit::FaceNone};   // local403 list portraits
static bool blocked;
static std::wstring message;
static ULONGLONG message_at;
static void say(const std::wstring &text) {message=text;message_at=now_ms();}
}
static const uint8_t cost_cache_clear_bytes[23]={0x48,0x8B,0x3D,0xB1,0xBE,0xAD,0x01,0x48,0x81,0xC7,0xC0,0x00,0x00,0x00,0x33,0xC0,0xB9,0x40,0x42,0x0F,0x00,0xF3,0xAA};
// Same clear as 부동산 개발 (native_terrain_edit.inl): the original path cost cache keeps the old terrain cost otherwise.
static void clear_cost_cache() {
    if(ga::mcmp(image,GA_C1638,0,cost_cache_clear_bytes,sizeof(cost_cache_clear_bytes)))return;
    Obj cache=pointer(image,GA(GA_1B9D4F0));
    if(cache)memset(cache+0xC0,0,500u*500u*4u);
}
static Obj scene() {return image?pointer(image,GA(GA_1BB6D50)):nullptr;}
static bool recolor_pending;   // v8: an area owner / cell change waits for recolor_areas (stroke end, end of the edit frame)
static bool ps_refresh;   // local379: set by the new-game hook for an edited entry; cleared at the first 세력선택 enter with a scene
// Cursor cell: 18D750 (map frame) writes the raw cell under the mouse to scene +0x2F4B4 and the screen-filtered one to +0x2F4B0 (the ruler
// screen may filter to base cells); the editor uses the raw one.
static unsigned hovered_hex() {
    Obj s=scene();if(!s)return sedit::HexCount;
    unsigned raw=dword(s,0x2F4B4);if(raw<sedit::HexCount)return raw;
    unsigned h=dword(s,0x2F4B0);
    return h<sedit::HexCount?h:sedit::HexCount;
}
// Owner colours after a structural or home base edit: cell owners follow the areas (the start state the original rebuild derives),
// then the original scenario-load refresh of 571B00: 18D8C0(scene, force) per force table entry and the owner redraw flags.
static void refresh_owners() {
    sedit::World w=game_world();
    unsigned changed=sedit::recompute_owners(w);
    Obj s=scene();
    if(s) {
        for(unsigned f=1;f<=sedit::MaxForce;++f)fn<void(__fastcall *)(Obj,Obj)>(GA_18D8C0)(s,pointer(w.root,sedit::off::ForceTable+f*8));
        dword(s,0x30B20)=1;dword(s,0x30B24)=1;
    }
    static unsigned logged;if(logged<4) {++logged;editor_log("scenario_editor_owner_refresh",changed,s?1u:0u);}
    recolor_pending=true;
}
#ifdef SEDIT_HARNESS
static void sync_corps_runtime(unsigned) {}
#else
// Keep the world active-corps list (+0xD0) and AI corps map (+0x90) in sync with corps records after 331FE0 (replay / live edit / undo).
static void sync_corps_runtime(unsigned site) {
    sedit::World w=game_world();
    if(!w.root || !image || !GA(GA_3210E0) || !GA(GA_32D2A0) || !GA(GA_BB2E0) || !GA(GA_D4210))return;
    Obj ai=pointer(image,GA(GA_1B9D4F0));
    unsigned live=0,added=0,removed=0,ai_added=0;
    for(unsigned s=1;s<=sedit::MaxCorps;++s) {
        uint8_t *c=sedit::corps_raw(w,s);if(!c)continue;
        const bool alive=valid_object(c);
        const bool had=(fn<unsigned long long(__fastcall *)(Obj,Obj)>(GA_32D2A0)(w.root,c)&0xFFu)!=0;
        if(alive) {
            fn<unsigned long long(__fastcall *)(Obj,Obj)>(GA_3210E0)(w.root,c);
            ++live;if(!had)++added;
            if(ai && !fn<Obj(__fastcall *)(Obj,Obj)>(GA_BB2E0)(ai,c)) {
                fn<unsigned long long(__fastcall *)(Obj,Obj,int)>(GA_D4210)(ai,c,0);
                if(fn<Obj(__fastcall *)(Obj,Obj)>(GA_BB2E0)(ai,c))++ai_added;
            }
        } else if(had)++removed;
    }
    static unsigned logged;
    if(added || removed || ai_added || logged<8) {
        ++logged;
        editor_log("scenario_editor_corps_sync",(site&0xFFu)|((live&0xFFu)<<8)|((added&0xFFu)<<16)|((removed&0xFFu)<<24),ai_added);
    }
}
#endif
// v9: after a force colour or colour slot change (live, undo, and the first player screen of an edited game / save with colour ops):
// the same 18D8C0 pass per force and owner redraw flags, without the owner recount.
static bool colors_pending;
static unsigned gate_check_stage;   // v9: 1 = edited new game, 3 = edited save; gate_caps_check at the first player screen
static void refresh_colors() {
    colors_pending=false;
    sedit::World w=game_world();Obj s=scene();
    if(!s || !w.root)return;
    for(unsigned f=1;f<=sedit::MaxForce;++f)fn<void(__fastcall *)(Obj,Obj)>(GA_18D8C0)(s,pointer(w.root,sedit::off::ForceTable+f*8));
    dword(s,0x30B20)=1;dword(s,0x30B24)=1;
    static unsigned logged;if(logged<6) {++logged;editor_log("scenario_editor_color_refresh",logged,0);}
}
static bool has_color_ops(const sedit::EditSet &set) {
    for(const sedit::Op &o:set.ops)if(o.kind==sedit::OpKind::PaletteDef || o.kind==sedit::OpKind::ForceSet)return true;
    return false;
}
// v8 white lines (「거점테두리」, San14Library ui_native.md): the area layer (scene +0x30B38 = layer 6) is drawn with palette B, whose slots
// 0x13..0x17 are white, from the area colour table that 18ACA0 builds once (scene +0x31310 = built). The original rebuilds it the same way:
// built = 0, the 501 area colour slots (+0x30B3C) = -1, then 18ACA0(scene), which also raises the layer 6 refresh flag. Run once per finished
// edit (stroke end, one action, the first player screen), never per painted cell.
static unsigned recolor_logged;
static void recolor_areas() {
    recolor_pending=false;
    Obj s=scene();if(!s || !GA(GA_18ACA0))return;
    dword(s,0x31310)=0;
    for(unsigned i=0;i<501;++i)dword(s,0x30B3C+i*4)=0xFFFFFFFFu;
    fn<void(__fastcall *)(Obj)>(GA_18ACA0)(s);
    if(recolor_logged<6) {++recolor_logged;editor_log("scenario_editor_recolor",recolor_logged,0);}
}
static uint8_t area_home(unsigned hex) {   // home base of the cell's area (0 none)
    sedit::World w=game_world();uint8_t *h=sedit::hex_at(w,hex);if(!h)return 0;
    uint8_t *a=sedit::area_at(w,sedit::field<uint16_t>(h,sedit::off::HexArea));
    return a?sedit::field<uint8_t>(a,sedit::off::AreaHomeBase):0;
}
// local379: the base a base-pick tool takes from a click: a city's or gate's own cells give that base, other cells the area's home city.
static unsigned base_pick(unsigned hex) {return sedit::cell_base(game_world(),hex);}
// ---- ground redraw of painted cells (v4). Convenience's terrain renderer redraws a cell when it gets the new and the original terrain
// (terrain.marks mark(), game UI thread; it runs its own world check and keeps the marks over its resyncs). Since 2026-12-04 the
// editor itself is a user of that renderer: it draws with 부동산 개발 and the 편의성 group off. Without Convenience only the cell data changes. The original terrain of a cell = its value before the first
// change in this world (reset at every new game / load). Marks made in a load hook wait for the next player-screen frame.
// v10 (user 2026-12-04 「높이를 따로 지정할 수 있게」): a cell's own height (Terrain op c) goes with the mark; local385: one flush goes
// over in one call (terrain.marks marks(): the renderer works out the heights once for the whole flush, a whole scenario at a load);
// an older Convenience without it gets the plain marks one by one (no height).
// 2026-12-12: the three calls come from the contract terrain.marks v2 on SAN14_Host.dll's service broker (service_contracts.h). The table is
// looked up again whenever the broker changed, so a Convenience that registers after the editor's first flush is still found; the record
// is the contract's San14TerrainMark. Without Host or without the provider only the cell data changes (host_links.h).
namespace marks {
static host_links::Terrain terrain;
static void link_log(const char *event,unsigned a,unsigned b) {editor_log(event,a,b);}
static uint8_t original[sedit::HexCount];
using Pending=San14TerrainMark;
static std::vector<Pending> pending;
static unsigned logged;
// 2026-12-04 standalone editor (sync): without 부동산 개발 nothing else runs Convenience's world check, so once marks went
// over in this process the editor keeps the drawing in step - about twice a second, and at once after a new game / load (the old world's
// cells drawn back to the original before the new marks). An ordinary game that never had marks sends nothing.
static bool sent;
static volatile LONG world_changed;
static ULONGLONG last_sync;
static void reset_world() {memset(original,0xFF,sizeof(original));pending.clear();InterlockedExchange(&world_changed,1);}
static void note(unsigned hex,unsigned old) {if(hex<sedit::HexCount && original[hex]==0xFF)original[hex]=static_cast<uint8_t>(old);}   // before the change
static void queue(unsigned hex,unsigned next,int height=0) {
    if(hex<sedit::HexCount && original[hex]!=0xFF)pending.push_back({hex,static_cast<uint8_t>(next),original[hex],static_cast<int16_t>(height)});
}
static void flush() {   // game UI thread only (every player-state frame, and after a brush step)
    const bool new_world=InterlockedExchange(&world_changed,0)!=0;
    const San14TerrainMarksV2 *t=terrain.resolve(&link_log);
    if(sent && t && t->sync) {
        const ULONGLONG now=GetTickCount64();
        if(new_world || now-last_sync>=500) {last_sync=now;t->sync(new_world?1u:0u);}
    }
    if(pending.empty())return;
    const bool f=t && (t->marks || t->mark);
    if(f && t->marks)t->marks(pending.data(),static_cast<unsigned>(pending.size()));
    else if(f)for(const Pending &p:pending)t->mark(p.hex,p.next,p.original);
    if(f)sent=true;
    if(logged<8) {++logged;editor_log("scenario_editor_terrain_marks",static_cast<unsigned>(pending.size()),(f?1u:0u)|(t && t->marks?2u:0u)|(t && t->sync?4u:0u));}
    pending.clear();
}
// After the original read an edited body (new game / load hook): note the originals, apply the map ops, queue the changed cells (and the
// cells that keep their terrain with a height of their own).
static sedit::Counts apply_map_marked(const sedit::World &w,const sedit::EditSet &set) {
    reset_world();
    for(const sedit::Op &o:set.ops)if(o.kind==sedit::OpKind::Terrain)if(uint8_t *h=sedit::hex_at(w,o.a))note(o.a,sedit::field<uint8_t>(h,sedit::off::HexTerrain));
    sedit::Counts c=sedit::apply_map(w,set,false);
    for(const sedit::Op &o:set.ops)if(o.kind==sedit::OpKind::Terrain)if(uint8_t *h=sedit::hex_at(w,o.a))
        if(sedit::field<uint8_t>(h,sedit::off::HexTerrain)==o.b)queue(o.a,o.b,sedit::op_height(o));
    return c;
}
}
// ---- v5 tactic definitions: the plain byte and its encoded copy (241530: vector +0x70..+0x78 of 10 u32, entry (1 + field) holds
// vt+0x40(tactic, value, key, index) with index = (tactic - tactic object 0) / 0x90). The original getter of the field (16E4C0 kind,
// 16E550 range, 16E5E0 power 1, 16E670 power 2) must read the new value back, or the write is undone.
namespace tactics {
using EncodeFn=uint8_t(__fastcall *)(Obj,unsigned,unsigned,long long);
using GetFn=uint8_t(__fastcall *)(Obj,int);
static uint8_t *codes(uint8_t *t) {
    uint8_t *begin=*reinterpret_cast<uint8_t **>(t+sedit::off::TacticCodes),*end=*reinterpret_cast<uint8_t **>(t+sedit::off::TacticCodes+8);
    return begin && end-begin==0x28?begin:nullptr;
}
static unsigned getter(unsigned field) {static const unsigned ids[4]={GA_16E4C0,GA_16E550,GA_16E5E0,GA_16E670};return ids[(field/2)&3];}
static unsigned logged;
static bool write(const sedit::World &w,const sedit::Op &o) {
    uint8_t *t=sedit::tactic_at(w,o.a);if(!t || !sedit::op_valid(o))return false;
    const unsigned plain=sedit::tactic_field_offset(o.b);
    uint8_t *code=nullptr;uint8_t old_plain[4];memcpy(old_plain,t+plain,4);uint8_t old_code=0;
    if(o.b<sedit::TacticFieldMask)if(uint8_t *c=codes(t)) {code=c+sedit::tactic_code_entry(o.b)*4;old_code=*code;}
    if(!sedit::apply_tactic_plain(w,o))return false;
    if(o.b>=sedit::TacticFieldMask)return true;
    if(code) {
        uint8_t *first=*reinterpret_cast<uint8_t **>(w.root+sedit::off::TacticTable);
        const long long index=first?(t-first)/0x90:static_cast<long long>(o.a);
        *code=reinterpret_cast<EncodeFn>(vslot(t,0x40))(t,o.c&0xFF,sedit::tactic_code_key(o.b),index);
    }
    const uint8_t back=fn<GetFn>(getter(o.b))(t,static_cast<int>(o.b%2));
    if(back!=static_cast<uint8_t>(o.c)) {
        memcpy(t+plain,old_plain,4);if(code)*code=old_code;
        editor_log("scenario_editor_tactic_refused",o.a|(o.b<<16),static_cast<unsigned>(back)|((o.c&0xFF)<<8)|(code?(1u<<16):0u));
        return false;
    }
    if(logged<6) {++logged;editor_log("scenario_editor_tactic",o.a|(o.b<<16),(o.c&0xFF)|(code?(1u<<16):0u));}
    return true;
}
}
// ---- v6 formation stats (진형 기동·공군·공성·파성·방어): the plain byte and, when the formation has its encoded vector (+0xA8..+0xB0, 8 u32),
// the byte of the stat's entry. The original getter (2B24D0 기동, 2B4AA0 공군, 2B4A10 공성, 2B4B30 파성, 2AC010 방어) decodes that byte with
// vt+0x48(formation, byte, key, 22F7A0()) and clamps it to 1..max, so the entry byte is searched (0..255) until the getter returns the new
// value; no byte gives it -> both bytes are put back and the edit is refused (the reference editor writes the plain bytes only).
namespace formations {
constexpr unsigned Codes=0xA8;
using GetFn=uint8_t(__fastcall *)(Obj);
static uint8_t *codes(uint8_t *f) {
    uint8_t *begin=*reinterpret_cast<uint8_t **>(f+Codes),*end=*reinterpret_cast<uint8_t **>(f+Codes+8);
    return begin && end>begin && ((end-begin)&~3ll)==0x20?begin:nullptr;
}
static unsigned getter(unsigned stat) {static const unsigned ids[sedit::FormationFields]={GA_2B24D0,GA_2B4AA0,GA_2B4A10,GA_2B4B30,GA_2AC010};return ids[stat%sedit::FormationFields];}
static unsigned read(const sedit::World &w,unsigned id,unsigned stat) {   // what the game uses
    uint8_t *f=sedit::formation_at(w,id);
#ifdef SEDIT_HARNESS
    return f && stat<sedit::FormationFields?f[sedit::formation_field(stat).offset]:0u;
#else
    return f && stat<sedit::FormationFields?fn<GetFn>(getter(stat))(f):0u;
#endif
}
// v7 「원래 값」: the values of this world before its first formation edit (reset when fixdefs puts the bytes back).
struct Original {uint8_t value[sedit::FormationFields];bool have;};
static Original originals[sedit::MaxFormation+1];
static void reset() {for(Original &o:originals)o.have=false;}
static const Original *original(const sedit::World &w,unsigned id) {
    if(id<1 || id>sedit::MaxFormation || !sedit::formation_at(w,id))return nullptr;
    Original &o=originals[id];
    if(!o.have) {for(unsigned k=0;k<sedit::FormationFields;++k)o.value[k]=static_cast<uint8_t>(read(w,id,k));o.have=true;}
    return &o;
}
static unsigned logged;
static bool write(const sedit::World &w,const sedit::Op &o) {
    uint8_t *f=sedit::formation_at(w,o.a);if(!f || !sedit::op_valid(o))return false;
    for(unsigned id=1;id<=sedit::MaxFormation;++id)original(w,id);   // before the first change of this world
    const sedit::FormationField &ff=sedit::formation_field(o.b);
    const uint8_t old_plain=f[ff.offset];
    uint8_t *code=nullptr;uint8_t old_code=0;
    if(uint8_t *c=codes(f)) {code=c+ff.entry*4;old_code=*code;}
    if(!sedit::apply_formation_plain(w,o))return false;
    const GetFn get=fn<GetFn>(getter(o.b));
    bool ok=get(f)==o.c;unsigned tried=0;
    for(unsigned v=0;!ok && code && v<256;++v) {*code=static_cast<uint8_t>(v);++tried;ok=get(f)==o.c;}
    if(!ok) {
        f[ff.offset]=old_plain;if(code)*code=old_code;
        editor_log("scenario_editor_formation_refused",o.a|(o.b<<16),(o.c&0xFF)|(code?(1u<<16):0u));
        return false;
    }
    if(logged<8) {++logged;editor_log("scenario_editor_formation",o.a|(o.b<<16),(o.c&0xFF)|(code?(1u<<16):0u)|(tried<<20));}
    return true;
}
}
// ---- v7 진형 상한 (「진형 최대치 다 200으로」): each getter clamps the decoded value with B9 imm32 3B C1 0F 47 C1 (mov ecx, cap; cmp eax,
// ecx; cmova eax, ecx) at entry +0x66 (기동 2B24D0) / +0x67 (2B4AA0, 2B4A10, 2B4B30, 2AC010). The Layout byte patch turns the immediate into
// FormationCap after checking all ten original bytes (refused otherwise). The callers (2AAE20 force bonus, 2B2550 / 2B4460 / 2B4750 / 2AC5A0
// / 2AC0A0 unit stats, 34D5E0.. script values, 359120 / 35FC00 / 360390.. %d texts) use the value as a 32-bit int; no table index, no u8 sum.
// Every original formation stays inside its old cap (fixdata table 11, all rows: 기동 ≤ 30, 공군 ≤ 45, 공성 ≤ 70, 파성 ≤ 60, 방어 ≤ 40), so an
// unedited game reads the same values. Own owner without ALL_OR_NONE: a refused patch leaves the editor up with the original caps.
namespace caps {
static const char *const CapOwner="scenario_editor_caps";
static int handles[sedit::FormationFields];
static uint8_t expect[sedit::FormationFields][10],patch[sedit::FormationFields][10];
static void install() {
    static const unsigned at[sedit::FormationFields]={0x66,0x67,0x67,0x67,0x67};
    if(!layout || !layout->hook_bytes)return;
    for(unsigned k=0;k<sedit::FormationFields;++k) {
        const uint8_t code[10]={0xB9,sedit::formation_field(k).max,0,0,0,0x3B,0xC1,0x0F,0x47,0xC1};
        memcpy(expect[k],code,10);memcpy(patch[k],code,10);patch[k][1]=static_cast<uint8_t>(sedit::FormationCap);
        handles[k]=layout->hook_bytes(CapOwner,GA(formations::getter(k))+at[k],expect[k],patch[k],10,0);
    }
    // local404 (「명품은 그냥 10상한으로 하자」): no treasure clamp patch any more (local403 raised 231864 to 20).
}
static bool raised() {
#ifdef SEDIT_HARNESS
    return true;
#else
    if(!layout)return false;
    for(int h:handles)if(h<=0 || layout->hook_state(h)!=LAYOUT_STATE_INSTALLED)return false;
    return true;
#endif
}
static unsigned limit(unsigned stat) {return raised()?sedit::FormationCap:sedit::formation_field(stat).max;}
}
// ---- v7 지역이점 (geo advantage objects, sedit::GeoTable): the plain byte and, when the object has its encoded vector (+0xA0, 5 u32), the
// byte of the field's entry, searched like formations until the original getter (93480 필요 도시 수, 2AD340 종류, 2AD3E0 값) returns the new
// value. 모양 (field 5) copies another advantage's original name and icon (the UI writes its effects as field ops in the same step: the edit
// set keeps keyed ops in place, so a look that also wrote the effects could replay over a later effect edit); the description is written again from the effects, or
// the original text when every field is back to the original.
namespace geo {
using NeedFn=uint8_t(__fastcall *)(Obj);
using SlotFn=uint8_t(__fastcall *)(Obj,int);
struct Original {uint8_t name[sedit::GeoNameChars*2+2],desc[(sedit::GeoDescChars+1)*2],icon,need,kind[2],value[2];bool have;};
static Original originals[sedit::MaxGeo+1];
static uint8_t *codes(uint8_t *g) {
    uint8_t *begin=*reinterpret_cast<uint8_t **>(g+sedit::GeoCodes),*end=*reinterpret_cast<uint8_t **>(g+sedit::GeoCodes+8);
    return begin && end>begin && ((end-begin)&~3ll)==0x14?begin:nullptr;
}
static unsigned read(uint8_t *g,unsigned f) {   // what the game uses (fields 0..4)
    if(!g)return 0;
#ifdef SEDIT_HARNESS
    return f==0?g[sedit::GeoNeed]:f<=2?g[sedit::GeoKind+f-1]:g[sedit::GeoValue+f-3];
#else
    if(f==0)return fn<NeedFn>(GA_93480)(g);
    return f<=2?fn<SlotFn>(GA_2AD340)(g,static_cast<int>(f-1)):fn<SlotFn>(GA_2AD3E0)(g,static_cast<int>(f-3));
#endif
}
static unsigned plain_offset(unsigned f) {return f==0?sedit::GeoNeed:f<=2?sedit::GeoKind+f-1:sedit::GeoValue+f-3;}
static void reset() {for(Original &o:originals)o.have=false;}   // a new world (new game / load, after fixdefs put the bytes back)
static const Original *original(const sedit::World &w,unsigned id) {
    if(id<1 || id>sedit::MaxGeo)return nullptr;
    Original &o=originals[id];
    if(!o.have) {
        uint8_t *g=sedit::geo_at(w,id);if(!g)return nullptr;
        memcpy(o.name,g+sedit::GeoName,sizeof(o.name));memcpy(o.desc,g+sedit::GeoDesc,sizeof(o.desc));
        o.icon=g[sedit::GeoIcon];o.need=static_cast<uint8_t>(read(g,0));
        for(unsigned k=0;k<2;++k) {o.kind[k]=static_cast<uint8_t>(read(g,1+k));o.value[k]=static_cast<uint8_t>(read(g,3+k));}
        o.have=true;
    }
    return &o;
}
static void snapshot_all(const sedit::World &w) {for(unsigned id=1;id<=sedit::MaxGeo;++id)original(w,id);}
static unsigned logged;
static bool write_field(uint8_t *g,unsigned f,unsigned v) {
    const unsigned at=plain_offset(f);
    const uint8_t old_plain=g[at];
    uint8_t *code=nullptr;uint8_t old_code=0;
    if(uint8_t *c=codes(g)) {code=c+f*4;old_code=*code;}   // entries: 0 need, 1/2 kinds, 3/4 values = the field number
    g[at]=static_cast<uint8_t>(v);
    bool ok=read(g,f)==v;unsigned tried=0;
    for(unsigned b=0;!ok && code && b<256;++b) {*code=static_cast<uint8_t>(b);++tried;ok=read(g,f)==v;}
    if(!ok) {g[at]=old_plain;if(code)*code=old_code;return false;}
    return true;
}
static void refresh_desc(const sedit::World &w,unsigned id) {
    uint8_t *g=sedit::geo_at(w,id);const Original *o=original(w,id);if(!g || !o)return;
    bool same=memcmp(g+sedit::GeoName,o->name,sizeof(o->name))==0 && g[sedit::GeoIcon]==o->icon && read(g,0)==o->need;
    for(unsigned k=0;k<2;++k)same=same && read(g,1+k)==o->kind[k] && read(g,3+k)==o->value[k];
    if(same) {memcpy(g+sedit::GeoDesc,o->desc,sizeof(o->desc));return;}
    const std::wstring s=sedit::names::geo_description(read(g,1),static_cast<int>(read(g,3)),read(g,2),static_cast<int>(read(g,4)),sedit::GeoDescChars);
    for(unsigned i=0;i<=sedit::GeoDescChars;++i)sedit::field<uint16_t>(g,sedit::GeoDesc+i*2)=i<s.size()?static_cast<uint16_t>(s[i]):0;
}
static bool write(const sedit::World &w,const sedit::Op &o) {
    uint8_t *g=sedit::geo_at(w,o.a);if(!g || !sedit::op_valid(o))return false;
    snapshot_all(w);   // before the first change of this world
    bool ok=true;
    if(o.b==sedit::GeoFieldLook) {   // name and icon only: the UI sends the source's four effect fields as their own ops (replay order safe)
        const Original *src=original(w,o.c);if(!src)return false;
        memcpy(g+sedit::GeoName,src->name,sizeof(src->name));g[sedit::GeoIcon]=src->icon;
    } else ok=write_field(g,o.b,o.c);
    if(!ok) {editor_log("scenario_editor_geo_refused",o.a|(o.b<<16),o.c&0xFF);return false;}
    refresh_desc(w,o.a);
    if(logged<8) {++logged;editor_log("scenario_editor_geo",o.a|(o.b<<16),(o.c&0xFF)|(codes(g)?(1u<<16):0u));}
    return true;
}
}
// ---- v12 관직 수치 (PostSet; user 2026-12-04 「관직 수치」, 2026-12-05 「제안한 순서대로 진행」): 지휘병사 and 통솔·무력·지력·정치 of a
// post. The record keeps them in an encoded vector (+0x40/+0x48, 20 B = 5 entries of 4 B) read by 93590 (entry 0, u16) and
// 1EF620(post, i) (entry i+1, byte); without the vector the plain +0x34 / +0x38+i. As for 지역이점 (geo::write_field) the plain value is
// written and the entry is searched until the original getter returns the new value; no match = refused, the old bytes kept. Common
// data: fixdefs keeps the plain bytes and the vector (PostCodes, put back only while the post still owns that buffer).
namespace postdefs {
using TroopsFn=uint16_t(__fastcall *)(Obj);
using StatFn=uint8_t(__fastcall *)(Obj,int);
static uint8_t *codes(uint8_t *e) {
    uint8_t *begin=*reinterpret_cast<uint8_t **>(e+sedit::PostCodes),*end=*reinterpret_cast<uint8_t **>(e+sedit::PostCodes+8);
    return begin && end>begin && ((end-begin)&~3ll)==0x14?begin:nullptr;
}
static unsigned read(uint8_t *e,unsigned f) {   // what the game uses
    if(!e || f>=sedit::PostFields)return 0;
    if(f==sedit::PostFieldSalary)return e[sedit::PostSalary];   // local403 봉록: plain only
#ifdef SEDIT_HARNESS
    return f==sedit::PostFieldTroops?sedit::field<uint16_t>(e,sedit::PostTroops):e[sedit::PostStats+f-1];
#else
    if(f==sedit::PostFieldTroops)return fn<TroopsFn>(GA_93590)(e);
    return fn<StatFn>(GA_1EF620)(e,static_cast<int>(f-1));
#endif
}
static unsigned logged;
static bool write(const sedit::World &w,const sedit::Op &o) {
    if(!sedit::op_valid(o))return false;
    uint8_t *e=sedit::entry(w,sedit::PostTable,o.a);if(!e)return false;
    if(read(e,o.b)==o.c)return true;
    if(o.b==sedit::PostFieldSalary) {e[sedit::PostSalary]=static_cast<uint8_t>(o.c);return true;}   // local403 봉록 (plain byte)
    const bool troops=o.b==sedit::PostFieldTroops;
    const unsigned at=troops?sedit::PostTroops:sedit::PostStats+o.b-1,width=troops?2u:1u;
    uint8_t old_plain[2]={e[at],width==2?e[at+1]:uint8_t(0)};
    uint8_t *code=nullptr;uint8_t old_code[2]={};
    if(uint8_t *c=codes(e)) {code=c+o.b*4;memcpy(old_code,code,width);}
    if(troops)sedit::field<uint16_t>(e,at)=static_cast<uint16_t>(o.c);else e[at]=static_cast<uint8_t>(o.c);
    bool ok=read(e,o.b)==o.c;
    const unsigned span=width==2?65536u:256u;
    for(unsigned v=0;!ok && code && v<span;++v) {
        code[0]=static_cast<uint8_t>(v);if(width==2)code[1]=static_cast<uint8_t>(v>>8);
        ok=read(e,o.b)==o.c;
    }
    if(!ok) {
        memcpy(e+at,old_plain,width);if(code)memcpy(code,old_code,width);
        editor_log("scenario_editor_post_refused",o.a|(o.b<<16),o.c);return false;
    }
    if(logged<12) {++logged;editor_log("scenario_editor_post_value",o.a|(o.b<<16),o.c|(code?(1u<<20):0u));}
    return true;
}
}
// ---- v8 교역 특전 (PK foreign techs, sedit::perk_cell; user 2026-12-03 「그냥 특전 수치만 바꾸면돼」, 「이 편집 시나리오 세이브에만 적용」):
// one global i32 each in the EXE .data that the game only reads (18 RIP-relative read sites, San14Library structs.md 3.14). Common data like
// the definitions (fixdefs, Plain): written after every load of an edited game, the original put back for any other game. A cell whose
// address is not resolved or whose page is not writable is never written (the 교역 tab says so); the rest of the editor stays.
namespace perks {
static const unsigned ids[sedit::PerkCells]={GA_1A4D21C,GA_1A4D228,GA_1A4BB80,GA_1A4BB8C,GA_1A4BB98,GA_1A4BC54,GA_1A4AC38,GA_1A4BC60,GA_1A4BBA4,
    GA_1A4BC6C,GA_1A4CA3C,GA_1A4CA48};   // v12: + 수리 비용, 수리량 계수
static int32_t *cell(unsigned i) {
    if(i>=sedit::PerkCells)return nullptr;
#ifdef SEDIT_HARNESS
    static int32_t fake[sedit::PerkCells];static bool init;
    if(!init) {for(unsigned k=0;k<sedit::PerkCells;++k)fake[k]=static_cast<int32_t>(sedit::perk_cell(k).original);init=true;}
    return &fake[i];
#else
    if(!image)return nullptr;
    const auto at=GA(ids[i]);if(!at)return nullptr;
    return reinterpret_cast<int32_t *>(image+at);
#endif
}
static int ready=-1;   // -1 not checked, 0 no, 1 yes (all ten resolved, 4-byte aligned, on a writable page)
static bool available() {
#ifdef SEDIT_HARNESS
    return true;
#else
    if(ready<0) {
        ready=1;
        for(unsigned i=0;i<sedit::PerkCells && ready;++i) {
            int32_t *c=cell(i);MEMORY_BASIC_INFORMATION mbi{};
            if(!c || (reinterpret_cast<uintptr_t>(c)&3) || !VirtualQuery(c,&mbi,sizeof(mbi)) ||
               !(mbi.Protect&(PAGE_READWRITE|PAGE_WRITECOPY|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY)))ready=0;
        }
        editor_log("scenario_editor_perk_ready",static_cast<unsigned>(ready),0);
    }
    return ready==1;
#endif
}
static uint32_t originals[sedit::PerkCells];
static bool have;
static void reset() {have=false;}   // fixdefs put the bytes back: the image holds the originals again
static void snapshot() {
    if(have || !available())return;
    for(unsigned i=0;i<sedit::PerkCells;++i)originals[i]=static_cast<uint32_t>(*cell(i));
    have=true;
}
static uint32_t read(unsigned i) {return available() && i<sedit::PerkCells?static_cast<uint32_t>(*cell(i)):0u;}
static uint32_t original(unsigned i) {snapshot();return i<sedit::PerkCells?(have?originals[i]:sedit::perk_cell(i).original):0u;}
static unsigned logged;
static bool write(const sedit::Op &o) {
    if(!sedit::op_valid(o) || !available())return false;
    snapshot();   // before the first change of this world
    *cell(o.a)=static_cast<int32_t>(o.c);
    if(logged<12) {++logged;editor_log("scenario_editor_perk",o.a,o.c);}
    return true;
}
}
// ---- v9 colour slots (user 2026-12-04 「세력색은 내가 그 RGB값? 뭐그런걸로 입력해서 설정할 수 없나 기존 세력색말고도 자유롭게」): the
// original UI colour table (32E4A0 reads it, 62 u32, GA_1A29590) and map colour table (32EED0, GA_1A29690) in the EXE .data, which the game
// only reads (32E4A0 / 32EED0 put the low three bytes through the gamma table 2780F70 and keep the top byte). A table is used only when its
// entry 60 is white (FFFFFFFF) and entry 0 is opaque in one byte order: RRGGBBAA (low byte FF) or AARRGGBB (top byte FF); the first check
// logs what it saw. Common data like the perks (fixdefs, Plain): written after every load of an edited game, the original put back for any
// other. The map shows a slot through the scene palette 18D8C0 fills per force, so the DLL runs that refresh after a colour change.
namespace palette {
enum Format:int {Unchecked=-1,Unusable=0,Rgba=1,Argb=2};
static uint32_t *table(bool map) {
#ifdef SEDIT_HARNESS
    static uint32_t fake[2][64];static bool init;
    if(!init) {for(unsigned k=0;k<2;++k) {for(unsigned i=0;i<60;++i)fake[k][i]=0xFF|((i*4u)<<24);fake[k][60]=0xFFFFFFFFu;fake[k][61]=0;}init=true;}
    return fake[map?1:0];
#else
    if(!image)return nullptr;
    const auto at=GA(map?GA_1A29690:GA_1A29590);if(!at)return nullptr;
    return reinterpret_cast<uint32_t *>(image+at);
#endif
}
static int format[2]={Unchecked,Unchecked};
static int check(bool map) {
    int &f=format[map?1:0];
    if(f!=Unchecked)return f;
    f=Unusable;
    uint32_t *t=table(map);MEMORY_BASIC_INFORMATION mbi{};
    if(t && !(reinterpret_cast<uintptr_t>(t)&3) && VirtualQuery(t,&mbi,sizeof(mbi)) &&
       (mbi.Protect&(PAGE_READWRITE|PAGE_WRITECOPY|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY)) && t[60]==0xFFFFFFFFu) {
        const uint32_t e=t[0];
        if((e&0xFFu)==0xFFu && (e>>24)!=0xFFu)f=Rgba;
        else if((e>>24)==0xFFu && (e&0xFFu)!=0xFFu)f=Argb;
    }
    editor_log("scenario_editor_palette_ready",static_cast<unsigned>(f)|(map?0x10u:0u),t?t[0]:0u);
    return f;
}
static bool available() {return check(false)>Unusable;}   // the UI table decides; the map table follows when it is usable too
static uint32_t rgb_of(bool map,uint32_t v) {return format[map?1:0]==Rgba?v>>8:v&0xFFFFFFu;}
static uint32_t pack(bool map,uint32_t rgb,uint32_t old) {return format[map?1:0]==Rgba?((rgb&0xFFFFFFu)<<8)|(old&0xFFu):(old&0xFF000000u)|(rgb&0xFFFFFFu);}
static uint32_t read(unsigned slot) {return available() && slot<sedit::ColorSlots?rgb_of(false,table(false)[slot]):0u;}
static uint32_t originals[2][sedit::ColorSlots];
static bool have;
static void reset() {have=false;}   // fixdefs put the bytes back
static void snapshot() {
    if(have || !available())return;
    for(unsigned k=0;k<2;++k)if(check(k!=0)>Unusable)memcpy(originals[k],table(k!=0),sizeof(originals[k]));
    have=true;
}
static uint32_t original(unsigned slot) {snapshot();return have && slot<sedit::ColorSlots?rgb_of(false,originals[0][slot]):read(slot);}
static unsigned logged;
static bool write(const sedit::Op &o) {
    if(!sedit::op_valid(o) || !available())return false;
    snapshot();
    for(unsigned k=0;k<2;++k)if(check(k!=0)>Unusable) {uint32_t &v=table(k!=0)[o.a];v=pack(k!=0,o.c,v);}
    if(logged<12) {++logged;editor_log("scenario_editor_palette",o.a|(check(true)>Unusable?0x100u:0u),o.c);}
    return true;
}
}
// ---- v9 caps (user 2026-12-04 「소규모 중규모 대규모 거대규모 최대병사랑 최대금 군량」; San14Library rules_domestic.md): the cap function
// 269760(base, &gold, &food, &troops, &durability) has four callers (22E170 내구, 22FEE0 군량, 22FF50 금, 22FFC0 병사), all CALL sites
// hooked under an own owner (all or none; a refusal leaves the editor up with the original caps). After the original, a set cell
// replaces its output: city gold / food / troops and every 본거지 output are plain constants there; a city's durability is the force
// effect 0x20 + 2,000 + (size − 1) × 1,000 (then the 0x27 % and the 9999 clamp), so the base part is replaced by a difference; a gate's
// troops are 50,000 + 27D56EC + the force effect 0x38, so its base part likewise. Those two need the live constants (GA data ids); without
// them their cells are refused. Only while an edited game holds cap ops (load level; the flag drops at every new game / load first).
// s68 (refactor1214-48): the four CALLs are hooked at the first cap op of the run, not when the editor starts. sam14's 이민족 모드 compares
// the first 32 bytes of 22FF50 and 22FFC0 once, some seconds after the start, and gives up its own soldier cap of the tribe castles when
// our CALL stands there; it then replaces a vtable slot that leads to 22FFC0, so a later hook of ours inside works together with it (for
// a tribe castle its number is the last word). The sites are unchanged, and a game without cap ops has no hook here at all.
namespace limits {
static const char *const LimitOwner="scenario_editor_limits";
using CapFn=void(__fastcall *)(Obj,int *,int *,int *,unsigned *);
static CapFn next_cap[4];
static int handles[4];
static volatile LONG active;
static int32_t value[sedit::CapClasses+1][sedit::CapFields];
static uint8_t has[sedit::CapClasses+1][sedit::CapFields];
static const int32_t *constant(unsigned id) {
#ifdef SEDIT_HARNESS
    (void)id;static const int32_t zero=0;return &zero;
#else
    if(!image)return nullptr;const auto at=GA(id);return at?reinterpret_cast<const int32_t *>(image+at):nullptr;
#endif
}
static bool constants() {return constant(GA_1A4D268) && constant(GA_27D56EC) && constant(GA_1A4D2A0) && constant(GA_1A4D2AC);}
static bool hooked() {
#ifdef SEDIT_HARNESS
    return true;
#else
    if(!layout)return false;
    for(int h:handles) {if(h<=0)return false;const int s=layout->hook_state(h);if(s!=LAYOUT_STATE_INSTALLED && s!=LAYOUT_STATE_CHAINED)return false;}
    return true;
#endif
}
static bool cell_ok(unsigned cls,unsigned f) {   // the cells whose difference needs the live constants
    return sedit::cap_cell_on(cls,f) && hooked() && ((cls!=sedit::CapClassGate && !(f==sedit::CapDurability && cls<=sedit::CitySizeMax)) || constants());
}
static void reset() {InterlockedExchange(&active,0);memset(has,0,sizeof(has));memset(value,0,sizeof(value));}
static void clear(unsigned cls,unsigned f) {if(cls<=sedit::CapClasses && f<sedit::CapFields)has[cls][f]=0;}   // undo of a first cap op
static uint32_t read(unsigned cls,unsigned f) {return sedit::cap_cell_on(cls,f) && has[cls][f]?static_cast<uint32_t>(value[cls][f]):sedit::cap_original(cls,f);}
static unsigned logged;
static bool asked;   // the hooks were registered (the writers hold the edit lock)
static void install();
static bool write(const sedit::Op &o) {
    if(!sedit::op_valid(o) || !sedit::cap_cell_on(o.a,o.b))return false;
    install();
    if(!cell_ok(o.a,o.b))return false;
    value[o.a][o.b]=static_cast<int32_t>(o.c);has[o.a][o.b]=1;
    InterlockedExchange(&active,1);   // after the value (AI threads read it)
    if(logged<12) {++logged;editor_log("scenario_editor_cap",o.a|(o.b<<8),o.c);}
    return true;
}
static volatile LONG adjusted;
static void adjust(Obj base,int *gold,int *food,int *troops,unsigned *dur) {
    if(!base || !gold || !food || !troops || !dur || !valid_object(base))return;
    const unsigned no=sedit::field<uint16_t>(base,0x4E);
    if(no<sedit::FirstGate) {
        const bool tribe=fn<int(__fastcall *)(Obj)>(GA_234950)(base)!=0;
        const unsigned size=sedit::field<uint8_t>(base,0xB8),cls=tribe?sedit::CapClassTribe:size;
        if(cls<1 || cls>sedit::CapClassTribe)return;
        const uint8_t *h=has[cls];const int32_t *v=value[cls];
        if(h[sedit::CapGold])*gold=v[sedit::CapGold];
        if(h[sedit::CapFood])*food=v[sedit::CapFood];
        if(h[sedit::CapTroops])*troops=v[sedit::CapTroops];
        if(h[sedit::CapDurability]) {
            long long d=v[sedit::CapDurability];
            if(!tribe) {
                const int32_t *c2a0=constant(GA_1A4D2A0),*c2ac=constant(GA_1A4D2AC);if(!c2a0 || !c2ac)return;
                d=static_cast<long long>(*dur)+d-(*c2a0+static_cast<long long>(size-1)**c2ac);
            }
            *dur=static_cast<unsigned>(std::max(1ll,std::min<long long>(sedit::DurabilityCapMax,d)));
        }
    } else if(has[sedit::CapClassGate][sedit::CapTroops]) {
        const int32_t *c268=constant(GA_1A4D268),*c56ec=constant(GA_27D56EC);if(!c268 || !c56ec)return;
        const long long t=static_cast<long long>(*troops)-*c268-*c56ec+value[sedit::CapClassGate][sedit::CapTroops];
        *troops=static_cast<int>(std::max(1ll,std::min(999999ll,t)));
    }
    const LONG n=InterlockedIncrement(&adjusted);
    if(n<=4 || (n&0xFFFF)==0)editor_log("scenario_editor_cap_used",no|(static_cast<unsigned>(n)<<8),static_cast<unsigned>(*troops));
}
template<int K> static void __fastcall hook(Obj base,int *gold,int *food,int *troops,unsigned *dur) {
    next_cap[K](base,gold,food,troops,dur);
    if(InterlockedCompareExchange(&active,0,0))adjust(base,gold,food,troops,dur);
}
static void install() {
    if(asked || !layout || !GA(GA_269760) || !GA(GA_234950))return;
    asked=true;
    static const unsigned sites[4]={GA_22E18D,GA_22FEFD,GA_22FF6D,GA_22FFDD};
    static void *const fns[4]={reinterpret_cast<void *>(&hook<0>),reinterpret_cast<void *>(&hook<1>),reinterpret_cast<void *>(&hook<2>),reinterpret_cast<void *>(&hook<3>)};
    for(unsigned k=0;k<4;++k) {
        if(!GA(sites[k])) {handles[k]=0;continue;}
        next_cap[k]=reinterpret_cast<CapFn>(image+GA(GA_269760));
        handles[k]=layout->hook_call(LimitOwner,GA(sites[k]),GA(GA_269760),fns[k],reinterpret_cast<void **>(&next_cap[k]),LAYOUT_CHAIN_OK|LAYOUT_ALL_OR_NONE);
    }
    unsigned bits=0;for(unsigned k=0;k<4;++k)bits|=(static_cast<unsigned>(handles[k]>0?layout->hook_state(handles[k]):7)&7u)<<(3*k);
    editor_log("scenario_editor_limits_installed",hooked()?1u:0u,bits);
}
}
// ---- v12 관직 효과 (user 2026-12-05 「관직 효과」 → 「개성은 시나리오 편집기에서 개성 리스트에서 부여할 수 있었으면해」): PostTrait ops make a
// post -> trait table; an officer holding the post reads the trait as if it sat in his first empty trait slot. Every original trait
// read goes through two functions (San14Library data_1.md, functions.md): 232030(무장, 칸) = the trait number of a slot (2320D0 builds
// the trait object list from it, 26BBE0 sums the effects through it; 62 call sites) and 2346A0(무장, 번호) = whether a slot holds that
// trait (reads +0x118 itself; 125 call sites). Both entries start with the position-independent `mov [rsp+8],rbx` (48 89 5C 24 08), so
// each gets an E9 jump (Layout hook_block, own owner: a refusal turns off only this) to a relay near the image: an absolute jump to
// the C++ hook, and a trampoline = those 5 bytes + an absolute jump back to entry + 5. traits9 patches the slot limit inside 232030
// (2320AA cmp ebx,5 -> 9) and 2346A0 (234737), away from the entries; the slot limit here is read from that byte (5 or 9).
// The empty slot is the stored +0x118 value 0 (the original also returns 0 for a slot whose trait object is dead; such a slot is
// not used for the post trait). A trait the officer already holds is not given twice. The table is reset at every new game / load.
// With the deputy mod loaded the extras start at slot 6 (sedit::extra_first_slot).
namespace posts {
static const char *const PostOwner="scenario_editor_posts";
using TraitAt=int(__fastcall *)(Obj,int);   // the original sets the whole eax and its callers compare all of it
using HasTrait=uint64_t(__fastcall *)(Obj,unsigned);
static TraitAt original_at;
static HasTrait original_has;
static uint16_t table[sedit::MaxPost+1];
// ui1210-36 명품 개성 (TreasureTrait): treasure -> trait, and the treasures that have one (a short list the hooks walk)
static uint16_t items[sedit::MaxTreasure+1],item_ids[sedit::MaxTreasure+1];
static volatile LONG item_n;
constexpr unsigned kSlots=9;   // the most trait slots (traits9)
static volatile LONG active;
static volatile LONG deputy;   // s66: SAN14_Deputy.dll is loaded (looked up when a post / treasure trait is written, not in the hooks: AI threads)
static int handles[2];
static Obj relay;
static const uint8_t kEntry[5]={0x48,0x89,0x5C,0x24,0x08};
static bool hooked() {
#ifdef SEDIT_HARNESS
    return true;
#else
    if(!layout)return false;
    for(int h:handles) {if(h<=0)return false;const int s=layout->hook_state(h);if(s!=LAYOUT_STATE_INSTALLED && s!=LAYOUT_STATE_CHAINED)return false;}
    return true;
#endif
}
static void reset() {InterlockedExchange(&active,0);InterlockedExchange(&item_n,0);memset(table,0,sizeof(table));memset(items,0,sizeof(items));}
static void clear(unsigned post) {if(post<=sedit::MaxPost)table[post]=0;}   // undo of a first PostTrait op
static uint16_t read(unsigned post) {return post<=sedit::MaxPost?table[post]:0;}
static uint16_t read_item(unsigned id) {return id>=1 && id<=sedit::MaxTreasure?items[id]:0;}
static void list_items() {   // the ids first, then the count (AI threads read the count, then the ids)
    LONG n=0;for(unsigned id=1;id<=sedit::MaxTreasure;++id)if(items[id])item_ids[n++]=static_cast<uint16_t>(id);
    InterlockedExchange(&item_n,n);
}
static void clear_item(unsigned id) {if(id>=1 && id<=sedit::MaxTreasure){items[id]=0;list_items();}}   // undo of a first TreasureTrait op
static unsigned logged;
static bool write(const sedit::Op &o) {
    if(!sedit::op_valid(o))return false;
    InterlockedExchange(&deputy,GetModuleHandleW(L"SAN14_Deputy.dll")!=nullptr?1:0);
    if(o.kind==sedit::OpKind::TreasureTrait) {
        items[o.a]=static_cast<uint16_t>(o.c);list_items();
        InterlockedExchange(&active,1);
        if(logged<12) {++logged;editor_log("scenario_editor_treasure_trait",o.a,o.c|(hooked()?1u<<16:0u)|(deputy?1u<<17:0u));}
        return hooked();
    }
    table[o.a]=static_cast<uint16_t>(o.c);
    InterlockedExchange(&active,1);   // after the value (AI threads read it)
    if(logged<12) {++logged;editor_log("scenario_editor_post_trait",o.a,o.c|(hooked()?1u<<16:0u)|(deputy?1u<<17:0u));}   // bit 17: extras from slot 6 (nine slots)
    return hooked();
}
static unsigned slot_limit() {   // traits9 (Convenience) rewrites 232030's limit 5 -> 9 at 2320AA (cmp ebx,imm8)
#ifdef SEDIT_HARNESS
    return 9;
#else
    const unsigned at=GA(GA_2320AA);
    return at && image && image[at+2]==9?9u:5u;
#endif
}
static uint16_t trait_of(Obj p) {
    const unsigned post=sedit::field<uint8_t>(p,sedit::off::PersonPost);
    return post<=sedit::MaxPost?table[post]:0;
}
// ui1210-36: the traits an officer gets from outside his slots, in slot order: the post trait, then the traits of the treasures he holds
// (state 1, owner = his number), without the ones he holds already or twice; each takes the next stored-0 slot below the limit.
static unsigned extras(Obj p,uint16_t out[kSlots]) {
    const uint16_t *s=reinterpret_cast<const uint16_t *>(p+0x118);const unsigned limit=slot_limit();unsigned n=0,room=0;
    for(unsigned k=0;k<limit;++k)if(!s[k])++room;
    auto add=[&](uint16_t t) {
        if(!t || n>=room)return;
        for(unsigned k=0;k<limit;++k)if(s[k]==t)return;
        for(unsigned k=0;k<n;++k)if(out[k]==t)return;
        out[n++]=t;
    };
    add(trait_of(p));
    const LONG count=InterlockedCompareExchange(&item_n,0,0);
    if(count>0 && n<room) {
        const sedit::World w=game_world();
        const uint16_t me=sedit::field<uint16_t>(p,sedit::off::PersonNumber);
        for(LONG i=0;w.root && i<count && n<room;++i) {
            const unsigned id=item_ids[i];uint8_t *t=sedit::treasure_at(w,id);
            if(t && sedit::field<uint8_t>(t,sedit::off::TreasureState)==1 && sedit::field<uint16_t>(t,sedit::off::TreasureOwner)==me)add(items[id]);
        }
    }
    return n;
}
static int __fastcall hook_at(Obj p,int slot) {
    const int r=original_at(p,slot);
    if(r || !p || slot<0 || !InterlockedCompareExchange(&active,0,0))return r;
    uint16_t ex[kSlots];const unsigned n=extras(p,ex);
    const unsigned limit=slot_limit();
    return sedit::extra_trait_at(reinterpret_cast<const uint16_t *>(p+0x118),limit,
                                 sedit::extra_first_slot(limit,InterlockedCompareExchange(&deputy,0,0)!=0),ex,n,slot);
}
static uint64_t __fastcall hook_has(Obj p,unsigned t) {
    const uint64_t r=original_has(p,t);
    if(r || !p || !t || !InterlockedCompareExchange(&active,0,0))return r;
    uint16_t ex[kSlots];const unsigned n=extras(p,ex);
    for(unsigned k=0;k<n;++k)if(ex[k]==t)return 1u;
    return 0u;
}
#ifndef SEDIT_HARNESS
static void absolute_jump(Obj at,const void *to) {
    at[0]=0xFF;at[1]=0x25;memset(at+2,0,4);const uint64_t a=reinterpret_cast<uint64_t>(to);memcpy(at+6,&a,8);
}
static Obj allocate_near() {   // the E9 at the entries needs the relay within +-2 GB of the image
    const uintptr_t base=reinterpret_cast<uintptr_t>(image);
    for(uintptr_t offset=uintptr_t(3)<<24;offset<uintptr_t(7)<<28;offset+=uintptr_t(1)<<16) {
        if(Obj r=static_cast<Obj>(VirtualAlloc(reinterpret_cast<void *>((base+offset)&~uintptr_t(0xFFFF)),4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE)))return r;
    }
    return nullptr;
}
#endif
static void install() {
#ifndef SEDIT_HARNESS
    const unsigned at=GA(GA_232030),has=GA(GA_2346A0);
    if(!layout || !at || !has || !GA(GA_2320AA) || memcmp(image+at,kEntry,5) || memcmp(image+has,kEntry,5))return;
    relay=allocate_near();if(!relay)return;
    absolute_jump(relay,reinterpret_cast<void *>(&hook_at));
    memcpy(relay+32,kEntry,5);absolute_jump(relay+37,image+at+5);
    absolute_jump(relay+64,reinterpret_cast<void *>(&hook_has));
    memcpy(relay+96,kEntry,5);absolute_jump(relay+101,image+has+5);
    DWORD old=0;VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old);FlushInstructionCache(GetCurrentProcess(),relay,4096);
    original_at=reinterpret_cast<TraitAt>(relay+32);original_has=reinterpret_cast<HasTrait>(relay+96);
    handles[0]=layout->hook_block(PostOwner,at,kEntry,5,relay,LAYOUT_ALL_OR_NONE);
    handles[1]=layout->hook_block(PostOwner,has,kEntry,5,relay+64,LAYOUT_ALL_OR_NONE);
    editor_log("scenario_editor_posts_install",(handles[0]>0?1u:0u)|(handles[1]>0?2u:0u),slot_limit());
#endif
}
}
// ---- ui1210-44 관직 개성 열 (user 2026-12-10 「사진3에 공로랭크 대신 관직 개성 보여주게 해야돼 원작 관직창에서」): the original 관직 screen
// (CStrategyPostLayout, layout 06_09_05_kanshoku, init 6FCF80) builds its list with CCmnInfoList<CPostData> vtable 1448818 slot 60
// (+0x1E0) = 6E6BA0(list, x, y, h, ..., param_9 tab table 1A69B60, param_10 column table 1A696E0, ...), the same generic list init as
// the officer list (2C1360; traits9 extends that one). The column table is 0x60 per column (traits9: +0 number, +0x18 text getter of
// the row object, +0x20 kind, +0x28 sort key getter (out, row), +0x30/+0x38 comparators, +0x48 header string number); 1A696E0 has 11
// columns 0..10 + an end row, and its one tab lists them as [0 이름, 1 현관직, 2 신관직, 3 충성, 10 공로랭크, 4 지휘, 5 봉록, 6..9 통무지정].
// Column 10 (header 0x822) shows the holder's merit rank (7799D0 -> +0x1BC). While any post has a trait, this list gets a copy of the
// table whose column 10 reads the post's trait (header 0x23D = 「개성」, the officer list's trait tab) and sorts by the trait number.
// Rows are the post objects (7799D0 / 715480 read the holder through 6DE3D0 / 6DE480(post)); the original column 10 sort key 7151C0
// reads the post as if it were an officer (+0x1BC), so that column never sorted by rank. 6FCF80 calls the init virtually (vt[0x3C]).
// No post trait / the table looks different / the editor DLL absent = the original table and column.
namespace post_list {
#ifndef SEDIT_HARNESS
static bool any_post() {for(unsigned k=1;k<=sedit::MaxPost;++k)if(posts::read(k))return true;return false;}
static const char *const ListOwner="scenario_editor_post_list";
constexpr unsigned kCols=11,kRec=0x60,kMerit=10,kMeritHeader=0x822,kTraitHeader=0x23D;
static uint8_t copy[(kCols+1)*kRec];
static bool built,refused;
using Init=uint64_t(__fastcall *)(Obj,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t);
static Init next;
static int handle;
static unsigned post_number(Obj post) {
    const sedit::World w=game_world();
    if(!post || !w.root)return 0;
    for(unsigned id=1;id<=sedit::MaxPost;++id)if(sedit::entry(w,sedit::PostTable,id)==post)return id;
    return 0;
}
static wchar_t names[sedit::MaxTrait+1][6];   // one lasting copy per trait (the list may keep the pointer, as column 0's post+0x10)
static unsigned row_logged;
static const wchar_t *__fastcall trait_text(Obj post) {   // column 10's text: the post's trait name, else the original 「－」 (string 0x353)
    const unsigned id=post_number(post),t=posts::read(id);
    const sedit::World w=game_world();
    if(!id && post && valid_object(post) && !row_logged) {   // a live row that is not a post table entry: the column would stay 「－」
        row_logged=1;Obj first=w.root?sedit::entry(w,sedit::PostTable,1):nullptr;
        editor_log("scenario_editor_post_list_row",static_cast<unsigned>(reinterpret_cast<uintptr_t>(post)),static_cast<unsigned>(reinterpret_cast<uintptr_t>(first)));
    }
    if(uint8_t *e=t && t<=sedit::MaxTrait && w.root?sedit::trait_at(w,t):nullptr) {   // name = u16[6] at +0x10 (5 letters + 0)
        const wchar_t *n=reinterpret_cast<const wchar_t *>(e+0x10);
        for(unsigned k=0;k<5;++k)names[t][k]=n[k];
        names[t][5]=0;
        return names[t];
    }
    return fn<const wchar_t *(__fastcall *)(unsigned)>(GA_30F010)(0x353);
}
static uint32_t *__fastcall trait_key(uint32_t *out,Obj post) {out[0]=0;out[2]=posts::read(post_number(post));return out;}   // kind 0 = int at +8 (7151C0)
static bool build() {
    if(built || refused)return built;
    const uint8_t *t=image+GA(GA_1A696E0);
    auto q=[&](unsigned row,unsigned off) {uint64_t v;memcpy(&v,t+row*kRec+off,8);return v;};
    for(unsigned k=0;k<kCols;++k)if(q(k,0)!=k) {refused=true;editor_log("scenario_editor_post_list_skip",1,k);return false;}
    if(static_cast<uint32_t>(q(kMerit,0x48))!=kMeritHeader || static_cast<uint32_t>(q(kCols,0x48))!=0xFFFFFFFFu) {
        refused=true;editor_log("scenario_editor_post_list_skip",2,static_cast<unsigned>(q(kMerit,0x48)));return false;
    }
    memcpy(copy,t,sizeof(copy));
    uint8_t *r=copy+kMerit*kRec;
    void *const text=reinterpret_cast<void *>(&trait_text),*const key=reinterpret_cast<void *>(&trait_key);
    memcpy(r+0x18,&text,8);memcpy(r+0x28,&key,8);
    // +0x20 kind 0 and +0x30/+0x38 none stay as the original column 10 has them (a kind-0 column sorts by the +0x28 key)
    const uint32_t header=kTraitHeader;memcpy(r+0x48,&header,4);
    built=true;return true;
}
static unsigned logged;
static uint64_t __fastcall init(Obj list,uint64_t a2,uint64_t a3,uint64_t a4,uint64_t a5,uint64_t a6,uint64_t a7,uint64_t a8,uint64_t a9,
    uint64_t columns,uint64_t a11,uint64_t a12,uint64_t a13) {
    if(columns==reinterpret_cast<uint64_t>(image+GA(GA_1A696E0)) && posts::hooked() && any_post() && build()) {   // the trait works only with the hooks
        columns=reinterpret_cast<uint64_t>(copy);
        if(logged<8){++logged;editor_log("scenario_editor_post_list_trait",1,0);}
    }
    return next(list,a2,a3,a4,a5,a6,a7,a8,a9,columns,a11,a12,a13);
}
static void install() {
    if(!layout || !GA(GA_14489F8) || !GA(GA_6E6BA0) || !GA(GA_1A696E0) || !GA(GA_30F010))return;
    next=reinterpret_cast<Init>(image+GA(GA_6E6BA0));
    handle=layout->hook_vtable(ListOwner,GA(GA_14489F8),GA(GA_6E6BA0),reinterpret_cast<void *>(&init),reinterpret_cast<void **>(&next),
        LAYOUT_CHAIN_OK|LAYOUT_ALL_OR_NONE);
    editor_log("scenario_editor_post_list_install",handle>0?1u:0u,0);
}
#else
static void install() {}
#endif
}
// ---- v9 gate caps (BaseFieldSet field 7, gate +0x46): whether the save keeps the byte is not known yet (San14Library: 23FD60 streams the
// gate into obj +0x10), so the last op of each gate is compared at the first player screen of an edited game and after loading an edited
// save; a differing gate is written again and logged (a = ops | differing << 16).
static void gate_caps_check(const sedit::EditSet &set,unsigned stage) {
    sedit::World w=game_world();
    std::vector<uint32_t> last(sedit::MaxBase+1,0);
    for(const sedit::Op &o:set.ops)if(o.kind==sedit::OpKind::BaseFieldSet && o.b==sedit::BaseFieldGateCap && o.a<=sedit::MaxBase)last[o.a]=o.c;
    unsigned ops=0,differ=0;
    for(unsigned b=sedit::FirstGate;b<=sedit::MaxBase;++b) {
        if(!last[b])continue;++ops;
        if(sedit::read_base_field(w,b,sedit::BaseFieldGateCap)!=last[b]) {++differ;sedit::apply_base_field(w,sedit::Op{sedit::OpKind::BaseFieldSet,b,sedit::BaseFieldGateCap,last[b]});}
    }
    if(ops)editor_log("scenario_editor_gate_cap_check",ops|(differ<<16),stage);
}
// ---- v5 common-data definitions (tactics, trait 자기 부대 포함): not in the scenario / save, so they are written again after every load
// of an edited game and the originals are put back for any other game (user 2026-12-02 결정 2 「편집한 시나리오와 그 세이브파일에서만」).
// The first write of a range keeps its original bytes; an encoded vector range is put back only while the tactic still owns that buffer.
// v6: formation stats (plain bytes + vector) and the area adjacency lists (+0x56 slots, +0x66 mask) of the areas the cell moves changed,
// put back only while the area table still holds that area object.
namespace fixdefs {
enum Kind:unsigned {Plain=0,TacticCodes,FormationCodes,AreaLinks,GeoCodes,AreaPlain,PostCodes};   // v12 PostCodes: 관직 수치 vector   // v9 AreaPlain: 건설 상한 (owner = the area object)
struct Saved {uint8_t *owner,*at;std::vector<uint8_t> bytes;Kind kind;unsigned id;};
static std::vector<Saved> saved;
static void note(uint8_t *owner,uint8_t *at,unsigned len,Kind kind,unsigned id=0) {
    for(const Saved &s:saved)if(s.at==at)return;
    saved.push_back({owner,at,std::vector<uint8_t>(at,at+len),kind,id});
}
static void note_op(const sedit::World &w,const sedit::Op &o) {
    if(o.kind==sedit::OpKind::TacticDef) {
        uint8_t *t=sedit::tactic_at(w,o.a);if(!t)return;
        note(t,t+sedit::off::TacticKind,sedit::off::TacticCodes-sedit::off::TacticKind,Plain);
        if(uint8_t *c=tactics::codes(t))note(t,c,0x28,TacticCodes);
    } else if(o.kind==sedit::OpKind::FormationDef) {
        uint8_t *f=sedit::formation_at(w,o.a);if(!f)return;
        const unsigned first=sedit::formation_field(0).offset,last=sedit::formation_field(sedit::FormationFields-1).offset;
        note(f,f+first,last+1-first,Plain);
        if(uint8_t *c=formations::codes(f))note(f,c,0x20,FormationCodes);
    } else if(o.kind==sedit::OpKind::TraitDef && o.b==sedit::TraitFieldSelf) {
        if(uint8_t *t=sedit::trait_at(w,o.a))note(t,t+sedit::off::TraitSelf,2,Plain);
    } else if(o.kind==sedit::OpKind::GeoDef) {   // v7: name .. values (+0x10..+0x99) and the encoded vector
        uint8_t *g=sedit::geo_at(w,o.a);if(!g)return;
        note(g,g+sedit::GeoName,0x9A-sedit::GeoName,Plain);
        if(uint8_t *c=geo::codes(g))note(g,c,0x14,GeoCodes);
    } else if(o.kind==sedit::OpKind::PerkDef) {   // v8: the i32 in the EXE .data
        if(perks::available())if(int32_t *c=perks::cell(o.a))note(nullptr,reinterpret_cast<uint8_t *>(c),4,Plain);
    } else if(o.kind==sedit::OpKind::PaletteDef) {   // v9: the slot in both colour tables
        if(palette::available() && o.a<sedit::ColorSlots)
            for(unsigned k=0;k<2;++k)if(palette::check(k!=0)>palette::Unusable)note(nullptr,reinterpret_cast<uint8_t *>(palette::table(k!=0)+o.a),4,Plain);
    } else if(o.kind==sedit::OpKind::PostSet) {   // v12: 지휘병사 + stats (+0x34..+0x3C) and the encoded vector
        if(uint8_t *e=sedit::entry(w,sedit::PostTable,o.a)) {note(e,e+sedit::PostTroops,sedit::PostStats+4-sedit::PostTroops,Plain);if(uint8_t *c=postdefs::codes(e))note(e,c,0x14,PostCodes);}
    } else if(o.kind==sedit::OpKind::AreaFieldSet && sedit::area_field_info(o.b).common) {   // v9 건설 상한, v12 상업·농업·병영 기준
        const sedit::AreaFieldInfo i=sedit::area_field_info(o.b);
        if(uint8_t *ar=sedit::area_at(w,o.a))note(ar,ar+i.offset,i.width,AreaPlain,o.a);
    }
}
static bool write_op(const sedit::World &w,const sedit::Op &o) {
    note_op(w,o);
    if(o.kind==sedit::OpKind::TacticDef)return tactics::write(w,o);
    if(o.kind==sedit::OpKind::FormationDef)return formations::write(w,o);
    if(o.kind==sedit::OpKind::GeoDef)return geo::write(w,o);
    if(o.kind==sedit::OpKind::PerkDef)return perks::write(o);
    if(o.kind==sedit::OpKind::PaletteDef)return palette::write(o);
    if(o.kind==sedit::OpKind::CapDef)return limits::write(o);   // no bytes to put back: limits::reset at every new game / load
    if(o.kind==sedit::OpKind::PostTrait || o.kind==sedit::OpKind::TreasureTrait)return posts::write(o);   // ui1210-36: + 명품 개성
    if(o.kind==sedit::OpKind::PostSet)return postdefs::write(w,o);   // v12   // v12: a table, posts::reset at every new game / load
    if(o.kind==sedit::OpKind::AreaFieldSet)return sedit::area_field_info(o.b).common && sedit::apply_area_field(w,o);
    return sedit::apply_trait_def(w,o);
}
static bool still_owned(const Saved &s) {
    if(s.kind==TacticCodes)return tactics::codes(s.owner)==s.at;
    if(s.kind==FormationCodes)return formations::codes(s.owner)==s.at;
    if(s.kind==GeoCodes)return geo::codes(s.owner)==s.at;
    if(s.kind==PostCodes)return postdefs::codes(s.owner)==s.at;
    if(s.kind==AreaLinks || s.kind==AreaPlain)return sedit::area_at(game_world(),s.id)==s.owner;
    return true;
}
static unsigned restore() {
    unsigned n=0;
    for(const Saved &s:saved)if(still_owned(s)) {memcpy(s.at,s.bytes.data(),s.bytes.size());++n;}
    saved.clear();
    geo::reset();formations::reset();perks::reset();palette::reset();   // v7/v8/v9: the originals are read again from the restored objects
    limits::reset();   // v9: the caps hook passes the original outputs until an edited game writes its cap ops again
    posts::reset();   // v12: no post trait until an edited game writes its PostTrait ops again
    return n;
}
// Adjacency: the lists hold the originals when this runs (restore first, or restore_links in a session); the edited cells' original areas
// come from the HexArea ops (c).
static unsigned links_logged;
static unsigned apply_links(const sedit::World &w,const sedit::EditSet &set) {
    if(!sedit::moves_cells(set))return 0;
    std::vector<sedit::Adjacency> adj;std::vector<uint8_t> changed;unsigned dropped=0;
    const unsigned n=sedit::compute_adjacency(w,set,adj,changed,&dropped);
    for(unsigned a=1;a<=sedit::MaxArea && n;++a)if(changed[a])if(uint8_t *ar=sedit::area_at(w,a)) {
        note(ar,ar+sedit::off::AreaAdjacent,sedit::off::AreaAdjMask+1-sedit::off::AreaAdjacent,AreaLinks,a);
        sedit::write_adjacency(w,a,adj[a]);
    }
    if(links_logged<16 && (n || dropped)) {++links_logged;editor_log("scenario_editor_adjacency",n,dropped);}
    return n;
}
static void restore_links() {   // edit session: back to the original lists before computing again
    for(size_t i=0;i<saved.size();) {
        if(saved[i].kind!=AreaLinks) {++i;continue;}
        if(still_owned(saved[i]))memcpy(saved[i].at,saved[i].bytes.data(),saved[i].bytes.size());
        saved.erase(saved.begin()+static_cast<long long>(i));
    }
}
// v7: the in-game description (+0x3C, 50 characters) of a trait the edits change, from the editor's sentence (user 2026-12-03 「개성 효과를
// 해석해서 자연어로」). Common data like 자기 부대 포함: written after every load of the edited game, the original put back for any other.
static void write_desc(const sedit::World &w,unsigned id) {
    uint8_t *t=sedit::trait_at(w,id);if(!t)return;
    const sedit::names::TraitView view=sedit::names::trait_view(t,id);
    if((!view.e1 && !view.e2) || sedit::names::id_coded_trait(id))return;   // effects coded by trait id (황건·조정·비계 …): keep the original text
    note(t,t+sedit::off::TraitDesc,(sedit::off::TraitDescChars+1)*2,Plain);
    const std::wstring s=sedit::names::trait_sentence(view,true,sedit::off::TraitDescChars);
    for(unsigned i=0;i<=sedit::off::TraitDescChars;++i)sedit::field<uint16_t>(t,sedit::off::TraitDesc+i*2)=i<s.size()?static_cast<uint16_t>(s[i]):0;
}
static unsigned apply_descs(const sedit::World &w,const sedit::EditSet &set) {
    std::vector<uint8_t> seen(sedit::MaxTrait+1,0);unsigned n=0;
    for(const sedit::Op &o:set.ops)if(o.kind==sedit::OpKind::TraitDef && o.a>=1 && o.a<=sedit::MaxTrait && !seen[o.a]) {seen[o.a]=1;write_desc(w,o.a);++n;}
    return n;
}
static sedit::Counts apply(const sedit::World &w,const sedit::EditSet &set) {
    sedit::Counts c;
    for(const sedit::Op &o:set.ops)if(sedit::load_level(o)) {if(write_op(w,o))++c.applied;else ++c.refused;}
    apply_links(w,set);
    if(const unsigned d=apply_descs(w,set))editor_log("scenario_editor_trait_desc",d,0);
    return c;
}
}
// Area cells changed in the session (paint, transfer, undo): adjacency again from the original lists.
static void refresh_links() {
    sedit::World w=game_world();
    fixdefs::restore_links();
    fixdefs::apply_links(w,edit::current);
}
// ---- v8 검증 (개발판 전용; user 2026-12-03 「코드로 정확히 검증할 수 있나?」 → 「진행중 무결성 검사는 배포판에선 빼고 우리 개발판에서만
// 켜고 꺼서 확인」). Switch: [groups] diagnostics and [diagnostics] scenario_editor_verify in 기능설정.ini, read at every new game / load.
// Read only, logs only; the release DLL (NO_RUNTIME_LOG) has none of it.
//  - 기대값 표: the editor writes the probes of its edit set with the values the edit screen shows when it saves (data\verify, always in
//    this build, so turning the switch on needs no new save).
//  - 시작 검사 (stage 1): the first player screen of an edited new game reads them again. Stage 2: the values the ops fix by themselves
//    (map cells, common data) at that screen and after loading an edited save. Stage 3 (원래 값): any other game against the common data
//    the process saw before its first edit.
//  - 무결성 검사: every player screen of any game, edited or not, so one run holds its own baseline (sedit::integrity).
namespace verify {
#ifndef NO_RUNTIME_LOG
static bool on;
enum Stage:unsigned {StageExpect=1,StageFixed=2,StageRestore=3};
static unsigned pending,game_kind,integrity_runs,integrity_lines;   // game_kind: 1 edited new game, 2 edited save, 3 other game
static std::wstring pending_file;
static sedit::EditSet pending_set;
static bool pristine_have;
static std::vector<sedit::Expect> pristine;
static uint32_t dll_reader(const sedit::World &w,const sedit::Probe &p) {
    switch(p.kind) {
    case sedit::PrFormation:return sedit::formation_at(w,p.target) && p.field<sedit::FormationFields?formations::read(w,p.target,p.field):sedit::ProbeMissing;
    case sedit::PrGeo: {uint8_t *g=sedit::geo_at(w,p.target);if(!g)return sedit::ProbeMissing;return p.field<sedit::GeoFieldLook?geo::read(g,p.field):g[sedit::GeoIcon];}
    case sedit::PrPerk:return perks::available() && p.target<sedit::PerkCells?perks::read(p.target):sedit::ProbeMissing;
    case sedit::PrPalette:return palette::available() && p.target<sedit::ColorSlots?palette::read(p.target):sedit::ProbeMissing;
    case sedit::PrCap:return sedit::cap_cell_on(p.target,p.field)?limits::read(p.target,p.field):sedit::ProbeMissing;
    case sedit::PrPost: {uint8_t *e=sedit::entry(w,sedit::PostTable,p.target);return e && p.field<sedit::PostFields?postdefs::read(e,p.field):sedit::ProbeMissing;}   // local403
    case sedit::PrPostTrait:return p.target<=sedit::MaxPost?posts::read(p.target):sedit::ProbeMissing;
    case sedit::PrTreasureTrait:return p.target>=1 && p.target<=sedit::MaxTreasure?posts::read_item(p.target):sedit::ProbeMissing;   // ui1210-36
    }
    return sedit::ProbeMissing;
}
static std::wstring sidecar(const std::wstring &file) {return data_folder(L"verify")+L"\\"+file+L".check";}
static void write_expect(const std::wstring &file) {
    if(file.empty())return;
    const sedit::World w=game_world();
    std::vector<sedit::Expect> e;
    for(const sedit::Probe &p:sedit::probes_of(edit::current))e.push_back({p,sedit::probe_value(w,p,&dll_reader)});
    const bool ok=write_file(sidecar(file),sedit::serialize_expect(e));
    editor_log("scenario_editor_verify_expect",static_cast<unsigned>(e.size()),ok?1u:0u);
}
static void drop_expect(const std::wstring &file) {if(!file.empty())DeleteFileW(sidecar(file).c_str());}   // local385: renamed entry
static void begin_game(const sedit::World &w) {   // new game / load, right after fixdefs::restore (the common data is the original again)
    const std::wstring ini=game_folder()+L"\\AI_TacticsMod\\기능설정.ini";
    on=GetPrivateProfileIntW(L"groups",L"diagnostics",1,ini.c_str())!=0 && GetPrivateProfileIntW(L"diagnostics",L"scenario_editor_verify",0,ini.c_str())!=0;
    pending=0;game_kind=0;integrity_runs=integrity_lines=0;pending_set=sedit::EditSet();pending_file.clear();
    if(!on || pristine_have)return;
    pristine_have=true;
    std::vector<sedit::Probe> ps;
    for(uint32_t t=1;t<=sedit::MaxTactic;++t)if(sedit::tactic_at(w,t))for(uint8_t f=0;f<sedit::TacticFields;++f)ps.push_back({sedit::PrTacticField,f,t});
    for(uint32_t t=1;t<=sedit::MaxTrait;++t)if(sedit::trait_at(w,t))ps.push_back({sedit::PrTraitField,static_cast<uint8_t>(sedit::TraitFieldSelf),t});
    for(uint32_t f=1;f<=sedit::MaxFormation;++f)if(sedit::formation_at(w,f))for(uint8_t k=0;k<sedit::FormationFields;++k)ps.push_back({sedit::PrFormation,k,f});
    for(uint32_t g=1;g<=sedit::MaxGeo;++g)if(sedit::geo_at(w,g))for(uint8_t k=0;k<=sedit::GeoFieldLook;++k)ps.push_back({sedit::PrGeo,k,g});
    for(uint32_t i=0;i<sedit::PerkCells;++i)ps.push_back({sedit::PrPerk,0,i});
    for(const sedit::Probe &p:ps)pristine.push_back({p,sedit::probe_value(w,p,&dll_reader)});
    editor_log("scenario_editor_verify_pristine",static_cast<unsigned>(pristine.size()),0);
}
static void expect_start(const std::wstring &file,const sedit::EditSet &set) {if(on) {pending=StageExpect;game_kind=1;pending_file=file;pending_set=set;}}
static void expect_load(const sedit::EditSet &set) {if(on) {pending=StageFixed;game_kind=2;pending_set=set;}}
static void expect_restore() {if(on) {pending=StageRestore;game_kind=3;}}
static unsigned key_of(unsigned stage,const sedit::Probe &p) {return stage|(static_cast<unsigned>(p.kind)<<2)|(static_cast<unsigned>(p.field)<<8)|((p.target&0xFFFFu)<<16);}
static void compare(unsigned stage,const std::vector<sedit::Expect> &want,const sedit::World &w) {
    unsigned ok[sedit::PrKindLast+1]={},bad[sedit::PrKindLast+1]={},shown=0;
    for(const sedit::Expect &e:want) {
        const unsigned k=e.p.kind<=sedit::PrKindLast?e.p.kind:0u;
        const uint32_t got=sedit::probe_value(w,e.p,&dll_reader);
        if(got==e.v) {++ok[k];continue;}
        ++bad[k];
        if(shown<20) {++shown;editor_log("scenario_editor_verify_bad",key_of(stage,e.p),e.v);editor_log("scenario_editor_verify_got",key_of(stage,e.p),got);}
    }
    unsigned all_ok=0,all_bad=0;
    for(unsigned k=0;k<=sedit::PrKindLast;++k) {
        if(!ok[k] && !bad[k])continue;
        all_ok+=ok[k];all_bad+=bad[k];
        editor_log("scenario_editor_verify",stage|(k<<8),std::min(ok[k],0xFFFFu)|(std::min(bad[k],0xFFFFu)<<16));
    }
    editor_log("scenario_editor_verify_done",stage|(game_kind<<4),std::min(all_ok,0xFFFFu)|(std::min(all_bad,0xFFFFu)<<16));
}
static void run_pending() {   // first player screen after the new game / load (the original rebuild and the deferred replay are done)
    if(!pending)return;
    const unsigned stage=pending;pending=0;
    const sedit::World w=game_world();
    std::vector<sedit::Expect> want;
    if(stage==StageExpect) {
        std::string text;
        if(read_file(sidecar(pending_file),text) && sedit::parse_expect(text,want))compare(StageExpect,want,w);
        else editor_log("scenario_editor_verify_missing",game_kind,0);
    }
    if(stage==StageExpect || stage==StageFixed) {sedit::fixed_expect(pending_set,want);compare(StageFixed,want,w);}
    if(stage==StageRestore && pristine_have)compare(StageRestore,pristine,w);
    pending_set=sedit::EditSet();
}
static void integrity_check() {
    if(!on)return;
    const sedit::World w=game_world();if(!w.root)return;
    sedit::IntegrityRule r[sedit::IntegrityRules];sedit::integrity(w,r);
    // local403 rule 11: an officer whose post gives a trait (and who has a free slot) holds it for the original test 2346A0 (through the
    // posts hook). detail = post | trait << 8 | hooked << 24.
    {auto hit=[&](unsigned k,unsigned id,unsigned d) {if(!r[k].bad++) {r[k].first=id;r[k].detail=d;}};
     const bool hooked=posts::hooked();
     sedit::each_person(w,[&](unsigned n,uint8_t *p) {
         const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);if(st<sedit::StRuler || st>sedit::StPlain)return;
         const unsigned post=sedit::field<uint8_t>(p,sedit::off::PersonPost),t=posts::read(post);
         uint16_t ex[posts::kSlots];const unsigned got=posts::extras(p,ex);   // ui1210-36: the post trait is the first extra when it has a slot
         if(!t || !got || ex[0]!=t)return;
         ++r[11].total;
         const uint64_t has=hooked?fn<uint64_t(__fastcall *)(Obj,unsigned)>(GA_2346A0)(p,t):0u;
         if(!(has&0xFF))hit(11,n,post|(t<<8)|(hooked?1u<<24:0u));
     });
     // local404 rule 12: every treasure's 능력값 stays in the original range 0..10 (the stat function clamps above). detail = value.
     for(unsigned t=1;t<=sedit::MaxTreasure;++t)if(uint8_t *o=sedit::treasure_at(w,t)) {
         ++r[12].total;const uint32_t v=sedit::read_treasure_field(o,2);
         if(v>10)hit(12,t,v);
     }}
    ++integrity_runs;
    unsigned bad=0,date=0;
    if(uint8_t *wd=pointer(w.root,sedit::off::WorldData)) {
        const unsigned year=sedit::field<uint16_t>(wd,sedit::off::WorldNowYear),month=wd[sedit::off::WorldNowYear+2],day=wd[sedit::off::WorldNowYear+3];
        date=(month&15u)|((day&31u)<<4)|((year&0xFFFu)<<9);
    }
    for(unsigned k=0;k<sedit::IntegrityRules;++k) {
        bad+=r[k].bad;
        if((r[k].bad || integrity_runs==1) && integrity_lines<240) {
            ++integrity_lines;
            editor_log("scenario_editor_integrity_rule",k|(std::min(r[k].bad,0xFFFFFFu)<<8),std::min(r[k].total,0xFFFFFFFFu));
            if(r[k].bad)editor_log("scenario_editor_integrity_first",k|(std::min(r[k].first,0xFFFFFFu)<<8),r[k].detail);
        }
    }
    editor_log("scenario_editor_integrity",(edit::current.ops.empty()?0u:1u)|(game_kind<<1)|(date<<4),bad|(std::min(integrity_runs,0xFFFFu)<<16));
}
#else
static void write_expect(const std::wstring &) {}
static void drop_expect(const std::wstring &) {}
static void begin_game(const sedit::World &) {}
static void expect_start(const std::wstring &,const sedit::EditSet &) {}
static void expect_load(const sedit::EditSet &) {}
static void expect_restore() {}
static void run_pending() {}
static void integrity_check() {}
#endif
}
// ---- live edits (edit session, game UI thread)
// v10: keep_height = a terrain brush (the cell keeps its own height); the height brush passes false and sets op.c itself.
static bool live_cell(const sedit::Op &op,std::vector<edit::UndoCell> *stroke,unsigned &refused,bool keep_height=true) {
    sedit::World w=game_world();
    uint8_t *h=sedit::hex_at(w,op.a);if(!h)return false;
    uint32_t old=op.kind==sedit::OpKind::Terrain?sedit::field<uint8_t>(h,sedit::off::HexTerrain):sedit::field<uint16_t>(h,sedit::off::HexArea);
    const sedit::Op *prev=edit::current.find(op.kind,op.a);
    sedit::Op kept=op;
    if(op.kind==sedit::OpKind::Terrain) {
        if(keep_height)kept.c=prev?prev->c:0;
        const int before=prev?sedit::op_height(*prev):0;
        if(old==kept.b && before==sedit::op_height(kept))return false;
        if(old==kept.b) {   // the height alone: the same cells as the terrain brush (paintable, no facility or army)
            if(!sedit::op_valid(kept) || !sedit::paintable_terrain(old) || sedit::cell_occupied(w,op.a)) {++refused;return false;}
        } else if(!sedit::apply_map_op(w,kept,true)) {++refused;return false;}
        marks::note(op.a,old);marks::queue(op.a,kept.b,sedit::op_height(kept));
    } else {
        if(old==op.b)return false;
        if(!sedit::apply_map_op(w,op,true)) {++refused;return false;}
        kept.c=prev?prev->c:old;   // v6: a HexArea op keeps the cell's area before the first edit (adjacency)
    }
    if(stroke)stroke->push_back({op.kind,op.a,old,prev!=nullptr,prev?*prev:sedit::Op{op.kind,0,0,0}});
    edit::current.put(kept);
    return true;
}
static void begin_stroke() {
    if(edit::stroke_open)return;
    edit::undo.emplace_back();edit::stroke_open=true;
    if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
}
static void end_stroke() {
    if(edit::stroke_open && !edit::undo.empty() && edit::undo.back().cells.empty() && !edit::undo.back().shot)edit::undo.pop_back();
    edit::stroke_open=false;
    if(recolor_pending)recolor_areas();
}
static bool paint(unsigned hex,bool terrain,unsigned value,unsigned radius) {
    begin_stroke();
    bool any=false;unsigned refused=0;
    for(unsigned cell:sedit::hex_disc(hex,radius)) {
        sedit::Op op=terrain?sedit::Op{sedit::OpKind::Terrain,cell,value,0}:sedit::Op{sedit::OpKind::HexArea,cell,value,0};
        if(live_cell(op,&edit::undo.back().cells,refused))any=true;
    }
    if(any) {++edit::dirty;if(terrain) {clear_cost_cache();marks::flush();} else {refresh_owners();refresh_links();}}
    if(refused && !any)session::say(terrain?L"이 칸은 바꿀 수 없습니다 (마을·도시·관문·항구, 시설·부대가 있는 칸).":L"이 칸은 바꿀 수 없습니다 (거점·시설·부대가 있는 칸, 영역의 중심 칸).");
    return any;
}
// v10 높이 붓 (user 2026-12-04 「높이를 따로 지정할 수 있게」): the cells keep their terrain and take the height (0 = none).
static bool paint_height(unsigned hex,int height,unsigned radius) {
    begin_stroke();
    const sedit::World w=game_world();
    bool any=false;unsigned refused=0;
    for(unsigned cell:sedit::hex_disc(hex,radius)) {
        uint8_t *h=sedit::hex_at(w,cell);if(!h)continue;
        const sedit::Op op{sedit::OpKind::Terrain,cell,sedit::field<uint8_t>(h,sedit::off::HexTerrain),sedit::as_word(height)};
        if(live_cell(op,&edit::undo.back().cells,refused,false))any=true;
    }
    if(any) {++edit::dirty;marks::flush();}
    if(refused && !any)session::say(L"이 칸은 높이를 바꿀 수 없습니다 (마을·도시·관문·항구, 시설·부대가 있는 칸).");
    return any;
}
static int cell_height(unsigned hex) {const sedit::Op *o=edit::current.find(sedit::OpKind::Terrain,hex);return o?sedit::op_height(*o):0;}
// v5: planned cell ops (거점 칸 붓 in the open stroke of a drag; 어울림 붓 and 개수로 넘기기 as one undo step). Returns the cells changed.
static unsigned stroke_ops(const std::vector<sedit::Op> &ops,unsigned &refused) {
    begin_stroke();
    unsigned done=0;bool terrain=false,area=false;
    for(const sedit::Op &op:ops)if(live_cell(op,&edit::undo.back().cells,refused)) {++done;(op.kind==sedit::OpKind::Terrain?terrain:area)=true;}
    if(done) {++edit::dirty;if(terrain) {clear_cost_cache();marks::flush();} if(area) {refresh_owners();refresh_links();}}
    return done;
}
static unsigned paint_ops(const std::vector<sedit::Op> &ops,unsigned &refused) {
    end_stroke();refused=0;
    const unsigned done=stroke_ops(ops,refused);
    end_stroke();
    return done;
}
static bool live_area_base(unsigned area,unsigned base) {
    sedit::World w=game_world();uint8_t *a=sedit::area_at(w,area);
    if(!a || !sedit::base_at(w,base))return false;
    const uint32_t old=sedit::field<uint8_t>(a,sedit::off::AreaHomeBase)|(static_cast<uint32_t>(sedit::field<uint8_t>(a,sedit::off::AreaInitBase))<<8);   // local378: undo restores +0x35 (low byte) and +0x34
    if((old&0xFFu)==base && (old>>8)==base)return true;
    const sedit::Op op{sedit::OpKind::AreaBase,area,base,0};
    const sedit::Op *prev=edit::current.find(op.kind,area);
    end_stroke();
    edit::Undo u;u.cells.push_back({op.kind,area,old,prev!=nullptr,prev?*prev:sedit::Op{}});
    if(!sedit::apply_map_op(w,op,true))return false;
    edit::current.put(op);edit::undo.push_back(std::move(u));++edit::dirty;
    refresh_owners();
    sync_corps_runtime(1);
    return true;
}
// Structural ops (v5: one or more in one undo step, e.g. 군주 이동 + 빈 성으로). All or nothing: a refused op restores the snapshot.
static bool live_structure_ops(const std::vector<sedit::Op> &ops) {
    if(ops.empty())return false;
    for(const sedit::Op &op:ops)if(!sedit::op_valid(op))return false;
    end_stroke();
    sedit::World w=game_world();
    edit::Undo u;u.shot.reset(new snap::Shot);snap::take(w,*u.shot);u.ops_before=edit::current.ops.size();u.ops_added=0;
    for(const sedit::Op &op:ops) {
        if(!sedit::apply_structure_op(w,op)) {
            snap::restore(w,*u.shot);
            edit::current.ops.resize(u.ops_before);
            editor_log("scenario_editor_edit_refused",static_cast<unsigned>(op.kind),op.a);
            return false;
        }
        edit::current.put(op);
        editor_log("scenario_editor_edit",static_cast<unsigned>(op.kind),op.a|(op.b<<16));
    }
    u.ops_added=edit::current.ops.size()-u.ops_before;
    edit::undo.push_back(std::move(u));++edit::dirty;
    if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    refresh_owners();
    sync_corps_runtime(1);
    return true;
}
static bool live_structure(const sedit::Op &op) {return live_structure_ops(std::vector<sedit::Op>{op});}
// v5 keyed ops (trait / tactic definitions, relations): the raw bytes they may write are kept for 되돌리기, the replaced ops too.
struct Piece {uint8_t *at;unsigned len;};
static bool live_keyed(const std::vector<sedit::Op> &ops,const std::vector<Piece> &pieces) {
    if(ops.empty())return false;
    for(const sedit::Op &op:ops)if(!sedit::op_valid(op) || !sedit::keyed(op.kind))return false;
    end_stroke();
    sedit::World w=game_world();
    edit::Undo u;u.raw.reset(new snap::Shot);
    for(const Piece &p:pieces)if(p.at)snap::add(*u.raw,p.at,0,p.len);
    for(const sedit::Op &op:ops) {
        bool ok=false;
        if(sedit::load_level(op))ok=fixdefs::write_op(w,op);   // tactics, formations (v6), trait 자기 부대 포함
        else ok=sedit::apply_structure_op(w,op);
        if(!ok) {
            snap::restore(w,*u.raw);
            for(auto it=u.keyed.rbegin();it!=u.keyed.rend();++it) {if(it->had)edit::current.put(it->prev);else edit::current.remove_keyed(it->kind,it->a,it->b);}
            editor_log("scenario_editor_edit_refused",static_cast<unsigned>(op.kind),op.a|(op.b<<16));
            return false;
        }
        const sedit::Op *prev=edit::current.find_keyed(op.kind,op.a,op.b);
        u.keyed.push_back({op.kind,op.a,op.b,prev!=nullptr,prev?*prev:sedit::Op{}});
        edit::current.put(op);
    }
    edit::undo.push_back(std::move(u));++edit::dirty;
    if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    static unsigned logged;if(logged<40) {++logged;editor_log("scenario_editor_keyed",static_cast<unsigned>(ops[0].kind)|(static_cast<unsigned>(ops.size())<<8),ops[0].a|(ops[0].b<<16));}
    return true;
}
// Officer field (v4). Pressing + / - again on the same field joins the last undo step (one 되돌리기 returns to the value before the
// first press), as the edit set joins the tail op.
static bool live_person_field(unsigned person,unsigned id,unsigned value) {
    sedit::World w=game_world();
    uint8_t *p=sedit::person_num(w,person);const sedit::PersonField *f=sedit::person_field(id);
    if(!p || !f || !sedit::person_field_allowed(w,person,id))return false;
    if(sedit::read_person_field(p,*f)==value)return true;
    const sedit::Op op{sedit::OpKind::PersonFieldSet,person,id,value};
    if(!sedit::op_valid(op))return false;
    end_stroke();
    const bool join=!edit::current.ops.empty() && edit::current.ops.back().kind==op.kind && edit::current.ops.back().a==person && edit::current.ops.back().b==id &&
        !edit::undo.empty() && edit::undo.back().person==static_cast<int>(person) && edit::undo.back().field==id;
    edit::Undo u;
    if(!join) {
        u.person=static_cast<int>(person);u.field=id;u.person_bytes.assign(p+edit::PersonBytesFrom,p+edit::PersonBytesTo);
        memcpy(u.person_merit,p+sedit::off::PersonMeritRank,edit::PersonMeritBytes);
        u.tail_had=!edit::current.ops.empty() && edit::current.ops.back().kind==op.kind && edit::current.ops.back().a==person && edit::current.ops.back().b==id;
        if(u.tail_had)u.tail_prev=edit::current.ops.back();
    }
    if(!sedit::apply_person_field(w,op))return false;
    edit::current.put(op);
    if(!join) {edit::undo.push_back(std::move(u));if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());++edit::dirty;}
    static unsigned logged;if(logged<40) {++logged;editor_log("scenario_editor_field",person,id|(value<<8));}
    return true;
}
// v6 value steps that join like an officer field (거점 값 BaseFieldSet, 등장 도시 PersonHomeSet, 명품 주인 TreasureOwner): the bytes the op may
// write are kept before the first press; pressing again on the same target joins that undo step.
static bool same_tail_target(const sedit::Op &x,const sedit::Op &y) {
    if(x.kind!=y.kind || x.a!=y.a)return false;
    return x.kind==sedit::OpKind::PersonHomeSet || x.kind==sedit::OpKind::TreasureOwner || x.b==y.b;
}
static void tail_pieces(const sedit::World &w,const sedit::Op &op,snap::Shot &s) {
    using namespace sedit;
    if(op.kind==OpKind::BaseFieldSet) {
        snap::add(s,base_at(w,op.a),off::BaseGold,off::BaseMorale+1-off::BaseGold);snap::add(s,building_at(w,op.a),off::BuildingDurability,2);
        if(op.b==BaseFieldSize && op.a<FirstGate)snap::add(s,base_at(w,op.a),base_field(BaseFieldSize).offset,1);   // v8 규모 (cities only)
        if(op.b==BaseFieldGateCap && op.a>=FirstGate)snap::add(s,base_at(w,op.a),off::BaseDurabilityCap,2);   // v9 최대 내구 (gates only)
    }
    else if(op.kind==OpKind::ForceSet)snap::add(s,force_at(w,op.a),op.b==ForceFieldRank?off::ForceRank:off::ForceColor,1);   // v9; v11 작위 +0x47
    else if(op.kind==OpKind::ForceDiplo)for(uint8_t *f:{force_at(w,op.a),force_at(w,op.b&0xFFu)}) {   // v9: both rows of both forces
        snap::add(s,f,off::ForceFriendBase+1,MaxForce);snap::add(s,f,off::ForceAllianceBase+1,MaxForce);
    }
    else if(op.kind==OpKind::PersonHomeSet)snap::add(s,person_num(w,op.a),off::PersonHome,4);
    else if(op.kind==OpKind::TreasureOwner)snap::add(s,treasure_at(w,op.a),off::TreasureOwner,off::TreasurePicture-off::TreasureOwner);
}
static bool live_tail(const sedit::Op &op) {
    if(!sedit::op_valid(op) || !sedit::tail_joined(op.kind) || op.kind==sedit::OpKind::PersonFieldSet)return false;
    end_stroke();
    sedit::World w=game_world();
    const bool tail_same=edit::current.joins_tail(op);
    const bool join=tail_same && !edit::undo.empty() && edit::undo.back().tail && same_tail_target(edit::undo.back().tail_key,op);
    edit::Undo u;
    if(!join) {
        u.tail=true;u.tail_key=op;u.raw.reset(new snap::Shot);tail_pieces(w,op,*u.raw);
        u.tail_had=tail_same;if(tail_same)u.tail_prev=edit::current.ops.back();
    }
    if(!sedit::apply_structure_op(w,op)) {editor_log("scenario_editor_edit_refused",static_cast<unsigned>(op.kind),op.a|(op.b<<16));return false;}
    edit::current.put(op);
    if(!join) {edit::undo.push_back(std::move(u));if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());++edit::dirty;}
    static unsigned logged;if(logged<40) {++logged;editor_log("scenario_editor_value",static_cast<unsigned>(op.kind)|(op.a<<8),op.b|(op.c<<8));}
    if(op.kind==sedit::OpKind::ForceSet)refresh_colors();   // v9
    return true;
}
// New force (v4): the original independence call as the event SExecNewForce runs it (3A30A0: 2DA030(officer, base, 1, 0, 0), then
// 33F140()), on the game UI thread. It moves gold, food and troops of the base, which the undo snapshot does not hold, so 되돌리기 ends
// here (the undo list is cleared).
// v5: also a 재야 officer in a base without owner (the panel revives / empties first); colour c != 0 is written to the new force +0x49
// after the call (the original picks one for slots 38..45 only).
static Obj call_new_force(unsigned person,unsigned base,unsigned color) {
    sedit::World w=game_world();
    uint8_t *p=sedit::person_num(w,person),*b=sedit::base_at(w,base);
    if(!p || !b || !sedit::new_force_allowed(w,person,base))return nullptr;
    std::vector<unsigned> before(sedit::MaxBase+1,0u);
    for(unsigned i=1;i<=sedit::MaxBase;++i)before[i]=sedit::base_force(w,i);
    Obj force=fn<Obj(__fastcall *)(Obj,Obj,int,unsigned,int)>(GA_2DA030)(p,b,1,0,0);
    if(force && color)force[sedit::off::ForceColor]=static_cast<uint8_t>(color);
    if(force) {   // local384: old-force officers left in the bases the new force took (the city's gates) go home; same live and replayed
        unsigned made=0,taken=0;
        for(unsigned i=1;i<=sedit::MaxForce;++i)if(sedit::force_at(w,i)==force) {made=i;break;}
        for(unsigned i=1;i<=sedit::MaxBase;++i)if(before[i]!=made && made && sedit::base_force(w,i)==made)++taken;
        const unsigned moved=made?sedit::rehome_after_new_force(w,before,made):0u;
        // a = new force | bases it took << 8 | officers sent home << 16, b = officer | base << 16
        editor_log("scenario_editor_new_force_rehome",made|(std::min(taken,0xFFu)<<8)|(std::min(moved,0xFFFFu)<<16),person|(base<<16));
    }
    fn<void(__fastcall *)()>(GA_33F140)();
    return force;
}
static bool live_new_force(unsigned person,unsigned base,unsigned color) {
    end_stroke();
    const sedit::BaseValues before=sedit::read_base_values(game_world(),base);
    Obj force=call_new_force(person,base,color);
    const unsigned id=force?dword(force,0x10)&65535u:0u;
    editor_log("scenario_editor_new_force",person|(base<<16),force?((1u<<16)|id|(color<<24)):0u);
    if(!force)return false;
    edit::current.put(sedit::Op{sedit::OpKind::NewForce,person,base,color});
    // local383: the base values 2DA030 left (screen values) follow the NewForce op, so the replay ends on them (scenario_editor_model.h).
    // a = base | ops written << 16, b = 사기 before | after << 8 | 병사 changed << 16.
    const sedit::BaseValues after=sedit::read_base_values(game_world(),base);
    const unsigned written=sedit::put_base_changes(edit::current,base,before,after);
    editor_log("scenario_editor_new_force_values",base|(written<<16),
               (before.v[sedit::BaseFieldMorale]&0xFFu)|((after.v[sedit::BaseFieldMorale]&0xFFu)<<8)|
               (before.v[sedit::BaseFieldTroops]!=after.v[sedit::BaseFieldTroops]?1u<<16:0u));
    edit::undo.clear();++edit::dirty;
    refresh_owners();
    sync_corps_runtime(1);
    return true;
}
static void undo_last() {
    end_stroke();
    if(edit::undo.empty()) {session::say(L"되돌릴 편집이 없습니다.");return;}
    edit::Undo u=std::move(edit::undo.back());edit::undo.pop_back();
    sedit::World w=game_world();
    if(u.tail) {   // v6 value step
        if(u.raw)snap::restore(w,*u.raw);
        std::vector<sedit::Op> &ops=edit::current.ops;
        if(!ops.empty() && same_tail_target(ops.back(),u.tail_key)) {if(u.tail_had)ops.back()=u.tail_prev;else ops.pop_back();}
        if(u.tail_key.kind==sedit::OpKind::ForceSet)refresh_colors();   // v9
        session::say(L"값 하나를 되돌렸습니다.");
    } else if(u.raw) {   // v5 keyed step
        snap::restore(w,*u.raw);
        bool colors=false;
        for(auto it=u.keyed.rbegin();it!=u.keyed.rend();++it) {
            if(it->had)edit::current.put(it->prev);else edit::current.remove_keyed(it->kind,it->a,it->b);
            colors=colors || it->kind==sedit::OpKind::PaletteDef;
            if(it->kind==sedit::OpKind::CapDef) {if(it->had)limits::write(it->prev);else limits::clear(it->a,it->b);}   // v9: no bytes to restore
            if(it->kind==sedit::OpKind::PostTrait) {if(it->had)posts::write(it->prev);else posts::clear(it->a);}   // v12
            if(it->kind==sedit::OpKind::TreasureTrait) {if(it->had)posts::write(it->prev);else posts::clear_item(it->a);}   // ui1210-36
        }
        if(colors)refresh_colors();   // v9
        session::say(L"정의·관계 편집 하나를 되돌렸습니다.");
    } else if(u.person>=0) {
        if(uint8_t *p=sedit::person_num(w,static_cast<unsigned>(u.person))) {
            if(u.person_bytes.size()==edit::PersonBytesTo-edit::PersonBytesFrom)
                memcpy(p+edit::PersonBytesFrom,u.person_bytes.data(),u.person_bytes.size());
            memcpy(p+sedit::off::PersonMeritRank,u.person_merit,edit::PersonMeritBytes);
        }
        std::vector<sedit::Op> &ops=edit::current.ops;
        if(!ops.empty() && ops.back().kind==sedit::OpKind::PersonFieldSet && ops.back().a==static_cast<uint32_t>(u.person) && ops.back().b==u.field) {
            if(u.tail_had)ops.back()=u.tail_prev;else ops.pop_back();
        }
        session::say(L"무장 값 하나를 되돌렸습니다.");
    } else if(u.shot) {
        snap::restore(w,*u.shot);
        if(edit::current.ops.size()==u.ops_before+u.ops_added)edit::current.ops.resize(u.ops_before);
        refresh_owners();
        sync_corps_runtime(2);
        session::say(L"구조 편집 하나를 되돌렸습니다.");
    } else {
        bool terrain=false,area=false;
        for(auto it=u.cells.rbegin();it!=u.cells.rend();++it) {
            uint8_t *h=it->kind==sedit::OpKind::AreaBase?nullptr:sedit::hex_at(w,it->target);
            if(it->kind==sedit::OpKind::Terrain && h) {   // v10: the mark carries the height the cell had before (the restored op's)
                sedit::field<uint8_t>(h,sedit::off::HexTerrain)=static_cast<uint8_t>(it->old);
                marks::queue(it->target,it->old,it->had?sedit::op_height(it->prev):0);terrain=true;
            }
            else if(it->kind==sedit::OpKind::HexArea && h) {sedit::apply_map_op(w,sedit::Op{sedit::OpKind::HexArea,it->target,it->old,0},false);area=true;}
            else if(it->kind==sedit::OpKind::AreaBase) {
                if(uint8_t *a=sedit::area_at(w,it->target)) {sedit::field<uint8_t>(a,sedit::off::AreaHomeBase)=static_cast<uint8_t>(it->old);sedit::field<uint8_t>(a,sedit::off::AreaInitBase)=static_cast<uint8_t>(it->old>>8);}
                area=true;
            }
            if(it->had)edit::current.put(it->prev);else edit::current.remove(it->kind,it->target);
        }
        if(terrain) {clear_cost_cache();marks::flush();}
        if(area) {refresh_owners();refresh_links();}
        session::say(L"칸 "+std::to_wstring(u.cells.size())+L"개를 되돌렸습니다.");
    }
    if(edit::dirty)--edit::dirty;
}
// ---- save / delete (edit session)
static std::wstring free_file(const std::wstring &dir,const std::wstring &name) {   // a file name for a new entry, never an existing file
    std::wstring stem=safe_name(name),file=stem+ShareExtension;
    for(unsigned k=2;GetFileAttributesW((dir+L"\\"+file).c_str())!=INVALID_FILE_ATTRIBUTES && k<100;++k)file=stem+L" ("+std::to_wstring(k)+L")"+ShareExtension;
    return file;
}
// s68: the saves of a renamed scenario keep following it (sedit::marker_renamed). Only our own marker files are written, never a save.
static void rename_in_markers(const std::wstring &from,const std::wstring &name,bool only,int base,const std::wstring &to) {
    const std::wstring dir=data_folder(L"saves");
    std::vector<std::wstring> files;WIN32_FIND_DATAW fd{};
    HANDLE h=FindFirstFileW((dir+L"\\*.mark").c_str(),&fd);
    if(h==INVALID_HANDLE_VALUE)return;
    do {if(!(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY))files.push_back(dir+L"\\"+fd.cFileName);} while(FindNextFileW(h,&fd));
    FindClose(h);
    unsigned changed=0,failed=0;
    for(const std::wstring &path:files) {
        std::string text;sedit::EditSet mark;
        if(!read_file(path,text) || !sedit::parse(text,mark) || !sedit::marker_renamed(mark,from,name,only,base,to))continue;
        if(write_file(path,sedit::serialize(mark)))++changed;else ++failed;
    }
    editor_log("scenario_editor_markers_renamed",changed,failed);
}
// v10 as_new = 「새로 저장」 (user 2026-12-04 「새로운 슬롯으로 저장 … fork」): the edits so far go to a new file with a new list number and the
// entry being edited stays as it was last saved; later saves go to the new file. Without an entry yet it is the same as 「시나리오로 저장」.
static void save_scenario(bool as_new=false) {
    if(session::blocked || session::base<1 || session::base>=static_cast<int>(sedit::FirstNumber))return;
    std::string base_bytes;
    if(!read_original(session::base,base_bytes)) {session::say(L"원래 시나리오 파일을 읽지 못해 저장하지 않았습니다.");return;}
    sedit::Scenario s;
    const std::wstring dir=share_folder();
    if(!session::file.empty()) {   // the entry being edited: keep the name and intro the file has now (Notepad edits)
        std::string text;sedit::Scenario old;
        if(read_file(dir+L"\\"+session::file,text) && sedit::parse_scenario(text,old)) {s.name=old.name;s.intro=old.intro;s.year=old.year;s.fact=old.fact;for(unsigned i=0;i<sedit::HeaderFaces;++i)s.faces[i]=old.faces[i];}
        else session::file.clear();
    }
    // v6: intro / year / 사실·가상 chosen in the panel win (year 0 / fact -1 = keep)
    if(session::year)s.year=session::year;
    if(session::fact>=0)s.fact=session::fact;
    for(unsigned i=0;i<sedit::HeaderFaces;++i)if(session::faces[i]>=0)s.faces[i]=session::faces[i];   // local403
    // v4 (「시나리오 저장할때 시나리오 이름도 바꿀 수 있으면」): a name typed in the panel wins; its list number stays.
    // local385 (「저장할때 시나리오 제목이랑 파일이름 싱크」): the file is renamed to the name, its numbers.txt row moves with it.
    std::wstring typed=session::name_edited?session::edit_name.substr(0,sedit::NameChars):std::wstring();
    const std::wstring before=session::file;
    const std::wstring forked_from=as_new?session::file:std::wstring(),forked_name=s.name.empty()?session::title:s.name;   // the entry's own name
    std::wstring renamed_from;
    if(!typed.empty())s.name=typed;
    if(!forked_from.empty()) {   // v10: same intro, year and kind as the entry; a new name unless another one was typed
        library::scan();
        if(typed.empty() || typed==forked_name)s.name=sedit::fork_name(forked_name,library::names());
        session::file=free_file(dir,s.name);
    } else if(session::file.empty()) {
        library::scan();
        s.name=typed.empty()?sedit::auto_name(sedit::header_name(base_bytes),library::names()):typed;
        s.intro=sedit::header_intro(base_bytes);
        session::file=free_file(dir,s.name);
    } else if(!s.name.empty() && !sedit::file_fits_name(session::file,safe_name(s.name),ShareExtension)) {
        renamed_from=session::file;session::file=free_file(dir,s.name);
    }
    if(session::intro_edited) {   // an emptied intro = the original one again (the panel says so)
        s.intro=session::edit_intro.substr(0,sedit::IntroChars);
        if(s.intro.empty())s.intro=sedit::header_intro(base_bytes);
    }
    s.base=session::base;s.base_check=sedit::file_check(base_bytes);s.edits=edit::current;s.edits.base=s.base;s.edits.name=s.name;
    if(!write_file(dir+L"\\"+session::file,sedit::serialize_scenario(s))) {
        const std::wstring failed=session::file;session::file=before;
        session::say(L"저장하지 못했습니다: "+failed);return;
    }
    if(!renamed_from.empty()) {   // the new file is written first: a failure below leaves two copies, never none
        const std::vector<std::wstring> all=library::names();   // not scanned again yet: the entry is in it under its old name
        rename_in_markers(renamed_from,forked_name,std::count(all.begin(),all.end(),forked_name)<=1,s.base,session::file);
        library::rename_entry(renamed_from,session::file);
        DeleteFileW((dir+L"\\"+renamed_from).c_str());
        verify::drop_expect(renamed_from);
    }
    edit::entry_file=session::file;   // the game's entry is the saved file now (a fork or a first save included)
    edit::current.file=session::file;edit::current.name=s.name;
    library::scan();
    const unsigned number=library::number_of(session::file);
    session::title=s.name;session::name_edited=false;edit::dirty=0;
    session::intro_edited=false;session::base_intro=s.intro;session::year=s.year;session::fact=s.fact;
    editor_log("scenario_editor_saved",number,static_cast<unsigned>(s.edits.ops.size())|(typed.empty()?0u:(1u<<16))|(forked_from.empty()?0u:(1u<<17)));
    verify::write_expect(session::file);   // v8 (dev builds): 기대값 표
    if(!forked_from.empty() && number)session::say(L"「"+s.name+L"」로 새로 저장했습니다. 「"+forked_name+L"」 파일은 마지막으로 저장한 그대로 둡니다. 이제부터 저장은 새 시나리오에 합니다.");
    else if(number && !renamed_from.empty())session::say(L"「"+s.name+L"」로 저장했습니다. 파일 이름도 "+session::file+L"(으)로 바꿨습니다.");
    else if(number)session::say(L"「"+s.name+L"」로 저장했습니다. 새로시작의 시나리오 목록에 보입니다.");
    else session::say(L"「"+s.name+L"」 파일은 저장했지만 목록 번호(105~149)가 모두 찼습니다.");
}
static bool delete_scenario() {
    if(session::file.empty())return false;
    const std::wstring dir=share_folder(),trash=dir+L"\\삭제됨";CreateDirectoryW(trash.c_str(),nullptr);
    std::wstring target=trash+L"\\"+session::file;
    for(unsigned k=2;GetFileAttributesW(target.c_str())!=INVALID_FILE_ATTRIBUTES && k<1000;++k)target=trash+L"\\"+std::to_wstring(k)+L"_"+session::file;
    if(!MoveFileExW((dir+L"\\"+session::file).c_str(),target.c_str(),0)) {session::say(L"파일을 옮기지 못했습니다: "+session::file);return false;}
    editor_log("scenario_editor_deleted",library::number_of(session::file),0);
    session::say(L"「"+session::title+L"」을 목록에서 지웠습니다 (파일은 시나리오\\삭제됨 폴더로 옮겼습니다).");
    if(edit::entry_file==session::file) {edit::entry_file.clear();edit::current.file.clear();}
    session::file.clear();
    library::scan();
    edit::dirty=static_cast<unsigned>(edit::current.ops.size());
    return true;
}
// ---- the game state (state manager 11040, by name as the original finds it: 572490)
static Obj game_state() {
    Obj manager=fn<Obj(__fastcall *)()>(GA_11040)();
    return manager?fn<Obj(__fastcall *)(Obj,const char *)>(GA_572490)(manager,"CGameState"):nullptr;
}
// Exit = the original title return of the game state: its update 44D210 in mode 1 (+0x474 = 1, +0x478 = 0 not leaving yet) pops
// CGameState with every state above it (433BC0) and pushes CTitleState(1) (438790); the player state's leave ends the session.
static void request_exit(Obj state) {
    (void)state;
    Obj game=game_state();
    if(!game) {editor_log("scenario_editor_exit_no_game");return;}
    if(dword(game,0x474) || dword(game,0x478)) {editor_log("scenario_editor_exit_busy",dword(game,0x474),dword(game,0x478));return;}
    dword(game,0x474)=1;
    editor_log("scenario_editor_exit",edit::dirty,0);
}
// No time passes in the session: the player state 44ED30 ends the turn when CGameLayout (CGameState +0x480) +0x1C0 == 1 (진행 button
// or its key, 44F590) or CGameState +0x47C != 0, and runs the left menu command CUserStrategyLayout (+0x478) +0x90 (< 0x33, 451550).
// Both are cleared right before that update; other layout values (+0x1C0 2..6 = other top buttons) stay.
static unsigned held_turns,held_commands;
static void hold_turn(Obj state) {
    if(Obj game=game_state()) {
        Obj layout_obj=pointer(game,0x480);
        if(layout_obj && dword(layout_obj,0x1C0)==1) {dword(layout_obj,0x1C0)=0;if(held_turns++<4)editor_log("scenario_editor_hold_turn",1,held_turns);}
        if(dword(game,0x47C)) {dword(game,0x47C)=0;if(held_turns++<4)editor_log("scenario_editor_hold_turn",2,held_turns);}
    }
    Obj menu=pointer(state,0x478);
    if(menu && dword(menu,0x90)!=0xFFFFFFFFu) {
        const uint32_t command=dword(menu,0x90);
        dword(menu,0x90)=0xFFFFFFFFu;
        if(held_commands++<4)editor_log("scenario_editor_hold_command",command,held_commands);
    }
}
// ---- passing the setup screens (B flow): one 결정 per screen instance, once it has been the top state for 120 ms (a second 결정 would
// queue a second pop). The records are cleared when the title row's list opens.
namespace chain {
enum Screen:unsigned {NewPerson=0,NewItem,PersonSelect,SetUp,Confirm,Screens};
struct Poke {Obj state;ULONGLONG first;bool done;};
static Poke pokes[Screens];
static void reset() {memset(pokes,0,sizeof(pokes));}
static bool ready(unsigned screen,Obj state) {
    if(!InterlockedCompareExchange(&session::requested,0,0) || InterlockedCompareExchange(&session::stage,0,0)!=1)return false;
    if(!fn<int(__fastcall *)(Obj)>(GA_572670)(state))return false;
    Poke &p=pokes[screen];
    if(p.state!=state) {p.state=state;p.first=now_ms();p.done=false;return false;}
    return !p.done && now_ms()-p.first>=120;
}
static void done(unsigned screen,unsigned value) {pokes[screen].done=true;editor_log("scenario_editor_auto",screen,value);}
// Player force for the ruler screen: the first live force (with a live ruler, 40CE0) of the scenario's force order (32D520: list of
// force numbers, node +0 number / +8 next, the list the strategy state 44BAD0 orders the turns by), so no computer force acts before
// the session; the smallest live force number if the list is empty.
static Obj first_force(unsigned &id) {
    sedit::World w=game_world();
    id=0;
    if(!w.root)return nullptr;
    auto usable=[&](unsigned f)->Obj {
        Obj force=sedit::force_at(w,f);
        return force && valid_object(fn<Obj(__fastcall *)(Obj)>(GA_40CE0)(force))?force:nullptr;
    };
    if(Obj scenario=pointer(w.root,0x871E8)) {
        Obj node=nullptr;
        fn<Obj *(__fastcall *)(Obj,Obj *)>(GA_32D520)(scenario,&node);
        for(unsigned guard=0;node && guard<64;++guard,node=pointer(node,8)) {
            const int f=*reinterpret_cast<int *>(node);
            if(f>0 && f<=static_cast<int>(sedit::MaxForce))if(Obj force=usable(static_cast<unsigned>(f))) {id=static_cast<unsigned>(f);return force;}
        }
    }
    for(unsigned f=1;f<=sedit::MaxForce;++f)if(Obj force=usable(f)) {id=f|0x100u;return force;}
    return nullptr;
}
}
// ---- the edit panel (v4: drawn by this DLL; GDI raster, Present copy, window procedure events): scenario_editor_ui.inl
#include "scenario_editor_ui.inl"
// ---- hooks
using LoadFn=int(__fastcall *)(uint8_t *,int,const char *);
using EnterFn=void *(__fastcall *)(Obj,void *,void *,void *);    // state slot +0x08
using LeaveFn=void(__fastcall *)(Obj,void *,void *,void *);      // state slot +0x10 (second argument = the next state)
using UpdateFn=void(__fastcall *)(Obj,void *,void *,void *);     // state slot +0x28
static PathFn next_path_list,next_path_load;
static LoadFn next_new_game,next_load,next_save;
static EnterFn next_list_enter,next_us_enter,next_st_enter,next_ps_enter,next_np_enter;
static LeaveFn next_us_leave;
static UpdateFn next_np_update,next_ni_update,next_ps_update,next_su_update,next_cf_update,next_us_update;
using HireFn=unsigned long long(__fastcall *)(Obj,Obj);           // 335C20(331300(), force): one force's 고용무장 draw
static HireFn next_hire;
// 32F4D0(id, out 0x1000, key): ids 105..149 that are entries get the cache copy's path; the return value (0 plain, 1 DLC body) and the key
// come from the original scenario under it, because the copy's body is that file's body.
static volatile LONG path_logged;
static long long redirect(PathFn next,unsigned id,char *out,unsigned *key,unsigned site) {
    library::Slot slot;
    if(out && library::lookup(id,slot)) {
        char base_path[0x1000]{};unsigned base_key=key?*key:0;
        const long long r=next(static_cast<unsigned>(slot.base),base_path,&base_key);
        const long long mine=next(id,out,key);
        std::string cache;
        if(cache_path_from(out,id,cache) && GetFileAttributesA(cache.c_str())!=INVALID_FILE_ATTRIBUTES) {
            memcpy(out,cache.c_str(),cache.size()+1);
            if(key)*key=base_key;
            if(InterlockedIncrement(&path_logged)<=24)editor_log("scenario_editor_path",id|(site<<16),static_cast<unsigned>(r)|(static_cast<unsigned>(slot.base)<<8));
            return r;
        }
        editor_log("scenario_editor_path_missing",id|(site<<16),static_cast<unsigned>(slot.base));
        return mine;
    }
    return next(id,out,key);
}
static long long __fastcall hook_path_list(unsigned id,char *out,unsigned *key) {
    library::maybe_rescan();
    return redirect(next_path_list,id,out,key,1);
}
static long long __fastcall hook_path_load(unsigned id,char *out,unsigned *key) {return redirect(next_path_load,id,out,key,2);}
// Ops from the first NewForce on (v4) wait for the built game: 2DA030 moves the base's cells on the scene, and later ops may name the new
// force. They are not in the 세력선택 screen (docs/SCENARIO_EDITOR.md). Until local378 they ran at the first player-screen enter, inside the
// first strategy phase (a computer force before the player acted first, the new force had no turn in its first 순, and ending a force there
// froze the phase, see below); local379 runs them at the first strategy-phase enter instead.
// local379 (user 2026-12-03 「여전히 전략중에 멈추고」, local377/378 runs froze in the first 전략중 of the edited game): the strategy phase
// (CStrategyState) enter 44BAD0 copies this 순's force list from the order list G+0x1630 (live forces only, 331780) and its turn-order bar
// counts the entries; the update 44E8B0 ends the phase only when the bar's index of the last live force (44A120 counts live forces only)
// equals count - 1 (446910). Forces ended after that enter (the replay at the player-state enter: 손권·유장 absorbed) leave the bar short
// for ever. So the replay now runs in the strategy-phase enter before the original, followed by the original order rebuild 28CBE0 (what the
// 순 event 56 429FF0 calls before every strategy phase; it also seats a new force in its first 순). The player-state enter stays as the
// fallback (scene not built yet).
// local380 (local379 run: the 세력선택 replay faulted in 2DA030 -> 335C20(331300(), force) at 336577: 204100(object + 0x20) found no
// entry, the object's own list is not built before the game start; the swallowed fault left force 45 without its AI instance (D4260 never
// ran) and its first computer turn crashed in 4403E0 -> C1840). 335C20 is one force's 고용무장 draw (the hire pool force +0x250); the
// original draws it again for every live force in 3359B0, from the month's first 순 event 52 (431DC0) and from 336AD0(..., 1) of the game
// start 4C7E20, and 2DA030 ignores its result. So during the 세력선택 replay only, the call 2DA030 makes at 2DAB40 is skipped: the new
// force gets its pool with every other force at the next 3359B0 (San14Library ai/schedule.md).
namespace deferred {
static std::vector<sedit::Op> ops;
static unsigned turn_notes;   // strategy enters still to log after a new game (diagnostic lines)
static volatile DWORD hire_skip_thread;   // the thread of the 세력선택 replay while it runs, else 0
static unsigned hire_skipped;
static bool ai_net;   // local380: a new game of an edited entry with deferred ops; cleared by the first strategy enter
static unsigned force_number(const sedit::World &w,Obj f) {
    for(unsigned i=1;i<=sedit::MaxForce;++i)if(sedit::force_at(w,i)==f)return i;
    return 0;
}
static Obj ai_manager() {return image?pointer(image,GA(GA_1B9D4F0)):nullptr;}   // B6F90() returns this global
static bool has_ai(Obj ai,Obj force) {return ai && force && fn<Obj(__fastcall *)(Obj,Obj)>(GA_BDF60)(ai,force)!=nullptr;}
// local380 diagnostic after a new force: a = force number | alive << 8 | AI instance << 9 | base owner == force << 10 | ruler of the
// force << 11 | path << 12 | 335C20 calls skipped so far << 16, b = officer | base << 16.
static void new_force_note(const sedit::World &w,const sedit::Op &o,Obj f,unsigned path) {
    const unsigned n=force_number(w,f);
    uint8_t *ruler=n?sedit::force_ruler(w,n):nullptr;
    const bool alive=valid_object(f),ai=has_ai(ai_manager(),f),owner=n && sedit::base_force(w,o.b)==n,
               ruled=ruler && sedit::person_number(ruler)==o.a;
    editor_log("scenario_editor_new_force_check",(n&0xFFu)|(alive?1u<<8:0u)|(ai?1u<<9:0u)|(owner?1u<<10:0u)|(ruled?1u<<11:0u)|((path&0xFu)<<12)|
               (std::min(hire_skipped,0xFFFFu)<<16),(o.a&0xFFFFu)|((o.b&0xFFFFu)<<16));
}
// local380 net, once at the first strategy enter of such a game: every live force gets the AI registration 2DA030 makes,
// D4260(B6F90(), force, 0) (it creates the instance only when BDF60 finds none), so a force left without one by a fault cannot crash its
// computer turn. a = live forces | created << 8, b = mask of the created force numbers 1..32 (bit n-1).
static void run_ai_net() {
    if(!ai_net)return;
    ai_net=false;
    Obj ai=ai_manager();
    if(!ai) {editor_log("scenario_editor_ai_net",0,0xFFFFFFFFu);return;}
    sedit::World w=game_world();
    unsigned live=0,created=0,mask=0;
    for(unsigned i=1;i<=sedit::MaxForce;++i) {
        Obj f=sedit::force_at(w,i);
        if(!valid_object(f))continue;
        ++live;
        if(has_ai(ai,f))continue;
        fn<unsigned long long(__fastcall *)(Obj,Obj,int)>(GA_D4260)(ai,f,0);
        if(has_ai(ai,f)) {++created;if(i<=32)mask|=1u<<(i-1);}
        editor_log("scenario_editor_ai_net_force",i,has_ai(ai,f)?1u:0u);
    }
    editor_log("scenario_editor_ai_net",(live&0xFFu)|((created&0xFFu)<<8),mask);
    sync_corps_runtime(3);
}
// path 3 = 세력선택 enter (local379, before the player picks), 1 = strategy-phase enter, 2 = player-state enter (fallbacks). True when a
// force was made or ended (the order list is stale).
static bool replay(unsigned path) {   // game state thread, inside an original state enter
    if(ops.empty())return false;
    refresh_stat_cap();
    const bool guard=path!=3;   // decision D: before the 세력선택 screen no force is the player's yet (+0x3A holds no choice)
    std::vector<sedit::Op> list;list.swap(ops);
    sedit::World w=game_world();
    unsigned applied=0,refused=0,index=0,spared=0;bool owners=false,forces=false;
    for(const sedit::Op &o:list) {
        bool ok=false,keep=false;unsigned made=0;
        if(sedit::treasure_op(o.kind))continue;   // v6: applied before the rebuild (never deferred)
        if(guard && sedit::spares_player(w,o)) {keep=true;++spared;}   // local379 decision D: never end the player's own force
        else if(o.kind==sedit::OpKind::NewForce) {Obj f=call_new_force(o.a,o.b,o.c);ok=f!=nullptr;made=f?force_number(w,f):0u;if(f)new_force_note(w,o,f,path);}
        else if(sedit::load_level(o))ok=fixdefs::write_op(w,o);
        else if(!sedit::map_level(o.kind))ok=sedit::apply_structure_op(w,o);
        if(ok) {++applied;owners=true;if(o.kind==sedit::OpKind::NewForce || sedit::ends_force(o))forces=true;} else if(!keep)++refused;
        // local378 diagnostic: one line per structural op. a = kind | spared << 6 | ok << 7 | index << 8 | new force number << 16 (local379: the
        // force table index, before the ruler's low byte), b = op a | op b << 16.
        if(sedit::structural_op(o.kind) && index<64)
            editor_log("scenario_editor_replay_op",static_cast<unsigned>(o.kind)|(keep?0x40u:0u)|(ok?0x80u:0u)|(std::min(index,255u)<<8)|(made<<16),(o.a&0xFFFFu)|((o.b&0xFFFFu)<<16));
        ++index;
    }
    if(owners) {refresh_owners();sync_corps_runtime(4);}
    fixdefs::apply_descs(w,edit::current);   // v7: trait definitions replayed here change the sentence too
    // b = refused | path << 16 | ops kept for the player << 20 | player force << 24
    editor_log("scenario_editor_replay",applied,(refused&0xFFFFu)|(path<<16)|(std::min(spared,15u)<<20)|((sedit::player_force(w)&0xFFu)<<24));
    return forces;
}
// A fault inside the original calls (2DA030 before the game started, path 3) ends the replay with a log line instead of the game; the ops
// not yet applied are lost (the game goes on with the edits made so far; the strategy-enter net still registers every force's AI).
// local380: path 3 skips the 335C20 call of 2DA030 (hook_hire) on this thread while it runs.
static bool replay_guarded(unsigned path) {
    hire_skip_thread=path==3?GetCurrentThreadId():0;
    bool r=true;
    __try {r=replay(path);}
    __except(EXCEPTION_EXECUTE_HANDLER) {editor_log("scenario_editor_replay_fault",path,GetExceptionCode());ops.clear();r=true;}
    hire_skip_thread=0;
    return r;
}
// Diagnostic lines after the original strategy enter (first 3 after a new game): this 순's force list (+0x470 iterator .. +0x478 end, node =
// force number, next +8) as two masks, and its size with the turn-order bar's count (+0x498 +0x18; the phase ends when the bar reaches it).
static void turn_note(Obj state,unsigned path) {
    if(!turn_notes)return;
    --turn_notes;
    unsigned lo=0,hi=0,count=0,head=0,bar=0;
    __try {
        Obj node=pointer(state,0x470),end=pointer(state,0x478);
        for(;node && node!=end && count<64;node=pointer(node,8),++count) {
            const unsigned f=dword(node,0)&0xFFu;
            if(!count)head=f;
            if(f>=1 && f<=32)lo|=1u<<(f-1);else if(f>=33 && f<=51)hi|=1u<<(f-33);
        }
        if(Obj b=pointer(state,0x498))bar=dword(b,0x18)&0xFFu;
    } __except(EXCEPTION_EXECUTE_HANDLER) {editor_log("scenario_editor_turn_fault",path,0);return;}
    const unsigned player=sedit::player_force(game_world());
    editor_log("scenario_editor_turn_list",lo,hi|(path<<24));
    editor_log("scenario_editor_turn_count",count|(bar<<8)|((player&0xFFu)<<16)|(head<<24),GetCurrentThreadId());
}
}
// local380: the call 2DA030 makes at 2DAB40 (only that call site; 3359B0's own calls are untouched). Skipped only on the thread of the
// 세력선택 replay while it runs (deferred::replay_guarded(3)); 2DA030 does not use the result.
static unsigned long long __fastcall hook_hire(Obj owner,Obj force) {
    const DWORD t=deferred::hire_skip_thread;
    if(t && t==GetCurrentThreadId()) {++deferred::hire_skipped;return 0;}
    return next_hire(owner,force);
}
// v5: officers by number through an index built from the slot table (the original rebuild 331FE0 refills +0x158 only after this hook);
// a version 1 file is converted (slot -> number) on this world; the common-data definitions of the last edited game are put back first.
static unsigned numbers_logged;
static void index_world(sedit::World &w,std::vector<uint8_t *> &index) {
    const unsigned indexed=sedit::build_number_index(w,index);
    if(numbers_logged<6) {
        ++numbers_logged;unsigned agree=0;
        for(unsigned n=1;n<=sedit::MaxPersonNumber;++n)if(index[n] && sedit::entry(w,sedit::off::PersonNumbers,n)==index[n])++agree;
        editor_log("scenario_editor_numbers",indexed,agree);
    }
    w.by_number=index.data();
}
static int __fastcall hook_new_game(uint8_t *ctx,int id,const char *path) {
    int r=next_new_game(ctx,id,path);
    if(r<0)return r;
    EditGuard guard;
    edit::scenario=id;edit::entry_base=id;edit::entry_file.clear();deferred::ops.clear();deferred::turn_notes=3;deferred::ai_net=false;deferred::hire_skipped=0;
    ps_refresh=false;marks::reset_world();
    const unsigned restored=fixdefs::restore();
    verify::begin_game(game_world());   // v8 (dev builds): the switch, and the original common data before the first edit
    library::Slot slot;sedit::Scenario s;std::string text;
    if(library::lookup(static_cast<unsigned>(id),slot) && read_file(share_folder()+L"\\"+slot.file,text) && sedit::parse_scenario(text,s)) {
        sedit::World w=game_world();std::vector<uint8_t *> index;index_world(w,index);
        const unsigned converted=sedit::convert_legacy(w,s.edits);
        const size_t split=sedit::first_deferred(s.edits);
        sedit::Counts a=sedit::apply_structure(w,s.edits,split),m=marks::apply_map_marked(w,s.edits),d=fixdefs::apply(w,s.edits);
        for(size_t i=split;i<s.edits.ops.size();++i) {   // v6: treasure ops ran before the rebuild already (apply_structure)
            const sedit::Op &o=s.edits.ops[i];
            if(!sedit::map_level(o.kind) && !sedit::load_level(o) && !sedit::treasure_op(o.kind))deferred::ops.push_back(o);
        }
        // v6: the scenario's own name (무장 설정 heading, 8 characters) and start year in CWorldData, before the rebuild reads it
        {
            std::string original;const unsigned original_year=read_original(s.base,original)?sedit::header_year(original):0u;
            const unsigned done=sedit::patch_world_data(pointer(w.root,sedit::off::WorldData),s.name.empty()?slot.name:s.name,s.year,original_year);
            editor_log("scenario_editor_world_data",done|(s.year<<8),original_year);
        }
        edit::reset_current(s.base);edit::current=s.edits;edit::current.base=s.base;edit::current.name=s.name.empty()?slot.name:s.name;edit::current.file=slot.file;
        edit::entry_base=s.base;edit::entry_file=slot.file;
        editor_log("scenario_editor_new_game_applied",static_cast<unsigned>(id)|(static_cast<unsigned>(s.base)<<16),(a.applied|(a.refused<<8))|((m.applied&0xFFFF)<<16));
        if(a.refused || m.refused || d.refused || !deferred::ops.empty())
            editor_log("scenario_editor_new_game_refused",a.refused|(static_cast<unsigned>(deferred::ops.size())<<16),m.refused|(d.refused<<16));
        if(converted || d.applied)editor_log("scenario_editor_new_game_v5",converted,d.applied);
        verify::expect_start(slot.file,s.edits);
        if(sedit::moves_cells(s.edits))recolor_pending=true;   // v8: white lines from the edited areas at the first player screen
        ps_refresh=true;   // local379: the 세력선택 map shows the edits
        deferred::ai_net=!deferred::ops.empty();   // local380: AI registration net at the first strategy enter
        colors_pending=has_color_ops(s.edits);gate_check_stage=1;   // v9: at the first player screen (after the deferred replay)
    } else {edit::reset_current(id);verify::expect_restore();colors_pending=false;gate_check_stage=0;}
    {const unsigned fixed=sedit::fit_all_formations(game_world());if(fixed)editor_log("scenario_editor_formation_fit",fixed,0);}   // local402
    if(restored)editor_log("scenario_editor_defs_restored",restored,0);
    return r;
}
// Path in the archive context +0x50 (MSVC std::string: buffer or pointer, size +0x60, capacity +0x68), filled by 337D00 / 337FE0.
static std::string context_path(uint8_t *ctx) {
    if(!ctx)return {};
    uint64_t size=*reinterpret_cast<uint64_t *>(ctx+0x60),cap=*reinterpret_cast<uint64_t *>(ctx+0x68);
    if(!size || size>=1024 || cap<size)return {};
    const char *p=cap>15?*reinterpret_cast<const char **>(ctx+0x50):reinterpret_cast<const char *>(ctx+0x50);
    return p?std::string(p,static_cast<size_t>(size)):std::string();
}
static std::wstring marker_path(const std::string &save) {
    unsigned long long hash=1469598103934665603ull;
    for(char c:save) {char l=(c>='A' && c<='Z')?static_cast<char>(c+32):(c=='/'?'\\':c);hash=(hash^static_cast<unsigned char>(l))*1099511628211ull;}
    size_t slash=save.find_last_of("\\/");std::string last=slash==std::string::npos?save:save.substr(slash+1);
    std::wstring name;
    for(char c:last) {if(name.size()>=48)break;name+=((c>='0' && c<='9') || (c>='A' && c<='Z') || (c>='a' && c<='z') || c=='.' || c=='-' || c=='_')?static_cast<wchar_t>(c):L'_';}
    wchar_t tail[24];swprintf_s(tail,L"_%016llX.mark",hash);
    return data_folder(L"saves")+L"\\"+name+tail;
}
// s68 (refactor1214-46): the scenario file a save was made from - by the file name in its marker, or for a marker from before that line by
// the name and the original scenario together, when exactly one file has both (also when the named file is gone: renamed outside the game).
// 0 found, 1 the named file is gone and no other fits, 2 it is another scenario now, 3 no file or several with that name, 4 an old-format
// file (slot ids: the world it was made on is needed).
static unsigned scenario_of(const sedit::EditSet &mark,std::wstring &file,sedit::Scenario &out) {
    std::string text;
    if(!mark.file.empty() && mark.file.find_first_of(L"\\/:")==std::wstring::npos && read_file(share_folder()+L"\\"+mark.file,text) && sedit::parse_scenario(text,out)) {
        if(out.base!=mark.base)return 2;
        file=mark.file;return out.edits.legacy_slots?4u:0u;
    }
    const unsigned none=mark.file.empty()?3u:1u;
    if(mark.name.empty())return none;
    unsigned n=0;WIN32_FIND_DATAW fd{};
    HANDLE h=FindFirstFileW((share_folder()+L"\\*"+ShareExtension).c_str(),&fd);
    if(h==INVALID_HANDLE_VALUE)return none;
    do {
        sedit::Scenario s;
        if((fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) || !read_file(share_folder()+L"\\"+fd.cFileName,text) || !sedit::parse_scenario(text,s))continue;
        if(s.base==mark.base && s.name==mark.name) {++n;file=fd.cFileName;out=std::move(s);}
    } while(FindNextFileW(h,&fd));
    FindClose(h);
    return n!=1?none:out.edits.legacy_slots?4u:0u;
}
static void follow_scenario(const sedit::World &w,sedit::EditSet &mark) {
    std::wstring file;sedit::Scenario s;
    const unsigned why=scenario_of(mark,file,s);
    if(why) {editor_log("scenario_editor_follow_none",why,mark.file.empty()?0u:1u);return;}
    refresh_stat_cap();   // an ability is clamped to the cap of now
    const sedit::Followed r=sedit::follow_scenario(w,mark,s.edits);
    mark.file=file;mark.name=s.name.empty()?mark.name:s.name;
    // army = officer values written | refused << 16, value = trait and treasure values written | refused << 16; _common: edits of the common data that differ
    editor_log("scenario_editor_followed",std::min(r.officers.applied,0xFFFFu)|(std::min(r.officers.refused,0xFFFFu)<<16),std::min(r.things.applied,0xFFFFu)|(std::min(r.things.refused,0xFFFFu)<<16));
    if(r.common)editor_log("scenario_editor_followed_common",r.common,0);
}
static int __fastcall hook_load(uint8_t *ctx,int slot,const char *path) {
    int r=next_load(ctx,slot,path);
    if(r<0)return r;
    EditGuard guard;
    sedit::World w=game_world();
    edit::scenario=w.root?static_cast<int>(*reinterpret_cast<uint32_t *>(w.root+sedit::off::ScenarioId)):-1;
    deferred::ops.clear();deferred::ai_net=false;marks::reset_world();   // a save holds the structure (and the scenario-copy trait definitions) already
    const unsigned restored=fixdefs::restore();
    verify::begin_game(w);
    std::string save=context_path(ctx),text;sedit::EditSet set;
    if(!save.empty() && read_file(marker_path(save),text) && sedit::parse(text,set)) {
        std::vector<uint8_t *> index;index_world(w,index);
        const unsigned converted=sedit::convert_legacy(w,set);
        follow_scenario(w,set);   // s68: before the original rebuild, like the officer ops of a new game; the save file itself is not touched
        sedit::Counts m=marks::apply_map_marked(w,set),d=fixdefs::apply(w,set);
        edit::reset_current(set.base);edit::current=set;
        editor_log("scenario_editor_save_applied",m.applied|(d.applied<<16),m.refused|(d.refused<<16));
        if(converted)editor_log("scenario_editor_save_converted",converted,0);
        verify::expect_load(set);
        if(sedit::moves_cells(set))recolor_pending=true;
        gate_caps_check(set,2);   // v9: right after the load, and once more at the first player screen
        colors_pending=has_color_ops(set);gate_check_stage=3;
    } else {edit::reset_current(edit::scenario);verify::expect_restore();colors_pending=false;gate_check_stage=0;}
    {const unsigned fixed=sedit::fit_all_formations(w);if(fixed)editor_log("scenario_editor_formation_fit",fixed,1);}   // local402: saves from before
    if(restored)editor_log("scenario_editor_defs_restored",restored,1);
    return r;
}
static int __fastcall hook_save(uint8_t *ctx,int slot,const char *path) {
    int r=next_save(ctx,slot,path);
    std::string save=context_path(ctx);
    if(r>=0 && !save.empty()) {
        EditGuard guard;
        std::wstring marker=marker_path(save);
        sedit::EditSet mark=edit::current;
        if(edit::dirty) {mark.file.clear();mark.name.clear();}   // s68: edits the scenario file does not have: this save must not go back to the file's values
        if(!mark.ops.empty() || !mark.file.empty())write_file(marker,sedit::serialize(mark));   // s68: a scenario file without edits yet too (its later edits follow)
        else DeleteFileW(marker.c_str());
    }
    return r;
}
static void drop_request(unsigned reason) {
    if(InterlockedExchange(&session::requested,0))editor_log("scenario_editor_request_dropped",reason,static_cast<unsigned>(InterlockedCompareExchange(&session::stage,0,0)));
    InterlockedExchange(&session::stage,0);
}
// Scenario list enter (CScenarioSelectState 13E8588 slot +0x08 = 506AE0): the list the title row opened right after its request starts
// the chain; any other list (a normal 새로시작 later) drops a left-over request.
static void *__fastcall hook_list_enter(Obj state,void *a,void *b,void *c) {
    if(InterlockedCompareExchange(&session::requested,0,0)) {
        const ULONGLONG age=now_ms()-static_cast<ULONGLONG>(InterlockedCompareExchange64(&session::requested_at,0,0));
        if(InterlockedCompareExchange(&session::stage,0,0)==0 && age<5000) {
            chain::reset();
            InterlockedExchange(&session::stage,1);
            editor_log("scenario_editor_chain",1,static_cast<unsigned>(age));
        } else drop_request(1);
    }
    return next_list_enter(state,a,b,c);
}
// 무장설정 (CNewPersonManageState 50D050): footer action = bar (+0x470) +0x190, 8 = 결정 (case 8: result 0x7FFFFFFD, pop).
static void __fastcall hook_np_update(Obj state,void *a,void *b,void *c) {
    if(chain::ready(chain::NewPerson,state))if(Obj bar=pointer(state,0x470)) {dword(bar,0x190)=8;chain::done(chain::NewPerson,0);}
    next_np_update(state,a,b,c);
}
// CNewItemManageState 60E7A0: footer action = bar (+0x470) +0x190, 3 = 결정 (622C20, result 0x7FFFFFFD, pop).
static void __fastcall hook_ni_update(Obj state,void *a,void *b,void *c) {
    if(chain::ready(chain::NewItem,state))if(Obj bar=pointer(state,0x470)) {dword(bar,0x190)=3;chain::done(chain::NewItem,0);}
    next_ni_update(state,a,b,c);
}
// 세력선택 (CPersonSelectState 50D790): the footer click handler 535D90 (slot +0x70) with bar (+0x4E0) +0x80 = 2 (결정) copies the chosen
// force +0x490 to title +0x4A0 (521A10 then takes its ruler) and pops with 0x7FFFFFFD; replayed the way the footer functor calls it.
static void __fastcall hook_ps_update(Obj state,void *a,void *b,void *c) {
    next_ps_update(state,a,b,c);
    if(!chain::ready(chain::PersonSelect,state))return;
    unsigned id=0;
    Obj bar=pointer(state,0x4E0),force=chain::first_force(id);
    if(!bar || !force) {chain::done(chain::PersonSelect,999u);drop_request(3);return;}   // the original screen stays for the user
    *reinterpret_cast<Obj *>(state+0x490)=force;
    dword(bar,0x80)=2;
    reinterpret_cast<void(__fastcall *)(Obj,Obj)>(vslot(state,0x70))(state,bar);
    chain::done(chain::PersonSelect,id);
}
// 통상 모드 (CSetUpScenarioState 60F210): pending action +0x490, 2 = 결정 (644070 reads the screen into +0x498, 3F1890 stores it as the
// game settings, result 0x7FFFFFFD, pop). Only from the idle value 0.
static void __fastcall hook_su_update(Obj state,void *a,void *b,void *c) {
    if(chain::ready(chain::SetUp,state) && dword(state,0x490)==0) {dword(state,0x490)=2;chain::done(chain::SetUp,0);}
    next_su_update(state,a,b,c);
}
// 설정확인 (CConfirmSetUpState 60B660): action +0x480, 2 = 결정 (629F40, result 0x7FFFFFFD, 1 s fade, pop; the title then starts the
// game with 522AE0). Only from the idle value 0.
static void __fastcall hook_cf_update(Obj state,void *a,void *b,void *c) {
    if(chain::ready(chain::Confirm,state) && dword(state,0x480)==0) {
        dword(state,0x480)=2;chain::done(chain::Confirm,0);
        InterlockedExchange(&session::stage,2);
    }
    next_cf_update(state,a,b,c);
}
// v6: the original header intro / year / 사실·가상, then the share file's own choices.
static void load_scenario_info() {
    session::intro_edited=false;session::edit_intro.clear();session::year=0;session::fact=-1;
    session::base_intro.clear();session::base_year=0;session::base_fact=-1;
    for(unsigned i=0;i<sedit::HeaderFaces;++i) {session::faces[i]=-1;session::base_faces[i]=sedit::FaceNone;}   // local403
    std::string bytes;
    if(session::base>=1 && read_original(session::base,bytes)) {session::base_intro=sedit::header_intro(bytes);session::base_year=sedit::header_year(bytes);session::base_fact=sedit::header_fact(bytes);
        for(unsigned i=0;i<sedit::HeaderFaces;++i)session::base_faces[i]=sedit::header_face(bytes,i);}
    std::string text;sedit::Scenario s;
    if(!session::file.empty() && read_file(share_folder()+L"\\"+session::file,text) && sedit::parse_scenario(text,s)) {
        if(!s.intro.empty())session::base_intro=s.intro;
        session::year=s.year;session::fact=s.fact;
        for(unsigned i=0;i<sedit::HeaderFaces;++i)session::faces[i]=s.faces[i];   // local403
    }
}
static void session_begin(Obj state) {
    session::state=state;refresh_stat_cap();
    session::scenario=edit::scenario;session::base=edit::entry_base;session::file=edit::entry_file;
    session::blocked=blocked_base(session::base) || blocked_base(session::scenario);
    session::title=edit::current.name;session::message.clear();session::name_edited=false;session::edit_name.clear();
    load_scenario_info();
    edit::undo.clear();edit::stroke_open=false;edit::dirty=0;
    held_turns=held_commands=0;
    panel::reset();
    editor_log("scenario_editor_session",static_cast<unsigned>(session::scenario)|(static_cast<unsigned>(session::base)<<16),(session::blocked?1u:0u)|(session::file.empty()?0u:2u));
}
// local379 (user 2026-12-03 「군주 고르는 화면에서 미니맵도 우리가 수정한대로 나오게 해줘」): the 세력선택 screen (CPersonSelectState enter
// 505E20, vt 13E80A8 slot 1) lists the live forces (331780) and draws the map scene (its slot 3 4F9350 runs 18CBA0 / 18D270 on scene
// 1BB6D50). The cell moves of an edited entry were applied in the new-game hook, but the area colours (white lines) waited for the first
// player screen and the owner colours for the original refresh, so the map showed the original scenario. For an edited entry this enter
// now redraws both (refresh_owners: 18D8C0 per force; recolor_areas: 18ACA0) before the original enter.
// The deferred ops (from the first NewForce on) run here too when the start holder 1BB6D48 exists: the independence call 2DA030 ends with
// 17F620(*1BB6D48) without a null check. The holder is made once per process at boot: the title state 50DEC0 case 0xB pushes
// CGameStartInitState (vt 13EA938, update 50AE80) before the menu stage 0x13, and its case 2 runs 4EA810 -> 17ED60 -> 17EDD0 while
// 27D5C30 == 0; the teardown 572840 -> 17ED90 frees it (native_merit_save.inl). Then the list holds the new force and not the ended ones,
// and the game start 44CBE0 builds the first turn order (28CBE0) from the edited forces. Without the holder they wait for the strategy
// enter (path 1). The redraw runs at this early point for the first time, so it is SEH-guarded as a whole (the original calls read
// guarded globals only: 18D8C0 scene palette, 18ACA0 world tables).
// local380: the 2DA030 of this replay runs without its 335C20 call (hook_hire, see deferred); the rest of 2DA030 after 2DAB40 reads what
// this screen already has (224CD0 owned-area population sum -> force +0x1C0, D4260 with the instances 331FE0 -> D3E20 made at the
// load, two null-checked globals, 17F620 on the holder, 293F80 force pool; static reading, San14Library ai/schedule.md).
static unsigned ps_redraw(bool replay_ops) {   // 0, or the exception code
    __try {
        if(replay_ops)deferred::replay_guarded(3);
        refresh_owners();recolor_areas();
        return 0;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return GetExceptionCode();}
}
static void *__fastcall hook_ps_enter(Obj state,void *a,void *b,void *c) {
    {EditGuard guard;
     if(ps_refresh) {
         Obj s=scene();
         const bool holder=image && pointer(image,GA(GA_1BB6D48))!=nullptr;
         const unsigned waiting=static_cast<unsigned>(deferred::ops.size());
         unsigned fault=0;
         if(s) {ps_refresh=false;fault=ps_redraw(waiting && holder);}
         // a = deferred ops before | holder << 16 | scene << 17 | fault << 18, b = deferred ops left
         editor_log("scenario_editor_ps_enter",(waiting&0xFFFFu)|(holder?1u<<16:0u)|(s?1u<<17:0u)|(fault?1u<<18:0u),static_cast<unsigned>(deferred::ops.size()));
         if(fault)editor_log("scenario_editor_ps_fault",fault,waiting);
     }}
    return next_ps_enter(state,a,b,c);
}
// local392 (user 2026-12-05 「관도대전 편집 누르면 나오는 첫화면 지도랑 세력선택 화면에서나오는 지도랑 다른거 어떻게 좀 안되나?」): the
// 무장설정 screen (CNewPersonManageState enter 505A10, vt 13E9610 slot 1) comes first and draws the same map scene 1BB6D50 (its slot 3
// 4F9220 runs 18CBA0 / 18D270 like 4F9350). It showed the entry before the deferred ops (no new force, those bases white) and without
// the owner / area redraw. The same redraw and path-3 replay now run here; ps_refresh stays set, so the 세력선택 enter redraws once more
// (its replay finds no op left). 결정 (50D050 case 8) only pops; only 초기화 (case 7) reloads the scenario (338630 -> the new-game hook
// collects the ops again and the 세력선택 enter replays them). The person tables of this screen (50FC50: 206760, 321990, 219420 ...) are
// set before the state opens, so the replay sees what the 세력선택 replay saw.
static void *__fastcall hook_np_enter(Obj state,void *a,void *b,void *c) {
    {EditGuard guard;
     if(ps_refresh) {
         Obj s=scene();
         const bool holder=image && pointer(image,GA(GA_1BB6D48))!=nullptr;
         const unsigned waiting=static_cast<unsigned>(deferred::ops.size());
         const unsigned fault=s?ps_redraw(waiting && holder):0;
         // a = deferred ops before | holder << 16 | scene << 17 | fault << 18, b = deferred ops left
         editor_log("scenario_editor_np_enter",(waiting&0xFFFFu)|(holder?1u<<16:0u)|(s?1u<<17:0u)|(fault?1u<<18:0u),static_cast<unsigned>(deferred::ops.size()));
         if(fault) {ps_refresh=false;editor_log("scenario_editor_ps_fault",fault,waiting|(1u<<16));}
     }}
    return next_np_enter(state,a,b,c);
}
// local379: strategy-phase enter (CStrategyState 44BAD0, vt 13DA3B8 slot 1), the fallback when the 세력선택 enter could not run the ops:
// they run before the original copies this 순's force list, then the original order rebuild 28CBE0 (outside the editor lock; it takes the
// game's list lock), then the original.
static void *__fastcall hook_st_enter(Obj state,void *a,void *b,void *c) {
    unsigned path=0;bool rebuild=false;
    {EditGuard guard;
     if(!deferred::ops.empty()) {
         if(scene()) {path=1;rebuild=deferred::replay_guarded(1);}
         else editor_log("scenario_editor_replay_wait",static_cast<unsigned>(deferred::ops.size()),GetCurrentThreadId());   // left for the player enter
     }
     if(deferred::ops.empty())deferred::run_ai_net();   // local380: after the new force exists (path 3 or 1)
    }
    if(rebuild)fn<bool(__fastcall *)()>(GA_28CBE0)();
    void *r=next_st_enter(state,a,b,c);
    {EditGuard guard;deferred::turn_note(state,path|(rebuild?4u:0u));}
    return r;
}
// Player state enter (CUserStrategyState 44C340): the first one after a passed chain hosts the session (a save load never gets stage 2).
static void *__fastcall hook_us_enter(Obj state,void *a,void *b,void *c) {
    void *r=next_us_enter(state,a,b,c);
    {EditGuard guard;deferred::replay(2);if(recolor_pending)recolor_areas();
     if(colors_pending)refresh_colors();   // v9
     if(gate_check_stage) {gate_caps_check(edit::current,gate_check_stage);gate_check_stage=0;}
     verify::run_pending();verify::integrity_check();}   // v4: once per new game of an edited entry (local379: only when the strategy enter could not run them); v8 checks (dev builds)
    if(InterlockedCompareExchange(&session::requested,0,0) && InterlockedCompareExchange(&session::stage,0,0)==2) {
        InterlockedExchange(&session::requested,0);InterlockedExchange(&session::stage,0);
        EditGuard guard;session_begin(state);
    }
    return r;
}
static void __fastcall hook_us_update(Obj state,void *a,void *b,void *c) {
    const bool mine=session::state && state==session::state;
    if(mine && !panel::broken) {
        hold_turn(state);   // after a panel fault the game is an ordinary game again
        // the original update reads DirectInput before the edit frame renews the block: a long previous frame (save, 신세력) must not
        // let buffered clicks through
        if(panel::live())InterlockedExchange64(&mouse_filter::block_until,static_cast<LONG64>(now_ms()+200));
    }
    next_us_update(state,a,b,c);
    EditGuard guard;
    marks::flush();   // cells an edited entry / save changed in its load hook (any player screen)
    if(!mine)return;
    panel::frame_guarded(state);
}
static void __fastcall hook_us_leave(Obj state,void *next,void *c,void *d) {
    if(session::state && state==session::state) {
        EditGuard guard;
        panel::release(next);
        session::state=nullptr;
        panel::sync_key_block(false);
        InterlockedExchange64(&mouse_filter::block_until,0);
        editor_log("scenario_editor_session_end",edit::dirty,static_cast<unsigned>(edit::current.ops.size()));
    }
    next_us_leave(state,next,c,d);
}
// ---- initialization (called by the loader after SAN14LayoutInitialize)
// vtable rows: site = vtable (or slot) address id, offset = slot offset from it.
struct HookRow {const char *name;bool vtable;unsigned site,offset,target;void *fn;void **next;int handle;};
static HookRow hook_rows[]={
    {"path_list",false,GA_32F795,0,GA_32F4D0,reinterpret_cast<void *>(&hook_path_list),reinterpret_cast<void **>(&next_path_list),0},
    {"path_load",false,GA_33843C,0,GA_32F4D0,reinterpret_cast<void *>(&hook_path_load),reinterpret_cast<void **>(&next_path_load),0},
    {"new_game",false,GA_3387D1,0,GA_338390,reinterpret_cast<void *>(&hook_new_game),reinterpret_cast<void **>(&next_new_game),0},
    {"load",false,GA_32BC37,0,GA_337D00,reinterpret_cast<void *>(&hook_load),reinterpret_cast<void **>(&next_load),0},
    {"save",false,GA_32BE56,0,GA_337FE0,reinterpret_cast<void *>(&hook_save),reinterpret_cast<void **>(&next_save),0},
    {"list_enter",true,GA_13E8588,0x08,GA_506AE0,reinterpret_cast<void *>(&hook_list_enter),reinterpret_cast<void **>(&next_list_enter),0},
    {"np_update",true,GA_13E9610,0x28,GA_50D050,reinterpret_cast<void *>(&hook_np_update),reinterpret_cast<void **>(&next_np_update),0},
    {"ni_update",true,GA_141F958,0x28,GA_60E7A0,reinterpret_cast<void *>(&hook_ni_update),reinterpret_cast<void **>(&next_ni_update),0},
    {"ps_update",true,GA_13E80A8,0x28,GA_50D790,reinterpret_cast<void *>(&hook_ps_update),reinterpret_cast<void **>(&next_ps_update),0},
    {"ps_enter",true,GA_13E80A8,0x08,GA_505E20,reinterpret_cast<void *>(&hook_ps_enter),reinterpret_cast<void **>(&next_ps_enter),0},   // local379
    {"np_enter",true,GA_13E9610,0x08,GA_505A10,reinterpret_cast<void *>(&hook_np_enter),reinterpret_cast<void **>(&next_np_enter),0},   // local392
    {"su_update",true,GA_141EAD8,0,GA_60F210,reinterpret_cast<void *>(&hook_su_update),reinterpret_cast<void **>(&next_su_update),0},
    {"cf_update",true,GA_141F838,0x28,GA_60B660,reinterpret_cast<void *>(&hook_cf_update),reinterpret_cast<void **>(&next_cf_update),0},
    {"us_enter",true,GA_13D9438,0,GA_44C340,reinterpret_cast<void *>(&hook_us_enter),reinterpret_cast<void **>(&next_us_enter),0},
    {"st_enter",true,GA_13DA3C0,0,GA_44BAD0,reinterpret_cast<void *>(&hook_st_enter),reinterpret_cast<void **>(&next_st_enter),0},   // local379
    {"us_leave",true,GA_13D9440,0,GA_44B090,reinterpret_cast<void *>(&hook_us_leave),reinterpret_cast<void **>(&next_us_leave),0},
    {"us_update",true,GA_13D9458,0,GA_44ED30,reinterpret_cast<void *>(&hook_us_update),reinterpret_cast<void **>(&next_us_update),0},
    {"hire",false,GA_2DAB40,0,GA_335C20,reinterpret_cast<void *>(&hook_hire),reinterpret_cast<void **>(&next_hire),0}};   // local380
static bool enabled_in_ini() {
    std::wstring ini=game_folder()+L"\\AI_TacticsMod\\기능설정.ini";
    return GetPrivateProfileIntW(L"scenario_editor",L"enabled",0,ini.c_str())!=0;
}
static bool find_layout() {
    HMODULE module=GetModuleHandleW(L"SAN14_Layout.dll");
    auto get_api=module?reinterpret_cast<GetLayoutApi>(GetProcAddress(module,"SAN14LayoutGetApi")):nullptr;
    const San14LayoutApiV1 *api=get_api?get_api(san14_layout_abi):nullptr;
    if(!api || api->version!=san14_layout_abi || api->size<offsetof(San14LayoutApiV1,ui_enable)+sizeof(void *))return false;
    if(!api->hook_call || !api->hook_vtable || !api->hook_state || !api->hook_owner_state || !api->log ||
       !api->overlay_subscribe || !api->wndproc_subscribe || !api->wndproc_bind)return false;   // v4 panel: overlay + window procedure services
    layout=api;
    if(api->ga_table) {unsigned count=0;const uint32_t *t=api->ga_table(&count);ga::adopt(t,count);}
    return true;
}
static volatile LONG states_logged;
static bool __cdecl SAN14EditorReady() {
    if(!image || !layout)return false;
    const int s=layout->hook_owner_state(Owner);
    if(!InterlockedExchange(&states_logged,1)) {   // first title frame: every hook's state, 3 bits each, 10 per line (one refusal rolls back the owner)
        const unsigned count=static_cast<unsigned>(sizeof(hook_rows)/sizeof(hook_rows[0]));
        for(unsigned first=0;first<count;first+=10) {
            unsigned bits=0;
            for(unsigned i=first;i<count && i<first+10;++i)bits|=(static_cast<unsigned>(layout->hook_state(hook_rows[i].handle))&7u)<<(3*(i-first));
            editor_log("scenario_editor_hook_states",static_cast<unsigned>(s)|(first<<8),bits);
        }
        unsigned cap_bits=0;for(unsigned k=0;k<sedit::FormationFields;++k)cap_bits|=(static_cast<unsigned>(caps::handles[k]>0?layout->hook_state(caps::handles[k]):7)&7u)<<(3*k);
        editor_log("scenario_editor_caps",caps::raised()?1u:0u,cap_bits);
        unsigned limit_bits=0;for(unsigned k=0;k<4;++k)limit_bits|=(static_cast<unsigned>(limits::handles[k]>0?layout->hook_state(limits::handles[k]):7)&7u)<<(3*k);
        editor_log("scenario_editor_limits",(limits::hooked()?1u:0u)|(limits::constants()?2u:0u)|(palette::available()?4u:0u)|(limits::asked?8u:0u),limit_bits);   // v9; no 8 = not asked for yet (s68)
    }
    return s==LAYOUT_STATE_INSTALLED || s==LAYOUT_STATE_CHAINED;
}
// Title row pressed (Convenience title frame, title phase 0x13); the caller then runs the original new game handler 4A6140, whose list
// enter (hook_list_enter) starts the chain.
static bool __cdecl SAN14EditorTitleRequest() {
    if(!SAN14EditorReady())return false;
    InterlockedExchange(&session::stage,0);
    InterlockedExchange64(&session::requested_at,static_cast<LONG64>(now_ms()));
    InterlockedExchange(&session::requested,1);
    editor_log("scenario_editor_requested");
    return true;
}
// Title menu idle: the title has been the top state in its menu phase 0x13 for 2 s without a break (native_ccz_title.inl). Between two
// setup screens the title is the top state for a frame or two only, and during the game start its phase is 0xF, so the list was left,
// never opened or the start failed: the next 새로시작 is a normal one.
static void __cdecl SAN14EditorTitleIdle() {
    if(!InterlockedCompareExchange(&session::requested,0,0))return;
    if(now_ms()-static_cast<ULONGLONG>(InterlockedCompareExchange64(&session::requested_at,0,0))<500)return;
    drop_request(2);
}
// v4: true while an edit session's panel stands (the edit frame renews a 300 ms heartbeat; a fault, a dialog over the map or the session
// end lets it lapse). Convenience hides its own strategy-screen parts (advisor briefing, 탐색/포상위임) while it is true.
static bool __cdecl SAN14EditorSessionActive() {return panel::live();}
// ui1210-43 (user 2026-12-10 「역제안대로 해줘」): the trait a post (kind 0) or a treasure (kind 1) gives through the editor (PostTrait /
// TreasureTrait), 0 = none; the 명품 board in SAN14_Convenience.dll shows it (item.extra_trait below; absent = no trait).
static unsigned __cdecl SAN14EditorExtraTrait(unsigned kind,unsigned id) {   // hooks not standing = the trait is not given
    if(!posts::hooked())return 0;
    return kind==0?posts::read(id):kind==1?posts::read_item(id):0u;
}
// 2026-12-12: the editor's side of its links to Convenience, offered on SAN14_Host.dll's service broker (service_contracts.h); the tables
// call the functions above, which were exports until public v18.4 (refactor stage 3). No C++ exception may leave a contract entry (another
// DLL, another CRT): each catches and gives the contract's "nothing" answer.
static bool __cdecl title_ready() {try {return SAN14EditorReady();} catch(...) {return false;}}
static bool __cdecl title_request() {try {return SAN14EditorTitleRequest();} catch(...) {return false;}}
static void __cdecl title_idle() {try {SAN14EditorTitleIdle();} catch(...) {}}
static bool __cdecl session_active() {try {return SAN14EditorSessionActive();} catch(...) {return false;}}
static unsigned __cdecl extra_trait(unsigned kind,unsigned id) {try {return SAN14EditorExtraTrait(kind,id);} catch(...) {return 0;}}
static const San14EditorSessionV1 session_table={sizeof(San14EditorSessionV1),&session_active};
static const San14TitleEntryV1 title_entry={sizeof(San14TitleEntryV1),&title_ready,&title_request,&title_idle};
static const San14ItemTraitV1 trait_entry={sizeof(San14ItemTraitV1),&extra_trait};
static void offer_services() {
    const San14HostApiV1 *broker=host_services::host();
    if(!host_services::available(broker)) {editor_log("scenario_editor_services_missing",0,0);return;}   // no SAN14_Host.dll: no title row, no marks, no traits in Convenience
    const int a=broker->svc_provide(Owner,SAN14_SVC_EDITOR_SESSION,san14_editor_session_version,&session_table,sizeof(session_table));
    const int b=broker->ext_add(Owner,SAN14_EXT_TITLE_MENU,san14_title_menu_version,&title_entry,sizeof(title_entry));
    const int c=broker->ext_add(Owner,SAN14_EXT_ITEM_TRAIT,san14_item_trait_version,&trait_entry,sizeof(trait_entry));
    editor_log("scenario_editor_services",(a>0?1u:0u)|(b>0?2u:0u)|(c>0?4u:0u),0);
}
extern "C" __declspec(dllexport) bool __cdecl SAN14EditorInitialize(uint32_t abi) {
    if(abi!=san14_layout_abi || image)return false;
    if(!enabled_in_ini() || !find_layout())return false;
    image=reinterpret_cast<Obj>(GetModuleHandleW(nullptr));
    InitializeCriticalSection(&edit_lock);InitializeCriticalSection(&library::scan_lock);
    marks::reset_world();
    const unsigned ids[]={GA_32F795,GA_33843C,GA_32F4D0,GA_3387D1,GA_338390,GA_32BC37,GA_337D00,GA_32BE56,GA_337FE0,GA_13E8588,GA_506AE0,
        GA_13E9610,GA_50D050,GA_141F958,GA_60E7A0,GA_13E80A8,GA_50D790,GA_535D90,GA_141EAD8,GA_60F210,GA_141F838,GA_60B660,GA_13D9438,GA_44C340,
        GA_13D9440,GA_44B090,GA_13D9458,GA_44ED30,GA_572670,GA_572490,GA_11040,GA_32D520,GA_40CE0,GA_18D8C0,GA_871600,GA_876580,GA_1BB6D50,
        GA_2780F60,GA_331780,GA_1B9D4F0,GA_C1638,GA_2DA030,GA_33F140,GA_923C60,GA_16E4C0,GA_16E550,GA_16E5E0,GA_16E670,
        GA_2B24D0,GA_2B4AA0,GA_2B4A10,GA_2B4B30,GA_2AC010,GA_93480,GA_2AD340,GA_2AD3E0,GA_13DA3C0,GA_44BAD0,GA_28CBE0,GA_505E20,GA_505A10,GA_1BB6D48,
        GA_2DAB40,GA_335C20,GA_BDF60,GA_D4260,GA_3210E0,GA_32D2A0,GA_BB2E0,GA_D4210};
    for(unsigned id:ids)if(!GA(id)) {editor_log("scenario_editor_unresolved",id,0);image=nullptr;return false;}
    offer_services();   // 2026-12-12: session, title row and item traits on SAN14_Host.dll's service broker (the loader starts Host before the editor)
    const uint32_t flags=LAYOUT_CHAIN_OK|LAYOUT_ALL_OR_NONE;
    unsigned ok=0;
    for(HookRow &r:hook_rows) {
        *r.next=image+GA(r.target);   // a call before the manager installs still reaches the game
        r.handle=r.vtable?layout->hook_vtable(Owner,GA(r.site)+r.offset,GA(r.target),r.fn,r.next,flags)
                        :layout->hook_call(Owner,GA(r.site),GA(r.target),r.fn,r.next,flags);
        if(r.handle>0)++ok;
    }
    editor_log("scenario_editor_init",ok,static_cast<unsigned>(sizeof(hook_rows)/sizeof(hook_rows[0])));
    if(ok==sizeof(hook_rows)/sizeof(hook_rows[0])) {caps::install();posts::install();post_list::install();}   // v7, own owners (a refusal keeps the editor); limits:: at its first op
    return ok==sizeof(hook_rows)/sizeof(hook_rows[0]);
}
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH) {self_module=instance;DisableThreadLibraryCalls(instance);}
    return TRUE;
}
