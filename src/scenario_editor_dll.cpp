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
#include <psapi.h>
#include <imm.h>
#include <d3d11.h>
#include <dxgi.h>
#include <dinput.h>
#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdio.h>
#include <algorithm>
#include <atomic>
#include <map>
#include <memory>
#include <string>
#include <thread>
#include <vector>
#include <deque>
#include "game_addresses.h"
#include "layout_api.h"
#include "fail_note.h"
#include "editor_save_mark.h"
#include "scenario_editor_rows.h"
#include "host_links.h"   // service_contracts.h: terrain.marks v2 (taken), editor.session / title.menu / item.extra_trait (offered)
#include "scenario_editor_model.h"
#include "scenario_editor_ground.h"   // te1222: the ground ops in tables
#include "scenario_editor_audit.h"
#include "scenario_start_model.h"
#include "scenario_editor_search.h"
#include "scenario_editor_names.h"
#include <unordered_map>
#include <cmath>
#include "area_shape_model.h"      // baseid-71 the new screen
#include "scenario_editor_icons.h"
#include "scenario_editor_pins.h"
#include "scenario_editor_shapes.h"   // te1222 the pictures of the terrain page
#include "advisor_face_files.h"   // baseid-69 portraits
#include "scenario_editor_terrain.h"   // baseid-76 the pictures of the palette
#include "encircle_outline.h"
#include "route_display_vs.h"
#include "encircle_ps.h"
#include "build_retry.h"
#include "scenario_editor_march.h"   // te1222-39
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
#ifdef SEDIT_HARNESS
static bool harness_hooks=true;   // false: another mod stands in the way of every hook and table (tests/scenario_editor_panel_harness.cpp)
static int harness_key;   // the key held during a check (the real keyboard does not reach it)
static bool harness_button;   // the left button is held all the while (scenario_editor_stress_checks.inl)
static bool key_down(int vk) {return vk==harness_key || (vk==VK_LBUTTON && harness_button);}
#else
static bool key_down(int vk) {return (GetAsyncKeyState(vk)&0x8000)!=0;}
#endif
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
// edui1227-35: a virus scanner or a sync program holds a file for a moment. Only what the player asked for waits, and 240 ms in all: a page that is drawn never does.
static thread_local unsigned patience;static unsigned waited;
struct Patient {const unsigned was=patience;Patient() {if(!was)patience=12;}~Patient() {if(!was)patience=0;}Patient(const Patient &)=delete;Patient &operator=(const Patient &)=delete;};
static bool wait_for_file() {if(!patience)return false;--patience;++waited;Sleep(20);return true;}
static bool read_file(const std::wstring &path,std::string &out) {
    out.clear();HANDLE f=INVALID_HANDLE_VALUE;
    for(unsigned k=0;k<6;++k) {
        f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
        if(f!=INVALID_HANDLE_VALUE || GetLastError()!=ERROR_SHARING_VIOLATION || !wait_for_file())break;
    }
    return read_handle(f,out);
}
static bool held_away(const std::wstring &path) {return GetFileAttributesW(path.c_str())!=INVALID_FILE_ATTRIBUTES;}   // edui1227-35: asked after read_file failed: it is there and another program holds it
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
    if(ok)for(unsigned k=0;k<6;++k) {   // edui1227-35: as in read_file
        ok=MoveFileExW(temp.c_str(),path.c_str(),MOVEFILE_REPLACE_EXISTING)!=0;if(ok || (GetLastError()!=ERROR_SHARING_VIOLATION && GetLastError()!=ERROR_ACCESS_DENIED) || !wait_for_file())break;
    }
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
// ---- original scenario files
using PathFn=long long(__fastcall *)(unsigned,char *,unsigned *);
static long long original_path(unsigned id,std::string &path,unsigned *key) {
    if(!image) {path.clear();if(key)*key=0;return 0;}   // the drawn checks press 세력 데려오기 without a game
    char buffer[0x1000]{};unsigned k=0;
    long long r=fn<PathFn>(GA_32F4D0)(id,buffer,&k);
    buffer[sizeof(buffer)-1]=0;path=buffer;
    if(key)*key=k;
    return r;
}
struct DlcBody {bool on=false;unsigned state=0;};   // the original reads this file, and so our copy of it, through its DLC stream
// Always gives the plain file. Without the DLC the original gives no path, so nothing is read.
static bool read_original(int base,std::string &bytes,DlcBody *body=nullptr) {
    std::string path;DlcBody d;d.on=original_path(static_cast<unsigned>(base),path,&d.state)==1;
    if(body)*body=d;
    if(path.empty() || !read_file_a(path,bytes))return false;
    if(d.on)sedit::dlc_stream(bytes,d.state);
    return sedit::scenario_header_ok(bytes);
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
static volatile LONG right_pass;   // baseid-32: the right button is the map menu's until the cursor is dragged with it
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
            if(!InterlockedCompareExchange(&right_pass,0,0))m->rgbButtons[1]=0;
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
                else if(data[i].dwOfs==DIMOFS_BUTTON1 && !InterlockedCompareExchange(&right_pass,0,0))data[i].dwData=0;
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
namespace years {static void install();}
#include "scenario_editor_art.h"
#include "scenario_form_art.h"   // edui1228-6
#include "scenario_editor_face_art.h"
#include "scenario_editor_face_screens.h"
#include "scenario_editor_share.inl"   // map1224-42: the pictures that come with a scenario
namespace people {static unsigned complete(sedit::Scenario &s,const std::vector<sedit::Op> *tags=nullptr);}   // scenario_editor_people_hooks.inl
#include "scenario_editor_import.inl"   // map1224-42: shared folders of changed game files
#include "scenario_editor_packs.inl"   // map1224-57·59
namespace library {
struct Slot {bool used=false;int base=0;std::wstring file,name;unsigned shown_add=0;};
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
static unsigned put_body(std::string &bytes,const std::string &line) {   // 0 = the body of the file is the maker's now
    size_t head=0;std::string plain;if(!scenario_body::unpack(bytes,head,plain))return 9;
    const std::string before=plain;const unsigned r=scenario_body::apply_line(plain,line);
    if(r==scenario_body::Good && plain!=before)bytes=scenario_body::pack(bytes.substr(0,head),plain);
    return r;
}
static bool build_cache(const sedit::Scenario &s,unsigned n,const std::wstring &target,std::wstring &name,const std::wstring &notice) {
    std::string bytes;DlcBody body;std::wstring body_notice;
    if(!read_original(s.base,bytes,&body))return false;
    if(s.base_check && sedit::file_check(bytes)!=s.base_check)editor_log("scenario_editor_base_changed",n,static_cast<unsigned>(s.base));
    if(!s.body.empty())if(const unsigned r=put_body(bytes,s.body)) {   // map1224-42: a scenario that was made in the game's own file
        editor_log("scenario_editor_body_refused",n,r);
        const std::wstring intro=std::wstring(r==scenario_body::OtherOriginal?L"[이 PC의 원본 시나리오가 만든 사람의 원본과 달라 원본 그대로 열립니다. Steam 파일 검사로 원본을 되돌리세요] ":L"[공유 파일의 내용이 손상되어 원본 그대로 열립니다. 파일을 다시 받으세요] ");
        body_notice=intro;
    }
    name=s.name.empty()?sedit::header_name(bytes):s.name;
    std::wstring intro=s.intro.empty()?sedit::header_intro(bytes):s.intro;if(!notice.empty() || !body_notice.empty())intro=(body_notice+notice+intro).substr(0,sedit::IntroChars);   // map1224-47: said before it is opened
    int faces[sedit::HeaderFaces];for(unsigned i=0;i<sedit::HeaderFaces;++i)faces[i]=s.faces[i];
    {std::vector<sedit::Op> none;share::seat(none,faces,s.face_tags);}
    if(!sedit::patch_scenario_header(bytes,n,name,intro,s.year,s.fact,faces,sedit::shown_add_of(s.edits.ops),s.month))return false;   // v6: year, 사실/가상 in the list; local403 portraits
    if(s.faces[0]>=0 || s.faces[1]>=0 || s.faces[2]>=0) {   // local403: the list header holds the chosen portraits (a = number | wrong << 16)
        unsigned wrong=0;for(unsigned i=0;i<sedit::HeaderFaces;++i)if(faces[i]>=0 && sedit::header_face(bytes,i)!=static_cast<unsigned>(faces[i]))++wrong;
        editor_log("scenario_editor_faces",n|(wrong<<16),static_cast<unsigned>(sedit::header_face(bytes,0))|(static_cast<unsigned>(sedit::header_face(bytes,1))<<16));
    }
    if(body.on)sedit::dlc_stream(bytes,body.state);   // redirect() returns the DLC kind and this start value with the copy's path
    return write_file(target,bytes);
}
// map1223-80 (user 「미리 캐싱할 수 없나?」): a map scenario's text (240,000 ops) took 0.15 s to read each time - for the list, again for every new
// game and load. The list reads every file first, so what it read is kept: the same bytes give the same scenario. Small files are read as before.
static bool parsed(const std::string &text,sedit::Scenario &out) {
    constexpr size_t From=65536,Kept=48;struct Read {uint64_t check=0;size_t size=0,used=0;std::shared_ptr<const sedit::Scenario> s;};
    static std::vector<Read> reads;static size_t turn;static SRWLOCK lock=SRWLOCK_INIT;
    if(text.size()<From)return sedit::parse_scenario(text,out);
    const uint64_t check=sedit::file_check(text);std::shared_ptr<const sedit::Scenario> have;
    AcquireSRWLockExclusive(&lock);for(Read &r:reads)if(r.check==check && r.size==text.size()) {r.used=++turn;have=r.s;break;}ReleaseSRWLockExclusive(&lock);
    if(have) {out=*have;return true;}
    if(!sedit::parse_scenario(text,out))return false;
    try {have=std::make_shared<const sedit::Scenario>(out);} catch(...) {return true;}
    AcquireSRWLockExclusive(&lock);
    try {
        if(reads.size()>=Kept)reads.erase(std::min_element(reads.begin(),reads.end(),[](const Read &a,const Read &b) {return a.used<b.used;}));
        Read r;r.check=check;r.size=text.size();r.used=++turn;r.s=have;reads.push_back(std::move(r));
    } catch(...) {}
    ReleaseSRWLockExclusive(&lock);return true;
}
static void scan() {
    EnterCriticalSection(&scan_lock);
    InterlockedExchange64(&last_scan,static_cast<LONG64>(now_ms()));
    struct Found {std::wstring file;sedit::Scenario s;uint64_t check=0;bool good=false;};
    import_old::look();packs::look();share::look();share::sweep();
    std::vector<Found> read,found;unsigned unreadable=0,missing=0,overflow=0,written=0;
    const std::wstring dir=share_folder();
    WIN32_FIND_DATAW fd{};
    HANDLE h=FindFirstFileW((dir+L"\\*"+ShareExtension).c_str(),&fd);
    if(h!=INVALID_HANDLE_VALUE) {
        do {
            if(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)continue;
            Found f;f.file=fd.cFileName;read.push_back(std::move(f));
        } while(FindNextFileW(h,&fd));
        FindClose(h);
    }
    // ships1226-19 (user 「멈춤 조사」): the first look of a run waited 5 s for the map scenarios; up to four files are read at once.
    std::atomic<size_t> next{0};
    const auto work=[&] {for(size_t i;(i=next++)<read.size();)try {
        Found &f=read[i];std::string text;if(read_file(dir+L"\\"+f.file,text) && parsed(text,f.s)) {f.check=sedit::file_check(text);f.good=true;}
    } catch(...) {}};
    {std::vector<std::thread> hands;try {for(unsigned k=0;k<3 && k+1<read.size();++k)hands.emplace_back(work);} catch(...) {}   // fewer hands do
     work();for(auto &t:hands)t.join();}
    for(Found &f:read)if(!f.good)++unreadable;else if(!packs::hidden(f.file,f.check))found.push_back(std::move(f));
    std::sort(found.begin(),found.end(),[](const Found &a,const Found &b){return a.file<b.file;});
    std::vector<std::wstring> names;std::vector<size_t> visible;std::vector<uint64_t> stamps;
    for(size_t i=0;i<found.size();++i) {
        uint64_t stamp=base_stamp(found[i].s.base);
        if(!stamp) {++missing;continue;}   // its original scenario is not on this PC (DLC): hidden
        visible.push_back(i);names.push_back(found[i].file);stamps.push_back(stamp);
    }
    std::string number_text;const bool unread=!read_file(numbers_path(),number_text) && held_away(numbers_path());
    std::vector<std::pair<unsigned,std::wstring>> given=sedit::parse_numbers(number_text);
    if(unread)for(unsigned n=sedit::FirstNumber;n<=sedit::LastNumber;++n)if(slots[n].used)given.push_back({n,slots[n].file});   // edui1227-35: the numbers of a moment ago stay
    const std::vector<unsigned> numbers=sedit::assign_numbers(names,given);
    std::unique_ptr<Slot[]> fresh(new Slot[sedit::LastNumber+1]);
    std::vector<std::pair<unsigned,std::wstring>> rows;bool shown=false;
    for(size_t k=0;k<visible.size();++k) {
        const unsigned n=numbers[k];if(!n) {++overflow;continue;}
        const Found &f=found[visible[k]];
        const std::wstring notice=share::notice(f.s);
        const uint64_t sig=((f.check^stamps[k])*1099511628211ull+n)*1099511628211ull^(notice.empty()?0u:sedit::tag_text(notice,2166136261u));
        const std::wstring target=cache_file(n);
        std::wstring name=f.s.name;
        bool ok=cache_sig[n]==sig && GetFileAttributesW(target.c_str())!=INVALID_FILE_ATTRIBUTES;
        if(!ok) {ok=build_cache(f.s,n,target,name,notice);if(ok)++written;}
        if(!ok) {cache_sig[n]=0;++missing;continue;}
        cache_sig[n]=sig;
        Slot &s=fresh[n];s.used=true;s.base=f.s.base;s.file=f.file;s.name=name;s.shown_add=sedit::shown_add_of(f.s.edits.ops);shown=shown || s.shown_add;
        rows.push_back({n,f.file});
    }
    const std::string out=sedit::serialize_numbers(rows);
    if(out!=number_text && !unread)write_file(numbers_path(),out);
    for(unsigned n=sedit::FirstNumber;n<=sedit::LastNumber;++n)if(!fresh[n].used) {cache_sig[n]=0;DeleteFileW(cache_file(n).c_str());}
    AcquireSRWLockExclusive(&slot_lock);
    for(unsigned n=0;n<=sedit::LastNumber;++n)slots[n]=fresh[n];
    ReleaseSRWLockExclusive(&slot_lock);
    if(shown)years::install();   // the save list, before any game of it was started
    ++scans;
    editor_log("scenario_editor_scan",static_cast<unsigned>(rows.size())|(written<<16),unreadable|(missing<<8)|(overflow<<16));
    LeaveCriticalSection(&scan_lock);
}
static void maybe_rescan() {
    if(now_ms()-static_cast<ULONGLONG>(InterlockedCompareExchange64(&last_scan,0,0))>1500)scan();
}
static bool lookup(unsigned n,Slot &out) {
    if(!sedit::list_number(n))return false;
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
static bool full() {   // no number is left for another scenario
    bool all=true;AcquireSRWLockShared(&slot_lock);for(unsigned n=sedit::FirstNumber;n<=sedit::LastNumber;++n)all=all && (slots[n].used || !sedit::list_number(n));ReleaseSRWLockShared(&slot_lock);return all;
}
static unsigned shown_add_of_save(const wchar_t *a,const wchar_t *b) {   // map1224-16: the two short names in the head of a save
    std::vector<sedit::NamedAdd> list;
    AcquireSRWLockShared(&slot_lock);
    for(unsigned n=sedit::FirstNumber;n<=sedit::LastNumber;++n)if(slots[n].used)list.push_back({slots[n].name,slots[n].shown_add});
    ReleaseSRWLockShared(&slot_lock);
    return sedit::save_shown_add(list,a,b);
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
static void add_cells(Shot &s,unsigned person) {   // traits1227: the numbers of ours beside his slots
    add(s,reinterpret_cast<uint8_t *>(sedit::extra_cells(person)),0,sedit::ExtraCellBytes);add(s,reinterpret_cast<uint8_t *>(sedit::tactic_cells(person)),0,sedit::TacticCellBytes);
}
static void add_new_person(Shot &s,const sedit::World &w,unsigned n) {   // te1223: all apply_person_new and the pages write of him, and his place in number -> person
    uint8_t *p=sedit::new_person_slot(w,n);if(!p)return;
    add(s,p,0x10,0x198-0x10);add(s,p,0x1B8,0x18);add(s,p,0x1EC,4);add(s,w.root,sedit::off::PersonNumbers+n*8,8);
    add_cells(s,n);
}
static void take(const sedit::World &w,Shot &s) {
    using namespace sedit;
    for(unsigned f=1;f<=MaxForce;++f) {
        uint8_t *o=force_at(w,f);
        add(s,o,off::ForceRuler,off::ForceKingdom+1-off::ForceRuler);   // ruler, favour row, rank, kingdom
        add(s,o,off::ForceAdvisor,2);add(s,o,CouncilAt,CouncilRows*CouncilStep);add(s,o,AdvisorWaitAt,2);add(s,o,off::ForceAllianceBase,MaxForce+1);add(s,o,off::ForceBooks,31*2);
    }
    for(unsigned c=1;c<=MaxCorps;++c)add(s,corps_raw(w,c),off::CorpsForce,0x1B);   // local391: dead records too (a new corps takes one)   // v11: the whole record a new corps clears (+0x10..+0x2A)
    // v6: gold .. morale (빈 성으로 empties troops, wounded, morale); building owner + durability (+0x13..+0x15)
    for(unsigned b=1;b<=LastCity;++b) {uint8_t *o=base_at(w,b);if(!o)continue;   // new gates too: settle_seats gives them a 태수
        add(s,o,off::BaseGovernor,3);add(s,o,off::BaseGold,off::BaseMorale+1-off::BaseGold);if(city_number(b))add(s,o,DraftOfficerAt,4);}   // baseid-95: 모병, 훈련
    for(unsigned id=1;id<=MaxBuilding;++id)add(s,building_at(w,id),off::BuildingOwner,3);
    for(unsigned id=1;id<=MaxTreasure;++id)add(s,treasure_at(w,id),off::TreasureOwner,off::TreasurePicture-off::TreasureOwner);   // owner .. state
    for(unsigned a=1;a<=MaxArea;++a) {uint8_t *o=area_at(w,a);add(s,o,off::AreaInitBase,4);add(s,o,off::AreaInitialForce,1);}   // local378: +0x34 and +0x35; baseid-95: 지역 담당관 +0x36
    for(unsigned slot=0;slot<=person_room.last_slot;++slot) {   // v5: the years too (a revive may fix them in the same step); the ties as well: a dead officer leaves every list (forget_dead)
        add(s,person_slot(w,slot),off::PersonSpouse,off::PersonLoyalty+1-off::PersonSpouse);add(s,person_slot(w,slot),off::PersonAppear,6);
        add(s,person_slot(w,slot),PersonTakenFrom,4);   // baseid-89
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
// (등장·생년·졸년, 혈연, 친애·혐오, 신분 ... 전법 +0x139). v6: to +0x183 (진형 +0x12C, 주의 +0x14C, 정책 +0x14D, 정책 Lv +0x182). te1223: from +0x10 (번호, 이름, 얼굴, 성별).
constexpr unsigned PersonBytesFrom=0x10,PersonBytesTo=0x184,PersonMeritBytes=8;   // +0x1BC..+0x1C3: rank, merit, bonus choices
// v5 keyed step (definitions, relations): the raw bytes it wrote (pieces) and the ops it replaced in the edit set.
struct KeyedPrev {sedit::OpKind kind;uint32_t a,b;bool had;sedit::Op prev;};
struct PersonKept {unsigned person;std::vector<uint8_t> bytes;uint8_t merit[PersonMeritBytes];std::vector<sedit::ExtraCell> cells,tactics;};   // baseid-79: one change for several officers
// edui1227-35: a brush takes ops out of the list and 되돌리기 put them back at its end; the steps before it look for their own op at the end and left it there. A step on the map keeps how the
// list was: what it replaced or took away, by place. The rest is what the list has now, in the same order.
struct ListBefore {
    struct Row {size_t at;bool replaced;sedit::Op op;};
    size_t size=0;std::vector<Row> rows;bool known=false;
    static bool same(const sedit::Op &x,const sedit::Op &y) {return x.kind==y.kind && x.a==y.a && x.b==y.b && x.c==y.c;}
    std::vector<sedit::Op> of(const std::vector<sedit::Op> &now) const {
        std::vector<sedit::Op> v;v.reserve(size);size_t j=0,r=0;
        for(size_t i=0;i<size;++i) {
            if(r<rows.size() && rows[r].at==i) {v.push_back(rows[r].op);if(rows[r].replaced)++j;++r;}
            else if(j<now.size())v.push_back(now[j++]);else return {};
        }
        return v;
    }
    void keep(const std::vector<sedit::Op> &was,const std::vector<sedit::Op> &now) {
        size=was.size();rows.clear();size_t j=0;
        for(size_t i=0;i<was.size();++i) {
            if(j<now.size() && same(was[i],now[j])) {++j;continue;}
            const bool in_place=j<now.size() && was[i].kind==now[j].kind && was[i].a==now[j].a;
            rows.push_back({i,in_place,was[i]});if(in_place)++j;
        }
        const std::vector<sedit::Op> back=of(now);known=back.size()==was.size() && std::equal(back.begin(),back.end(),was.begin(),same);
        if(!known) {rows.clear();for(size_t i=0;i<was.size();++i)rows.push_back({i,false,was[i]});known=true;}
    }
};
struct Undo {ListBefore list;std::vector<UndoCell> cells;std::vector<PersonKept> people;std::unique_ptr<snap::Shot> shot;size_t ops_before=0;size_t ops_added=1;
    int person=-1;unsigned field=0;std::vector<uint8_t> person_bytes;uint8_t person_merit[PersonMeritBytes]={};bool tail_had=false;sedit::Op tail_prev{};
    std::unique_ptr<snap::Shot> raw;std::vector<KeyedPrev> keyed;
    unsigned made=0;   // map1225-4: this step made the thing (AboutKind) for an officer (scenario_editor_make.inl)
    bool tail=false;sedit::Op tail_key{};bool bundle=false;   // bundle (baseid-86): edits of many kinds at once, all_ops = the list before
    bool moved=false;std::vector<unsigned> move_cells;unsigned move_area=0;size_t move_at=static_cast<size_t>(-1);sedit::Op move_prev{};
    bool whole=false,fresh_area=false,removed=false,gates=false,joined=false;unsigned gone=0,stood=0;std::vector<sedit::Op> all_ops;
    bool places=false;std::vector<unsigned> place_areas;std::vector<uint8_t> stood_areas,stood_bases;std::vector<uint16_t> walled;   // te1222-31: a preset's places (scenario_editor_preset_places.inl)
    std::shared_ptr<const sedit::LateState> late;};   // late (baseid-129): the state in front of the first newforce, with all_ops
      // baseid-38 gone / stood: the base that went out of use / the city that stands
     // baseid-17·23 centre move, gate turn / angle (move_at: the op a gate angle replaced): raw holds the cells' terrain / building id, the centre and the building cell   // v6 tail-joined value step (거점 값, 등장 도시, 명품 주인): raw bytes + tail_had / tail_prev
static std::vector<Undo> undo;
static bool stroke_open;
static std::vector<sedit::Op> stroke_ops;   // the list when the open stroke began
static unsigned dirty;               // edits since the last save
static unsigned undone;              // edui1227: how often 되돌리기 took something back
static unsigned change_serial;       // te1222: every change of the edit list or the map, 되돌리기 too (never the same twice)
static void reset_current(int id) {++change_serial;current=sedit::EditSet();current.name=L"";current.base=id;undo.clear();stroke_open=false;dirty=0;sedit::late_state().reset();}
}
// 「정도」을 -> 「정도」를: the particle after a quoted name goes by the name's last sound (names come from the game and from the player), and so does every
// 을(를) and (으)로. After a name only a particle that stands alone (a space, a comma or the end after it) is touched; a word that ends in something else than a
// Korean syllable or a digit keeps what was written.
static std::wstring josa(std::wstring t) {
    static const struct {const wchar_t *as,*closed,*open;} pairs[]={{L"을(를)",L"을",L"를"},{L"은(는)",L"은",L"는"},{L"이(가)",L"이",L"가"},{L"과(와)",L"과",L"와"},{L"(으)로",L"으로",L"로"},
        {L"을",L"을",L"를"},{L"를",L"을",L"를"},{L"은",L"은",L"는"},{L"는",L"은",L"는"},{L"이",L"이",L"가"},{L"가",L"이",L"가"},{L"과",L"과",L"와"},{L"와",L"과",L"와"},{L"으로",L"으로",L"로"},{L"로",L"으로",L"로"}};
    constexpr size_t Both=5;   // the first five name both forms and stand anywhere
    const auto end_of=[](wchar_t c) {   // -1 unknown, 0 open, 8 = ㄹ, the others closed
        static const int digit[10]={21,8,0,16,0,0,1,8,8,0};
        return c>=0xAC00 && c<=0xD7A3?(c-0xAC00)%28:c>=L'0' && c<=L'9'?digit[c-L'0']:-1;
    };
    const auto put=[&](size_t at,size_t i,int end){const auto &p=pairs[i];const bool ro=p.open[0]==L'로';t.replace(at,wcslen(p.as),end && !(ro && end==8)?p.closed:p.open);};
    for(size_t i=0;i<Both;++i)for(size_t at=t.find(pairs[i].as,1);at!=std::wstring::npos;at=t.find(pairs[i].as,at+1)) {
        const int end=end_of(t[at-1]==L'」' && at>1?t[at-2]:t[at-1]);if(end>=0)put(at,i,end);
    }
    for(size_t at=t.find(L'」',1);at!=std::wstring::npos;at=t.find(L'」',at+1)) {
        const int end=end_of(t[at-1]);if(end<0)continue;
        for(size_t i=Both;i<std::size(pairs);++i) {
            const size_t n=wcslen(pairs[i].as);if(t.compare(at+1,n,pairs[i].as))continue;
            const wchar_t next=at+1+n<t.size()?t[at+1+n]:L' ';if(next!=L' ' && next!=L',' && next!=L'.' && next!=L'\n')continue;
            put(at+1,i,end);break;
        }
    }
    return t;
}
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
static std::wstring quick_file;   // map1223-57: the scenario whose quick map was made at the last save (the save panel says so)
static std::wstring base_intro,edit_intro;
static bool intro_edited;
static unsigned base_year,year,base_month,month;
static int base_fact=-1,fact=-1;
static int faces[sedit::HeaderFaces]={-1,-1,-1};static unsigned base_faces[sedit::HeaderFaces]={sedit::FaceNone,sedit::FaceNone,sedit::FaceNone};   // local403 list portraits
static bool blocked;
static std::wstring message;
static ULONGLONG message_at;
static void say(const std::wstring &text) {message=josa(text);message_at=now_ms();}
}
static const uint8_t cost_cache_clear_bytes[23]={0x48,0x8B,0x3D,0xB1,0xBE,0xAD,0x01,0x48,0x81,0xC7,0xC0,0x00,0x00,0x00,0x33,0xC0,0xB9,0x40,0x42,0x0F,0x00,0xF3,0xAA};
// Same clear as 부동산 개발 (native_terrain_edit.inl): the original path cost cache keeps the old terrain cost otherwise.
static void clear_cost_cache() {
    if(!image || ga::mcmp(image,GA_C1638,0,cost_cache_clear_bytes,sizeof(cost_cache_clear_bytes)))return;
    Obj cache=pointer(image,GA(GA_1B9D4F0));
    if(cache)memset(cache+0xC0,0,500u*500u*4u);
}
static Obj scene() {return image?pointer(image,GA(GA_1BB6D50)):nullptr;}
static bool lines_moved;       // the game's white-line table was made from a map with moved cells: the original makes it once per run, so the next game needs it again
static bool recolor_pending;   // v8: an area owner / cell change waits for recolor_areas (stroke end, end of the edit frame)
static bool ps_refresh;   // local379: set by the new-game hook for an edited entry; cleared at the first 세력선택 enter with a scene
// Cursor cell: 18D750 (map frame) writes the raw cell under the mouse to scene +0x2F4B4 and the screen-filtered one to +0x2F4B0 (the ruler
// screen may filter to base cells); the editor uses the raw one.
#ifdef SEDIT_HARNESS
static unsigned harness_hex=sedit::HexCount;
#endif
static unsigned hovered_hex() {
#ifdef SEDIT_HARNESS
    return harness_hex;
#else
    Obj s=scene();if(!s)return sedit::HexCount;
    unsigned raw=dword(s,0x2F4B4);if(raw<sedit::HexCount)return raw;
    unsigned h=dword(s,0x2F4B0);
    return h<sedit::HexCount?h:sedit::HexCount;
#endif
}
// Owner colours after a structural or home base edit: cell owners follow the areas (the start state the original rebuild derives),
// then the original scenario-load refresh of 571B00: 18D8C0(scene, force) per force table entry and the owner redraw flags.
namespace base_ext_hooks {   // the new gates of the running game (native_base_create.inl, included further down)
namespace kept_blocks {static void sweep();static void edit_begin();static void edit_end();struct Edit {Edit() {edit_begin();} ~Edit() {edit_end();}};}   // baseid-48
static void gates_follow(const sedit::World &w);
static void people_known();
static bool gate_values(const sedit::World &w,unsigned n,const std::vector<sedit::Op> &ops);
static void mark_resettled(const std::vector<sedit::Op> &ops);
static void gates_down(const sedit::World &w);
static unsigned gates_up(const sedit::World &w,const std::vector<sedit::Op> &ops);
static bool new_city(const sedit::World &w,unsigned n,unsigned home);
static unsigned cities_now(const sedit::World &w,const std::vector<sedit::Op> &ops);
}
static void refresh_owners() {
    sedit::World w=game_world();
    base_ext_hooks::gates_follow(w);   // edit session / start of a new game only: a new gate belongs to its home city's owner
    unsigned changed=sedit::recompute_owners(w,&edit::current.ops);   // 2026-12-21: 무소속 areas (areaneutral) keep no owner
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
    for(const sedit::Op &o:set.ops)if(o.kind==sedit::OpKind::PaletteDef || o.kind==sedit::OpKind::ForceSet || o.kind==sedit::OpKind::FlagLetter || o.kind==sedit::OpKind::RulerSet ||
        (o.kind==sedit::OpKind::Text && o.b==sedit::TextKingdomName))return true;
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
    if(recolor_logged<12) {++recolor_logged;editor_log("scenario_editor_recolor",recolor_logged,0);}
}
// A new game / load starts on `moved` cells or on the original ones: the table is made again when this map or the last one had moved cells.
static void expect_lines(bool moved) {if(moved || lines_moved)recolor_pending=true;lines_moved=moved;}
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
namespace models {static void refit(const std::vector<unsigned> &cells);}   // 2026-12-21 step 1, below (needs place())
#include "native_duel_stage.inl"   // imjin1226-50: where duels are held on an edited map (own Layout owner)
namespace marks {
static host_links::Terrain terrain;
static void link_log(const char *event,unsigned a,unsigned b) {editor_log(event,a,b);}
static uint8_t original[sedit::HexCount];
using Pending=San14TerrainMark;
static std::vector<Pending> pending;
static std::vector<uint32_t> pending_corners,pending_dabs;   // te1222: corner and small-brush numbers whose value goes over with the next flush (once each: once_each)
static void once_each(std::vector<uint32_t> &v) {if(!std::is_sorted(v.begin(),v.end()))std::sort(v.begin(),v.end());v.erase(std::unique(v.begin(),v.end()),v.end());}
static unsigned world_serial;   // te1222: a new game / load
static unsigned logged;
// 2026-12-04 standalone editor (sync): without 부동산 개발 nothing else runs Convenience's world check, so once marks went
// over in this process the editor keeps the drawing in step - about twice a second, and at once after a new game / load (the old world's
// cells drawn back to the original before the new marks). An ordinary game that never had marks sends nothing.
static bool sent;
static volatile LONG world_changed;
static ULONGLONG last_sync;
// 2026-12-21 terrain-edit v2 step 1 (user 「성중심 옮겨도 성이 뚫어져나오는」, proposal 3.5): the places' 3D objects stand at 189A40, whose
// height is the per-cell cache of the map singleton (*1BB6D50 +0x40 float[48,400], 189B60: a value <= 0 is asked again from the ground,
// BAAF50; San14Library functions.md). The renderer changes the ground and the CPU heightfields but nothing cleared that cache, so a place
// kept the height its cell had when it was first asked. After marks went over (and once the brush has rested 300 ms) the cells they touch
// and their neighbours are cleared and the places whose centre is among them are bound again (models::refit). A new world clears every
// cell ever cleared, after the sync that draws the old world's cells back.
static std::vector<unsigned> refit_cells;static std::vector<uint8_t> refit_noted;   // each cell once (map1223-80)
static std::vector<uint8_t> refit_ever;
static ULONGLONG last_marks;
static void note_refit(unsigned hex) {
    if(hex>=sedit::HexCount)return;
    if(refit_ever.empty())refit_ever.assign(sedit::HexCount,0);
    if(refit_cells.empty())refit_noted.assign(sedit::HexCount,0);
    const auto add=[](unsigned h) {if(h<sedit::HexCount && !refit_noted[h]) {refit_noted[h]=1;refit_ever[h]=1;refit_cells.push_back(h);}};
    unsigned n[6];const unsigned count=sedit::hex_neighbors(hex,n);add(hex);for(unsigned i=0;i<count;++i)add(n[i]);
}
// map1223-61: the costs between area centres too: the last game's map may have been another one (the original clears them once, at its start).
static void reset_world() {clear_cost_cache();memset(original,0xFF,sizeof(original));pending.clear();pending_corners.clear();pending_dabs.clear();++world_serial;InterlockedExchange(&world_changed,1);}
static void note(unsigned hex,unsigned old) {if(hex<sedit::HexCount && original[hex]==0xFF)original[hex]=static_cast<uint8_t>(old);}   // before the change
// 2026-12-21 terrain-edit v2 step 5 (user 「이것도 같이해줘」 on 「비탈에 옮긴 새 성 터를 평평하게 깎는 일」): a cell made a town, city, gate or
// port (15..18) is sent too; the renderer keeps its ground material and stands the place's cells flat (terrain_render pad_on).
static bool sendable(unsigned hex,unsigned next) {
    return sedit::paintable_terrain(next) || (next>=15 && next<=18) || (hex<sedit::HexCount && next==original[hex]);
}
static void queue(unsigned hex,unsigned next,int height=0) {
    if(hex<sedit::HexCount && original[hex]!=0xFF)pending.push_back({hex,static_cast<uint8_t>(next),original[hex],static_cast<int16_t>(height)});
}
// te1221 round 1: the drawing flags of a cell (terrain.marks marks_ex): its TerrainStyle op (edge softness, place pad forced) and the
// map-wide 「성 터 평평하게」 off (TerrainOption). Read at the flush, so an undo that puts an op back sends the flags it had.
static sedit::GroundOps ground_ops;   // the edit list in tables, read once a flush
static uint8_t flags_of(unsigned hex) {
    unsigned f=ground_ops.style[hex]==sedit::GroundOps::None?0u:ground_ops.style[hex]&0x3Fu;
    if(ground_ops.pads_off)f|=San14MarkPadOff;
    if(ground_ops.look[hex]!=sedit::GroundOps::None)f|=San14MarkLook;   // te1221 round 2: 판정만 / 그림만
    return static_cast<uint8_t>(f);
}
// te1221 round 2: the terrain a cell is drawn as (its TerrainLook op, else its rule value) and its 원작 지형 붙이기 source word.
static unsigned drawn_of(unsigned hex,unsigned rule) {return ground_ops.look[hex]==sedit::GroundOps::None?rule:ground_ops.look[hex];}
static uint32_t copy_of(unsigned hex) {return ground_ops.copy[hex]==sedit::GroundOps::None?San14CopyNone:ground_ops.copy[hex];}
static San14TerrainShape shape_of(unsigned hex) {   // te1222
    constexpr uint32_t None=sedit::GroundOps::None;
    return {ground_ops.word[hex]==None?San14NoShape:ground_ops.word[hex],ground_ops.fine[hex]==None?0u:ground_ops.fine[hex],ground_ops.paint[hex]==None?0u:ground_ops.paint[hex]};
}
#ifdef SEDIT_HARNESS
static const San14TerrainMarksV2 *harness_table;   // a made-up renderer (tests/scenario_editor_panel_harness.cpp)
static const San14TerrainMarksV2 *terrain_table() {return harness_table;}
#else
static const San14TerrainMarksV2 *terrain_table() {return terrain.resolve(&link_log);}
#endif
static bool has_marks_ex(const San14TerrainMarksV2 *t) {const San14TerrainMarksV2More *x=san14_terrain_marks_more(t);return x && x->marks_ex;}
// te1221 round 1: the drawn ground height at a cell's centre (the renderer's terrain.marks ground); -1e30 when no renderer says it.
static float ground(unsigned hex) {
    const San14TerrainMarksV2More *x=san14_terrain_marks_more(terrain_table());
    return x && x->ground?x->ground(hex):-1.0e30f;
}
static const San14TerrainMarksV2Shape *shape_link() {   // te1222: the renderer that knows cell shapes, nullptr without it
    const San14TerrainMarksV2Shape *x=san14_terrain_marks_shape(terrain_table());
    return x && x->marks_shape && x->handles && x->original_handles?x:nullptr;
}
// map1223-50: the scenario's quick map (terrain.marks quick_map), named after its file, next to the editor's other data: it holds the
// original map's ground, so it is not in the share folder.
static const wchar_t *const QuickExtension=L".s14map";
static std::wstring quick_path(const std::wstring &file) {return file.empty()?std::wstring():data_folder(L"quick_map")+L"\\"+file+QuickExtension;}
static std::string around,picture;   // map1223-73: the scenario's own land around the map; map1223-82: its painted picture
static std::wstring quick_file;static unsigned quick_how;   // of the world being loaded; taken by the next flush
static unsigned quick_map(const std::wstring &file,unsigned how) {
    const San14TerrainMarksV2Quick *q=san14_terrain_marks_quick(terrain_table());if(!q || !q->quick_map)return 0;
    const std::wstring to=quick_path(file);
    if(how && how<3 && !to.empty()) {   // map1223-60: used now, so it is among the last to go (sweep_quick)
        HANDLE h=CreateFileW(to.c_str(),FILE_WRITE_ATTRIBUTES,FILE_SHARE_READ|FILE_SHARE_WRITE|FILE_SHARE_DELETE,nullptr,OPEN_EXISTING,0,nullptr);
        if(h!=INVALID_HANDLE_VALUE) {FILETIME t;GetSystemTimeAsFileTime(&t);SetFileTime(h,nullptr,nullptr,&t);CloseHandle(h);}
    }
    return q->quick_map(to.empty()?nullptr:to.c_str(),to.empty()?0:how);
}
// The files of scenarios that are gone or have another name now go, and of the others all but the ten used last (map1223-60, user 2026-12-23
// 「캐시본이 무한히늘어나면 용량이 관리 안되잖아」): a missing one is made again at the scenario's next start.
static constexpr size_t QuickKept=10;
static void sweep_quick() {
    std::vector<std::pair<unsigned long long,std::wstring>> left;
    const std::wstring dir=data_folder(L"quick_map");WIN32_FIND_DATAW fd{};HANDLE h=FindFirstFileW((dir+L"\\*"+QuickExtension).c_str(),&fd);
    if(h==INVALID_HANDLE_VALUE)return;
    do {
        const std::wstring name=fd.cFileName,tail=QuickExtension;if((fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) || name.size()<=tail.size())continue;
        if(GetFileAttributesW((share_folder()+L"\\"+name.substr(0,name.size()-tail.size())).c_str())==INVALID_FILE_ATTRIBUTES)DeleteFileW((dir+L"\\"+name).c_str());
        else left.push_back({static_cast<unsigned long long>(fd.ftLastWriteTime.dwHighDateTime)<<32|fd.ftLastWriteTime.dwLowDateTime,dir+L"\\"+name});
    } while(FindNextFileW(h,&fd));
    FindClose(h);std::sort(left.begin(),left.end(),[](const auto &a,const auto &b) {return a.first>b.first;});
    for(size_t i=QuickKept;i<left.size();++i)DeleteFileW(left[i].second.c_str());
}
#ifndef NO_RUNTIME_LOG
struct FlushClock {   // map1223-80: a flush that can be felt (us)
    LARGE_INTEGER from{},last{};FlushClock() {QueryPerformanceCounter(&from);last=from;}
    void part(unsigned n) {LARGE_INTEGER now,hz;QueryPerformanceCounter(&now);QueryPerformanceFrequency(&hz);const unsigned us=static_cast<unsigned>((now.QuadPart-last.QuadPart)*1000000/hz.QuadPart);if(us>=5000)editor_log("scenario_editor_flush_part",n,us);last=now;}   // 1 sync, 2 picture and map file, 3 refit, 4 made ready, 5 handed over
    ~FlushClock() {LARGE_INTEGER now,hz;QueryPerformanceCounter(&now);QueryPerformanceFrequency(&hz);const unsigned us=static_cast<unsigned>((now.QuadPart-from.QuadPart)*1000000/hz.QuadPart);if(us>=5000)editor_log("scenario_editor_flush_time",0,us);}
};
#endif
#ifndef NO_RUNTIME_LOG
#define FLUSH_PART(n) flush_clock.part(n)
#else
#define FLUSH_PART(n) ((void)0)
#endif
static void flush() {   // game UI thread only (every player-state frame, and after a brush step)
#ifndef NO_RUNTIME_LOG
    FlushClock flush_clock;
#endif
    const bool new_world=InterlockedExchange(&world_changed,0)!=0;
    if(new_world || !pending.empty() || !pending_corners.empty())duel_ground::dirty=true;
    const San14TerrainMarksV2 *t=terrain_table();
    if(sent && t && t->sync) {
        const ULONGLONG now=GetTickCount64();
        if(new_world || now-last_sync>=500) {last_sync=now;t->sync(new_world?1u:0u);}
    }
    FLUSH_PART(1);
    if(new_world || quick_how) {
        if(const San14TerrainMarksV2Picture *p=san14_terrain_marks_picture(t))if(p->picture)p->picture(picture.empty()?nullptr:picture.data(),static_cast<unsigned>(picture.size()));
        std::string().swap(picture);
        std::vector<uint8_t> cells;const San14TerrainMarksV2Around *a=san14_terrain_marks_around(t);
        if(a && a->around) {const bool some=!around.empty() && sedit::decode_around(around,cells);a->around(some?cells.data():nullptr,some?sedit::AroundWide:0u,some?sedit::AroundHigh:0u);around.clear();}
        quick_map(quick_file,quick_how);quick_file.clear();quick_how=0;}
    FLUSH_PART(2);
    if(new_world && !refit_ever.empty()) {   // step 1: the old world's heights went back with the sync above
        if(refit_cells.empty())refit_noted.assign(sedit::HexCount,0);
        for(unsigned h=0;h<sedit::HexCount;++h)if(refit_ever[h] && !refit_noted[h]) {refit_noted[h]=1;refit_cells.push_back(h);}
        last_marks=GetTickCount64();
    }
    if(pending.empty() && pending_corners.empty() && pending_dabs.empty()) {
        if(!refit_cells.empty() && GetTickCount64()-last_marks>=300) {std::vector<unsigned> cells;cells.swap(refit_cells);models::refit(cells);FLUSH_PART(3);}
        else if(!new_world && refit_cells.empty()) {if(!duel_ground::dirty && !duel_ground::busy())duel_ground::watch(game_world());if(duel_ground::dirty || duel_ground::busy())duel_ground::choose(game_world());}   // the ground and its heights stand
        return;
    }
    const bool f=t && (t->marks || t->mark);ground_ops.read(edit::current.ops);once_each(pending_corners);once_each(pending_dabs);
    for(Pending &p:pending)p.next=static_cast<uint8_t>(drawn_of(p.hex,p.next));   // te1221 round 2: 판정만 / 그림만 draw another terrain
    const San14TerrainMarksV2Copy *copy=san14_terrain_marks_copy(t);
    const San14TerrainMarksV2Shape *shape=san14_terrain_marks_shape(t);
    if(f && shape && shape->marks_shape) {   // te1222: with the shapes, the corners and the small brush
        std::vector<uint8_t> flags;std::vector<uint32_t> sources;std::vector<San14TerrainShape> shapes;std::vector<San14TerrainValue> corners,dabs;
        for(const Pending &p:pending) {flags.push_back(flags_of(p.hex));sources.push_back(copy_of(p.hex));shapes.push_back(shape_of(p.hex));}
        for(uint32_t id:pending_corners)if(id<ground_ops.corner.size())corners.push_back({id,ground_ops.corner[id]==sedit::GroundOps::None?San14NoShape:ground_ops.corner[id]});
        for(uint32_t id:pending_dabs) {const auto i=ground_ops.dabs.find(id);dabs.push_back({id,i==ground_ops.dabs.end()?0u:i->second});}
        FLUSH_PART(4);
        shape->marks_shape(pending.data(),flags.data(),sources.data(),shapes.data(),static_cast<unsigned>(pending.size()),
            corners.data(),static_cast<unsigned>(corners.size()),dabs.data(),static_cast<unsigned>(dabs.size()));
    }
    else if(f && copy && copy->marks_copy) {   // te1221 round 2: with the 원작 지형 붙이기 sources
        std::vector<uint8_t> flags(pending.size());std::vector<uint32_t> sources(pending.size());
        for(size_t i=0;i<pending.size();++i) {flags[i]=flags_of(pending[i].hex);sources[i]=copy_of(pending[i].hex);}
        copy->marks_copy(pending.data(),flags.data(),sources.data(),static_cast<unsigned>(pending.size()));
    }
    else if(f && has_marks_ex(t)) {   // te1221 round 1: with the drawing flags
        std::vector<uint8_t> flags(pending.size());
        for(size_t i=0;i<pending.size();++i)flags[i]=flags_of(pending[i].hex);
        san14_terrain_marks_more(t)->marks_ex(pending.data(),flags.data(),static_cast<unsigned>(pending.size()));
    }
    else if(f && t->marks)t->marks(pending.data(),static_cast<unsigned>(pending.size()));
    else if(f)for(const Pending &p:pending)t->mark(p.hex,p.next,p.original);
    FLUSH_PART(5);
    if(f) {sent=true;for(const Pending &p:pending)note_refit(p.hex);last_marks=GetTickCount64();}
    if(logged<8) {++logged;editor_log("scenario_editor_terrain_marks",static_cast<unsigned>(pending.size()),(f?1u:0u)|(t && t->marks?2u:0u)|(t && t->sync?4u:0u));}
    pending.clear();pending_corners.clear();pending_dabs.clear();
}
// After the original read an edited body (new game / load hook): note the originals, apply the map ops, queue the changed cells (and the
// cells that keep their terrain with a height of their own).
static sedit::Counts apply_map_marked(const sedit::World &w,const sedit::EditSet &set) {
    reset_world();
    for(const sedit::Op &o:set.ops)if(o.kind==sedit::OpKind::Terrain)if(uint8_t *h=sedit::hex_at(w,o.a))note(o.a,sedit::field<uint8_t>(h,sedit::off::HexTerrain));
    // 중심 옮기기: the cells around the centres before and after; the ones left as plain ground are drawn as that ground (a town / city
    // ground cell is left to the original drawing and the model on it).
    std::vector<unsigned> moved;
    for(const sedit::Op &o:set.ops)if(o.kind==sedit::OpKind::AreaMove || o.kind==sedit::OpKind::AreaKind || o.kind==sedit::OpKind::GateTurn) {   // baseid-29: a new place and the walls a gate leaves too
        if(uint8_t *a=sedit::area_at(w,o.a))for(unsigned h:sedit::hex_disc(sedit::field<uint16_t>(a,sedit::off::AreaCenter),1))moved.push_back(h);
        if(o.kind==sedit::OpKind::AreaMove)for(unsigned h:sedit::hex_disc(o.b,1))moved.push_back(h);
    } else if(o.kind==sedit::OpKind::AreaCreate)for(unsigned h:sedit::hex_disc(sedit::area_create_centre(o),1))moved.push_back(h);   // baseid-32: 지우기 puts the ground back
    for(unsigned h:moved)if(uint8_t *x=sedit::hex_at(w,h))note(h,sedit::field<uint8_t>(x,sedit::off::HexTerrain));
    sedit::Counts c=sedit::apply_map(w,set,false);
    std::vector<uint8_t> queued(sedit::HexCount,0);
    for(const sedit::Op &o:set.ops)if(o.kind==sedit::OpKind::Terrain)if(uint8_t *h=sedit::hex_at(w,o.a))
        if(sedit::field<uint8_t>(h,sedit::off::HexTerrain)==o.b) {queue(o.a,o.b,sedit::op_height(o));queued[o.a]=1;}
    for(const sedit::Op &o:set.ops)if(o.kind==sedit::OpKind::TerrainCorner)pending_corners.push_back(o.a);   // te1222: not a cell number
        else if(o.kind==sedit::OpKind::TerrainDab)pending_dabs.push_back(o.a);
        else if(sedit::ground_cell_op(o.kind) && o.a<sedit::HexCount && !queued[o.a])if(uint8_t *h=sedit::hex_at(w,o.a)) {
        const unsigned t=sedit::field<uint8_t>(h,sedit::off::HexTerrain);   // te1221: a cell with drawing flags, a look or a copy only
        note(o.a,t);queue(o.a,t,0);queued[o.a]=1;
    }
    {
        std::vector<uint8_t> done(queued);
        for(unsigned h:moved)if(uint8_t *x=sedit::hex_at(w,h))if(!done[h]) {
            const unsigned t=sedit::field<uint8_t>(x,sedit::off::HexTerrain);
            done[h]=1;
            if(t!=original[h] && sendable(h,t))queue(h,t,0);
        }
    }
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
    if(sedit::tactic_coded(o.b))if(uint8_t *c=codes(t)) {code=c+sedit::tactic_code_entry(o.b)*4;old_code=*code;}
    if(!sedit::apply_tactic_plain(w,o))return false;
    if(!sedit::tactic_coded(o.b))return true;
    if(code) {
        uint8_t *first=*reinterpret_cast<uint8_t **>(w.root+sedit::off::TacticTable);
        const long long index=first?(t-first)/0x90:static_cast<long long>(o.a);
        *code=reinterpret_cast<EncodeFn>(vslot(t,0x40))(t,o.b<sedit::TacticFieldMask?o.c&0xFF:t[plain],sedit::tactic_code_key(o.b),index);   // te1223: the whole flags byte, the ability
    }
    if(o.b>=sedit::TacticFieldMask) {editor_log("scenario_editor_tactic_extra",o.a|(o.b<<16),t[plain]|(code?static_cast<unsigned>(*code)<<8|1u<<16:0u)|(static_cast<unsigned>(old_code)<<24));return true;}
#ifdef SEDIT_HARNESS
    const uint8_t back=t[plain];
#else
    const uint8_t back=fn<GetFn>(getter(o.b))(t,static_cast<int>(o.b%2));
#endif
    if(back!=static_cast<uint8_t>(o.c)) {
        memcpy(t+plain,old_plain,4);if(code)*code=old_code;
        editor_log("scenario_editor_tactic_refused",o.a|(o.b<<16),static_cast<unsigned>(back)|((o.c&0xFF)<<8)|(code?(1u<<16):0u));
        return false;
    }
    if(logged<6) {++logged;editor_log("scenario_editor_tactic",o.a|(o.b<<16),(o.c&0xFF)|(code?(1u<<16):0u));}
    return true;
}
}
// ---- map1224-50 개성 발동 방식 (+0xBF). The original reader 1707A0(trait, bit) takes the encoded word of [+0xC8, +0xD0) when a trait below 256 has that one entry:
// vt+0x58(trait, u16, 1, number) gives the byte. So the word is searched whose decoded byte is the new one; none = both are put back.
namespace traitflags {
constexpr unsigned Codes=0xC8;
using DecodeFn=uint8_t(__fastcall *)(Obj,unsigned,unsigned,unsigned);
static uint8_t *codes(uint8_t *t) {
    uint8_t *begin=*reinterpret_cast<uint8_t **>(t+Codes),*end=*reinterpret_cast<uint8_t **>(t+Codes+8);
    return begin && ((end-begin)&~3ll)==4?begin:nullptr;
}
static bool write(const sedit::World &w,const sedit::Op &o) {
    uint8_t *t=sedit::trait_at(w,o.a);if(!t || !sedit::op_valid(o))return false;
#ifndef SEDIT_HARNESS
    if(uint8_t *c=codes(t)) {
        const DecodeFn decode=reinterpret_cast<DecodeFn>(vslot(t,0x58));unsigned found=0x10000;
        if(!decode)return false;
        for(unsigned k=0;k<0x10000;++k)if(decode(t,k,1,o.a)==static_cast<uint8_t>(o.c)) {found=k;break;}
        if(found>0xFFFF) {editor_log("scenario_editor_trait_flags_refused",o.a,o.c);return false;}
        sedit::field<uint16_t>(c,0)=static_cast<uint16_t>(found);
    }
#endif
    return sedit::apply_trait_def(w,o);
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
    if(sedit::our_form(id))return stat<sedit::FormationFields?sedit::form_rules().defs[id].value[stat]:0u;   // ships1226-24: a table of ours, not a row of the game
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
static unsigned first(const sedit::World &w,unsigned id,unsigned stat) {   // before every edit: a new ship's own numbers, a formation of the player's = the one it was made from
    if(stat>=sedit::FormationFields)return 0;
    if(sedit::new_ship(id))return sedit::new_ship_stat(id,stat);
    const unsigned from=sedit::own_form(id)?sedit::form_rules().defs[id].base:id;const Original *o=from?original(w,from):nullptr;return o?o->value[stat]:1u;
}
static unsigned logged;
static bool write(const sedit::World &w,const sedit::Op &o) {
    if(sedit::our_form(o.a))return sedit::op_valid(o) && sedit::put_form_op(sedit::form_rules(),o,[&](unsigned id,unsigned k){return first(w,id,k);});
    uint8_t *f=sedit::formation_at(w,o.a);if(!f || !sedit::op_valid(o))return false;
    for(unsigned id=1;id<=sedit::MaxFormation;++id)original(w,id);   // before the first change of this world
    const sedit::FormationField &ff=sedit::formation_field(o.b);
    const uint8_t old_plain=f[ff.offset];
    uint8_t *code=nullptr;uint8_t old_code=0;
    if(uint8_t *c=codes(f)) {code=c+ff.entry*4;old_code=*code;}
    if(!sedit::apply_formation_plain(w,o))return false;
#ifdef SEDIT_HARNESS
    const auto get=[&](uint8_t *x){return x[ff.offset];};
#else
    const GetFn get=fn<GetFn>(getter(o.b));
#endif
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
#ifdef SEDIT_HARNESS
static bool asked;
#endif
static void install() {
#ifdef SEDIT_HARNESS
    asked=true;
#endif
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
    return asked && harness_hooks;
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
static const sedit::EditSet *applying;   // the edits going in (edit::current follows them)
static std::wstring tribe_own(unsigned force) {   // the 국호 written for the tribe: ForceSet names the row, Text the word
    const sedit::EditSet &set=applying?*applying:edit::current;const sedit::Op *row=set.find_keyed(sedit::OpKind::ForceSet,force,sedit::ForceFieldKingdom),*word=row?set.find_keyed(sedit::OpKind::Text,row->c,sedit::TextKingdomName):nullptr;
    return word?sedit::text_of(word->c):std::wstring();
}
static void refresh_desc(const sedit::World &w,unsigned id) {
    sedit::names::tribe_own=tribe_own;
    uint8_t *g=sedit::geo_at(w,id);const Original *o=original(w,id);if(!g || !o)return;
    bool same=g[sedit::GeoIcon]==o->icon;   // the text names neither the 지역이점 nor the 필요 도시 수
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
    return harness_hooks;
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
// entry 60 is white (FFFFFFFF) and entry 0 is opaque in one byte order: RRGGBBAA (low byte FF, the file) or AABBGGRR (top byte FF: 331BF0 turns every value round at the game's start); the first check
// logs what it saw. Common data like the perks (fixdefs, Plain): written after every load of an edited game, the original put back for any
// other. The map shows a slot through the scene palette 18D8C0 fills per force, so the DLL runs that refresh after a colour change.
namespace palette {
enum Format:int {Unchecked=-1,Unusable=0,Rgba=1,Abgr=2};
constexpr uint32_t swap_rb(uint32_t v) {return ((v&0xFFu)<<16)|(v&0xFF00u)|((v>>16)&0xFFu);}   // red is the lowest byte of Abgr (seen on the map: FFE82828 is blue)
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
        else if((e>>24)==0xFFu && (e&0xFFu)!=0xFFu)f=Abgr;
    }
    editor_log("scenario_editor_palette_ready",static_cast<unsigned>(f)|(map?0x10u:0u),t?t[0]:0u);
    return f;
}
static bool available() {return check(false)>Unusable;}   // the UI table decides; the map table follows when it is usable too
static uint32_t rgb_of(bool map,uint32_t v) {return format[map?1:0]==Rgba?v>>8:swap_rb(v);}
static uint32_t pack(bool map,uint32_t rgb,uint32_t old) {return format[map?1:0]==Rgba?((rgb&0xFFFFFFu)<<8)|(old&0xFFu):(old&0xFF000000u)|swap_rb(rgb);}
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
// map1224-16: the tables of 이민족 규칙 and 표시 연도 (their hooks: scenario_editor_rules_hooks.inl, after posts).
namespace tribes {
static sedit::TribeRule rules[5];static volatile LONG active;
static const sedit::TribeRule *rule(unsigned force) {return sedit::tribe_force_id(force) && InterlockedCompareExchange(&active,0,0)?&rules[force-sedit::TribeForceFirst]:nullptr;}
static bool settled(unsigned force) {const sedit::TribeRule *r=rule(force);return r && r->on(sedit::TribeSettled);}
static void reset() {InterlockedExchange(&active,0);for(sedit::TribeRule &r:rules)r=sedit::TribeRule();}
}
namespace years {static volatile LONG add;}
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
static bool asked;   // the hooks were registered (the writers hold the edit lock)
static bool hooked() {
#ifdef SEDIT_HARNESS
    return asked && harness_hooks;   // as in the game: nothing stands before install()
#else
    if(!layout)return false;
    for(int h:handles) {if(h<=0)return false;const int s=layout->hook_state(h);if(s!=LAYOUT_STATE_INSTALLED && s!=LAYOUT_STATE_CHAINED)return false;}
    return true;
#endif
}
static bool cell_ok(unsigned cls,unsigned f) {   // the cells whose difference needs the live constants
    return sedit::cap_cell_on(cls,f) && hooked() && ((cls!=sedit::CapClassGate && !(f==sedit::CapDurability && cls<=sedit::CitySizeMax)) || constants());
}
static void reset() {InterlockedExchange(&active,0);memset(has,0,sizeof(has));memset(value,0,sizeof(value));memset(sedit::city_caps(),0,(sedit::LastCity+1)*sizeof(uint16_t));}
static void clear(unsigned cls,unsigned f) {if(cls<=sedit::CapClasses && f<sedit::CapFields)has[cls][f]=0;}   // undo of a first cap op
static uint32_t read(unsigned cls,unsigned f) {return sedit::cap_cell_on(cls,f) && has[cls][f]?static_cast<uint32_t>(value[cls][f]):sedit::cap_original(cls,f);}
static const bool told=(sedit::class_cap()=&read,true);   // edui1227: the largest walls of a city follow 규모별 상한 too
static unsigned logged;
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
// map1224-50: the cities with a cap of their own (sedit::city_caps). From the edit list at a new game / load, by itself after a live edit.
static void follow_cities() {
    bool any=false;for(unsigned b=1;b<=sedit::LastCity && !any;++b)any=sedit::city_caps()[b]!=0;
    if(!any)return;
    install();InterlockedExchange(&active,1);
}
static void cities_from(const sedit::EditSet &set) {
    for(const sedit::Op &o:set.ops)if(o.kind==sedit::OpKind::BaseFieldSet && o.b==sedit::BaseFieldGateCap && o.a<=sedit::LastCity && sedit::city_number(o.a) && sedit::op_valid(o))sedit::city_caps()[o.a]=static_cast<uint16_t>(o.c);
    follow_cities();
}
static volatile LONG adjusted;
static void adjust(Obj base,int *gold,int *food,int *troops,unsigned *dur) {
    if(!base || !gold || !food || !troops || !dur || !valid_object(base))return;
    const unsigned no=sedit::field<uint16_t>(base,0x4E);
    if(sedit::city_number(no)) {
        const bool tribe=fn<int(__fastcall *)(Obj)>(GA_234950)(base)!=0;
        const unsigned size=sedit::field<uint8_t>(base,0xB8),cls=tribe?sedit::CapClassTribe:size;
        if(cls<1 || cls>sedit::CapClassTribe)return;
        const uint8_t *h=has[cls];const int32_t *v=value[cls];
        if(h[sedit::CapGold])*gold=v[sedit::CapGold];
        if(h[sedit::CapFood])*food=v[sedit::CapFood];
        if(h[sedit::CapTroops])*troops=v[sedit::CapTroops];
        if(tribe)if(const sedit::TribeRule *r=tribes::rule(no+sedit::TribeForceFirst-sedit::TribeCityFirst))if(r->on(sedit::TribeTroops))*troops=static_cast<int>(r->value[sedit::TribeTroops]);   // map1224-16: this tribe's own number
        const unsigned own=no<=sedit::LastCity?sedit::city_caps()[no]:0u;
        if(h[sedit::CapDurability] || own) {
            long long d=own?static_cast<long long>(own):v[sedit::CapDurability];
            if(!tribe && !own) {   // a city's own number is the whole cap, the policies add nothing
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
static bool refused() {return asked && !hooked();}   // asked for and not got: another mod stands there
static void install() {
#ifdef SEDIT_HARNESS
    asked=true;
#else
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
#endif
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
namespace policies {constexpr unsigned TraitsMost=4;static unsigned traits_of(Obj p,uint16_t out[TraitsMost]);}   // map1224-22, scenario_editor_force_hooks.inl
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
#ifdef SEDIT_HARNESS
static bool asked;
#endif
static bool hooked() {
#ifdef SEDIT_HARNESS
    return asked && harness_hooks;
#else
    if(!layout)return false;
    for(int h:handles) {if(h<=0)return false;const int s=layout->hook_state(h);if(s!=LAYOUT_STATE_INSTALLED && s!=LAYOUT_STATE_CHAINED)return false;}
    return true;
#endif
}
static void reset() {InterlockedExchange(&active,0);InterlockedExchange(&item_n,0);memset(table,0,sizeof(table));memset(items,0,sizeof(items));}
static void wake() {InterlockedExchange(&deputy,GetModuleHandleW(L"SAN14_Deputy.dll")!=nullptr?1:0);InterlockedExchange(&active,1);}   // map1224-22: a policy gives a trait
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
    const sedit::TraitRow s=sedit::trait_row(p);const unsigned limit=slot_limit();unsigned n=0,room=0;   // traits1227: a slot of one of ours is not an empty one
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
    if(n<room) {uint16_t t[policies::TraitsMost];const unsigned have=policies::traits_of(p,t);for(unsigned k=0;k<have;++k)add(t[k]);}   // map1224-22 정책 개성
    return n;
}
static int __fastcall hook_at(Obj p,int slot) {
    const int r=original_at(p,slot);
    if(r || !p || slot<0 || !InterlockedCompareExchange(&active,0,0))return r;
    uint16_t ex[kSlots];const unsigned n=extras(p,ex);
    const unsigned limit=slot_limit();
    const sedit::TraitRow held=sedit::trait_row(p);uint16_t stored[sedit::TraitSlots];for(unsigned k=0;k<sedit::TraitSlots;++k)stored[k]=static_cast<uint16_t>(held[k]);
    return sedit::extra_trait_at(stored,limit,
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
#ifdef SEDIT_HARNESS
    asked=true;
#else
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
#include "scenario_editor_force_hooks.inl"   // map1224-20, 22
#include "scenario_editor_rules_hooks.inl"   // map1224-16
#include "ship_marks_data.inl"
#include "troop_pictures_data.inl"
#include "scenario_editor_ship_models.inl"   // ships1226
#ifndef SEDIT_HARNESS
namespace facing {static int damage_now(Obj a,Obj b,int was);static int strikes(Obj troop,int from,int to);}   // facing1228, scenario_editor_facing.inl
#endif
#include "scenario_editor_ship_hooks.inl"
#include "scenario_editor_facing.inl"
#include "scenario_editor_breathing.inl"   // breath1229: the new faces breathe
// Ops that live in a table of the DLL (no bytes to put back): what 되돌리기 does with one.
static bool table_op(sedit::OpKind k,uint32_t a,uint32_t b) {
    return sedit::form_table_op(k,a,b) ||   // ships1226 (one cell or two of an original ship is a byte of its row: the snapshot puts it back)
        k==sedit::OpKind::CapDef || k==sedit::OpKind::PostTrait || k==sedit::OpKind::TreasureTrait || k==sedit::OpKind::TribeDef || k==sedit::OpKind::YearShown ||
        k==sedit::OpKind::PolicyTrait || k==sedit::OpKind::FlagLetter || k==sedit::OpKind::CouncilRule || k==sedit::OpKind::RiverRule || k==sedit::OpKind::TraitShow || k==sedit::OpKind::FaceBreath;
}
static void table_back(const edit::KeyedPrev &k) {
    if(sedit::form_table_op(k.kind,k.a,k.b)) {const sedit::World w=game_world();sedit::rebuild_world_forms(w,edit::current.ops,[&](unsigned id,unsigned s){return formations::first(w,id,s);});ships::marks_follow();}   // the edits that are left (they are back already)
    else if(k.kind==sedit::OpKind::CapDef) {if(k.had)limits::write(k.prev);else limits::clear(k.a,k.b);}
    else if(k.kind==sedit::OpKind::TribeDef) {if(k.had)tribes::write(k.prev);else tribes::clear(k.a,k.b);}
    else if(k.kind==sedit::OpKind::RiverRule) {if(k.had)rivers::write(k.prev);else rivers::clear(k.a,k.b);}
    else if(k.kind==sedit::OpKind::TraitShow)sortie::follow(edit::current.ops);
    else if(k.kind==sedit::OpKind::FaceBreath)breathing::follow(edit::current.ops);
    else if(k.kind==sedit::OpKind::YearShown) {if(k.had)years::write(k.prev);else years::clear();}
    else if(k.kind==sedit::OpKind::PolicyTrait) {if(k.had)policies::write(k.prev);else policies::clear(k.a);}
    else if(k.kind==sedit::OpKind::CouncilRule) {if(k.had)councils::write(k.prev);else councils::clear(k.a,k.b);}
    else if(k.kind==sedit::OpKind::FlagLetter) {if(k.had)flags::write(k.prev);else flags::clear(k.a);}
    else if(k.had)posts::write(k.prev);
    else if(k.kind==sedit::OpKind::PostTrait)posts::clear(k.a);
    else if(k.kind==sedit::OpKind::TreasureTrait)posts::clear_item(k.a);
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
// ---- traits1227: the package of the traits 356..1355 (service traits.extra, scenario_extra_traits.h). Asked at every start and load, so its switch counts from the next one on.
namespace extra_link {
static_assert(sizeof(sedit::ExtraCell)==sizeof(San14ExtraTraitCellV1) && sizeof(sedit::ExtraCell)==sizeof(San14ExtraTacticCellV1),"one cell");
#ifdef SEDIT_HARNESS
static sedit::TraitRoom harness_room;static sedit::TacticRoom harness_tactics;static void (*harness_clear)()=nullptr;static unsigned harness_loaded;
static void connect() {sedit::trait_room=harness_room;sedit::tactic_room=harness_tactics;if(harness_clear)harness_clear();}
static uint32_t loaded(void *(__cdecl *)(uint32_t)) {++harness_loaded;return 0;}
#else
static const San14ExtraTraitsV1 *table;
static void connect() {
    const San14ExtraTraitsV1 *t=host_links::extra_traits();sedit::TraitRoom r;
    if(t && t->first==sedit::FirstExtraTrait && t->last==sedit::LastTrait && t->object_size>=0xC0 && t->row_cells>=sedit::TraitSlots && t->objects && t->rows && t->bases) {
        t->clear();
        r.last=t->last;r.objects=t->objects;r.object_size=t->object_size;r.rows=reinterpret_cast<sedit::ExtraCell *>(t->rows);r.people=t->people;r.cells=t->row_cells;r.bases=t->bases;r.make=t->make;r.settle=t->settle;
    } else t=nullptr;
    table=t;sedit::trait_room=r;
    const San14ExtraTacticsV1 *a=host_links::extra_tactics();sedit::TacticRoom room;   // traits1227-9: a switch of its own
    if(a && a->first==sedit::FirstExtraTactic && a->last==sedit::LastTactic && a->object_size>=sedit::off::TacticCodes+0x18 && a->row_cells>=sedit::TacticSlots && a->army_cells>=sedit::ArmyTacticSlots && a->objects && a->rows && a->army_rows && a->bases && a->make && a->clear) {
        a->clear();
        room.last=a->last;room.objects=a->objects;room.object_size=a->object_size;room.rows=reinterpret_cast<sedit::ExtraCell *>(a->rows);room.people=a->people;room.cells=a->row_cells;
        room.army_rows=reinterpret_cast<sedit::ExtraCell *>(a->army_rows);room.armies=a->armies;room.army_cells=a->army_cells;room.bases=a->bases;room.make=a->make;
    }
    sedit::tactic_room=room;
}
static uint32_t loaded(void *(__cdecl *who)(uint32_t)) {return table?table->loaded(who):0u;}
#endif
static std::vector<sedit::Op> held;   // traits1227-9: a game without the package. What the save said of our tactics, for the next save
static void reset() {connect();sedit::note_tactic_originals(game_world());sedit::learn_extras({});held.clear();}   // no officer has one, every record is empty
static void begin(const std::vector<sedit::Op> &ops) {
    const unsigned n=sedit::learn_extra_traits(ops);if(n)editor_log("scenario_editor_extra_traits",n,sedit::last_trait());
    const unsigned t=sedit::learn_extra_tactics(ops);if(t)editor_log("scenario_editor_extra_tactics",t,sedit::last_tactic());
}
static void come_back(const sedit::World &w,const std::vector<sedit::Op> &ops,const std::vector<sedit::Op> &lines) {
    begin(ops);unsigned lost=0;const unsigned n=sedit::rebuild_extra_rows(w,ops,posts::slot_limit(),&lost);
    if(n || lost)editor_log("scenario_editor_extra_traits_back",n,lost);
    const std::vector<sedit::Op> known=lines.empty()?sedit::tactics_said(w,ops):lines;
    if(!sedit::tactic_room.rows) {held=known;return;}
    const unsigned t=sedit::give_back_tactics(w,known,&lost);if(t || lost)editor_log("scenario_editor_extra_tactics_back",t,lost);
}
// What a save says of them. Without the package: the lines it was loaded with that still hold, then what the edits gave since.
static std::vector<sedit::Op> lines(const sedit::World &w,const std::vector<sedit::Op> &ops) {
    if(sedit::tactic_room.rows)return sedit::tactics_held(w);
    std::vector<sedit::Op> out;std::set<std::pair<uint32_t,uint32_t>> have;
    const auto add=[&](const std::vector<sedit::Op> &from) {for(const sedit::Op &o:from)if(const uint8_t *at=sedit::held_slot(w,o))if(*at==o.b>>8 && have.insert({o.a,o.b&255u}).second)out.push_back(o);};
    add(held);add(sedit::tactics_said(w,ops));return out;
}
// 206860 for one made from nothing, as the original does it for 256..355; what the player chose goes over it.
static void settle(const sedit::World &w,unsigned id,const std::vector<sedit::Op> &ops) {
    if(!sedit::extra_made(id) || !sedit::settled_trait(id) || !sedit::trait_room.settle)return;
    sedit::trait_room.settle(id);
    for(const sedit::Op &o:ops)if(o.kind==sedit::OpKind::TraitDef && o.a==id && (o.b==sedit::TraitFieldSelf || o.b==sedit::TraitFieldColor))sedit::apply_trait_def(w,o);
    sedit::light_form_trait(w,id);
}
static const sedit::World *asked;
static void *__cdecl who(uint32_t n) {return n<=sedit::MaxPersonNumber?sedit::person_num(*asked,n):nullptr;}
static void armies(const sedit::World &w) {asked=&w;const unsigned n=loaded(&who);asked=nullptr;if(n)editor_log("scenario_editor_extra_traits_armies",n,0);}
}
namespace fixdefs {
enum Kind:unsigned {Plain=0,TacticCodes,FormationCodes,AreaLinks,GeoCodes,AreaPlain,PostCodes,BaseLinked,PolicyCodes,KingdomText,TraitCodes,ShipCodes};   // BaseLinked: baseid-38 neighbours and 주 of a base
     // v12 PostCodes: 관직 수치 vector   // v9 AreaPlain: 건설 상한 (owner = the area object)
struct Saved {uint8_t *owner,*at;std::vector<uint8_t> bytes;Kind kind;unsigned id;};
static std::vector<Saved> saved;
static unsigned geo_wanted[sedit::MaxGeo+1],geo_told[sedit::MaxGeo+1];   // baseid-105: 0 = the original number; told = what the status line has said
static uint8_t kingdom_ours[sedit::MaxKingdom+1][sedit::KingdomNameBytes];   // map1224-20: what we wrote; the game renames a 국호 itself (6559D0), and that stays
static void note(uint8_t *owner,uint8_t *at,unsigned len,Kind kind,unsigned id=0) {
    for(const Saved &s:saved)if(s.at==at)return;
    saved.push_back({owner,at,std::vector<uint8_t>(at,at+len),kind,id});
}
#ifndef NO_RUNTIME_LOG
static bool seats_told=true;   // map1224-24 deferred::tell_seats
#endif
// ships1226: one row of the ships whole, from the names to the bytes nobody encodes, and where its encoded copy lies (put back first: FormationCodes asks for it).
static void note_ship_row(uint8_t *f) {
    note(f,f+sedit::ShipRowFrom,sedit::ShipRowCodes-sedit::ShipRowFrom,Plain);note(f,f+sedit::ShipRowHire,1,Plain);note(f,f+sedit::ShipRowCodes,16,ShipCodes);
}
static bool ship_row(const sedit::Op &o) {return sedit::water_place(o.a) && (o.kind==sedit::OpKind::FormationDef || o.kind==sedit::OpKind::ShipDef || (o.kind==sedit::OpKind::Text && sedit::ship_text(o.b)));}
static void note_op(const sedit::World &w,const sedit::Op &o) {
    if((o.kind==sedit::OpKind::FormationDef || o.kind==sedit::OpKind::ShipDef) && sedit::our_form(o.a))return;   // ships1226-24: no byte of the game
    if(ship_row(o)) {
        if(uint8_t *f=sedit::formation_at(w,o.a)) {note_ship_row(f);if(uint8_t *c=formations::codes(f))note(f,c,0x20,FormationCodes);}
        return;
    }
    if(o.kind==sedit::OpKind::Text && sedit::ship_text(o.b)) {   // edui1228-14: an original of the land: its words apart from its values, whichever is edited first
        if(uint8_t *f=sedit::land_place(o.a)?sedit::formation_at(w,o.a):nullptr)note(f,f+sedit::ShipRowFrom,sedit::FormTextBytes,Plain);
        return;
    }
    if(o.kind==sedit::OpKind::TacticDef || (o.kind==sedit::OpKind::Text && o.b==sedit::TextTacticName)) {   // te1223: from the name, one range for both
        uint8_t *t=sedit::our_tactic(o.a)?nullptr:sedit::tactic_at(w,o.a);if(!t)return;   // traits1227-9: a record of ours is empty in any other game
        note(t,t+sedit::off::TacticName,sedit::off::TacticCodes-sedit::off::TacticName,Plain);
        if(uint8_t *c=tactics::codes(t))note(t,c,0x28,TacticCodes);
    } else if(o.kind==sedit::OpKind::PolicyDef || (o.kind==sedit::OpKind::Text && (o.b==sedit::TextPolicyName || o.b==sedit::TextPolicyDesc))) {   // map1224-22: one range for all of a policy
        if(uint8_t *p=sedit::policy_at(w,o.a))note(p,p+sedit::PolicyName,sedit::PolicyEnd-sedit::PolicyName,Plain);
    } else if(o.kind==sedit::OpKind::PrincipleDef) {   // map1224-24
        if(uint8_t *p=sedit::principle_at(w,o.a))note(p,p+sedit::PrincipleSeats,sedit::PrincipleFields,Plain);
    } else if(o.kind==sedit::OpKind::PolicyLevel) {
        if(uint8_t *e=sedit::policy_effect_at(w,o.a)) {note(e,e+sedit::PolicyEffectLevels,sedit::PolicyLevels*2,Plain);if(uint8_t *c=policydefs::codes(e))note(e,c,0x28,PolicyCodes);}
    } else if(o.kind==sedit::OpKind::Text && (o.b==sedit::TextKingdomName || o.b==sedit::TextKingdomDesc)) {   // map1224-20
        if(uint8_t *k=sedit::kingdom_at(w,o.a))note(k,k+sedit::KingdomName,sedit::KingdomNameBytes,KingdomText,o.a);
    } else if(o.kind==sedit::OpKind::FormationDef) {
        uint8_t *f=sedit::formation_at(w,o.a);if(!f)return;
        const unsigned first=sedit::formation_field(0).offset,last=sedit::formation_field(sedit::FormationFields-1).offset;
        note(f,f+first,last+1-first,Plain);
        if(uint8_t *c=formations::codes(f))note(f,c,0x20,FormationCodes);
    } else if(o.kind==sedit::OpKind::TraitDef && o.b==sedit::TraitFieldSelf) {
        if(uint8_t *t=sedit::trait_at(w,o.a))note(t,t+sedit::off::TraitSelf,2,Plain);
    } else if(o.kind==sedit::OpKind::TraitDef && o.b==sedit::TraitFieldFlags) {   // map1224-50
        if(uint8_t *t=sedit::trait_at(w,o.a)) {note(t,t+sedit::off::TraitFlags,1,Plain);if(uint8_t *c=traitflags::codes(t))note(t,c,4,TraitCodes);}
    } else if(o.kind==sedit::OpKind::TraitDef && o.b==sedit::TraitFieldColor) {   // te1223
        if(uint8_t *t=sedit::trait_at(w,o.a))note(t,t+sedit::off::TraitColor,1,Plain);
    } else if(o.kind==sedit::OpKind::TraitShip || o.kind==sedit::OpKind::TraitForm) {   // ships1226: light_form_trait
        if(uint8_t *t=o.a>=256?sedit::trait_at(w,o.a):nullptr)note(t,t+sedit::off::TraitFlags,1,Plain);
    } else if(o.kind==sedit::OpKind::ScenicSet || (o.kind==sedit::OpKind::Text && o.b==sedit::TextScenicName)) {   // map1224-85: all but what was found of it (+0x5F, the save's)
        if(uint8_t *s=sedit::scenic_at(w,o.a)) {note(s,s+sedit::ScenicNameAt,sedit::ScenicState-sedit::ScenicNameAt,Plain);note(s,s+sedit::ScenicPicture,1,Plain);}
    } else if(o.kind==sedit::OpKind::Text && o.b==sedit::TextStateName) {   // map1224-30
        if(uint8_t *s=sedit::state_at(w,o.a))note(s,s+sedit::StateName,sedit::StateNameEnd-sedit::StateName,Plain);
    } else if(o.kind==sedit::OpKind::GeoDef || (o.kind==sedit::OpKind::Text && o.b==sedit::TextGeoName)) {   // v7: name .. values (+0x10..+0x99) and the encoded vector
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
        if(uint8_t *ar=i.mask?nullptr:sedit::area_at(w,o.a))note(ar,ar+i.offset,i.width,AreaPlain,o.a);   // baseid-98: a bit of the save's own byte is not put back
    }
    else if(o.kind==sedit::OpKind::PlaceName && sedit::place_name_valid(o)) {   // baseid-18: name and reading (common data)
        if(uint8_t *p=sedit::place_owner(w,o.a))
            note(p,p+sedit::place_name_at(o.a),sedit::place_name_bytes(o.a),sedit::place_is_base(o.a)?Plain:AreaPlain,sedit::place_is_base(o.a)?0u:sedit::place_id(o.a));
    }
}
static void write_desc(const sedit::World &w,unsigned id,const sedit::EditSet &set=edit::current);
static void put_desc(uint8_t *t,const std::wstring &s) {
    note(t,t+sedit::off::TraitDesc,(sedit::off::TraitDescChars+1)*2,Plain);
    for(unsigned i=0;i<=sedit::off::TraitDescChars;++i)sedit::field<uint16_t>(t,sedit::off::TraitDesc+i*2)=i<sedit::off::TraitDescChars && i<s.size()?static_cast<uint16_t>(s[i]):0;
}
// map1224-30: an empty name = the original one. A 지역이점 keeps the player's name whatever look was put on it before or after (apply writes the names last).
static uint8_t state_was[sedit::MaxGeo+1][sedit::StateNameEnd-sedit::StateName];static bool state_seen[sedit::MaxGeo+1];
static bool write_state_name(const sedit::World &w,const sedit::Op &o) {
    uint8_t *s=sedit::state_at(w,o.a);if(!s)return false;
    if(!state_seen[o.a]) {memcpy(state_was[o.a],s+sedit::StateName,sizeof(state_was[0]));state_seen[o.a]=true;}   // the common data never changes otherwise
    if(sedit::text_of(o.c).empty()) {memcpy(s+sedit::StateName,state_was[o.a],sizeof(state_was[0]));return true;}
    return sedit::put_state_name(w,o.a,sedit::text_of(o.c));
}
static bool write_geo_name(const sedit::World &w,const sedit::Op &o,const sedit::EditSet &set=edit::current) {
    uint8_t *g=sedit::geo_at(w,o.a);if(!g)return false;
    geo::snapshot_all(w);
    if(!sedit::text_of(o.c).empty())return sedit::put_geo_name(w,o.a,sedit::text_of(o.c));
    const sedit::Op *look=set.find_keyed(sedit::OpKind::GeoDef,o.a,sedit::GeoFieldLook);const geo::Original *from=geo::original(w,look?look->c:o.a);
    if(!from)return false;
    memcpy(g+sedit::GeoName,from->name,sizeof(from->name));return true;
}
static std::vector<uint8_t> scenic_was[sedit::MaxScenic+1];   // map1224-85: each as the game has it (common data: read once in a process, before the first edit of it)
static bool write_scenic_name(const sedit::World &w,const sedit::Op &o) {
    uint8_t *s=sedit::scenic_at(w,o.a);if(!s || o.a>sedit::MaxScenic)return false;
    if(scenic_was[o.a].empty())scenic_was[o.a].assign(s,s+0x78);   // nothing else writes the name: the first time it is the game's own
    if(!sedit::text_of(o.c).empty())return sedit::put_scenic_name(w,o.a,sedit::text_of(o.c));
    memcpy(s+sedit::ScenicNameAt,scenic_was[o.a].data()+sedit::ScenicNameAt,sedit::ScenicCell-sedit::ScenicNameAt);return true;   // an empty name = its own
}
// ships1226. A row the edits touch keeps its values in the plain bytes only: every reader takes the encoded copy when it has eight words and the plain bytes when
// it has none (2B24D0, 2B4AA0, 2B4A10, 2B4B30, 2AC010, 2B3860 and the flags +A6h; tests/ship_original_emulate.py), so the copy is read out and closed.
static void flatten_ship(uint8_t *f) {
    uint8_t *c=formations::codes(f);if(!c)return;
#ifndef SEDIT_HARNESS
    uint8_t v[sedit::FormationFields];for(unsigned k=0;k<sedit::FormationFields;++k)v[k]=fn<formations::GetFn>(formations::getter(k))(f);
    const auto width=fn<uint8_t(__fastcall *)(Obj,int)>(GA_2B3860);const uint8_t near_w=width(f,0),far_w=width(f,1);
    const uint8_t flags=reinterpret_cast<uint8_t(__fastcall *)(Obj,unsigned,unsigned,unsigned)>(vslot(f,0x48))(f,c[7*4],1,fn<unsigned(__fastcall *)(Obj)>(GA_22F7A0)(f));
    for(unsigned k=0;k<sedit::FormationFields;++k)f[sedit::formation_field(k).offset]=v[k];
    f[0x80]=near_w;f[0x81]=far_w;f[sedit::ShipRowRanged]=flags;
#endif
    memcpy(f+sedit::ShipRowCodes+8,f+sedit::ShipRowCodes,8);
}
static bool forms_ready;
static bool start_forms(const sedit::World &w) {   // once in a game, before its first edit about a ship or a formation of ours
    if(forms_ready)return true;
    for(unsigned n=1;n<=sedit::MaxFormation;++n)if((sedit::land_place(n) || sedit::water_place(n)) && !sedit::formation_at(w,n))return false;
    if(!ships::install()) {static bool told;if(!told) {told=true;fail_note::add("editor.ships","hooks");editor_log("scenario_editor_ships_refused",1,0);}return false;}
    for(unsigned id=1;id<=sedit::MaxFormation;++id)formations::original(w,id);
    for(unsigned n=sedit::ShipFirst;n<sedit::ShipFirst+sedit::ShipStages;++n) {uint8_t *f=sedit::formation_at(w,n);note_ship_row(f);if(uint8_t *c=formations::codes(f))note(f,c,0x20,FormationCodes);flatten_ship(f);}
    forms_ready=true;sedit::form_rules().on=1;
    const unsigned link=ships::reach_link();   // hands the answer about the reach over: here, not in a line of the log and not first when the page is drawn
    editor_log("scenario_editor_ship_reach",link,sedit::form_rules().defs[sedit::FirstNewShip].reach);   // 2 = three cells work, 1 = Convenience does not hold them, 0 = no Convenience
    return true;
}
static bool apply_form(const sedit::World &w,const sedit::Op &o) {
    if(o.kind==sedit::OpKind::FormFacing)facing::install();   // refused = the value stays in the file and the page says it does nothing (facing::works)
    if(!sedit::apply_form_op(w,o,[&](unsigned id,unsigned k){return formations::first(w,id,k);}))return false;
    if(o.kind==sedit::OpKind::FormBase && o.b==sedit::FormBaseMark)ships::marks_follow(o.a);
    return true;}
static uint32_t ship_first(const sedit::World &w,unsigned ship,unsigned field) {   // ShipDef before any edit
    if(field==sedit::ShipFieldRapid)return sedit::ship_rapid_at_first(ship)?1u:0u;
    if(sedit::new_ship(ship))return sedit::new_ship_row(ship).reach;
    if(sedit::own_form(ship)) {const unsigned from=sedit::form_rules().defs[ship].base;return from?sedit::read_ship(w,from,field):0u;}
    uint8_t *f=sedit::formation_at(w,ship);if(f)for(const Saved &s:saved)if(s.at==f+sedit::ShipRowFrom && s.bytes.size()>sedit::ShipRowRanged-sedit::ShipRowFrom)return s.bytes[sedit::ShipRowRanged-sedit::ShipRowFrom]&1u;
    return sedit::read_ship(w,ship,field);
}
static bool write_ship_text(const sedit::World &w,const sedit::Op &o) {   // an empty one = the game's own, or the new ship's first
    if(sedit::our_form(o.a))return apply_form(w,o);
    uint8_t *f=sedit::formation_at(w,o.a);if(!f)return false;
    if(!sedit::text_of(o.c).empty())return sedit::put_ship_text(f,o.b,sedit::text_of(o.c));
    const unsigned at=o.b==sedit::TextShipName?sedit::ShipRowName:o.b==sedit::TextShipShort?sedit::ShipRowShort:sedit::ShipRowDesc,n=o.b==sedit::TextShipName?sedit::ShipNameChars:o.b==sedit::TextShipShort?sedit::ShipShortChars:sedit::ShipDescChars;
    for(const Saved &s:saved)if(s.at==f+sedit::ShipRowFrom) {memcpy(f+at,s.bytes.data()+(at-sedit::ShipRowFrom),(n+1)*2);return true;}
    return false;
}
static bool write_text(const sedit::World &w,const sedit::Op &o) {   // te1223; 전법 설명 and 열전 have no place in the world: the tooltip and 30E0B0 ask for them (people::written)
    if(!sedit::op_valid(o))return false;
    if(o.b==sedit::TextTacticName)return sedit::apply_tactic_name(w,o);
    if(sedit::ship_text(o.b))return write_ship_text(w,o);
    if(o.b==sedit::TextPolicyName || o.b==sedit::TextPolicyDesc)return sedit::apply_policy_text(w,o);
    if(o.b==sedit::TextKingdomName || o.b==sedit::TextKingdomDesc) {
        if(!sedit::apply_kingdom_name(w,o))return false;
        memcpy(kingdom_ours[o.a],sedit::kingdom_at(w,o.a)+sedit::KingdomName,sedit::KingdomNameBytes);return true;
    }
    if(o.b==sedit::TextStateName)return write_state_name(w,o);
    if(o.b==sedit::TextScenicName)return write_scenic_name(w,o);
    if(o.b==sedit::TextGeoName)return write_geo_name(w,o);
    if(o.b!=sedit::TextTraitDesc)return true;
    uint8_t *t=sedit::trait_at(w,o.a);if(!t)return false;
    if(!sedit::text_of(o.c).empty())put_desc(t,sedit::text_of(o.c));   // an empty text = the sentence of the effects (write_desc)
    return true;
}
static bool write_op(const sedit::World &w,const sedit::Op &o) {
    if(sedit::form_op(o) && !start_forms(w))return false;
    if(sedit::of_force(o,o.a))new_force::install();   // audit1226-2
    if(!sedit::extra_number(o.a) || (o.kind!=sedit::OpKind::TraitDef && o.kind!=sedit::OpKind::TraitName))note_op(w,o);   // traits1227: a record of ours is empty in any other game
    if(o.kind==sedit::OpKind::ShipDef || o.kind==sedit::OpKind::ForceShip || o.kind==sedit::OpKind::TraitShip || o.kind==sedit::OpKind::ForceForm || o.kind==sedit::OpKind::TraitForm || o.kind==sedit::OpKind::FormBase || o.kind==sedit::OpKind::FormMatch || o.kind==sedit::OpKind::FormFacing)return apply_form(w,o);
    if(o.kind==sedit::OpKind::ScenicSet)return sedit::apply_scenic(w,o);
    if(o.kind==sedit::OpKind::Text)return write_text(w,o);
    if(o.kind==sedit::OpKind::TacticDef)return tactics::write(w,o);
    if(o.kind==sedit::OpKind::TraitDef && o.b==sedit::TraitFieldFlags)return traitflags::write(w,o);
    if(o.kind==sedit::OpKind::FormationDef)return formations::write(w,o);
    if(o.kind==sedit::OpKind::GeoDef)return geo::write(w,o);
    if(o.kind==sedit::OpKind::PerkDef)return perks::write(o);
    if(o.kind==sedit::OpKind::PaletteDef)return palette::write(o);
    if(o.kind==sedit::OpKind::TribeDef)return tribes::write(o);
    if(o.kind==sedit::OpKind::PrincipleDef)return sedit::apply_principle(w,o);
    if(o.kind==sedit::OpKind::PolicyDef)return sedit::apply_policy(w,o);
    if(o.kind==sedit::OpKind::PolicyLevel)return policydefs::write(w,o);
    if(o.kind==sedit::OpKind::PolicyTrait)return policies::write(o);
    if(o.kind==sedit::OpKind::FlagLetter)return flags::write(o);
    if(o.kind==sedit::OpKind::CouncilRule)return councils::write(o);
    if(o.kind==sedit::OpKind::YearShown)return years::write(o);
    if(o.kind==sedit::OpKind::RiverRule)return rivers::write(o);   // audit1226-24
    if(o.kind==sedit::OpKind::TraitShow)return sortie::write(o);   // edui1227
    if(o.kind==sedit::OpKind::FaceBreath)return breathing::write(o);   // breath1229
    if(o.kind==sedit::OpKind::CapDef)return limits::write(o);   // no bytes to put back: limits::reset at every new game / load
    if(o.kind==sedit::OpKind::PostTrait || o.kind==sedit::OpKind::TreasureTrait)return posts::write(o);   // ui1210-36: + 명품 개성
    if(o.kind==sedit::OpKind::PostSet)return postdefs::write(w,o);   // v12   // v12: a table, posts::reset at every new game / load
    if(o.kind==sedit::OpKind::AreaFieldSet)return sedit::area_field_info(o.b).common && sedit::apply_area_field(w,o);
    if(o.kind==sedit::OpKind::PlaceName)return sedit::apply_place_name(w,o);
    if(o.kind==sedit::OpKind::AreaLink)return sedit::area_at(w,o.a&0xFFFFu) && sedit::area_at(w,o.a>>16);   // written by apply_links, all of them at once
    if(o.kind==sedit::OpKind::BaseLink)return sedit::base_at(w,o.a&0xFFFFu) && sedit::base_at(w,o.a>>16);   // by apply_base_links
    if(o.kind==sedit::OpKind::CityProvince)return sedit::base_slot(w,o.a) && sedit::state_at(w,o.c);   // written by apply_base_links, in the order of the edits
    if(o.kind==sedit::OpKind::TraitName)return sedit::apply_trait_name(w,o);   // traits1227: of 356.. alone (load_level)
    return sedit::apply_trait_def(w,o);
}
static bool still_owned(const Saved &s) {
    if(s.kind==TacticCodes)return tactics::codes(s.owner)==s.at;
    if(s.kind==FormationCodes)return formations::codes(s.owner)==s.at;
    if(s.kind==ShipCodes)return !memcmp(s.at,s.bytes.data(),8);   // the same buffer still
    if(s.kind==TraitCodes)return traitflags::codes(s.owner)==s.at;
    if(s.kind==GeoCodes)return geo::codes(s.owner)==s.at;
    if(s.kind==PostCodes)return postdefs::codes(s.owner)==s.at;
    if(s.kind==PolicyCodes)return policydefs::codes(s.owner)==s.at;
    if(s.kind==KingdomText)return s.id<=sedit::MaxKingdom && !memcmp(s.at,kingdom_ours[s.id],sedit::KingdomNameBytes);
    if(s.kind==AreaLinks || s.kind==AreaPlain)return sedit::area_slot(game_world(),s.id)==s.owner;
    return true;
}
static std::vector<sedit::Op> opened;   // edui1227-34: the traits and tactics open_locked opened, with the switch each had before
static unsigned restore() {
    unsigned n=0;
    for(const Saved &s:saved)if(still_owned(s)) {memcpy(s.at,s.bytes.data(),s.bytes.size());++n;}
    saved.clear();opened.clear();
    memset(geo_wanted,0,sizeof(geo_wanted));memset(geo_told,0,sizeof(geo_told));
    geo::reset();formations::reset();perks::reset();palette::reset();   // v7/v8/v9: the originals are read again from the restored objects
    limits::reset();   // v9: the caps hook passes the original outputs until an edited game writes its cap ops again
    tribes::reset();years::clear();   // map1224-16
    rivers::reset();   // audit1226-24
    sortie::reset();   // edui1227
    breathing::reset();   // breath1229
    policies::reset();flags::reset();councils::reset();   // map1224-20, 22
    sedit::reset_forms(sedit::form_rules());ships::marks_follow();forms_ready=false;   // ships1226
    extra_link::reset();   // traits1227: after the bytes above
    posts::reset();   // v12: no post trait until an edited game writes its PostTrait ops again
    memset(sedit::tactic_looks(),0,sedit::LastTactic+1);memset(sedit::tactic_arts(),0,sizeof(sedit::TacticArt)*(sedit::LastTactic+1));   // te1223, map1224-62
    return n;
}
// Adjacency: the lists hold the originals when this runs (restore first, or restore_links in a session); the edited cells' original areas
// come from the HexArea ops (c).
static void put_back(const uint8_t *owner) {   // te1223: one definition as the game has it (a new tactic taken away)
    for(const Saved &s:saved)if(s.owner==owner && still_owned(s))memcpy(s.at,s.bytes.data(),s.bytes.size());
}
static unsigned links_logged;
static unsigned apply_links(const sedit::World &w,const sedit::EditSet &set) {
    std::vector<sedit::Adjacency> adj;std::vector<uint8_t> changed;unsigned dropped=0;
    if(!sedit::moves_cells(set) && !sedit::has_links(set))return 0;
    const unsigned n=sedit::compute_links(w,set,adj,changed,&dropped);
    for(unsigned a=1;a<=sedit::MaxArea && n;++a)if(changed[a])if(uint8_t *ar=sedit::area_at(w,a)) {
        note(ar,ar+sedit::off::AreaAdjacent,sedit::off::AreaAdjMask+1-sedit::off::AreaAdjacent,AreaLinks,a);
        sedit::write_adjacency(w,a,adj[a]);
    }
    if(links_logged<16 && (n || dropped)) {++links_logged;editor_log("scenario_editor_adjacency",n,dropped);}
    return n;
}
// baseid-105: 필요 도시 수 of every 지역이점 the player did not set himself, in the share of the original map. Runs on the original 주 bytes (restore first).
static void fit_geo(const sedit::World &w,const sedit::EditSet &set) {
    const std::vector<sedit::GeoFit> fit=sedit::geo_fit(w,set.ops);unsigned n=0;
    for(unsigned id=1;id<=sedit::MaxGeo;++id)if(uint8_t *g=sedit::geo_at(w,id)) {
        const geo::Original *o=geo::original(w,id);if(!o)continue;
        geo_wanted[id]=sedit::geo_fit_need(o->need,fit[id].was,fit[id].now);
        if(sedit::geo_need_chosen(set.ops,id) || geo::read(g,0)==geo_wanted[id])continue;
        if(write_op(w,sedit::Op{sedit::OpKind::GeoDef,id,sedit::GeoFieldNeed,geo_wanted[id]})) {++n;editor_log("scenario_editor_geo_fit",id|(geo_wanted[id]<<8),fit[id].was|(fit[id].now<<8));}
    }
    if(n)editor_log("scenario_editor_geo_fitted",n,0);
}
static std::wstring geo_news(const sedit::World &w,const sedit::EditSet &set) {   // for the status line: what changed since it was last asked
    std::wstring out;
    for(unsigned id=1;id<=sedit::MaxGeo;++id)if(const geo::Original *o=geo::original(w,id)) {
        const unsigned now=geo_wanted[id]?geo_wanted[id]:o->need,was=geo_told[id]?geo_told[id]:o->need;geo_told[id]=now;
        if(now==was || sedit::geo_need_chosen(set.ops,id))continue;
        const std::wstring state=sedit::state_name(w,sedit::state_with(w,id));
        out+=L" "+state+L" 지역이점 조건은 성 "+std::to_wstring(sedit::geo_city_count(w,id))+L"곳 중 "+std::to_wstring(now)+L"곳으로 맞췄습니다.";
    }
    return out;
}
// baseid-38: the neighbour lists of the bases (+0x58) without the voided ones and with the new cities, and a new city's 주 (+0xCE): common data.
static void apply_base_links(const sedit::World &w,const sedit::EditSet &set) {
    fit_geo(w,set);   // before a new city gets its 주
    for(const sedit::Op &o:set.ops) {   // the 주 of the cities, in the order of the edits: a new one takes that of the city whose land it is on, then what was chosen
        const bool made=o.kind==sedit::OpKind::BaseFound;if(!made && o.kind!=sedit::OpKind::CityProvince)continue;
        uint8_t *c=sedit::base_slot(w,o.a),*home=made?sedit::base_slot(w,o.b):nullptr;if(!c || (made && !home))continue;
        note(c,c+sedit::CityState,1,BaseLinked);c[sedit::CityState]=made?home[sedit::CityState]:static_cast<uint8_t>(o.c);
    }
    if(!sedit::links_bases(set.ops))return;
    const std::vector<sedit::BaseLinks> l=sedit::compute_base_links(w,set.ops);unsigned n=0;
    for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))if(uint8_t *o=sedit::base_slot(w,b))if(memcmp(o+sedit::BaseAdjacent,l[b].to,sedit::BaseLinkMax)) {
        note(o,o+sedit::BaseAdjacent,sedit::BaseLinkMax,BaseLinked);memcpy(o+sedit::BaseAdjacent,l[b].to,sedit::BaseLinkMax);++n;
    }
    static unsigned logged;const bool log=logged<24;if(log)++logged;
    // baseid-61: a new gate's own list. Nothing to put back: the object is ours and goes with the game.
    unsigned gates=0;
    for(const sedit::Op &o:set.ops)if(o.kind==sedit::OpKind::BaseCreate) {
        const unsigned g=sedit::new_base(o);uint8_t *at=sedit::base_at(w,g);if(!at || g>sedit::LastNewGate)continue;
        const uint8_t *to=l[g].to;memcpy(at+sedit::BaseAdjacent,to,sedit::BaseLinkMax);++gates;
        unsigned count=0;while(count<sedit::BaseLinkMax && to[count])++count;
        if(log)editor_log("scenario_editor_gate_links",g|(count<<8),to[0]|(to[1]<<8)|(to[2]<<16)|(static_cast<unsigned>(to[3])<<24));   // gate | neighbours << 8, the first four
    }
    if(log)editor_log("scenario_editor_base_links",n,gates);
}
static sedit::BaseLinks base_links_before(const sedit::World &w,unsigned b) {   // te1222-32: the list as it was before every edit (none for a new gate)
    sedit::BaseLinks l;const uint8_t *o=sedit::base_slot(w,b);if(!o || sedit::makes_gate(edit::current.ops,b))return l;
    memcpy(l.to,o+sedit::BaseAdjacent,sedit::BaseLinkMax);
    for(const Saved &s:saved)if(s.kind==BaseLinked && s.at==o+sedit::BaseAdjacent && s.bytes.size()==sedit::BaseLinkMax)memcpy(l.to,s.bytes.data(),sedit::BaseLinkMax);
    return l;
}
static void restore_links() {   // edit session: back to the original lists before computing again
    for(size_t i=0;i<saved.size();) {
        if(saved[i].kind!=AreaLinks && saved[i].kind!=BaseLinked) {++i;continue;}
        if(still_owned(saved[i]))memcpy(saved[i].at,saved[i].bytes.data(),saved[i].bytes.size());
        saved.erase(saved.begin()+static_cast<long long>(i));
    }
}
// v7: the in-game description (+0x3C, 50 characters) of a trait the edits change, from the editor's sentence (user 2026-12-03 「개성 효과를
// 해석해서 자연어로」). Common data like 자기 부대 포함: written after every load of the edited game, the original put back for any other.
// te1223 (user 2026-12-23 「개성 설명이나 전법설명 도 당연히 편집할 수 있어야겠지」): the player's own text goes first, also for a trait that works by its number.
static void write_desc(const sedit::World &w,unsigned id,const sedit::EditSet &set) {
    uint8_t *t=sedit::trait_at(w,id);if(!t)return;
    extra_link::settle(w,id,set.ops);   // traits1227
    if(const sedit::Op *own=set.find_keyed(sedit::OpKind::Text,id,sedit::TextTraitDesc))if(!sedit::text_of(own->c).empty()) {put_desc(t,sedit::text_of(own->c));return;}
    const sedit::names::TraitView view=sedit::names::trait_view(t,id);
    if(!view.e1 && !view.e2 && sedit::settled_trait(id)) {put_desc(t,sedit::trait_form_words(w,id));return;}   // ships1226
    if((!view.e1 && !view.e2) || sedit::names::id_coded_trait(id))return;   // effects coded by trait id (황건·조정·비계 …): keep the original text
    put_desc(t,sedit::names::trait_brief(view,sedit::off::TraitDescChars));
}
// map1224-22: the sentence of a policy whose effects or trait the edits change; the player's own text goes first.
static void write_policy_desc(const sedit::World &w,unsigned id,const sedit::EditSet &set=edit::current) {
    uint8_t *p=sedit::policy_at(w,id);if(!p)return;
    if(const sedit::Op *own=set.find_keyed(sedit::OpKind::Text,id,sedit::TextPolicyDesc))if(!sedit::text_of(own->c).empty()) {sedit::apply_policy_text(w,*own);return;}
    uint32_t word=0;bool ours=false;
    for(const sedit::Op &o:set.ops)if(o.a==id) {if(o.kind==sedit::OpKind::PolicyTrait) {word=o.c;ours=true;}else if(o.kind==sedit::OpKind::PolicyDef && o.b<sedit::PolicyEffects)ours=true;}
    note(p,p+sedit::PolicyName,sedit::PolicyEnd-sedit::PolicyName,Plain);
    if(ours)sedit::put_text(p,sedit::PolicyDesc,sedit::PolicyDescChars+1,sedit::policy_sentence(w,id,word,sedit::text_at(sedit::trait_at(w,sedit::policy_trait_number(word)),sedit::off::TraitName,5)));
}
static unsigned apply_descs(const sedit::World &w,const sedit::EditSet &set) {
    std::vector<uint8_t> seen(sedit::LastTrait+1,0);unsigned n=0;
    for(unsigned id=1;id<=sedit::MaxPolicy;++id) {
        bool ours=false;for(const sedit::Op &o:set.ops)ours=ours || (o.a==id && (o.kind==sedit::OpKind::PolicyTrait || o.kind==sedit::OpKind::PolicyDef));
        if(ours) {write_policy_desc(w,id,set);++n;}
    }
    for(const sedit::Op &o:set.ops)if(((o.kind==sedit::OpKind::TraitDef && !(o.b==sedit::TraitFieldColor || o.b==sedit::TraitFieldFlags)) || ((o.kind==sedit::OpKind::TraitShip || o.kind==sedit::OpKind::TraitForm) && o.a>=256)) && o.a>=1 && o.a<=sedit::LastTrait && !seen[o.a]) {seen[o.a]=1;write_desc(w,o.a,set);++n;}
    return n;
}
// edui1227-34: what the original would take away from the officers the player gave it to (sedit::locked_given). At a start and a load, and while editing whenever the list changed.
static unsigned open_locked(const sedit::World &w,const std::vector<sedit::Op> &ops) {
    unsigned traits=0,tactics=0;
    for(const sedit::Op &o:sedit::locked_given(w,ops)) {
        const bool trait=o.kind==sedit::OpKind::TraitDef;uint8_t *t=trait?sedit::trait_at(w,o.a):sedit::tactic_at(w,o.a);const uint32_t was=trait?static_cast<uint32_t>(sedit::read_trait_field(t,o.b)):sedit::read_tactic_field(t,o.b);
        if(write_op(w,o)) {++(trait?traits:tactics);opened.push_back(sedit::Op{o.kind,o.a,o.b,was});}
    }
    if(traits || tactics)editor_log("scenario_editor_opened",traits,tactics);
    return traits+tactics;
}
static void watch_locked() {
    static size_t seen=~size_t(0);static unsigned stamp=~0u,last=0;const size_t n=edit::current.ops.size();const unsigned value=n?edit::current.ops.back().c:0u;
    if(n==seen && edit::dirty==stamp && value==last)return;   // value: another one chosen in the same slot takes the place of the last edit
    seen=n;stamp=edit::dirty;last=value;const sedit::World w=game_world();
    sedit::learn_extras(edit::current.ops);sedit::refresh_extras(w);   // traits1227: a trait of the original switched off is not stored for one of ours (226DB0)
    if(!opened.empty()) {   // taken away from him again (되돌리기): shut as it was
        const sedit::GivenSpecials g=sedit::given_by(edit::current.ops);std::vector<sedit::Op> keep;for(const sedit::Op &o:opened)if(g.has(o))keep.push_back(o);else write_op(w,o);
        opened.swap(keep);
    }
    open_locked(w,edit::current.ops);
}
static sedit::Counts apply(const sedit::World &w,const sedit::EditSet &set) {
    sedit::Counts c;geo::applying=&set;
    for(const sedit::Op &o:set.ops)if(sedit::load_level(o)) {if(write_op(w,o))++c.applied;else ++c.refused;}
    open_locked(w,set.ops);
    if(const unsigned n=sedit::keep_readable_traits(w,set.ops,posts::slot_limit()))editor_log("scenario_editor_traits_cut",n,posts::slot_limit());   // edui1227-34
    limits::cities_from(set);
#ifndef NO_RUNTIME_LOG
    LARGE_INTEGER t0{},t1{},hz{};QueryPerformanceCounter(&t0);
#endif
    apply_links(w,set);
    apply_base_links(w,set);memcpy(geo_told,geo_wanted,sizeof(geo_told));
#ifndef NO_RUNTIME_LOG
    // What the neighbour tables cost at a start / load of an edited game (user 2026-12-18 「불러올때마다 계산하면 … 비용이 클까봐」): microseconds, ops.
    if(QueryPerformanceCounter(&t1) && QueryPerformanceFrequency(&hz) && hz.QuadPart && !set.ops.empty())
        editor_log("scenario_editor_links_us",static_cast<unsigned>((t1.QuadPart-t0.QuadPart)*1000000/hz.QuadPart),static_cast<unsigned>(set.ops.size()));
#endif
    for(const sedit::Op &o:set.ops)if(o.kind==sedit::OpKind::Text && o.b==sedit::TextGeoName)write_geo_name(w,o,set);
    if(const unsigned d=apply_descs(w,set))editor_log("scenario_editor_trait_desc",d,0);
    if(sedit::has_council_ops(set.ops))if(const unsigned n=sedit::settle_council(w))editor_log("scenario_editor_council",n,0);   // map1224-21: the policies stand in their rows now
#ifndef NO_RUNTIME_LOG
    seats_told=!sedit::has_council_ops(set.ops);
#endif
    policies::refresh();geo::applying=nullptr;
    return c;
}
}
// Area cells changed in the session (paint, transfer, undo): adjacency again from the original lists.
static void refresh_links() {
    sedit::World w=game_world();
    fixdefs::restore_links();
    fixdefs::apply_links(w,edit::current);
    fixdefs::apply_base_links(w,edit::current);
}
// ---- 지역 추가 (area_ext_model.h; docs/AREA_EXT.md). In the new game / load hooks after the originals are back
// and before every other op, so the area is in use for the ops and for the original rebuild 331FE0 (area list, owners, labels).
namespace area_ext {
static std::vector<unsigned> made;   // of the game in memory, for the log lines
static bool state_due;
static void create(const sedit::World &w,const sedit::EditSet &set,bool new_game) {
    for(const sedit::Op &o:set.ops)if(o.kind==sedit::OpKind::AreaCreate) {
        const unsigned why=sedit::area_prepare_check(w,o);
        if(!why) {
            uint8_t *a=sedit::area_slot(w,o.a);
            for(const sedit::AreaBytes &b:sedit::area_create_bytes())fixdefs::note(a,a+b.at,b.width,fixdefs::AreaPlain,o.a);
            sedit::area_prepare(w,o,new_game);made.push_back(o.a);   // its centre cell when the op's turn comes among the map ops
        }
        editor_log("scenario_editor_area_create",o.a|(why<<16)|(new_game?1u<<24:0u),sedit::area_create_centre(o)|(sedit::area_create_terrain(o)<<16));
    }
    state_due=!made.empty();
    if(state_due)clear_cost_cache();   // area pair costs of the game before: the original clears them only once, at its start (C11E0 <- 153150)
}
static void reset() {if(!made.empty())clear_cost_cache();made.clear();state_due=false;}
// 중심 옮기기 (baseid-17): the centre cell +0x3A is common data; keep the original before the map ops move it.
static void note_moves(const sedit::World &w,const sedit::EditSet &set) {
    unsigned n=0;
    for(const sedit::Op &o:set.ops)if(uint8_t *a=sedit::area_at(w,o.a)) {
        if(o.kind==sedit::OpKind::AreaMove) {fixdefs::note(a,a+sedit::off::AreaCenter,2,fixdefs::AreaPlain,o.a);++n;}
        if(o.kind==sedit::OpKind::AreaVoid) {fixdefs::note(a,a+sedit::off::AreaInitBase,1,fixdefs::AreaPlain,o.a);++n;}   // baseid-38
        if(o.kind==sedit::OpKind::GateTurn || o.kind==sedit::OpKind::GateAngle) {fixdefs::note(a,a+sedit::AreaDirection,2,fixdefs::AreaPlain,o.a);++n;}
    }
    if(n) {clear_cost_cache();editor_log("scenario_editor_area_moves",n,0);}
}
#ifndef NO_RUNTIME_LOG
// At the first player screen after a new game / load: what the original rebuild made of the new areas.
static void log_state() {
    if(!state_due)return;
    state_due=false;
    const sedit::World w=game_world();
    for(unsigned n:made) {
        uint8_t *a=sedit::area_at(w,n);
        if(!a) {editor_log("scenario_editor_area_lost",n,0);continue;}
        unsigned cells=0;for(unsigned h=0;h<sedit::HexCount;++h)if(uint8_t *x=sedit::hex_at(w,h))if(sedit::field<uint16_t>(x,sedit::off::HexArea)==n)++cells;
        unsigned near_n=0;for(unsigned i=0;i<8;++i)if(sedit::field<uint16_t>(a,sedit::off::AreaAdjacent+i*2))++near_n;
        // owner (+0x78) | home << 8 | neighbours << 16 | 3D object made << 24; cells counted | cells the game counts (+0x76) << 16
        editor_log("scenario_editor_area_state",a[0x78]|(a[sedit::off::AreaHomeBase]<<8)|(near_n<<16)|(pointer(a,0x80)?1u<<24:0u),cells|(static_cast<unsigned>(sedit::field<uint16_t>(a,sedit::off::AreaTiles))<<16));
        editor_log("scenario_editor_area_values",n|(sedit::area_loose_cells(w,n)<<16),sedit::field<uint16_t>(a,sedit::off::AreaPopulation)|(static_cast<unsigned>(a[sedit::off::AreaSecurity])<<16));
    }
}
#endif
}
#include "scenario_editor_common_forms.inl"   // formrules1228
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
    case sedit::PrFormation:if(sedit::our_form(p.target) && !sedit::formation_at(w,p.target))return p.field<sedit::FormStats?sedit::form_rules().defs[p.target].value[p.field]:sedit::ProbeMissing;   // edui1228-25: one of ours has no row in the game
        return sedit::formation_at(w,p.target) && p.field<sedit::FormationFields?formations::read(w,p.target,p.field):sedit::ProbeMissing;
    case sedit::PrGeo: {uint8_t *g=sedit::geo_at(w,p.target);if(!g)return sedit::ProbeMissing;return p.field<sedit::GeoFieldLook?geo::read(g,p.field):g[sedit::GeoIcon];}
    case sedit::PrPerk:return perks::available() && p.target<sedit::PerkCells?perks::read(p.target):sedit::ProbeMissing;
    case sedit::PrPalette:return palette::available() && p.target<sedit::ColorSlots?palette::read(p.target):sedit::ProbeMissing;
    case sedit::PrCap:return sedit::cap_cell_on(p.target,p.field)?limits::read(p.target,p.field):sedit::ProbeMissing;
    case sedit::PrPost: {uint8_t *e=sedit::entry(w,sedit::PostTable,p.target);return e && p.field<sedit::PostFields?postdefs::read(e,p.field):sedit::ProbeMissing;}   // local403
    case sedit::PrPostTrait:return p.target<=sedit::MaxPost?posts::read(p.target):sedit::ProbeMissing;
    case sedit::PrTreasureTrait:return p.target>=1 && p.target<=sedit::MaxTreasure?posts::read_item(p.target):sedit::ProbeMissing;   // ui1210-36
    case sedit::PrPolicyLevel: {uint8_t *e=sedit::policy_effect_at(w,p.target);return e && p.field<sedit::PolicyLevels?policydefs::read(e,p.field):sedit::ProbeMissing;}   // map1224-22
    case sedit::PrPolicyTrait:return p.target<=sedit::MaxPolicy?policies::read(p.target):sedit::ProbeMissing;
    case sedit::PrFlagLetter:return p.target<=sedit::MaxForce?flags::read(p.target):sedit::ProbeMissing;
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
    for(uint32_t t=1;t<=sedit::MaxTactic;++t)if(sedit::tactic_at(w,t))for(uint8_t f=0;f<sedit::TacticFieldBase;++f)ps.push_back({sedit::PrTacticField,f,t});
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
    if(stage==StageRestore && pristine_have) {
        want=pristine;if(common_forms::stats_in)want.erase(std::remove_if(want.begin(),want.end(),[](const sedit::Expect &e){return e.p.kind==sedit::PrFormation;}),want.end());   // formrules1228: 진형 규칙 changed these rows
        compare(StageRestore,want,w);
    }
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
static bool areas_joined;   // te1221 round 1: live_cell gave a cell painted passable an area, or took it from one painted impassable (the caller recolours)
static unsigned first_area(unsigned cell);   // before any edit, below (origin)
static int cell_height(unsigned hex);
static unsigned home_area(const sedit::World &w,unsigned cell) {   // of a cell that can be walked again: the one it left, the scenario's own, else its neighbours'
    const sedit::Op *o=edit::current.find(sedit::OpKind::HexArea,cell);if(o && sedit::area_at(w,o->b))return o->b;
    const unsigned first=first_area(cell);return first && sedit::area_at(w,first)?first:sedit::nearest_area(w,cell);
}
static bool live_cell(const sedit::Op &op,std::vector<edit::UndoCell> *stroke,unsigned &refused,bool keep_height=true) {
    sedit::World w=game_world();
    uint8_t *h=sedit::hex_at(w,op.a);if(!h)return false;
    uint32_t old=op.kind==sedit::OpKind::Terrain?sedit::field<uint8_t>(h,sedit::off::HexTerrain):sedit::field<uint16_t>(h,sedit::off::HexArea);
    const sedit::Op *prev=edit::current.find(op.kind,op.a);
    sedit::Op kept=op;
    if(op.kind==sedit::OpKind::Terrain) {
        if(keep_height)kept.c=prev?prev->c:0;
        const int before=prev?sedit::op_height(*prev):0;
        const unsigned area=sedit::field<uint16_t>(h,sedit::off::HexArea);
        if(old==kept.b && before==sedit::op_height(kept))return false;
        if(old==kept.b) {   // the height alone: the same cells as the terrain brush (paintable, no facility or army)
            if(!sedit::op_valid(kept) || !sedit::paintable_terrain(old) || sedit::cell_occupied(w,op.a)) {++refused;return false;}
        } else if(!sedit::apply_map_op(w,kept,true)) {++refused;return false;}
        if(area && !sedit::field<uint16_t>(h,sedit::off::HexArea)) {   // te1222-28: impassable now; the area it left stays in an op, for the way back and the neighbour lists
            const sedit::Op *had=edit::current.find(sedit::OpKind::HexArea,op.a);
            if(stroke)stroke->push_back({sedit::OpKind::HexArea,op.a,area,had!=nullptr,had?*had:sedit::Op{sedit::OpKind::HexArea,0,0,0}});   // before the terrain: put back after it
            if(!had)edit::current.put(sedit::Op{sedit::OpKind::HexArea,op.a,area,area});
            areas_joined=true;prev=edit::current.find(op.kind,op.a);
        }
        marks::note(op.a,old);marks::queue(op.a,kept.b,sedit::op_height(kept));
    } else {
        if(old==op.b)return false;
        if(!sedit::apply_map_op(w,op,true)) {++refused;return false;}
        kept.c=prev?prev->c:old;   // v6: a HexArea op keeps the cell's area before the first edit (adjacency)
    }
    if(stroke)stroke->push_back({op.kind,op.a,old,prev!=nullptr,prev?*prev:sedit::Op{op.kind,0,0,0}});
    edit::current.put(kept);++edit::change_serial;
    // te1221 round 1 (user 「이동불가 타일이 아직도 편집이 안되는 문제」): a 통행불가 / 험산 / 절벽 / 급류 cell has no area; painted passable it joins
    // the area of its neighbours in the same stroke (one undo step), so no passable ground is left without an area.
    if(op.kind==sedit::OpKind::Terrain && old!=kept.b && sedit::impassable_terrain(old) && !sedit::impassable_terrain(kept.b))
        if(uint8_t *x=sedit::hex_at(w,op.a))if(!sedit::field<uint16_t>(x,sedit::off::HexArea))
            if(const unsigned joined_area=home_area(w,op.a)) {unsigned skip=0;if(live_cell(sedit::Op{sedit::OpKind::HexArea,op.a,joined_area,0},stroke,skip))areas_joined=true;}
    return true;
}
// te1221 round 1: a cell's drawing flags (TerrainStyle op, San14MarkFlags) in the open stroke; the mark goes again with the new flags.
static bool live_style(unsigned cell,unsigned flags,std::vector<edit::UndoCell> *stroke) {
    const sedit::World w=game_world();
    uint8_t *h=sedit::hex_at(w,cell);if(!h)return false;
    const sedit::Op *prev=edit::current.find_keyed(sedit::OpKind::TerrainStyle,cell,0);
    const unsigned old=prev?prev->c:0u;
    if(old==flags)return false;
    if(stroke)stroke->push_back({sedit::OpKind::TerrainStyle,cell,old,prev!=nullptr,prev?*prev:sedit::Op{sedit::OpKind::TerrainStyle,0,0,0}});
    if(flags)edit::current.put(sedit::Op{sedit::OpKind::TerrainStyle,cell,0,flags});
    else edit::current.remove_keyed(sedit::OpKind::TerrainStyle,cell,0);
    const unsigned t=sedit::field<uint8_t>(h,sedit::off::HexTerrain);
    marks::note(cell,t);marks::queue(cell,t,cell_height(cell));
    return true;
}
#include "scenario_editor_shape.inl"   // te1222
static void begin_stroke() {
    if(edit::stroke_open)return;
    edit::undo.emplace_back();edit::stroke_open=true;edit::stroke_ops=edit::current.ops;ground_edit::stroke_opened();
    if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
}
static void end_stroke() {
    if(edit::stroke_open && !edit::undo.empty() && edit::undo.back().cells.empty() && !edit::undo.back().shot)edit::undo.pop_back();
    else if(edit::stroke_open && !edit::undo.empty())edit::undo.back().list.keep(edit::stroke_ops,edit::current.ops);
    edit::stroke_ops.clear();
    edit::stroke_open=false;
    if(recolor_pending) {lines_moved=true;recolor_areas();}
}
static bool paint_area(unsigned hex,unsigned value,unsigned radius) {   // te1222: the ground is painted in scenario_editor_shape.inl
    begin_stroke();
    bool any=false;unsigned refused=0;
    for(unsigned cell:sedit::hex_disc(hex,radius))if(live_cell(sedit::Op{sedit::OpKind::HexArea,cell,value,0},&edit::undo.back().cells,refused))any=true;
    if(any) {++edit::dirty;refresh_owners();refresh_links();}
    if(refused && !any)session::say(L"이 칸은 바꿀 수 없습니다 (거점·시설·부대가 있는 칸, 영역의 중심 칸).");
    return any;
}
static int cell_height(unsigned hex) {const sedit::Op *o=edit::current.find(sedit::OpKind::Terrain,hex);return o?sedit::op_height(*o):0;}
// te1221 round 1 성 터 단추: 「성 터 다시 맞추기」 stands the place's cells (15..18 within one cell of its centre) flat now, even an original
// place (TerrainStyle San14MarkPadForce, one undo step); 「성 터 평평하게」 켬/끔 is the map-wide option (TerrainOption, a keyed step).
// te1221 (user 「성터 평평하게랑 성터 다시 맞추기는 눌러도 무슨 기능인지 모르겠어」): -1 no place here, 0 already levelled, 1 levelled now.
// spread: the highest place cell minus the lowest one, as drawn before the change (-1 when the renderer cannot say).
static int place_pad(unsigned area,int &spread) {
    spread=-1;
    const sedit::World w=game_world();
    uint8_t *a=sedit::area_at(w,area);if(!a)return -1;
    const unsigned centre=sedit::field<uint16_t>(a,sedit::off::AreaCenter);
    std::vector<unsigned> cells;
    for(unsigned cell:sedit::hex_disc(centre,1))if(uint8_t *h=sedit::hex_at(w,cell)) {
        const unsigned t=sedit::field<uint8_t>(h,sedit::off::HexTerrain);if(t>=15 && t<=18)cells.push_back(cell);
    }
    if(cells.empty())return -1;
    float lo=1.0e30f,hi=-1.0e30f;bool seen=true;
    for(unsigned cell:cells) {const float g=marks::ground(cell);if(g<-1.0e29f)seen=false;lo=std::min(lo,g);hi=std::max(hi,g);}
    if(seen)spread=static_cast<int>(hi-lo+0.5f);
    end_stroke();begin_stroke();
    bool any=false;
    for(unsigned cell:cells) {
        const sedit::Op *s=edit::current.find_keyed(sedit::OpKind::TerrainStyle,cell,0);
        if(live_style(cell,(s?s->c:0u)|San14MarkPadForce,&edit::undo.back().cells))any=true;
    }
    end_stroke();
    if(any) {++edit::dirty;marks::flush();}
    return any?1:0;
}
static bool pads_off() {const sedit::Op *o=edit::current.find_keyed(sedit::OpKind::TerrainOption,sedit::TerrainOptionPadsOff,0);return o && o->c;}
// v5: planned cell ops (거점 칸 붓 in the open stroke of a drag; 어울림 붓 and 개수로 넘기기 as one undo step). Returns the cells changed.
static unsigned stroke_ops(const std::vector<sedit::Op> &ops,unsigned &refused) {
    begin_stroke();areas_joined=false;
    unsigned done=0;bool terrain=false,area=false;
    for(const sedit::Op &op:ops)if(live_cell(op,&edit::undo.back().cells,refused)) {++done;(op.kind==sedit::OpKind::Terrain?terrain:area)=true;}
    area=area || areas_joined;
    if(done) {++edit::dirty;if(terrain) {clear_cost_cache();marks::flush();} if(area) {refresh_owners();refresh_links();}}
    return done;
}
static unsigned paint_ops(const std::vector<sedit::Op> &ops,unsigned &refused) {
    end_stroke();refused=0;
    const unsigned done=stroke_ops(ops,refused);
    end_stroke();
    return done;
}
// baseid-35: a new gate with officers in it does not go away or to another force's city (되돌리기 of those steps keeps the map only).
static bool gate_held(const sedit::World &w,unsigned gate) {
    if(!sedit::gate_people(w,gate))return false;
    session::say(L"이 관문에 무장이 있습니다. 무장을 먼저 다른 거점으로 옮기세요.");return true;
}
static bool live_area_base(unsigned area,unsigned base) {
    sedit::World w=game_world();uint8_t *a=sedit::area_at(w,area);
    if(!a || !sedit::base_at(w,base))return false;
    if(const unsigned gate=sedit::gate_number_of(edit::current.ops,area))if(sedit::base_force(w,gate)!=sedit::base_force(w,base) && gate_held(w,gate))return false;
    const uint32_t old=sedit::field<uint8_t>(a,sedit::off::AreaHomeBase)|(static_cast<uint32_t>(sedit::field<uint8_t>(a,sedit::off::AreaInitBase))<<8);   // local378: undo restores +0x35 (low byte) and +0x34
    {const sedit::Op *was=edit::current.find(sedit::OpKind::AreaBase,area);   // baseid-115: 그대로 두기 is a choice too, kept in the file
     if((old&0xFFu)==base && (old>>8)==base && was && was->b==base && was->c)return true;}
    // baseid-95: an original gate that somebody holds stands on that force's land (the original moves the land with the gate)
    for(unsigned g=sedit::FirstGate;g<=sedit::MaxBase;++g)if(sedit::gate_area(w,g)==area && sedit::base_force(w,g) && sedit::base_force(w,g)!=sedit::base_force(w,base)) {
        session::say(L"이 지역에는 다른 세력의 관문이 있습니다. 관문의 주인을 먼저 바꾸세요.");return false;}
    const sedit::Op op=sedit::area_home_op(area,base,true);
    const sedit::Op *prev=edit::current.find(op.kind,area);
    end_stroke();
    edit::Undo u;u.cells.push_back({op.kind,area,old,prev!=nullptr,prev?*prev:sedit::Op{}});
    if(!sedit::apply_map_op(w,op,true))return false;
    edit::current.put(op);edit::undo.push_back(std::move(u));++edit::dirty;
    refresh_owners();
    sync_corps_runtime(1);
    return true;
}
// baseid-115: the home cities of several areas, named by the player in one 되돌리기. An area another force's gate stands on stays (as live_area_base refuses it).
static unsigned live_area_homes(const std::vector<std::pair<unsigned,unsigned>> &homes) {
    const sedit::World w=game_world();end_stroke();edit::Undo u;
    for(const auto &h:homes) {
        uint8_t *a=sedit::area_at(w,h.first);if(!a || !sedit::base_at(w,h.second))continue;
        bool held=false;const unsigned to=sedit::base_force(w,h.second),made=sedit::gate_number_of(edit::current.ops,h.first);
        for(unsigned g=sedit::FirstGate;g<=sedit::MaxBase;++g)held=held || (sedit::gate_area(w,g)==h.first && sedit::base_force(w,g) && sedit::base_force(w,g)!=to);
        if(held || (made && sedit::base_force(w,made)!=to && sedit::gate_people(w,made)))continue;
        const uint32_t old=sedit::field<uint8_t>(a,sedit::off::AreaHomeBase)|(static_cast<uint32_t>(sedit::field<uint8_t>(a,sedit::off::AreaInitBase))<<8);
        const sedit::Op op=sedit::area_home_op(h.first,h.second,true);const sedit::Op *prev=edit::current.find(op.kind,op.a);
        const edit::UndoCell cell{op.kind,h.first,old,prev!=nullptr,prev?*prev:sedit::Op{}};
        if(!sedit::apply_map_op(w,op,true))continue;
        u.cells.push_back(cell);edit::current.put(op);
    }
    const unsigned n=static_cast<unsigned>(u.cells.size());if(!n)return 0;
    edit::undo.push_back(std::move(u));++edit::dirty;
    refresh_owners();sync_corps_runtime(1);
    editor_log("scenario_editor_area_homes",n,static_cast<unsigned>(homes.size()));
    return n;
}
// Structural ops (v5: one or more in one undo step, e.g. 군주 이동 + 빈 성으로). All or nothing: a refused op restores the snapshot.
static bool live_structure_ops(const std::vector<sedit::Op> &ops) {
    if(ops.empty())return false;
    for(const sedit::Op &op:ops)if(!sedit::op_valid(op))return false;
    end_stroke();
    sedit::World w=game_world();
    edit::Undo u;u.shot.reset(new snap::Shot);snap::take(w,*u.shot);u.ops_before=edit::current.ops.size();u.ops_added=0;
    for(const sedit::Op &op:ops)if(op.kind==sedit::OpKind::PersonNew)snap::add_new_person(*u.shot,w,op.a);   // te1223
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
    sedit::settle_choices(w,edit::current.ops);   // baseid-130
    u.ops_added=edit::current.ops.size()-u.ops_before;
    edit::undo.push_back(std::move(u));++edit::dirty;
    if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    refresh_owners();
    sync_corps_runtime(1);
    return true;
}
// te1222 (user 「관문도 빈세력으로 만들기」): a gate made here stands without an owner, or belongs to its city again; one 되돌리기.
static bool live_gate_free(unsigned gate,bool on) {
    const sedit::World w=game_world();const sedit::Op op{sedit::OpKind::GateFree,gate,0,on?1u:0u};
    if(!sedit::op_valid(op) || !sedit::base_at(w,gate) || sedit::gate_free(edit::current.ops,gate)==on)return false;
    end_stroke();
    edit::Undo u;u.raw.reset(new snap::Shot);snap::take(w,*u.raw);u.bundle=true;u.all_ops=edit::current.ops;
    if(on)edit::current.put(op);
    else {
        edit::current.remove_keyed(op.kind,op.a,op.b);
        for(const sedit::Op &o:sedit::gate_stayers(w,edit::current.ops,gate))edit::current.put(o);   // they are 재야 here already
    }
    edit::undo.push_back(std::move(u));++edit::dirty;
    if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    base_ext_hooks::gate_values(w,gate,edit::current.ops);
    refresh_owners();sync_corps_runtime(1);
    editor_log("scenario_editor_gate_free",gate,on?1u:0u);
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
    if(sedit::has_forms(ops) && !fixdefs::start_forms(w)) {editor_log("scenario_editor_edit_refused",static_cast<unsigned>(ops[0].kind),ops[0].a|(ops[0].b<<16));return false;}   // ships1226: the rows are filled before the snapshot
    edit::Undo u;u.raw.reset(new snap::Shot);
    for(const Piece &p:pieces)if(p.at)snap::add(*u.raw,p.at,0,p.len);
    sedit::admit_extras(ops);   // traits1227
    if(std::any_of(ops.begin(),ops.end(),[](const sedit::Op &o) {return (sedit::extra_op(o) && o.b==sedit::TraitFieldBase) || (o.kind==sedit::OpKind::TacticDef && o.b==sedit::TacticFieldBase);}))sedit::refresh_extras(w);   // who holds it has the new base in the slot (trait_from keeps the old bytes)
    for(const sedit::Op &op:ops) {
        bool ok=false;
        if(sedit::load_level(op))ok=fixdefs::write_op(w,op);   // tactics, formations (v6), trait 자기 부대 포함
        else ok=sedit::apply_structure_op(w,op);
        if(!ok) {
            snap::restore(w,*u.raw);
            for(auto it=u.keyed.rbegin();it!=u.keyed.rend();++it) {if(it->had)edit::current.put(it->prev);else edit::current.remove_keyed(it->kind,it->a,it->b);}
            for(const edit::KeyedPrev &k:u.keyed)if(table_op(k.kind,k.a,k.b))table_back(k);   // the edits are the old ones already
            sedit::learn_extras(edit::current.ops);sedit::refresh_extras(w);
            editor_log("scenario_editor_edit_refused",static_cast<unsigned>(op.kind),op.a|(op.b<<16));
            return false;
        }
        const sedit::Op *prev=edit::current.find_keyed(op.kind,op.a,op.b);
        u.keyed.push_back({op.kind,op.a,op.b,prev!=nullptr,prev?*prev:sedit::Op{}});
        edit::current.put(op);
    }
    if(std::any_of(ops.begin(),ops.end(),[](const sedit::Op &o) {return (o.kind==sedit::OpKind::TraitDef && o.b==sedit::TraitFieldFlags) || (o.kind==sedit::OpKind::TacticDef && o.b==sedit::TacticFieldUsable);})) {sedit::learn_extras(edit::current.ops);sedit::refresh_extras(w);}   // traits1227-6: at once, not with the next frame: the steps after this one keep the slots as they are now
    edit::undo.push_back(std::move(u));++edit::dirty;
    if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    static unsigned logged;if(logged<40) {++logged;editor_log("scenario_editor_keyed",static_cast<unsigned>(ops[0].kind)|(static_cast<unsigned>(ops.size())<<8),ops[0].a|(ops[0].b<<16));}
    return true;
}
static unsigned copy_source=sedit::HexCount;   // 원작 지형 복사: the cell of the original map the next press takes
static unsigned original_terrain_of(const sedit::World &w,unsigned hex) {
    if(hex<sedit::HexCount && marks::original[hex]!=0xFF)return marks::original[hex];
    uint8_t *h=sedit::hex_at(w,hex);return h?sedit::field<uint8_t>(h,sedit::off::HexTerrain):0u;
}
static void requeue_places() {   // te1221: the place cells sent before take the map-wide pad option again
    const sedit::World w=game_world();
    for(unsigned cell=0;cell<sedit::HexCount;++cell)if(marks::original[cell]!=0xFF)if(uint8_t *h=sedit::hex_at(w,cell)) {
        const unsigned t=sedit::field<uint8_t>(h,sedit::off::HexTerrain);
        if(t>=15 && t<=18)marks::queue(cell,t,cell_height(cell));
    }
    marks::flush();
}
// The places (areas) the map-wide option reaches: a town / castle / gate / port cell made or moved in this session.
static unsigned moved_places() {
    const sedit::World w=game_world();
    std::vector<unsigned> areas;
    for(unsigned cell=0;cell<sedit::HexCount;++cell)if(marks::original[cell]!=0xFF)if(uint8_t *h=sedit::hex_at(w,cell)) {
        const unsigned t=sedit::field<uint8_t>(h,sedit::off::HexTerrain);
        if(t<15 || t>18 || t==marks::original[cell])continue;
        const unsigned a=sedit::field<uint16_t>(h,sedit::off::HexArea);
        if(a && std::find(areas.begin(),areas.end(),a)==areas.end())areas.push_back(a);
    }
    return static_cast<unsigned>(areas.size());
}
static void pads_turn() {
    const bool off=!pads_off();
    if(!live_keyed({sedit::Op{sedit::OpKind::TerrainOption,sedit::TerrainOptionPadsOff,0,off?1u:0u}},{}))return;
    requeue_places();
}
// The city / gate whose centre area this is (its map flag carries the base's name), 0 for a town / port / empty area.
static unsigned area_place_base(const sedit::World &w,unsigned area) {
    uint8_t *a=sedit::area_at(w,area);if(!a)return 0;
    const unsigned c=sedit::field<uint16_t>(a,sedit::off::AreaCenter);uint8_t *h=sedit::hex_at(w,c);if(!h)return 0;
    const unsigned t=sedit::field<uint8_t>(h,sedit::off::HexTerrain);
    if(t!=sedit::TerrainCity && t!=sedit::TerrainGate)return 0;
    const unsigned b=sedit::building_on(w,c);
    return b>=1 && b<=sedit::LastNewBase && sedit::base_at(w,b)?b:0u;
}
// ---- baseid-22 (user 2026-12-18 「일단 이름도 실시간으로 안바뀌고 모델링도 안움직이고 이래선 바뀌었는지 알길이 없잖아 … 실시간으로 옮기는
// 방법 찾아봐」, 「추천안대로」): one place's 3D object made again now, the way the original makes the whole map after a load (3314D0 binds
// object by object after the clear 333B40 let them go: 22A320 / 22A360 / 22A2A0 then 225860 / 2258C0 / 225790; the bind reads the building
// cell 22F190 and, for a gate, the angle area +0x70; a city's flag with its name is drawn by that object, 1CC560). The 3D manager makes and
// drops facility and unit objects the same way during play (225920 / 22A3A0, 225830 / 22A2E0). Game UI thread, with the map screen up
// (the bind places through it, 189A40). The area centre table of 18B100 (571B00 fills it once per load) is computed again too.
// docs/BASE_EXT_CREATE.md 9-1.
namespace models {
static bool ready() {return image && GA(GA_21462A8) && pointer(image,GA(GA_21462A8)) && scene();}
static void positions() {
    if(!image || !GA(GA_EEB0) || !GA(GA_18B100))return;
    Obj t=fn<Obj(__fastcall *)()>(GA_EEB0)();
    if(t)fn<unsigned long long(__fastcall *)(Obj)>(GA_18B100)(t);
}
// What the area's centre shows: its city / gate, or (a town / port) the area's own object.
static void place(const sedit::World &w,unsigned area) {
    if(!ready() || !GA(GA_225860) || !GA(GA_2258C0) || !GA(GA_225790) || !GA(GA_22A320) || !GA(GA_22A360) || !GA(GA_22A2A0))return;
    uint8_t *a=sedit::area_at(w,area);if(!a)return;
    const unsigned b=area_place_base(w,area);
    uint8_t *o=b?sedit::base_at(w,b):a;
    const unsigned at=!b?0x80u:sedit::city_number(b)?0x158u:0xB8u;   // the object pointer the bind keeps (225790 / 225860 / 2258C0)
    const bool had=pointer(o,at)!=nullptr;
    if(!b) {fn<void(__fastcall *)(Obj)>(GA_22A2A0)(o);fn<void(__fastcall *)(Obj)>(GA_225790)(o);}
    else if(sedit::city_number(b)) {fn<void(__fastcall *)(Obj)>(GA_22A320)(o);fn<void(__fastcall *)(Obj)>(GA_225860)(o);}
    else {fn<void(__fastcall *)(Obj)>(GA_22A360)(o);fn<void(__fastcall *)(Obj)>(GA_2258C0)(o);}
    positions();
    const bool has=pointer(o,at)!=nullptr;
    editor_log("scenario_editor_model_rebind",area|(b<<16),(had?1u:0u)|(has?2u:0u)|(sedit::field<uint16_t>(a,sedit::off::AreaCenter)<<8));
}
// 2026-12-21 terrain-edit v2 step 1 (marks::note_refit above): clear the height cache of the cells the ground changed under, then bind again
// the towns, ports, cities and gates whose centre is one of them, so they stand on the new ground. Game UI thread (marks::flush).
static void refit(const std::vector<unsigned> &cells) {
    Obj s=scene();if(!s || cells.empty())return;
    float *cache=reinterpret_cast<float *>(s+0x40);
    std::vector<uint8_t> hit(sedit::HexCount,0);unsigned cleared=0;
    for(unsigned h:cells)if(h<sedit::HexCount && !hit[h]) {hit[h]=1;cache[h]=0.0f;++cleared;}
    unsigned bound=0;
    if(ready()) {
        const sedit::World w=game_world();
        for(unsigned a=1;a<=sedit::MaxArea;++a) {
            uint8_t *x=sedit::area_at(w,a);if(!x || !sedit::area_kind_now(w,a))continue;
            const unsigned c=sedit::field<uint16_t>(x,sedit::off::AreaCenter);
            if(c<sedit::HexCount && hit[c]) {place(w,a);++bound;}
        }
    }
    static unsigned logged;if(logged<20) {++logged;editor_log("scenario_editor_height_refit",cleared,bound|(ready()?1u<<16:0u));}
}
// ---- baseid-24 (「사진 1 2 3 이름이 바로 안바뀌어」, 「그런데 기존 세이브에서는 이 변경이 적용안되나?」): the map labels. CMapLayoutManager
// (static object 141B94DF0, vt 13A1D40, made by 1B0730) keeps one controller per label kind: +8 bases (cities and gates, CFootholdInfoLayout),
// +0x10 areas whose centre is no city / gate (towns, ports: CCapitalInfoLayout; 19CBA0 skips the others with 234020 / 234590). A label
// copies the name when it is made (setup slot 0x1F8), so the label of a renamed place is made again: controller slot 0x148 (1B0400 /
// 1B01E0) drops that object's label (slot 0x150, 1B0B00: vt+0x40, vt+0x28, delete, unlink) and makes a new one; slot 0x130 (19CCD0 /
// 19CBA0) makes them all again, the call the map setup makes (606860). Game UI thread, map screen up. docs/BASE_EXT_CREATE.md 9-3.
static bool names_pending;   // a load of a game with renamed places: the labels were made before fixdefs wrote the names
static Obj label_ctrl(unsigned at) {
    if(!image || !GA(GA_1B94DF0))return nullptr;
    Obj m=image+GA(GA_1B94DF0);
    if(!pointer(m,0))return nullptr;
    Obj c=pointer(m,at);
    return c && pointer(c,0)?c:nullptr;
}
static unsigned label_call(unsigned at,unsigned slot,Obj data) {   // 0, or the exception code
    Obj c=label_ctrl(at);if(!c)return 1;
    __try {
        if(data)reinterpret_cast<void(__fastcall *)(Obj,Obj)>(vslot(c,slot))(c,data);
        else reinterpret_cast<void(__fastcall *)(Obj)>(vslot(c,slot))(c);
        return 0;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return GetExceptionCode();}
}
static void label_base(const sedit::World &w,unsigned b) {
    uint8_t *o=sedit::base_at(w,b);if(!o)return;
    const unsigned r=label_call(8,0x148,o);
    editor_log("scenario_editor_label",b|(1u<<16),r);
}
// The label that shows the area's name: its city / gate, or the area's own (a town / port).
static void labels(const sedit::World &w,unsigned area) {
    uint8_t *a=sedit::area_at(w,area);if(!a)return;
    if(const unsigned b=area_place_base(w,area)) {label_base(w,b);return;}
    uint8_t *h=sedit::hex_at(w,sedit::field<uint16_t>(a,sedit::off::AreaCenter));
    const unsigned t=h?sedit::field<uint8_t>(h,sedit::off::HexTerrain):0u;
    if(t==sedit::TerrainCity || t==sedit::TerrainGate)return;   // a city / gate centre without its building: no label of its own
    const unsigned r=label_call(0x10,0x148,a);
    editor_log("scenario_editor_label",area,r);
}
static void labels_all() {
    const unsigned r1=label_call(8,0x130,nullptr),r2=label_call(0x10,0x130,nullptr);
    editor_log("scenario_editor_label",0xFFFFu|(2u<<16),r1|(r2<<8));
}
// baseid-52: the label of a base (slot 0x168, the lookup 1A0030 makes); without a map there is nothing to say, so the base itself.
static Obj label_found(Obj base) {Obj c=label_ctrl(8);return c?reinterpret_cast<Obj(__fastcall *)(Obj,Obj)>(vslot(c,0x168))(c,base):base;}
// edui1227: the same of a town or port, whose labels the second controller keeps. Slot 0x168 is one function for both (1B2530: goes through its own list for the label
// whose +0x1F0 is the thing; read from the bytes of 1a4a447d, vtables 13A0BB0 and 13A0EE8).
static Obj label_found_town(Obj area) {Obj c=label_ctrl(0x10);return c?reinterpret_cast<Obj(__fastcall *)(Obj,Obj)>(vslot(c,0x168))(c,area):area;}
static bool has_names(const sedit::EditSet &set) {for(const sedit::Op &o:set.ops)if(o.kind==sedit::OpKind::PlaceName)return true;return false;}
#ifndef NO_RUNTIME_LOG
// baseid-26 diagnosis (「중심을 옮기면 인식을 못하나봐 데모플레이에서 애들이 이상하네」): at the first player screen of an edited game, each
// moved / turned place once: army = area | base << 16, value = centre | building cell is the centre << 16 | centre stamp is the base << 17
// | centre is a gate area for 234590 (terrain 17) << 18 | wall cells (same area, terrain 17, around the centre) << 19 | area home base << 24.
static void log_moved(const sedit::World &w,const sedit::EditSet &set) {
    std::vector<unsigned> seen;
    for(const sedit::Op &o:set.ops) {
        if(o.kind!=sedit::OpKind::AreaMove && o.kind!=sedit::OpKind::GateTurn && o.kind!=sedit::OpKind::GateAngle)continue;
        if(std::find(seen.begin(),seen.end(),o.a)!=seen.end() || seen.size()>=32)continue;
        seen.push_back(o.a);
        uint8_t *a=sedit::area_at(w,o.a);if(!a)continue;
        const unsigned c=sedit::field<uint16_t>(a,sedit::off::AreaCenter),b=area_place_base(w,o.a);
        uint8_t *h=sedit::hex_at(w,c);if(!h)continue;
        uint8_t *bd=b?sedit::building_at(w,b):nullptr;
        unsigned walls=0;
        for(unsigned k=0;k<6;++k)if(uint8_t *x=sedit::hex_at(w,sedit::hex_step(c,k)))
            if(sedit::field<uint16_t>(x,sedit::off::HexArea)==o.a && sedit::field<uint8_t>(x,sedit::off::HexTerrain)==sedit::TerrainGate)++walls;
        const unsigned v=(c&0xFFFFu)|(bd && sedit::field<uint16_t>(bd,sedit::off::BuildingCell)==c?1u<<16:0u)|
            (b && sedit::field<uint16_t>(h,sedit::off::HexFacility)==b?1u<<17:0u)|(sedit::field<uint8_t>(h,sedit::off::HexTerrain)==sedit::TerrainGate?1u<<18:0u)|
            (walls<<19)|(static_cast<unsigned>(sedit::field<uint8_t>(a,sedit::off::AreaHomeBase))<<24);
        editor_log("scenario_editor_moved_state",o.a|(b<<16),v);
    }
}
static bool moved_pending;
#endif
}
// ---- baseid-17 중심 옮기기 (user 2026-12-18 「거점 중심을 옮길때는 그거점의 테두리 안에서만 옮길 수 있게」).
// The cells, the centre and the building cell change, then the place's 3D object is made again on the new cell (models::place).
static const wchar_t *move_refusal(unsigned why) {
    switch(why) {
    case sedit::MoveNoCentre:return L"이 영역에는 옮길 중심(마을·성·관문·항구)이 없습니다.";   // gate turn: no gate
    case sedit::MoveSame:return L"이미 중심 칸입니다.";
    case sedit::MoveOutside:return L"이 영역 테두리 안에서만 옮길 수 있습니다. 성·관문은 이웃 6칸까지 이 영역 안이어야 합니다.";
    case sedit::MoveGround:return L"걸어갈 수 있는 땅(평지·가도·모래·습지·숲·밀림·독늪·산·산길)으로만 옮길 수 있습니다.";
    case sedit::MoveTaken:return L"시설이나 부대가 있는 칸입니다.";
    case sedit::MoveWater:return L"항구는 이 영역의 물 칸(여울·강·대하·급류·격류)과 맞닿은 칸으로만 옮길 수 있습니다.";
    case sedit::MoveNoBuilding:return L"이 성·관문의 건물을 찾지 못했습니다.";
    }
    return L"옮길 수 없습니다.";
}
static bool live_area_move(unsigned area,unsigned cell) {
    end_stroke();
    sedit::World w=game_world();
    uint8_t *a=sedit::area_at(w,area);if(!a)return false;
    const unsigned fill=sedit::area_move_fill(w,area,cell);
    const sedit::Op op=sedit::area_move_op(area,cell,fill?fill:1u);
    const sedit::AreaMovePlan p=sedit::area_move_plan(w,op,true);
    const unsigned why=p.why!=sedit::MoveOk?p.why:fill?0u:static_cast<unsigned>(sedit::MoveGround);
    if(why) {session::say(move_refusal(why));editor_log("scenario_editor_area_move_refused",area|(why<<16),cell);return false;}
    const std::vector<unsigned> cells=sedit::area_move_cells(p);
    edit::Undo u;u.raw.reset(new snap::Shot);u.moved=true;u.move_area=area;u.ops_before=edit::current.ops.size();
    std::vector<unsigned> before;
    for(unsigned h:cells)if(uint8_t *x=sedit::hex_at(w,h)) {
        snap::add(*u.raw,x,sedit::off::HexTerrain,1);snap::add(*u.raw,x,sedit::off::HexFacility,2);u.move_cells.push_back(h);
        const unsigned t=sedit::field<uint8_t>(x,sedit::off::HexTerrain);before.push_back(t);marks::note(h,t);
    } else before.push_back(0);
    snap::add(*u.raw,a,sedit::off::AreaCenter,2);
    if(p.building)snap::add(*u.raw,sedit::building_at(w,p.building),sedit::off::BuildingCell,2);
    fixdefs::note(a,a+sedit::off::AreaCenter,2,fixdefs::AreaPlain,area);   // common data: back to the original for any other game
    if(!sedit::apply_area_move(w,op,true)) {snap::restore(w,*u.raw);session::say(L"옮길 수 없습니다.");return false;}
    edit::current.put(op);
    for(size_t i=0;i<cells.size();++i)if(uint8_t *x=sedit::hex_at(w,cells[i])) {
        const unsigned t=sedit::field<uint8_t>(x,sedit::off::HexTerrain);
        if(t!=before[i] && marks::sendable(cells[i],t))marks::queue(cells[i],t,cell_height(cells[i]));
    }
    edit::undo.push_back(std::move(u));++edit::dirty;
    if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    clear_cost_cache();marks::flush();
    models::place(w,area);
    editor_log("scenario_editor_area_move",area|(p.kind<<16),cell|(fill<<16)|(p.building?1u<<24:0u));
    return true;
}
// ---- baseid-23 관문 돌리기 (「그리고 관문 회전하는 기능도 있어야지 옮기기만 해서는 의미없지」): a sixth clockwise (steps 1) or counter-
// clockwise (5): the walls and the model together; the angle box turns the model only. Both: the angle is common data (fixdefs), the gate
// object is made again.
static bool live_gate_change(unsigned area,const sedit::Op &op,const std::vector<unsigned> &cells) {
    sedit::World w=game_world();
    uint8_t *a=sedit::area_at(w,area);if(!a)return false;
    edit::Undo u;u.raw.reset(new snap::Shot);u.moved=true;u.move_area=area;u.ops_before=edit::current.ops.size();
    std::vector<unsigned> before;
    for(unsigned h:cells)if(uint8_t *x=sedit::hex_at(w,h)) {
        snap::add(*u.raw,x,sedit::off::HexTerrain,1);u.move_cells.push_back(h);
        const unsigned t=sedit::field<uint8_t>(x,sedit::off::HexTerrain);before.push_back(t);marks::note(h,t);
    }
    snap::add(*u.raw,a,sedit::AreaDirection,2);
    fixdefs::note(a,a+sedit::AreaDirection,2,fixdefs::AreaPlain,area);   // common data: back to the original for any other game
    if(!sedit::apply_map_op(w,op,true)) {snap::restore(w,*u.raw);session::say(L"돌릴 수 없습니다.");return false;}
    if(!sedit::frozen_op(op.kind)) {   // a gate angle: a later one replaces the one made after the last move / turn
        std::vector<sedit::Op> &ops=edit::current.ops;
        for(size_t i=edit::current.frozen_map();i<ops.size();++i)if(ops[i].kind==op.kind && ops[i].a==op.a) {u.move_at=i;u.move_prev=ops[i];break;}
    }
    edit::current.put(op);
    for(size_t i=0;i<u.move_cells.size();++i) {
        const unsigned h=u.move_cells[i],t=sedit::field<uint8_t>(sedit::hex_at(w,h),sedit::off::HexTerrain);
        if(t!=before[i] && marks::sendable(h,t))marks::queue(h,t,cell_height(h));
    }
    edit::undo.push_back(std::move(u));++edit::dirty;
    if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    clear_cost_cache();marks::flush();
    models::place(w,area);
    return true;
}
static bool live_gate_turn(unsigned area,unsigned steps) {
    end_stroke();
    sedit::World w=game_world();
    const sedit::GateTurnPlan p=sedit::gate_turn_plan(w,area,steps,true);
    if(p.why) {session::say(p.why==sedit::MoveNoCentre?L"관문이 중심인 영역만 돌릴 수 있습니다.":move_refusal(p.why));editor_log("scenario_editor_gate_turn_refused",area|(p.why<<16),steps);return false;}
    const unsigned fill=sedit::gate_turn_fill(w,area,steps),angle=sedit::turned_angle(sedit::gate_angle(w,area),steps);
    std::vector<unsigned> cells=p.leave;for(unsigned h:p.take)cells.push_back(h);
    if(!live_gate_change(area,sedit::gate_turn_op(area,steps,angle,fill?fill:1u),cells))return false;
    editor_log("scenario_editor_gate_turn",area|(steps<<16)|(angle<<20),p.walls|(p.to<<8)|(fill<<16));
    return true;
}
static bool live_gate_angle(unsigned area,unsigned angle) {
    end_stroke();
    sedit::World w=game_world();
    if(!sedit::gate_centre(w,area)) {session::say(L"관문이 중심인 영역만 돌릴 수 있습니다.");return false;}
    angle%=sedit::GateAngleLimit;
    if(sedit::gate_angle(w,area)==angle)return true;
    if(!live_gate_change(area,sedit::gate_angle_op(area,angle),{}))return false;
    editor_log("scenario_editor_gate_angle",area,angle);
    return true;
}
// ---- baseid-18 이름 바꾸기 (「거점 성 관문 항구 이런 도시 이름도 편집할 수 있었으면 좋겠어」): an area's name; for the centre area of a city
// or gate the base's name too (the map label of a city / gate is the base's). The place's object is made again, so its flag shows it now.
static std::wstring place_shown_name(const sedit::World &w,unsigned area) {
    const unsigned b=area_place_base(w,area);
    return b?sedit::place_name(w,sedit::PlaceBase|b):sedit::place_name(w,area);
}
static size_t place_name_limit(unsigned area) {return area_place_base(game_world(),area)?sedit::BaseNameMax:sedit::AreaNameMax;}
// ---- baseid-29 거점 추가·종류 바꾸기 in the edit session (user 2026-12-18 「그럼 관문 상한을 40개로 하자. 넉넉하게 제안대로 나머진 가」).
// A town / port stands at once: the area object comes alive (common data, fixdefs), joins the game's area list the way the rebuild does it
// (331FE0: 320C90(world, area), then 332B70's +0x78 / +0x76 / +0x68), and gets its 3D object and label. A gate shows its ground; the gate
// itself needs the new game's rebuild. Undo: the bytes, the whole edit list, and the area out of the list again (21A350(world + A8, &area)).
static bool area_call(const sedit::World &w,uint8_t *a,bool in) {
#ifdef SEDIT_HARNESS
    (void)w;(void)in;return a!=nullptr;
#else
    if(!GA(GA_320C90) || !GA(GA_21A350) || !a)return false;
    uint8_t *key=a;
    fn<void(__fastcall *)(Obj,uint8_t **)>(GA_21A350)(w.root+0xA8,&key);   // never twice in the list
    return !in || (fn<unsigned long long(__fastcall *)(Obj,Obj)>(GA_320C90)(w.root,a)&0xFFu)!=0;
#endif
}
static void area_values(uint8_t *a,bool fresh) {
    if(!a || !image || !GA(GA_22E650) || !GA(GA_225F00) || !GA(GA_225FE0))return;
    const auto ask=[&](unsigned rva){const int v=reinterpret_cast<int(__fastcall *)(Obj)>(image+rva)(a);return v<0?0:v;};
    a[0x78]=static_cast<uint8_t>(std::min(static_cast<int>(fn<unsigned char(__fastcall *)(Obj)>(GA_22E650)(a)),0x33));
    sedit::field<uint16_t>(a,sedit::off::AreaTiles)=static_cast<uint16_t>(ask(GA(GA_225F00)));
    if(fresh)sedit::field<uint16_t>(a,0x68)=static_cast<uint16_t>(ask(GA(GA_225FE0)));
}
// What stands on the area's centre goes off the map (3D object and label), before its ground or its building changes.
static void place_off(const sedit::World &w,unsigned area) {
    uint8_t *a=sedit::area_at(w,area);if(!a)return;
    const unsigned b=area_place_base(w,area);
    if(b) {
        const unsigned off=sedit::city_number(b)?GA_22A320:GA_22A360;
        if(models::ready() && GA(off))fn<void(__fastcall *)(Obj)>(off)(sedit::base_at(w,b));
        models::label_call(8,0x150,sedit::base_at(w,b));
    }
    if(models::ready() && GA(GA_22A2A0))fn<void(__fastcall *)(Obj)>(GA_22A2A0)(a);
    models::label_call(0x10,0x150,a);
}
static void place_redraw(const sedit::World &w,unsigned area,const std::vector<unsigned> &cells) {
    for(unsigned h:cells)if(uint8_t *x=sedit::hex_at(w,h)) {
        const unsigned t=sedit::field<uint8_t>(x,sedit::off::HexTerrain);
        if(marks::sendable(h,t))marks::queue(h,t,cell_height(h));
    }
    refresh_owners();refresh_links();clear_cost_cache();marks::flush();
    if(sedit::area_at(w,area)) {models::place(w,area);models::labels(w,area);}
}
static const wchar_t *place_refusal(unsigned why) {
    switch(why) {
    case sedit::PlaceForceSeat:return L"편집기에서 새 세력을 세운 자리입니다. 그 세력이 서는 성이라서 지울 수 없습니다.";   // baseid-129
    case sedit::PlaceNoArea:return L"영역이 없는 칸입니다.";
    case sedit::PlaceOriginal:return L"이 성·관문의 건물을 찾지 못했습니다.";
    case sedit::PlaceNoTribe:return L"지울 이민족 성이 없습니다.";   // baseid-46
    case sedit::PlaceLastCity:return L"이 세력의 마지막 성입니다. 다른 성을 먼저 주거나, 「지우기」를 두 번 눌러 세력과 함께 없애세요.";
    case sedit::PlaceLeader:return L"이곳에 군단장이 있습니다. 군단 탭에서 군단장을 바꾸거나 군단을 합친 뒤 다시 하세요.";
    case sedit::PlaceAfterForce:return L"이 거점이 처음부터 없으면, 새 세력을 세운 뒤에 한 편집을 게임이 다시 만들 수 없습니다. 그래서 지울 수 없습니다.";
    case sedit::PlaceCitiesFull:return L"새 성과 새 관문이 함께 쓰는 번호 66개를 모두 썼습니다. 다른 성이나 새 관문을 먼저 마을로 바꾸거나 지우세요.";
    case sedit::PlaceRing:return L"성을 세울 자리가 없습니다. 중심의 이웃 여섯 칸이 모두 걸어갈 수 있는 빈 땅이고 같은 영역이어야 합니다.";
    case sedit::PlaceTribeLand:return L"다른 이민족의 땅입니다. 여기에 세우면 맞닿은 도시가 없어 싸울 상대가 없습니다. 도시나 마을의 땅을 누르세요.";   // map1224-16
    case sedit::PlaceCityFirst:return L"성이 섰던 자리라서 지울 수 없습니다.";
    case sedit::PlaceSame:return L"이미 그 종류입니다.";
    case sedit::PlaceGround:return L"걸어갈 수 있는 땅(평지·가도·모래·습지·숲·밀림·독늪·산·산길)을 누르세요.";
    case sedit::PlaceTaken:return L"시설이나 부대가 있는 칸입니다.";
    case sedit::PlaceWater:return L"가까운 4칸 안에 항구를 세울 물가가 없습니다. 강이나 바다에 더 가까운 곳을 누르세요.";
    case sedit::PlaceWall:return L"관문 벽을 세울 자리가 없습니다. 중심의 마주 보는 두 이웃 칸이 걸어갈 수 있는 빈 땅이고 같은 영역이어야 합니다.";
    case sedit::PlaceNoHome:return L"소속 성을 먼저 고르세요.";
    case sedit::PlaceAreasFull:return L"새 영역 번호가 모두 찼습니다.";
    case sedit::PlaceGatesFull:return L"새 관문을 더 만들 수 없습니다. 새 관문은 40개까지이고, 새 성과 번호 66개를 함께 씁니다.";
    case sedit::PlaceSplit:return L"여기서 칸을 떼면 원래 영역이 끊깁니다. 다른 칸을 누르세요.";
    case sedit::PlaceCentre:return L"이미 거점이 있는 중심 칸입니다.";
    case sedit::PlaceNotNew:return L"이 거점은 지울 수 없습니다.";
    case sedit::PlaceTreasure:return L"이 영역에 숨긴 명품이 있습니다. 명품 탭에서 먼저 옮기세요.";
    }
    return L"여기에는 만들 수 없습니다.";
}
// The gates of the edit list stand in the session too (baseid-31 「실시간으로 보여야 직관적이다」): before an edit that changes which gates
// there are, all new gates go; after it they are made again from the list, numbered from 62 without a gap (the original checks one range).
static void gates_again(const sedit::World &w) {
    sedit::compact_gates(edit::current.ops);
    if(const unsigned why=base_ext_hooks::gates_up(w,edit::current.ops)) {
        // report1222-2: without the hooks a new game of this run makes no gate either, so the player is told what helps.
        session::say(why==sedit::BaseCreateNoHooks?L"새 관문 기능이 이번 실행에서 켜지지 않았습니다. 편집은 저장됩니다. 저장한 뒤 게임을 껐다가 다시 켜세요.":L"관문을 지금 세우지 못했습니다. 저장한 뒤 새 게임에서 섭니다.");editor_log("scenario_editor_place_gates_late",why,0);}
}
static bool gate_ops(const std::vector<sedit::Op> &ops) {for(const sedit::Op &o:ops)if(o.kind==sedit::OpKind::BaseCreate)return true;return false;}
// Applies `ops` (they were planned on this world) to `area`; `sources` = the areas that give cells (a new place), `drop` = the new gate that
// goes away with them.
static bool live_place_ops(unsigned area,const std::vector<unsigned> &sources,const std::vector<unsigned> &cells,const std::vector<sedit::Op> &ops,unsigned drop) {
    sedit::World w=game_world();
    uint8_t *a=sedit::area_slot(w,area);if(!a)return false;
    const bool fresh=!sources.empty();
    edit::Undo u;u.raw.reset(new snap::Shot);u.whole=true;u.all_ops=edit::current.ops;u.move_area=area;u.move_cells=cells;u.fresh_area=fresh;u.gates=drop!=0 || gate_ops(ops);
    if(!fresh)place_off(w,area);
    if(u.gates)base_ext_hooks::gates_down(w);   // the bytes kept for 되돌리기 are the ones without gates
    fixdefs::restore_links();
    for(unsigned h:cells)if(uint8_t *x=sedit::hex_at(w,h)) {
        snap::add(*u.raw,x,sedit::off::HexTerrain,1);snap::add(*u.raw,x,sedit::off::HexArea,2);snap::add(*u.raw,x,sedit::off::HexFacility,2);
        marks::note(h,sedit::field<uint8_t>(x,sedit::off::HexTerrain));
    }
    snap::add(*u.raw,a,0x10,0x7A-0x10);   // every value of the area, never its pointers (+0x80)
    for(unsigned s:sources)if(uint8_t *giver=sedit::area_at(w,s))snap::add(*u.raw,giver,0x68,0x7A-0x68);
    fixdefs::note(a,a+sedit::AreaDirection,2,fixdefs::AreaPlain,area);
    if(fresh)for(const sedit::AreaBytes &b:sedit::area_create_bytes())fixdefs::note(a,a+b.at,b.width,fixdefs::AreaPlain,area);
    if(drop)sedit::drop_gate_ops(edit::current.ops,drop,sedit::area_city(w,area));
    unsigned bad=0;
    for(const sedit::Op &o:ops) {
        bool ok=true;
        if(o.kind==sedit::OpKind::AreaCreate)ok=sedit::area_create(w,o,true)==sedit::AreaCreateOk && area_call(w,a,true);
        else if(o.kind==sedit::OpKind::BaseCreate)sedit::field<uint16_t>(a,sedit::AreaDirection)=static_cast<uint16_t>(sedit::new_base_direction(o));
        else ok=sedit::apply_map_op(w,o,false);
        if(!ok || !edit::current.put(o)) {bad=static_cast<unsigned>(o.kind);break;}
    }
    if(bad) {
        if(fresh)area_call(w,a,false);
        snap::restore(w,*u.raw);edit::current.ops=u.all_ops;
        if(u.gates)gates_again(w);
        place_redraw(w,area,cells);
        session::say(L"만들 수 없습니다.");editor_log("scenario_editor_place_failed",area|(bad<<16),fresh?sources[0]:0u);
        return false;
    }
    area_values(a,fresh);for(unsigned s:sources)if(uint8_t *giver=sedit::area_at(w,s))area_values(giver,true);
    if(u.gates)gates_again(w);
    place_redraw(w,area,cells);
    edit::undo.push_back(std::move(u));++edit::dirty;
    if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    end_stroke();   // the white lines
    return true;
}
// baseid-38: a city / original gate in the game's lists, or out of them: bases +0x78, cities +0x88 or gates +0x98, buildings +0xD8 (331FE0's
// own calls 321180, 321040 / 3212B0, 3214C0; never twice in a list).
static bool base_lists(const sedit::World &w,unsigned b,bool in) {
    Obj o=sedit::base_slot(w,b),bd=sedit::building_slot(w,b);
#ifdef SEDIT_HARNESS
    return in?o && bd:o!=nullptr;
#else
    if(!o || !bd || !GA(GA_21A350) || !GA(GA_321040) || !GA(GA_3212B0) || !GA(GA_321180) || !GA(GA_3214C0))return false;
    const bool city=sedit::city_number(b);
    for(const unsigned at:{0x78u,city?0x88u:0x98u,0xD8u}) {Obj key=at==0xD8u?bd:o;fn<void(__fastcall *)(Obj,Obj *)>(GA_21A350)(w.root+at,&key);}
    if(!in)return true;
    const auto put=[&](unsigned id,Obj x){return (fn<unsigned long long(__fastcall *)(Obj,Obj)>(id)(w.root,x)&0xFFu)!=0;};
    const bool a=put(city?GA_321040:GA_3212B0,o),c=put(GA_321180,o),d=put(GA_3214C0,bd);
    return a && c && d;
#endif
}
static void undo_place(const edit::Undo &u) {
    sedit::World w=game_world();
    place_off(w,u.move_area);
    if(u.stood)base_lists(w,u.stood,false);
    if(u.gates)base_ext_hooks::gates_down(w);
    if(u.fresh_area)area_call(w,sedit::area_slot(w,u.move_area),false);
    fixdefs::restore_links();
    snap::restore(w,*u.raw);edit::current.ops=u.all_ops;if(u.gone)sedit::late_state()=u.late;
    tribes::settled_again(edit::current.ops);   // map1224-16
    if(u.gone || u.stood)base_ext_hooks::cities_now(w,edit::current.ops);
    if(u.removed)area_call(w,sedit::area_slot(w,u.move_area),true);
    if(u.gone)base_lists(w,u.gone,true);
    if(u.gates)gates_again(w);
    place_redraw(w,u.move_area,u.move_cells);
    if(u.gone || u.stood) {base_ext_hooks::mark_resettled(edit::current.ops);sync_corps_runtime(1);models::positions();}
    end_stroke();
}
// map1224-16 이민족 세우기 (tribe_settle_model.h): the tribe's city goes to `cell` with its land; one 되돌리기 (undo_place).
static bool live_tribe_settle(unsigned force,unsigned cell,unsigned radius) {
    end_stroke();sedit::World w=game_world();
    const sedit::TribeSettlePlan p=sedit::plan_tribe_settle(w,edit::current.ops,force,cell,radius);
    if(p.why) {
        session::say(p.why==sedit::PlaceSame?std::wstring(L"이 이민족의 땅 안입니다. 다른 영역의 칸을 누르세요."):p.why==sedit::PlaceNoTribe?std::wstring(L"이 이민족은 이 시나리오에 없습니다."):std::wstring(place_refusal(p.why)));
        editor_log("scenario_editor_tribe_settle_refused",force|(p.why<<16),cell);return false;
    }
    uint8_t *a=sedit::area_at(w,p.area),*bd=sedit::building_at(w,p.city);if(!a || !bd)return false;
    edit::Undo u;u.raw.reset(new snap::Shot);u.whole=true;u.all_ops=edit::current.ops;u.move_area=p.area;u.move_cells=p.cells;
    place_off(w,p.area);fixdefs::restore_links();
    for(unsigned h:p.cells)if(uint8_t *x=sedit::hex_at(w,h)) {
        snap::add(*u.raw,x,sedit::off::HexTerrain,1);snap::add(*u.raw,x,sedit::off::HexArea,2);snap::add(*u.raw,x,sedit::off::HexFacility,2);
        marks::note(h,sedit::field<uint8_t>(x,sedit::off::HexTerrain));
    }
    snap::add(*u.raw,a,0x10,0x7A-0x10);snap::add(*u.raw,bd,sedit::off::BuildingCell,2);
    std::vector<uint8_t *> givers;for(unsigned s:{p.source,p.into})if(uint8_t *g=sedit::area_at(w,s))if(std::find(givers.begin(),givers.end(),g)==givers.end()) {givers.push_back(g);snap::add(*u.raw,g,0x68,0x7A-0x68);}
    fixdefs::note(a,a+sedit::off::AreaCenter,2,fixdefs::AreaPlain,p.area);
    unsigned bad=0;
    for(const sedit::Op &o:p.ops) {
        if(o.kind==sedit::OpKind::ForceSet)snap::add(*u.raw,sedit::force_at(w,o.a),sedit::off::ForceKingdom,1);   // map1224-20: the old 국호 goes, the flag shows the new ruler
        const bool ok=sedit::load_level(o)?fixdefs::write_op(w,o):o.kind==sedit::OpKind::ForceSet?sedit::apply_structure_op(w,o):sedit::apply_map_op(w,o,false);
        if(!ok || !edit::current.put(o)) {bad=static_cast<unsigned>(o.kind);break;}
    }
    if(bad) {
        undo_place(u);session::say(L"여기에는 세울 수 없습니다.");editor_log("scenario_editor_tribe_settle_failed",force|(bad<<16),cell);return false;
    }
    area_values(a,false);for(uint8_t *g:givers)area_values(g,true);
    place_redraw(w,p.area,p.cells);models::positions();refresh_colors();
    edit::undo.push_back(std::move(u));++edit::dirty;if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    end_stroke();
    editor_log("scenario_editor_tribe_settle",force|(p.city<<8)|(p.area<<16),cell|(static_cast<unsigned>(p.cells.size())<<16));
    return true;
}
// The tribe's own numbers go back to the original's (the mark of 이민족 세우기 stays).
static bool live_tribe_reset(unsigned force) {
    edit::Undo u;u.raw.reset(new snap::Shot);u.bundle=true;u.all_ops=edit::current.ops;
    for(const sedit::Op &o:u.all_ops)if(o.kind==sedit::OpKind::TribeDef && o.a==force && o.b!=sedit::TribeSettled) {
        u.keyed.push_back({o.kind,o.a,o.b,true,o});edit::current.remove_keyed(o.kind,o.a,o.b);tribes::clear(o.a,o.b);
    }
    if(u.keyed.empty())return false;
    end_stroke();edit::undo.push_back(std::move(u));++edit::dirty;if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    return true;
}
// baseid-38 (「성 확장이나 마을 확장 그리고 기존 관문 , 성 제거 이런 기능도 한번해보고싶어」): a city or an original gate goes out of use, a number
// stands again as a new city, or both. Everything in one 되돌리기: the whole structural snapshot, the two bases, the area and the cells.
static bool live_base_change(unsigned area,const sedit::PlaceKindPlan &p) {
    sedit::World w=game_world();uint8_t *a=sedit::area_slot(w,area);if(!a)return false;
    edit::Undo u;u.raw.reset(new snap::Shot);u.whole=true;u.all_ops=edit::current.ops;u.move_area=area;u.move_cells=p.cells;
    u.gates=p.drop!=0 || p.gate!=0;u.removed=p.into!=0;
    place_off(w,area);
    if(u.gates)base_ext_hooks::gates_down(w);
    fixdefs::restore_links();
    if(p.city>sedit::MaxBase && !base_ext_hooks::new_city(w,p.city,p.heir)) {   // baseid-42
        if(u.gates)gates_again(w);
        place_redraw(w,area,p.cells);
        session::say(L"지금은 새 성을 만들 수 없습니다.");editor_log("scenario_editor_base_change_failed",area|(0xFCu<<16),p.city<<8);
        return false;
    }
    snap::take(w,*u.raw);
    for(unsigned b:{p.gone,p.city})if(b) {
        uint8_t *o=sedit::base_slot(w,b);
        snap::add(*u.raw,o,0x2C,0x6A-0x2C);snap::add(*u.raw,o,sedit::off::BaseName,sedit::place_name_bytes(sedit::PlaceBase|b));
        if(sedit::city_number(b))snap::add(*u.raw,o,sedit::base_field(sedit::BaseFieldSize).offset,1);
        snap::add(*u.raw,sedit::building_slot(w,b),8,0x18);
    }
    for(unsigned h:p.cells)if(uint8_t *x=sedit::hex_at(w,h)) {
        snap::add(*u.raw,x,sedit::off::HexTerrain,1);snap::add(*u.raw,x,sedit::off::HexArea,2);snap::add(*u.raw,x,sedit::off::HexFacility,2);
        marks::note(h,sedit::field<uint8_t>(x,sedit::off::HexTerrain));
    }
    snap::add(*u.raw,a,0x10,0x7A-0x10);
    uint8_t *into=p.into?sedit::area_at(w,p.into):nullptr;if(into)snap::add(*u.raw,into,0x68,0x7A-0x68);
    fixdefs::note(a,a+sedit::AreaDirection,2,fixdefs::AreaPlain,area);
    if(p.into)fixdefs::note(a,a+sedit::off::AreaInitBase,1,fixdefs::AreaPlain,area);
    if(p.drop)sedit::drop_gate_ops(edit::current.ops,p.drop,sedit::area_city(w,area));
    if(p.gone) {base_lists(w,p.gone,false);u.gone=p.gone;u.late=sedit::late_state();}
    if(p.into)area_call(w,a,false);
    u.stood=p.city;
    unsigned bad=0;
    for(const sedit::Op &o:p.ops) {
        bool ok=true;
        if(sedit::structural_op(o.kind))ok=sedit::apply_structure_op(w,o);
        else if(o.kind==sedit::OpKind::BaseCreate)sedit::field<uint16_t>(a,sedit::AreaDirection)=static_cast<uint16_t>(sedit::new_base_direction(o));
        else if(sedit::load_level(o))ok=fixdefs::write_op(w,o);
        else ok=sedit::apply_map_op(w,o,false);
        if(!ok || !sedit::put_planned(w,edit::current,p,o)) {bad=static_cast<unsigned>(o.kind);break;}
    }
    if(!bad && (p.gone>sedit::MaxBase || p.city>sedit::MaxBase))if(const unsigned why=base_ext_hooks::cities_now(w,edit::current.ops))bad=0xF0+why;   // before the lists: they ask the game what the number is
    if(!bad && p.city && !base_lists(w,p.city,true))bad=0xFF;
    if(bad) {
        undo_place(u);
        session::say(L"바꿀 수 없습니다.");editor_log("scenario_editor_base_change_failed",area|(bad<<16),p.gone|(p.city<<8)|(p.heir<<16));
        return false;
    }
    sedit::settle_choices(w,edit::current.ops);
    if(into)area_values(into,true);else area_values(a,false);
    if(u.gates)gates_again(w);
    base_ext_hooks::mark_resettled(edit::current.ops);
    place_redraw(w,area,p.cells);sync_corps_runtime(1);models::positions();
    edit::undo.push_back(std::move(u));++edit::dirty;
    if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    end_stroke();
    // area | area that took its cells << 16, base that went | number that stands << 8 | city that took over << 16 | cities << 24
    unsigned cities=0;for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_city(b))cities+=sedit::base_at(w,b)!=nullptr;
    editor_log("scenario_editor_base_change",area|(p.into<<16),p.gone|(p.city<<8)|(p.heir<<16)|(cities<<24));
    return true;
}
static bool live_area_void(unsigned area,unsigned &heir,bool fall=false) {   // 지우기 of a city / an original gate; edui1228-30: of any original place, and with `fall` of a force's last city
    end_stroke();
    sedit::World w=game_world();
    const sedit::PlaceKindPlan p=sedit::plan_area_void(w,edit::current.ops,area,fall);
    if(p.why) {session::say(place_refusal(p.why));editor_log("scenario_editor_place_refused",area|(p.why<<16),3u<<24);return false;}
    heir=p.heir;
    return live_base_change(area,p);
}
// baseid-46 「이민족 성 모두 지우기」: every tribe city its tribe still holds or nobody owns, with the tribe; one 되돌리기. Returns the cities, 0 = none or refused.
static unsigned live_tribes_void() {
    unsigned done=0;
    for(unsigned b=sedit::FirstTribeCity;b<=sedit::LastTribeCity;++b) {
        const sedit::World w=game_world();uint8_t *bd=sedit::base_at(w,b)?sedit::building_at(w,b):nullptr;const unsigned f=sedit::base_force(w,b);
        uint8_t *h=bd?sedit::hex_at(w,sedit::field<uint16_t>(bd,sedit::off::BuildingCell)):nullptr;
        if(!h || (f && !sedit::tribe_force_number(f)))continue;
        unsigned heir=0;
        if(!live_area_void(sedit::field<uint16_t>(h,sedit::off::HexArea),heir)) {   // all or nothing; the refusal stays on the panel
            for(;done;--done) {const edit::Undo u=std::move(edit::undo.back());edit::undo.pop_back();--edit::dirty;undo_place(u);}
            return 0;
        }
        if(done)edit::undo.back().joined=true;
        ++done;
    }
    if(done)editor_log("scenario_editor_tribes_void",done);
    else session::say(place_refusal(sedit::PlaceNoTribe));
    return done;
}
static bool place_kind(unsigned area,unsigned kind);
static unsigned place_add(unsigned cell,unsigned kind,unsigned radius,unsigned home) {   // the new area, 0 = refused
    end_stroke();
    if(kind==sedit::TerrainCity) {   // baseid-44 (「왜 성지역 추가가 거점 관문 항구처럼 없는거야 그메뉴도 만들어야지」): a new place, then the city on it; one 되돌리기
        sedit::World w=game_world();
        if(!sedit::free_city(w,edit::current.ops)) {session::say(place_refusal(sedit::PlaceCitiesFull));editor_log("scenario_editor_place_refused",cell|(sedit::PlaceCitiesFull<<16),kind);return 0;}
        const unsigned area=place_add(cell,sedit::TerrainTown,radius,home);if(!area)return 0;
        if(place_kind(area,kind)) {edit::undo.back().joined=true;--edit::dirty;return area;}   // one step, one edit
        const edit::Undo u=std::move(edit::undo.back());edit::undo.pop_back();--edit::dirty;undo_place(u);   // the refusal stays on the panel
        return 0;
    }
    sedit::World w=game_world();
    const sedit::PlaceAddPlan p=sedit::plan_place_add(w,edit::current.ops,cell,kind,radius,home);
    if(p.why) {session::say(place_refusal(p.why));editor_log("scenario_editor_place_refused",cell|(p.why<<16),kind|(p.source<<8));return 0;}
    std::vector<unsigned> sources{p.source};for(unsigned s:p.others)sources.push_back(s);
    if(!live_place_ops(p.area,sources,p.cells,p.ops,0))return 0;
    // new area | kind << 16, centre | cells << 16; _home: source | home << 16, gate number | walls << 8 | angle << 16; _shore: the pressed cell, areas that gave cells
    editor_log("scenario_editor_place_add",p.area|(kind<<16),p.cell|(static_cast<unsigned>(p.cells.size())<<16));
    editor_log("scenario_editor_place_home",p.source|(p.home<<16),p.gate|(p.walls<<8)|(p.angle<<16));
    if(kind==sedit::TerrainPort)editor_log("scenario_editor_place_shore",cell,static_cast<unsigned>(sources.size()));
    return p.area;
}
// baseid-32 지우기: a place the edits made.
static bool live_place_remove(unsigned area) {
    end_stroke();
    sedit::World w=game_world();
    const sedit::PlaceRemovePlan p=sedit::plan_place_remove(w,edit::current.ops,area,marks::original);
    if(p.why==sedit::PlaceCityFirst || p.why==sedit::PlaceNotNew || p.why==sedit::PlaceTreasure) {   // baseid-130; edui1228-30 a town or a port of the original
        const unsigned gate=sedit::gate_number_of(edit::current.ops,area);if(gate && gate_held(w,gate))return false;
        unsigned heir=0;return live_area_void(area,heir);
    }
    if(p.why) {session::say(place_refusal(p.why));editor_log("scenario_editor_place_refused",area|(p.why<<16),2u<<24);return false;}
    if(p.gate && gate_held(w,p.gate))return false;
    uint8_t *a=sedit::area_slot(w,area);
    edit::Undo u;u.raw.reset(new snap::Shot);u.whole=u.removed=true;u.all_ops=edit::current.ops;u.move_area=area;u.move_cells=p.cells;u.gates=p.gate!=0;
    place_off(w,area);
    if(u.gates)base_ext_hooks::gates_down(w);
    fixdefs::restore_links();
    for(unsigned h:p.cells)if(uint8_t *x=sedit::hex_at(w,h)) {
        snap::add(*u.raw,x,sedit::off::HexTerrain,1);snap::add(*u.raw,x,sedit::off::HexArea,2);snap::add(*u.raw,x,sedit::off::HexFacility,2);
        marks::note(h,sedit::field<uint8_t>(x,sedit::off::HexTerrain));
    }
    snap::add(*u.raw,a,0x10,0x7A-0x10);
    for(unsigned s:p.areas)if(uint8_t *to=sedit::area_at(w,s))snap::add(*u.raw,to,0x68,0x7A-0x68);
    area_call(w,a,false);
    sedit::apply_place_remove(w,p,area);
    for(unsigned s:p.areas)if(uint8_t *to=sedit::area_at(w,s))area_values(to,true);
    edit::current.ops=p.ops;
    if(u.gates)gates_again(w);
    place_redraw(w,area,p.cells);models::positions();
    edit::undo.push_back(std::move(u));++edit::dirty;
    if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    end_stroke();
    editor_log("scenario_editor_place_remove",area|(p.gate<<16),static_cast<unsigned>(p.cells.size())|(p.source<<16));
    return true;
}
// ---- baseid-33 지역 인접선: the lines of key 4 (the switch is the line object's +0x18, 894230 case 0: 189D90 / 18D200).
static bool link_lines(int show=-1) {   // -1 asks; the state afterwards
    if(!image || !GA(GA_EEB0) || !GA(GA_18D200))return false;
    Obj t=fn<Obj(__fastcall *)()>(GA_EEB0)();if(!t)return false;
    if(show>=0 && (dword(t,0x18)!=0)!=(show!=0))fn<void(__fastcall *)(Obj,int)>(GA_18D200)(t,show?1:0);
    return dword(t,0x18)!=0;
}
static bool live_area_link(unsigned x,unsigned y,bool &joined) {   // joins the two areas, or parts them when they are joined
    end_stroke();
    sedit::World w=game_world();
    if(x==y || !sedit::area_at(w,x) || !sedit::area_at(w,y))return false;
    joined=!sedit::areas_linked(w,x,y);
    if(joined)if(const unsigned full=sedit::link_full(w,x,y)) {
        session::say(L"「"+sedit::area_name(w,full)+L"」은 이미 8곳과 이어져 있습니다. 한 곳을 먼저 끊으세요.");
        editor_log("scenario_editor_area_link_refused",x|(y<<16),full);return false;
    }
    const sedit::Op op=sedit::area_link_op(x,y,joined);
    const sedit::Op *prev=edit::current.find_keyed(op.kind,op.a,0);
    edit::Undo u;u.raw.reset(new snap::Shot);u.keyed.push_back({op.kind,op.a,0,prev!=nullptr,prev?*prev:sedit::Op{}});
    if(!edit::current.put(op))return false;
    refresh_links();models::positions();
    edit::undo.push_back(std::move(u));++edit::dirty;
    if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    editor_log("scenario_editor_area_link",x|(y<<16),(joined?1u:0u)|(sedit::areas_linked(w,x,y)?2u:0u));
    return true;
}
// siegepath1224-9: two cities or gates become neighbours, or stop being so. As above: the lists are made again from the edits.
static bool live_base_link(unsigned x,unsigned y,bool &joined) {
    end_stroke();
    const sedit::World w=game_world();
    if(x==y || !sedit::base_at(w,x) || !sedit::base_at(w,y))return false;
    const sedit::BaseLinks p=sedit::base_links_now(w,x),q=sedit::base_links_now(w,y);joined=!(p.has(y) && q.has(x));
    if(joined)if(const unsigned full=!p.has(y) && p.full()?x:!q.has(x) && q.full()?y:0u) {
        session::say(L"「"+sedit::area_name(w,sedit::base_area_now(w,full))+L"」은 이웃 열 칸이 모두 찼습니다. 이웃 하나를 먼저 빼세요.");
        editor_log("scenario_editor_base_link_refused",x|(y<<16),full);return false;
    }
    const sedit::Op op=sedit::base_link_op(x,y,joined);
    const sedit::Op *prev=edit::current.find_keyed(op.kind,op.a,0);
    edit::Undo u;u.raw.reset(new snap::Shot);u.keyed.push_back({op.kind,op.a,0,prev!=nullptr,prev?*prev:sedit::Op{}});
    if(!edit::current.put(op))return false;
    refresh_links();
    edit::undo.push_back(std::move(u));++edit::dirty;
    if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    editor_log("scenario_editor_base_link",x|(y<<16),(joined?1u:0u)|(sedit::base_links_now(w,x).has(y)?2u:0u));
    return true;
}
// baseid-104, 121: city b into the 주 s. Like a joined line: the byte is written by refresh_links from the list of edits, with the number of cities both 주 ask for.
static bool live_city_province(unsigned b,unsigned s) {
    end_stroke();
    const sedit::World w=game_world();const sedit::Op op{sedit::OpKind::CityProvince,b,0,s};
    if(!sedit::op_valid(op) || !sedit::base_at(w,b) || !sedit::state_at(w,s))return false;
    const unsigned was=sedit::state_of(w,b);if(was==s)return true;
    const sedit::Op *prev=edit::current.find_keyed(op.kind,b,0);
    edit::Undo u;u.raw.reset(new snap::Shot);u.keyed.push_back({op.kind,b,0,prev!=nullptr,prev?*prev:sedit::Op{}});
    if(!edit::current.put(op))return false;
    refresh_links();
    edit::undo.push_back(std::move(u));++edit::dirty;
    if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    editor_log("scenario_editor_city_province",b|(was<<8)|(s<<16),sedit::state_of(game_world(),b));
    return true;
}
static bool place_kind(unsigned area,unsigned kind) {
    end_stroke();
    sedit::World w=game_world();
    const sedit::PlaceKindPlan p=sedit::plan_place_kind(w,edit::current.ops,area,kind);
    if(p.why) {session::say(place_refusal(p.why));editor_log("scenario_editor_place_refused",area|(p.why<<16),kind|(1u<<24));return false;}
    if(p.drop && gate_held(w,p.drop))return false;
    if(p.gone || p.city?!live_base_change(area,p):!live_place_ops(area,{},p.cells,p.ops,p.drop))return false;
    editor_log("scenario_editor_place_kind",area|(p.from<<16)|(kind<<24),p.gate|(p.drop<<8)|(p.angle<<16));
    return true;
}
static bool rename_place(unsigned area,const std::wstring &name) {
    sedit::World w=game_world();uint8_t *a=sedit::area_at(w,area);if(!a || name.empty())return false;
    std::vector<sedit::Op> ops=sedit::place_name_ops(area,name,sedit::place_name(w,area).size());
    std::vector<Piece> pieces{Piece{a+sedit::off::AreaName,sedit::place_name_bytes(area)}};
    if(const unsigned b=area_place_base(w,area)) {
        const uint32_t t=sedit::PlaceBase|b;
        for(const sedit::Op &o:sedit::place_name_ops(t,name,sedit::place_name(w,t).size()))ops.push_back(o);
        pieces.push_back(Piece{sedit::base_at(w,b)+sedit::off::BaseName,sedit::place_name_bytes(t)});
    }
    if(!live_keyed(ops,pieces))return false;
    models::labels(w,area);
    editor_log("scenario_editor_place_name",area|(area_place_base(w,area)<<16),static_cast<unsigned>(name.size()));
    return true;
}
// baseid-116: names of several places in one 되돌리기.
static unsigned rename_places(const std::vector<sedit::NewName> &names) {
    const sedit::World w=game_world();std::vector<sedit::Op> ops;std::vector<Piece> pieces;
    for(const sedit::NewName &n:names) {
        uint8_t *a=sedit::area_at(w,n.area);if(!a || n.name.empty())continue;
        for(const sedit::Op &o:sedit::place_name_ops(n.area,n.name,sedit::place_name(w,n.area).size()))ops.push_back(o);
        pieces.push_back(Piece{a+sedit::off::AreaName,sedit::place_name_bytes(n.area)});
        if(const unsigned b=area_place_base(w,n.area)) {
            const uint32_t t=sedit::PlaceBase|b;for(const sedit::Op &o:sedit::place_name_ops(t,n.name,sedit::place_name(w,t).size()))ops.push_back(o);
            pieces.push_back(Piece{sedit::base_at(w,b)+sedit::off::BaseName,sedit::place_name_bytes(t)});
        }
    }
    if(!live_keyed(ops,pieces))return 0;
    for(const sedit::NewName &n:names)models::labels(w,n.area);
    editor_log("scenario_editor_place_names",static_cast<unsigned>(names.size()));
    return static_cast<unsigned>(names.size());
}
// A new place, or one of another kind, whose name the editor gives gets the next free number of its kind (새관1, 새성2 …); the same 되돌리기 takes it back.
static void number_new_place(unsigned area) {
    const sedit::World w=game_world();if(!sedit::made_up_name(sedit::shown_name(w,area)))return;
    if(rename_place(area,sedit::new_place_name(w,sedit::area_kind_now(w,area),area))) {edit::undo.back().joined=true;--edit::dirty;}
}
static unsigned live_place_add(unsigned cell,unsigned kind,unsigned radius,unsigned home) {
    const unsigned area=place_add(cell,kind,radius,home);if(area)number_new_place(area);return area;
}
// baseid-123 (user 2026-12-19 「진창 우클릭으로 관문 바꿨는데 이름이 왜 진창을 이어받질 않는거야」): a place of another kind keeps the name on the map, in its area and in its
// base; only a name the editor made up is numbered anew. Part of the same 되돌리기.
static void keep_place_name(unsigned area,const std::wstring &was) {
    if(was.empty() || sedit::made_up_name(was)) {number_new_place(area);return;}
    const sedit::World w=game_world();const unsigned b=area_place_base(w,area);
    if(sedit::place_name(w,area)==was.substr(0,sedit::AreaNameMax) && (!b || sedit::place_name(w,sedit::PlaceBase|b)==was.substr(0,sedit::BaseNameMax)))return;
    if(rename_place(area,was)) {edit::undo.back().joined=true;--edit::dirty;}
}
static bool live_place_kind(unsigned area,unsigned kind) {
    const std::wstring was=sedit::shown_name(game_world(),area);
    if(!place_kind(area,kind))return false;
    keep_place_name(area,was);return true;
}
// Officer field (v4). Pressing + / - again on the same field joins the last undo step (one 되돌리기 returns to the value before the
// first press), as the edit set joins the tail op.
static unsigned live_people_fields(const std::vector<sedit::Op> &list);static sedit::FormsLearned forms_learned;   // edui1228-7: of the last press
// edui1227-35: a value typed over another one takes its place in the list, so the new game never sees the first. What the first did beside the value (성장 여유 of 200, then 55) goes with it: the
// officer is as he was before the op that is replaced. false = that state is not known (a definition of the list was changed in between, the step fell off the end of 되돌리기): the
// first value stays in the list and the second stands behind it, in the new game as here.
static bool before_the_tail(uint8_t *p,unsigned person,unsigned id) {
    if((id>=sedit::FieldTrait && id<sedit::FieldTrait+sedit::TraitSlots) || sedit::tactic_field(id))return true;   // a trait or a tactic does nothing beside its slot, and one of ours (traits1227) is not in these bytes
    const std::vector<sedit::Op> &ops=edit::current.ops;if(ops.empty() || ops.back().kind!=sedit::OpKind::PersonFieldSet || ops.back().a!=person || ops.back().b!=id)return true;
    for(size_t i=edit::undo.size();i--;) {
        const edit::Undo &u=edit::undo[i];if(u.field!=id)return false;
        const bool one=u.person==static_cast<int>(person),many=u.person<0 && u.ops_added==1 && u.people.size()==1 && u.people[0].person==person;if(!one && !many)return false;
        if(u.tail_had)continue;
        const std::vector<uint8_t> &bytes=one?u.person_bytes:u.people[0].bytes;if(bytes.size()!=edit::PersonBytesTo-edit::PersonBytesFrom)return false;
        memcpy(p+edit::PersonBytesFrom,bytes.data(),bytes.size());memcpy(p+sedit::off::PersonMeritRank,one?u.person_merit:u.people[0].merit,edit::PersonMeritBytes);return true;
    }
    return false;
}
static bool live_person_field(unsigned person,unsigned id,unsigned value,bool apart=false) {   // apart (gamecheck1227-14): a step of its own whatever was pressed before
    sedit::World w=game_world();
    uint8_t *p=sedit::person_num(w,person);const sedit::PersonField *f=sedit::person_field(id);
    if(!p || !f || !sedit::person_field_allowed(w,person,id))return false;
    if(sedit::read_person_field(p,*f)==value)return true;
    const sedit::Op op{sedit::OpKind::PersonFieldSet,person,id,value};
    if(!sedit::op_valid(op))return false;
    if((id>=sedit::FieldTrait && id<sedit::FieldTrait+sedit::TraitSlots) || sedit::tactic_field(id))return live_people_fields({op})!=0;   // edui1227-32: with the others he has; traits1227-9: the cells of the tactics
    end_stroke();
    const std::vector<uint8_t> now_bytes(p+edit::PersonBytesFrom,p+edit::PersonBytesTo);uint8_t now_merit[edit::PersonMeritBytes];memcpy(now_merit,p+sedit::off::PersonMeritRank,sizeof(now_merit));
    const bool known=before_the_tail(p,person,id);
    const bool join=known && !apart && !edit::current.ops.empty() && edit::current.ops.back().kind==op.kind && edit::current.ops.back().a==person && edit::current.ops.back().b==id &&
        !edit::undo.empty() && edit::undo.back().person==static_cast<int>(person) && edit::undo.back().field==id;
    edit::Undo u;
    if(!join) {
        u.person=static_cast<int>(person);u.field=id;u.person_bytes=now_bytes;memcpy(u.person_merit,now_merit,sizeof(now_merit));
        u.tail_had=known && !edit::current.ops.empty() && edit::current.ops.back().kind==op.kind && edit::current.ops.back().a==person && edit::current.ops.back().b==id;
        if(u.tail_had)u.tail_prev=edit::current.ops.back();
    }
    if(!sedit::apply_person_field(w,op)) {memcpy(p+edit::PersonBytesFrom,now_bytes.data(),now_bytes.size());memcpy(p+sedit::off::PersonMeritRank,now_merit,sizeof(now_merit));return false;}
    if(known)edit::current.put(op);else edit::current.ops.push_back(op);
    if(!join) {edit::undo.push_back(std::move(u));if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());++edit::dirty;}
    static unsigned logged;if(logged<40) {++logged;editor_log("scenario_editor_field",person,id|(value<<8));}
    return true;
}
// baseid-79 집중 편집: fields of several officers as one 되돌리기. Only what really changes is written; the ops are added as they are (no joining with the
// last one), so undo cuts them off again. Returns the number of officers changed.
static unsigned live_people_fields(const std::vector<sedit::Op> &given) {
    const sedit::World w=game_world();end_stroke();const std::vector<sedit::Op> list=sedit::with_forms_learned(w,sedit::with_traits_in_order(w,given),forms_learned);
    edit::Undo u;u.ops_before=edit::current.ops.size();unsigned last=0;
    for(const sedit::Op &op:list) {
        uint8_t *p=op.kind==sedit::OpKind::PersonFieldSet?sedit::person_num(w,op.a):nullptr;const sedit::PersonField *f=sedit::person_field(op.b);
        if(!p || !f || !sedit::op_valid(op) || !sedit::person_field_allowed(w,op.a,op.b) || sedit::read_person_field(p,*f)==op.c)continue;
        if(last!=op.a) {   // the list goes officer by officer
            edit::PersonKept k;k.person=op.a;k.bytes.assign(p+edit::PersonBytesFrom,p+edit::PersonBytesTo);memcpy(k.merit,p+sedit::off::PersonMeritRank,edit::PersonMeritBytes);
            if(const sedit::ExtraCell *c=sedit::extra_cells(op.a))k.cells.assign(c,c+sedit::TraitSlots);   // traits1227
            if(const sedit::ExtraCell *c=sedit::tactic_cells(op.a))k.tactics.assign(c,c+sedit::TacticSlots);
            u.people.push_back(std::move(k));last=op.a;
        }
        if(list.size()==1)u.field=op.b;   // before_the_tail finds the state in front of it
        if(sedit::apply_person_field(w,op))edit::current.ops.push_back(op);
    }
    u.ops_added=edit::current.ops.size()-u.ops_before;
    if(!u.ops_added)return 0;
    const unsigned changed=static_cast<unsigned>(u.people.size());
    edit::undo.push_back(std::move(u));if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
    ++edit::dirty;return changed;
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
        if(op.b==BaseFieldSize && city_number(op.a))snap::add(s,base_at(w,op.a),base_field(BaseFieldSize).offset,1);   // v8 규모 (cities only)
        if(op.b==BaseFieldTactic)snap::add(s,base_at(w,op.a),base_field(BaseFieldTactic).offset,1);
        if(op.b==BaseFieldGateCap && city_number(op.a) && op.a<=LastCity)snap::add(s,reinterpret_cast<uint8_t *>(city_caps()+op.a),0,2);
        if(op.b==BaseFieldGateCap && !city_number(op.a))snap::add(s,base_at(w,op.a),off::BaseDurabilityCap,2);   // v9 최대 내구 (gates only)
    }
    else if(op.kind==OpKind::ForceSet && op.b>ForceFieldRank) {   // map1224-20, 21
        uint8_t *f=force_at(w,op.a);
        if(force_person_field(op.b)) {snap::add(s,f,off::ForceAdvisor,2);snap::add(s,f,CouncilAt,CouncilRows*CouncilStep);snap::add(s,f,AdvisorWaitAt,2);}
        else if(op.b==ForceFieldKingdom)snap::add(s,f,off::ForceKingdom,1);
        else if(op.b==ForceFieldDoctrine)snap::add(s,f,ForceDoctrine,4);
        else if(op.b==ForceFieldFortune)snap::add(s,f,ForceMarks,1);
        else if(force_opened_field(op.b))snap::add(s,f,CouncilAt,CouncilRows*CouncilStep);
        else if(force_book_field(op.b))snap::add(s,f,off::ForceBooks+(op.b-ForceFieldBook)*2,2);
        else {snap::add(s,f,ForcePlanBits,ForcePlanFields/8);snap::add(s,f,ForcePlanWait,ForcePlanFields/8);snap::add(s,f,ForcePlanOpen,ForcePlanFields/8);}
    }
    else if(op.kind==OpKind::ForceSet)snap::add(s,force_at(w,op.a),op.b==ForceFieldRank?off::ForceRank:off::ForceColor,1);   // v9; v11 작위 +0x47
    else if(op.kind==OpKind::ForceDiplo)for(uint8_t *f:{force_at(w,op.a),force_at(w,op.b&0xFFu)}) {   // v9: both rows of both forces
        snap::add(s,f,off::ForceFriendBase+1,MaxForce);snap::add(s,f,off::ForceAllianceBase+1,MaxForce);
    }
    else if(op.kind==OpKind::PersonHomeSet)snap::add(s,person_num(w,op.a),off::PersonHome,4);
    else if(op.kind==OpKind::TreasureOwner)snap::add(s,treasure_at(w,op.a),off::TreasureOwner,off::TreasurePicture-off::TreasureOwner);
}
// Presses on 최대 내구 that follow each other are one line of the list, so each works on the wall the line began with: 9,000, cap 2,100, cap 9,899 is
// 9,000 again as in a new game (the walk check, 2026-12-26; the wall stayed at 2,100 on the map). `at` = the place of that line in the list.
static struct {unsigned base,at;uint16_t wall;const void *map;} cap_run;
static bool wall_op(const sedit::Op &op) {return op.kind==sedit::OpKind::BaseFieldSet && op.b==sedit::BaseFieldGateCap;}
// The wall the last line of the list began with is known: only then may a second 최대 내구 take its place. Otherwise the new one stands behind it (edui1227-35, as with the 성장 여유).
static bool wall_known(const sedit::World &w,const sedit::Op &op) {return cap_run.base==op.a && cap_run.at+1==edit::current.ops.size() && cap_run.map==w.root;}
static bool apply_tail(const sedit::World &w,const sedit::Op &op,bool same) {
    uint8_t *b=op.kind==sedit::OpKind::BaseFieldSet && op.b==sedit::BaseFieldGateCap?sedit::building_at(w,op.a):nullptr;
    if(!b)return sedit::apply_structure_op(w,op);
    uint16_t &wall=sedit::field<uint16_t>(b,sedit::off::BuildingDurability);const uint16_t now=wall;const unsigned at=static_cast<unsigned>(edit::current.ops.size())-(same?1u:0u);
    if(!same)cap_run={op.a,at,now,w.root};
    else if(cap_run.base==op.a && cap_run.at==at && cap_run.map==w.root)wall=cap_run.wall;
    if(sedit::apply_structure_op(w,op))return true;
    wall=now;return false;
}
static bool live_tail(const sedit::Op &op) {
    if(!sedit::op_valid(op) || !sedit::tail_joined(op.kind) || op.kind==sedit::OpKind::PersonFieldSet)return false;
    end_stroke();
    sedit::World w=game_world();
    const bool behind=edit::current.joins_tail(op) && wall_op(op) && !wall_known(w,op),tail_same=edit::current.joins_tail(op) && !behind;
    const bool join=tail_same && op.kind!=sedit::OpKind::TreasureOwner && !edit::undo.empty() && edit::undo.back().tail && same_tail_target(edit::undo.back().tail_key,op);
    edit::Undo u;
    if(!join) {
        u.tail=true;u.tail_key=op;u.raw.reset(new snap::Shot);tail_pieces(w,op,*u.raw);
        u.tail_had=tail_same;if(tail_same)u.tail_prev=edit::current.ops.back();
    }
    if(!apply_tail(w,op,tail_same)) {editor_log("scenario_editor_edit_refused",static_cast<unsigned>(op.kind),op.a|(op.b<<16));return false;}
    if(behind)edit::current.ops.push_back(op);else edit::current.put(op);
    if(!join) {edit::undo.push_back(std::move(u));if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());++edit::dirty;}
    static unsigned logged;if(logged<40) {++logged;editor_log("scenario_editor_value",static_cast<unsigned>(op.kind)|(op.a<<8),op.b|(op.c<<8));}
    if(op.kind==sedit::OpKind::ForceSet)refresh_colors();   // v9
    if(op.kind==sedit::OpKind::BaseFieldSet && op.b==sedit::BaseFieldGateCap)limits::follow_cities();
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
    std::vector<unsigned> before(sedit::LastCity+1,0u);
    for(unsigned i=1;i<=sedit::LastCity;i=sedit::next_base(i))before[i]=sedit::base_force(w,i);
    InterlockedIncrement(&new_force::own);
    Obj force=fn<Obj(__fastcall *)(Obj,Obj,int,unsigned,int)>(GA_2DA030)(p,b,1,0,0);
    InterlockedDecrement(&new_force::own);
    if(force && color)force[sedit::off::ForceColor]=static_cast<uint8_t>(color);
    if(force) {   // local384: old-force officers left in the bases the new force took (the city's gates) go home; same live and replayed
        unsigned made=0,taken=0;
        for(unsigned i=1;i<=sedit::MaxForce;++i)if(sedit::force_at(w,i)==force) {made=i;break;}
        for(unsigned i=1;i<=sedit::LastCity;i=sedit::next_base(i))if(before[i]!=made && made && sedit::base_force(w,i)==made)++taken;
        const unsigned moved=made?sedit::rehome_after_new_force(w,before,made):0u;
        if(made)sedit::settle_world(w);   // baseid-95
        // a = new force | bases it took << 8 | officers sent home << 16, b = officer | base << 16
        editor_log("scenario_editor_new_force_rehome",made|(std::min(taken,0xFFu)<<8)|(std::min(moved,0xFFFFu)<<16),person|(base<<16));
    }
    fn<void(__fastcall *)()>(GA_33F140)();
    return force;
}
static bool live_new_force(unsigned person,unsigned base,unsigned color) {
    end_stroke();
    const sedit::BaseValues before=sedit::read_base_values(game_world(),base);
    sedit::LateShot world=sedit::late_shot(game_world());const bool first=sedit::first_deferred(edit::current)==edit::current.ops.size();
    Obj force=call_new_force(person,base,color);
    const unsigned id=force?dword(force,0x10)&65535u:0u;
    editor_log("scenario_editor_new_force",person|(base<<16),force?((1u<<16)|id|(color<<24)):0u);
    if(!force)return false;
    sedit::late_newforce(game_world(),std::move(world),first);   // baseid-129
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
// ---- baseid-86: edits of many kinds as one 되돌리기 (a preset, 원본 값으로). What cannot be done is left out and counted, the rest stays.
static void bundle_pieces(const sedit::World &w,const sedit::Op &op,snap::Shot &s) {
    using namespace sedit;
    switch(op.kind) {
    case OpKind::BaseFieldSet:case OpKind::ForceSet:case OpKind::ForceDiplo:case OpKind::TreasureOwner:tail_pieces(w,op,s);break;
    case OpKind::TreasureSet:case OpKind::TreasureName:if(uint8_t *t=treasure_at(w,op.a)) {snap::add(s,t,off::TreasureName,0x1E);snap::add(s,t,off::TreasureKind,0x10);}break;
    case OpKind::TraitDef:case OpKind::TraitName:case OpKind::TraitShip:case OpKind::TraitForm:snap::add(s,trait_at(w,op.a),off::TraitName,0xB0);if(op.b==TraitFieldFlags && op.kind==OpKind::TraitDef)if(uint8_t *t=trait_at(w,op.a))if(uint8_t *c=traitflags::codes(t))snap::add(s,c,0,4);break;
    case OpKind::TacticDef:if(uint8_t *t=tactic_at(w,op.a)) {snap::add(s,t,off::TacticName,off::TacticCodes-off::TacticName);snap::add(s,tactics::codes(t),0,0x28);snap::add(s,tactic_looks()+op.a,0,1);snap::add(s,reinterpret_cast<uint8_t *>(tactic_arts()+op.a),0,sizeof(TacticArt));}break;
    case OpKind::Text:if(op.b==TextTraitDesc)snap::add(s,trait_at(w,op.a),off::TraitName,0xB0);else if(op.b==TextTacticName)snap::add(s,tactic_at(w,op.a),off::TacticName,off::TacticKind-off::TacticName);
        else if(op.b==TextPolicyName || op.b==TextPolicyDesc)snap::add(s,policy_at(w,op.a),PolicyName,PolicyEnd-PolicyName);
        else if(op.b==TextStateName)snap::add(s,state_at(w,op.a),StateName,StateNameEnd-StateName);
        else if(ship_text(op.b)) {snap::add(s,our_form(op.a)?nullptr:formation_at(w,op.a),ShipRowFrom,ShipRowCodes+16-ShipRowFrom);if(op.b==TextShipName)for(unsigned t=256;t<=LastTrait;++t)if(trait_names_form(t,op.a))snap::add(s,trait_at(w,t),off::TraitName,0xB0);}
        else if(op.b==TextScenicName)snap::add(s,scenic_at(w,op.a),ScenicNameAt,ScenicCell-ScenicNameAt);
        else if(op.b==TextGeoName)snap::add(s,geo_at(w,op.a),GeoName,GeoDesc-GeoName);
        else if(op.b==TextKingdomName || op.b==TextKingdomDesc) {snap::add(s,kingdom_at(w,op.a),KingdomName,KingdomNameBytes);snap::add(s,fixdefs::kingdom_ours[op.a],0,KingdomNameBytes);}
        break;
    case OpKind::PrincipleDef:snap::add(s,principle_at(w,op.a),PrincipleSeats,PrincipleFields);break;
    case OpKind::ScenicSet:case OpKind::ScenicFound:snap::add(s,scenic_at(w,op.a),ScenicCell,ScenicEnd-ScenicCell);break;   // map1224-85
    case OpKind::BookPlace:snap::add(s,book_at(w,op.a),BookArea,BookThere+BookPlaces-BookArea);break;
    case OpKind::PolicyDef:case OpKind::PolicyTrait:snap::add(s,policy_at(w,op.a),PolicyName,PolicyEnd-PolicyName);break;   // the trait: its sentence
    case OpKind::PolicyLevel:if(uint8_t *e=policy_effect_at(w,op.a)) {snap::add(s,e,PolicyEffectLevels,PolicyLevels*2);snap::add(s,policydefs::codes(e),0,0x28);}break;
    case OpKind::PersonNew:snap::add_new_person(s,w,op.a);break;
    case OpKind::ShipDef:if(uint8_t *f=our_form(op.a)?nullptr:formation_at(w,op.a)) {snap::add(s,f,ShipRowFrom,ShipRowCodes+16-ShipRowFrom);snap::add(s,f,ShipRowHire,1);}break;   // ships1226
    case OpKind::FormationDef:if(uint8_t *f=our_form(op.a)?nullptr:formation_at(w,op.a)) {if(ship_number(op.a)) {snap::add(s,f,ShipRowFrom,ShipRowCodes+16-ShipRowFrom);snap::add(s,f,ShipRowHire,1);snap::add(s,formations::codes(f),0,0x20);break;}snap::add(s,f,formation_field(0).offset,formation_field(FormationFields-1).offset+1u-formation_field(0).offset);snap::add(s,formations::codes(f),0,0x20);}break;
    case OpKind::GeoDef:if(uint8_t *g=entry(w,GeoTable,op.a)) {snap::add(s,g,GeoName,GeoValue+2-GeoName);snap::add(s,geo::codes(g),0,0x14);}break;
    case OpKind::PerkDef:snap::add(s,reinterpret_cast<uint8_t *>(perks::cell(op.a)),0,4);break;
    case OpKind::PaletteDef:for(unsigned k=0;k<2;++k)if(palette::check(k!=0)>palette::Unusable)if(uint32_t *t=palette::table(k!=0))snap::add(s,reinterpret_cast<uint8_t *>(t+op.a),0,4);break;
    case OpKind::PostSet:if(uint8_t *e=entry(w,PostTable,op.a)) {snap::add(s,e,PostTroops,PostStats+4-PostTroops);snap::add(s,postdefs::codes(e),0,0x14);}break;
    case OpKind::AreaFieldSet:if(uint8_t *a=area_at(w,op.a)) {const AreaFieldInfo i=area_field_info(op.b);snap::add(s,a,i.offset,i.width);}break;
    case OpKind::AreaBase:snap::add(s,area_at(w,op.a),off::AreaInitBase,2);break;
    default:break;
    }
}
static bool bundle_kind(const sedit::Op &o) {return !sedit::places_op(o.kind) && o.kind!=sedit::OpKind::Terrain && !sedit::ground_draw_op(o.kind) && o.kind!=sedit::OpKind::NewForce;}
static bool has_province(const std::vector<sedit::Op> &ops) {for(const sedit::Op &o:ops)if(o.kind==sedit::OpKind::CityProvince || o.kind==sedit::OpKind::BaseLink || o.kind==sedit::OpKind::AreaBase || (o.kind==sedit::OpKind::TribeDef && o.b==sedit::TribeSettled))return true;return false;}   // the lists of the bases follow
static unsigned live_bundle(const std::vector<sedit::Op> &list,unsigned &refused,std::vector<sedit::Op> *left_out=nullptr,bool bare=false) {   // left_out: the ops that could not be applied; bare (te1222): every drawing op of the ground goes
    end_stroke();refused=0;++edit::change_serial;
    const sedit::World w=game_world();unsigned done=0;bool ground=false,area=false;
    begin_stroke();areas_joined=false;
    for(const sedit::Op &o:list)if(o.kind==sedit::OpKind::Terrain) {const unsigned no=refused;if(live_cell(o,&edit::undo.back().cells,refused,false)) {++done;ground=true;}else if(left_out && refused!=no)left_out->push_back(o);}   // the same terrain already: not left out
    if(const unsigned n=ground_edit::bundle(list,bare)) {done+=n;ground=true;}   // te1222
    if(ground) {++edit::dirty;clear_cost_cache();marks::flush();}
    if(areas_joined) {refresh_owners();refresh_links();}
    ground=ground && !edit::undo.back().cells.empty();   // the ground step really stays: one 되돌리기 takes both
    end_stroke();
    if(sedit::has_forms(list))fixdefs::start_forms(w);   // ships1226: refused = write_op refuses each
    edit::Undo u;u.bundle=true;u.all_ops=edit::current.ops;u.joined=ground;u.raw.reset(new snap::Shot);snap::take(w,*u.raw);
    {
        std::vector<uint8_t> kept(sedit::MaxPersonNumber+1,0);
        for(const sedit::Op &o:list) {
            if(!sedit::op_valid(o) || !bundle_kind(o))continue;
            if(sedit::officer_of(o) && o.kind!=sedit::OpKind::PersonNew) {
                if(kept[o.a])continue;
                kept[o.a]=1;uint8_t *p=sedit::person_num(w,o.a);
                snap::add(*u.raw,p,edit::PersonBytesFrom,edit::PersonBytesTo-edit::PersonBytesFrom);snap::add(*u.raw,p,sedit::off::PersonMeritRank,edit::PersonMeritBytes);
                if(p)snap::add_cells(*u.raw,o.a);   // traits1227
            } else bundle_pieces(w,o,*u.raw);
        }
    }
    if(sedit::has_council_ops(list))for(unsigned f=1;f<=sedit::MaxForce;++f)if(uint8_t *o=sedit::force_at(w,f)) {snap::add(*u.raw,o,sedit::CouncilAt,sedit::CouncilRows*sedit::CouncilStep);}   // map1224-21
    sedit::admit_extras(list);   // traits1227: the records are there before their edits, whatever the order
    unsigned rest=0;std::vector<unsigned> traits,policy;
    for(const sedit::Op &o:list) {
        if(o.kind==sedit::OpKind::Terrain || sedit::ground_draw_op(o.kind))continue;
        if(!sedit::op_valid(o) || !bundle_kind(o)) {++refused;if(left_out)left_out->push_back(o);continue;}
        bool ok,behind=false;   // behind (edui1227-35): a second value of a field stands behind the first, which is not known to be undone
        if(o.kind==sedit::OpKind::PersonFieldSet) {
            uint8_t *p=sedit::person_num(w,o.a);ok=p && sedit::person_field_allowed(w,o.a,o.b);
            if(ok) {
                const std::vector<uint8_t> was(p+edit::PersonBytesFrom,p+edit::PersonBytesTo);uint8_t merit[edit::PersonMeritBytes];memcpy(merit,p+sedit::off::PersonMeritRank,sizeof(merit));
                behind=edit::current.joins_tail(o) && (rest || !before_the_tail(p,o.a,o.b));ok=sedit::apply_person_field(w,o);
                if(!ok) {memcpy(p+edit::PersonBytesFrom,was.data(),was.size());memcpy(p+sedit::off::PersonMeritRank,merit,sizeof(merit));}
            }
        }
        else if(sedit::load_level(o))ok=fixdefs::write_op(w,o);
        else if(o.kind==sedit::OpKind::AreaBase) {ok=sedit::apply_map_op(w,o,true);area=area || ok;}
        else if(o.kind==sedit::OpKind::PersonNew && sedit::person_num(w,o.a))ok=true;   // te1223: the same officer is here already (fit_numbers)
        else {ok=sedit::apply_structure_op(w,o);if(wall_op(o)) {behind=edit::current.joins_tail(o);cap_run={};}}   // the wall went down with the first line: both stay
        if(!ok) {++refused;if(left_out)left_out->push_back(o);continue;}
        if(table_op(o.kind,o.a,o.b)) {
            const sedit::Op *prev=edit::current.find_keyed(o.kind,o.a,o.b);u.keyed.push_back({o.kind,o.a,o.b,prev!=nullptr,prev?*prev:sedit::Op{}});
        }
        if((o.kind==sedit::OpKind::TraitDef || ((o.kind==sedit::OpKind::TraitShip || o.kind==sedit::OpKind::TraitForm) && o.a>=256) || (o.kind==sedit::OpKind::Text && o.b==sedit::TextTraitDesc)) && std::find(traits.begin(),traits.end(),o.a)==traits.end())traits.push_back(o.a);
        if(o.kind==sedit::OpKind::Text && o.b==sedit::TextShipName)for(unsigned t=256;t<=sedit::LastTrait;++t)if(sedit::trait_names_form(t,o.a) && std::find(traits.begin(),traits.end(),t)==traits.end())traits.push_back(t);   // edui1228-14: its sentence says the name
        if((o.kind==sedit::OpKind::PolicyDef || o.kind==sedit::OpKind::PolicyTrait || (o.kind==sedit::OpKind::Text && o.b==sedit::TextPolicyDesc)) && std::find(policy.begin(),policy.end(),o.a)==policy.end())policy.push_back(o.a);
        if(behind)edit::current.ops.push_back(o);else edit::current.put(o);
        ++rest;
    }
    for(unsigned t:traits)fixdefs::write_desc(w,t);
    for(unsigned t:policy)fixdefs::write_policy_desc(w,t);
    if(sedit::has_council_ops(list))sedit::settle_council(w);
    limits::follow_cities();
    if(has_province(list))refresh_links();
    if(rest) {
        sedit::settle_gates(w);   // baseid-95
        edit::undo.push_back(std::move(u));++edit::dirty;
        if(edit::undo.size()>150)edit::undo.erase(edit::undo.begin());
        refresh_owners();sync_corps_runtime(1);refresh_colors();
    }
    (void)area;editor_log("scenario_editor_bundle",done+rest,refused);
    return done+rest;
}
// ---- baseid-86 고친 곳: what the scenario had before any edit of ours (kept while an edit session's new game is made)
namespace origin {
struct Part {std::vector<uint8_t> bytes;};
static std::vector<std::vector<uint8_t>> people,areas,treasures,traits,scenic,books;static std::map<unsigned,std::vector<uint8_t>> bases;
static std::vector<uint8_t> ground;static std::vector<uint16_t> land;
static std::map<unsigned,unsigned> owner,wall,state;static std::vector<uint8_t> force_of;static std::vector<std::vector<uint8_t>> force;   // base -> force, base -> 내구, officer -> force, the force records
static std::vector<std::pair<unsigned,unsigned>> rulers;static bool ready;static std::vector<uint16_t> seat;   // edui1228-13: area -> the base that stood on it
static std::vector<uint8_t> copy(const uint8_t *o,size_t n) {return o?std::vector<uint8_t>(o,o+n):std::vector<uint8_t>();}
static void take(const sedit::World &w) {
    using namespace sedit;
    people.assign(MaxPersonNumber+1,{});force_of.assign(MaxPersonNumber+1,0);
    for(unsigned n=1;n<=MaxPersonNumber;++n)if(uint8_t *p=person_num(w,n)) {people[n]=copy(p,0x1C8);force_of[n]=static_cast<uint8_t>(person_force_of(w,p));}
    areas.assign(MaxArea+1,{});seat.assign(MaxArea+1,0);for(unsigned a=1;a<=MaxArea;++a) {areas[a]=copy(area_at(w,a),0x80);if(!areas[a].empty())seat[a]=static_cast<uint16_t>(place_base_of(w,a));}
    treasures.assign(MaxTreasure+1,{});for(unsigned t=1;t<=MaxTreasure;++t)treasures[t]=copy(treasure_at(w,t),0x60);
    traits.assign(MaxTrait+1,{});for(unsigned t=1;t<=MaxTrait;++t)traits[t]=copy(trait_at(w,t),off::TraitName+0xB0);
    scenic.assign(MaxScenic+1,{});for(unsigned k=1;k<=MaxScenic;++k)scenic[k]=copy(scenic_at(w,k),0x78);
    books.assign(MaxHiddenBook+1,{});for(unsigned k=1;k<=MaxHiddenBook;++k)books[k]=copy(book_at(w,k),0x50);
    bases.clear();owner.clear();wall.clear();state.clear();force.assign(MaxForce+1,{});
    for(unsigned b=1;b<=LastCity;b=next_base(b))if(uint8_t *o=base_at(w,b)) {bases[b]=copy(o,0xC0);owner[b]=base_force(w,b);wall[b]=read_base_field(w,b,BaseFieldDurability);state[b]=state_of(w,b);}
    for(unsigned f=1;f<=MaxForce;++f)if(uint8_t *o=force_at(w,f))force[f]=copy(o,ForceKept);
    ground.assign(HexCount,0);land.assign(HexCount,0);
    for(unsigned h=0;h<HexCount;++h)if(uint8_t *x=hex_at(w,h)) {ground[h]=field<uint8_t>(x,off::HexTerrain);land[h]=field<uint16_t>(x,off::HexArea);}
    rulers=force_rulers(w);ready=true;
}
static uint8_t *part(std::vector<std::vector<uint8_t>> &list,unsigned n) {return n<list.size() && !list[n].empty()?list[n].data():nullptr;}
static long long base_value(unsigned b,unsigned f) {
    if(f==sedit::BaseFieldDurability) {const auto i=wall.find(b);return i==wall.end()?-1ll:static_cast<long long>(i->second);}
    const auto it=bases.find(b);if(it==bases.end() || !sedit::base_field_on(b,f))return -1;
    uint8_t *o=it->second.data();const sedit::BaseField &bf=sedit::base_field(f);
    if(f==sedit::BaseFieldGateCap && sedit::city_number(b))return sedit::city_cap_of(o);
    return bf.size==4?sedit::field<uint32_t>(o,bf.offset):bf.size==2?sedit::field<uint16_t>(o,bf.offset):sedit::field<uint8_t>(o,bf.offset);
}
static long long area_value(unsigned a,unsigned f) {
    uint8_t *o=part(areas,a);if(!o)return -1;
    return sedit::area_field_of(o,f);
}
}
static unsigned first_area(unsigned cell) {return origin::ready && cell<origin::land.size()?origin::land[cell]:0u;}
#include "scenario_editor_preset_places.inl"   // te1222-31
// The tables that are made of the edits alone, after edits went without a word to them (a new trait taken away, and its 되돌리기).
static void tables_follow(const sedit::World &w) {
    if(sedit::form_rules().on) {sedit::rebuild_world_forms(w,edit::current.ops,[&](unsigned id,unsigned s){return formations::first(w,id,s);});ships::marks_follow();}
    sortie::follow(edit::current.ops);breathing::follow(edit::current.ops);
}
static void undo_last() {
    end_stroke();
    if(edit::undo.empty()) {session::say(L"되돌릴 편집이 없습니다.");return;}
    edit::Undo u=std::move(edit::undo.back());edit::undo.pop_back();++edit::change_serial;++edit::undone;
    struct Follow {~Follow() {sedit::learn_extras(edit::current.ops);sedit::refresh_extras(game_world());}} const follow;   // traits1227: on every way out, the edits are the ones that are left then, the slots what these say
    sedit::World w=game_world();
    if(u.places) {preset_places::undo(u);if(edit::dirty)--edit::dirty;fixdefs::geo_news(w,edit::current);session::say(L"한꺼번에 바꾼 편집을 모두 되돌렸습니다.");return;}
    if(u.bundle) {   // baseid-86
        const bool province=has_province(edit::current.ops);snap::restore(w,*u.raw);edit::current.ops=u.all_ops;if(province)refresh_links();
        for(auto it=u.keyed.rbegin();it!=u.keyed.rend();++it) {
            table_back(*it);
        }
        if(u.keyed.empty())tables_follow(w);
        refresh_owners();sync_corps_runtime(2);refresh_colors();if(edit::dirty)--edit::dirty;
        if(u.joined)undo_last();
        session::say(L"한꺼번에 바꾼 편집을 모두 되돌렸습니다.");return;
    }
    if(u.tail) {   // v6 value step
        if(u.raw)snap::restore(w,*u.raw);
        std::vector<sedit::Op> &ops=edit::current.ops;
        if(!ops.empty() && same_tail_target(ops.back(),u.tail_key)) {if(u.tail_had)ops.back()=u.tail_prev;else ops.pop_back();}
        if(u.tail_key.kind==sedit::OpKind::ForceSet)refresh_colors();   // v9
        session::say(L"값 하나를 되돌렸습니다.");
        if(u.joined) {undo_last();return;}   // baseid-71: one number typed for several bases
    } else if(u.whole) {   // baseid-29 거점 추가·종류 바꾸기
        undo_place(u);refresh_colors();
        while(u.joined && !edit::undo.empty()) {u=std::move(edit::undo.back());edit::undo.pop_back();undo_place(u);}   // baseid-44: the place a new city was made on
        session::say(L"거점 추가·종류 바꾸기를 하나 되돌렸습니다.");
    } else if(u.moved) {   // baseid-17·23 centre move, gate turn, gate angle
        snap::restore(w,*u.raw);
        std::vector<sedit::Op> &ops=edit::current.ops;
        if(u.move_at<ops.size())ops[u.move_at]=u.move_prev;   // a gate angle that replaced one
        else
        if(ops.size()==u.ops_before+1)ops.pop_back();
        for(unsigned h:u.move_cells)if(uint8_t *x=sedit::hex_at(w,h))marks::queue(h,sedit::field<uint8_t>(x,sedit::off::HexTerrain),cell_height(h));
        clear_cost_cache();marks::flush();
        models::place(w,u.move_area);
        session::say(L"중심 옮기기·관문 돌리기를 하나 되돌렸습니다.");
    } else if(u.raw) {   // v5 keyed step
        snap::restore(w,*u.raw);
        bool colors=false;
        for(auto it=u.keyed.rbegin();it!=u.keyed.rend();++it) {
            if(it->had)edit::current.put(it->prev);else edit::current.remove_keyed(it->kind,it->a,it->b);
            colors=colors || it->kind==sedit::OpKind::PaletteDef || it->kind==sedit::OpKind::FlagLetter || (it->kind==sedit::OpKind::Text && it->b==sedit::TextKingdomName);
            if(table_op(it->kind,it->a,it->b))table_back(*it);   // no bytes to restore
            if(it->kind==sedit::OpKind::PlaceName) {   // baseid-24: the label shows the name back
                if(sedit::place_is_base(it->a))models::label_base(w,sedit::place_id(it->a));else models::labels(w,sedit::place_id(it->a));
            }
            if(it->kind==sedit::OpKind::AreaLink) {refresh_links();models::positions();}   // baseid-33
            if(it->kind==sedit::OpKind::CityProvince || it->kind==sedit::OpKind::BaseLink || (it->kind==sedit::OpKind::TribeDef && it->b==sedit::TribeSettled))refresh_links();
        }
        if(colors)refresh_colors();   // v9
        bool neutral=false;for(const auto &k:u.keyed)neutral=neutral || k.kind==sedit::OpKind::AreaNeutral;
        if(neutral)refresh_owners();   // 2026-12-21 무소속: the cell owners follow the ops again
        bool pads=false;for(const auto &k:u.keyed)pads=pads || k.kind==sedit::OpKind::TerrainOption;
        if(pads)requeue_places();   // te1221: 「성 터 평평하게」 켬/끔 taken back
        if(u.joined) {undo_last();return;}   // baseid-116: the name a new place got with it
        session::say(u.made?L"새로 만든 것을 되돌렸습니다. 무장의 칸도 앞의 것으로 돌아갔습니다.":L"정의·관계 편집 하나를 되돌렸습니다.");
    } else if(!u.people.empty()) {   // baseid-79
        for(auto k=u.people.rbegin();k!=u.people.rend();++k)if(uint8_t *p=sedit::person_num(w,k->person)) {
            memcpy(p+edit::PersonBytesFrom,k->bytes.data(),k->bytes.size());memcpy(p+sedit::off::PersonMeritRank,k->merit,edit::PersonMeritBytes);
            if(sedit::ExtraCell *c=k->cells.empty()?nullptr:sedit::extra_cells(k->person))std::copy(k->cells.begin(),k->cells.end(),c);
            if(sedit::ExtraCell *c=k->tactics.empty()?nullptr:sedit::tactic_cells(k->person))std::copy(k->tactics.begin(),k->tactics.end(),c);
        }
        if(edit::current.ops.size()==u.ops_before+u.ops_added)edit::current.ops.resize(u.ops_before);
        session::say(L"무장 "+std::to_wstring(u.people.size())+L"명의 값을 되돌렸습니다.");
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
        bool terrain=false,area=false;std::set<uint32_t> cells;const std::vector<sedit::Op> now_ops=u.list.known?edit::current.ops:std::vector<sedit::Op>();
        for(auto it=u.cells.rbegin();it!=u.cells.rend();++it) {
            if(it->kind!=sedit::OpKind::AreaBase && (!sedit::ground_draw_op(it->kind) || sedit::ground_cell_op(it->kind)))cells.insert(it->target);
            if(sedit::ground_draw_op(it->kind))continue;   // te1222: all at once below
            uint8_t *h=it->kind==sedit::OpKind::AreaBase?nullptr:sedit::hex_at(w,it->target);
            if(it->kind==sedit::OpKind::Terrain && h) {   // v10: the mark carries the height the cell had before (the restored op's)
                sedit::field<uint8_t>(h,sedit::off::HexTerrain)=static_cast<uint8_t>(it->old);
                marks::queue(it->target,it->old,it->had?sedit::op_height(it->prev):0);terrain=true;
            }
            else if(it->kind==sedit::OpKind::HexArea && h && !it->old) {   // te1221: a cell painted passable gives its new area back
                if(uint8_t *from=sedit::area_at(w,sedit::field<uint16_t>(h,sedit::off::HexArea))) {uint16_t &n=sedit::field<uint16_t>(from,sedit::off::AreaTiles);if(n)--n;}
                sedit::field<uint16_t>(h,sedit::off::HexArea)=0;sedit::field<uint8_t>(h,sedit::off::HexOwner)=0;area=true;
            }
            else if(it->kind==sedit::OpKind::HexArea && h) {sedit::apply_map_op(w,sedit::Op{sedit::OpKind::HexArea,it->target,it->old,0},false);area=true;}
            else if(it->kind==sedit::OpKind::AreaBase) {
                if(uint8_t *a=sedit::area_at(w,it->target)) {sedit::field<uint8_t>(a,sedit::off::AreaHomeBase)=static_cast<uint8_t>(it->old);sedit::field<uint8_t>(a,sedit::off::AreaInitBase)=static_cast<uint8_t>(it->old>>8);}
                area=true;
            }
            if(it->had)edit::current.put(it->prev);else edit::current.remove(it->kind,it->target);
        }
        if(ground_edit::put_back(u.cells))terrain=true;
        if(u.list.known) {std::vector<sedit::Op> was=u.list.of(now_ops);if(was.size()==u.list.size)edit::current.ops=std::move(was);}
        if(terrain) {clear_cost_cache();marks::flush();}
        if(area) {refresh_owners();refresh_links();}
        bool homes=!u.cells.empty();for(const edit::UndoCell &c:u.cells)homes=homes && c.kind==sedit::OpKind::AreaBase;
        session::say(homes?L"지역 "+std::to_wstring(u.cells.size())+L"곳의 소속 성을 되돌렸습니다.":cells.empty()?std::wstring(L"바닥 무늬를 되돌렸습니다."):L"칸 "+std::to_wstring(cells.size())+L"개를 되돌렸습니다.");
    }
    fixdefs::geo_news(w,edit::current);   // told with the edit, taken back with it
    if(edit::dirty)--edit::dirty;
    if(u.joined && !edit::undo.empty())undo_last();   // te1222-31: the drawing that came with a preset's places
}
// ---- save / delete (edit session)
static std::wstring free_file(const std::wstring &dir,const std::wstring &name) {   // a file name for a new entry, never an existing file
    std::wstring stem=safe_name(name),file=stem+ShareExtension;
    for(unsigned k=2;GetFileAttributesW((dir+L"\\"+file).c_str())!=INVALID_FILE_ATTRIBUTES && k<100;++k)file=stem+L" ("+std::to_wstring(k)+L")"+ShareExtension;
    return file;
}
// s68: the saves of a renamed scenario keep following it (sedit::marker_renamed). Only our own marker files are written, never a save.
static unsigned rename_in_markers(const std::wstring &from,const std::wstring &name,bool only,int base,const std::wstring &to) {
    const std::wstring dir=data_folder(L"saves");
    std::vector<std::wstring> files;WIN32_FIND_DATAW fd{};
    HANDLE h=FindFirstFileW((dir+L"\\*.mark").c_str(),&fd);
    if(h==INVALID_HANDLE_VALUE)return 0;
    do {if(!(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY))files.push_back(dir+L"\\"+fd.cFileName);} while(FindNextFileW(h,&fd));
    FindClose(h);
    unsigned changed=0,failed=0;
    for(const std::wstring &path:files) {
        std::string text;sedit::EditSet mark;
        if(!read_file(path,text)) {failed+=held_away(path);continue;}
        if(!sedit::parse(text,mark) || !sedit::marker_renamed(mark,from,name,only,base,to))continue;
        if(write_file(path,sedit::serialize(mark)))++changed;else ++failed;
    }
    editor_log("scenario_editor_markers_renamed",changed,failed);
    return failed;   // edui1227-35: these still name the old file
}
// v10 as_new = 「새로 저장」 (user 2026-12-04 「새로운 슬롯으로 저장 … fork」): the edits so far go to a new file with a new list number and the
// entry being edited stays as it was last saved; later saves go to the new file. Without an entry yet it is the same as 「시나리오로 저장」.
static void save_scenario(bool as_new=false) {
    if(session::blocked || session::base<1 || session::base>=static_cast<int>(sedit::FirstNumber))return;
    const Patient patient;std::string base_bytes;
    if(!read_original(session::base,base_bytes)) {session::say(L"원래 시나리오 파일을 읽지 못해 저장하지 않았습니다.");return;}
    sedit::Scenario s;std::wstring spoilt;   // edui1227-35: the entry was there and could not be understood: it stays, and the player is told
    const std::wstring dir=share_folder();
    if(!session::file.empty()) {   // the entry being edited: keep the name and intro the file has now (Notepad edits)
        std::string text;sedit::Scenario old;const bool here=read_file(dir+L"\\"+session::file,text);
        if(here && library::parsed(text,old)) {s.name=old.name;s.intro=old.intro;s.year=old.year;s.month=old.month;s.body=old.body;s.fact=old.fact;s.around=old.around;s.picture=old.picture;for(unsigned i=0;i<sedit::HeaderFaces;++i)s.faces[i]=old.faces[i];}
        else if(!here && held_away(dir+L"\\"+session::file)) {   // edui1227-35: its map, picture and body are only in there; another file without them was made before
            session::say(L"「"+session::file+L"」 파일을 읽지 못해 저장하지 않았습니다. 이 파일을 연 다른 프로그램을 닫고 다시 저장하세요.");return;}
        else {spoilt=here?session::file:std::wstring();session::file.clear();}
    }
    // v6: intro / year / 사실·가상 chosen in the panel win (year 0 / fact -1 = keep)
    if(session::year)s.year=session::year;
    if(session::month)s.month=session::month;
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
    sedit::compact_gates(s.edits.ops);   // baseid-29
    const unsigned taken_in=people::complete(s);   // map1224-42: the file stands on its own
    s.roster.clear();for(const sedit::SeatForce &f:sedit::roster_of(game_world(),[](uint8_t *p) {return sedit::person_text(p,sedit::TextSurname)+sedit::person_text(p,sedit::TextGiven);}))s.roster.push_back(sedit::roster_line(f));   // map1224-39
   
    if(!write_file(dir+L"\\"+session::file,sedit::serialize_scenario(s))) {
        const std::wstring failed=session::file;session::file=before;
        session::say(L"저장하지 못했습니다: "+failed);return;
    }
    unsigned held=0;bool twice=false;   // edui1227-35: saves that still name the old file: it stays for them
    if(!renamed_from.empty()) {   // the new file is written first: a failure below leaves two copies, never none
        const std::vector<std::wstring> all=library::names();   // not scanned again yet: the entry is in it under its old name
        held=rename_in_markers(renamed_from,forked_name,std::count(all.begin(),all.end(),forked_name)<=1,s.base,session::file);
        if(!held) {
            library::rename_entry(renamed_from,session::file);
            share::move_art(dir+L"\\"+renamed_from,dir+L"\\"+session::file);
            twice=!DeleteFileW((dir+L"\\"+renamed_from).c_str()) && GetFileAttributesW((dir+L"\\"+renamed_from).c_str())!=INVALID_FILE_ATTRIBUTES;
            verify::drop_expect(renamed_from);
        }
    }
    if(taken_in)edit::current.ops=s.edits.ops;
    for(const sedit::Op &o:s.edits.ops)if(o.kind==sedit::OpKind::NumberTag)edit::current.put(o);   // he keeps the tag he was first saved with
    unsigned pictures=0;const bool art=share::write_art(dir+L"\\"+session::file,s,pictures);
    edit::entry_file=session::file;   // the game's entry is the saved file now (a fork or a first save included)
    edit::current.file=session::file;edit::current.name=s.name;
    library::scan();
    const unsigned number=library::number_of(session::file);
    session::title=s.name;session::name_edited=false;edit::dirty=0;
    session::intro_edited=false;session::base_intro=s.intro;session::year=s.year;session::month=s.month;session::fact=s.fact;
    editor_log("scenario_editor_saved",number,static_cast<unsigned>(s.edits.ops.size())|(typed.empty()?0u:(1u<<16))|(forked_from.empty()?0u:(1u<<17)));
    verify::write_expect(session::file);   // v8 (dev builds): 기대값 표
    if(!forked_from.empty() && number)session::say(L"「"+s.name+L"」로 새로 저장했습니다. 「"+forked_name+L"」 파일은 마지막으로 저장한 그대로 둡니다. 이제부터 저장은 새 시나리오에 합니다.");
    else if(number && !renamed_from.empty())session::say(L"「"+s.name+L"」로 저장했습니다. 파일 이름도 "+session::file+L"(으)로 바꿨습니다.");
    else if(number)session::say(L"「"+s.name+L"」로 저장했습니다. 새로시작의 시나리오 목록에 보입니다.");
    else if(library::full())session::say(L"「"+s.name+L"」 파일은 저장했지만 목록 번호(105~149)가 모두 찼습니다.");
    else session::say(L"「"+s.name+L"」 파일은 저장했지만 새로시작 목록에 올리지 못했습니다. 게임 폴더에 쓸 수 있는지 확인하고 다시 저장하세요.");
    if(held)session::say(session::message+L" 세이브 "+std::to_wstring(held)+L"개의 연결을 바꾸지 못해 옛 파일 「"+renamed_from+L"」도 남겨 두었습니다.");
    if(twice)session::say(session::message+L" 옛 파일 「"+renamed_from+L"」을 지우지 못해 목록에 두 개로 보입니다. 게임 폴더의 AI_TacticsMod\\시나리오에서 직접 지우세요.");
    if(!spoilt.empty())session::say(session::message+L" 앞의 파일 「"+spoilt+L"」은 내용이 깨져 새 파일로 저장했습니다. 깨진 파일은 그대로 두었습니다.");
    if(taken_in)session::say(session::message+L" 내 신무장·개성 "+std::to_wstring(taken_in)+L"건을 파일에 함께 담았습니다.");
    if(pictures)session::say(session::message+(art?L" 추가 그림 "+std::to_wstring(pictures)+L"장은 같은 이름의 .s14art 파일에 있습니다. 공유할 때 두 파일을 함께 주세요.":std::wstring(L" 추가 그림 일부를 찾지 못해 .s14art 파일에 모두 담지 못했습니다.")));
    if(const unsigned lost=sedit::untagged(s.edits.ops,sedit::NumberFace))session::say(session::message+L" 추가 그림 "+std::to_wstring(lost)+L"장은 파일이 모자라 담지 못했습니다. 신무장 그림은 대·중·소 세 장이 모두 있어야 합니다.");   // artmix1226
    session::quick_file.clear();
    if(marks::quick_map(session::file,3)==2){session::quick_file=session::file;session::say(session::message+L" 빠른 지도도 만들어 다음부터 빨리 열립니다.");}
    marks::sweep_quick();
}
static bool delete_scenario() {
    if(session::file.empty())return false;
    const std::wstring dir=share_folder(),trash=dir+L"\\삭제됨";CreateDirectoryW(trash.c_str(),nullptr);
    std::wstring target=trash+L"\\"+session::file;
    for(unsigned k=2;GetFileAttributesW(target.c_str())!=INVALID_FILE_ATTRIBUTES && k<1000;++k)target=trash+L"\\"+std::to_wstring(k)+L"_"+session::file;
    if(!MoveFileExW((dir+L"\\"+session::file).c_str(),target.c_str(),0)) {session::say(L"파일을 옮기지 못했습니다: "+session::file);return false;}
    share::move_art(dir+L"\\"+session::file,target);
    editor_log("scenario_editor_deleted",library::number_of(session::file),0);
    session::say(L"「"+session::title+L"」을 목록에서 지웠습니다 (파일은 시나리오\\삭제됨 폴더로 옮겼습니다).");
    if(edit::entry_file==session::file) {edit::entry_file.clear();edit::current.file.clear();}
    session::file.clear();
    library::scan();marks::sweep_quick();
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
namespace people {static bool traits_on,officers_on,texts_on;static bool hear(unsigned voice,unsigned own);}   // scenario_editor_people_hooks.inl: the panel makes new ones only while the hooks stand
#include "scenario_editor_tactic_art.inl"   // map1224-62
#include "scenario_editor_paste.inl"   // audit1226-31
namespace people {static void each_own_record(const std::function<void(const uint8_t *,size_t)> &f);}   // scenario_editor_people_hooks.inl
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
        const long long mine=next(sedit::FirstNumber,out,key);   // the folder: the game has no path for 155 and up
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
using DlcFn=int(__fastcall *)(int,int);static DlcFn next_dlc[11];
template<unsigned I> static int __fastcall hook_dlc(int id,int b) {return sedit::list_number_extra(static_cast<unsigned>(id))?0:next_dlc[I](id,b);}   // map1224-58: is this scenario a DLC's?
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
static bool plans_wait;   // map1224-21: a new game whose edits give or take 방책; done at its first strategy enter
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
#ifndef NO_RUNTIME_LOG
// map1224-24, once per start or load with such edits: a = rows asked | rows where the original's own count (22ECF0) is not ours or is more than seven << 16,
// b = the edited numbers of a 주의 | the ones the game does not have << 16.
static void tell_seats() {
    if(fixdefs::seats_told)return;
    fixdefs::seats_told=true;sedit::World w=game_world();unsigned rows=0,bad=0,defs=0,lost=0;
    if(GA(GA_22ECF0))for(unsigned f=1;f<=sedit::MaxForce;++f)if(sedit::force_alive(w,f) && sedit::force_principle(w,f))for(unsigned r=0;r<sedit::CouncilRows;++r) {
        const unsigned v=fn<unsigned(__fastcall *)(Obj,int)>(GA_22ECF0)(sedit::force_at(w,f),static_cast<int>(r));++rows;if(v>sedit::CouncilSeats || v!=sedit::council_room(w,f,r))++bad;
    }
    for(const sedit::Op &o:edit::current.ops)if(o.kind==sedit::OpKind::PrincipleDef) {++defs;if(sedit::read_principle(w,o.a,o.b)!=o.c)++lost;}
    editor_log("scenario_editor_seats",(rows&0xFFFFu)|(bad<<16),(defs&0xFFFFu)|(lost<<16));
}
#endif
// The original clears the 방책 of every force when the player has started (4C7E20 > 332D40 > 236F10, after the 세력선택 screen), so what the edits gave
// before is gone by now: once more at the first strategy enter. a = ops written | refused << 16.
static void give_plans() {
    if(!plans_wait)return;
    plans_wait=false;sedit::World w=game_world();unsigned n=0,no=0;
    for(const sedit::Op &o:edit::current.ops)if(sedit::plan_op(o)) {if(sedit::force_alive(w,o.a) && sedit::apply_structure_op(w,o))++n;else ++no;}
    editor_log("scenario_editor_plans",(n&0xFFFFu)|(no<<16),sedit::player_force(w));
}
// path 3 = 세력선택 enter (local379, before the player picks), 1 = strategy-phase enter, 2 = player-state enter (fallbacks). True when a
// force was made or ended (the order list is stale).
static bool replay(unsigned path) {   // game state thread, inside an original state enter
    if(ops.empty())return false;
    refresh_stat_cap();
    const bool guard=path!=3;   // decision D: before the 세력선택 screen no force is the player's yet (+0x3A holds no choice)
    std::vector<sedit::Op> list;list.swap(ops);
    sedit::World w=game_world();
    std::vector<uint8_t> held(sedit::MaxTreasure+1,0);for(unsigned t=1;t<=sedit::MaxTreasure;++t)if(uint8_t *o=sedit::treasure_at(w,t))held[t]=sedit::field<uint8_t>(o,sedit::off::TreasureState)==1;
    unsigned applied=0,refused=0,index=0,spared=0;bool owners=false,forces=false,first=true;
    for(const sedit::Op &o:list) {
        bool ok=false,keep=false;unsigned made=0;
        if(sedit::early_op(o.kind))continue;   // v6: applied before the rebuild (never deferred)
        if(guard && sedit::spares_player(w,o)) {keep=true;++spared;}   // local379 decision D: never end the player's own force
        else if(o.kind==sedit::OpKind::NewForce) {
            const bool editing=InterlockedCompareExchange(&session::requested,0,0)!=0;sedit::LateShot world;if(editing)world=sedit::late_shot(w);
            Obj f=call_new_force(o.a,o.b,o.c);ok=f!=nullptr;
            if(editing) {if(ok)sedit::late_newforce(w,std::move(world),first);else sedit::late_state().reset();first=false;}   // baseid-129
            made=f?force_number(w,f):0u;if(f)new_force_note(w,o,f,path);}
        else if(sedit::load_level(o))ok=fixdefs::write_op(w,o);
        else if(!sedit::map_level(o.kind))ok=sedit::apply_structure_op(w,o);
        if(ok) {++applied;owners=true;if(o.kind==sedit::OpKind::NewForce || sedit::ends_force(o))forces=true;} else if(!keep)++refused;
        // local378 diagnostic: one line per structural op. a = kind | spared << 6 | ok << 7 | index << 8 | new force number << 16 (local379: the
        // force table index, before the ruler's low byte), b = op a | op b << 16.
        if(sedit::structural_op(o.kind) && index<64)
            editor_log("scenario_editor_replay_op",(static_cast<unsigned>(o.kind)&63u)|(keep?0x40u:0u)|(ok?0x80u:0u)|(std::min(index,255u)<<8)|(made<<16)|((static_cast<unsigned>(o.kind)>>6)<<24),(o.a&0xFFFFu)|((o.b&0xFFFFu)<<16));
        ++index;
    }
    // baseid-95: the rebuild has listed the held treasures already (world+0x110); one that an edit hid leaves the list as the original takes it off (2C00D0)
    for(unsigned t=1;t<=sedit::MaxTreasure;++t)if(held[t])if(uint8_t *o=sedit::treasure_at(w,t))if(sedit::field<uint8_t>(o,sedit::off::TreasureState)!=1)fn<int(__fastcall *)(Obj,Obj)>(GA_32D3A0)(w.root,o);
    sedit::leave_the_dead(w,list);   // map1224-80
    sedit::settle_choices(w,edit::current.ops);   // baseid-130
    if(const unsigned n=sedit::order_given_traits(w,edit::current.ops))editor_log("scenario_editor_traits_order",n,path);   // edui1228-22
    if(sedit::has_council_ops(edit::current.ops))sedit::settle_council(w);   // map1224-21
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
static void fixdefs_note(uint8_t *owner,uint8_t *at,unsigned len,unsigned area) {fixdefs::note(owner,at,len,fixdefs::AreaPlain,area);}
#include "native_base_ext.inl"   // base number extension, stage 1 hooks (own Layout owner; no extension block yet = the original numbers)
#include "native_officer_room.inl"   // new1224-1: 1000 officers of the player's own (own Layout owner)
#ifndef NO_RUNTIME_LOG
static void troops_reset();
#endif
#include "scenario_editor_people_hooks.inl"   // te1223
#ifndef NO_RUNTIME_LOG
struct StartClock {   // map1223-80: where a new game's time goes (us since the step before; step 0 = the original function)
    LARGE_INTEGER last{},hz{};unsigned step=0;StartClock() {QueryPerformanceFrequency(&hz);QueryPerformanceCounter(&last);}
    void operator()() {LARGE_INTEGER now;QueryPerformanceCounter(&now);const unsigned us=hz.QuadPart?static_cast<unsigned>((now.QuadPart-last.QuadPart)*1000000/hz.QuadPart):0u;const unsigned n=step++;editor_log("scenario_editor_start_step",n,us);QueryPerformanceCounter(&last);}
};
#define START_STEP() start_clock()
#else
#define START_STEP() ((void)0)
#endif
// map1224-85: the game writes the number of a scenic into its cell and never takes one away (243370), so after a game of ours every cell gets the mark it should
// have. A process that edited nothing is left as it is; one where the editor was only opened may have moved some, and the new game after it marked them there.
static bool scenic_edited;
static void settle_scenic(bool edited) {
    scenic_edited=scenic_edited || edited || InterlockedCompareExchange(&session::requested,0,0)!=0;if(!scenic_edited)return;
    const unsigned n=sedit::scenic_marks(game_world());if(n)editor_log("scenario_editor_scenic_marks",n,edited?1u:0u);
}
static int __fastcall hook_new_game(uint8_t *ctx,int id,const char *path) {
    const Patient patient;
#ifndef NO_RUNTIME_LOG
    StartClock start_clock;
#endif
    int r=next_new_game(ctx,id,path);START_STEP();
    base_ext_hooks::log_calls(2);
    if(r<0)return r;
    EditGuard guard;
    edit::scenario=id;edit::entry_base=id;edit::entry_file.clear();deferred::ops.clear();deferred::turn_notes=3;deferred::ai_net=false;deferred::plans_wait=false;deferred::hire_skipped=0;
    ps_refresh=false;marks::reset_world();
    area_ext::reset();std::fill(sedit::walled_areas().begin(),sedit::walled_areas().end(),static_cast<uint16_t>(0));
#ifndef NO_RUNTIME_LOG
    troops_reset();
#endif
    const unsigned restored=fixdefs::restore();
    refresh_stat_cap();   // baseid-130: the first new game of a process cut every ability above 120
    verify::begin_game(game_world());   // v8 (dev builds): the switch, and the original common data before the first edit
    START_STEP();
    library::Slot slot;sedit::Scenario s;std::string text;
    if(library::lookup(static_cast<unsigned>(id),slot) && read_file(share_folder()+L"\\"+slot.file,text) && library::parsed(text,s)) {
        START_STEP();
        sedit::World w=game_world();std::vector<uint8_t *> index;index_world(w,index);
        const unsigned converted=sedit::convert_legacy(w,s.edits);
        if(InterlockedCompareExchange(&session::requested,0,0))origin::take(w);   // baseid-86: before the first edit
        std::vector<sedit::Drop> drops;const bool fitted=!s.rulers.empty();
        sedit::take_held(s.edits.ops);   // the lines of a save say nothing of a new game
        if(fitted) {s.edits.ops=sedit::fit_ops(w,sedit::fit_numbers(w,s.edits.ops),s.rulers,drops);s.rulers.clear();editor_log("scenario_editor_preset_fit",static_cast<unsigned>(s.edits.ops.size()),static_cast<unsigned>(drops.size()));}
        {   // te1223: the player's own new traits and officers keep their numbers. map1224-46: in an edit session too; there the next save writes the new ones
            sedit::Numbers moved;share::seat(s.edits.ops);people::place_numbers(s.edits.ops,moved);if(!InterlockedCompareExchange(&session::requested,0,0))sedit::keep_numbers(s.edits,moved);
        }
        extra_link::begin(s.edits.ops);   // traits1227: before an officer gets one
        START_STEP();
        area_ext::create(w,s.edits,true);base_ext_hooks::begin(w,s.edits,true);area_ext::note_moves(w,s.edits);
        START_STEP();
        const sedit::Split split=sedit::split_of(w,s.edits);   // before any edit: who is seated
        marks::quick_file=slot.file;marks::quick_how=2;marks::around=s.around;marks::picture=s.picture;
        std::vector<sedit::Op> not_done;sedit::Counts a=sedit::apply_structure(w,s.edits,split,&not_done);START_STEP();
        sedit::Counts m=marks::apply_map_marked(w,s.edits);
        START_STEP();
        base_ext_hooks::finish(w);START_STEP();
        const sedit::Counts d=fixdefs::apply(w,s.edits);START_STEP();
        for(size_t i=0;i<s.edits.ops.size();++i) {   // v6: treasure ops ran before the rebuild already (apply_structure)
            const sedit::Op &o=s.edits.ops[i];if(!split.later(o,i))continue;
            if(!sedit::map_level(o.kind) && !sedit::load_level(o))deferred::ops.push_back(o);
        }
        if(const unsigned n=sedit::order_given_traits(w,s.edits.ops,deferred::ops))editor_log("scenario_editor_traits_order",n,0);   // edui1228-22
        // v6: the scenario's own name (무장 설정 heading, 8 characters) and start year in CWorldData, before the rebuild reads it
        {
            std::string original;const unsigned original_year=read_original(s.base,original)?sedit::header_year(original):0u,original_month=original_year?sedit::header_month(original):0u;
            const unsigned done=sedit::patch_world_data(pointer(w.root,sedit::off::WorldData),s.name.empty()?slot.name:s.name,s.year,original_year,s.month,original_month,s.fact);
            editor_log("scenario_editor_world_data",done|(s.year<<8),original_year);
        }
        START_STEP();
        edit::reset_current(s.base);edit::current=s.edits;edit::current.base=s.base;edit::current.name=s.name.empty()?slot.name:s.name;edit::current.file=slot.file;
        edit::entry_base=s.base;edit::entry_file=slot.file;
        if(fitted && InterlockedCompareExchange(&session::requested,0,0)) {   // baseid-94: the editor shows what the preset could not bring
            for(size_t i=0;i<s.edits.ops.size();)if(std::any_of(not_done.begin(),not_done.end(),[&](const sedit::Op &o){const sedit::Op &q=s.edits.ops[i];return q.kind==o.kind && q.a==o.a && q.b==o.b && q.c==o.c;})) {drops.push_back(sedit::Drop{s.edits.ops[i],sedit::DropRefused});s.edits.ops.erase(s.edits.ops.begin()+static_cast<std::ptrdiff_t>(i));}else ++i;
            edit::current.ops=s.edits.ops;panel::note_fit(w,edit::current.name,s.edits.ops,drops);
        }
        editor_log("scenario_editor_new_game_applied",static_cast<unsigned>(id)|(static_cast<unsigned>(s.base)<<16),(a.applied|(a.refused<<8))|((m.applied&0xFFFF)<<16));
        if(a.refused || m.refused || d.refused || !deferred::ops.empty())
            editor_log("scenario_editor_new_game_refused",a.refused|(static_cast<unsigned>(deferred::ops.size())<<16),m.refused|(d.refused<<16));
        if(converted || d.applied)editor_log("scenario_editor_new_game_v5",converted,d.applied);
        verify::expect_start(slot.file,s.edits);
        expect_lines(sedit::moves_cells(s.edits));   // v8: white lines from the edited areas at the first player screen
#ifndef NO_RUNTIME_LOG
        models::moved_pending=true;   // baseid-26 diagnosis
#endif
        ps_refresh=true;   // local379: the 세력선택 map shows the edits
        deferred::plans_wait=sedit::has_plan_ops(s.edits.ops);
        deferred::ai_net=!deferred::ops.empty();   // local380: AI registration net at the first strategy enter
        colors_pending=has_color_ops(s.edits);gate_check_stage=1;   // v9: at the first player screen (after the deferred replay)
    } else {
        if(InterlockedCompareExchange(&session::requested,0,0)) {sedit::World w=game_world();std::vector<uint8_t *> index;index_world(w,index);origin::take(w);}
        expect_lines(false);edit::reset_current(id);common_forms::apply(game_world(),1,common_forms::original_scenario(id));verify::expect_restore();colors_pending=false;gate_check_stage=0;}
    settle_scenic(library::lookup(static_cast<unsigned>(id),slot));
    {const unsigned fixed=sedit::fit_all_formations(game_world());if(fixed)editor_log("scenario_editor_formation_fit",fixed,0);}   // local402
    // stage 1: the direct entry makes the world before it says 2 (baseid-50: with ==2 alone nothing was ever held)
    if(InterlockedCompareExchange(&session::requested,0,0) && InterlockedCompareExchange(&session::stage,0,0)>=1) {base_ext_hooks::hold_tables(game_world(),true);base_ext_hooks::kept_blocks::hold(true);base_ext_hooks::effect_list::install();}   // baseid-43, 48
    if(restored)editor_log("scenario_editor_defs_restored",restored,0);
    START_STEP();
    return r;
}
static std::string context_path(uint8_t *ctx) {return editor_mark::context_path(ctx);}
static std::wstring marker_path(const std::string &save) {return data_folder(L"saves")+L"\\"+editor_mark::file_name(save);}
// s68 (refactor1214-46): the scenario file a save was made from - by the file name in its marker, or for a marker from before that line by
// the name and the original scenario together, when exactly one file has both (also when the named file is gone: renamed outside the game).
// 0 found, 1 the named file is gone and no other fits, 2 it is another scenario now, 3 no file or several with that name, 4 an old-format
// file (slot ids: the world it was made on is needed).
static unsigned scenario_of(const sedit::EditSet &mark,std::wstring &file,sedit::Scenario &out) {
    std::string text;
    if(!mark.file.empty() && mark.file.find_first_of(L"\\/:")==std::wstring::npos && read_file(share_folder()+L"\\"+mark.file,text) && library::parsed(text,out)) {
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
        if((fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) || !read_file(share_folder()+L"\\"+fd.cFileName,text) || !library::parsed(text,s))continue;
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
    share::seat(s.edits.ops);
    const sedit::Followed r=sedit::follow_scenario(w,mark,s.edits);
    mark.file=file;mark.name=s.name.empty()?mark.name:s.name;
    // army = officer values written | refused << 16, value = trait and treasure values written | refused << 16; _common: edits of the common data that differ
    editor_log("scenario_editor_followed",std::min(r.officers.applied,0xFFFFu)|(std::min(r.officers.refused,0xFFFFu)<<16),std::min(r.things.applied,0xFFFFu)|(std::min(r.things.refused,0xFFFFu)<<16));
    if(r.common || !r.ground)editor_log("scenario_editor_followed_common",r.common,r.ground?0u:1u);   // value 1: the scenario's places were laid out anew, the save keeps its own names and neighbours
    if(r.made || r.no_place)editor_log("scenario_editor_followed_new",r.made,r.no_place);   // te1223
}
#include "scenario_editor_small_map.inl"
static int __fastcall hook_load(uint8_t *ctx,int slot,const char *path) {
    const Patient patient;int r=next_load(ctx,slot,path);
    base_ext_hooks::log_calls(3);
    if(r<0)return r;
    EditGuard guard;
    sedit::World w=game_world();
    edit::scenario=w.root?static_cast<int>(*reinterpret_cast<uint32_t *>(w.root+sedit::off::ScenarioId)):-1;
    area_ext::reset();std::fill(sedit::walled_areas().begin(),sedit::walled_areas().end(),static_cast<uint16_t>(0));
#ifndef NO_RUNTIME_LOG
    troops_reset();
#endif
    deferred::ops.clear();deferred::ai_net=deferred::plans_wait=false;marks::reset_world();   // a save holds the structure (and the scenario-copy trait definitions) already
    const unsigned restored=fixdefs::restore();
    verify::begin_game(w);
    std::string save=context_path(ctx),text;sedit::EditSet set;
    if(!save.empty() && read_file(marker_path(save),text) && sedit::parse(text,set)) {
        std::vector<uint8_t *> index;index_world(w,index);
        const unsigned converted=sedit::convert_legacy(w,set);
        if(const unsigned n=sedit::settle_homes(w,set.ops))editor_log("scenario_editor_base_void_homes",n,0);   // baseid-38: before anything asks whose an area is
        area_ext::create(w,set,false);base_ext_hooks::begin(w,set,false);area_ext::note_moves(w,set);
        share::seat_save(w,set);   // map1224-45
        const std::vector<sedit::Op> held=sedit::take_held(set.ops),was=set.ops;
        extra_link::come_back(w,set.ops,held);   // traits1227: who had which, by the edits of the save
        follow_scenario(w,set);   // s68: before the original rebuild, like the officer ops of a new game; the save file itself is not touched
        models::names_pending=models::has_names(set);   // baseid-24: names written after the labels were made
#ifndef NO_RUNTIME_LOG
        models::moved_pending=true;
#endif
        w.kept=true;   // baseid-95: what the game has changed since stays
        sedit::keep_letter_owners(set.ops,was);sedit::drop_reborn(set.ops);   // ships1226 계승: the save knows the ruler of now and which numbers are another force's
        marks::quick_file=set.file;marks::quick_how=set.file.empty()?0u:1u;
        sedit::Counts m=marks::apply_map_marked(w,set);
        base_ext_hooks::finish(w);
        extra_link::begin(set.ops);sedit::refresh_extras(w);   // traits1227: with what the scenario has changed since
        const sedit::Counts d=fixdefs::apply(w,set);
        if(const unsigned n=sedit::fit_new_names(w,set.ops))editor_log("scenario_editor_new_names_fit",n,0);
        if(!sedit::ships_are_plain(set.ops))if(const unsigned n=sedit::settle_ships(w,[](uint8_t *army){return ships::army_force(army);},[&](uint8_t *army,unsigned place){return ships::army_form(w,army,place);}))editor_log("scenario_editor_ships_settled",n,0);   // ships1226-24: a save from before
        sedit::drop_unit_ships(set.ops);
        flags::bind(w);
        edit::reset_current(set.base);edit::current=set;
        editor_log("scenario_editor_save_applied",m.applied|(d.applied<<16),m.refused|(d.refused<<16));
        if(converted)editor_log("scenario_editor_save_converted",converted,0);
        verify::expect_load(set);
        expect_lines(sedit::moves_cells(set));
        gate_caps_check(set,2);   // v9: right after the load, and once more at the first player screen
        colors_pending=has_color_ops(set);gate_check_stage=3;
        extra_link::armies(w);   // traits1227: last, and before the original sums up what the troops have
    } else {expect_lines(false);edit::reset_current(edit::scenario);common_forms::apply(w,2,common_forms::original_scenario(edit::scenario) && common_forms::original_save(save));verify::expect_restore();colors_pending=false;gate_check_stage=0;}
    settle_scenic(!edit::current.ops.empty());
    {const unsigned fixed=sedit::fit_all_formations(w);if(fixed)editor_log("scenario_editor_formation_fit",fixed,1);}   // local402: saves from before
    if(restored)editor_log("scenario_editor_defs_restored",restored,1);
    return r;
}
static int __fastcall hook_save(uint8_t *ctx,int slot,const char *path) {
    const long long before=small_map::now_seconds();
    sedit::EditSet mark;
    {EditGuard guard;mark=edit::current;flags::follow(game_world(),mark.ops);sedit::drop_unit_ships(mark.ops);if(sedit::form_rules().on)mark.ops.push_back(sedit::plain_ships_mark());const std::vector<sedit::Op> held=extra_link::lines(game_world(),mark.ops);mark.ops.insert(mark.ops.end(),held.begin(),held.end());}   // ships1226-24: the troops have the original's numbers, always
    int r=next_save(ctx,slot,path);
    base_ext_hooks::log_calls(4);
    std::string save=context_path(ctx);
    if(r>=0 && !save.empty()) {
        EditGuard guard;
        std::wstring marker=marker_path(save);
        base_ext_hooks::keep_state(mark);
        if(edit::dirty) {mark.file.clear();mark.name.clear();}   // s68: edits the scenario file does not have: this save must not go back to the file's values
        if(!mark.ops.empty() || !mark.file.empty())write_file(marker,sedit::serialize(mark));   // s68: a scenario file without edits yet too (its later edits follow)
        else DeleteFileW(marker.c_str());
        small_map::keep(marker,before);   // map1223-62
    }
    return r;
}
static void drop_request(unsigned reason) {
    if(InterlockedExchange(&session::requested,0))editor_log("scenario_editor_request_dropped",reason,static_cast<unsigned>(InterlockedCompareExchange(&session::stage,0,0)));
    InterlockedExchange(&session::stage,0);
}
// Scenario list enter (CScenarioSelectState 13E8588 slot +0x08 = 506AE0): the list the title row opened right after its request starts
// the chain; any other list (a normal 새로시작 later) drops a left-over request.
// audit1226-2: the editor alone. Four things of its screen need other DLLs of ours: the line of the start menu and the ground picture
// (SAN14_Convenience.dll), abilities up to 200 and the nine traits (our code since edui1228-16, run by the same DLL). A DLL that is gone (cut by a virus scanner, a hand copy)
// left the editor half alive without a word. The list of scenarios opens after every DLL is up, with or without the line of the start menu.
namespace alone {
static volatile LONG asked,said;   // asked: the start menu's line has asked whether the editor is ready
static unsigned missing() {
    return (InterlockedCompareExchange(&asked,0,0)?0u:1u)|(marks::terrain_table()?0u:2u)|(sedit::live_stat_cap()>=sedit::StatCapWide?0u:4u)|(posts::slot_limit()>=posts::kSlots?0u:8u);
}
static void look() {
    if(InterlockedExchange(&said,1))return;
    refresh_stat_cap();
    if(const unsigned out=missing())fail_note::add("editor.alone","menu=%u ground=%u cap=%u traits=%u",out&1?0u:1u,out&2?0u:1u,out&4?0u:1u,out&8?0u:1u);
}
}
static void *__fastcall hook_list_enter(Obj state,void *a,void *b,void *c) {
#ifndef SEDIT_HARNESS
    alone::look();
#endif
    if(InterlockedCompareExchange(&session::requested,0,0)) {
        const ULONGLONG age=now_ms()-static_cast<ULONGLONG>(InterlockedCompareExchange64(&session::requested_at,0,0));
        if(InterlockedCompareExchange(&session::stage,0,0)==0 && age<5000) {
            chain::reset();
            InterlockedExchange(&session::stage,1);
            editor_log("scenario_editor_chain",1,static_cast<unsigned>(age));
        } else drop_request(1);
    }
    if(years::read()) {years::clear();editor_log("scenario_editor_year_add",0,1);}   // map1224-16: no game is on at the list, its years are the originals'
    return next_list_enter(state,a,b,c);
}
// 무장설정 (CNewPersonManageState 50D050): footer action = bar (+0x470) +0x190, 8 = 결정 (case 8: result 0x7FFFFFFD, pop).
// map1223-62 (user 2026-12-23 「시나리오 시작할때 그 군주고르는 화면이나 작은 중국지도? 그것도 프리셋 지도에 맞게 수정되어야해」): the two screens before
// a game show the map too, so the cells its load hook changed are drawn there, not first in the player's turn. Without edits there is nothing to do.
static void ground_before_game() {EditGuard guard;marks::flush();}
static void __fastcall hook_np_update(Obj state,void *a,void *b,void *c) {
    if(chain::ready(chain::NewPerson,state))if(Obj bar=pointer(state,0x470)) {dword(bar,0x190)=8;chain::done(chain::NewPerson,0);}
    next_np_update(state,a,b,c);ground_before_game();
}
// CNewItemManageState 60E7A0: footer action = bar (+0x470) +0x190, 3 = 결정 (622C20, result 0x7FFFFFFD, pop).
static void __fastcall hook_ni_update(Obj state,void *a,void *b,void *c) {
    if(chain::ready(chain::NewItem,state))if(Obj bar=pointer(state,0x470)) {dword(bar,0x190)=3;chain::done(chain::NewItem,0);}
    next_ni_update(state,a,b,c);
}
// 세력선택 (CPersonSelectState 50D790): the footer click handler 535D90 (slot +0x70) with bar (+0x4E0) +0x80 = 2 (결정) copies the chosen
// force +0x490 to title +0x4A0 (521A10 then takes its ruler) and pops with 0x7FFFFFFD; replayed the way the footer functor calls it.
static void __fastcall hook_ps_update(Obj state,void *a,void *b,void *c) {
    next_ps_update(state,a,b,c);ground_before_game();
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
    session::intro_edited=false;session::edit_intro.clear();session::year=session::month=session::base_month=0;session::fact=-1;
    session::base_intro.clear();session::base_year=0;session::base_fact=-1;
    for(unsigned i=0;i<sedit::HeaderFaces;++i) {session::faces[i]=-1;session::base_faces[i]=sedit::FaceNone;}   // local403
    std::string bytes;
    if(session::base>=1 && read_original(session::base,bytes)) {session::base_intro=sedit::header_intro(bytes);session::base_year=sedit::header_year(bytes);session::base_month=sedit::header_month(bytes);session::base_fact=sedit::header_fact(bytes);
        for(unsigned i=0;i<sedit::HeaderFaces;++i)session::base_faces[i]=sedit::header_face(bytes,i);}
    std::string text;sedit::Scenario s;
    if(!session::file.empty() && read_file(share_folder()+L"\\"+session::file,text) && library::parsed(text,s)) {
        if(!s.intro.empty())session::base_intro=s.intro;
        session::year=s.year;session::month=s.month;session::fact=s.fact;
        share::seat(s.edits.ops,s.faces,s.face_tags);for(unsigned i=0;i<sedit::HeaderFaces;++i)session::faces[i]=s.faces[i];   // local403
    }
}
#ifndef NO_RUNTIME_LOG
// What every page that leans on a hook or on a table of the game has got, once per edit session: a page must not find out only when it is
// opened that it has no ground to stand on (baseid-122). a = which, b = 1 connected, 0 refused, 2 connects when its page is opened.
// 1 진형 상한, 2 규모별 상한, 3 관직·명품 개성, 4 교역 특전, 5 세력 색, 6 새 성·관문, 7 세력 선택 건너뛰기, 8 시작 메뉴 줄, 9 땅 그림, 10 능력치 200,
// 11 개성 9칸 (docs/SCENARIO_EDITOR_WIRING.md 2).
namespace direct {static bool hooked();}
static void log_links() {
    const auto note=[](unsigned which,unsigned state) {editor_log("scenario_editor_link",which,state);};
    note(1,caps::raised()?1u:0u);note(2,limits::hooked()?1u:limits::refused()?0u:2u);note(3,posts::hooked()?1u:0u);note(4,perks::available()?1u:0u);
    note(5,palette::available()?1u:0u);note(6,base_ext_hooks::ready() && base_ext_hooks::wide_ready()?1u:0u);note(7,direct::hooked()?1u:0u);
    const unsigned out=alone::missing();for(unsigned i=0;i<4;++i)note(8+i,out&(1u<<i)?0u:1u);   // what other DLLs of ours bring
}
#endif
// te1221-9 (user 2026-12-21 「시나리오에디터 시작할때 이벤트 음악이 계속틀어져있네 … 음악도 스킵됐으면 좋겠어」): the editor opens on the
// scenario's event music, which keeps playing. The game puts the map music back when an event ends (44DEE0 case 1:
// 405A40(DAT_27D5718, 4048E0(DAT_27D5718), 1, x, x), x a float 0): the music manager 27D5718, the kind 4048E0 picks for the month,
// fade 1. The editor does the same once at the start. 405A40's 4th argument is a float (xmm3) and the 5th a 4-byte value, so the call
// goes through a varargs pointer: the double 0.0 lands in xmm3 and r9 at once (both 0), the int 0 on the stack.
static void map_music() {
    if(!image || !GA(GA_27D5718) || !GA(GA_4048E0) || !GA(GA_405A40))return;
    Obj mgr=pointer(image,GA(GA_27D5718));if(!mgr)return;
    const int kind=fn<int(__fastcall *)(Obj)>(GA_4048E0)(mgr);
    fn<void(*)(Obj,...)>(GA_405A40)(mgr,kind,1,0.0,0);
    editor_log("scenario_editor_music",static_cast<unsigned>(kind),0);
}
static void session_begin(Obj state) {
    session::state=state;refresh_stat_cap();
    session::scenario=edit::scenario;session::base=edit::entry_base;session::file=edit::entry_file;
    session::blocked=false;   // map1224-61 (user 「그냥 풀어~」): 영웅집결·영웅난무·영걸집결 (8·25·63) are edited like the others
    session::title=edit::current.name;session::message.clear();session::name_edited=false;session::edit_name.clear();
    load_scenario_info();
    edit::undo.clear();edit::stroke_open=false;edit::dirty=0;
    held_turns=held_commands=0;
    panel::reset();
    if(!session::blocked)panel::home_first();   // edui1227
    if(!session::blocked)panel::note_fit_shown();   // baseid-94
    if(!session::blocked)map_music();   // te1221-9
#ifndef NO_RUNTIME_LOG
    log_links();
#endif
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
// An original scenario after a game with moved cells: only the white lines are made again for these two screens.
static void ps_lines() {
    if(ps_refresh || !recolor_pending || !scene())return;
    __try {recolor_areas();} __except(EXCEPTION_EXECUTE_HANDLER) {editor_log("scenario_editor_ps_fault",GetExceptionCode(),2u<<16);}
}
static void ps_prepare() {
    {EditGuard guard;ps_lines();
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
}
static void *__fastcall hook_ps_enter(Obj state,void *a,void *b,void *c) {
    ps_prepare();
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
    {EditGuard guard;ps_lines();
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
     if(scene())deferred::give_plans();
#ifndef NO_RUNTIME_LOG
    if(scene())deferred::tell_seats();
#endif
     if(deferred::ops.empty())deferred::run_ai_net();   // local380: after the new force exists (path 3 or 1)
    }
    if(rebuild)fn<bool(__fastcall *)()>(GA_28CBE0)();
    void *r=next_st_enter(state,a,b,c);
    {EditGuard guard;deferred::turn_note(state,path|(rebuild?4u:0u));}
    return r;
}
#ifndef NO_RUNTIME_LOG
// baseid-29: every new gate keeps one of the 500 troop numbers, so the log keeps the most troops a game had on the map at once (asked at every
// player screen; a line when the number grows past the last line by five, and the first one of a game). army = troops, value = most so far |
// new gates << 16.
namespace troops {
static unsigned most,written;static bool first=true;
static void reset() {most=written=0;first=true;}
static void count() {
    const sedit::World w=game_world();if(!w.root)return;
    unsigned n=0;for(unsigned i=1;i<=500;++i)if(sedit::entry(w,sedit::off::ArmyTable,i))++n;
    if(n>most)most=n;
    if(!first && most<written+5)return;
    first=false;written=most;
    editor_log("scenario_editor_troops_most",n,most|(base_ext_hooks::new_gates()<<16));
}
}
// baseid-96 (user 2026-12-19 「내가 데모 돌렸을때 최소한의 데모플레이로 이상을 감지할 수 있으면 좋아」): who points at whom in an edited game, at the start and at
// every 순 (sedit::audit::Follow; base_ext_hooks::watch asks at the first step of a day, so a demo does it too). Reads only.
namespace game_audit {
static sedit::audit::Follow follow;
static void reset() {follow.reset();}
static void each_day(const sedit::World &w,int day) {
    if(edit::current.ops.empty() || !follow.due(day))return;
    const ULONGLONG at=now_ms();
    const bool first=follow.last<0 || day<follow.last;
    if(first)editor_log("scenario_editor_audit_start",static_cast<unsigned>(edit::current.ops.size()),static_cast<unsigned>(edit::current.base));
    follow.look(w,day,[](unsigned e,unsigned a,unsigned b) {editor_log(sedit::audit::event_name(e),a,b);});
    if(first)editor_log("scenario_editor_audit_ms",static_cast<unsigned>(now_ms()-at),0);
}
}
static void troops_reset() {
    troops::reset();game_audit::reset();
#ifndef SEDIT_HARNESS
    ships::look_loads();
#endif
}
#endif
// ---- baseid-92 (user 2026-12-19 「전체적인 시간은 거의 그대로인 느낌」): the story of the start (CEventPlaybackState, update 83CE10) and the adviser's first
// words (CStrategyFirstExplainTalkState, update 423D60) stand between the game start and the map. Every talk, wait, picture and film of both asks
// 335110 first, which is 442170(CGameState) == 1, the mode without talks, and goes on at once then; the events' effects run in 83CE10 either way
// (3D8260). So while an edit session starts, 442170 says 1 as long as one of the two states stands. 442170 is 7 bytes and 335110 its one caller.
namespace quick_start {
static const char *const SkipOwner="scenario_editor_quick_start";
static volatile LONG skipped;
static int handle;
static int __fastcall hook_mode(Obj game) {
    const int mode=static_cast<int>(dword(game,0x474));   // all of the original
    if(mode==1 || !InterlockedCompareExchange(&session::requested,0,0) || InterlockedCompareExchange(&session::stage,0,0)!=2)return mode;
    const Obj states=fn<Obj(__fastcall *)()>(GA_11040)();
    for(const char *name:{"CEventPlaybackState","CStrategyFirstExplainTalkState"})
        if(fn<Obj(__fastcall *)(Obj,const char *)>(GA_572490)(states,name)) {InterlockedIncrement(&skipped);return 1;}
    return mode;
}
static void install() {
#ifndef SEDIT_HARNESS
    static const uint8_t whole[7]={0x8B,0x81,0x74,0x04,0x00,0x00,0xC3};
    const unsigned at=GA(GA_442170);if(!layout || !at || memcmp(image+at,whole,7)) {editor_log("scenario_editor_quick_start",0,at);return;}
    Obj relay=posts::allocate_near();if(!relay)return;
    posts::absolute_jump(relay,reinterpret_cast<void *>(&hook_mode));
    DWORD old=0;VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old);FlushInstructionCache(GetCurrentProcess(),relay,4096);
    handle=layout->hook_block(SkipOwner,at,whole,7,relay,LAYOUT_ALL_OR_NONE);
    editor_log("scenario_editor_quick_start",handle>0?1u:0u,at);
#endif
}
#ifndef NO_RUNTIME_LOG
// a = ms from 「시나리오 편집」 to the map, b = talks and waits left out
static void note() {editor_log("scenario_editor_start_ms",static_cast<unsigned>(now_ms()-static_cast<ULONGLONG>(InterlockedCompareExchange64(&session::requested_at,0,0))),static_cast<unsigned>(InterlockedExchange(&skipped,0)));}
#endif
}
// Player state enter (CUserStrategyState 44C340): the first one after a passed chain hosts the session (a save load never gets stage 2).
static void *__fastcall hook_us_enter(Obj state,void *a,void *b,void *c) {
    void *r=next_us_enter(state,a,b,c);
    {EditGuard guard;deferred::replay(2);policies::refresh();if(recolor_pending)recolor_areas();
     flags::bind(game_world());   // ships1226 계승
     if(colors_pending)refresh_colors();   // v9
     if(models::names_pending) {models::names_pending=false;models::labels_all();}
#ifndef NO_RUNTIME_LOG
     if(models::moved_pending) {models::moved_pending=false;models::log_moved(game_world(),edit::current);}
     area_ext::log_state();base_ext_hooks::log_bases();base_ext_hooks::log_models();troops::count();
#endif
     if(gate_check_stage) {gate_caps_check(edit::current,gate_check_stage);gate_check_stage=0;}
     verify::run_pending();verify::integrity_check();}   // v4: once per new game of an edited entry (local379: only when the strategy enter could not run them); v8 checks (dev builds)
    if(InterlockedCompareExchange(&session::requested,0,0) && InterlockedCompareExchange(&session::stage,0,0)==2) {
        InterlockedExchange(&session::requested,0);InterlockedExchange(&session::stage,0);
        EditGuard guard;session_begin(state);
#ifndef NO_RUNTIME_LOG
        quick_start::note();
#endif
    }
    return r;
}
static void __fastcall hook_us_update(Obj state,void *a,void *b,void *c) {
    const bool mine=session::state && state==session::state;policies::refresh();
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
    fixdefs::watch_locked();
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
// ---- baseid-40: from the scenario list to the map without the setup screens (user 2026-12-18 「만들어 줘」). The original title handlers run
// as they are; only the opening of a screen is left out, and what its 결정 does is done here with the original's own functions:
//   list result 533AF0 (through its functor slot 13F8780 -> 563E90) -> 50FC50: the question 4EEBB0 "are there custom officers / forces to show"
//   (call 50FCD5) is answered no, which is the original's own path without 무장설정 -> 533D80 -> 533B70, whose push of 세력선택 4677A0
//   (call 533D69) is replaced by go(): the deferred NewForce ops (ps_prepare, as the 세력선택 enter), the force, 521A10 + 523A30 + 615FA0(0)
//   (530830), the settings of 통상 모드 (609830, 644070), 629F40 (설정확인 결정) and, after the list handler, the fade and 530600 = 522AE0.
// 새 아이템 (custom items waiting) still opens and is passed by the chain: its 결정 places the items. An own hook owner: when one of the three
// hooks is refused, or there is no force / scene, the original screens open and the chain above passes them as before.
namespace direct {
static const char *const DirectOwner="scenario_editor_direct";
using ResultFn=void(__fastcall *)(Obj,Obj *);
using AskFn=unsigned long long(__fastcall *)(Obj);
using PushFn=void(__fastcall *)(Obj,const char *,Obj,Obj);
static ResultFn next_result;
static AskFn next_ask;
static PushFn next_push;
static int handles[3];
static start_model::Flow flow;
static Obj title;
static bool hooked() {
    for(int h:handles) {if(h<=0)return false;const int s=layout->hook_state(h);if(s!=LAYOUT_STATE_INSTALLED && s!=LAYOUT_STATE_CHAINED)return false;}
    return true;
}
static bool wanted() {
    return InterlockedCompareExchange(&session::requested,0,0) && InterlockedCompareExchange(&session::stage,0,0)==1 && hooked();
}
static void start() {
    Obj t=title;title=nullptr;
    if(!t)return;
    InterlockedExchange(&session::stage,2);
    fn<void(__fastcall *)(Obj,int,int)>(GA_89E010)(fn<Obj(__fastcall *)()>(GA_11310)(),0,1);   // 설정확인 fades for 1 s first; 1 ms as the title's own (50DEC0 case 6)
    alignas(8) uint8_t result[16]{};
    dword(result,8)=0x7FFFFFFDu;
    fn<void(__fastcall *)(Obj,Obj)>(GA_530600)(t,result);
    dword(t,0x600)=0;   // no opening movie (530C80 starts the game this way too)
    editor_log("scenario_editor_direct",2,dword(t,0x470));
}
static bool go(Obj t) {   // false: nothing changed but the deferred ops, the original 세력선택 opens
    unsigned id=0;
    if(!scene())return false;
    ps_prepare();
    Obj force=chain::first_force(id);
    Obj scenario=pointer(game_world().root,0x871E8);
    if(!force || !scenario)return false;
    *reinterpret_cast<Obj *>(t+0x4A0)=force;
    if(!(fn<unsigned long long(__fastcall *)(Obj)>(GA_521A10)(t)&0xFFFFFFFFu))return false;
    fn<void(__fastcall *)(Obj)>(GA_523A30)(t);
    fn<void(__fastcall *)(Obj)>(GA_615FA0)(nullptr);
    alignas(16) uint8_t settings[start_model::SettingsSize]{};
    fn<Obj(__fastcall *)(Obj,Obj)>(GA_3E6CC0)(settings,fn<Obj(__fastcall *)()>(GA_3EC1A0)()+8);
    start_model::scenario_settings(settings,*reinterpret_cast<int *>(scenario+0x50),*reinterpret_cast<int *>(scenario+0x44),
                                   *reinterpret_cast<int *>(scenario+0x48),dword(scenario,0x16A8));
    for(int dlc:{2,5}) {
        unsigned on=1;
        if(!fn<int(__fastcall *)(int,unsigned *)>(GA_3712D0)(dlc,&on) || !on)fn<void(__fastcall *)(Obj,int)>(GA_3ED440)(settings,dlc);
    }
    fn<void(__fastcall *)(Obj,Obj)>(GA_629F40)(t,settings);
    title=t;
    editor_log("scenario_editor_direct",1,id);
    return true;
}
static void __fastcall hook_result(Obj functor,Obj *state) {
    if(!wanted()) {next_result(functor,state);return;}
    flow.list_begin();title=nullptr;
    next_result(functor,state);
    if(flow.list_end())start();
}
static unsigned long long __fastcall hook_ask(Obj t) {return flow.in_list && wanted()?0:next_ask(t);}
// args: int scenario row, pointer to the title's chosen force (title + 0x4A0), object of title + 0x518. The functor is a stack object that
// holds the title only, so leaving the push out leaves nothing behind.
static void __fastcall hook_push(Obj manager,const char *name,Obj args,Obj functor) {
    if(wanted())if(Obj chosen=pointer(args,8))if(go(chosen-0x4A0)) {if(flow.ready())start();return;}
    next_push(manager,name,args,functor);
}
static void install() {
    const unsigned ids[]={GA_13F8780,GA_563E90,GA_50FCD5,GA_4EEBB0,GA_533D69,GA_4677A0,GA_521A10,GA_523A30,GA_615FA0,GA_3EC1A0,GA_3E6CC0,GA_3ED440,GA_3712D0,
        GA_629F40,GA_11310,GA_89E010,GA_530600};
    for(unsigned id:ids)if(!GA(id)) {editor_log("scenario_editor_direct_unresolved",id,0);return;}
    const uint32_t flags=LAYOUT_CHAIN_OK|LAYOUT_ALL_OR_NONE;
    next_result=fn<ResultFn>(GA_563E90);next_ask=fn<AskFn>(GA_4EEBB0);next_push=fn<PushFn>(GA_4677A0);
    handles[0]=layout->hook_vtable(DirectOwner,GA(GA_13F8780),GA(GA_563E90),reinterpret_cast<void *>(&hook_result),reinterpret_cast<void **>(&next_result),flags);
    handles[1]=layout->hook_call(DirectOwner,GA(GA_50FCD5),GA(GA_4EEBB0),reinterpret_cast<void *>(&hook_ask),reinterpret_cast<void **>(&next_ask),flags);
    handles[2]=layout->hook_call(DirectOwner,GA(GA_533D69),GA(GA_4677A0),reinterpret_cast<void *>(&hook_push),reinterpret_cast<void **>(&next_push),flags);
    editor_log("scenario_editor_direct_init",(handles[0]>0?1u:0u)|(handles[1]>0?2u:0u)|(handles[2]>0?4u:0u),0);
}
}
// ---- initialization (called by the loader after SAN14LayoutInitialize)
// vtable rows: site = vtable (or slot) address id, offset = slot offset from it.
struct HookRow {const char *name;bool vtable;unsigned site,offset,target;void *fn;void **next;int handle;};
// audit1226-13 (S1): three owners. LAYOUT_ALL_OR_NONE takes a whole owner back, so another mod on one screen slot must not take the load and the
// save of an edited scenario with it (the editor's file beside the save would not be written). SAN14EditorInitialize registers them.
static const char *const PlayOwner="scenario_editor_play",*const HireOwner="scenario_editor_hire";
static HookRow play_rows[]={   // a game on an edited scenario: start, load, save
    {"path_list",false,GA_32F795,0,GA_32F4D0,reinterpret_cast<void *>(&hook_path_list),reinterpret_cast<void **>(&next_path_list),0},
    {"path_load",false,GA_33843C,0,GA_32F4D0,reinterpret_cast<void *>(&hook_path_load),reinterpret_cast<void **>(&next_path_load),0},
    {"new_game",false,GA_3387D1,0,GA_338390,reinterpret_cast<void *>(&hook_new_game),reinterpret_cast<void **>(&next_new_game),0},
    {"load",false,GA_32BC37,0,GA_337D00,reinterpret_cast<void *>(&hook_load),reinterpret_cast<void **>(&next_load),0},
    {"save",false,GA_32BE56,0,GA_337FE0,reinterpret_cast<void *>(&hook_save),reinterpret_cast<void **>(&next_save),0},
};
static HookRow hire_rows[]={
    {"hire",false,GA_2DAB40,0,GA_335C20,reinterpret_cast<void *>(&hook_hire),reinterpret_cast<void **>(&next_hire),0},   // local380
};
static HookRow hook_rows[]={     // the title row and the edit screen
    {"dlc_0",false,GA_334A1B,0,GA_371070,reinterpret_cast<void *>(&hook_dlc<0>),reinterpret_cast<void **>(&next_dlc[0]),0},
    {"dlc_1",false,GA_371A4E,0,GA_371070,reinterpret_cast<void *>(&hook_dlc<1>),reinterpret_cast<void **>(&next_dlc[1]),0},
    {"dlc_2",false,GA_4DE5DC,0,GA_371070,reinterpret_cast<void *>(&hook_dlc<2>),reinterpret_cast<void **>(&next_dlc[2]),0},
    {"dlc_3",false,GA_4E2508,0,GA_371070,reinterpret_cast<void *>(&hook_dlc<3>),reinterpret_cast<void **>(&next_dlc[3]),0},
    {"dlc_4",false,GA_52473C,0,GA_371070,reinterpret_cast<void *>(&hook_dlc<4>),reinterpret_cast<void **>(&next_dlc[4]),0},
    {"dlc_5",false,GA_524AA2,0,GA_371070,reinterpret_cast<void *>(&hook_dlc<5>),reinterpret_cast<void **>(&next_dlc[5]),0},
    {"dlc_6",false,GA_569571,0,GA_371070,reinterpret_cast<void *>(&hook_dlc<6>),reinterpret_cast<void **>(&next_dlc[6]),0},
    {"dlc_7",false,GA_569585,0,GA_371070,reinterpret_cast<void *>(&hook_dlc<7>),reinterpret_cast<void **>(&next_dlc[7]),0},
    {"dlc_8",false,GA_5B48B0,0,GA_371070,reinterpret_cast<void *>(&hook_dlc<8>),reinterpret_cast<void **>(&next_dlc[8]),0},
    {"dlc_9",false,GA_5D7520,0,GA_371070,reinterpret_cast<void *>(&hook_dlc<9>),reinterpret_cast<void **>(&next_dlc[9]),0},
    {"dlc_10",false,GA_5F1F0C,0,GA_371070,reinterpret_cast<void *>(&hook_dlc<10>),reinterpret_cast<void **>(&next_dlc[10]),0},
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
};
static bool play_on,screen_on;           // the addresses are all there
static bool stands(const char *owner) {const int s=layout->hook_owner_state(owner);return s==LAYOUT_STATE_INSTALLED || s==LAYOUT_STATE_CHAINED;}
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
    if(!image || !layout || !screen_on)return false;
    InterlockedExchange(&alone::asked,1);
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
        base_ext_hooks::log_state();base_ext_hooks::log_calls(1);
    }
    return stands(Owner) && stands(PlayOwner);   // a scenario that is edited has to be started and saved too
}
// Title row pressed (Convenience title frame, title phase 0x13); the caller then runs the original new game handler 4A6140, whose list
// enter (hook_list_enter) starts the chain.
static bool __cdecl SAN14EditorTitleRequest() {
    if(!SAN14EditorReady())return false;
    InterlockedExchange(&session::stage,0);
    InterlockedExchange64(&session::requested_at,static_cast<LONG64>(now_ms()));
    InterlockedExchange(&session::requested,1);
    editor_log("scenario_editor_requested");
    panel::gfx::warm::start();   // baseid-88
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
static const San14BaseRosterV1 roster_table={sizeof(San14BaseRosterV1),base_ext_hooks::roster_kind,&base_ext_hooks::roster_last};   // baseid-10
static const San14EditorTextsV1 texts_table={sizeof(San14EditorTextsV1),&people::tactic_text,&people::officer_text};   // te1223
#if !defined(NO_RUNTIME_LOG) || defined(SEDIT_LAB)
// traits1227-2: the edits of a scenario without its file, for tools/original_bench.py alone (tests/bench/form_matchup.py). Diagnostic builds and the release build that
// tools/build_release_lab.ps1 makes for these tests (SEDIT_LAB, never shipped); no DLL of ours asks for it.
struct EditorLab {uint32_t size;int (__cdecl *edit)(const char *text);int (__cdecl *common)(const char *text);int (__cdecl *face)();};   // common: formrules1228, the three texts of 진형 규칙 on a line each
static int __cdecl lab_edit(const char *text) {
    sedit::EditSet s;unsigned skipped=0;const sedit::World w=game_world();if(!text || !w.root || !sedit::parse(text,s,&skipped) || skipped)return -1;
    fixdefs::restore();edit::current=s;const sedit::Counts c=fixdefs::apply(w,s);return c.refused?-2:static_cast<int>(c.applied);
}
static int __cdecl lab_common(const char *text) {
    const sedit::World w=game_world();if(!text || !w.root)return -1;
    sedit::CommonText t;std::wstring *const to[3]={&t.stats,&t.front,&t.match};unsigned k=0;for(const char *c=text;*c;++c)if(*c=='\n')++k;else if(k<3)to[k]->push_back(static_cast<unsigned char>(*c));
    unsigned bad=0;const sedit::CommonForms c=sedit::read_common(t,&bad);if(bad)return -1;
    fixdefs::restore();edit::reset_current(0);common_forms::put(w,1,c);return sedit::form_rules().common?1:0;
}
static int __cdecl lab_face() {   // breath1229: a face as the editor makes one, a man of two colours; its number
    share::look();art::Image m;m.size(400,520);
    for(unsigned y=0;y<m.h;++y)for(unsigned x=0;x<m.w;++x) {const double u=x-200.0,v=y-130.0;const bool head=u*u/6400+v*v/10000<1,body=y>210 && std::fabs(u)<90+(y-210)*.3;uint8_t *p=m.at(x,y);p[0]=head?220:60;p[1]=head?180:static_cast<uint8_t>(y/3);p[2]=90;p[3]=head || body?255:0;}
    const art::FaceFiles z=art::face_parts(art::face_images(m,art::frame_default(m)));return z.good()?static_cast<int>(share::keep_made(z.part[0],z.part[2],z.part[1])):0;
}
static const EditorLab lab_table={sizeof(EditorLab),&lab_edit,&lab_common,&lab_face};
#endif
static void offer_services() {
    const San14HostApiV1 *broker=host_services::host();
    if(!host_services::available(broker)) {editor_log("scenario_editor_services_missing",0,0);return;}   // no SAN14_Host.dll: no title row, no marks, no traits in Convenience
    const int a=broker->svc_provide(Owner,SAN14_SVC_EDITOR_SESSION,san14_editor_session_version,&session_table,sizeof(session_table));
    const int b=broker->ext_add(Owner,SAN14_EXT_TITLE_MENU,san14_title_menu_version,&title_entry,sizeof(title_entry));
    const int c=broker->ext_add(Owner,SAN14_EXT_ITEM_TRAIT,san14_item_trait_version,&trait_entry,sizeof(trait_entry));
    const int d=broker->svc_provide(Owner,SAN14_SVC_BASE_ROSTER,san14_base_roster_version,&roster_table,sizeof(roster_table));
    const int e=broker->svc_provide(Owner,SAN14_SVC_EDITOR_TEXTS,san14_editor_texts_version,&texts_table,sizeof(texts_table));
    const int f=broker->svc_provide(Owner,SAN14_SVC_EDITOR_FORMS,san14_editor_forms_version,&ships::forms_service,sizeof(ships::forms_service));   // ships1226-24
    const int g=broker->svc_provide(Owner,SAN14_SVC_EDITOR_FACES,san14_editor_faces_version,&share::faces_service,sizeof(share::faces_service));   // audit1226-1
    const int h=broker->svc_provide(Owner,SAN14_SVC_EDITOR_RIVERS,san14_editor_rivers_version,&rivers::table,sizeof(rivers::table));   // audit1226-24
#if !defined(NO_RUNTIME_LOG) || defined(SEDIT_LAB)
    broker->svc_provide(Owner,"editor.lab",1,&lab_table,sizeof(lab_table));
#endif
    const int i=broker->svc_provide(Owner,SAN14_SVC_EDITOR_MATCHUP,san14_editor_matchup_version,&ships::matchup_service,sizeof(ships::matchup_service));   // traits1227-2
    const int j=broker->svc_provide(Owner,SAN14_SVC_EDITOR_STRIKES,san14_editor_strikes_version,&ships::strikes_service,sizeof(ships::strikes_service));   // formrules1228-19
    editor_log("scenario_editor_base_roster",d>0?1u:0u,(e>0?1u:0u)|(f>0?2u:0u)|(g>0?4u:0u)|(h>0?8u:0u)|(i>0?16u:0u)|(j>0?32u:0u));
    editor_log("scenario_editor_services",(a>0?1u:0u)|(b>0?2u:0u)|(c>0?4u:0u),0);
}
// te1222-39/40: the bases beside the road of the computer's attacks (scenario_editor_march.h) when the combat module does not see to it: it is
// off, missing, or its hooks were refused (combat.links march_relays, asked at every call). The place is the node that walks the list (61F10,
// the first of the attack branch); the combat module's own is the node after it (69AB0), so the two never share one.
namespace march {
using NodeFn=uint64_t(__fastcall *)(Obj,Obj,Obj);
static NodeFn next_node;static int handle;static volatile LONG stopped;static sedit::MarchState state;
static unsigned ask_force(Obj army) {return fn<unsigned(__fastcall *)(Obj)>(GA_22E690)(army)&0xFFu;}
static bool ask_enemies(unsigned a,unsigned b) {return fn<int(__fastcall *)(unsigned,unsigned)>(GA_2CC630)(a,b)!=0;}
static bool ask_castle(Obj area) {return fn<int(__fastcall *)(Obj)>(GA_234020)(area)!=0;}
static unsigned ask_origin(const sedit::World &w,Obj army) {
    Obj base=fn<Obj(__fastcall *)(Obj)>(GA_22BFE0)(army);
    return valid_object(base)?sedit::area_of_cell(w,fn<unsigned(__fastcall *)(Obj)>(GA_22F190)(base)):0u;
}
// The army's own road to a cell, asked as 26E260 -> 303EA0(army,0,1,0) does it (one goal, flags 1, slot 0) with a copy of the army that is ordered to go there: the
// answer of the combat module's campaign_safe_route, and the army itself is never touched. AI thread.
static bool ask_road(Obj army,unsigned to,std::vector<unsigned> &out) {
    out.clear();const unsigned from=sedit::field<uint16_t>(army,sedit::off::ArmyCell);
    if(from>=sedit::HexCount || to>=sedit::HexCount || from==to || army[0x25] || army[0x56] || army[0x140] || fn<int(__fastcall *)(Obj)>(GA_234DE0)(army))return false;   // 26E260, 303EA0 and 2ECF00 ask none for these
    using Search=uint64_t(__fastcall *)(void *,Obj,unsigned,unsigned *,int,unsigned,unsigned);
    struct Path {const unsigned *cells;int count,pad;} path={nullptr,0,0};
    alignas(16) uint8_t route[0x40]={},copy[0x400];unsigned goal=to;
    fn<void(__fastcall *)(Obj)>(GA_244D0)(route);
    fn<Obj(__fastcall *)(Obj,Obj)>(GA_9580)(copy,army);*reinterpret_cast<Obj *>(route)=copy;
    for(unsigned i=0;i<5;++i)sedit::field<uint16_t>(copy,0x2C+i*2)=static_cast<uint16_t>(sedit::HexCount);   // A3370, 2ECEA0(1), 2ECF00(9, cell)
    copy[0x37]=1;copy[0x38]=9;sedit::field<uint16_t>(copy,0x3A)=static_cast<uint16_t>(to);
    const uint64_t found=fn<Search>(GA_185710)(&path,route,from,&goal,1,1,0);
    if((found&0xFFFFFFFFu) && path.cells && path.count>=2 && path.count<=static_cast<int>(sedit::HexCount))out.assign(path.cells,path.cells+path.count);
    fn<void(__fastcall *)(Obj)>(GA_223560)(copy);
    *reinterpret_cast<Obj *>(route+0x18)=image+GA(GA_1346670);fn<void(__fastcall *)(Obj)>(GA_1BFFF0)(route+0x18);
    bool good=!out.empty() && out.front()==from && out.back()==to;
    for(size_t i=1;good && i<out.size();++i)good=out[i]<sedit::HexCount && sedit::hex_distance(out[i-1],out[i])==1;
    if(!good)out.clear();
    return good;
}
static const sedit::MarchAsk ask={&ask_force,&ask_enemies,&ask_castle,&ask_origin,&ask_road};
static void relays(Obj troops) {
    const sedit::World w=game_world();unsigned group=0,shortest=0,next=0;
    if(!valid_object(troops))return;
    const unsigned added=sedit::march_relays(w,troops,ask,state,group,shortest,next);
    if(state.given.ways)editor_log("scenario_editor_march_share",group|(state.given.pick<<16)|(state.given.changed?1u<<31:0u),state.given.ways|(state.given.common<<16));
    if(next<march_relay::NoHex)editor_log("scenario_editor_march_next",group|next<<16,sedit::field<uint16_t>(troops,sedit::TroopsGoal));
    if(added)editor_log("scenario_editor_march_relays",group|(added<<16)|(shortest<<24),sedit::field<uint16_t>(troops,sedit::TroopsGoal));
}
static void guarded(Obj troops) {
    __try {relays(troops);}
    __except(EXCEPTION_EXECUTE_HANDLER) {InterlockedExchange(&stopped,1);editor_log("scenario_editor_march_off",GetExceptionCode(),0);}
}
static uint64_t __fastcall hook_node(Obj node,Obj context,Obj troops) {
    const uint64_t result=next_node(node,context,troops);   // after it, as the combat module does it at the node that runs next (69AB0): the same list in the same turn
    if(!stopped && !host_links::combat_marches())guarded(troops);
    return result;
}
static void install() {
    for(unsigned id:{GA_134E028,GA_61F10,GA_22E690,GA_2CC630,GA_234020,GA_22BFE0,GA_22F190,GA_244D0,GA_9580,GA_185710,GA_223560,GA_1346670,GA_1BFFF0,GA_234DE0})if(!GA(id))return;
    next_node=reinterpret_cast<NodeFn>(image+GA(GA_61F10));
    handle=layout->hook_vtable("scenario_editor_march",GA(GA_134E028),GA(GA_61F10),reinterpret_cast<void *>(&hook_node),reinterpret_cast<void **>(&next_node),LAYOUT_CHAIN_OK);
    editor_log("scenario_editor_march_hook",static_cast<unsigned>(handle),0);
}
}
extern "C" __declspec(dllexport) bool __cdecl SAN14EditorInitialize(uint32_t abi) {
    if(abi!=san14_layout_abi || image)return false;
    if(!enabled_in_ini() || !find_layout())return false;
    image=reinterpret_cast<Obj>(GetModuleHandleW(nullptr));
    InitializeCriticalSection(&edit_lock);InitializeCriticalSection(&library::scan_lock);share::prepare();
    marks::reset_world();
    // audit1226-13 (S1): one address that a new game build moved, or one place another mod took first, used to stop everything, the parts that
    // keep a save whole included. Three steps now, each standing on the one before it:
    //  room     the longer tables (new cities and gates, 1000 officers of the player's own); they look at their own places themselves
    //  playing  a game on an edited scenario: new game, load, save (PlayOwner) and what works while it is played
    //  editing  the title row and the edit screen (Owner)
    const unsigned play_ids[]={GA_32F795,GA_33843C,GA_32F4D0,GA_3387D1,GA_338390,GA_32BC37,GA_337D00,GA_32BE56,GA_337FE0,
        GA_572490,GA_11040,GA_18D8C0,GA_1BB6D50,GA_2780F60,GA_331780,GA_1B9D4F0,GA_C1638,GA_2DA030,GA_33F140,GA_16E4C0,GA_16E550,GA_16E5E0,GA_16E670,
        GA_2B24D0,GA_2B4AA0,GA_2B4A10,GA_2B4B30,GA_2AC010,GA_93480,GA_2AD340,GA_2AD3E0,GA_28CBE0,GA_1BB6D48,GA_2DAB40,GA_335C20,GA_BDF60,GA_D4260,
        GA_3210E0,GA_32D2A0,GA_BB2E0,GA_D4210};
    const unsigned screen_ids[]={GA_13E8588,GA_506AE0,GA_13E9610,GA_50D050,GA_141F958,GA_60E7A0,GA_13E80A8,GA_50D790,GA_535D90,GA_141EAD8,GA_60F210,
        GA_141F838,GA_60B660,GA_13D9438,GA_44C340,GA_13D9440,GA_44B090,GA_13D9458,GA_44ED30,GA_572670,GA_32D520,GA_40CE0,GA_871600,GA_876580,GA_923C60,
        GA_13DA3C0,GA_44BAD0,GA_505E20,GA_505A10};
    const auto resolved=[](const unsigned *ids,size_t n,const char *what) {
        for(size_t i=0;i<n;++i)if(!GA(ids[i])) {fail_note::add("editor.start","%s id=%u",what,ids[i]);editor_log("scenario_editor_unresolved",ids[i],what[0]=='p'?0u:1u);return false;}
        return true;
    };
    play_on=resolved(play_ids,sizeof(play_ids)/sizeof(play_ids[0]),"play");
    screen_on=play_on && resolved(screen_ids,sizeof(screen_ids)/sizeof(screen_ids[0]),"screen");
    base_ext_hooks::install();officer_room::install();
    // Before the way out below: the new traits and tactics look at their own places themselves, as when they were a package (edui1228-5).
    if(!editor_rows_start(host_services::host(),self_module))editor_log("scenario_editor_rows_missing",0,0);
    if(!play_on)return false;
    offer_services();   // 2026-12-12: session, title row and item traits on SAN14_Host.dll's service broker (the loader starts Host before the editor)
    const uint32_t flags=LAYOUT_CHAIN_OK|LAYOUT_ALL_OR_NONE;
    unsigned ok=0,all=0;
    const auto take=[&](const char *owner,HookRow *rows,size_t n) {
        for(size_t i=0;i<n;++i) {
            HookRow &r=rows[i];++all;*r.next=image+GA(r.target);   // a call before the manager installs still reaches the game
            r.handle=r.vtable?layout->hook_vtable(owner,GA(r.site)+r.offset,GA(r.target),r.fn,r.next,flags)
                            :layout->hook_call(owner,GA(r.site),GA(r.target),r.fn,r.next,flags);
            if(r.handle>0)++ok;else fail_note::add("editor.start","hook %s",r.name);
        }
    };
    take(PlayOwner,play_rows,sizeof(play_rows)/sizeof(play_rows[0]));take(HireOwner,hire_rows,1);
    if(screen_on)take(Owner,hook_rows,sizeof(hook_rows)/sizeof(hook_rows[0]));
    editor_log("scenario_editor_init",ok,all);
#ifndef NO_RUNTIME_LOG
    base_ext_hooks::watch::label_of=&models::label_found;base_ext_hooks::watch::each_day=&game_audit::each_day;
#endif
    // v7, own owners (a refusal keeps the editor); limits:: at its first op
    caps::install();posts::install();post_list::install();direct::install();
    quick_start::install();march::install();people::install();small_map::install();share::install();tactic_art::install();corps_places::install();duel_ground::install();
    return true;
}
// edui1228-16: from the loader, right before Layout publishes, only when SAN14_Convenience.dll or its start function is not there and the editor is ready. That decides the owner once.
extern "C" __declspec(dllexport) unsigned __cdecl SAN14EditorAlone(uint32_t abi) {
    if(abi!=san14_layout_abi || !image || !layout)return 0;
    const unsigned got=editor_rows_run_alone();editor_log("scenario_editor_alone",got,0);
    return got;
}
BOOL WINAPI DllMain(HINSTANCE instance,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH) {self_module=instance;DisableThreadLibraryCalls(instance);}
    return TRUE;
}
