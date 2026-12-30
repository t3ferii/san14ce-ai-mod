// 2P hotseat bridge (user 2026-11-24 "플레이어 = 2세력", docs/MULTIPLAYER_DESIGN.md stage 1). SAN14_Multiplay.dll keeps the
// state (src/multiplay_dll.cpp); this side loads it next to the convenience module and owns four hooks:
//   330B90  player-faction getter (game context +0x3a -> faction object; 179 static callers): answers the guest faction
//           while the guest's own CUserStrategyState runs, the save's player faction at every other time
//   235150  "is this faction the player" (93 callers; the strategy order 44BAD0 and the turn state 44E8B0 branch on it):
//           true for the host and for the guest, so the guest gets a CUserStrategyState and the front seat
//   2350F0  "does this object's faction byte (+0x10) belong to the player": host or guest
//   CStrategyState slot 5 (44E8B0, vtable 13DA3B8+0x28, through the Layout manager): watches the order-list node +0x470
//           advance to learn which faction just got its strategy state, and drains the 2P button click on the UI thread
// The three entries are whole-body replacements (the originals are 42/89/89-byte leaves that only read the table at
// root+0xDF30 and the faction's id slot vt+0x60): a five-byte JMP to a near relay, guarded by the first 16 bytes
// (FNV) of each function. Nothing writes game memory: world+0x3a (the save's player) is never touched, so saves, the
// game-over check and achievements stay the host's. Guest picking = the 「2P」 text button next to 탐색위임/포상위임
// (built by auto_commands' main-screen hooks through auto_commands_links), cycling the living non-tribe factions.
// Guest per save = sidecar <save>.<sha256>.multiplay ("MPLY" + version 1 + 3 pad + 32-byte binding + guest u32, 44 bytes).
// Off / DLL absent / guard mismatch = no hook published = original game.
#include "multiplay_dll_api.h"
#include "multiplay_policy.h"
namespace multiplay_links {static void (*label_control)(Obj button,const wchar_t *text);}   // auto_commands' scoped ui_text (hub-bound)
namespace multiplay {
static const MultiplayApi *api;
static bool tried;
static volatile LONG running;
static CodeLink link_getter,link_is_player,link_owner,link_corps,link_district,link_army;
static Obj relay;
static void(__fastcall *next_strategy_update)(Obj,unsigned long long,unsigned long long,unsigned long long);
[[maybe_unused]] static void __cdecl log_sink(const char *kind,unsigned a,unsigned b,unsigned c) {log_event(kind,a,b,c);}
// ---------------------------------------------------------------- guards (first 16 bytes of each replaced entry and of 44E8B0)
struct Guard {unsigned rva,size;unsigned long long hash;};
static const Guard guards[]={
    {GA(GA_330B90),16,GH(0x46efe658f79d3a52ull)},
    {GA(GA_235150),16,GH(0xdd4d1c3e314e778aull)},
    {GA(GA_2350F0),16,GH(0x72836e3b1f93c809ull)},
    {GA(GA_44E8B0),16,GH(0xf01412d0ab279bd7ull)},
    {GA(GA_8E0200),16,GH(0x9be86be6b6741cb0ull)},   // 세력상세 창 제목·버튼 구성 (replaced with 11 titles)
    {GA(GA_8F76B0),16,GH(0x14f289799a75bc04ull)},   // 세력상세 창 버튼 클릭 분기 (value 10 = ours)
    {GA(GA_5CDB20),16,GH(0x3230add79ee2e992ull)},   // the button-bar builder our replacement calls
    {GA(GA_330B50),16,GH(0x626dca15fe795936ull)},   // player direct corps getter (local334, replaced)
    {GA(GA_D4D70),99,GH(0xfeb6c40982e72505ull)},             // daily corps tree entry (local334, replaced, whole body)
    {GA(GA_D4D00),99,GH(0x6d057f88ec73cbb4ull)}                  // daily army tree entry (local334, replaced, whole body)
};
static bool guards_match() {
    for(const auto &g:guards) {
        if(!g.rva)return false;
        unsigned long long h=0xcbf29ce484222325ull;
        for(unsigned i=0;i<g.size;++i)h=(h^image[g.rva+i])*0x100000001b3ull;
        if(h!=g.hash)return false;
    }
    return true;
}
static bool load() {
    if(tried)return api!=nullptr;
    tried=true;wchar_t path[MAX_PATH];
    DWORD length=GetModuleFileNameW(self_module,path,MAX_PATH);if(!length || length>=MAX_PATH)return false;
    wchar_t *slash=wcsrchr(path,L'\\');if(!slash || wcscpy_s(slash+1,MAX_PATH-static_cast<size_t>(slash+1-path),L"SAN14_Multiplay.dll"))return false;
    HMODULE module=LoadLibraryExW(path,nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    auto get=module?reinterpret_cast<GetMultiplayApi>(GetProcAddress(module,"SAN14MultiplayGetApi")):nullptr;
    const MultiplayApi *found=get?get(multiplay_dll_abi):nullptr;
    if(!found || found->size!=sizeof(MultiplayApi) || found->abi!=multiplay_dll_abi || !found->start || !found->set_guest || !found->guest ||
       !found->active || !found->state_created || !found->strategy_ended || !found->is_player) {
        log_event("multiplay_dll_missing",module?1u:0u,found?1u:0u);return false;
    }
    api=found;
    api->start(
#ifndef NO_RUNTIME_LOG
        &log_sink
#else
        nullptr
#endif
    );
    return true;
}
// ---------------------------------------------------------------- game readers (the originals' own shapes)
static bool on() {return InterlockedCompareExchange(&running,0,0)!=0 && api!=nullptr;}
static Obj game_context() {Obj root=world();return root?pointer(root,0x871E8):nullptr;}
static Obj faction_at(unsigned index) {Obj root=world();return root?pointer(root,0xDF30+(index<multiplay_policy::kForceMax?index:0u)*8):nullptr;}   // 330B90's table read
static unsigned force_id(Obj force) {   // faction vt+0x60: the number 235150 / 2350F0 compare
    if(!force)return 0;
    auto get=*reinterpret_cast<unsigned(__fastcall **)(Obj)>(pointer(force,0)+0x60);return get(force);
}
static bool alive(Obj force) {return force && fn<int(__fastcall *)(Obj)>(GA(GA_331780))(force)!=0;}
static unsigned host_index() {Obj context=game_context();return context?context[0x3a]:0;}
static Obj faction_by_id(unsigned id) {
    if(!id || id>=multiplay_policy::kForceMax)return nullptr;
    Obj direct=faction_at(id);if(direct && force_id(direct)==id)return direct;   // the table index is the id (44BAD0 maps list ints the same way)
    for(unsigned i=1;i<multiplay_policy::kForceMax;++i) {Obj f=faction_at(i);if(f && force_id(f)==id)return f;}
    return nullptr;
}
static unsigned guest() {return on()?api->guest():0;}
// ---------------------------------------------------------------- the three entry replacements
// 330B90(context): index = context+0x3a (u8); index < 0x34 ? root+0xDF30[index] : root+0xDF30[0].
static Obj __fastcall player_force_hook(Obj context) {
    if(on() && context && context==game_context()) {const unsigned a=api->active();if(a) {Obj g=faction_by_id(a);if(g)return g;}}
    return faction_at(context?context[0x3a]:0u);
}
// 235150(force): p = 330B90(context); id = p->vt60(); id != 0 && id == force->vt60().
static int __fastcall is_player_hook(Obj force) {
    Obj host=faction_at(host_index());const unsigned hid=force_id(host);
    if(!hid || !force)return 0;
    const unsigned fid=force_id(force);
    if(hid==fid)return 1;
    return on() && api->is_player(hid,fid)?1:0;
}
// 2350F0(object): p = 330B90(context); 331780(p) && object[0x10] == p->vt60().
static int __fastcall owner_is_player_hook(Obj object) {
    Obj host=faction_at(host_index());
    if(!alive(host) || !object)return 0;
    const unsigned owner=object[0x10];
    if(owner==force_id(host))return 1;
    if(!on())return 0;
    const unsigned g=api->guest();
    return g && owner==g && alive(faction_by_id(g))?1:0;
}
// local334 (user 2026-11-25 「손권군 … 초상화 명령서 안바뀜」 + 「출진한 부대 … 컴퓨터군단이 퇴각으로 성으로」):
// 330B50(context) = the player's direct corps = 230270(root+0xDF30[context+0x3a]) - it reads +0x3a itself, not 330B90, so the
// HUD (portrait, 명령서 = corps resources) and condition 7 (AF3B0) stayed the host's. Same rule as 330B90: the guest's
// direct corps while the guest's own strategy state runs, the host's at every other time.
using CorpsOf=Obj(__fastcall *)(Obj);
static Obj __fastcall direct_corps_hook(Obj context) {
    Obj force=nullptr;
    if(on() && context && context==game_context()) {const unsigned a=api->active();if(a)force=faction_by_id(a);}
    if(!force)force=faction_at(context?context[0x3a]:0u);
    return fn<CorpsOf>(GA(GA_230270))(force);
}
// D4D70(manager,corps) / D4D00(manager,army): the daily corps / army behaviour trees skip the player's direct corps
// (number 22F650(330B50(ctx)) == 22F650(corps) or 22D520(army)) unless 334C30() (context+0x16A8 bit 8) is set. Outside
// the guest's turn 330B50 answers the host, so the guest's direct-corps armies got the computer trees (the retreat).
// Same bodies, plus the guest's direct corps under the same 334C30 condition; the guest's other corps stay delegated AI.
using CorpsNumber=int(__fastcall *)(Obj);
static volatile LONG ai_skips;
static bool guest_direct_number(int number) {
    if(!on())return false;
    const unsigned g=api->guest();Obj f=g?faction_by_id(g):nullptr;
    if(!alive(f))return false;
    Obj corps=fn<CorpsOf>(GA(GA_230270))(f);
    if(!corps || fn<CorpsNumber>(GA(GA_22F650))(corps)!=number)return false;
#ifndef NO_RUNTIME_LOG
    const LONG n=InterlockedIncrement(&ai_skips);if((n&63)==1)log_event("multiplay_ai_skip",static_cast<unsigned>(n),g,static_cast<unsigned>(number));
#endif
    return true;
}
static void __fastcall district_ai_hook(Obj manager,Obj corps) {
    const int own=fn<CorpsNumber>(GA(GA_22F650))(fn<CorpsOf>(GA(GA_330B50))(pointer(world(),0x871E8)));
    const int mine=fn<CorpsNumber>(GA(GA_22F650))(corps);
    if((mine==own || guest_direct_number(mine)) && fn<int(__fastcall *)()>(GA(GA_334C30))()==0)return;
    fn<void(__fastcall *)(Obj,Obj)>(GA(GA_B6730))(pointer(manager,0x18),corps);
}
static void __fastcall army_ai_hook(Obj manager,Obj army) {
    const int own=fn<CorpsNumber>(GA(GA_22F650))(fn<CorpsOf>(GA(GA_330B50))(pointer(world(),0x871E8)));
    const int mine=fn<CorpsNumber>(GA(GA_22D520))(army);
    if((mine==own || guest_direct_number(mine)) && fn<int(__fastcall *)()>(GA(GA_334C30))()==0)return;
    fn<void(__fastcall *)(Obj,Obj)>(GA(GA_B65D0))(pointer(manager,0x28),army);
}
// ---------------------------------------------------------------- 2P button (auto_commands builds it; we own its meaning)
static Obj button;            // UI thread only; cleared by auto_commands' layout_dtor through extra_dropped
static std::wstring label_text() {
    const unsigned g=guest();Obj f=g?faction_by_id(g):nullptr;
    if(!f)return L"2P: 없음";
    const wchar_t *name=fn<const wchar_t *(__fastcall *)(Obj)>(GA(GA_230750))(f);
    std::wstring text=L"2P: ";
    if(name)for(unsigned i=0;i<12 && name[i];++i)text+=name[i];
    return text;
}
static void relabel() {if(button && multiplay_links::label_control)multiplay_links::label_control(button,label_text().c_str());}
// local331 (user 2026-11-24 「메인버튼 … 눌러도 뭐 변하는게 없는데」): a click cycles the guest through the living factions
// (multiplay_policy::next_guest: ascending, host and tribes skipped, after the last back to none). The functor runs on the
// input path, so it only sets a pending bit; strategy_update (CStrategyState slot 5, the UI thread) applies it.
static volatile LONG cycle_pending;
static void __cdecl button_click(void *,void *) {InterlockedExchange(&cycle_pending,1);}
static void cycle_guest() { COST_SCOPE("multiplay:cycle_guest");
    const unsigned host=force_id(faction_at(host_index()));
    unsigned ids[multiplay_policy::kForceMax];unsigned count=0;
    for(unsigned id=1;id<multiplay_policy::kTribeFirst;++id) {
        Obj f=faction_by_id(id);
        if(f && multiplay_policy::guest_candidate(id,host,alive(f)))ids[count++]=id;
    }
    const unsigned before=guest(),next=multiplay_policy::next_guest(before,ids,count);
    api->set_guest(next);relabel();
    log_event("multiplay_cycle",before,next,count);
}
// local330: `node` is the label's own copy root in the main-screen bank (x=872 is in the layout data, no move). With the
// switch off the node is still built and hidden at once, so an unbound copy never draws an empty frame (off = original
// screen); that control is not kept in `button`, so the toggles' show/hide never reveals it. Layout DLL releases both.
static Obj __cdecl extra_build(Obj layout,unsigned node) { COST_SCOPE("multiplay:extra_build");
    if(button)return button;
    Obj made=static_cast<Obj>(layout_client::ui_button(layout,static_cast<int>(node),3,0));   // style 3 hanyou_defo, kind 0 text button
    if(!made) {log_event("multiplay_button_failed",node,on()?1u:0u,0);return nullptr;}
    if(!on()) {layout_client::ui_show(made,0);log_event("multiplay_button_parked",node,0,0);return nullptr;}
    button=made;
    layout_client::ui_text(made,label_text().c_str());   // inside auto_commands' open ui scope
    const int bound=layout_client::ui_click(made,&button_click,nullptr);
    log_event("multiplay_button_built",node,bound==0?1u:0u,guest());
    return made;
}
static void __cdecl extra_visible(bool show) {if(button)layout_client::ui_show(button,show?1:0);}   // inside auto_commands' scope
static void __cdecl extra_dropped() {button=nullptr;}
// ---------------------------------------------------------------- 세력상세 창 (CInfoDetailForceDlg 14AD048): the pick
// Slot 81 (8E0200) builds the window title and the bottom bar from a descriptor: {dialog args a,b; ptr_list vtable 1A3BB00;
// 1A3A7E0; screen title 30F010(0x45C); &window title 30F010(0x3CD); 1; titles[]; count; page +0x328; 56-byte callback
// storage; callback 0; 1} -> 5CDB20(dialog,&desc,0,-2). 5CDB20 allocates `count` kind-0 buttons, widths from the title
// length, value +0x80 = index, click -> slot 79 (8F76B0, switch on 0..9). Our replacement is the same body with 11 titles:
// the 11th is 「2P 지정」 (value 10, no original case). Slot 79 wrapper: value 10 -> toggle the shown faction as the guest.
static const unsigned kTitleIds[10]={0x207,0x208,0x211,0x224,2,0x242,0x829,0x2E1,0x7E,0x837};   // 도시·관·무장·부대·외교·시정·방책·지역이점·교역·첩보
static const wchar_t kPickTitle[]=L"2P 지정";
static void(__fastcall *next_dialog_click)(Obj,Obj,unsigned long long,unsigned long long);
using Text=const wchar_t *(__fastcall *)(unsigned);
static unsigned long long __fastcall dialog_build(Obj dialog,unsigned long long a,unsigned long long b,unsigned long long) { COST_SCOPE("multiplay:dialog_build");
    const Text text=fn<Text>(GA(GA_30F010));
    const wchar_t *titles[11];
    for(unsigned i=0;i<10;++i)titles[i]=text(kTitleIds[i]);
    titles[10]=kPickTitle;
    const wchar_t *window_title=text(0x3CD);
    alignas(16) unsigned char desc[0x98]={};
    *reinterpret_cast<unsigned long long *>(desc+0x00)=a;
    *reinterpret_cast<unsigned long long *>(desc+0x08)=b;
    *reinterpret_cast<Obj *>(desc+0x10)=image+GA(GA_1A3BB00);
    *reinterpret_cast<Obj *>(desc+0x18)=image+GA(GA_1A3A7E0);
    *reinterpret_cast<const wchar_t **>(desc+0x20)=text(0x45C);
    *reinterpret_cast<const wchar_t ***>(desc+0x28)=&window_title;
    *reinterpret_cast<int *>(desc+0x30)=1;
    *reinterpret_cast<const wchar_t ***>(desc+0x38)=titles;
    *reinterpret_cast<int *>(desc+0x40)=11;
    *reinterpret_cast<Obj *>(desc+0x48)=dialog+0x328;
    *reinterpret_cast<int *>(desc+0x90)=1;
    // 5CDB20 takes nine arguments; 8E0200 passes 0 for the five stack ones (param_5 picks the build mode, param_7 adds
    // element 0x5F19). local326-329 passed only four, so stack garbage drew an empty window (user 2026-11-24).
    fn<void(__fastcall *)(Obj,Obj,unsigned,unsigned,int,unsigned,int,unsigned,unsigned)>(GA(GA_5CDB20))(dialog,desc,0,0xFFFFFFFEu,0,0,0,0,0);
    // 5CDB20 keeps the button array at dialog[0x60] and its count at dialog[0x61] (+0x308); also the dialog's vtable RVA.
    log_event("multiplay_dialog_bar",static_cast<unsigned>(*reinterpret_cast<int *>(dialog+0x61*8)),pointer(dialog,0x60*8)?1u:0u,
              static_cast<unsigned>(pointer(dialog,0)-image));
    Obj bar=pointer(dialog,0x1A0);
    if(bar)(*reinterpret_cast<void(__fastcall **)(Obj,int)>(pointer(bar,0)+200))(bar,0);
    Obj callback=pointer(desc,0x88);   // 5CDB20 may leave a callback object here (inline storage at +0x50): released as the original does
    if(callback)(*reinterpret_cast<void(__fastcall **)(Obj,unsigned long long)>(pointer(callback,0)+0x20))(callback,callback!=desc+0x50?1u:0u);
    log_event("multiplay_dialog_built",11,0,0);
    return 1;
}
// The faction the window shows: the dialog's own ptr_list +0x1B0 (filled by its update 50F920 -> 2DE370 -> 5C1430 from the current
// page). ptr_list = {vtable, uint *handle}; head node = node_table[*handle] (DAT_1427D4140, bound DAT_1427D4170); node = {value, next}.
// local334 (local332 log: value 10 arrived, multiplay_pick_no_force): 8F76B0 does not read the dialog's own list; it fills a
// local one with 5C1430 from the current page. Read that page the same way, without the list: page =
// (*(dialog+0x180)+0x130)[*(int *)(*(dialog+0x180)+0x208)]; index node = DAT_1B5F9F0[*page[0x158]] (bound DAT_1B5FA20,
// handle 0x14000 when absent), node = {int index, next +8}; first index <= *(int *)(page+0x1A0) -> page[0x198][index].
// The result must be one of the force table's own objects (world+0xDF30), so nothing else is ever treated as a faction.
static Obj shown_faction(Obj dialog) {
    Obj holder=dialog?pointer(dialog,0x180):nullptr;Obj pages=holder?pointer(holder,0x130):nullptr;
    if(!pages)return nullptr;
    const int at=*reinterpret_cast<int *>(holder+0x208);
    if(at<0 || at>=256)return nullptr;
    Obj page=pointer(pages,static_cast<unsigned>(at)*8);if(!page)return nullptr;
    const unsigned *handle=*reinterpret_cast<const unsigned **>(page+0x158);
    const unsigned kNoHandle=81920;   // the empty-list handle 5C1430 uses (hex 14000)
    const unsigned key=handle?*handle:kNoHandle;
    Obj table=pointer(image,GA(GA_1B5F9F0));const unsigned bound=*reinterpret_cast<const unsigned *>(image+GA(GA_1B5FA20));
    if(!table || key>=bound)return nullptr;
    const int *node=*reinterpret_cast<const int **>(table+static_cast<size_t>(key)*8);
    if(!node || node[0]<0 || node[0]>*reinterpret_cast<int *>(page+0x1A0))return nullptr;
    Obj values=pointer(page,0x198);Obj force=values?pointer(values,static_cast<unsigned>(node[0])*8):nullptr;
    if(!force)return nullptr;
    for(unsigned i=1;i<multiplay_policy::kForceMax;++i)if(faction_at(i)==force)return force;
    log_event("multiplay_pick_not_force",static_cast<unsigned>(node[0]),0,0);
    return nullptr;
}
static void pick(Obj force) { COST_SCOPE("multiplay:pick");
    const unsigned id=force_id(force),host=force_id(faction_at(host_index()));
    unsigned next=guest();
    if(!multiplay_policy::guest_candidate(id,host,alive(force)))log_event("multiplay_pick_rejected",id,host,alive(force)?1u:0u);
    else {next=(id==guest())?0u:id;api->set_guest(next);}
    relabel();
    log_event("multiplay_pick",id,next,host);
}
static void __fastcall dialog_click(Obj dialog,Obj bar,unsigned long long c,unsigned long long d) { COST_SCOPE("multiplay:dialog_click");
    // local331 diagnostic (local330: 「2P 지정」 pressed, no multiplay_pick at all): every slot-79 entry, its button value and
    // the dialog's vtable RVA (the click functor 661580 jumps to dialog vt+0x278, docs/orig ui_native.md 세력상세).
    log_event("multiplay_dialog_click",bar?static_cast<unsigned>(*reinterpret_cast<int *>(bar+0x80)):0xFFFFFFFFu,on()?1u:0u,
              dialog?static_cast<unsigned>(pointer(dialog,0)-image):0u);
    if(on() && bar && *reinterpret_cast<int *>(bar+0x80)==10) {
        Obj force=shown_faction(dialog);
        if(force)pick(force);else log_event("multiplay_pick_no_force",0,0,0);
        return;   // value 10 has no original case: nothing to forward
    }
    next_dialog_click(dialog,bar,c,d);
}
// ---------------------------------------------------------------- CStrategyState slot 5 (44E8B0)
// +0x470 = current order-list node (int faction at +0, next at +8), +0x478 = list end. The original creates the node's
// strategy state and advances +0x470 in the same call, so "the node moved" = "a state for its faction was made".
// The user state's screen (4452B0: HUD, advice window) may be built inside this very call, so the guest is armed BEFORE the
// original when the current node is the living guest, and disarmed again if the node did not advance (nothing was created).
static volatile LONG labels_dirty;   // set by the sidecar restore (load host, no UI frame); drained here
static void __fastcall strategy_update(Obj state,unsigned long long a,unsigned long long b,unsigned long long c) { COST_SCOPE("multiplay:strategy_update");
    const bool live=on();
    Obj before=pointer(state,0x470),end=pointer(state,0x478);
    const unsigned pending=live && before && before!=end?dword(before,0):0u;
    const unsigned previous=live?api->active():0u;
    const bool armed=live && pending && pending==api->guest() && alive(faction_by_id(pending));
    if(armed)api->state_created(pending);
    next_strategy_update(state,a,b,c);
    if(!live)return;
    Obj after=pointer(state,0x470);
    if(after!=before && pending) {
        if(alive(faction_by_id(pending)))api->state_created(pending);   // a dead node only advances: no state, no view change
#ifndef NO_RUNTIME_LOG
        log_event("multiplay_state_created",pending,api->active(),after==end?1u:0u);
#endif
    }
    else if(armed && previous!=pending)api->state_created(previous);   // nothing was made this frame: back to what it was
#ifndef NO_RUNTIME_LOG
    static unsigned frames;   // heartbeat: the click drain depends on this slot running while a user state is on top
    if((++frames%600)==1)log_event("multiplay_frame",frames,api->active(),pending);
#endif
    if(InterlockedExchange(&labels_dirty,0))relabel();
    if(InterlockedExchange(&cycle_pending,0))cycle_guest();
}
// ---------------------------------------------------------------- sidecar (guest per save)
static const size_t kSideSize=44;
static unsigned saved_guest;
static SidecarCache side_cache;
static void side_reset() {if(api) {api->set_guest(0);api->strategy_ended();}}
static void side_snapshot() {saved_guest=guest();}
static bool side_write(const merit::SaveCoordinator::Completed &job,save_host::Written &out) { COST_SCOPE("multiplay:side_write");
    std::vector<uint8_t> bytes(kSideSize,0);
    memcpy(bytes.data(),"MPLY",4);bytes[4]=1;memcpy(bytes.data()+8,job.binding.data(),32);
    memcpy(bytes.data()+40,&saved_guest,4);
    return save_host::store(self_module,save_host::Job{job.name,job.binding},L"multiplay",bytes,side_cache,out);
}
static bool side_restore(const merit::SaveCoordinator::Completed *job) { COST_SCOPE("multiplay:side_restore");
    side_reset();bool restored=false;unsigned g=0;
    if(job && api) {
        wchar_t path[MAX_PATH];
        if(save_host::path(self_module,save_host::Job{job->name,job->binding},L"multiplay",path,MAX_PATH,false)) {
            HANDLE file=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
            if(file!=INVALID_HANDLE_VALUE) {
                unsigned char bytes[kSideSize]={};DWORD got=0;LARGE_INTEGER length={};
                if(GetFileSizeEx(file,&length) && length.QuadPart==static_cast<LONGLONG>(kSideSize) &&
                   ReadFile(file,bytes,static_cast<DWORD>(kSideSize),&got,nullptr) && got==kSideSize &&
                   !memcmp(bytes,"MPLY",4) && bytes[4]==1 && !memcmp(bytes+8,job->binding.data(),32)) {
                    memcpy(&g,bytes+40,4);api->set_guest(g);restored=true;
                }
                CloseHandle(file);
            }
        }
    }
    InterlockedExchange(&labels_dirty,1);
    log_event("multiplay_load",g,restored?1u:0u,0);
    return restored;
}
static const save_host::SidecarPlugin sidecar_plugin={"multiplay",L"multiplay",1,"multiplay_save_written","multiplay_save_write_failed",
    []() {return on();},
    []() {side_snapshot();},
    [](const save_host::Job &job,save_host::Written &out) {return side_write(*static_cast<const merit::SaveCoordinator::Completed *>(job.source),out);},
    []() {side_cache.clear();side_reset();},
    [](const save_host::Job *job) {return side_restore(job?static_cast<const merit::SaveCoordinator::Completed *>(job->source):nullptr);},true};
// ---------------------------------------------------------------- install
static bool prepare_entry(CodeLink &link,unsigned rva,Obj at,void *hook) {
    absolute_jump(at,hook);   // whole-body replacement: no displaced bytes, no return into the original
    return prepare_link(link,rva,0xE9,at);
}
bool install() { COST_SCOPE("multiplay:install");
    if(!mod_features.hotseat)return false;
    if(!guards_match()) {log_event("multiplay_guard_rejected");return false;}
    if(!load())return false;
    relay=allocate_near(image+GA(GA_330B90));if(!relay)return false;
    if(!prepare_entry(link_getter,GA(GA_330B90),relay,reinterpret_cast<void *>(&player_force_hook)) ||
       !prepare_entry(link_is_player,GA(GA_235150),relay+16,reinterpret_cast<void *>(&is_player_hook)) ||
       !prepare_entry(link_owner,GA(GA_2350F0),relay+32,reinterpret_cast<void *>(&owner_is_player_hook)) ||
       !prepare_entry(link_corps,GA(GA_330B50),relay+48,reinterpret_cast<void *>(&direct_corps_hook)) ||
       !prepare_entry(link_district,GA(GA_D4D70),relay+64,reinterpret_cast<void *>(&district_ai_hook)) ||
       !prepare_entry(link_army,GA(GA_D4D00),relay+80,reinterpret_cast<void *>(&army_ai_hook))) {
        VirtualFree(relay,0,MEM_RELEASE);relay=nullptr;log_event("multiplay_prepare_rejected");return false;
    }
    DWORD old;
    if(!VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old) || !FlushInstructionCache(GetCurrentProcess(),relay,96)) {VirtualFree(relay,0,MEM_RELEASE);relay=nullptr;return false;}
    {
        layout_client::Transaction tx;
        static void(__fastcall *next_dialog_build)(Obj,unsigned long long,unsigned long long,unsigned long long);   // replaced whole, never called
        if(!layout_client::vt(GA(GA_13DA3E0),reinterpret_cast<void *>(&strategy_update),reinterpret_cast<void **>(&next_strategy_update)) ||
           !layout_client::vt(GA(GA_14AD2D0),reinterpret_cast<void *>(&dialog_build),reinterpret_cast<void **>(&next_dialog_build)) ||
           !layout_client::vt(GA(GA_14AD2C0),reinterpret_cast<void *>(&dialog_click),reinterpret_cast<void **>(&next_dialog_click))) {
            log_event("multiplay_register_rejected");VirtualFree(relay,0,MEM_RELEASE);relay=nullptr;return false;
        }
        tx.done=true;
    }
    InterlockedExchange(&running,1);
    if(!publish_link(link_getter) || !publish_link(link_is_player) || !publish_link(link_owner) ||
       !publish_link(link_corps) || !publish_link(link_district) || !publish_link(link_army)) {
        restore_link(link_army);restore_link(link_district);restore_link(link_corps);
        restore_link(link_owner);restore_link(link_is_player);restore_link(link_getter);
        InterlockedExchange(&running,0);log_event("multiplay_publish_rejected");return false;
    }
    log_event("multiplay_installed",1,0,0);
    return true;
}
}
