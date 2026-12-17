// [officer_ui] tactic_priority v2 (docs/TACTIC_PRIORITY_V2_PLAN.md). Convenience DLL.
// Sortie setup screen = CStrategyUnitMakeState (layout 06_01_01_unit_setup): button 「전법 우선순위」 bottom-right under the ambush 「군사제안수행」 toggle
// (own one-node Layout pane, grid::build_head; user 2026-11-22: it was footer node 24 via CALL 7DE5BD and overlapped another mod's footer buttons) opens the
// grid popup (native_tactic_priority_grid.inl); a per-officer 「출진 기억」 toggle sits right of the mode tabs. Per-frame choice of 3 tactics:
// officers with the remember flag restore their last sortie formation + EXACTLY the remembered tactics (empty slots stay empty), the others
// get the usable tactics of the player's ranked list for their type, in ranked order, at most 3, unranked slots empty (empty ranked list or
// nothing usable = the original choice is kept). Recording at departure keeps the flag.
// Original (docs/TACTIC_PRIORITY_V2_PLAN.md 12): sortie records = pointer array state+0x4C0..0x4C8 (edited while composing; +0x540 is another list,
// only valid at departure), 0x94 bytes each and the record IS the departure command struct (no 4-byte header; local15 read rec+4 and found nothing):
// rec[0] person, [2] troops, [3] formation, [5..7] tactics (7C71E0, 7F0670, 1EDC30). state+0x470 main layout, +0x488 tab group (+0x148 = current record
// pointer, 7F0670), +0x4E4 selected index, +0x490/+0x498 pages (+0x490 page+0x178 = live edit buffer, copied into the record by 7EA2D0),
// +0x4A0 footer (CCmnFooter, text buttons via 85FEF0, built in enter 7DD7C0), +0x4B0 persistent confirm dialog (not a modal flag).
// All UI objects belong to SAN14_Layout.dll (layout_client::ui_*); this module keeps behaviour, labels and the apply loop.
#include "game_addresses.h"
#include "tactic_priority_profile.h"
#include "tactic_priority_io.h"
#include "trait_hover_profile.h"   // pure tactic text tables shared with trait_hover (mouse-over text of the grid tiles)
#include "pick_window.h"           // when a window of the game covers this screen (습득 button)
#include "sortie_screen_bridge.h"  // another feature on this screen (ambush toggle) plugs into these three hooks
#include <map>
namespace tactic_priority {
static SRWLOCK settings_lock=SRWLOCK_INIT;
static tp::Settings settings;
static unsigned generation=1;
using Update=void(__fastcall *)(Obj);
using Leave=uint64_t(__fastcall *)(Obj,Obj);
using Dispatch=Obj(__fastcall *)(unsigned *,int);
static Update next_update;
static Leave next_leave;
static Dispatch next_dispatch;  // 1EC890
// Addresses are written as GA(GA_x) at each use: resolved at call time, after the build table is selected (external review F-01).
static std::vector<int> catalog() {   // known tactic ids of the running world (empty before a world exists)
    std::vector<int> ids;
    for(unsigned t=1;t<=200;++t)if(valid(table(0x774D0,t,200)))ids.push_back(static_cast<int>(t));
    return ids;
}
static void publish(const tp::Settings &next) {
    AcquireSRWLockExclusive(&settings_lock);settings=next;++generation;ReleaseSRWLockExclusive(&settings_lock);
}
static void load_settings() {
    tp::Settings loaded;const auto ids=catalog();
    wchar_t path[MAX_PATH];std::wstring text;
    if(mod_ini_path(path,L"기능설정.ini"))text=tactic_priority_io::read_profile(path);
    std::string ascii;for(wchar_t c:text)ascii+=c<0x80?static_cast<char>(c):'?';
    int version=0;bool restore_v1=false;
    if(!tp::decode(ascii,ids,loaded,&version,&restore_v1)) {
        if(!text.empty())log_event("tactic_priority_profile_invalid");
        loaded=tp::Settings();   // empty ranked lists = default order
    }
    else if(version==1)log_event("tactic_priority_profile_migrated",1,restore_v1?1u:0u);   // v1 full lists were converted, the restore switch is dropped; the file is rewritten only when the player saves
    publish(loaded);
}
// Per sortie record state (keyed by the record pointer): what was seen last frame, our own pending write, manual change flag.
struct Seen {tp::Memo memo;unsigned wrote;unsigned written[3];unsigned stamp;bool manual,player;};
static std::map<uintptr_t,Seen> seen;
static Obj active_state,active_world;
static tp::Settings cached;static std::vector<int> ranked_martial,ranked_intellect;   // cached ranked ids that are visible tiles
static unsigned cached_generation,frame_stamp;
static void reset() {seen.clear();active_state=active_world=nullptr;}
static void forget(Obj record) {seen.erase(reinterpret_cast<uintptr_t>(record));}
// Records of the screen being composed: state+0x4C0..0x4C8 (8-byte record pointers). Returns false when the list looks invalid.
static bool record_list(Obj state,uintptr_t &first,uintptr_t &last) {
    first=reinterpret_cast<uintptr_t>(pointer(state,0x4C0));last=reinterpret_cast<uintptr_t>(pointer(state,0x4C8));
    return first && last>=first && !((last-first)%8) && (last-first)/8<=64;
}
static unsigned record_person(Obj record) {return record?dword(record,0):0;}
// Selected unit: the list entry at +0x4E4 (the unit list control's selection, 7F04D0), else the tab group's +0x148 when it is in the list.
static Obj current_record(Obj state) {
    uintptr_t first=0,last=0;
    if(!record_list(state,first,last) || first==last)return nullptr;
    const unsigned count=static_cast<unsigned>((last-first)/8),index=dword(state,0x4E4);
    if(index<count)return *reinterpret_cast<Obj *>(first+index*8ull);
    Obj tabs=pointer(state,0x488),at=tabs?pointer(tabs,0x148):nullptr;
    for(uintptr_t i=first;at && i<last;i+=8)if(*reinterpret_cast<Obj *>(i)==at)return at;
    return nullptr;
}
// Live edit buffer of the formation page (+0x490 page+0x178, 0x94 bytes): the original copies it over the record on its own edits (7EA2D0).
static unsigned *edit_buffer(Obj state,unsigned person) {
    Obj page=pointer(state,0x490);
    if(!page)return nullptr;
    unsigned *buffer=reinterpret_cast<unsigned *>(page+0x178);
    return buffer[0]==person?buffer:nullptr;
}
// 857EB0 re-selects the current tab so the page shows what was written into the record directly (kind: 1 apply, 2 popup closed).
static void refresh_tabs(Obj state,unsigned kind) {
    Obj tabs=pointer(state,0x488),a=tabs?pointer(tabs,0x130):nullptr,b=a?pointer(a,0x138):nullptr;
    if(!b)return;
    const unsigned tab=dword(b,0x18);
    fn<void(__fastcall *)(Obj,unsigned)>(GA(GA_857EB0))(tabs,tab);
    log_event("tactic_priority_refresh",kind,tab,0);
}
static std::wstring tactic_name(int id) {
    if(id==tp::kUnique)return L"고유전법";
    std::wstring name;
    Obj entry=table(0x774D0,static_cast<unsigned>(id),200);
    if(valid(entry)) {
        const wchar_t *text=reinterpret_cast<const wchar_t *>(entry+0x10);   // inline name, same field trait_hover compares
        size_t n=0;while(n<40 && text[n])++n;
        name.assign(text,n);
    }
    if(name.empty())name=L"전법 #"+std::to_wstring(id);
    return name;
}
// Grid tiles: default list sorted into the fixed groups; siege and naval tactics are not tiles and never ranked.
static std::vector<tp::Tile> tiles_for(bool martial,const std::vector<int> &ids) {
    return tp::build_tiles(tp::default_list(martial,ids),[](int id) {return tactic_name(id);});
}
static std::vector<int> visible_ranked(const std::vector<int> &ranked,bool martial,const std::vector<int> &ids) {
    const std::vector<int> tiles=tp::tile_ids(tiles_for(martial,ids));
    std::vector<int> out;
    for(int id:ranked)if(tp::listed(tiles,id))out.push_back(id);
    return out;
}
#include "native_tactic_priority_grid.inl"
static bool formation_usable(Obj person,unsigned f) {
    Obj form=table(0x77428,f,20);if(!valid(form))return false;
    return form[0x7E]==2?fn<unsigned(__fastcall *)(Obj)>(GA(GA_43660))(person)==f:fn<int(__fastcall *)(Obj,unsigned)>(GA(GA_233CF0))(person,f)!=0;
}
static std::vector<unsigned> eligible_tactics(Obj person,unsigned formation) {
    std::vector<unsigned> out;
    for(unsigned i=0;i<tp::kSlots;++i) {
        const unsigned t=fn<unsigned(__fastcall *)(Obj,unsigned)>(GA(GA_22BD60))(person,i);
        Obj entry=t&&t<=200?table(0x774D0,t,200):nullptr;
        // Same formation compatibility bit as the native command builder.
        if(valid(entry) && (dword(entry,0x6C)&(1u<<formation)) && !tp::contains(out,t))out.push_back(t);
    }
    return out;
}
#ifndef NO_RUNTIME_LOG
static Obj catalog_world;
static void log_catalog() {   // once per world: every known tactic id, its guessed kind and how many officers hold it
    unsigned holders[201]={};
    for(unsigned id=1;id<6000;++id) {
        Obj p=table(0x158,id,6000);if(!valid(p))continue;
        for(unsigned i=0;i<tp::kSlots;++i){unsigned t=fn<unsigned(__fastcall *)(Obj,unsigned)>(GA(GA_22BD60))(p,i);if(t && t<=200)++holders[t];}
    }
    for(unsigned t=1;t<=200;++t)if(valid(table(0x774D0,t,200)))log_event("tactic_priority_catalog",t,static_cast<unsigned>(tp::kind_of(static_cast<int>(t))),holders[t]);
}
#endif
static void apply(Obj state) {
    Obj root=world();if(!root || !mod_features.tactic_priority){if(active_state)reset();return;}
    uintptr_t first=0,last=0;
    if(!record_list(state,first,last))return;
    if(active_state!=state || active_world!=root) {
        reset();active_state=state;active_world=root;cached_generation=0;
        log_event("tactic_priority_state",static_cast<unsigned>((last-first)/8),dword(state,0x538));
#ifndef NO_RUNTIME_LOG
        if(diagnostic_logging && catalog_world!=root){catalog_world=root;log_catalog();}
#endif
    }
    unsigned revision;bool changed=false;
    const bool had_settings=cached_generation!=0;
    AcquireSRWLockShared(&settings_lock);revision=generation;
    if(revision!=cached_generation){cached=settings;changed=true;}
    ReleaseSRWLockShared(&settings_lock);
    if(changed) {
        const auto ids=catalog();
        ranked_martial=visible_ranked(cached.martial,true,ids);
        ranked_intellect=visible_ranked(cached.intellect,false,ids);
        cached_generation=revision;
    }
    const bool live=changed && had_settings;   // a ranking edit (popup click) reached a screen that is already composed
    unsigned live_changed=0,live_skipped=0;
    Obj current=current_record(state);bool refresh=false;
    Obj player=nullptr;bool player_read=false;
    ++frame_stamp;
    for(uintptr_t at=first;at<last;at+=8) {
        Obj row=*reinterpret_cast<Obj *>(at);if(!row)continue;
        unsigned *cmd=reinterpret_cast<unsigned *>(row);   // the record is the command struct itself
        const unsigned id=cmd[0];unsigned formation=cmd[3];
        if(!id || id>=6000 || formation>tp::kMaxFormation)continue;
        unsigned tactics[3]={cmd[5],cmd[6],cmd[7]};
        auto it=seen.find(reinterpret_cast<uintptr_t>(row));
        if(it!=seen.end()) {   // fast path: nothing changed for this record, only integer compares
            Seen &s=it->second;s.stamp=frame_stamp;
            if(s.memo.person==id && s.memo.formation==formation && (s.memo.generation==revision || s.manual || !s.player)) {
                if(s.wrote) {   // our own write must survive the original update
                    --s.wrote;
                    if(!std::equal(tactics,tactics+3,s.written)) {log_event("tactic_priority_overwritten",id);s.wrote=0;std::copy(tactics,tactics+3,s.memo.tactics);}
                }
                else {
                    // The player edits the page buffer (page+0x178) first; the record only follows when the original copies it (7EA2D0).
                    if(row==current && !s.manual)if(unsigned *buffer=edit_buffer(state,id))
                        if(!std::equal(tactics,tactics+3,buffer+5)) {s.manual=true;log_event("tactic_priority_manual",id,buffer[5]|(buffer[6]<<8)|(buffer[7]<<16));}
                    if(!std::equal(tactics,tactics+3,s.memo.tactics)) {s.manual=true;std::copy(tactics,tactics+3,s.memo.tactics);}   // the player picked tactics by hand
                }
                s.memo.generation=revision;
                continue;
            }
        }
        const tp::Event event=tp::classify(it!=seen.end()?&it->second.memo:nullptr,id,formation,revision);
        Seen &s=seen[reinterpret_cast<uintptr_t>(row)];
        if(it==seen.end() || event==tp::Event::Person) {s=Seen();s.stamp=frame_stamp;}
        s.stamp=frame_stamp;
        if(event==tp::Event::Formation)s.manual=false;
        if(event==tp::Event::Person) {
            log_event("tactic_priority_record",static_cast<unsigned>((at-first)/8),id,formation);
            log_event("tactic_priority_row_fields",id,cmd[2],(cmd[5]&0xFF)|((cmd[6]&0xFF)<<8)|((cmd[7]&0xFF)<<16));   // first frame this row is seen: person, troops, tactics
        }
        auto remember_view=[&]{s.memo.person=id;s.memo.formation=formation;s.memo.generation=revision;std::copy(tactics,tactics+3,s.memo.tactics);};
        if(!player_read) {
            Obj options=pointer(root,0x871E8);player=options?fn<Obj(__fastcall *)(Obj)>(GA(GA_330B90))(options):nullptr;player_read=true;
        }
        Obj person=table(0x158,id,6000);
        bool restored=false;
        s.player=valid(player) && valid(person) && fn<Obj(__fastcall *)(Obj)>(GA(GA_22E450))(person)==player;
        if(!s.player) {remember_view();continue;}
        const bool flag=tactic_memory_flag(id);
        tactic_memory::Record rec;const bool have=tactic_memory_lookup(id,rec);
        bool use_memory=flag && have;
        // local492: 출진 기억 is on by default now, so the settings skip keys on a remembered sortie (use_memory), not on the flag alone:
        // an officer with the switch on and nothing remembered still follows the shared rule and is recomputed.
        if(event==tp::Event::Settings && (use_memory || s.manual)) {if(use_memory)++live_skipped;remember_view();continue;}   // generation changes only recompute units that follow the shared rule
        if(use_memory && event==tp::Event::Person) {
            const unsigned want=rec.formation;
            if(want>tp::kMaxFormation || !formation_usable(person,want))log_event("tactic_priority_restore_skipped",id,2);
            else if(want>=8 && want<=10 && cmd[2]>8000)log_event("tactic_priority_restore_skipped",id,3);   // siege formation, troop cap
            else if(want!=formation) {
                cmd[3]=want;formation=want;
                fn<void(__fastcall *)(Obj,Obj,unsigned *)>(GA(GA_D1120))(person,table(0x77428,formation,20),cmd);
                restored=true;
                log_event("tactic_priority_restore",id,formation,1);
            }
        }
        else if(flag && !have && event==tp::Event::Person)log_event("tactic_priority_restore_skipped",id,1);
        const std::vector<unsigned> eligible=eligible_tactics(person,formation);
        log_event("tactic_priority_applied",id,formation,static_cast<unsigned>(eligible.size()));
        const bool martial=tp::martial(fn<int(__fastcall *)(Obj,unsigned,unsigned)>(GA(GA_231770))(person,1,0xFFF),
                                       fn<int(__fastcall *)(Obj,unsigned,unsigned)>(GA(GA_231770))(person,2,0xFFF));
        bool write=false;tp::Three chosen{};
        if(use_memory) {
            if(rec.formation==formation) {
                // Remember = exactly the remembered tactics in their slots (0 = the original "no tactic" value), dropping only unusable ones.
                tp::Three remembered{};for(unsigned i=0;i<3;++i)remembered[i]=rec.tactics[i]==0xFF?0u:rec.tactics[i];
                chosen=tp::select_remembered(remembered,eligible);write=true;
                log_event("tactic_priority_restore",id,formation,2);
            }
            else log_event("tactic_priority_kept",id,4,static_cast<unsigned>(eligible.size()));   // formation could not be restored: the original choice stays
        }
        else {
            const std::vector<int> &ranked=martial?ranked_martial:ranked_intellect;
            if(ranked.empty())log_event("tactic_priority_kept",id,1,static_cast<unsigned>(eligible.size()));   // nothing ranked for this type: original
            else {
                chosen=tp::select(eligible,ranked);
                if(tp::any(chosen))write=true;
                else log_event("tactic_priority_kept",id,2,static_cast<unsigned>(eligible.size()));   // no ranked tactic usable here (siege formation, ship...): original
            }
        }
        if(write) {
            for(unsigned i=0;i<3;++i){cmd[5+i]=chosen[i];tactics[i]=chosen[i];s.written[i]=chosen[i];}
            s.wrote=3;s.manual=false;
            if(row==current)refresh=true;
            if(event==tp::Event::Settings)++live_changed;
            log_event("tactic_priority_chosen",chosen[0],chosen[1],chosen[2]);
        }
        if(row==current && (write || restored)) {   // the page edit buffer must carry the same values or its next copy (7EA2D0) would undo them
            if(unsigned *buffer=edit_buffer(state,id)) {buffer[3]=cmd[3];for(unsigned i=0;i<3;++i)buffer[5+i]=cmd[5+i];refresh=true;}
            else log_event("tactic_priority_buffer_miss",id,pointer(state,0x490)?1u:0u,0);
        }
        remember_view();
    }
    for(auto it=seen.begin();it!=seen.end();)if(it->second.stamp!=frame_stamp)it=seen.erase(it);else ++it;
    if(live)log_event("tactic_priority_live_apply",live_changed,live_skipped,0);
    if(refresh)refresh_tabs(state,1);
}
#ifndef NO_RUNTIME_LOG
static unsigned perf_frames;static unsigned long long perf_total,perf_max;static LONGLONG perf_frequency;
#endif
static void __fastcall update(Obj state) { COST_SCOPE("tactic_priority_update"); COST_CRUMB("tactic_priority_state",state);
    bool skip=false;
    if(mod_features.tactic_priority) {
#ifndef NO_RUNTIME_LOG
        LARGE_INTEGER begin={};if(diagnostic_logging)QueryPerformanceCounter(&begin);
#endif
        apply(state);
        skip=grid::tick(state);
#ifndef NO_RUNTIME_LOG
        if(diagnostic_logging) {
            LARGE_INTEGER end,freq;QueryPerformanceCounter(&end);
            if(!perf_frequency){QueryPerformanceFrequency(&freq);perf_frequency=freq.QuadPart;}
            const unsigned long long ns=static_cast<unsigned long long>(end.QuadPart-begin.QuadPart)*1000000000ull/static_cast<unsigned long long>(perf_frequency);
            perf_total+=ns;if(ns>perf_max)perf_max=ns;
            if(++perf_frames>=1800) {
                log_event("tactic_priority_perf",perf_frames,static_cast<unsigned>(perf_total/perf_frames),static_cast<unsigned>(perf_max));
                perf_frames=0;perf_total=perf_max=0;
            }
        }
#endif
    }
    if(!skip && sortie_bridge::extra)sortie_bridge::extra->update(state);
    if(!skip)next_pick(next_update,GA(GA_7E18E0))(state);
}
static uint64_t __fastcall leave(Obj state,Obj next) { COST_SCOPE("tactic_priority_leave");
    const bool released=grid::leave(state,next);   // Layout releases our panes with the original sequence BEFORE the original leave destroys their parent
    if(sortie_bridge::extra)sortie_bridge::extra->leave(state,next,released);
    if(active_state==state)reset();
    return next_pick(next_leave,GA(GA_7DC200))(state,next);
}
// Departure (CALL 7EBBC4 -> 1EC890): remember formation and tactics of every officer that really leaves.
static Obj __fastcall depart(unsigned *cmd,int spend) { COST_SCOPE("tactic_priority::depart");
    const unsigned id=cmd?cmd[0]:0,f=cmd?cmd[3]:0,t[3]={cmd?cmd[5]:0,cmd?cmd[6]:0,cmd?cmd[7]:0};
    Obj army=next_pick(next_dispatch,GA(GA_1EDC30))(cmd,spend);
    if(mod_features.tactic_priority && army) {
        tactic_memory_record(id,f,t);
        log_event("tactic_priority_recorded",id,f,(t[0]&0xFF)|((t[1]&0xFF)<<8)|((t[2]&0xFF)<<16));
    }
    if(army && sortie_bridge::extra)sortie_bridge::extra->depart(id,army);
    return army;
}
// ui1210-1 (local504, user 2026-12-10 「출진무장은 들어갈때 명령서를 기억하는듯함 그래서 전법습득으로 차감되는 명령서를 모르고 마이너스까지
// 선택할 수 있음」): the pick list builder 7CA2B0 makes its dialog once (state+0x4B0) and copies the pick maximum into the dialog's
// params (*(dialog+0x1A8) +0x1C); no original code writes it again, so a learn after the first open kept the old maximum (the local502
// CALL 7CA732 lowered it only at that first build). The dialog reads the maximum in its frame (slot 2 7F6450 -> 2FD830 row clicks,
// `*(int *)(*(dialog+0x1A8)+0x1C)`, hint text only) and in its count text (slot 73 2FE670, `param_1[0x35]+0x1C`). The row click itself
// is slot 71 (7EEF90); see PickLimit below for the local510 fix (the local503~509 set-and-restore never reached the click).
static long long (__fastcall *next_pick_frame)(Obj,Obj,Obj,Obj);
static long long (__fastcall *next_pick_info)(Obj,Obj,Obj,Obj);
static bool writable_int(Obj base,size_t offset) {
    const uintptr_t at=reinterpret_cast<uintptr_t>(base)+offset;
    if(!base || at<0x10000 || (at&3))return false;
    MEMORY_BASIC_INFORMATION m={};
    if(!VirtualQuery(reinterpret_cast<void *>(at),&m,sizeof(m)) || m.State!=MEM_COMMIT || (m.Protect&(PAGE_GUARD|PAGE_NOACCESS)))return false;
    if(!(m.Protect&(PAGE_READWRITE|PAGE_EXECUTE_READWRITE)))return false;
    return reinterpret_cast<uintptr_t>(m.BaseAddress)+m.RegionSize>=at+sizeof(int);
}
// ui1210-20 (local510, user 「처음에 가지고 들어갔던 명령서 이상으로는 못골라 우리가 전법서 배우면서 -되는 명령서를 기억 못해서 그만큼
// 추가로 고르는거지」): the row click is the dialog's slot 71 (7EEF90): an unchecked row is refused when the checked count EQUALS
// *(*(dialog+0x1A8)+0x1C). local503~509 lowered the value to the spare orders (orders minus listed units, 0) only around slots 2/73 and
// put it back: at the click the old 9 was there, and 0 could never equal the 5 checked rows either. Now the value is set to what the
// original would compute at build time (grid::pick_limit_live: pool orders - state+0x4F8), never below the listed units (so the equality
// check fires at the current count) and never above the original value, and it stays (the original reads it again on every click;
// the dialog is rebuilt for the next screen). The combined departure (+0x538 == 2) keeps the original.
struct PickLimit {
    explicit PickLimit(Obj dialog) {
        if(!mod_features.tactic_priority || !dialog)return;
        Obj state=grid::active_grid_state();
        if(!state || pointer(state,0x4B0)!=dialog)return;
        // ui1210-7 (local505): the params block is a plain struct (its first qword was a stack address), not a game object; only check
        // that the int is committed, writable memory.
        Obj params=pointer(dialog,0x1A8);
        static ULONGLONG last_frame=0;const ULONGLONG now=GetTickCount64();const bool first=now-last_frame>500;last_frame=now;
        grid::pick_seen();
        if(!writable_int(params,0x1C)){if(first)log_event("sortie_pick_limit_seen",0,0,0);return;}
        const int live=grid::pick_limit_live(state);
        const int units=static_cast<int>(grid::pick_units(state));
        int *limit=reinterpret_cast<int *>(params+0x1C);
        if(first)log_event("sortie_pick_limit_seen",1,static_cast<unsigned>(*limit),static_cast<unsigned>(live)|(static_cast<unsigned>(units)<<8));
        if(live<0 || *limit<0 || *limit>1000)return;
        const int want=(std::min)(*limit,(std::max)(live,units));
        if(want!=*limit) {
            const int old=*limit;*limit=want;
            log_event("sortie_pick_limit",static_cast<unsigned>(old),static_cast<unsigned>(want),static_cast<unsigned>(units));
        }
        // ui1210-25 (local512, user 「명령서 3장 -> 무장2명고름 -> 전법하나배움 -> +버튼누름 -> 무장고름 / 우측상단 명령서 3 -> -1 (-3)」):
        // the click is refused by the list PAGE (8789A0 / 878600: checked count >= page+0x174, mode page+0x170 == 2), and the dialog
        // build 2C2BA0 copies params +0x18/+0x1C into every page (+0x170) once. local511 lowered only the params (log 05:39:10 3 -> 2,
        // then a third unit at 05:39:12). The pages now get the same value, as that copy does: list = dialog+0x180, pages at
        // list+0x130, count list+0x20C.
        Obj list=pointer(dialog,0x180);
        const int pages=list?static_cast<int>(dword(list,0x20C)):0;
        Obj arr=list?pointer(list,0x130):nullptr;
        for(int i=0;arr && i<pages && i<64;++i) {
            Obj page=pointer(arr,static_cast<size_t>(i)*8);
            if(!page || !writable_int(page,0x174) || dword(page,0x170)!=2)continue;
            int *page_max=reinterpret_cast<int *>(page+0x174);
            if(*page_max==*limit)continue;
            log_event("sortie_pick_page_limit",static_cast<unsigned>(*page_max),static_cast<unsigned>(*limit),static_cast<unsigned>(i));
            *page_max=*limit;
        }
    }
};
// ui1210-10 (local506, user 2026-12-10 「출진창에서 무장선택하고 결정 누르면 묘하게 렉이 생기고 넘어감 (원래는 안이랬는데 명령서 기억하는
// 로직에서 뭐가 느려진듯?)」): the 결정 frame took 221~282 ms three times (perf_spike, local505 run) while no mod cost scope in that frame
// passed 3 ms (tactic_priority_update with the tactic memory restore: 4.3 ms at most). The pick dialog's own frame had no scope. Its scope
// and the original's scope split the time in the cost file, and a frame over 50 ms logs sortie_pick_frame_slow (army = whole frame µs,
// value = the original's µs) in the same run: one run tells the dialog frame, the screen update (cost file) and the rest apart.
static LONGLONG pick_frequency;
static long long __fastcall pick_frame(Obj dialog,Obj a,Obj c,Obj d) { COST_SCOPE("tactic_priority_pick_frame");
    LARGE_INTEGER begin,mid,end;QueryPerformanceCounter(&begin);
    PickLimit keep(dialog);
    QueryPerformanceCounter(&mid);
    long long r;
    {COST_ORIG("tactic_priority_pick_frame:original");r=next_pick(next_pick_frame,GA(GA_7F6450))(dialog,a,c,d);}
    QueryPerformanceCounter(&end);
    if(!pick_frequency){LARGE_INTEGER f;QueryPerformanceFrequency(&f);pick_frequency=f.QuadPart?f.QuadPart:1;}
    const unsigned long long whole=static_cast<unsigned long long>(end.QuadPart-begin.QuadPart)*1000000ull/static_cast<unsigned long long>(pick_frequency);
    const unsigned long long original=static_cast<unsigned long long>(end.QuadPart-mid.QuadPart)*1000000ull/static_cast<unsigned long long>(pick_frequency);
    if(whole>=50000) {
        static volatile LONG lines;
        if(InterlockedIncrement(&lines)<=100)log_event("sortie_pick_frame_slow",static_cast<unsigned>(whole),static_cast<unsigned>(original),0);
    }
    return r;
}
static long long __fastcall pick_info(Obj dialog,Obj a,Obj c,Obj d) {
    PickLimit keep(dialog);
    return next_pick(next_pick_info,GA(GA_2FE670))(dialog,a,c,d);
}
static bool guards_match() {
    static const unsigned char depart_before[]={0x48,0x8B,0x0C,0x30,0x48,0x83,0xC1,0x04};            // mov rcx,[rax+rsi]; add rcx,4
    if(!GA(GA_7EE1C4) || !GA(GA_145B8D8) || !GA(GA_145B8C0)) {log_event("tactic_priority_guard_rejected",3);return false;}
    // CALL targets and the vtable slots are judged by the Layout hook manager (chain / yield / refuse).
    if(ga::mcmp_at(image,GA(GA_7EE1C4)-sizeof(depart_before),depart_before,sizeof(depart_before))) {log_event("tactic_priority_guard_rejected",2);return false;}
    return true;
}
static bool hooks_ok;   // the three screen hooks are registered (the ambush module plugs in through sortie_screen_bridge.h)
static bool screen_hooks_ready() {return hooks_ok;}
static bool install() {
    load_settings();
    if(!guards_match())return false;
    // 2026-11-18: IP SortiePresets replaces the same 145B8C0/145B8D8 sortie-screen slots. Yield the whole owner: no
    // screen hooks, so ambush (which plugs into them) reports ambush_screen_missing and stays off too.
    if(layout_client::yield_to_peer("tactic_priority",GA(GA_145B8D8))) {mod_features.tactic_priority=false;return true;}
    layout_client::Transaction tx;
    if(!layout_client::vt(GA(GA_145B8D8),reinterpret_cast<void *>(&update),reinterpret_cast<void **>(&next_update)) ||
       !layout_client::vt(GA(GA_145B8C0),reinterpret_cast<void *>(&leave),reinterpret_cast<void **>(&next_leave)) ||
       !layout_client::call(GA(GA_7EE1C4),reinterpret_cast<void *>(&depart),reinterpret_cast<void **>(&next_dispatch))) {
        log_event("tactic_priority_register_rejected");return false;
    }
    tx.done=true;hooks_ok=true;
    // Optional: without them the original pick limit stays (logged); the screen hooks above do not depend on them.
    const bool frame_ok=GA(GA_145C718) && layout_client::vt(GA(GA_145C718),reinterpret_cast<void *>(&pick_frame),reinterpret_cast<void **>(&next_pick_frame))>0;
    const bool info_ok=GA(GA_145C950) && layout_client::vt(GA(GA_145C950),reinterpret_cast<void *>(&pick_info),reinterpret_cast<void **>(&next_pick_info))>0;
    if(!frame_ok || !info_ok)log_event("sortie_pick_limit_rejected",frame_ok?1u:0u,info_ok?1u:0u);
    log_event("tactic_priority_installed",mod_features.tactic_priority?1u:0u);return true;
}
}
