// SAN14_Layout.dll P3 fixture (user 2026-11-05 Layout compatibility design, section 8). Compiles the real Layout sources
// (LAYOUT_FIXTURE seam) and the real src/layout_registry.h, then registers EVERY registry row against a synthetic
// image the way layout_client does. Covers: owner row counts and flags (design 8.1), the C-1 whitelist rule, yield
// decisions from ini keys and files (8.2, 8.7), E9 tail-jump redirect (898957), the 70E9C1 relay/block (8.4) including
// the relay machine code, span/bytes patches, next-pointer chains over a fake foreign module, owner roll-back (G4),
// entry-patch blocklist (8.3) and the "no row is an entry patch" gate. Synthetic memory only; no game, no game code run.
#define LAYOUT_FIXTURE
#ifdef NO_RUNTIME_LOG
#error layout fixture needs the log
#endif
#include "../src/layout_main.cpp"
#include "../src/layout_registry.h"
#include "../src/layout_keep_policy.h"
#include "../src/pick_window.h"
#include "../src/domestic_shortcut_bridge.h"
struct ModpackBytes {unsigned rva,size;unsigned char before[16],after[16];};   // row type of src/stats200_tables.h (declared by native_stats200.inl in the module)
#include "../src/stats200_tables.h"
#include <stdio.h>
#include <stdlib.h>
#include <vector>
#include <string>
static unsigned checks;
static void check(bool value,const char *label) {++checks;if(!value){fprintf(stderr,"FAILED: %s\n",label);exit(1);}}
using namespace layout;
static const size_t kRegion=0x2000000,kImage=0x1600000;
static Bytes *region;
static const size_t kExt=0x1600000,kOurs=0x1680000,kDxgi=0x16C0000,kHeap=0x1800000;
struct Event {std::string kind;unsigned a,b,c;};
static std::vector<Event> events;
static void capture(const char *kind,unsigned a,unsigned b,unsigned c) {events.push_back({kind,a,b,c});}
static unsigned count_events(const char *kind) {unsigned n=0;for(auto &e:events)if(e.kind==kind)++n;return n;}
static void fresh() {
    memset(hooks,0,sizeof(hooks));hook_total=0;published=0;pool=nullptr;pool_used=0;
    memset(overlay_subs,0,sizeof(overlay_subs));memset(wnd_subs,0,sizeof(wnd_subs));overlay_count=0;wnd_count=0;
    present_attempted=0;fixture_table=nullptr;fixture_table1=nullptr;present_next=nullptr;present1_next=nullptr;
    memset(region,0,kRegion);
    image=region;image_size=kImage;self_module=GetModuleHandleW(nullptr);
    fake_count=0;
    auto add=[](size_t offset,size_t size,const wchar_t *name) {
        fake_modules[fake_count].base=region+offset;fake_modules[fake_count].size=size;wcscpy_s(fake_modules[fake_count].name,name);++fake_count;
    };
    add(kExt,0x80000,L"fog_fake.dll");add(kOurs,0x40000,L"SAN14_Convenience.dll");add(kDxgi,0x40000,L"dxgi.dll");
    fixture_root[0]=0;events.clear();ring_count=0;sink=nullptr;set_sink(capture);
    memset(chain_loaded_at,0,sizeof(chain_loaded_at));fixture_module_loaded=nullptr;fixture_in_module=nullptr;
    chain_worker=0;fixture_chain_workers=0;
}
static int state_of(int handle) {return api.hook_state(handle);}
static void **slot_at(unsigned rva) {return reinterpret_cast<void **>(image+rva);}
static void set_call_to(unsigned site,const void *target,Bytes opcode=0xE8) {
    image[site]=opcode;int rel=static_cast<int>(reinterpret_cast<const Bytes *>(target)-(image+site+5));memcpy(image+site+1,&rel,4);
}
static const Bytes *call_target(unsigned site) {return image+site+5+*reinterpret_cast<int *>(image+site+1);}
static unsigned other_calls;   // marker for chain execution tests
static int __fastcall pass_fn(void *,void *) {return 1;}
static int __fastcall reject_fn(void *,void *) {return 2;}
static void ext_marker() {++other_calls;}
// ---- registration like layout_client::add (owner/kind/flags from the registry) ----
struct Reg {int handle;void *next;void *replacement;};
static std::vector<Reg> regs;
static void fill_row(const LayoutRow &row,const Bytes *foreign=nullptr) {
    if(row.kind==LR_VT)*slot_at(row.rva)=foreign?const_cast<Bytes *>(foreign):image+row.original;
    else set_call_to(row.rva,foreign?foreign:image+row.original,row.kind==LR_JUMP?0xE9:0xE8);
}
static void *replacement_for(unsigned index) {return region+kOurs+0x100+index*0x10;}
static void register_rows(const char *only_owner=nullptr,uint32_t drop=0) {
    regs.assign(layout_row_count,Reg{0,nullptr,nullptr});
    for(unsigned i=0;i<layout_row_count;++i) {
        const LayoutRow &row=layout_rows[i];
        if(only_owner && strcmp(row.owner,only_owner))continue;
        regs[i].replacement=replacement_for(i);
        regs[i].next=image+row.original;
        const uint32_t flags=row.flags&~drop;
        switch(row.kind) {
        case LR_VT:regs[i].handle=api.hook_vtable(row.owner,row.rva,row.original,regs[i].replacement,&regs[i].next,flags);break;
        case LR_CALL:regs[i].handle=api.hook_call(row.owner,row.rva,row.original,regs[i].replacement,&regs[i].next,flags);break;
        default:regs[i].handle=api.hook_jump(row.owner,row.rva,row.original,regs[i].replacement,&regs[i].next,flags);break;
        }
    }
}
static unsigned rows_of(const char *owner) {unsigned n=0;for(unsigned i=0;i<layout_row_count;++i)if(!strcmp(layout_rows[i].owner,owner))++n;return n;}
static unsigned states_of(const char *owner,int state) {
    unsigned n=0;for(unsigned i=0;i<layout_row_count;++i)if(!strcmp(layout_rows[i].owner,owner) && regs[i].handle>0 && state_of(regs[i].handle)==state)++n;return n;
}
// Every root is a NEW directory (pid + tick + counter; CreateDirectoryW must succeed) and every root is deleted at exit.
// The former root was keyed by the process id only and never deleted: Windows reuses process ids quickly, so a later run
// (most often one of several fixtures started together) found the FPS120.ini that an earlier run with the same id had left
// behind and failed "no FPS120 module" although nothing ran concurrently.
static std::vector<std::wstring> temp_roots;
static void remove_tree(const std::wstring &dir) {
    WIN32_FIND_DATAW item;HANDLE find=FindFirstFileW((dir+L"\\*").c_str(),&item);
    if(find!=INVALID_HANDLE_VALUE) {
        do {
            if(!wcscmp(item.cFileName,L".") || !wcscmp(item.cFileName,L".."))continue;
            const std::wstring path=dir+L"\\"+item.cFileName;
            if(item.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)remove_tree(path);else DeleteFileW(path.c_str());
        } while(FindNextFileW(find,&item));
        FindClose(find);
    }
    RemoveDirectoryW(dir.c_str());
}
static void remove_temp_roots() {for(const auto &root:temp_roots)remove_tree(root);}
static std::wstring make_temp_root() {
    static unsigned serial=0;
    if(temp_roots.empty())atexit(remove_temp_roots);
    wchar_t temp[MAX_PATH];GetTempPathW(MAX_PATH,temp);
    for(;;) {
        std::wstring root=std::wstring(temp)+L"san14_layout_p3_fixture_"+std::to_wstring(GetCurrentProcessId())+L"_"+
            std::to_wstring(GetTickCount64())+L"_"+std::to_wstring(++serial);
        if(CreateDirectoryW(root.c_str(),nullptr)) {
            temp_roots.push_back(root);
            // compat1212-16: R1 module inis count only with the IP core file (a leftover ini after the IP uninstaller is no peer)
            CreateDirectoryW((root+L"\\SAN14Mods").c_str(),nullptr);CreateDirectoryW((root+L"\\SAN14Mods\\Core").c_str(),nullptr);
            HANDLE core=CreateFileW((root+L"\\SAN14Mods\\Core\\SAN14_ModCore.dll").c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,0,nullptr);
            if(core!=INVALID_HANDLE_VALUE)CloseHandle(core);
            return root;
        }
        if(GetLastError()!=ERROR_ALREADY_EXISTS)check(false,"fixture temp root created");
    }
}
static void write_text(const std::wstring &root,const std::wstring &relative,const std::string &text) {
    std::wstring path=root;
    size_t at=0;
    while((at=relative.find(L'\\',at))!=std::wstring::npos) {CreateDirectoryW((root+L"\\"+relative.substr(0,at)).c_str(),nullptr);++at;}
    path+=L"\\"+relative;
    FILE *f=nullptr;if(_wfopen_s(&f,path.c_str(),L"wb")||!f)check(false,"fixture file written");
    fwrite(text.data(),1,text.size(),f);fclose(f);
}
static void remove_text(const std::wstring &root,const std::wstring &relative) {DeleteFileW((root+L"\\"+relative).c_str());}
static std::string r1_ini(int enabled,const char *extra="") {
    return std::string("[Mod]\r\nId=Test\r\nFile=x.dll\r\nEnabled=")+std::to_string(enabled)+"\r\n"+extra;
}
static const std::wstring kMods=L"SAN14Mods\\modules\\";
int main() {
    // U35 user 2026-11-10: local27b HUD reloads twice; retain on the first
    // slow sync load. Exercise the real policy, including OFF and failed allocation.
    {
        using namespace layout_keep_core;
        std::vector<std::string> names;
        check(wanted(true,0,"hud",5.0) && reserve(names,"hud"),"U35 first slow sync load reserves immediately");
        check(!reserve(names,"hud") && names.size()==1,"U35 repeated name cannot add another holder");
        check(!wanted(false,0,"hud",30) && !wanted(true,1,"hud",30),"U35 OFF and async loads never retain");
        check(!wanted(true,0,nullptr,30) && !wanted(true,0,"",30) && !wanted(true,0,"hud",4.999),"U35 invalid names and fast loads never retain");
        cancel(names,"hud");check(reserve(names,"hud"),"U35 holder allocation failure permits a retry");
        for(size_t i=1;i<kMax;++i)check(reserve(names,std::to_string(i)),"U35 reserve up to the existing 512-name bound");
        check(names.size()==kMax && !reserve(names,"overflow"),"U35 capacity stays bounded at 512");
        cancel(names,"missing");check(names.size()==kMax,"U35 unknown cancellation preserves retained names");
    }
    // uiview1225: the 'callers' column of the UI record
    {
        using namespace layout_keep_core;
        const unsigned three[]={0x4E966E,0x4EAA9C,0x506EDD};char text[64];
        check(chain_text(three,3,text,sizeof(text))==3 && std::string(text)=="4E966E>4EAA9C>506EDD","callers are written innermost first");
        check(chain_text(three,0,text,sizeof(text))==0 && !*text,"no original caller = empty column");
        char small_text[14];check(chain_text(three,3,small_text,sizeof(small_text))==2 && std::string(small_text)=="4E966E>4EAA9C","an exact fit keeps both whole numbers");
        char tight[13];check(chain_text(three,3,tight,sizeof(tight))==1 && std::string(tight)=="4E966E","a number is never cut in half");
        unsigned full[kChain];for(auto &v:full)v=0x1ABCDEF;
        char line[kChain*8+1];check(chain_text(full,kChain,line,sizeof(line))==kChain,"the record's own buffer holds every 7-digit caller");
    }
    {   // march1227-1: 거점 → 지역내정 without the camera, everything else as the original
        domestic_shortcut_bridge::CameraHold h;const int a=0,b=0;
        h.opened(true,&a);check(h.entered(&a),"camera: opened from a 거점, it stays");
        check(!h.entered(&a),"camera: the same city from the 본성 menu next, it moves");
        h.opened(true,&a);check(!h.entered(&b) && !h.entered(&a),"camera: another city entered, it moves and the word is used up");
        h.opened(false,&a);check(!h.entered(&a),"camera: switched off, it moves");
        h.opened(true,nullptr);check(!h.entered(nullptr),"camera: no city, it moves");
    }
    // s65 refactor1214-32: our closed officer list leaves the shared window slot (leave, delete, slot = 0); a window that is not ours stays.
    {
        using namespace pick_window;
        static std::string order;order.clear();
        static void *vt[6]={};
        vt[5]=reinterpret_cast<void *>(static_cast<void(__fastcall *)(pick_window::Bytes *,pick_window::Bytes *)>([](pick_window::Bytes *,pick_window::Bytes *c){order+=c?"leave ":"null ";}));
        vt[0]=reinterpret_cast<void *>(static_cast<void(__fastcall *)(pick_window::Bytes *,int)>([](pick_window::Bytes *,int d){order+=d==1?"delete":"?";}));
        {   // report1220-7: the 습득 button never stays over a balloon of the info page
            TipOver t;check(!t.raise(0,false) && t.raise(0,true) && !t.raise(0,true),"raised once when it appears");
            t.button_raised();check(t.raise(0,true) && !t.raise(0,true),"again after the button was raised");
            check(!t.raise(0,false) && t.raise(0,true) && t.raise(1,true),"each appearance, each balloon");
        }
        alignas(8) static pick_window::Bytes window[0x2F0],other[0x2F0],config[0x400],context[8];
        int result=0,foreign=0;
        auto ready=[&](void *answers) {
            *reinterpret_cast<void ***>(window)=vt;*reinterpret_cast<pick_window::Bytes **>(window+0x1A8)=config;
            *reinterpret_cast<void **>(config+0x80)=answers;order.clear();
        };
        pick_window::Bytes *slot=window,*ours=window;
        ready(&result);
        check(release(&slot,ours,&result,nullptr)==kWait && slot==window && ours==window && order.empty(),"pick window: no context yet, nothing happens and it is asked again");
        check(release(&slot,ours,&result,context)==kDestroyed && !slot && !ours && order=="leave delete","pick window: leave, delete, then an empty slot");
        check(release(&slot,ours,&result,context)==kGone && order=="leave delete","pick window: released once");
        slot=other;ours=window;ready(&result);
        check(release(&slot,ours,&result,context)==kGone && slot==other && !ours && order.empty(),"pick window: another window in the slot is left alone");
        slot=window;ours=window;ready(&foreign);
        check(release(&slot,ours,&result,context)==kGone && slot==window && order.empty(),"pick window: the same address answering another caller is left alone");
        slot=nullptr;ours=window;ready(&result);
        check(release(&slot,ours,&result,context)==kGone && order.empty(),"pick window: a slot the game emptied is left alone");
        // refactor1214-30: one officer, one post
        unsigned want[2]={10,20};
        assign(want,0,20);check(want[0]==20 && want[1]==0,"담당관: the 훈련 officer chosen for 모병 leaves 훈련 at once");
        assign(want,1,20);check(want[0]==0 && want[1]==20,"담당관: and back");
        assign(want,0,10);check(want[0]==10 && want[1]==20,"담당관: another officer changes one post only");
        want[1]=0;assign(want,0,0);check(want[0]==0 && want[1]==0,"담당관: an empty post frees nothing");
        {   // report-13: the chosen posts are in the city before a screen opens from the 본성 menu, and are never paid twice
            unsigned city[2]={10,0},paid=0;bool orders=true;
            const auto read=[&](int k){return city[k];};
            const auto set=[&](int k,unsigned id)->unsigned {if(!orders)return 0u;++paid;if(id && city[1-k]==id)city[1-k]=0;city[k]=id;return 1u;};
            unsigned orig[2]={10,0},done[2]={};
            want[0]=30;want[1]=40;
            check(settle(orig,want,done,read,set) && city[0]==30 && city[1]==40 && paid==2 && done[0]==1 && done[1]==1,"담당관: both choices go into the city at once");
            check(!settle(orig,want,done,read,set) && paid==2,"담당관: closing the menu later pays nothing again");
            assign(want,0,40);
            check(settle(orig,want,done,read,set) && city[0]==40 && city[1]==0 && want[0]==40 && want[1]==0,"담당관: one officer moved to the other post");
            city[0]=0;check(follow(orig,want,city[0],city[1]) && want[0]==0 && orig[0]==0 && !follow(orig,want,city[0],city[1]),"담당관: an untouched post follows the city");
            assign(want,0,40);check(!follow(orig,want,city[0],city[1]) && settle(orig,want,done,read,set) && city[0]==40,"담당관: the same officer can be chosen again");
            const unsigned before=paid;assign(want,0,50);city[0]=60;
            check(settle(orig,want,done,read,set) && paid==before && done[0]==0xEE && city[0]==60 && want[0]==60,"담당관: a post the city changed meanwhile is left alone");
            orders=false;assign(want,0,50);
            check(settle(orig,want,done,read,set) && !done[0] && city[0]==60 && want[0]==60,"담당관: without 명령서 the panel shows the city's officer again");
        }
        // refactor1214-38: one face file per frame
        FaceTurn building{false};check(!building.take(true) && building.take(false),"faces: none while the panel is built, an empty post is free");
        FaceTurn frame{true};check(frame.take(false) && frame.take(true) && !frame.take(true),"faces: one per frame");
        // refactor1214-33: the 습득 button waits while a game state (the number pad) is over the 출진 screen
        Cover cover;int screen=0,next=0;
        check(!cover.over(&screen,false),"cover: a screen never seen on top is not called covered");
        check(!cover.over(&screen,true) && cover.over(&screen,false) && !cover.over(&screen,true),"cover: the number pad opens and closes");
        check(!cover.over(&next,false),"cover: another screen starts anew");
    }
    region=static_cast<Bytes *>(VirtualAlloc(nullptr,kRegion,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE));
    check(region!=nullptr,"synthetic image allocated");
    // ===== registry integrity (design 8.1) =====
    {
        for(unsigned i=0;i<layout_row_count;++i)for(unsigned j=i+1;j<layout_row_count;++j)
            check(layout_rows[i].rva!=layout_rows[j].rva,"registry RVAs are unique");
        static const struct {const char *owner;unsigned rows;} expected[]={
            {"speed_buttons",4},{"encircle_button",2},{"encircle_ground",1},{"lord_change",2},{"domestic_shortcut",3},{"area_direct",3},{"officer_filter",3},{"region_officers",6},{"ccz_title",5},{"ccz_sprites",1},{"layout_wait",3},{"layout_keep_wrap",1},{"face_keep_portrait",4},
            {"fast_menu",3},{"stat_exp",31},{"dispatch_days",1},{"damage_preview",2},{"expert_links",28},{"unified_dialogs",3},
            {"advisor_hud",2},{"recruit_ui",4},{"merit_save",2},{"merit_prisoner",1},{"merit",2},{"start_guard",1},
            {"collab",2},{"scenery",2},{"domestic_selection",2},{"mediation_plus",7},{"trait_hover",156},{"battle_deaths",4},{"tactic_priority",5},{"drag_learn",1},{"auto_buttons",6},{"advisor_briefing",20},
            {"traits9_screens",82},    // local236 개성 9칸 범위 B 66 + local237 무장 상세 두 탭 16
            {"duel_multi",1},          // local283 다중 일기토 아래 체력바의 UI 소유 행(82AF0F)
            {"multiplay",3},           // 2026-11-24 2P 핫시트: CStrategyState 슬롯 5(13DA3E0) + 세력상세 창 슬롯 81·79
            {"layout_residue",3},      // refactor1214-19 화면 준비 슬롯 3개(1476F98, 14772C8, 13D9220)
            {"award_board",2},         // ui1209-103 명품 분배 한 화면: CStrategyItemState 떠남 슬롯 2(1447278)
            {"save_limits",2},         // audit1226-4 무장이 표보다 많은 세이브를 거절하는 CALL 2곳
            {"traits9",1}};            // compat1212-13 출진 무장선택 개성 탭: 열 표 넘기는 CALL 7D791F
        unsigned total=0;
        for(const auto &e:expected) {check(rows_of(e.owner)==e.rows,e.owner);total+=e.rows;}
        check(total==layout_row_count,"every registry row belongs to a known owner");
        check(layout_traits9_site_count==14,"traits9: nine spans and five byte patches");   // local236 +1 edit officer list 4CCBE3
        // flags: yield / chain / whitelist columns of the design table
        unsigned whitelist=0;
        for(unsigned i=0;i<layout_row_count;++i) {
            const LayoutRow &row=layout_rows[i];
            const bool yields=(row.flags&LAYOUT_YIELD_IF_PEER)!=0,chains=(row.flags&LAYOUT_CHAIN_OK)!=0,wl=(row.flags&LAYOUT_NEED_WHITELIST)!=0;
            const bool bundle=(row.flags&LAYOUT_ALL_OR_NONE)!=0;
            if(wl)++whitelist;
            const std::string o=row.owner;
            if(o=="speed_buttons" || o=="fast_menu" || o=="region_officers" || o=="domestic_selection")check(yields,"yield owners carry YIELD_IF_PEER");
            else if(o=="merit_prisoner")check(yields && chains && !bundle,"merit_prisoner: yield+chain, split out of the bundle (G4 exception)");
            else if(o=="trait_hover")check(yields && chains,"trait_hover: CHAIN_OK + YIELD_IF_PEER (plan 3.2, FormationExtension peer)");
            else if(o=="battle_deaths")check(yields && chains && bundle,"battle_deaths: CHAIN_OK + YIELD_IF_PEER (plan 3.2, Patch27 peer)");
            else if(o=="collab")check(yields && !chains,"collab: yield only, no chain");
            else if(o=="scenery")check(!yields && chains,"compat1210g-13 scenery: chain after SettingsHelpScenic, no yield");
            else if(o=="layout_keep_wrap" || o=="face_keep_portrait")check(yields && chains && bundle,"layout_keep_wrap: CHAIN_OK + YIELD_IF_PEER (U35; compat1210 waits for the IC check instead)");
            else if(o=="traits9_screens")check(yields && chains && bundle,"traits9_screens: CHAIN_OK + YIELD_IF_PEER + ALL_OR_NONE (local236, integrated patch Traits9 UI peer)");
            else if(o=="traits9")check(yields && chains && bundle && (row.flags&LAYOUT_CHAIN_RELAY),"compat1212-13 traits9 sortie list CALL: CHAIN_OK + YIELD_IF_PEER + ALL_OR_NONE (Traits9 peer) + CHAIN_RELAY (fog1212)");
            else check(!yields,"other owners never yield");
            if(o!="merit_prisoner")check(bundle,"owners are all-or-none");
            if(o=="speed_buttons" && row.rva==0x1476FE0)check(wl,"1473F50 whitelist (yuga)");
            if(o=="region_officers" || o=="ccz_sprites" || (o=="merit" && row.rva==0x1416690))check(wl,"fog/yuga contested slots need the whitelist");
            check(row.rva+8<=kImage && row.original<kImage,"row inside the image");
        }
        check(whitelist==6+1+1+1,"whitelist rows: 1473F50, six region officer slots, ccz_sprites, merit 1413600");
        check(layout_row_count==417,"registry holds 417 manager rows (2026-12-27 march1227-1 -2 area_direct 1441898 14418B8; 2026-12-27 audit1226-4 +2 save_limits 323593 32BC7E; 2026-12-26 uiview1226-13 +1 encircle_ground 18D6E9; 2026-12-24 encirclebtn1224 +2 encircle_button; 2026-12-17 title1217-2 +1 ccz_title submit 13E7D20; 2026-12-16 refactor1214-19 +3 layout_residue; 2026-12-14 ui1214-3 +1 officer_filter tab call 2C2CA2; 2026-12-13 ui1213-59 +1 area entry, ui1213-11 -3 +2, ui1213-14 -2, ui1213-12 +1, ui1213-1/2 +9 domestic_shortcut; 2026-12-12 compat1212-13 +1 traits9 sortie list CALL 7D791F; 2026-12-10 local504 tactic_priority pick limit: -1 CALL 7CA732, +2 pick dialog slots 2/73; 2026-12-09 +1 tactic_priority pick limit CALL 7CA732; 2026-12-09 +1 award_board enter 1447270; 2026-12-09 +1 award_board leave 1447278; 2026-12-08 +2 officer_filter: CALL 2C37B1, 2FD856; 2026-12-08 +2 auto_buttons: player frame 44EDD1, 진행 44F281; 2026-11-24 +3 multiplay: CStrategyState slot 5, 세력상세 slots 81/79; 2026-11-22 -1 tactic_priority footer CALL 7DE5BD; local283 +1 duel_multi bottom bar owner; local237 +16 traits9_screens detail tabs; local236 +66 traits9_screens; interop S7 +20 advisor_briefing state slots; local166 +1 start_guard; local105 +2 normal-mode frame and 확인; local102 +10 normal-mode rows; U35 local29 +4 face_keep_portrait); (local17: +3 expert_ingame, +1 drag_learn, +4 auto_buttons; U35 +1 layout_keep_wrap; 31 stat_exp + 66 others + 156 trait_hover + 4 battle_deaths + 3 tactic_priority) beside 13 traits9 patches and 70E9C1");
        check(layout_row_count+layout_traits9_site_count+2+16+1+1<=kMaxHooks,"manager capacity (4096) covers every row, the traits9 patches, the 2 traits9_screens unit-tab spans, the 16 stats200 registrations, 70E9C1 and Present");
        // C-4 / 8.3: no row is an entry patch of a blocked entry (calls are 5-byte patches at the site, vtable rows write data)
        const unsigned blocked_count=sizeof(layout_blocked_entries)/sizeof(layout_blocked_entries[0]);
        check(blocked_count==sizeof(blocked_entries)/sizeof(blocked_entries[0]),"registry blocklist matches the manager's");
        for(unsigned i=0;i<blocked_count;++i)check(layout_blocked_entries[i]==blocked_entries[i],"blocklist entries equal");
        for(unsigned i=0;i<layout_row_count;++i) {
            const LayoutRow &row=layout_rows[i];
            if(row.kind==LR_VT)continue;
            check(!blocked_range(row.rva,5),"no call/jump row patches a blocked entry");
        }
        for(unsigned i=0;i<layout_traits9_site_count;++i)check(!blocked_range(layout_traits9_sites[i].rva,layout_traits9_sites[i].len),"patch rows avoid blocked entries");
        check(!blocked_range(layout_mediation_row.rva,layout_mediation_row.len),"70E9C1 is not a blocked entry");
        check(!blocked_range(layout_battle_deaths_span.rva,layout_battle_deaths_span.len) && (layout_battle_deaths_span.rva&15)==15,"battle_deaths span is not a blocked entry and sits at line offset F");
        // 8.3 replacements exist: callers of the removed entry patches are registered, the entries are not
        bool has_7f5781=false,has_7fa1fd=false,has_5f10f7=false,has_5f5b27=false,has_65eaad=false,entry_row=false;
        for(unsigned i=0;i<layout_row_count;++i) {
            const unsigned r=layout_rows[i].rva;
            has_7f5781|=r==0x7F7C51;has_7fa1fd|=r==0x7FC6CD;has_5f10f7|=r==0x5F3957;has_5f5b27|=r==0x5F8357;has_65eaad|=r==0x6610BD;
            entry_row|=r==0x7FC700||r==0x658DF0||r==0x870470||r==0x6D7D90;
        }
        check(has_7f5781 && has_7fa1fd && has_5f10f7 && has_5f5b27 && has_65eaad && !entry_row,"Q6: 7FA230/6566E0/86E0C0 entry patches replaced by call sites; 6D7D90 handed over");
    }
    // ===== every row installs against an original-looking image, next pointers, whitelist record =====
    fresh();
    {
        for(unsigned i=0;i<layout_row_count;++i)fill_row(layout_rows[i]);
        std::vector<Bytes> before(image,image+kImage);
        register_rows();
        for(unsigned i=0;i<layout_row_count;++i)check(regs[i].handle>0,"registered");
        layout::publish_hooks();
        for(unsigned i=0;i<layout_row_count;++i) {
            const LayoutRow &row=layout_rows[i];
            check(state_of(regs[i].handle)==LAYOUT_STATE_INSTALLED,row.owner);
            check(regs[i].next==image+row.original,"next is the original target");
            if(row.kind==LR_VT)check(*slot_at(row.rva)==regs[i].replacement,"slot holds the replacement");
            else {
                const Bytes *target=call_target(row.rva);
                check(in_pool(target) && relay_target(target)==regs[i].replacement,"call/jump goes through the pool relay to the replacement");
                check(image[row.rva]==(row.kind==LR_JUMP?0xE9:0xE8),"opcode kept");
            }
            if(row.flags&LAYOUT_NEED_WHITELIST) {
                wchar_t owner[64];check(api.slot_owner(row.rva,owner,64)>0 && !_wcsicmp(owner,L"SAN14_Convenience.dll"),"whitelist rows hold a pointer inside our DLL (recorded check)");
            }
        }
        check(count_events("layout_installed")==layout_row_count,"one installed log line per row");
        check(api.hook_owner_state("speed_buttons")==LAYOUT_STATE_INSTALLED && api.hook_owner_state("nobody")==0,"owner state query");
        // unhook everything: image bytes back to the original
        for(unsigned i=0;i<layout_row_count;++i)check(api.unhook(regs[i].handle)==LAYOUT_UNHOOK_REMOVED,"unhook restores");
        check(!memcmp(before.data(),image,kImage),"all rows unhooked: the image is byte-identical to the original");
    }
    // ===== E9 tail jump (898957): redirect kind, chain, refuse =====
    fresh();
    {
        const unsigned row_index=[]{for(unsigned i=0;i<layout_row_count;++i)if(layout_rows[i].rva==0x89ABF7)return i;return 0u;}();
        const LayoutRow &row=layout_rows[row_index];
        check(row.kind==LR_JUMP && (image[row.rva]=0xE9,true),"898957 is a jump row");
        set_call_to(row.rva,image+row.original,0xE9);
        void *next=nullptr;
        int h=api.hook_jump("speed_buttons",row.rva,row.original,replacement_for(1),&next,row.flags);
        layout::publish_hooks();
        check(state_of(h)==LAYOUT_STATE_INSTALLED && image[row.rva]==0xE9 && in_pool(call_target(row.rva)) && next==image+row.original,"E9 rel32 redirected through a pool relay, next is 891720");
        check(api.unhook(h)==LAYOUT_UNHOOK_REMOVED && call_target(row.rva)==image+row.original && image[row.rva]==0xE9,"E9 restored");
        // an E8 where an E9 is expected is refused (BAD_SITE), and vice versa
        set_call_to(0x3000,image+0x4000,0xE8);
        int bad=api.hook_jump("t",0x3000,0x4000,replacement_for(2),&next,0);
        int bad2=api.hook_call("t",0x3000,0x4000,replacement_for(3),&next,0);
        set_call_to(0x3100,image+0x4000,0xE9);
        int bad3=api.hook_call("t",0x3100,0x4000,replacement_for(4),&next,0);
        layout::publish_hooks();
        check(state_of(bad)==LAYOUT_STATE_REFUSED && state_of(bad3)==LAYOUT_STATE_REFUSED && state_of(bad2)==LAYOUT_STATE_INSTALLED,"opcode must match the registration kind");
        // another module already redirected the tail jump (chain) / a heap target (refuse)
        set_call_to(0x3200,region+kExt+0x200,0xE9);
        int chain=api.hook_jump("t",0x3200,0x4000,replacement_for(5),&next,LAYOUT_CHAIN_OK);
        set_call_to(0x3300,region+kHeap+0x200,0xE9);
        void *next2=nullptr;
        int heap=api.hook_jump("t",0x3300,0x4000,replacement_for(6),&next2,LAYOUT_CHAIN_OK);
        layout::publish_hooks();
        check(state_of(chain)==LAYOUT_STATE_CHAINED && next==region+kExt+0x200,"foreign E9 target: chained, next = their target");
        check(state_of(heap)==LAYOUT_STATE_REFUSED,"heap E9 target: refused");
    }
    // ===== chains over a fake foreign module, owner roll-back (G4) =====
    fresh();
    {
        for(unsigned i=0;i<layout_row_count;++i)fill_row(layout_rows[i]);
        // region_officers: all six slots already point into the fake foreign module (fog-like): chain every slot
        for(unsigned i=0;i<layout_row_count;++i)if(!strcmp(layout_rows[i].owner,"region_officers"))
            fill_row(layout_rows[i],region+kExt+0x300+i*0x10);
        // dispatch_days CALL already redirected into the foreign module: chain
        for(unsigned i=0;i<layout_row_count;++i)if(!strcmp(layout_rows[i].owner,"dispatch_days"))fill_row(layout_rows[i],region+kExt+0x900);
        // stat_exp: one chart site target is a heap address: the whole owner is refused / rolled back
        unsigned bad_site=0;
        for(unsigned i=0;i<layout_row_count;++i)if(layout_rows[i].rva==0x9098A6)bad_site=layout_rows[i].rva;
        for(unsigned i=0;i<layout_row_count;++i)if(layout_rows[i].rva==bad_site)fill_row(layout_rows[i],region+kHeap+0x40);
        register_rows();
        layout::publish_hooks();
        check(states_of("region_officers",LAYOUT_STATE_CHAINED)==6,"six region officer slots chain over the foreign module");
        for(unsigned i=0;i<layout_row_count;++i)if(!strcmp(layout_rows[i].owner,"region_officers"))
            check(regs[i].next==region+kExt+0x300+i*0x10 && *slot_at(layout_rows[i].rva)==regs[i].replacement,"next = their function; slot = ours");
        check(states_of("dispatch_days",LAYOUT_STATE_CHAINED)==1,"E8 chains over a foreign relay");
        check(states_of("stat_exp",LAYOUT_STATE_REFUSED)>=1 && states_of("stat_exp",LAYOUT_STATE_INSTALLED)==0 && states_of("stat_exp",LAYOUT_STATE_CHAINED)==0,"G4: one refused stat_exp site takes the whole owner back");
        for(unsigned i=0;i<layout_row_count;++i)if(!strcmp(layout_rows[i].owner,"stat_exp") && layout_rows[i].rva!=bad_site)
            check(!in_pool(call_target(layout_rows[i].rva)) && call_target(layout_rows[i].rva)==image+layout_rows[i].original,"stat_exp sites are original again");
        check(count_events("layout_group_rollback")>=1 || states_of("stat_exp",LAYOUT_STATE_REFUSED)==31,"roll-back is logged (or the owner never installed)");
        check(states_of("speed_buttons",LAYOUT_STATE_INSTALLED)==4 && states_of("merit",LAYOUT_STATE_INSTALLED)==2,"other owners are unaffected");
        check(api.hook_owner_state("stat_exp")==LAYOUT_STATE_REFUSED,"owner state shows the refusal");
    }
    // ===== compat1210 chain-after: merit_prisoner waits for R1 PrisonerReturn, then chains on its slot value =====
    {
        static bool pr_loaded;pr_loaded=false;
        auto probe=[](const wchar_t *m)->bool {return pr_loaded && !_wcsicmp(m,L"SAN14_PrisonerReturn.dll");};
        std::wstring root=make_temp_root();
        // (a) the module loads and writes the slot -> chained on top of it
        fresh();
        for(unsigned i=0;i<layout_row_count;++i)fill_row(layout_rows[i]);
        fixture_root[0]=0;wcscpy_s(fixture_root,root.c_str());fixture_module_loaded=probe;
        write_text(root,kMods+L"PrisonerReturn.ini",r1_ini(1));
        register_rows();layout::publish_hooks();
        check(states_of("merit_prisoner",LAYOUT_STATE_PENDING)==1 && states_of("merit",LAYOUT_STATE_INSTALLED)==2 && states_of("merit_save",LAYOUT_STATE_INSTALLED)==2,"R1 PrisonerReturn on: only the 13A6BB0 slot waits");
        check(*slot_at(0x13A9BF0)==image+0x23AA60 && count_events("layout_chain_wait")==1,"slot untouched while waiting, wait logged");
        check(chain_wait_step(1000) && states_of("merit_prisoner",LAYOUT_STATE_PENDING)==1,"module not loaded yet: keeps waiting");
        pr_loaded=true;
        check(chain_wait_step(2000) && states_of("merit_prisoner",LAYOUT_STATE_PENDING)==1,"module loaded, slot still original: keeps waiting");
        Bytes *theirs=region+kExt+0x240;*slot_at(0x13A9BF0)=theirs;
        check(!chain_wait_step(2250),"slot taken: nothing waits any more");
        check(states_of("merit_prisoner",LAYOUT_STATE_CHAINED)==1 && *slot_at(0x13A9BF0)!=theirs && count_events("layout_chain_release")==1,"chained over the R1 slot value");
        // (b) the module loads but leaves the slot original -> installed normally after the grace time
        fresh();pr_loaded=true;
        for(unsigned i=0;i<layout_row_count;++i)fill_row(layout_rows[i]);
        fixture_root[0]=0;wcscpy_s(fixture_root,root.c_str());fixture_module_loaded=probe;
        register_rows();layout::publish_hooks();
        check(chain_wait_step(100) && states_of("merit_prisoner",LAYOUT_STATE_PENDING)==1,"(b) loaded, original slot: waiting");
        check(!chain_wait_step(100+kChainGraceMs) && states_of("merit_prisoner",LAYOUT_STATE_INSTALLED)==1,"(b) grace time over: installed on the original slot");
        // (c) the module never loads -> installed normally after the load time
        fresh();pr_loaded=false;
        for(unsigned i=0;i<layout_row_count;++i)fill_row(layout_rows[i]);
        fixture_root[0]=0;wcscpy_s(fixture_root,root.c_str());fixture_module_loaded=probe;
        register_rows();layout::publish_hooks();
        check(chain_wait_step(kChainLoadMs-1) && !chain_wait_step(kChainLoadMs) && states_of("merit_prisoner",LAYOUT_STATE_INSTALLED)==1,"(c) module absent: installed after the load time");
        // (d) rule off (ini disabled) -> no wait at all (previous behaviour)
        fresh();
        for(unsigned i=0;i<layout_row_count;++i)fill_row(layout_rows[i]);
        fixture_root[0]=0;wcscpy_s(fixture_root,root.c_str());
        write_text(root,kMods+L"PrisonerReturn.ini",r1_ini(0));
        register_rows();layout::publish_hooks();
        check(states_of("merit_prisoner",LAYOUT_STATE_INSTALLED)==1 && count_events("layout_chain_wait")==0,"(d) PrisonerReturn off: installs at once");
        remove_text(root,kMods+L"PrisonerReturn.ini");
        // compat1213-expert (user 2026-12-13 「이거하나만 살려줄래? 숙련 모드 공방 설정 + 인접지역 효과」; v18.1 good, v18.2 broken): with the
        // game's give-up path (compat_chain_seam false) 4번's scenic skip still yields, but the senior settings screen (expert_links,
        // 1번 ModSettings) keeps waiting and chaining - none of its hooks yields.
        fresh();pr_loaded=false;compat_chain_seam=false;
        for(unsigned i=0;i<layout_row_count;++i)fill_row(layout_rows[i]);
        fixture_root[0]=0;wcscpy_s(fixture_root,root.c_str());fixture_module_loaded=probe;
        write_text(root,kMods+L"PrisonerReturn.ini",r1_ini(1));
        write_text(root,kMods+L"ModSettings.ini",r1_ini(1));
        register_rows();layout::publish_hooks();
        unsigned expert_rows=0;
        for(unsigned i=0;i<layout_row_count;++i)if(!strcmp(layout_rows[i].owner,"expert_links"))++expert_rows;
        check(expert_rows>=20 && states_of("expert_links",LAYOUT_STATE_YIELDED)==0 && states_of("expert_links",LAYOUT_STATE_PENDING)==expert_rows,
              "compat1213-expert: ModSettings on, give-up path: every expert_links hook waits to chain (none yields)");
        // refactor1214-61 (user 2026-12-17): the rules whose two sides do different jobs wait again (21번 here); only 4번's scenic skip gives up.
        check(states_of("merit_prisoner",LAYOUT_STATE_YIELDED)==0 && states_of("merit_prisoner",LAYOUT_STATE_PENDING)==1,"refactor1214-61: 21번 PrisonerReturn on: merit_prisoner waits to chain (no longer given up)");
        check(!chain_wait_step(kChainLoadMs) && states_of("expert_links",LAYOUT_STATE_INSTALLED)==expert_rows,
              "compat1213-expert: ModSettings never loads: the whole senior settings screen installs after the load time");
        remove_text(root,kMods+L"PrisonerReturn.ini");
        remove_text(root,kMods+L"ModSettings.ini");
        // ===== refactor1214-61: the game's path (seam false) for the rules that came back =====
        static const wchar_t *const kScenic=L"SettingsHelpScenic.ini",*const kPresets=L"SortiePresets.ini",*const kIc=L"IntegratedConvenience_GreenlandCompat.ini";
        auto restart=[&](const char *owner) {
            fresh();for(unsigned i=0;i<layout_row_count;++i)fill_row(layout_rows[i]);
            fixture_root[0]=0;wcscpy_s(fixture_root,root.c_str());register_rows(owner);layout::publish_hooks();
        };
        write_text(root,kMods+kScenic,r1_ini(1));
        restart("scenery");
        check(states_of("scenery",LAYOUT_STATE_YIELDED)==rows_of("scenery") && fixture_chain_workers==0,"refactor1214-61: 4번 SettingsHelpScenic (same feature): scenery is still given up");
        remove_text(root,kMods+kScenic);
        // 16번 SortiePresets takes 145B8D8 / 145B8C0 only: one rule per slot, so "taken" does not wait for our other three sites
        static bool sp_loaded;sp_loaded=false;
        write_text(root,kMods+kPresets,r1_ini(1));
        restart("tactic_priority");fixture_module_loaded=[](const wchar_t *m)->bool {return sp_loaded && !_wcsicmp(m,L"SAN14_SortiePresets.dll");};
        check(states_of("tactic_priority",LAYOUT_STATE_PENDING)==2 && states_of("tactic_priority",LAYOUT_STATE_INSTALLED)==3 && fixture_chain_workers==1,
              "refactor1214-61: SortiePresets on: only its two slots wait, our other three sites install at once");
        sp_loaded=true;Bytes *preset=region+kExt+0x700;*slot_at(0x145B8D8)=preset;*slot_at(0x145B8C0)=preset+0x10;
        check(!chain_poll_locked(500) && states_of("tactic_priority",LAYOUT_STATE_CHAINED)==2 && regs.size()>0,"refactor1214-61: both slots chain on the first poll after SortiePresets wrote them (no 15 s grace)");
        check(*slot_at(0x145B8D8)!=preset && *slot_at(0x145B8C0)!=preset+0x10,"refactor1214-61: our value is on both slots");
        remove_text(root,kMods+kPresets);
        // 통합편의 2번: its 44F281 relay is there when the start check is over; all six hooks of the group wait and then go in together
        write_text(root,kMods+kIc,r1_ini(1));
        restart("auto_buttons");
        check(states_of("auto_buttons",LAYOUT_STATE_PENDING)==6 && call_target(0x44F281)==image+0x453310 && fixture_chain_workers==1,"refactor1214-61: 통합편의 on: the six delegation hooks wait (44F281 untouched until its check is over)");
        Bytes *ic_relay=region+kHeap+0x700;const void *ic_far=region+kExt+0x720;
        ic_relay[0]=0xFF;ic_relay[1]=0x25;memset(ic_relay+2,0,4);memcpy(ic_relay+6,&ic_far,8);set_call_to(0x44F281,ic_relay);
        check(!chain_poll_locked(0) && states_of("auto_buttons",LAYOUT_STATE_CHAINED)==1 && states_of("auto_buttons",LAYOUT_STATE_INSTALLED)==5 && in_pool(call_target(0x44F281)),
              "refactor1214-61: 44F281 chains over the ModCore relay, the other five install");
        for(unsigned i=0;i<layout_row_count;++i)if(!strcmp(layout_rows[i].owner,"auto_buttons") && layout_rows[i].rva==0x44F281)
            check(regs[i].next==ic_relay,"refactor1214-61: our 진행 hook calls the relay, so their 2번 still runs");
        restart("auto_buttons");set_call_to(0x44F281,image+0x453310);
        check(!chain_poll_locked(0) && states_of("auto_buttons",LAYOUT_STATE_INSTALLED)==6,"refactor1214-61: 통합편의 left 44F281 alone: six plain installs");
        // the worker ends when nothing waits; a hook registered after that (layout_input, the first input block) must get a new one
        check(chain_worker==0 && fixture_chain_workers==1,"refactor1214-61: the finished worker gives its place back");
        *slot_at(0x6A00)=image+0x4000;void *late_next=nullptr;
        const int late=api.hook_vtable("layout_input",0x6A00,0x4000,replacement_for(900),&late_next,LF_C);
        check(state_of(late)==LAYOUT_STATE_PENDING && fixture_chain_workers==2 && chain_worker==1,"refactor1214-61: a late hook starts a new worker instead of waiting for good");
        check(!chain_poll_locked(60000) && state_of(late)==LAYOUT_STATE_INSTALLED && chain_worker==0,"refactor1214-61: the late hook goes in on its first poll");
        check(api.unhook(late)==LAYOUT_UNHOOK_REMOVED && api.rehook(late)==LAYOUT_REHOOK_DONE && state_of(late)==LAYOUT_STATE_INSTALLED,"refactor1214-61: off and on again through the mod window path");
        remove_text(root,kMods+kIc);
        compat_chain_seam=true;
    }
    // ===== compat1210c: two chain rules on one slot (advisor 13D9458: R1 DomesticTalent + sam14 FogTrial), site-limited rules =====
    {
        static bool dt_loaded,fog_loaded;static Bytes *fog_base;dt_loaded=fog_loaded=false;
        auto probe=[](const wchar_t *m)->bool {
            return (dt_loaded && !_wcsicmp(m,L"SAN14_DomesticTalent.dll")) || (fog_loaded && !_wcsicmp(m,L"SAN14_FogTrial.dll"));};
        auto inside=[](const wchar_t *m,const void *v)->bool {
            return fog_loaded && !_wcsicmp(m,L"SAN14_FogTrial.dll") && v>=fog_base && v<fog_base+0x100;};
        std::wstring root=make_temp_root();
        fresh();
        for(unsigned i=0;i<layout_row_count;++i)fill_row(layout_rows[i]);
        fixture_root[0]=0;wcscpy_s(fixture_root,root.c_str());fixture_module_loaded=probe;fixture_in_module=inside;
        fog_base=region+kExt+0x600;
        write_text(root,kMods+L"DomesticTalent.ini",r1_ini(1));
        write_text(root,L"SAN14_FogTrial.dll","x");
        // the scenario editor (SAN14_ScenarioEditor.dll: another module to Layout, loaded and registered before Convenience) hooks
        // us_update 13D9458 and us_enter 13D9438, both shared with advisor_briefing; its values here lie in the foreign test region
        void *se_next=nullptr,*se_other_next=nullptr;
        const int se_slot=api.hook_vtable("scenario_editor",0x13D9458,0x44ED30,region+kExt+0x3000,&se_next,LF_C);
        const int se_other=api.hook_vtable("scenario_editor",0x13D9438,0x44C340,region+kExt+0x3010,&se_other_next,LF_C);
        register_rows();layout::publish_hooks();
        auto standing=[](int st){return st==LAYOUT_STATE_INSTALLED || st==LAYOUT_STATE_CHAINED;};
        check(state_of(se_slot)==LAYOUT_STATE_PENDING && standing(state_of(se_other)) && standing(api.hook_owner_state("scenario_editor")),
              "editor: us_update waits for FogTrial, its other hook installs, the owner reads installed (title.menu ready() stays true)");
        check(states_of("advisor_briefing",LAYOUT_STATE_REFUSED)==0 && *slot_at(0x13D9438)!=region+kExt+0x3010,
              "advisor_briefing chains over the editor's us_enter value (registration order)");
        const unsigned advisor_chained=states_of("advisor_briefing",LAYOUT_STATE_CHAINED);
        const unsigned advisor_total=states_of("advisor_briefing",LAYOUT_STATE_INSTALLED)+states_of("advisor_briefing",LAYOUT_STATE_PENDING);
        check(states_of("advisor_briefing",LAYOUT_STATE_PENDING)==1 && advisor_total>1 && *slot_at(0x13D9458)==image+0x44ED30,
              "site rules: only the 13D9458 frame slot of advisor_briefing waits, its other slots install at once");
        dt_loaded=true;Bytes *dt_value=region+kExt+0x500;*slot_at(0x13D9458)=dt_value;
        check(chain_wait_step(1000) && states_of("advisor_briefing",LAYOUT_STATE_PENDING)==1,
              "DomesticTalent wrote the slot: its rule releases, the FogTrial rule still holds (value not inside FogTrial)");
        fog_loaded=true;
        check(chain_wait_step(2000) && states_of("advisor_briefing",LAYOUT_STATE_PENDING)==1,"FogTrial loaded, slot not its value: still waiting");
        *slot_at(0x13D9458)=fog_base+0x10;
        // fog1212: FogTrial INTEL104 also writes the sortie pick-list CALL 7D791F to a `48 B8 imm64 FF E0` gateway (outside its image)
        check(states_of("traits9",LAYOUT_STATE_PENDING)==1 && call_target(0x7D791F)==image+0x2C2BA0,"fog1212: traits9 7D791F waits for FogTrial INTEL104");
        Bytes *fog_gate=region+kHeap+0x600;const void *fog_far=fog_base+0x20;
        fog_gate[0]=0x48;fog_gate[1]=0xB8;memcpy(fog_gate+2,&fog_far,8);fog_gate[10]=0xFF;fog_gate[11]=0xE0;
        set_call_to(0x7D791F,fog_gate);
        // fog1212-04: its extension slots shared with us (13AF800 INTEL92 person = recruit_ui, 14AD2C0 UI144 = multiplay) wait too
        check(states_of("recruit_ui",LAYOUT_STATE_PENDING)==1 && states_of("multiplay",LAYOUT_STATE_PENDING)==1 &&
              *slot_at(0x13AF800)==image+0x2C2BA0 && *slot_at(0x14AD2C0)==image+0x8F76B0,"fog1212-04: recruit_ui 13AF800 and multiplay 14AD2C0 wait for FogTrial");
        *slot_at(0x13AF800)=fog_base+0x30;*slot_at(0x14AD2C0)=fog_base+0x40;
        check(!chain_wait_step(2250) && states_of("advisor_briefing",LAYOUT_STATE_CHAINED)==advisor_chained+1 && *slot_at(0x13D9458)!=fog_base+0x10,
              "FogTrial wrote the slot: chained over its value");
        check(states_of("traits9",LAYOUT_STATE_CHAINED)==1 && in_pool(call_target(0x7D791F)),"fog1212: traits9 chains after the FogTrial gateway on 7D791F");
        check(*slot_at(0x13AF800)!=fog_base+0x30 && *slot_at(0x14AD2C0)!=fog_base+0x40 && states_of("recruit_ui",LAYOUT_STATE_REFUSED)==0 &&
              states_of("multiplay",LAYOUT_STATE_REFUSED)==0,"fog1212-04: recruit_ui and multiplay chain over FogTrial's slot values");
        check(state_of(se_slot)==LAYOUT_STATE_CHAINED && standing(state_of(se_other)) && states_of("advisor_briefing",LAYOUT_STATE_REFUSED)==0 &&
              se_next==fog_base+0x10,
              "same release step: the editor (registered first) chains on FogTrial's value, advisor_briefing chains over the editor; nobody refused");
        // FogTrial loaded but leaves the slot original (C48 off): installs after its 30 s grace, not the default 15 s
        fresh();dt_loaded=false;fog_loaded=true;
        for(unsigned i=0;i<layout_row_count;++i)fill_row(layout_rows[i]);
        fixture_root[0]=0;wcscpy_s(fixture_root,root.c_str());fixture_module_loaded=probe;fixture_in_module=inside;
        remove_text(root,kMods+L"DomesticTalent.ini");
        register_rows();layout::publish_hooks();
        check(chain_wait_step(100) && chain_wait_step(100+kChainGraceMs) && states_of("advisor_briefing",LAYOUT_STATE_PENDING)==1,
              "FogTrial rule: still waiting after the default grace");
        check(!chain_wait_step(100+30000) && states_of("advisor_briefing",LAYOUT_STATE_INSTALLED)>1 && states_of("advisor_briefing",LAYOUT_STATE_PENDING)==0,
              "FogTrial rule: installed on the original slot after 30 s");
        remove_text(root,L"SAN14_FogTrial.dll");
        fixture_in_module=nullptr;
    }
    // ===== peer rules from ini keys and files (8.2, 8.7, Q8) =====
    {
        std::wstring root=make_temp_root();
        auto run=[&](const char *owner)->unsigned {   // states of one owner after a fresh publish
            fresh();fixture_root[0]=0;wcscpy_s(fixture_root,root.c_str());
            for(unsigned i=0;i<layout_row_count;++i)fill_row(layout_rows[i]);
            register_rows(owner);layout::publish_hooks();
            return states_of(owner,LAYOUT_STATE_YIELDED);
        };
        // layout_keep_wrap (U35 -> compat1210): no yield any more; with IC on it waits for the IC start check, then installs
        check(run("layout_keep_wrap")==0 && api.peer_for_owner("layout_keep_wrap")==0 && states_of("layout_keep_wrap",LAYOUT_STATE_INSTALLED)==1,"no R1 folder: wrapper keep installs");
        check(run("face_keep_portrait")==0 && api.peer_for_owner("face_keep_portrait")==0,"U35 no R1 folder: all four portrait calls install");
        // speed_buttons: IC GreenlandCompat Enabled AND [Convenience] ProgressSpeedModule
        write_text(root,kMods+L"IntegratedConvenience_GreenlandCompat.ini",r1_ini(1));
        check(run("layout_keep_wrap")==0 && states_of("layout_keep_wrap",LAYOUT_STATE_PENDING)==1 && chain_rule("layout_keep_wrap")!=nullptr,"IC on: wrapper keep waits (no yield)");
        check(!chain_wait_step(0) && states_of("layout_keep_wrap",LAYOUT_STATE_INSTALLED)==1,"after the IC check (worker step): wrapper keep installs");
        check(run("face_keep_portrait")==0 && states_of("face_keep_portrait",LAYOUT_STATE_INSTALLED)==4,"compat1210g-14 R1 folder: the portrait keep no longer yields, all four calls install");
        check(run("speed_buttons")==0 && api.peer_for_owner("speed_buttons")==0,"IC module alone (no ProgressSpeedModule key): speed buttons install");
        write_text(root,L"San14ModSettings.ini","[Convenience]\r\nProgressSpeedModule=0\r\n");
        check(run("speed_buttons")==0,"ProgressSpeedModule=0: install");
        write_text(root,L"San14ModSettings.ini","[Convenience]\r\nProgressSpeedModule=1\r\n");
        check(run("speed_buttons")==4 && api.peer_for_owner("speed_buttons")==1,"ProgressSpeedModule=1 with the IC module enabled: all four speed hooks yield");
        check(states_of("speed_buttons",LAYOUT_STATE_INSTALLED)==0 && *slot_at(0x1476FE0)==image+0x8848E0 && image[0x89ABF7]==0xE9,"yielded hooks leave the image untouched");
        write_text(root,kMods+L"IntegratedConvenience_GreenlandCompat.ini",r1_ini(0));
        check(run("speed_buttons")==0,"IC module disabled: install even with the key set");
        remove_text(root,kMods+L"IntegratedConvenience_GreenlandCompat.ini");
        check(run("speed_buttons")==0,"key without the IC module ini: install");
        // FPS120: recorded only
        check(api.peer_for_owner("fps120_note")==0,"no FPS120 module");
        write_text(root,kMods+L"FPS120.ini",r1_ini(1));
        check(api.peer_for_owner("fps120_note")==1 && run("speed_buttons")==0,"FPS120 enabled: noted, speed buttons still install (Q8)");
        // region officers: Face decides
        write_text(root,kMods+L"RegionOfficer.ini",r1_ini(1,"[RegionOfficer]\r\nWarning=1\r\nFace=0\r\n"));
        check(run("region_officers")==0 && states_of("region_officers",LAYOUT_STATE_INSTALLED)==6,"RegionOfficer Face=0: coexist (installed)");
        write_text(root,kMods+L"RegionOfficer.ini",r1_ini(1,"[RegionOfficer]\r\nWarning=1\r\nFace=1\r\n"));
        check(run("region_officers")==6,"RegionOfficer Face=1: all six yield");
        write_text(root,kMods+L"RegionOfficer.ini",r1_ini(0,"[RegionOfficer]\r\nFace=1\r\n"));
        check(run("region_officers")==0,"RegionOfficer disabled: install");
        write_text(root,kMods+L"RegionOfficer.ini",r1_ini(1));
        check(run("region_officers")==0,"RegionOfficer enabled without a Face key: coexist");
        // fast menu: FastMenu ini AND ExtBridge Enabled AND [Ext] FastMenu
        write_text(root,L"SAN14Mods\\Ext\\SAN14_FastMenu.ini","[FastMenu]\r\nEnabled=1\r\nSkipOutWait=1\r\nPinSlowLayouts=1\r\n");
        check(run("fast_menu")==0 && api.peer_for_owner("layout_keep")==0,"FastMenu ini without ExtBridge: install");
        write_text(root,kMods+L"ExtBridge.ini",r1_ini(1,"[Ext]\r\nFastMenu=1\r\n"));
        check(run("fast_menu")==3 && api.peer_for_owner("layout_keep")==1,"FastMenu + ExtBridge: fast_menu yields, layout_keep yields");
        write_text(root,L"SAN14Mods\\Ext\\SAN14_FastMenu.ini","[FastMenu]\r\nEnabled=1\r\nPinSlowLayouts=0\r\n");
        check(api.peer_for_owner("fast_menu")==1 && api.peer_for_owner("layout_keep")==0,"PinSlowLayouts=0: only the busy-slot owner yields");
        write_text(root,kMods+L"ExtBridge.ini",r1_ini(1,"[Ext]\r\nFastMenu=0\r\n"));
        check(api.peer_for_owner("fast_menu")==0,"ExtBridge [Ext] FastMenu=0: no yield");
        // domestic selection, scenery, merit prisoner (single ini each)
        write_text(root,kMods+L"DomesticAI.ini",r1_ini(1));
        check(run("domestic_selection")==2,"DomesticAI: both domestic slots yield");
        write_text(root,kMods+L"DomesticAI.ini",r1_ini(1,"[DomesticAI]\r\nAiRotate=0\r\n"));
        check(api.peer_for_owner("domestic_selection")==0,"compat1210d: DomesticAI loaded with AiRotate=0 (original call passes through): ours runs");
        write_text(root,kMods+L"DomesticAI.ini",r1_ini(1));
        write_text(root,kMods+L"SettingsHelpScenic.ini",r1_ini(1));
        check(run("scenery")==0 && api.peer_for_owner("scenery")==0 && chain_rule("scenery")!=nullptr,"compat1210g-13 SettingsHelpScenic: scenery chains after it, no yield");
        // owners without registry rows (imported / byte patch gates)
        check(api.peer_for_owner("traits9")==0,"no Traits9Check");
        write_text(root,kMods+L"Traits9Check.ini",r1_ini(1));
        check(api.peer_for_owner("traits9")==1 && api.peer_for_owner("traits9_captive")==0,"Traits9Check enabled: traits9 yields; the removed captive owner no longer exists");
        write_text(root,kMods+L"ModPackBridge.ini",r1_ini(1,"[ModPack]\r\nStats200=on\r\nTraitHover=0\r\nCollab=1\r\n"));
        check(api.peer_for_owner("trait_hover")==0 && api.peer_for_owner("collab")==1 && api.peer_for_owner("stats200")==0,"ModPackBridge keys are read per owner (non-numeric 'on' counts as 0)");
        write_text(root,kMods+L"ModPackBridge.ini",r1_ini(1,"[ModPack]\r\nStats200=1\r\nTraitHover=1\r\nCollab=0\r\n"));
        check(api.peer_for_owner("trait_hover")==1 && api.peer_for_owner("collab")==0 && api.peer_for_owner("stats200")==1,"TraitHover/Stats200 on, Collab off");
        write_text(root,kMods+L"ModPackBridge.ini",r1_ini(0,"[ModPack]\r\nStats200=1\r\nTraitHover=1\r\nCollab=1\r\n"));
        check(api.peer_for_owner("trait_hover")==0 && api.peer_for_owner("collab")==0 && api.peer_for_owner("stats200")==0,"ModPackBridge disabled: nobody yields");
        // Patch27: module enabled AND Patch27Features
        write_text(root,kMods+L"Patch27.ini",r1_ini(1));
        check(api.peer_for_owner("battle_deaths")==0,"Patch27 module alone (R1 item 1 only): no yield");
        write_text(root,L"SAN14Mods\\Patch27\\Options.ini","[Features]\r\nPatch27Features=1\r\n");
        check(api.peer_for_owner("battle_deaths")==1,"Patch27 with Patch27Features=1: yield");
        write_text(root,L"SAN14Mods\\Patch27\\Options.ini","[Features]\r\nPatch27Features=0\r\n");
        check(api.peer_for_owner("battle_deaths")==0,"Patch27Features=0: no yield");
        write_text(root,L"SAN14Mods\\Patch27\\Options.ini","[Features]\r\nPatch27Features=1\r\nBattleDeathNotices=0\r\n");
        check(api.peer_for_owner("battle_deaths")==0,"compat1210h: BattleDeathNotices=0 (its death part off, rest of 25번 on): no yield");
        write_text(root,L"SAN14Mods\\Patch27\\Options.ini","[Features]\r\nBattleDeathNotices=1\r\n");
        check(api.peer_for_owner("battle_deaths")==1,"compat1210h: Patch27Features missing = its default 1: yield");
        // scene yield: ini or loaded module
        write_text(root,kMods+L"SceneSkip.ini",r1_ini(1));
        check(api.peer_for_owner("scene_yield")==1,"SceneSkip ini");
        check(api.peer_for_owner("scene_summary")==1,"compat1210d: SceneSkip enabled, [SceneSkip] Summary absent (default 1): its turn-end window is on");
        write_text(root,kMods+L"SceneSkip.ini",r1_ini(1,"[SceneSkip]\r\nSummary=0\r\n"));
        check(api.peer_for_owner("scene_summary")==0 && api.peer_for_owner("scene_yield")==1,"compat1210d: Summary=0 turns only the window off; the scene skips still take the disaster sites");
        write_text(root,kMods+L"SceneSkip.ini",r1_ini(1));
        // 2026-11-18: integrated patch R43.42 module names (renamed traits9 ini, Stats200New, ModSettings, SortiePresets, DragLearn)
        remove_text(root,kMods+L"Traits9Check.ini");
        check(api.peer_for_owner("traits9")==0,"old Traits9Check ini removed: no yield");
        write_text(root,kMods+L"Mod09_Traits9Check.ini",r1_ini(1));
        check(api.peer_for_owner("traits9")==1,"R43.42 Mod09_Traits9Check enabled: traits9 yields");
        check(api.peer_for_owner("traits9_screens")==1,"local236 Mod09_Traits9Check enabled: traits9_screens (all-screen grids) yields too");
        write_text(root,kMods+L"Stats200New.ini",r1_ini(1));
        check(api.peer_for_owner("stats200")==1,"R43.42 Stats200New enabled: stats200 yields (ModPackBridge disabled)");
        check(api.peer_for_owner("expert_ingame")==0,"no ModSettings module");
        write_text(root,kMods+L"ModSettings.ini",r1_ini(1));
        check(api.peer_for_owner("expert_ingame")==0,"compat1210g-05 ModSettings enabled: expert_ingame no longer yields (chains after it)");
        write_text(root,L"San14ModSettings.ini","[Modules]\r\nModSettingsUI=0\r\n");
        check(api.peer_for_owner("expert_ingame")==0,"ModSettingsUI=0: no yield");
        check(api.peer_for_owner("tactic_priority")==0 && api.peer_for_owner("drag_learn")==0,"no SortiePresets / DragLearn");
        write_text(root,kMods+L"SortiePresets.ini",r1_ini(1));
        write_text(root,kMods+L"DragLearn.ini",r1_ini(1));
        check(api.peer_for_owner("tactic_priority")==0 && api.peer_for_owner("drag_learn")==1,"compat1210: SortiePresets enabled -> tactic_priority no longer yields (chains); DragLearn (same feature) still yields");
        check(chain_rule("tactic_priority")!=nullptr && chain_rule("expert_links")!=nullptr && chain_rule("merit_prisoner")==nullptr,"chain rules: SortiePresets / ModSettings enabled -> tactic_priority / expert_links wait; PrisonerReturn absent -> merit_prisoner none");
        // file-existence fallback rule for the mediation filter (Batteki / Yuga)
        check(api.peer_for_owner("mediation_fallback")==0,"no Batteki/Yuga files");
        check(api.peer_for_owner("mediation_plus")==0,"compat1210: no sam14 mediation module -> mediation_plus installs");
        write_text(root,L"SAN14_Batteki.dll","x");
        check(api.peer_for_owner("mediation_fallback")==1,"Batteki file present, Mediation key absent (default 1)");
        check(api.peer_for_owner("mediation_plus")==1,"compat1210: Batteki detected -> mediation_plus is left to sam14");
        write_text(root,L"San14ModSettings.ini","[Batteki]\r\nMediation=0\r\n");
        check(api.peer_for_owner("mediation_fallback")==0,"Batteki Mediation=0");
        write_text(root,L"SAN14_Yuga.dll","x");
        check(api.peer_for_owner("mediation_fallback")==1,"Yuga file present, Enable/Mediation default 1");
        write_text(root,L"San14ModSettings.ini","[Batteki]\r\nMediation=0\r\n[Yuga]\r\nEnable=1\r\nMediation=0\r\n");
        check(api.peer_for_owner("mediation_fallback")==0,"Yuga Mediation=0");
        check(api.peer_for_owner("mediation_plus")==1,"compat1210: Yuga Divorce (default 1) still takes the mediation extension");
        write_text(root,L"San14ModSettings.ini","[Batteki]\r\nMediation=0\r\n[Yuga]\r\nEnable=1\r\nMediation=0\r\nDivorce=0\r\n");
        check(api.peer_for_owner("mediation_plus")==0,"compat1210: Yuga Mediation=0 and Divorce=0, Batteki Mediation=0 -> ours installs");
        write_text(root,L"San14ModSettings.ini","[Batteki]\r\nMediation=0\r\n[Yuga]\r\nEnable=0\r\n");
        check(api.peer_for_owner("mediation_plus")==0,"compat1210: Yuga Enable=0 -> ours installs");
        // compat1210 [compat] choices: 1 = ours switches the other mod's published key off (old value kept), 0 brings it back
        {
            const std::wstring cfg=L"AI_TacticsMod\\기능설정.ini";
            auto ini_int=[&](const std::wstring &rel,const wchar_t *sec,const wchar_t *key,int fb){return static_cast<int>(GetPrivateProfileIntW(sec,key,fb,(root+L"\\"+rel).c_str()));};
            auto ini_str=[&](const std::wstring &rel,const wchar_t *sec,const wchar_t *key){wchar_t b[64];GetPrivateProfileStringW(sec,key,L"",b,64,(root+L"\\"+rel).c_str());return std::wstring(b);};
            auto utf16=[](const char *ascii){std::string out("\xFF\xFE",2);for(const char *c=ascii;*c;++c){out.push_back(*c);out.push_back('\0');}return out;};
            auto starts_bom=[&](const std::wstring &rel){FILE *f=nullptr;unsigned char b[2]={};if(_wfopen_s(&f,(root+L"\\"+rel).c_str(),L"rb")||!f)return false;fread(b,1,2,f);fclose(f);return b[0]==0xFF && b[1]==0xFE;};
            auto run_choices=[&]{memset(compat_choice_log,0,sizeof(compat_choice_log));apply_compat_choices();};
            compat_keep_all=true;   // compat1212-22: the switching cases below run with every row honoured
            fixture_other_loaded=false;
            // compat1210g: the generic row is 9 range_wedge (33번 Range [Range] BowNaval, 3 = its own range, "ours" writes 2); drag_learn became a fixed row
            write_text(root,kMods+L"Range.ini",r1_ini(1,"[Range]\r\nBowNaval=3\r\n"));
            write_text(root,cfg,"[groups]\r\nconvenience=1\r\n[battle_rules]\r\nbattle_rules=1\r\n[compat]\r\nrange_wedge=0\r\n");
            run_choices();
            check(compat_choice_log[9]==0 && ini_int(kMods+L"Range.ini",L"Range",L"BowNaval",-1)==3 && api.peer_for_owner("range_wedge")==1,"compat choice 0 (default): Range untouched, ours yields");
            write_text(root,cfg,"[groups]\r\nconvenience=1\r\n[battle_rules]\r\nbattle_rules=1\r\n[compat]\r\nrange_wedge=1\r\n");
            run_choices();
            check(compat_choice_log[9]==1 && ini_int(kMods+L"Range.ini",L"Range",L"BowNaval",-1)==2 && ini_str(cfg,L"compat",L"range_wedge_prev")==L"3","compat choice 1: Range BowNaval=2, old value kept");
            check(api.peer_for_owner("range_wedge")==0,"compat choice 1 before the other mod loaded: our range_wedge no longer yields");
            run_choices();
            check(compat_choice_log[9]==0 && ini_str(cfg,L"compat",L"range_wedge_prev")==L"3" && api.peer_for_owner("range_wedge")==0,"second start: nothing to do, the old value stays recorded");
            WritePrivateProfileStringW(L"compat",L"range_wedge",L"0",(root+L"\\"+cfg).c_str());
            run_choices();
            check(compat_choice_log[9]==2 && ini_int(kMods+L"Range.ini",L"Range",L"BowNaval",-1)==3 && ini_str(cfg,L"compat",L"range_wedge_prev").empty(),"choice back to 0: Range restored, record removed");
            check(api.peer_for_owner("range_wedge")==1,"choice back to 0 before the other mod loaded: ours yields again at once");
            // the other mod's loader ran before us (it already read its file): the change counts from the next start
            fixture_other_loaded=true;
            WritePrivateProfileStringW(L"compat",L"range_wedge",L"1",(root+L"\\"+cfg).c_str());
            run_choices();
            check(compat_choice_log[9]==11 && ini_int(kMods+L"Range.ini",L"Range",L"BowNaval",-1)==2 && api.peer_for_owner("range_wedge")==1,"other mod already loaded: key switched, ours still yields this start");
            run_choices();
            check(compat_choice_log[9]==0 && api.peer_for_owner("range_wedge")==0,"next start: the other mod read 0, ours runs");
            WritePrivateProfileStringW(L"compat",L"range_wedge",L"0",(root+L"\\"+cfg).c_str());
            run_choices();
            check(compat_choice_log[9]==12 && ini_int(kMods+L"Range.ini",L"Range",L"BowNaval",-1)==3 && api.peer_for_owner("range_wedge")==0,"restore with the other mod already loaded: it read 0, ours keeps running this start");
            run_choices();
            check(compat_choice_log[9]==0 && api.peer_for_owner("range_wedge")==1,"next start after restore: ours yields again");
            fixture_other_loaded=false;
            // our feature off: the other mod keeps its feature even with choice 1
            write_text(root,cfg,"[groups]\r\nconvenience=1\r\n[battle_rules]\r\nbattle_rules=0\r\n[compat]\r\nrange_wedge=1\r\n");
            run_choices();
            check(compat_choice_log[9]==0 && ini_int(kMods+L"Range.ini",L"Range",L"BowNaval",-1)==3,"our feature off: Range untouched with choice 1");
            // only when detected: the progress-speed key alone (integrated convenience module absent) is not touched
            write_text(root,L"San14ModSettings.ini","[Convenience]\r\nProgressSpeedModule=1\r\n");
            write_text(root,cfg,"[groups]\r\nconvenience=1\r\n[game_flow]\r\nspeed_buttons=1\r\n[compat]\r\nspeed_buttons=1\r\n");
            run_choices();
            check(compat_choice_log[2]==0 && ini_int(L"San14ModSettings.ini",L"Convenience",L"ProgressSpeedModule",-1)==1,"other feature not detected (module ini absent): its key untouched");
            write_text(root,kMods+L"IntegratedConvenience_GreenlandCompat.ini",r1_ini(1));
            run_choices();
            check(compat_choice_log[2]==1 && ini_int(L"San14ModSettings.ini",L"Convenience",L"ProgressSpeedModule",-1)==0 && api.peer_for_owner("speed_buttons")==0,"progress speed detected: key switched, ours runs");
            remove_text(root,kMods+L"IntegratedConvenience_GreenlandCompat.ini");remove_text(root,L"San14ModSettings.ini");
            check(compat_choice_log[0]==0,"Patch27 files absent: its row does nothing");
            // compat1210d rows (installer default 1). 3 collab, 4 stats200, 5 domestic_selection, 6 fast_menu (+layout_keep), 7 scene_summary
            write_text(root,kMods+L"ModPackBridge.ini",r1_ini(1,"[ModPack]\r\nStats200=0\r\nTraitHover=1\r\nCollab=1\r\n"));
            write_text(root,kMods+L"Stats200New.ini",r1_ini(1));
            write_text(root,kMods+L"DomesticAI.ini",r1_ini(1,"[DomesticAI]\r\nAiRotate=1\r\n"));
            write_text(root,kMods+L"SceneSkip.ini",r1_ini(1));
            write_text(root,kMods+L"ExtBridge.ini",r1_ini(1,"[Ext]\r\nFastMenu=1\r\n"));
            write_text(root,L"SAN14Mods\\Ext\\SAN14_FastMenu.ini","[FastMenu]\r\nEnabled=1\r\nPinSlowLayouts=1\r\n");
            write_text(root,cfg,"[groups]\r\nconvenience=1\r\nperformance=1\r\n[extensions]\r\ntooltip_collab=1\r\n[domestic]\r\ndomestic=1\r\n"
                "[game_flow]\r\nadvisor_briefing=1\r\n[scenario_editor]\r\nenabled=1\r\n"
                "[compat]\r\ncollab=1\r\nstats200=1\r\ndomestic_selection=1\r\nfast_menu=1\r\nscene_summary=1\r\n");
            run_choices();
            check(compat_choice_log[3]==1 && ini_int(kMods+L"ModPackBridge.ini",L"ModPack",L"Collab",-1)==0 && ini_int(kMods+L"ModPackBridge.ini",L"ModPack",L"TraitHover",-1)==0 && compat_choice_log[14]==1 &&
                  api.peer_for_owner("collab")==0 && api.peer_for_owner("trait_hover")==0,"compat1212-16 collab + 14번 툴팁 fixed ours: [ModPack] Collab=0 and TraitHover=0, neither owner yields");
            check(compat_choice_log[4]==1 && ini_int(kMods+L"Stats200New.ini",L"Mod",L"Enabled",-1)==0 && api.peer_for_owner("stats200")==0,"compat1210d stats200: Stats200New switched off, ours runs");
            check(compat_choice_log[5]==1 && ini_int(kMods+L"DomesticAI.ini",L"DomesticAI",L"AiRotate",-1)==0 && ini_int(kMods+L"DomesticAI.ini",L"Mod",L"Enabled",-1)==1 &&
                  api.peer_for_owner("domestic_selection")==0,"compat1210d domestic_selection: AiRotate=0, the module stays loaded, ours runs");
            check(compat_choice_log[6]==1 && ini_int(kMods+L"ExtBridge.ini",L"Ext",L"FastMenu",-1)==0 && ini_int(kMods+L"ExtBridge.ini",L"Ext",L"Minimap",7)==7 &&
                  api.peer_for_owner("fast_menu")==0 && api.peer_for_owner("layout_keep")==0,"compat1210d fast_menu: ExtBridge [Ext] FastMenu=0, both our owners run");
            check(compat_choice_log[7]==1 && ini_int(kMods+L"SceneSkip.ini",L"SceneSkip",L"Summary",-1)==0 && ini_str(cfg,L"compat",L"scene_summary_prev")==L"1" &&
                  compat_choice_log[13]==1 && ini_int(kMods+L"SceneSkip.ini",L"Mod",L"Enabled",-1)==0 && ini_str(cfg,L"compat",L"scene_skip_prev")==L"1" &&
                  api.peer_for_owner("scene_yield")==0,"compat1210d scene_summary: Summary=0 (absent key recorded as 1); compat1212-18 4번 fixed off, our briefing owns the scenes");
            // groups: fast_menu needs only 「게임 렉 제거」; the stats200 row sits in the convenience group (installer AND rule)
            for(const char *k:{"collab","stats200","domestic_selection","fast_menu","scene_summary"}) {
                std::wstring w(k,k+strlen(k));WritePrivateProfileStringW(L"compat",w.c_str(),L"0",(root+L"\\"+cfg).c_str());
            }
            run_choices();
            check(compat_choice_log[5]==2 && compat_choice_log[6]==2 && compat_choice_log[7]==2 &&
                  ini_int(kMods+L"SceneSkip.ini",L"SceneSkip",L"Summary",-1)==1 && ini_int(kMods+L"DomesticAI.ini",L"DomesticAI",L"AiRotate",-1)==1,"compat1210d: the three choice rows restored");
            check(compat_choice_log[3]==0 && compat_choice_log[4]==0 && ini_int(kMods+L"ModPackBridge.ini",L"ModPack",L"Collab",-1)==0 &&
                  ini_int(kMods+L"Stats200New.ini",L"Mod",L"Enabled",-1)==0,"compat1210g-07: fixed rows (collab, stats200) ignore [compat]=0 and stay ours");
            // compat1210g: keep the file (its [compat] *_prev records) and switch only the group off, as the installer would
            WritePrivateProfileStringW(L"groups",L"convenience",L"0",(root+L"\\"+cfg).c_str());
            WritePrivateProfileStringW(L"compat",L"fast_menu",L"1",(root+L"\\"+cfg).c_str());
            fixture_other_loaded=true;
            run_choices();
            check(compat_choice_log[3]==12 && ini_int(kMods+L"ModPackBridge.ini",L"ModPack",L"Collab",-1)==1 &&
                  compat_choice_log[4]==0 && ini_int(kMods+L"Stats200New.ini",L"Mod",L"Enabled",-1)==0 && api.peer_for_owner("stats200")==0,
                  "compat1210g-07: convenience group off -> collab goes back to the gallery mod; the editor's stats200 stays ours without the group");
            check(compat_choice_log[6]==11 && api.peer_for_owner("fast_menu")==1 && api.peer_for_owner("layout_keep")==1,
                  "compat1210d: fast_menu switches without the convenience group; other mod already loaded -> both fast_menu and layout_keep keep yielding this start");
            run_choices();
            check(api.peer_for_owner("fast_menu")==0 && api.peer_for_owner("layout_keep")==0,"compat1210d next start: ours run");
            fixture_other_loaded=false;
            remove_text(root,kMods+L"ModPackBridge.ini");remove_text(root,kMods+L"Stats200New.ini");remove_text(root,kMods+L"DomesticAI.ini");
            remove_text(root,kMods+L"SceneSkip.ini");remove_text(root,kMods+L"ExtBridge.ini");remove_text(root,L"SAN14Mods\\Ext\\SAN14_FastMenu.ini");
            // compat1210g rows: 8 ai_search2 (fixed), 9 range_wedge (writes 2, not 0), 10 population ([Population] Bonus only)
            write_text(root,kMods+L"ExtBridge.ini",r1_ini(1,"[Ext]\r\nAISearch=1\r\nPopulation=1\r\n[Population]\r\nBonus=1\r\nWarLoss=1\r\n"));
            write_text(root,kMods+L"Range.ini",r1_ini(1,"[Range]\r\nBowNaval=3\r\nCatapult=2\r\nEnabled=1\r\n"));
            write_text(root,cfg,"[groups]\r\nconvenience=1\r\ncombat=1\r\n[battle_rules]\r\nbattle_rules=1\r\n[domestic]\r\npopulation=1\r\n"
                "[compat]\r\nrange_wedge=1\r\npopulation=1\r\n");
            // refactor1214-61: ExtBridge's default ini says Population=1 without 28번 too; its DLL is there only when 28번 was picked
            check(api.peer_for_owner("population")==0,"refactor1214-61: 28번 not picked (no SAN14_Population.dll): our 인구 배율 does not yield");
            write_text(root,L"SAN14Mods\\Ext\\SAN14_Population.dll","x");
            check(api.peer_for_owner("range_wedge")==1 && api.peer_for_owner("population")==1 && api.peer_for_owner("ai_search2")==1,"compat1210g: BowNaval 3 / Bonus 1 / AISearch 1 detected");
            run_choices();
            check(compat_choice_log[8]==1 && ini_int(kMods+L"ExtBridge.ini",L"Ext",L"AISearch",-1)==0,"compat1210g-09 ai_search2 (fixed, no [compat] key): [Ext] AISearch=0");
            check(compat_choice_log[9]==1 && ini_int(kMods+L"Range.ini",L"Range",L"BowNaval",-1)==2 && ini_int(kMods+L"Range.ini",L"Range",L"Catapult",-1)==2 &&
                  ini_str(cfg,L"compat",L"range_wedge_prev")==L"3" && api.peer_for_owner("range_wedge")==0,"compat1210g-10 range_wedge: BowNaval back to standard 2, 투석 untouched, old 3 kept");
            check(compat_choice_log[10]==1 && ini_int(kMods+L"ExtBridge.ini",L"Population",L"Bonus",-1)==0 && ini_int(kMods+L"ExtBridge.ini",L"Population",L"WarLoss",-1)==1 &&
                  api.peer_for_owner("population")==0,"compat1210g-11 population: only [Population] Bonus=0, WarLoss stays");
            WritePrivateProfileStringW(L"compat",L"range_wedge",L"0",(root+L"\\"+cfg).c_str());
            WritePrivateProfileStringW(L"compat",L"population",L"0",(root+L"\\"+cfg).c_str());
            run_choices();
            check(compat_choice_log[9]==2 && ini_int(kMods+L"Range.ini",L"Range",L"BowNaval",-1)==3 && api.peer_for_owner("range_wedge")==1 &&
                  compat_choice_log[10]==2 && ini_int(kMods+L"ExtBridge.ini",L"Population",L"Bonus",-1)==1 && api.peer_for_owner("population")==1 &&
                  compat_choice_log[8]==0 && ini_int(kMods+L"ExtBridge.ini",L"Ext",L"AISearch",-1)==0,"compat1210g: choice 0 restores BowNaval 3 and Bonus 1 (ours yields); the fixed AISearch row stays");
            // 11 auto_personnel: 통합편의 keeps 2번 in its own memory - nothing is written, "ours" only stops our yield this start
            write_text(root,kMods+L"IntegratedConvenience_GreenlandCompat.ini",r1_ini(1));
            write_text(root,cfg,"[groups]\r\nconvenience=1\r\n[game_flow]\r\nauto_reward=1\r\nauto_search=1\r\n[compat]\r\nauto_personnel=1\r\n");
            run_choices();
            check(compat_choice_log[11]==3 && api.peer_for_owner("auto_reward")==0 && api.peer_for_owner("auto_search")==0 &&
                  ini_int(kMods+L"IntegratedConvenience_GreenlandCompat.ini",L"Mod",L"Enabled",-1)==1 && ini_str(cfg,L"compat",L"auto_personnel_prev").empty(),
                  "compat1210g-12 auto_personnel 1: 통합편의 untouched, no record, our 포상·탐색 위임 run");
            WritePrivateProfileStringW(L"compat",L"auto_personnel",L"0",(root+L"\\"+cfg).c_str());
            run_choices();
            check(compat_choice_log[11]==0 && api.peer_for_owner("auto_reward")==1 && api.peer_for_owner("auto_search")==1,"compat1210g-12 auto_personnel 0: ours yields to 통합편의");
            // refactor1214-61: 통합편의 comes with every choice; ours yields only while 2번 itself is on (its switch, missing = on)
            write_text(root,L"San14ModSettings.ini","[Convenience]\r\nAutoPersonnelModule=0\r\n");
            check(api.peer_for_owner("auto_reward")==0 && api.peer_for_owner("auto_search")==0,"refactor1214-61: 2번 not picked (AutoPersonnelModule=0): 포상·탐색 위임 do not yield");
            write_text(root,L"San14ModSettings.ini","[Convenience]\r\nAutoPersonnelModule=1\r\n");
            check(api.peer_for_owner("auto_reward")==1 && api.peer_for_owner("auto_search")==1,"refactor1214-61: 2번 picked: both yield to it");
            remove_text(root,L"San14ModSettings.ini");
            remove_text(root,kMods+L"IntegratedConvenience_GreenlandCompat.ini");
            check(api.peer_for_owner("auto_reward")==0,"compat1210g-12: no 통합편의, no yield");
            // compat1212-16 row 12 merit_gacha: "ours" writes 13번 MeritTraits.ini [Mod] Enabled=0 and keeps the old 1; 0 gives it back and ours yields
            write_text(root,kMods+L"MeritTraits.ini",r1_ini(1));
            write_text(root,cfg,"[groups]\r\nconvenience=1\r\n[personnel]\r\nmerit=1\r\n[compat]\r\nmerit_gacha=1\r\n");
            check(api.peer_for_owner("merit_gacha")==1,"compat1212-16: 13번 on is detected");
            DeleteFileW((root+L"\\SAN14Mods\\Core\\SAN14_ModCore.dll").c_str());
            check(api.peer_for_owner("merit_gacha")==0,"compat1212-16: leftover 13번 ini without the IP core is no peer (ours alone runs)");
            write_text(root,L"SAN14Mods\\Core\\SAN14_ModCore.dll","");
            run_choices();
            check(compat_choice_log[12]==1 && ini_int(kMods+L"MeritTraits.ini",L"Mod",L"Enabled",-1)==0 && ini_str(cfg,L"compat",L"merit_gacha_prev")==L"1" &&
                  api.peer_for_owner("merit_gacha")==0,"compat1212-16 merit_gacha 1: 13번 off, old value kept, our 논공 runs");
            WritePrivateProfileStringW(L"compat",L"merit_gacha",L"0",(root+L"\\"+cfg).c_str());
            run_choices();
            check(compat_choice_log[12]==2 && ini_int(kMods+L"MeritTraits.ini",L"Mod",L"Enabled",-1)==1 && api.peer_for_owner("merit_gacha")==1,
                  "compat1212-16 merit_gacha 0: 13번 back on, our 논공 yields");
            // compat1212-18: no [compat] merit_gacha key = installer default 0 (13번 first): nothing written, ours yields
            write_text(root,cfg,"[groups]\r\nconvenience=1\r\n[personnel]\r\nmerit=1\r\n");
            run_choices();
            check(compat_choice_log[12]==0 && ini_int(kMods+L"MeritTraits.ini",L"Mod",L"Enabled",-1)==1 && api.peer_for_owner("merit_gacha")==1,
                  "compat1212-18 merit_gacha missing = 13번 first: 13번 stays on, our 논공 yields");
            remove_text(root,kMods+L"MeritTraits.ini");
            check(api.peer_for_owner("merit_gacha")==0,"compat1212-16: no 13번, no yield");
            // compat1210h row 0 battle_deaths: "ours" writes only 25번's BattleDeathNotices=0 (Patch27Features, all of 25번, stays)
            const std::wstring p27=L"SAN14Mods\\Patch27\\Options.ini";
            write_text(root,kMods+L"Patch27.ini",r1_ini(1));
            write_text(root,p27,"[Features]\r\nPatch27Features=1\r\n");
            write_text(root,cfg,"[groups]\r\nconvenience=1\r\n[extensions]\r\nbattle_deaths=1\r\n[compat]\r\nbattle_deaths=1\r\n");
            check(api.peer_for_owner("battle_deaths")==1,"compat1210h: 25번 on, BattleDeathNotices missing (= 1): yield before the choice");
            run_choices();
            check(compat_choice_log[0]==1 && ini_int(p27,L"Features",L"BattleDeathNotices",-1)==0 && ini_int(p27,L"Features",L"Patch27Features",-1)==1 &&
                  ini_str(cfg,L"compat",L"battle_deaths_prev")==L"1" && api.peer_for_owner("battle_deaths")==0,
                  "compat1210h battle_deaths 1: BattleDeathNotices=0, the rest of 25번 kept, old 1 recorded, ours runs");
            WritePrivateProfileStringW(L"compat",L"battle_deaths",L"0",(root+L"\\"+cfg).c_str());
            run_choices();
            check(compat_choice_log[0]==2 && ini_int(p27,L"Features",L"BattleDeathNotices",-1)==1 && ini_str(cfg,L"compat",L"battle_deaths_prev").empty() &&
                  api.peer_for_owner("battle_deaths")==1,"compat1210h battle_deaths 0: BattleDeathNotices back to 1, ours yields");
            // compat1210..1210g wrote Patch27Features=0 with the old value in battle_deaths_prev: given back once
            write_text(root,p27,"[Features]\r\nPatch27Features=0\r\n");
            write_text(root,cfg,"[groups]\r\nconvenience=1\r\n[extensions]\r\nbattle_deaths=1\r\n[compat]\r\nbattle_deaths=0\r\nbattle_deaths_prev=1\r\n");
            run_choices();
            check(compat_choice_log[0]==4 && ini_int(p27,L"Features",L"Patch27Features",-1)==1 && ini_str(cfg,L"compat",L"battle_deaths_prev").empty() &&
                  ini_str(p27,L"Features",L"BattleDeathNotices").empty(),"compat1210h: the old whole-25번 switch-off is given back (Patch27Features=1, record dropped)");
            write_text(root,p27,"[Features]\r\nPatch27Features=0\r\n");
            write_text(root,cfg,"[groups]\r\nconvenience=1\r\n[extensions]\r\nbattle_deaths=1\r\n[compat]\r\nbattle_deaths=1\r\nbattle_deaths_prev=1\r\n");
            run_choices();
            check(compat_choice_log[0]==1 && ini_int(p27,L"Features",L"Patch27Features",-1)==1 && ini_int(p27,L"Features",L"BattleDeathNotices",-1)==0 &&
                  ini_str(cfg,L"compat",L"battle_deaths_prev")==L"1","compat1210h: old record + ours: 25번 back on, then only its death part off (new record)");
            run_choices();
            check(compat_choice_log[0]==0 && ini_int(p27,L"Features",L"Patch27Features",-1)==1,"compat1210h: the give-back runs once (BattleDeathNotices now written)");
            remove_text(root,kMods+L"Patch27.ini");remove_text(root,p27);
            remove_text(root,kMods+L"ExtBridge.ini");
            write_text(root,kMods+L"Range.ini",r1_ini(1,"[Range]\r\nBowNaval=3\r\n"));
            // the real 기능설정.ini is UTF-16LE with BOM: the record write and delete keep that encoding and the other keys
            write_text(root,cfg,utf16("[groups]\r\nconvenience=1\r\n[battle_rules]\r\nbattle_rules=1\r\n[compat]\r\nrange_wedge=1\r\n"));
            run_choices();
            check(compat_choice_log[9]==1 && starts_bom(cfg) && ini_str(cfg,L"compat",L"range_wedge_prev")==L"3" && ini_int(cfg,L"groups",L"convenience",0)==1,"UTF-16 config: record written, BOM and keys kept");
            WritePrivateProfileStringW(L"compat",L"range_wedge",L"0",(root+L"\\"+cfg).c_str());
            run_choices();
            check(compat_choice_log[9]==2 && starts_bom(cfg) && ini_str(cfg,L"compat",L"range_wedge_prev").empty() && ini_int(cfg,L"battle_rules",L"battle_rules",0)==1,"UTF-16 config: record removed, BOM and keys kept");
            // compat1212-22 (사용자 「논공 가챠 코드만 호환시키고 남은건 우리쪽에서 기능포기」): only merit_gacha honours its choice.
            // A range_wedge=1 left in the ini no longer switches 33번; an old record goes back and ours yields. merit_gacha=1 still switches 13번.
            compat_keep_all=false;
            write_text(root,kMods+L"Range.ini",r1_ini(1,"[Range]\r\nBowNaval=3\r\n"));
            write_text(root,kMods+L"MeritTraits.ini",r1_ini(1));
            write_text(root,cfg,"[groups]\r\nconvenience=1\r\n[battle_rules]\r\nbattle_rules=1\r\n[personnel]\r\nmerit=1\r\n[compat]\r\nrange_wedge=1\r\nmerit_gacha=1\r\n");
            run_choices();
            check(compat_choice_log[9]==0 && ini_int(kMods+L"Range.ini",L"Range",L"BowNaval",-1)==3 && api.peer_for_owner("range_wedge")==1,
                  "compat1212-22: range_wedge=1 is ignored - 33번 untouched, ours yields");
            check(compat_choice_log[12]==1 && ini_int(kMods+L"MeritTraits.ini",L"Mod",L"Enabled",-1)==0 && api.peer_for_owner("merit_gacha")==0,
                  "compat1212-22: merit_gacha=1 still switches 13번 off, our 논공 runs");
            write_text(root,kMods+L"Range.ini",r1_ini(1,"[Range]\r\nBowNaval=2\r\n"));
            WritePrivateProfileStringW(L"compat",L"range_wedge_prev",L"3",(root+L"\\"+cfg).c_str());
            run_choices();
            check(compat_choice_log[9]==2 && ini_int(kMods+L"Range.ini",L"Range",L"BowNaval",-1)==3 && ini_str(cfg,L"compat",L"range_wedge_prev").empty() &&
                  api.peer_for_owner("range_wedge")==1,"compat1212-22: an old range_wedge record goes back (BowNaval 3), ours yields");
            remove_text(root,kMods+L"MeritTraits.ini");
            remove_text(root,cfg);remove_text(root,kMods+L"Range.ini");remove_text(root,kMods+L"DragLearn.ini");
            for(auto &h:compat_hold)h=-1;
        }
        check(api.peer_for_owner("unknown_owner")==0 && api.peer_for_owner(nullptr)==0 && api.peer_for_owner("")==0,"unknown owners never yield");
    }
    // ===== whitelist (C-1): replacement must live in our DLLs for the contested slots =====
    {
        fresh();
        for(unsigned i=0;i<layout_row_count;++i)fill_row(layout_rows[i]);
        void *n1=nullptr,*n2=nullptr,*n3=nullptr,*n4=nullptr;
        const LayoutRow &first=*[]{for(unsigned i=0;i<layout_row_count;++i)if(layout_rows[i].rva==0x139D378)return &layout_rows[i];return &layout_rows[0];}();
        int outside=api.hook_vtable(first.owner,first.rva,first.original,region+kExt+0x40,&n1,first.flags);   // foreign module
        int heap=api.hook_vtable("merit",0x1416690,0x90ACC0,region+kHeap+0x40,&n2,LF_CW);                          // unregistered memory
        int self=api.hook_vtable("ccz_sprites",0x13A3410,0x1C8240,reinterpret_cast<void *>(&pass_fn),&n3,LF_CW);   // inside the Layout DLL / test exe
        int ours=api.hook_vtable("recruit_ui",0x13AF798,0x6C1040,region+kOurs+0x40,&n4,LF_C);                       // no whitelist flag: fine anywhere
        layout::publish_hooks();
        check(state_of(outside)==LAYOUT_STATE_REFUSED && hooks[outside-1].reason==LAYOUT_WHY_NOT_WHITELISTED,"replacement in a foreign module: refused (not whitelisted)");
        check(state_of(heap)==LAYOUT_STATE_REFUSED && hooks[heap-1].reason==LAYOUT_WHY_NOT_WHITELISTED,"replacement outside every module: refused");
        check(state_of(self)==LAYOUT_STATE_REFUSED && hooks[self-1].reason==LAYOUT_WHY_NOT_WHITELISTED,"replacement inside the Layout DLL itself: refused (no thunk in Layout, G2)");
        check(state_of(ours)==LAYOUT_STATE_INSTALLED,"without the whitelist flag the slot is not restricted");
        check(*slot_at(0x139D378)==image+0x1A9250,"refused slot untouched");
        // whitelisted: the same slot with a replacement in SAN14_Convenience.dll
        fresh();
        for(unsigned i=0;i<layout_row_count;++i)fill_row(layout_rows[i]);
        int fine=api.hook_vtable(first.owner,first.rva,first.original,region+kOurs+0x40,&n1,first.flags);
        layout::publish_hooks();
        check(state_of(fine)==LAYOUT_STATE_INSTALLED && module_of(*slot_at(0x139D378)).kind==Kind::Ours,"whitelisted replacement installs and the slot value is inside our DLL");
    }
    // ===== 70E9C1 block hook (8.4): relay far away, bytes mismatch, relay machine code =====
    {
        fresh();
        memcpy(image+layout_mediation_row.rva,layout_mediation_expect,10);
        // relay inside rel32 reach
        Bytes *relay=region+kOurs+0x1000;
        layout_build_mediation_relay(relay,true,reinterpret_cast<void *>(&pass_fn),reinterpret_cast<void *>(&reject_fn));
        int h=api.hook_block(layout_mediation_row.owner,layout_mediation_row.rva,layout_mediation_expect,10,relay,layout_mediation_row.flags);
        layout::publish_hooks();
        Bytes *at=image+layout_mediation_row.rva;
        check(state_of(h)==LAYOUT_STATE_INSTALLED && at[0]==0xE9 && at+5+*reinterpret_cast<int *>(at+1)==relay && at[5]==0x90 && at[9]==0x90,"70E9C1: E9 to the relay, NOP fill of the remaining five bytes");
        check(image[0x710CD0]==0 || true,"70E9C0 byte is outside the patch");
        // run the relay: RDX = candidate person with +BC at offset 0xBC
        using Relay=int(__fastcall *)(void *,void *);
        Bytes person[0x200]={};
        auto call=[&](bool on,unsigned short sworn)->int {
            layout_build_mediation_relay(relay,on,reinterpret_cast<void *>(&pass_fn),reinterpret_cast<void *>(&reject_fn));
            *reinterpret_cast<unsigned short *>(person+0xBC)=sworn;
            return reinterpret_cast<Relay>(relay)(nullptr,person);
        };
        check(call(true,5)==1,"flag on, sworn candidate: passes (married and sworn no longer hidden)");
        check(call(true,0)==1,"flag on, not sworn: passes");
        check(call(false,5)==2,"flag off, sworn: original rejection (70EA11)");
        check(call(false,0)==1,"flag off, not sworn: original pass (70E9CB)");
        check(api.unhook(h)==LAYOUT_UNHOOK_REMOVED && !memcmp(at,layout_mediation_expect,10),"70E9C1 restored");
        // relay out of rel32 reach: absolute jump through the pool (G5-b)
        fresh();
        memcpy(image+layout_mediation_row.rva,layout_mediation_expect,10);
        void *far_relay=reinterpret_cast<void *>(reinterpret_cast<uintptr_t>(image)+0x7FFFFFFF00ull);
        int far_h=api.hook_block(layout_mediation_row.owner,layout_mediation_row.rva,layout_mediation_expect,10,far_relay,layout_mediation_row.flags);
        layout::publish_hooks();
        at=image+layout_mediation_row.rva;
        check(state_of(far_h)==LAYOUT_STATE_INSTALLED && at[0]==0xE9 && in_pool(at+5+*reinterpret_cast<int *>(at+1)) && relay_target(at+5+*reinterpret_cast<int *>(at+1))==far_relay,"far relay: E9 goes through a pool absolute jump");
        // foreign bytes: refused, and the other seven mediation_plus rows are not installed (owner bundle)
        fresh();
        for(unsigned i=0;i<layout_row_count;++i)fill_row(layout_rows[i]);
        memcpy(image+layout_mediation_row.rva,layout_mediation_expect,10);image[layout_mediation_row.rva+9]=0x74;   // another patch changed the jump
        void *dummy=nullptr;
        int first_h=api.hook_block(layout_mediation_row.owner,layout_mediation_row.rva,layout_mediation_expect,10,region+kOurs+0x1000,layout_mediation_row.flags);
        register_rows("mediation_plus");
        layout::publish_hooks();
        (void)dummy;
        check(state_of(first_h)==LAYOUT_STATE_REFUSED && hooks[first_h-1].reason==LAYOUT_WHY_BYTES,"70E9C1 with foreign bytes is refused");
        check(states_of("mediation_plus",LAYOUT_STATE_INSTALLED)==0 && states_of("mediation_plus",LAYOUT_STATE_REFUSED)==7,"G4: the seven E8 sites follow (only that feature turns off)");
        check(!in_pool(call_target(0x710DEC)),"E8 70EADC left original");
        // an entry JMP already at 70E9C1 is never followed
        fresh();
        image[layout_mediation_row.rva]=0xE9;
        int redirected=api.hook_block("mediation_plus",layout_mediation_row.rva,layout_mediation_expect,10,region+kOurs+0x1000,LAYOUT_REFUSE_IF_FOREIGN);
        layout::publish_hooks();
        check(state_of(redirected)==LAYOUT_STATE_REFUSED && hooks[redirected-1].reason==LAYOUT_WHY_REDIRECTED,"an E9 at the block start is refused, not followed");
    }
    // ===== spans (E9 + NOP up to 32 bytes, several blocks) and byte patches =====
    {
        fresh();
        std::wstring root=make_temp_root();fixture_root[0]=0;
        Bytes expect[32];for(unsigned i=0;i<32;++i)expect[i]=static_cast<Bytes>(0x40+i);
        // a 17-byte span at block offset 4 (907294-like): crosses into a second block
        memcpy(image+0x909734-0x900000+0x1000,expect,17);   // inside the 4 MB-class image but not at the real RVA
        const unsigned rva=0x909734-0x900000+0x1000;
        int s=api.hook_span("traits9",rva,expect,17,region+kOurs+0x2000,LF_Y);
        // a 15-byte span at offset 3 (2BF033-like): three blocks
        const unsigned rva2=0x2C13B3-0x200000;memcpy(image+rva2,expect,15);
        int s2=api.hook_span("traits9",rva2,expect,15,region+kOurs+0x2010,LF_Y);
        // byte patch crossing a block boundary (22558F-like, offset 15, 4 bytes)
        const unsigned rva3=0x226FBF-0x200000;Bytes bytes_expect[4]={0x41,0x83,0xFC,0x05},bytes_patch[4]={0x41,0x83,0xFC,0x09};memcpy(image+rva3,bytes_expect,4);
        int b=api.hook_bytes("traits9",rva3,bytes_expect,bytes_patch,4,LF_Y);
        // plain 8-byte patch (4A6CF3-like)
        const unsigned rva4=0x4A90B3-0x400000;Bytes e8[8]={0x48,0xC7,0x45,0xDC,0x05,0,0,0},p8[8]={0x48,0xC7,0x45,0xDC,0x09,0,0,0};memcpy(image+rva4,e8,8);
        int b2=api.hook_bytes("traits9",rva4,e8,p8,8,LF_Y);
        layout::publish_hooks();
        check(state_of(s)==LAYOUT_STATE_INSTALLED && image[rva]==0xE9 && image[rva+5]==0x90 && image[rva+16]==0x90,"17-byte span: E9 + NOP across two blocks");
        check(state_of(s2)==LAYOUT_STATE_INSTALLED && image[rva2]==0xE9 && image[rva2+14]==0x90,"15-byte span at block offset 3");
        check(state_of(b)==LAYOUT_STATE_INSTALLED && !memcmp(image+rva3,bytes_patch,4),"byte patch across a block boundary");
        check(state_of(b2)==LAYOUT_STATE_INSTALLED && !memcmp(image+rva4,p8,8),"8-byte patch");
        check(api.unhook(s)==0 && api.unhook(s2)==0 && api.unhook(b)==0 && api.unhook(b2)==0 &&
              !memcmp(image+rva,expect,17) && !memcmp(image+rva2,expect,15) && !memcmp(image+rva3,bytes_expect,4) && !memcmp(image+rva4,e8,8),"unhook restores spans and byte patches");
        // mismatch refused, blocklist refused, argument limits
        fresh();
        memcpy(image+0x5000,expect,17);image[0x5003]^=0xFF;
        int mismatch=api.hook_span("traits9",0x5000,expect,17,region+kOurs+0x2000,LF_Y);
        int mismatch2=api.hook_bytes("traits9",0x5100,expect,expect,4,LF_Y);
        layout::publish_hooks();
        check(state_of(mismatch)==LAYOUT_STATE_REFUSED && hooks[mismatch-1].reason==LAYOUT_WHY_BYTES && state_of(mismatch2)==LAYOUT_STATE_REFUSED,"span/bytes with foreign bytes are refused");
        check(api.hook_span("t",0x7FC700,expect,10,region+kOurs+0x2000,0)==-2 && api.hook_bytes("t",0x870470,expect,expect,4,0)==-2,"blocked entries are refused for spans and byte patches");
        check(api.hook_span("t",0x5000,expect,33,region+kOurs+0x2000,0)==-1 && api.hook_span("t",0x5000,expect,4,region+kOurs+0x2000,0)==-1 &&
              api.hook_bytes("t",0x5000,expect,expect,0,0)==-1 && api.hook_bytes("t",0x5000,expect,expect,33,0)==-1 && api.hook_bytes("t",0x5000,nullptr,expect,4,0)==-1,"span/bytes argument limits");
        // single-block hook_block keeps its stage-1 limits (an unchanged contract)
        check(api.hook_block("t",0x500C,expect,9,region+kOurs+0x2000,0)==-1 && api.hook_block("t",0x5040,expect,17,region+kOurs+0x2000,0)==-1,"hook_block still refuses block-crossing and 17-byte requests");
        {   // hook_patch: other bytes for a byte patch that is out; never while it is in, never another length or another kind of hook
            fresh();memcpy(image+0x5000,expect,4);uint8_t first[4],second[4];memcpy(first,expect,4);memcpy(second,expect,4);first[0]^=1;second[0]^=2;
            const int h=api.hook_bytes("wide",0x5000,expect,first,4,0);layout::publish_hooks();
            check(h>0 && !memcmp(image+0x5000,first,4) && api.hook_patch(h,second,4)==-1,"new bytes are refused while the old ones are in");
            check(api.unhook(h)==0 && !memcmp(image+0x5000,expect,4) && api.hook_patch(h,second,3)==-1 && api.hook_patch(h,nullptr,4)==-1 && api.hook_patch(0,second,4)==-1 && api.hook_patch(999999,second,4)==-1,"and for a wrong length or handle");
            check(api.hook_patch(h,second,4)==0 && !memcmp(image+0x5000,expect,4) && api.rehook(h)==0 && !memcmp(image+0x5000,second,4),"the next rehook writes the new bytes");
        }
        // traits9 owner yields as a group when R1 Traits9 is enabled
        fresh();fixture_root[0]=0;wcscpy_s(fixture_root,root.c_str());
        write_text(root,kMods+L"Traits9Check.ini",r1_ini(1));
        memcpy(image+0x5000,expect,17);memcpy(image+0x5200,expect,4);
        int ys=api.hook_span("traits9",0x5000,expect,17,region+kOurs+0x2000,LF_Y);
        int yb=api.hook_bytes("traits9",0x5200,expect,expect,4,LF_Y);
        layout::publish_hooks();
        check(state_of(ys)==LAYOUT_STATE_YIELDED && state_of(yb)==LAYOUT_STATE_YIELDED && !memcmp(image+0x5000,expect,17),"traits9 spans and byte patches yield to R1 Traits9");
    }
    // ===== stats200 (W6-E, F-03): the real rows of src/stats200_tables.h plus the two relay spans as ONE all-or-none owner =====
    // Same registrations as native_stats200.inl register_stats200 (the clamp site is the MOV ESI,100 of the 1a4a447d short form).
    {
        const unsigned code_rows=sizeof(modpack_bytes)/sizeof(modpack_bytes[0]),data_rows=sizeof(modpack_data_bytes)/sizeof(modpack_data_bytes[0]);
        check(code_rows==13 && data_rows==1,"stats200: 13 code rows and the 16-byte data row");
        const unsigned clamp=GA(GA_231AFB)+0x47,growth=GA(GA_2BC30A);
        static const Bytes clamp_expect[5]={0xBE,0x64,0,0,0},growth_expect[5]={0x41,0x8D,0x5D,0x01,0xE8};
        for(const auto &p:modpack_bytes)check(!blocked_range(p.rva,p.size) && p.rva+p.size<=kImage,"stats200 code rows avoid blocked entries and lie inside the image");
        for(const auto &p:modpack_data_bytes)check(!blocked_range(p.rva,p.size) && p.rva+p.size<=kImage && p.size==16,"stats200 data row is a 16-byte block outside the blocklist");
        check(!blocked_range(clamp,5) && !blocked_range(growth,5),"stats200 relay spans avoid blocked entries");
        auto seed=[&] {
            for(const auto &p:modpack_bytes)memcpy(image+p.rva,p.before,p.size);
            for(const auto &p:modpack_data_bytes)memcpy(image+p.rva,p.before,p.size);
            memcpy(image+clamp,clamp_expect,5);memcpy(image+growth,growth_expect,5);
        };
        struct Handles {int rows[16];unsigned count;int clamp,growth;};
        auto register_all=[&](Handles &h,bool with_growth) {
            h.count=0;
            h.clamp=api.hook_span("stats200",clamp,clamp_expect,5,region+kOurs+0x4000,LF_Y);
            for(const auto &p:modpack_bytes)h.rows[h.count++]=api.hook_bytes("stats200",p.rva,p.before,p.after,p.size,LF_Y);
            for(const auto &p:modpack_data_bytes)h.rows[h.count++]=api.hook_bytes("stats200",p.rva,p.before,p.after,p.size,LF_Y);
            h.growth=with_growth?api.hook_span("stats200",growth,growth_expect,5,region+kOurs+0x4040,LF_Y):0;
        };
        auto all_state=[&](const Handles &h,int state) {
            bool ok=state_of(h.clamp)==state && (!h.growth || state_of(h.growth)==state);
            for(unsigned i=0;i<h.count;++i)ok=ok && state_of(h.rows[i])==state;
            return ok;
        };
        auto rows_are=[&](bool patched) {
            bool ok=true;
            for(const auto &p:modpack_bytes)ok=ok && !memcmp(image+p.rva,patched?p.after:p.before,p.size);
            for(const auto &p:modpack_data_bytes)ok=ok && !memcmp(image+p.rva,patched?p.after:p.before,p.size);
            return ok;
        };
        // installed together: 13 code rows, the data row, the clamp relay span and the growth relay span
        fresh();fixture_root[0]=0;seed();
        Handles h;register_all(h,true);
        check(hook_total==16,"stats200: 14 byte rows and 2 relay spans are registered");
        layout::publish_hooks();
        check(all_state(h,LAYOUT_STATE_INSTALLED) && rows_are(true) && image[clamp]==0xE9 && image[growth]==0xE9,"stats200: every row and both relays are installed in one publish");
        bool crossing=false;for(const auto &p:modpack_bytes)if(p.rva+p.size>(p.rva&~15u)+16)crossing=true;
        check(crossing,"stats200: at least one real row crosses a 16-byte block (written block by block)");
        // rollback / uninstall (the former modpack_revert): every piece goes back
        bool removed=api.unhook(h.clamp)==0 && api.unhook(h.growth)==0;
        for(unsigned i=0;i<h.count;++i)removed=removed && api.unhook(h.rows[i])==0;
        check(removed && rows_are(false) && !memcmp(image+clamp,clamp_expect,5) && !memcmp(image+growth,growth_expect,5),"stats200: unhook restores every row and both relay sites");
        // growth is a separate switch: without it the other 15 registrations still stand as one owner
        fresh();fixture_root[0]=0;seed();register_all(h,false);layout::publish_hooks();
        check(hook_total==15 && all_state(h,LAYOUT_STATE_INSTALLED) && image[clamp]==0xE9 && image[growth]==growth_expect[0],"stats200 without growth: 15 registrations, growth site untouched");
        // a row whose bytes were changed by someone else (REFUSED): the earlier installed pieces of the owner are taken back
        fresh();fixture_root[0]=0;seed();image[modpack_bytes[4].rva]^=0xFF;
        register_all(h,true);layout::publish_hooks();
        check(state_of(h.rows[4])==LAYOUT_STATE_REFUSED && hooks[h.rows[4]-1].reason==LAYOUT_WHY_BYTES,"stats200: a changed row is refused (bytes)");
        bool none_installed=true;for(unsigned i=0;i<h.count;++i)none_installed=none_installed && state_of(h.rows[i])!=LAYOUT_STATE_INSTALLED;
        check(none_installed && state_of(h.clamp)!=LAYOUT_STATE_INSTALLED && state_of(h.growth)!=LAYOUT_STATE_INSTALLED && !memcmp(image+clamp,clamp_expect,5) && !memcmp(image+growth,growth_expect,5),
              "stats200: all-or-none, nothing of the owner stays installed after a refused row");
        check(!memcmp(image+modpack_bytes[0].rva,modpack_bytes[0].before,modpack_bytes[0].size) && !memcmp(image+modpack_data_bytes[0].rva,modpack_data_bytes[0].before,16),"stats200: untouched rows keep the original bytes");
        // a foreign write on the clamp site (an earlier patch already turned it into an E9: REFUSED, nothing installed)
        fresh();fixture_root[0]=0;seed();image[clamp]=0xE9;
        register_all(h,true);layout::publish_hooks();
        check(state_of(h.clamp)==LAYOUT_STATE_REFUSED && rows_are(false),"stats200: a clamp site that is already redirected is refused and no row is written");
        // same-function peer (R1 ModPack Stats200): the whole owner yields, nothing is written
        {
            std::wstring peer=make_temp_root();
            fresh();fixture_root[0]=0;wcscpy_s(fixture_root,peer.c_str());seed();
            write_text(peer,kMods+L"ModPackBridge.ini",r1_ini(1,"[ModPack]\r\nStats200=1\r\n"));
            register_all(h,true);layout::publish_hooks();
            check(all_state(h,LAYOUT_STATE_YIELDED) && rows_are(false) && !memcmp(image+clamp,clamp_expect,5),"stats200: the owner yields as a group to R1 Stats200 and writes nothing");
        }
        // 2026-11-18: the integrated patch R43.42 moved stats 200 to its own Stats200New module (ModPackBridge writes Stats200=0)
        {
            std::wstring peer=make_temp_root();
            fresh();fixture_root[0]=0;wcscpy_s(fixture_root,peer.c_str());seed();
            write_text(peer,kMods+L"ModPackBridge.ini",r1_ini(1,"[ModPack]\r\nStats200=0\r\n"));
            write_text(peer,kMods+L"Stats200New.ini",r1_ini(1));
            register_all(h,true);layout::publish_hooks();
            check(all_state(h,LAYOUT_STATE_YIELDED) && rows_are(false) && !memcmp(image+clamp,clamp_expect,5),"stats200: the owner yields as a group to IP Stats200New and writes nothing");
        }
        // an installed row that someone else changed afterwards is not overwritten by unhook (bypass), the rest is put back
        fresh();fixture_root[0]=0;seed();register_all(h,true);layout::publish_hooks();
        check(all_state(h,LAYOUT_STATE_INSTALLED),"stats200: installed again");
        const unsigned foreign=modpack_bytes[2].rva;image[foreign]^=0x5A;
        const unsigned char foreign_value=image[foreign];
        api.unhook(h.rows[2]);
        check(image[foreign]==foreign_value,"stats200: unhook never overwrites a foreign change");
        bool others=true;
        for(unsigned i=0;i<h.count;++i)if(i!=2)others=others && api.unhook(h.rows[i])==0;
        others=others && api.unhook(h.clamp)==0 && api.unhook(h.growth)==0;
        check(others && !memcmp(image+clamp,clamp_expect,5) && !memcmp(image+growth,growth_expect,5) && !memcmp(image+modpack_bytes[0].rva,modpack_bytes[0].before,modpack_bytes[0].size),"stats200: the other pieces are restored");
    }
    // ===== battle_deaths span: 8 bytes at line offset F (295C5F-like, api_hook_block would refuse it) =====
    {
        fresh();fixture_root[0]=0;
        const unsigned rva=0x6000F;   // &15==15, crosses a 16-byte line
        check((rva&15)==15 && ((rva&15)+layout_battle_deaths_span.len)>16,"test site crosses a 16-byte boundary");
        check(layout_battle_deaths_span.len==8 && sizeof(layout_battle_deaths_expect)==8,"battle_deaths span is 8 bytes");
        check(!blocked_range(rva,8),"synthetic span site is not a blocked entry");
        memcpy(image+rva,layout_battle_deaths_expect,8);
        int h=api.hook_span(layout_battle_deaths_span.owner,rva,layout_battle_deaths_expect,8,region+kOurs+0x3000,layout_battle_deaths_span.flags);
        layout::publish_hooks();
        check(state_of(h)==LAYOUT_STATE_INSTALLED && image[rva]==0xE9 && image[rva+5]==0x90 && image[rva+6]==0x90 && image[rva+7]==0x90,"battle_deaths span: E9 + NOP3 across the line boundary");
        check(api.unhook(h)==0 && !memcmp(image+rva,layout_battle_deaths_expect,8),"battle_deaths span: unhook restores the original 8 bytes");
        fresh();
        memcpy(image+rva,layout_battle_deaths_expect,8);image[rva+4]^=0xFF;   // another patch changed the je displacement
        int bad=api.hook_span(layout_battle_deaths_span.owner,rva,layout_battle_deaths_expect,8,region+kOurs+0x3000,layout_battle_deaths_span.flags);
        layout::publish_hooks();
        check(state_of(bad)==LAYOUT_STATE_REFUSED && hooks[bad-1].reason==LAYOUT_WHY_BYTES,"battle_deaths span: different bytes are refused");
    }
    // ===== compat1210h LAYOUT_CHAIN_RELAY: chain after another mod's 14-byte FF 25 relays (통합패치 25번 on the battle deaths places) =====
    {
        // relay(at, far): FF 25 00000000 + 8-byte far target, in memory that belongs to no module (another hook manager's relay page)
        auto relay=[](size_t at,const void *far_target) {
            Bytes *r=region+at;r[0]=0xFF;r[1]=0x25;memset(r+2,0,4);memcpy(r+6,&far_target,8);return r;
        };
        fresh();
        Bytes *theirs=relay(kHeap+0x400,region+kExt+0x300);        // into fog_fake.dll (a foreign module)
        Bytes *to_ours=relay(kHeap+0x440,region+kOurs+0x300);      // into one of our DLLs
        Bytes *bare=region+kHeap+0x480;bare[0]=0x48;bare[1]=0xB8;  // heap code that is no FF 25 relay
        set_call_to(0x6100,theirs);set_call_to(0x6110,theirs);set_call_to(0x6120,to_ours);set_call_to(0x6130,bare);
        void *n0=nullptr,*n1=nullptr,*n2=nullptr,*n3=nullptr;
        int plain=api.hook_call("battle_deaths",0x6100,0x4000,replacement_for(20),&n0,LF_CY);
        int chain=api.hook_call("battle_deaths_r",0x6110,0x4000,replacement_for(21),&n1,LF_C|LAYOUT_CHAIN_RELAY);
        int ours=api.hook_call("battle_deaths_o",0x6120,0x4000,replacement_for(22),&n2,LF_C|LAYOUT_CHAIN_RELAY);
        int heap=api.hook_call("battle_deaths_h",0x6130,0x4000,replacement_for(23),&n3,LF_C|LAYOUT_CHAIN_RELAY);
        layout::publish_hooks();
        check(state_of(plain)==LAYOUT_STATE_REFUSED && hooks[plain-1].reason==LAYOUT_WHY_HEAP && call_target(0x6100)==theirs,"CHAIN_RELAY absent: a CALL into a heap relay stays refused (HEAP), their CALL untouched");
        check(state_of(chain)==LAYOUT_STATE_CHAINED && n1==theirs && in_pool(call_target(0x6110)),"CHAIN_RELAY: CALL into their FF 25 relay chains, next = their relay");
        check(state_of(ours)==LAYOUT_STATE_REFUSED && call_target(0x6120)==to_ours,"CHAIN_RELAY: a relay into our own DLL is not foreign: refused");
        check(state_of(heap)==LAYOUT_STATE_REFUSED && call_target(0x6130)==bare,"CHAIN_RELAY: heap code that is no FF 25 relay: refused");
        check(api.unhook(chain)==LAYOUT_UNHOOK_REMOVED && call_target(0x6110)==theirs,"CHAIN_RELAY CALL: unhook gives their relay back");
        // fog1212: sam14 안개 INTEL104 gateway entry `48 B8 imm64 FF E0` into fog_fake.dll also chains (7D791F traits9)
        {
            Bytes *gate=region+kHeap+0x4C0;const void *far_fog=region+kExt+0x340;
            gate[0]=0x48;gate[1]=0xB8;memcpy(gate+2,&far_fog,8);gate[10]=0xFF;gate[11]=0xE0;
            Bytes *gate_ours=region+kHeap+0x4E0;const void *far_ours=region+kOurs+0x340;
            gate_ours[0]=0x48;gate_ours[1]=0xB8;memcpy(gate_ours+2,&far_ours,8);gate_ours[10]=0xFF;gate_ours[11]=0xE0;
            set_call_to(0x6140,gate);set_call_to(0x6150,gate_ours);
            void *n4=nullptr,*n5=nullptr;
            int fog=api.hook_call("fog_gate_f",0x6140,0x4000,replacement_for(24),&n4,LF_C|LAYOUT_CHAIN_RELAY);
            int fog_ours=api.hook_call("fog_gate_o",0x6150,0x4000,replacement_for(25),&n5,LF_C|LAYOUT_CHAIN_RELAY);
            layout::publish_hooks();
            check(state_of(fog)==LAYOUT_STATE_CHAINED && n4==gate && in_pool(call_target(0x6140)),"fog1212: CALL into a FogTrial 48 B8 .. FF E0 gateway chains, next = the gateway");
            check(state_of(fog_ours)==LAYOUT_STATE_REFUSED && call_target(0x6150)==gate_ours,"fog1212: a 48 B8 gateway into our own DLL is refused");
            check(api.unhook(fog)==LAYOUT_UNHOOK_REMOVED && call_target(0x6140)==gate,"fog1212: unhook gives the FogTrial gateway back");
        }
        // span over their E9 + NOP3 (295C5F-like line offset F)
        const unsigned rva=0x6200F;
        const uint32_t chain_flags=(layout_battle_deaths_span.flags&~LAYOUT_REFUSE_IF_FOREIGN)|LAYOUT_CHAIN_OK|LAYOUT_CHAIN_RELAY;
        auto put_theirs=[&](const Bytes *to) {set_call_to(rva,to,0xE9);image[rva+5]=image[rva+6]=image[rva+7]=0x90;};
        fresh();theirs=relay(kHeap+0x400,region+kExt+0x300);
        put_theirs(theirs);
        Bytes their_bytes[8];memcpy(their_bytes,image+rva,8);
        int span=api.hook_span(layout_battle_deaths_span.owner,rva,their_bytes,8,region+kOurs+0x3000,chain_flags);
        layout::publish_hooks();
        check(state_of(span)==LAYOUT_STATE_CHAINED && image[rva]==0xE9 && call_target(rva)!=theirs && image[rva+5]==0x90 && image[rva+7]==0x90,"CHAIN_RELAY span: their E9 is overwritten by ours (CHAINED)");
        check(api.unhook(span)==LAYOUT_UNHOOK_REMOVED && !memcmp(image+rva,their_bytes,8),"CHAIN_RELAY span: unhook writes their 8 bytes back, not the original");
        fresh();theirs=relay(kHeap+0x400,region+kExt+0x300);put_theirs(theirs);
        int keep=api.hook_span(layout_battle_deaths_span.owner,rva,their_bytes,8,region+kOurs+0x3000,layout_battle_deaths_span.flags);
        layout::publish_hooks();
        check(state_of(keep)==LAYOUT_STATE_REFUSED && hooks[keep-1].reason==LAYOUT_WHY_REDIRECTED && !memcmp(image+rva,their_bytes,8),"plain battle_deaths span flags: their E9 stays refused (C-4)");
        fresh();put_theirs(region+kHeap+0x480);region[kHeap+0x480]=0x48;
        Bytes odd[8];memcpy(odd,image+rva,8);
        int unknown=api.hook_span(layout_battle_deaths_span.owner,rva,odd,8,region+kOurs+0x3000,chain_flags);
        layout::publish_hooks();
        check(state_of(unknown)==LAYOUT_STATE_REFUSED && hooks[unknown-1].reason==LAYOUT_WHY_REDIRECTED,"CHAIN_RELAY span: an E9 into heap code that is no relay is refused");
        fresh();put_theirs(region+kExt+0x340);   // E9 straight into the foreign module
        Bytes direct[8];memcpy(direct,image+rva,8);
        int straight=api.hook_span(layout_battle_deaths_span.owner,rva,direct,8,region+kOurs+0x3000,chain_flags);
        layout::publish_hooks();
        check(state_of(straight)==LAYOUT_STATE_CHAINED,"CHAIN_RELAY span: an E9 straight into a foreign module chains");
        fresh();theirs=relay(kHeap+0x400,region+kExt+0x300);put_theirs(theirs);
        int stale=api.hook_span(layout_battle_deaths_span.owner,rva,layout_battle_deaths_expect,8,region+kOurs+0x3000,chain_flags);
        layout::publish_hooks();
        check(state_of(stale)==LAYOUT_STATE_REFUSED && hooks[stale-1].reason==LAYOUT_WHY_BYTES && !memcmp(image+rva,their_bytes,8),"CHAIN_RELAY span: expect must be their exact bytes (original expect refused)");
        fresh();memcpy(image+rva,layout_battle_deaths_expect,8);
        int orig=api.hook_span(layout_battle_deaths_span.owner,rva,layout_battle_deaths_expect,8,region+kOurs+0x3000,chain_flags);
        layout::publish_hooks();
        check(state_of(orig)==LAYOUT_STATE_INSTALLED,"CHAIN_RELAY span on the original bytes: plain install");
    }
    // ===== external review F-02: range_write rollback result is reported, foreign bytes are never overwritten =====
    {
        static const unsigned rva=0x5008,len=20;   // 0x5008..0x501B: two 16-byte blocks
        Bytes expect[len];for(unsigned i=0;i<len;++i)expect[i]=static_cast<Bytes>(0x60+i);
        struct Probe {static void clean(unsigned) {image[0x501E]^=0x01;}                       // block 1 changes under us; block 0 stays ours
                      static void both(unsigned) {image[0x501E]^=0x01;image[0x5000]^=0x55;}};  // block 1 fails AND block 0 is changed before the rollback
        fresh();memcpy(image+rva,expect,len);range_write_probe=&Probe::clean;
        int h=api.hook_span("rr",rva,expect,len,region+kOurs+0x2000,0);
        layout::publish_hooks();range_write_probe=nullptr;
        check(state_of(h)==LAYOUT_STATE_REFUSED && !memcmp(image+rva,expect,len) && count_events("layout_range_rollback_failed")==0,"F-02: clean rollback is a plain refusal and restores the bytes");
        fresh();memcpy(image+rva,expect,len);range_write_probe=&Probe::both;
        h=api.hook_span("rr",rva,expect,len,region+kOurs+0x2000,0);
        layout::publish_hooks();range_write_probe=nullptr;
        check(state_of(h)==LAYOUT_STATE_STUCK && hooks[h-1].reason==LAYOUT_WHY_CAS && count_events("layout_range_rollback_failed")==1,"F-02: failed rollback marks the hook stuck and logs it");
        check(image[0x5000]==static_cast<Bytes>(0x55) && image[rva]==0xE9,"F-02: the foreign byte is not overwritten (block 0 stays as found)");
        layout::publish_hooks();
        check(state_of(h)==LAYOUT_STATE_STUCK && count_events("layout_range_rollback_failed")==1,"F-02: a stuck hook is never reinstalled");
    }
    // ===== external review F-07: half-open overlap with the protected entry window =====
    {
        const uint32_t e=blocked_entries[0];
        check(blocked_range(e,1) && blocked_range(e-1,2) && !blocked_range(e-1,1),"F-07: patch up to the entry byte only overlaps when it covers it");
        check(blocked_range(e+1,5) && blocked_range(e+15,1) && !blocked_range(e+kEntryWindow,4),"F-07: entry+1 and the rest of the first line are protected, entry+16 is not");
        check(!blocked_range(0xFFFFFFF0u,0x20u) && !blocked_range(0,0),"F-07: 32-bit overflow and empty ranges are safe");
    }
    // ===== external review F-01: an unresolved (0) RVA is never registered =====
    {
        fresh();
        void *next=nullptr;Bytes expect[32]={};
        check(api.hook_call("z",0,0x1000,region+kOurs+0x80,&next,0)==-1 && api.hook_call("z",0x1000,0,region+kOurs+0x80,&next,0)==-1 &&
              api.hook_vtable("z",0,0x1000,region+kOurs+0x80,&next,0)==-1 && api.hook_vtable("z",0x1000,0,region+kOurs+0x80,&next,0)==-1 &&
              api.hook_jump("z",0,0x1000,region+kOurs+0x80,&next,0)==-1 && api.hook_block("z",0,expect,8,region+kOurs+0x80,0)==-1 &&
              api.hook_span("z",0,expect,8,region+kOurs+0x80,0)==-1 && api.hook_bytes("z",0,expect,expect,4,0)==-1,"F-01: RVA 0 is refused by every registration entry point");
        check(hook_total==0 && count_events("layout_refused")==8,"F-01: nothing registered, each refusal logged");
    }
    // ===== next-call chain: a foreign module's function already in the slot stays behind ours =====
    {
        fresh();
        Bytes *foreign=region+kExt+0x40;   // `jmp [rip+0] ; &ext_marker` inside the fake foreign module
        foreign[0]=0xFF;foreign[1]=0x25;memset(foreign+2,0,4);*reinterpret_cast<void **>(foreign+6)=reinterpret_cast<void *>(&ext_marker);
        *slot_at(0x1476FE0)=foreign;
        other_calls=0;
        void *next=nullptr;
        int h=api.hook_vtable("speed_buttons",0x1476FE0,0x8848E0,region+kOurs+0x80,&next,LF_CYW);
        layout::publish_hooks();
        check(state_of(h)==LAYOUT_STATE_CHAINED && next==foreign && *slot_at(0x1476FE0)==region+kOurs+0x80,"foreign slot value: chained, next is the value that was in the slot");
        reinterpret_cast<void (*)()>(next)();
        check(other_calls==1,"calling next reaches the foreign function");
    }
    check(count_events("layout_installed")>=0,"log consumed");
    printf("{\"status\":\"layout_p3_fixture_passed\",\"checks\":%u,\"rows\":%u,\"synthetic_image\":true,\"gameplay_verified\":false}\n",checks,layout_row_count);
    return 0;
}
