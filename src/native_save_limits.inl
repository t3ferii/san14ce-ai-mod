// save_limits (2026-12-27, audit1226-4): a save that holds more officers than this game has room for is not opened.
// The scenario editor gives room for 1000 officers of the player's own (native_officer_room.inl). While one of them stands behind the 150th, the
// save holds 2701 entries of all officers; the original's table has 1851 and 319000 fills as many as the file says, past its end. With the editor
// off, or its room refused, such a save would break the world. This file lives in SAN14_Convenience.dll, so it works without the editor.
//  how full     The four bytes in front of table 11 (31BDB0, called by 323350): looked at, not taken.
//  room         317647 `mov dword [rsp+38h],73Bh` is the number of entries the game writes. As the original has it = its own table. Changed (our
//               room is in, or another mod's) = somebody else looks after the numbers: nothing is refused.
//  refused      The original's own way for a file that is cut short: its reader 3FCBD0, asked for more than there is, counts a failure (+50h);
//               everything after it reads as nothing, 337D00 answers FFFFFF22h and the game says so and goes back to the title.
//  the reason   32BA90 has 32AA80 write the text of that window; one more line behind it (3091E0, as 32AA80 itself does).
//  bases        A save of a scenario with new cities or gates (numbers behind 61) needs the editor's file and hooks as well: they are not in the save
//               itself. The editor's file beside the save says so (editor_save_mark.h); without the editor's own hooks at the load (owner
//               scenario_editor_play) it is refused in the same way.
// No switch: it takes nothing from anybody (docs/NEW_FEATURE_GUIDE.md 0-1).
#include "game_addresses.h"
#include "editor_save_mark.h"
namespace save_limits {
static const unsigned kOfficers=GA(GA_323593),kOfficersFn=GA(GA_31BDB0),kText=GA(GA_32BC7E),kTextFn=GA(GA_32AA80);
constexpr int kOriginalRoom=1851;
static const wchar_t kReason[]=L"\n신무장을 150명 넘게 쓴 세이브입니다.\n설치 관리자에서 「시나리오 편집기」를 켜고\n게임을 다시 시작한 뒤 불러오세요.";
static const wchar_t kReasonBases[]=L"\n새 성이나 관문을 더한 시나리오의 세이브입니다.\n설치 관리자에서 「시나리오 편집기」를 켜고\n게임을 다시 시작한 뒤 불러오세요.";
static int (__fastcall *next_officers)(Obj,Obj,int,Obj *);
static void (__fastcall *next_text)(Obj,int,Obj,int);
static volatile LONG refused;                // the load that is running was refused here: how many entries its file holds, -1 = its cities
static bool original_room() {
    static const unsigned char says[]={0xC7,0x44,0x24,0x38,0x3B,0x07,0x00,0x00};
    return !memcmp(image+GA(GA_317630)+0x17,says,sizeof(says));
}
static bool editor_follows() {               // the editor's hooks at the load and the save stand
    const San14LayoutApiV1 *a=layout_client::get();
    const int s=a && a->hook_owner_state?a->hook_owner_state("scenario_editor_play"):0;
    return s==LAYOUT_STATE_INSTALLED || s==LAYOUT_STATE_CHAINED;
}
static std::wstring saves_folder() {
    wchar_t name[MAX_PATH];const DWORD n=GetModuleFileNameW(self_module,name,MAX_PATH);
    if(!n || n>=MAX_PATH)return {};
    wchar_t *slash=wcsrchr(name,L'\\');if(!slash)return {};
    *slash=0;return std::wstring(name)+L"\\AI_TacticsMod\\data\\scenario_editor\\saves\\";
}
static bool bases_missing(Obj task) {         // the save stands on cities that only the editor can bring
    if(editor_follows())return false;
    const std::string save=editor_mark::context_path(task);const std::wstring folder=save.empty()?std::wstring():saves_folder();
    if(folder.empty())return false;
    const HANDLE f=CreateFileW((folder+editor_mark::file_name(save)).c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(f==INVALID_HANDLE_VALUE)return false;
    LARGE_INTEGER n={};DWORD got=0;std::string text;
    if(GetFileSizeEx(f,&n) && n.QuadPart>0 && n.QuadPart<=32*1024*1024) {text.resize(static_cast<size_t>(n.QuadPart));if(!ReadFile(f,&text[0],static_cast<DWORD>(text.size()),&got,nullptr))got=0;text.resize(got);}
    CloseHandle(f);return editor_mark::needs_editor(text);
}
static int entries(Obj stream) {             // what the file says next; -1 = not reading, or nothing left
    const Obj at=pointer(stream,0x30),end=pointer(stream,0x38);
    if(dword(stream,0x20)!=1 || dword(stream,0x50) || !at || at>=end || static_cast<size_t>(end-at)<4)return -1;
    int n;memcpy(&n,at,4);return n;
}
static int __fastcall officers(Obj task,Obj stream,int number,Obj *table) { COST_SCOPE("save_limits::officers");
    const int n=entries(stream);
    const bool many=n>kOriginalRoom && original_room();
    bool bases=false;if(!many && n>=0)try {bases=bases_missing(task);} catch(...) {}
    if(many || bases) {
        InterlockedExchange(&refused,many?n:-1);
        unsigned char nothing[4]={};
        fn<unsigned long long(__fastcall *)(Obj,unsigned char *,unsigned)>(GA(GA_3FCBD0))(stream,nothing,0x7FFFFFFFu);
        fail_note::add(many?"save.officers":"save.bases","n=%d",n);log_event("save_limits_refused",static_cast<unsigned>(n),dword(stream,0x50),many?0u:1u);
    }
    return next_pick(next_officers,kOfficersFn)(task,stream,number,table);
}
static void __fastcall text(Obj root,int code,Obj task,int loading) { COST_SCOPE("save_limits::text");
    next_pick(next_text,kTextFn)(root,code,task,loading);
    const LONG why=InterlockedExchange(&refused,0);
    if(!why || !code)return;
    const wchar_t *const reason=why<0?kReasonBases:kReason;
    unsigned char lock[16];
    fn<void *(__fastcall *)(void *,Obj)>(GA(GA_3F8990))(lock,root+0x87228);
    fn<Obj(__fastcall *)(Obj,const wchar_t *,size_t)>(GA(GA_3091E0))(root+0x87238,reason,wcslen(reason));
    fn<void(__fastcall *)(void *)>(GA(GA_3F8F60))(lock);
}
static bool install() { COST_SCOPE("save_limits:install");
    for(unsigned id:{kOfficers,kOfficersFn,kText,kTextFn,unsigned(GA(GA_317630)),unsigned(GA(GA_3FCBD0)),unsigned(GA(GA_3F8990)),unsigned(GA(GA_3F8F60)),unsigned(GA(GA_3091E0))})
        if(!id) {fail_note::add("save.officers","address");log_event("save_limits_unresolved");return false;}
    const int a=layout_client::call(kOfficers,reinterpret_cast<void *>(&officers),reinterpret_cast<void **>(&next_officers));
    const int b=a>0?layout_client::call(kText,reinterpret_cast<void *>(&text),reinterpret_cast<void **>(&next_text)):0;   // without it: refused all the same, the original's text only
    if(a<=0)fail_note::add("save.officers","hook");
    log_event("save_limits_installed",a>0?1u:0u,b>0?1u:0u);return a>0;
}
}
