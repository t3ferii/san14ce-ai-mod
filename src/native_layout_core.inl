// SAN14_Layout.dll hook manager (design 4.3 C-1..C-7). User exception 2026-11-05.
// Every code or vtable write goes through this file: vtable slots are written with an 8-byte CAS,
// code with a 16-byte CMPXCHG16B block (a CALL whose rel32 crosses the block is one guarded write),
// and every decision is logged once as installed / chained / yielded / refused / bypassed.
// Nothing here calls a game function; all writes run on the thread that calls the API.
#include "game_addresses.h"
#include "compat_report.h"   // user 2026-11-09: refusals/yields also go to ai행동교정모드호환성.log
#include "ic_gate.h"         // compat1210: chain rules that wait for the Integrated Convenience check
namespace layout {
using Bytes=unsigned char;
static Bytes *image;
static size_t image_size;
static HMODULE self_module;
static volatile LONG published;
static SRWLOCK table_lock=SRWLOCK_INIT;
// ---- log: host module's common log_event writer, buffered until it is connected ----
static SRWLOCK log_lock=SRWLOCK_INIT;
static San14LayoutLogSink sink;
#ifndef NO_RUNTIME_LOG
struct Buffered {char kind[40];unsigned a,b,c;};
static Buffered ring[256];   // s65: the start writes over 64 lines before the writer connects; the rest was lost without a word
static unsigned ring_count,ring_lost;
#endif
static unsigned hash32(const char *text) {
    unsigned h=2166136261u;
    for(;text && *text;++text)h=(h^static_cast<unsigned char>(*text))*16777619u;
    return h;
}
static void emit(const char *kind,unsigned a,unsigned b,unsigned c) {
#ifndef NO_RUNTIME_LOG
    AcquireSRWLockExclusive(&log_lock);
    if(sink)sink(kind,a,b,c);
    else if(ring_count<sizeof(ring)/sizeof(ring[0])) {
        auto &r=ring[ring_count++];strncpy_s(r.kind,sizeof(r.kind),kind,_TRUNCATE);r.a=a;r.b=b;r.c=c;
    } else ++ring_lost;
    ReleaseSRWLockExclusive(&log_lock);
#else
    (void)kind;(void)a;(void)b;(void)c;
#endif
}
// report1220-13: a failure the player may see: the log line plus one line in fail_notes.txt, which the release build has too.
static void emit_fail(const char *kind,unsigned a,unsigned b,unsigned c) {
    fail_note::add(kind,"a=%X b=%X c=%X",a,b,c);
    emit(kind,a,b,c);
}
static void set_sink(San14LayoutLogSink next) {
#ifndef NO_RUNTIME_LOG
    AcquireSRWLockExclusive(&log_lock);
    sink=next;
    if(sink) {
        for(unsigned i=0;i<ring_count;++i)sink(ring[i].kind,ring[i].a,ring[i].b,ring[i].c);
        if(ring_lost)sink("layout_log_lost",ring_lost,ring_count,0);
        ring_count=ring_lost=0;
    }
    ReleaseSRWLockExclusive(&log_lock);
#else
    sink=next;
#endif
}
// ---- who owns a pointer ----
enum class Kind {None,Game,Self,Ours,Foreign,Package};   // Package (리팩토링 1.5단계): a feature package SAN14F_<id>.dll beside Layout
struct Where {Kind kind;wchar_t name[64];};
#ifdef LAYOUT_FIXTURE
struct FakeModule {const Bytes *base;size_t size;wchar_t name[64];};
static FakeModule fake_modules[8];
static unsigned fake_count;
static wchar_t fixture_root[MAX_PATH];
#endif
static bool is_our_dll(const wchar_t *name) {
    static const wchar_t *const names[]={L"SAN14_Convenience.dll",L"SAN14_CombatAI.dll",L"SAN14_CCZ.dll"};
    for(const wchar_t *n:names)if(!_wcsicmp(name,n))return true;
    return false;
}
// 리팩토링 1.5단계 (2026-12-14): feature packages SAN14F_<id>.dll. A value that points into one is another of our owners (classify:
// OtherOwn, refused as a second owner instead of chained behind as a foreign mod), but never Kind::Ours: the whitelist rows (C-1) stay
// with the three DLL names above because other mods (fog 1.7, yuga) know only those names; a package cannot own such a slot
// (tools/check_package_boundary.py B7). Only a DLL in Layout's own folder counts (a same-named DLL elsewhere stays foreign).
static bool is_package_dll(const wchar_t *name) {
    const size_t n=wcslen(name);
    return n>11 && !_wcsnicmp(name,L"SAN14F_",7) && !_wcsicmp(name+n-4,L".dll");
}
static bool beside_layout(const wchar_t *path,size_t folder) {
    wchar_t own[MAX_PATH];
    const DWORD length=self_module?GetModuleFileNameW(self_module,own,MAX_PATH):0;
    if(!length || length>=MAX_PATH)return false;
    const wchar_t *base=wcsrchr(own,L'\\');
    return base && static_cast<size_t>(base+1-own)==folder && !_wcsnicmp(own,path,folder);
}
static Where module_of(const void *p) {
    Where w={Kind::None,{}};
    if(!p)return w;
    auto at=static_cast<const Bytes *>(p);
#ifdef LAYOUT_FIXTURE
    for(unsigned i=0;i<fake_count;++i)
        if(at>=fake_modules[i].base && at<fake_modules[i].base+fake_modules[i].size) {
            wcscpy_s(w.name,fake_modules[i].name);
            w.kind=is_our_dll(w.name)?Kind::Ours:is_package_dll(w.name)?Kind::Package:Kind::Foreign;return w;
        }
#endif
    if(image && at>=image && at<image+image_size) {w.kind=Kind::Game;wcscpy_s(w.name,L"game");return w;}
    HMODULE module=nullptr;
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
        static_cast<LPCWSTR>(p),&module) || !module)return w;
    if(module==self_module) {w.kind=Kind::Self;wcscpy_s(w.name,L"SAN14_Layout.dll");return w;}
    if(module==GetModuleHandleW(nullptr)) {w.kind=Kind::Game;wcscpy_s(w.name,L"game");return w;}
    wchar_t path[MAX_PATH];
    DWORD length=GetModuleFileNameW(module,path,MAX_PATH);
    if(!length || length>=MAX_PATH) {w.kind=Kind::Foreign;wcscpy_s(w.name,L"?");return w;}
    const wchar_t *base=wcsrchr(path,L'\\');base=base?base+1:path;
    wcsncpy_s(w.name,base,_TRUNCATE);
    w.kind=is_our_dll(w.name)?Kind::Ours:is_package_dll(w.name) && beside_layout(path,static_cast<size_t>(base-path))?Kind::Package:Kind::Foreign;
    return w;
}
enum class Verdict {Original,Ours,Foreign,Heap,OtherOwn};
// C-2: original -> install; our own value -> nothing to do; another module image -> chain
// candidate; heap/unmapped -> refuse; another SAN14 DLL's value (a second owner) -> refuse.
static Verdict classify(const void *value,const void *original,const void *replacement,const wchar_t *original_module) {
    if(original && value==original)return Verdict::Original;
    if(replacement && value==replacement)return Verdict::Ours;
    Where w=module_of(value);
    switch(w.kind) {
    case Kind::None:return Verdict::Heap;
    case Kind::Self:case Kind::Ours:case Kind::Package:return Verdict::OtherOwn;
    case Kind::Game:return Verdict::Foreign;
    default:break;
    }
    if(original_module && !_wcsicmp(w.name,original_module))return Verdict::Original;
    return Verdict::Foreign;
}
// compat1210h (LAYOUT_CHAIN_RELAY): another mod's hook manager puts a 14-byte absolute relay near the game for each E8/E9 it writes
// (FF 25 disp32, the 8-byte cell holds the far target). Returns that far target, nullptr when p is not such a relay.
static bool relay_readable(const void *p,size_t n) {
#ifdef LAYOUT_FIXTURE
    return p!=nullptr && n!=0;
#else
    MEMORY_BASIC_INFORMATION m{};
    if(!p || !VirtualQuery(p,&m,sizeof(m)) || m.State!=MEM_COMMIT || (m.Protect&(PAGE_GUARD|PAGE_NOACCESS)))return false;
    return static_cast<const Bytes *>(p)+n<=static_cast<const Bytes *>(m.BaseAddress)+m.RegionSize;
#endif
}
static const void *relay_far(const void *p) {
    if(!relay_readable(p,14))return nullptr;
    const Bytes *r=static_cast<const Bytes *>(p);
    // fog1212: sam14 안개 INTEL104 gateway entry `48 B8 imm64 FF E0` (mov rax,far; jmp rax): far = the imm64.
    if(r[0]==0x48 && r[1]==0xB8 && r[10]==0xFF && r[11]==0xE0)return *reinterpret_cast<const void *const *>(r+2);
    if(r[0]!=0xFF || r[1]!=0x25)return nullptr;
    const Bytes *cell=r+6+*reinterpret_cast<const int *>(r+2);
    if(!relay_readable(cell,8))return nullptr;
    return *reinterpret_cast<const void *const *>(cell);
}
static bool relay_into_foreign(const void *p) {
    const void *far_target=relay_far(p);
    return far_target && module_of(far_target).kind==Kind::Foreign;
}
// ---- compatibility detection ----
static bool game_directory(wchar_t *out) {
#ifdef LAYOUT_FIXTURE
    if(fixture_root[0])return !wcscpy_s(out,MAX_PATH,fixture_root);
#endif
    DWORD length=GetModuleFileNameW(nullptr,out,MAX_PATH);
    if(!length || length>=MAX_PATH)return false;
    wchar_t *slash=wcsrchr(out,L'\\');if(!slash)return false;*slash=0;return true;
}
// compat1212-16 (user 2026-12-12 「통패나 sam14 모드 안깔려있으면 우리모드만 단독으로 잘 작동하는거 맞지? … 단독일때 작동 안하거나 하면 안돼」):
// the IP uninstaller keeps module inis whose text changed (our same-feature choices write them), so a leftover
// SAN14Mods\modules\*.ini alone must not make ours yield. An R1 module ini counts only while the IP core file is there too.
static bool r1_core_present() {
    wchar_t path[MAX_PATH];
    if(!game_directory(path) || wcscat_s(path,L"\\SAN14Mods\\Core\\SAN14_ModCore.dll"))return false;
    return GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES;
}
// R1 (integrated patch) modules are switched by <game>\SAN14Mods\modules\<Name>.ini [Mod] Enabled.
static int peer_present_impl(const wchar_t *name) {
    if(!name || !*name)return 0;
    size_t length=wcslen(name);
    if(length>4 && !_wcsicmp(name+length-4,L".ini")) {
        wchar_t path[MAX_PATH];
        if(!game_directory(path) || wcscat_s(path,L"\\SAN14Mods\\modules\\") || wcscat_s(path,name))return 0;
        if(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES)return 0;
        if(!r1_core_present())return 0;   // compat1212-16: a leftover module ini after the IP uninstaller is not a peer
        return GetPrivateProfileIntW(L"Mod",L"Enabled",0,path)!=0?1:0;
    }
    return GetModuleHandleW(name)?1:0;
}
// Same-function peers (Q2/Q8, design 8.2). An owner yields when ANY of its rules holds; a rule holds when ALL its
// conditions hold. Conditions read files under the game folder only (ini keys, file existence) or a loaded module.
// R1 module inis are <game>\SAN14Mods\modules\<Name>.ini [Mod] Enabled; a missing file/key counts as the default.
// Owner names are fixed by the P3 registry (src/layout_registry.h); unknown owners never yield.
enum class Cond {Ini,File,Module,IniExists};   // IniExists: the file must exist, then the key (missing = fallback) != 0
// above (compat1210g-10, 0 for every older row): a nonzero value makes an Ini/IniExists condition hold only when the key is above it
// (Range.ini BowNaval 2 = standard, 3..4 = wider).
struct PeerCond {Cond kind;const wchar_t *path;const wchar_t *section;const wchar_t *key;int fallback;int above;};
struct PeerRule {const char *owner;unsigned count;PeerCond conds[4];};
#define R1_MOD(file) {Cond::Ini,L"SAN14Mods\\modules\\" file,L"Mod",L"Enabled",0}
#define R1_BRIDGE(key) {Cond::Ini,L"SAN14Mods\\modules\\ModPackBridge.ini",L"ModPack",key,0}
static const PeerRule peer_rules[]={
    {"traits9",1,{R1_MOD(L"Traits9Check.ini")}},
    // 2026-11-18 IP R43.42: the module ini was renamed Mod09_Traits9Check.ini; both names count.
    {"traits9",1,{R1_MOD(L"Mod09_Traits9Check.ini")}},
    // local236: the traits9 all-screens grids (native_traits9_screens.inl) are our rewrite of the IP SAN14_Traits9_UI.dll screens,
    // which that module installs on the same slots and call sites: yield to it the same way.
    {"traits9_screens",1,{R1_MOD(L"Traits9Check.ini")}},
    {"traits9_screens",1,{R1_MOD(L"Mod09_Traits9Check.ini")}},
    {"traits9_screens",1,{{Cond::Module,L"SAN14_Traits9_UI.dll",nullptr,nullptr,0}}},
    {"trait_hover",2,{R1_MOD(L"ModPackBridge.ini"),R1_BRIDGE(L"TraitHover")}},
    {"collab",2,{R1_MOD(L"ModPackBridge.ini"),R1_BRIDGE(L"Collab")}},
    {"stats200",2,{R1_MOD(L"ModPackBridge.ini"),R1_BRIDGE(L"Stats200")}},
    // 2026-11-18 IP R43.42: stats 200 moved out of ModPackBridge (which now always writes Stats200=0) into Stats200New.
    {"stats200",1,{R1_MOD(L"Stats200New.ini")}},
    // 2026-11-18 IP R43.42 1번 ModSettings hooks the native 141F250/141F270 settings slots and expert_ingame yielded to it.
    // compat1210g-05 (user 2026-12-11 「모드 설정 창 이건 훅걸어서 호환코드짜 통패쪽이 아마 숙련설정2 가 아닌걸로 알고있는데」): its window is
    // the senior settings screen opened in mode 2 (mod_settings.cpp ModEnter: state+0x490==2), ours acts only in the in-game mode 1, so
    // expert_ingame now chains after it like the other expert_links slots (chain rule expert_links) and no longer yields.
    // 2026-11-18 IP R43.42 SortiePresets hooks the same tactic-list slots as tactic_priority: compat1210 chains after it (chain_rules).
    // 2026-11-18 IP R43.42 DragLearn hooks the same book/officer drag sites as drag_learn.
    {"drag_learn",1,{R1_MOD(L"DragLearn.ini")}},
    // compat1210h: its death part is BattleDeathNotices (missing = 1, patch27_ui.cpp keys[2]); Patch27Features (missing = 1) is all of 25번.
    // No Options.ini at all = no yield (the IP installer writes it for item 25 / item 1, fixture "module alone").
    {"battle_deaths",3,{R1_MOD(L"Patch27.ini"),{Cond::IniExists,L"SAN14Mods\\Patch27\\Options.ini",L"Features",L"Patch27Features",1},
                        {Cond::IniExists,L"SAN14Mods\\Patch27\\Options.ini",L"Features",L"BattleDeathNotices",1}}},
    {"region_officers",2,{R1_MOD(L"RegionOfficer.ini"),{Cond::Ini,L"SAN14Mods\\modules\\RegionOfficer.ini",L"RegionOfficer",L"Face",0}}},
    // compat1210d: DomesticAI hooks the 7B17B CALL inside 7B0B0, not our 134F918 slot, and its switch is [DomesticAI] AiRotate (off =
    // the original call passes through, domestic_ai.cpp), so the same-feature choice below writes that key and the rule reads it.
    {"domestic_selection",2,{R1_MOD(L"DomesticAI.ini"),{Cond::Ini,L"SAN14Mods\\modules\\DomesticAI.ini",L"DomesticAI",L"AiRotate",1}}},
    // merit_prisoner / R1 PrisonerReturn: compat1210 chains after it (chain_rules) instead of yielding the 13A9BF0 save slot.
    {"scene_yield",1,{R1_MOD(L"SceneSkip.ini")}},
    {"scene_yield",1,{{Cond::Module,L"SAN14_SceneSkip.dll",nullptr,nullptr,0}}},
    // compat1210d (user 2026-12-10 「군사보고랑 통패 스킵은 … 둘다 살릴수있다고 봐」): no hook yields to this owner. It only lets the
    // same-feature choice turn off SceneSkip's turn-end result window ([SceneSkip] Summary, read at its start; missing = 1), the one
    // part that repeats the briefing; the scene skips and the camera switch stay. Summary=0 leaves the game history lines as they are.
    {"scene_summary",2,{R1_MOD(L"SceneSkip.ini"),{Cond::Ini,L"SAN14Mods\\modules\\SceneSkip.ini",L"SceneSkip",L"Summary",1}}},
    // compat1210g (user 2026-12-11 list): rules read only by the same-feature rows below. ai_search2 never yields (ours fixed: the row
    // switches 26번 AISearch off); range_wedge / population / auto_reward / auto_search yield in the convenience module (split_layout_yield).
    {"ai_search2",2,{R1_MOD(L"ExtBridge.ini"),{Cond::Ini,L"SAN14Mods\\modules\\ExtBridge.ini",L"Ext",L"AISearch",0}}},
    {"range_wedge",3,{R1_MOD(L"Range.ini"),{Cond::Ini,L"SAN14Mods\\modules\\Range.ini",L"Range",L"Enabled",1},
        {Cond::Ini,L"SAN14Mods\\modules\\Range.ini",L"Range",L"BowNaval",2,2}}},
    // refactor1214-61: ExtBridge.ini is shared by several items and its defaults say Population=1 even without 28번; the feature's own DLL is
    // only there when the player picked 28번, so without it our 인구 배율 runs.
    {"population",4,{R1_MOD(L"ExtBridge.ini"),{Cond::Ini,L"SAN14Mods\\modules\\ExtBridge.ini",L"Ext",L"Population",0},
        {Cond::Ini,L"SAN14Mods\\modules\\ExtBridge.ini",L"Population",L"Bonus",1},
        {Cond::File,L"SAN14Mods\\Ext\\SAN14_Population.dll",nullptr,nullptr,0}}},
    // 2번 자동 포상·자동인사 lives in 통합편의 itself (SAN14_IntegratedConvenience.dll, its own memory and save; AutoPersonnelRepair only
    // repairs it), so the rule is the 통합편의 module. Its row writes nothing: "theirs" = ours yields, "ours" = ours runs (compat_hold 0).
    // refactor1214-61: 통합편의 comes with every choice, 2번 is one switch of it: San14ModSettings.ini [Convenience] AutoPersonnelModule,
    // which the IP installer writes as 0 when 2번 is left out. 통합편의 reads it at start (2C5B0 table, missing = 1) and its 2번 run
    // (63D60) does nothing while it is 0, so ours yields only while it is on.
    {"auto_reward",2,{R1_MOD(L"IntegratedConvenience_GreenlandCompat.ini"),{Cond::Ini,L"San14ModSettings.ini",L"Convenience",L"AutoPersonnelModule",1}}},
    // compat1212-16 (user 2026-12-12 「논공은 우리꺼랑 통패꺼랑 하나만 선택가능해야해. 둘다 같은칸을 써」): 13번 MeritTraits (논공 개성 가챠)
    // goes through the same merit entries as our 논공 확장 (F_BONUS 2ABDE0, F_STATUS 6DBAA0 - native_merit_links.inl). Its switch is its
    // module ini. Only the choice row below and split_layout_yield read this owner.
    {"merit_gacha",1,{R1_MOD(L"MeritTraits.ini")}},
    {"scene_skip",1,{R1_MOD(L"SceneSkip.ini")}},   // compat1212-18: read only by the fixed row below
    {"auto_search",2,{R1_MOD(L"IntegratedConvenience_GreenlandCompat.ini"),{Cond::Ini,L"San14ModSettings.ini",L"Convenience",L"AutoPersonnelModule",1}}},
    // Q8: R1 progress-speed extension (Integrated Convenience ProgressSpeedModule) patches the same 898957 tail jump.
    {"speed_buttons",2,{R1_MOD(L"IntegratedConvenience_GreenlandCompat.ini"),{Cond::Ini,L"San14ModSettings.ini",L"Convenience",L"ProgressSpeedModule",0}}},
    // Q8: R1 FPS120 may coexist; only recorded (owner is never given the YIELD flag).
    {"fps120_note",1,{R1_MOD(L"FPS120.ini")}},
    // 8.7: R1 FastMenu (ExtBridge) does the same busy-slot / layout-pin job.
    {"fast_menu",3,{{Cond::Ini,L"SAN14Mods\\Ext\\SAN14_FastMenu.ini",L"FastMenu",L"Enabled",0},R1_MOD(L"ExtBridge.ini"),
        {Cond::Ini,L"SAN14Mods\\modules\\ExtBridge.ini",L"Ext",L"FastMenu",0}}},
    {"layout_keep",3,{{Cond::Ini,L"SAN14Mods\\Ext\\SAN14_FastMenu.ini",L"FastMenu",L"PinSlowLayouts",0},R1_MOD(L"ExtBridge.ini"),
        {Cond::Ini,L"SAN14Mods\\modules\\ExtBridge.ini",L"Ext",L"FastMenu",0}}},
    // U35 (2026-11-10): R1 IC memcmp's the 870470 wrapper body (design C7). compat1210: that check runs once at start (IC 전역 확인
    // 65번), so the wrapper E8 now waits for the IC check instead of yielding to any R1 folder (chain_rules, module nullptr).
    // U35 local29 yielded face_keep_portrait to any SAN14Mods folder. compat1210g-14 (user 2026-12-11 「렉 제거 「초상화 유지」우리껄로」):
    // removed - no gallery mod hooks 892234/670AF1/670B53/670BA2 (R43.57 source, IC ranges, sam14 copies: §10 B7), so ours always installs.
    // compat1210 (user 2026-12-10 「중개 이혼 이런건 그모드한테 완전히 줘도 상관없어」, only when detected): mediation_plus yields as
    // a whole (yield_to_peer in its install) to sam14 Batteki's mediation candidates or Yuga's mediation / divorce button.
    {"mediation_plus",2,{{Cond::File,L"SAN14_Batteki.dll",nullptr,nullptr,0},{Cond::Ini,L"San14ModSettings.ini",L"Batteki",L"Mediation",1}}},
    {"mediation_plus",3,{{Cond::File,L"SAN14_Yuga.dll",nullptr,nullptr,0},{Cond::Ini,L"San14ModSettings.ini",L"Yuga",L"Enable",1},
        {Cond::Ini,L"San14ModSettings.ini",L"Yuga",L"Mediation",1}}},
    {"mediation_plus",3,{{Cond::File,L"SAN14_Yuga.dll",nullptr,nullptr,0},{Cond::Ini,L"San14ModSettings.ini",L"Yuga",L"Enable",1},
        {Cond::Ini,L"San14ModSettings.ini",L"Yuga",L"Divorce",1}}},
    // 8.2 file-existence form for the Batteki / Yuga mediation rule (xinput1_3 load order makes GetModuleHandle unreliable).
    // No registry row uses it: with 6D7D90 handed over only the 70E9C1 byte check remains; kept for a fallback that yields 6D7D90.
    {"mediation_fallback",2,{{Cond::File,L"SAN14_Batteki.dll",nullptr,nullptr,0},{Cond::Ini,L"San14ModSettings.ini",L"Batteki",L"Mediation",1}}},
    {"mediation_fallback",3,{{Cond::File,L"SAN14_Yuga.dll",nullptr,nullptr,0},{Cond::Ini,L"San14ModSettings.ini",L"Yuga",L"Enable",1},
        {Cond::Ini,L"San14ModSettings.ini",L"Yuga",L"Mediation",1}}},
};
// compat1210 (user 2026-12-10 「상대모드에 훅을 걸어서 우리 모드랑 같이 호환가능한 코드를 짜는거지 … 충돌부분만 동시에 돌아가게」,
// 「조건은 감지하면이야」): owners that hook the same slot or CALL as a detected R1 module but do a different job. R1 modules install
// through ModCore InstallHooks, which refuses a site whose bytes are not the expected original ones (and shows a conflict dialog), so
// the R1 module must write first and we chain on its value (the CHAIN_OK path of install_slot/install_call). While a rule holds the
// owner's hooks wait (chain_wait_*). Different from peer_rules: nobody gives the feature up. docs/references/gallery_compat_20261210.md.
// compat1210c: site_id (a GA id, resolved when a hook is held; 0 = every hook of the owner) limits a rule to one slot/CALL, so the
// owner's other hooks go in at once. A hook waits until every rule that holds it has released it (one bit per rule). grace_ms /
// load_ms replace kChainGraceMs / kChainLoadMs when nonzero. in_module: the site counts as taken only when its value (slot value or
// CALL target) lies inside the rule's module image, not merely when it differs from the original.
struct ChainRule {const char *owner;const wchar_t *module;PeerCond cond;bool after_ic;unsigned site_id;uint32_t grace_ms,load_ms;bool in_module;};
// sam14 안개 (SAN14_FogTrial.dll, loaded by its FogLoader at the first DirectInput8Create): its CORE31 part refuses to start when the
// main-map update slot 13D9458 no longer holds 44ED30 (one comparison right after it loads, its table 0x178dd0/0x178f90); its C48 part
// writes the same slot later and accepts our Layout value on it ("C48 chained the AI mod's main-map update"). So our two 13D9458
// owners wait until FogTrial has written the slot or has been loaded for 30 s.
#define FOG_FILE {Cond::File,L"SAN14_FogTrial.dll",nullptr,nullptr,0}
#define FOG_MINI {Cond::File,L"SAN14Mods\\Minimap\\SAN14_FogTrial.dll",nullptr,nullptr,0}   // 통합패치 미니맵 폴더의 같은 DLL
static const ChainRule chain_rules[]={
    {"expert_links",L"SAN14_ModSettings.dll",R1_MOD(L"ModSettings.ini"),false,0,0,0,false},             // 1번 설정 화면 slots 141ED58/141F250/141F270
    {"advisor_briefing",L"SAN14_DomesticTalent.dll",R1_MOD(L"DomesticTalent.ini"),false,GA_13D9458,0,0,false},   // 22번 frame slot 13D9458
    {"advisor_briefing",L"SAN14_FogTrial.dll",FOG_FILE,false,GA_13D9458,30000,0,true},   // compat1210c: sam14 안개 CORE31
    {"scenario_editor",L"SAN14_FogTrial.dll",FOG_FILE,false,GA_13D9458,30000,0,true},    // compat1210c: editor us_update, same slot
    // fog1212 (user 2026-12-12 「안개모드도 호환코드에 작성해줘」, gallery report v18.2 「거부 traits9 0x007D791F 힙 주소」): FogTrial
    // INTEL104 (apply_recovery, intel104_calls_valid) writes its 20 CALLs only when every one still holds the original E8, then
    // points each at a 16-byte gateway entry `48 B8 imm64 FF E0` near the game. 7D791F (sortie pick list -> 2C2BA0) is one of them:
    // wait until FogTrial has written it (any value but the original; the gateway is outside its image) or 30 s, then chain on it.
    {"traits9",L"SAN14_FogTrial.dll",FOG_FILE,false,GA_7D791F,30000,0,false},
    {"traits9",L"SAN14_FogTrial.dll",FOG_MINI,false,GA_7D791F,30000,0,false},
    // fog1212-04 (user 2026-12-12 「안개모드 감지하면 안개가 걸때까지 기다렸다가 이어걸어」): FogTrial extension_install refuses a slot
    // that holds anything but the original (startup_conflict, feature off). Slots it shares with us: 13AF800 「INTEL92 person」
    // (person selector init, ours recruit_ui) and 14AD2C0 「UI144 force detail lists」 (세력상세 slot 79, ours multiplay). Wait until
    // its value lies inside FogTrial, then chain on it. (13AF608 is only compared as a vtable address by INTEL94: no rule; 9332B0,
    // compared by its MINIMAP terrain pill signature, waits in native_advisor_briefing.inl trait_gate.)
    {"recruit_ui",L"SAN14_FogTrial.dll",FOG_FILE,false,GA_13AF800,30000,0,true},
    {"recruit_ui",L"SAN14_FogTrial.dll",FOG_MINI,false,GA_13AF800,30000,0,true},
    {"multiplay",L"SAN14_FogTrial.dll",FOG_FILE,false,GA_14AD2C0,30000,0,true},
    {"multiplay",L"SAN14_FogTrial.dll",FOG_MINI,false,GA_14AD2C0,30000,0,true},
    // 16번 tactic list slots 145B8D8/145B8C0. refactor1214-61: one rule per slot - as one owner-wide rule it waited for all five sites
    // (three of them never taken), so every start ended on the 15 s grace time with "the other module does not hook this site".
    {"tactic_priority",L"SAN14_SortiePresets.dll",R1_MOD(L"SortiePresets.ini"),false,GA_145B8D8,0,0,false},
    {"tactic_priority",L"SAN14_SortiePresets.dll",R1_MOD(L"SortiePresets.ini"),false,GA_145B8C0,0,0,false},
    // compat1210g-13 (user 2026-12-11 「명승 연출 생략 우리껄로해」): 4번 SettingsHelpScenic skips the same scenic video on 13D5F90/144A278;
    // switching its module off would drop its settings help too. Ours goes on top of its slot values: our tick finishes the scene first
    // (state 2 -> 3 with our result and history line), then its function sees a finished scene; when our briefing topic leaves the
    // scene alone, its skip still runs.
    {"scenery",L"SAN14_SettingsHelpScenic.dll",R1_MOD(L"SettingsHelpScenic.ini"),false,0,0,0,false}, // 4번 scenic slots 13D5F90/144A278
    {"merit_prisoner",L"SAN14_PrisonerReturn.dll",R1_MOD(L"PrisonerReturn.ini"),false,0,0,0,false},     // 21번 save slot 13A9BF0
    // module nullptr: no other hook to chain on; the owner only waits for the IC start check (its site lies in an IC range that IC
    // compares once at start and then switches IC features off when it differs): 3F6704 = IC 전역 확인 1번, 87049C = 65번.
    // Same detection as ic_gate::installed(): the GreenlandCompat ini exists and [Mod] Enabled (missing = 1) != 0.
    {"layout_input",nullptr,{Cond::IniExists,L"SAN14Mods\\modules\\IntegratedConvenience_GreenlandCompat.ini",L"Mod",L"Enabled",1},true,0,0,0,false},
    {"layout_keep_wrap",nullptr,{Cond::IniExists,L"SAN14Mods\\modules\\IntegratedConvenience_GreenlandCompat.ini",L"Mod",L"Enabled",1},true,0,0,0,false},
    // refactor1214-61: 통합편의 2번 writes 8 CALLs (its table 0x106830), one of them our 44F281, and leaves all 8 out when one of them is not
    // original any more. Its completion signal comes after that write, so the whole group waits for it and then goes on top of its
    // value (a ModCore relay: CHAIN_RELAY in the registry). All six sites wait: the group is all-or-none and must not go in by halves.
    {"auto_buttons",nullptr,{Cond::IniExists,L"SAN14Mods\\modules\\IntegratedConvenience_GreenlandCompat.ini",L"Mod",L"Enabled",1},true,0,0,0,false},
};
#undef FOG_FILE
#undef FOG_MINI
#undef R1_MOD
#undef R1_BRIDGE
static bool cond_holds(const PeerCond &c) {
    if(c.kind==Cond::Module)return GetModuleHandleW(c.path)!=nullptr;
    if(!_wcsnicmp(c.path,L"SAN14Mods\\modules\\",18) && !r1_core_present())return false;   // sam14 files (Fog121 …) are not R1 modules
    wchar_t path[MAX_PATH];
    if(!game_directory(path) || wcscat_s(path,L"\\") || wcscat_s(path,c.path))return false;
    if(c.kind==Cond::File)return GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES;
    if(c.kind==Cond::IniExists && GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES)return false;
    const int value=static_cast<int>(GetPrivateProfileIntW(c.section,c.key,c.fallback,path));
    return c.above?value>c.above:value!=0;
}
// The peer rules as written (the other mod's feature is on by its own files).
static bool peer_rules_hold(const char *owner) {
    for(const auto &r:peer_rules) {
        if(strcmp(owner,r.owner))continue;
        bool all=true;
        for(unsigned i=0;i<r.count && all;++i)all=cond_holds(r.conds[i]);
        if(all)return true;
    }
    return false;
}
// compat1210 same-feature choices (proposal confirmed 2026-12-10: 「우리 기능을 골랐을 때 상대가 공개한 끄기 키만 바꿉니다. 원래 값은
// 기록해 두어 되돌릴 수 있게」). 기능설정.ini [compat] <key>: 0 (default) = the gallery mod keeps the feature and ours yields through
// its peer rule above; 1 = ours: while our feature and its group are on and the other mod's feature is detected on (its peer rule
// holds), the other mod's published switch is set to 0 and its old text kept in [compat] <key>_prev; when the choice (or our
// feature) goes back to 0 that text is written back. Runs once in initialize(), before any owner asks for a peer.
// The integrated patch has dxgi/version/dinput8 loaders, so it may have read its files before us: when its ModCore or the module is
// already loaded at the write, this start keeps the old split (compat_hold) and the change counts from the next start.
// compat1210d (user 2026-12-10 「통패 기능중에 우리 모드랑 비슷한게 많아.. 그것들 우리가 더 제대로 구현한게 많은데」, counter-proposal
// A 「추천안대로」): five more rows, installer default 1 (ours first). group = the [groups] master the row needs, the same as its
// installer group (the installer ANDs it; nullptr only where our key already is that master); also = a second owner that yields to
// the same switch. The editor's stats200 stands with every AI group off, but its choice row sits in the convenience group: a row
// without a group is an installer master.
// Left out on purpose (docs/references/gallery_compat_20261210.md §9): 9칸 and 개성 툴팁 (IC loads SAN14_Traits9.dll whenever the
// file is there and 13번 MeritTraits loads SAN14_Traits9_UI.dll itself; that UI owns the same 146 hover slots as trait_hover, and
// neither has a published switch), 명승 연출 (only the whole SettingsHelpScenic module can be switched, which also drops its
// settings help; its skip does our job), 지역담당관 (34번 now only colours names, Face=0: no same feature; the guard refusal is a
// different cause, logged by index in native_region_officers.inl).
// compat1210g (user 2026-12-11): off = the text written to the other mod's switch for "ours" (nullptr = "0"); fixed = ours whenever our
// feature (and group) is on, without a [compat] key (user 「우리껄로해」: 콜라보, 능력치 200, 전법서 다중 습득, 2차 탐색 제한).
struct CompatChoice {const char *owner;const wchar_t *key,*our_section,*our_key,*path,*section,*name,*label,*module,*group;const char *also;
    const wchar_t *off;bool fixed;
    bool peer_first;   // compat1212-18: a missing [compat] key means 0 (the other mod first), the installer default of this row
};
static const CompatChoice compat_choices[]={
    // compat1210h (user 2026-12-11 「전사 알림 ↔ 우리 전사 연출 이건 우리코드써」, 「…전사 알림…-> 선택」; installer default 1 = ours): "ours"
    // writes only its BattleDeathNotices=0 - the rest of 25번 (remote recruitment, posts while deployed, names) stays on. Its five death
    // hooks stay in place and pass through; battle_deaths waits for them and chains after them (native_battle_deaths.inl patch27).
    // compat1210..1210g wrote Patch27Features=0 here: migrate_battle_deaths() gives that value back once.
    {"battle_deaths",L"battle_deaths",L"extensions",L"battle_deaths",L"SAN14Mods\\Patch27\\Options.ini",L"Features",L"BattleDeathNotices",
     L"전사 연출·게임 기록",L"SAN14_Patch27.dll",L"convenience",nullptr},
    {"drag_learn",L"drag_learn",L"officer_ui",L"drag_learn",L"SAN14Mods\\modules\\DragLearn.ini",L"Mod",L"Enabled",
     L"전법서 끌어 배우기",L"SAN14_DragLearn.dll",L"convenience",nullptr,nullptr,true},
    {"speed_buttons",L"speed_buttons",L"game_flow",L"speed_buttons",L"San14ModSettings.ini",L"Convenience",L"ProgressSpeedModule",
     L"진행 속도 버튼",L"SAN14_IntegratedConvenience.dll",L"convenience",nullptr},
    // 9번 콜라보: ModPackBridge loads SAN14_Collab.dll (13AA260/13A9E28 only) when [ModPack] Collab is on.
    {"collab",L"collab",L"extensions",L"tooltip_collab",L"SAN14Mods\\modules\\ModPackBridge.ini",L"ModPack",L"Collab",
     L"콜라보 개성·전법 해금",L"SAN14_Collab.dll",L"convenience",nullptr,nullptr,true},
    // 17번 능력치 상한 200: the module switch (ModPackBridge Stats200 is always 0 since R43.42). Ours is the editor's (any group).
    // compat1210g-07 (user 「시나리오에디터는 확실히 우리가 제어해야해」): fixed ours, no convenience group needed (the editor stands alone).
    {"stats200",L"stats200",L"scenario_editor",L"enabled",L"SAN14Mods\\modules\\Stats200New.ini",L"Mod",L"Enabled",
     L"능력치 상한 200",L"SAN14_Stats200New.dll",nullptr,nullptr,nullptr,true},
    // 22번 AI 내정 순환: AiRotate=0 keeps the module loaded but passes the original call through.
    {"domestic_selection",L"domestic_selection",L"domestic",L"domestic",L"SAN14Mods\\modules\\DomesticAI.ini",L"DomesticAI",L"AiRotate",
     L"AI 내정 개발 순서",L"SAN14_DomesticAI.dll",L"convenience",nullptr},
    // 30번 메뉴 빠르게: ExtBridge loads SAN14_FastMenu.dll when [Ext] FastMenu is on; it does both our menu wait and layout pin
    // (both peer rules read that key). Ours has no key of its own: 「게임 렉 제거」 alone (user 2026-12-09).
    {"fast_menu",L"fast_menu",L"groups",L"performance",L"SAN14Mods\\modules\\ExtBridge.ini",L"Ext",L"FastMenu",
     L"메뉴 빠르게",L"SAN14_FastMenu.dll",nullptr,"layout_keep"},
    // 4번 연출 생략의 턴 끝 결과 창 only (see the scene_summary peer rule): the briefing and the scene skips both stay.
    {"scene_summary",L"scene_summary",L"game_flow",L"advisor_briefing",L"SAN14Mods\\modules\\SceneSkip.ini",L"SceneSkip",L"Summary",
     L"턴 끝 결과 창",L"SAN14_SceneSkip.dll",L"convenience",nullptr},
    // compat1210g-09 「2차 탐색 제한 우리껄로해」: 26번 2차 탐색 제한 is loaded by ExtBridge under [Ext] AISearch (the same SAN14_AISearch v1.1
    // origin as ours; ours also spends the spare order on tactics). Fixed ours.
    // s65 (refactor1214-36): ours has no key of its own any more; it runs with the mod command.
    {"ai_search2",L"ai_search2",L"groups",L"combat",L"SAN14Mods\\modules\\ExtBridge.ini",L"Ext",L"AISearch",
     L"2차 탐색 제한",L"SAN14_AISearch.dll",L"convenience",nullptr,nullptr,true},
    // compat1210g-10 「안행 사거리 ↔ 우리 숙련 설정 안행 사거리 선택」: 33번 Range [Range] BowNaval 2 (standard)..4; "ours" writes 2 so 33번
    // keeps only its 투석 사거리, "theirs" keeps our 안행 사거리 at the original 2 (range_rules::wedge_yield).
    {"range_wedge",L"range_wedge",L"battle_rules",L"battle_rules",L"SAN14Mods\\modules\\Range.ini",L"Range",L"BowNaval",
     L"안행 사거리",L"SAN14_Range.dll",L"convenience",nullptr,L"2",false},
    // compat1210g-11 「인구 보너스 ↔ 우리 인구 배율 선택」: 28번 인구 보너스 = ExtBridge [Population] Bonus (WarLoss, its war loss part, stays).
    {"population",L"population",L"domestic",L"population",L"SAN14Mods\\modules\\ExtBridge.ini",L"Population",L"Bonus",
     L"인구 증가 보너스",L"SAN14_Population.dll",L"convenience",nullptr,nullptr,false},
    // compat1210g-12 「자동 포상·자동인사 선택」: 2번 (턴 종료 자동 포상·명승 투자·자동인사) is 통합편의's own setting, kept in its memory and
    // saved by its own code (mod_settings.cpp S_IC / S_IC_REWARD_ON) - no switch we may write from outside. name = nullptr: nothing written,
    // the choice only decides whether ours yields; the player turns 통합편의's part off in its own window.
    {"auto_reward",L"auto_personnel",L"game_flow",L"auto_reward",L"SAN14Mods\\modules\\IntegratedConvenience_GreenlandCompat.ini",nullptr,nullptr,
     L"자동 포상·자동인사",L"SAN14_IntegratedConvenience.dll",L"convenience","auto_search",nullptr,false},
    // compat1212-16 「논공은 … 하나만 선택가능해야해」: [compat] merit_gacha 1 (ours) writes MeritTraits.ini [Mod] Enabled=0; 0 gives the
    // old value back and our 논공 확장 yields (split_layout_yield). compat1212-18 (user 「호환원하는 사람들 대부분이 논공의 개성가챠 기능을
    // 쓸려고 그러는거야」): installer default 0 = 13번 first. 13번 hashes the whole 2ABDE0 body (merit_runtime.c rules_prepare_native), so
    // it starts only while our 논공 entries are not written - our yield runs before ModCore loads 13번 (layout_compat_choice loaded=0).
    {"merit_gacha",L"merit_gacha",L"personnel",L"merit",L"SAN14Mods\\modules\\MeritTraits.ini",L"Mod",L"Enabled",
     L"논공 개성 가챠",L"SAN14_MeritTraits.dll",L"convenience",nullptr,nullptr,false,true},
    // compat1212-18 (user 2026-12-12 「군사보고 왔는데 통패의 스킵기능이랑 겹치나보다 통패 스킵 끄고 우리께 적용되게」): 4번 연출 생략
    // (SceneSkip: 재해·등용 결과·보물 발견 장면, its turn-end window) is fixed off while our 군사 보고 is on; the briefing then owns the six
    // scene sites itself (advisor scene_yield stays false: no SceneSkip ini on, no SceneSkip DLL). SceneSkip reads its ini at load.
    {"scene_skip",L"scene_skip",L"game_flow",L"advisor_briefing",L"SAN14Mods\\modules\\SceneSkip.ini",L"Mod",L"Enabled",
     L"재해·등용·보물 장면 생략",L"SAN14_SceneSkip.dll",L"convenience","scene_yield",nullptr,true},
    // compat1212-16 (user 「개성 마우스전법은 그거 끄고 우리꺼 쓰면 되잖아」): 14번 개성·전법 마우스 설명 = ModPackBridge [ModPack]
    // TraitHover. Fixed ours whenever our tooltip feature (and group) is on, like 콜라보. Its Traits9_UI (loaded by 13번) owns the same hover
    // slots; with the merit row on "ours" 13번 is off, so that UI is not loaded either.
    {"trait_hover",L"trait_hover",L"extensions",L"tooltip_collab",L"SAN14Mods\\modules\\ModPackBridge.ini",L"ModPack",L"TraitHover",
     L"개성·전법 마우스 설명",L"SAN14_ModPackBridge.dll",L"convenience",nullptr,nullptr,true},
};
static constexpr unsigned compat_choice_count=sizeof(compat_choices)/sizeof(compat_choices[0]);
static_assert(compat_choice_count==15,"compat_hold initializer below lists one -1 per row");
static signed char compat_hold[compat_choice_count]={-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1};   // this start: -1 none, 1 still yield, 0 do not yield
static bool compat_row_owns(const CompatChoice &c,const char *owner) {return !strcmp(owner,c.owner) || (c.also && !strcmp(owner,c.also));}
#ifdef LAYOUT_FIXTURE
static unsigned compat_choice_log[compat_choice_count];   // fixture: 1 switched off, 2 restored, +10 when held for this start
static bool fixture_other_loaded;
static bool compat_chain_seam=true;   // compat1212-24: fixtures keep the chain-after path (the game gives it up)
static bool compat_keep_all;   // compat1212-22: true = every row honours its [compat] choice (the pre-12-12 behaviour)
#endif
static bool compat_other_loaded(const CompatChoice &c) {
#ifdef LAYOUT_FIXTURE
    if(fixture_other_loaded)return true;
#endif
    return GetModuleHandleW(L"SAN14_ModCore.dll")!=nullptr || GetModuleHandleW(c.module)!=nullptr;
}
// compat1210h: rows 0 of compat1210..1210g switched 25번 off as a whole (Patch27Features=0, old value in [compat] battle_deaths_prev).
// That state = a battle_deaths_prev record, Patch27Features 0 and no BattleDeathNotices key yet: write the recorded value back to
// Patch27Features and drop the record, so the row below records and writes BattleDeathNotices from then on.
static void migrate_battle_deaths(const wchar_t *game,const wchar_t *config) {
    wchar_t options[MAX_PATH],prev[64]={},probe[8]={};
    if(wcscpy_s(options,game) || wcscat_s(options,L"\\SAN14Mods\\Patch27\\Options.ini") || GetFileAttributesW(options)==INVALID_FILE_ATTRIBUTES)return;
    if(GetPrivateProfileStringW(L"compat",L"battle_deaths_prev",L"",prev,64,config)==0)return;
    if(GetPrivateProfileStringW(L"Features",L"BattleDeathNotices",L"",probe,8,options)>0)return;
    if(GetPrivateProfileIntW(L"Features",L"Patch27Features",1,options)!=0)return;
    if(!WritePrivateProfileStringW(L"Features",L"Patch27Features",prev,options))return;
    WritePrivateProfileStringW(L"compat",L"battle_deaths_prev",nullptr,config);
    compat_report::add_event(L"되돌림",L"전사 연출·게임 기록",0,L"옛 선택 방식(25번 전체 끔)을 되돌림: Patch27Features 원래 값",L"SAN14_Patch27.dll");
    emit("layout_compat_choice",0,4,0);
#ifdef LAYOUT_FIXTURE
    compat_choice_log[0]=4;
#endif
}
static void apply_compat_choices() {
    for(auto &h:compat_hold)h=-1;
    wchar_t game[MAX_PATH],config[MAX_PATH];
    if(!game_directory(game) || wcscpy_s(config,game) || wcscat_s(config,L"\\AI_TacticsMod\\기능설정.ini") ||
       GetFileAttributesW(config)==INVALID_FILE_ATTRIBUTES)return;
    migrate_battle_deaths(game,config);
    for(unsigned i=0;i<compat_choice_count;++i) {
        const CompatChoice &c=compat_choices[i];
        wchar_t theirs[MAX_PATH],prev_key[64],prev[64]={},old[64]={},how[256];
        if(wcscpy_s(theirs,game) || wcscat_s(theirs,L"\\") || wcscat_s(theirs,c.path))continue;
        if(wcscpy_s(prev_key,c.key) || wcscat_s(prev_key,L"_prev"))continue;
        if(GetFileAttributesW(theirs)==INVALID_FILE_ATTRIBUTES)continue;
        const bool group=!c.group || GetPrivateProfileIntW(L"groups",c.group,0,config)!=0;
        // compat1212-22 (사용자 「호환코드 짜는거 멈추고 논공 가챠 코드만 호환시키고 남은건 우리쪽에서 기능포기」): only the merit row
        // still lets the user pick ours; every other row is "theirs first" - a value we wrote earlier goes back from _prev and our
        // feature yields to the peer rule. Without IP nothing here runs (its files are missing, the row is skipped above).
        const bool kept=!strcmp(c.owner,"merit_gacha")
#ifdef LAYOUT_FIXTURE
            || compat_keep_all   // fixture seam: the older switching cases still exercise the write/restore path
#endif
            ;
        const bool ours=kept && group && GetPrivateProfileIntW(c.our_section,c.our_key,0,config)!=0 &&
            (c.fixed || GetPrivateProfileIntW(L"compat",c.key,c.peer_first?0:1,config)!=0);   // compat1210h: missing = installer default
        if(!c.name) {   // compat1210g-12: a choice with nothing of theirs to write - "ours" only stops our yield this start
            if(!ours || !peer_rules_hold(c.owner))continue;
            compat_hold[i]=0;
            compat_report::add_event(L"선택",c.label,0,L"우리 기능 선택: 상대 쪽 같은 기능은 그 모드 설정 창에서 끄세요",c.module);
            emit("layout_compat_choice",i,3,0);
#ifdef LAYOUT_FIXTURE
            compat_choice_log[i]=3;
#endif
            continue;
        }
        const wchar_t *off=c.off?c.off:L"0";
        const bool recorded=GetPrivateProfileStringW(L"compat",prev_key,L"",prev,64,config)>0;
        const bool loaded=compat_other_loaded(c);
        unsigned action=0;
        if(ours) {
            if(!peer_rules_hold(c.owner))continue;   // the other feature is off (or not detected): nothing to switch
            GetPrivateProfileStringW(c.section,c.name,L"1",old,64,theirs);
            if(!recorded && !WritePrivateProfileStringW(L"compat",prev_key,old,config))continue;   // keep the way back first
            if(!WritePrivateProfileStringW(c.section,c.name,off,theirs))continue;
            swprintf_s(how,L"우리 기능 선택: %s [%s] %s=%s (원래 %.40s)%s",c.path,c.section,c.name,off,recorded?prev:old,
                loaded?L", 상대가 이미 올라와 다음 시작부터":L"");
            compat_report::add_event(L"선택",c.label,0,how,c.module);
            if(loaded)compat_hold[i]=1;   // the other mod already runs with its feature on: keep yielding this start
            action=1;
        } else if(recorded) {
            if(!WritePrivateProfileStringW(c.section,c.name,prev,theirs))continue;
            WritePrivateProfileStringW(L"compat",prev_key,nullptr,config);
            swprintf_s(how,L"상대 우선으로 되돌림: %s [%s] %s=%.40s%s",c.path,c.section,c.name,prev,
                loaded?L", 상대가 이미 올라와 다음 시작부터":L"");
            compat_report::add_event(L"되돌림",c.label,0,how,c.module);
            if(loaded)compat_hold[i]=0;   // the other mod read 0 this start: its feature is off, ours may run
            action=2;
        }
        if(!action)continue;
        emit("layout_compat_choice",i,action,loaded?1u:0u);
#ifdef LAYOUT_FIXTURE
        compat_choice_log[i]=action+(loaded?10u:0u);
#endif
    }
}
static bool owner_has_peer(const char *owner) {
    for(unsigned i=0;i<compat_choice_count;++i)
        if(compat_hold[i]>=0 && compat_row_owns(compat_choices[i],owner))return compat_hold[i]!=0;
    return peer_rules_hold(owner);
}
// compat1210: the first chain rule that holds for an owner (any site), or nullptr.
[[maybe_unused]] static const ChainRule *chain_rule(const char *owner) {
    for(const auto &r:chain_rules)if(!strcmp(owner,r.owner) && cond_holds(r.cond))return &r;
    return nullptr;
}
// compat1210c: the rules that hold one hook (bit k = chain_rules[k]): owner, condition and, for a site rule, the hook's slot/CALL rva.
// compat1212-30: the chain rules that belong to 통합패치 (every rule but the sam14 안개 SAN14_FogTrial.dll ones).
// compat1213-expert (user 2026-12-13 「통패호환코드 … 이거하나만 살려줄래? 숙련 모드 공방 설정 + 인접지역 효과」, report 「18.1까지만 해도
// … 잘 작동했거든요. 18.2버전부터 호환되지 않는것 같습니다」): the expert_links rule (1번 ModSettings) holds every expert_links hook
// (site 0), so giving it up switched off the whole senior settings screen although only 141ED58/141F250/141F270 are shared. It keeps
// waiting and chaining after ModSettings as in v18.1.
// refactor1214-61 (user 2026-12-17 「시킨대로 돌렸고 군사보고까지 해봐」, the confirmed proposal refactor1214-60): the rules whose two sides do
// different jobs wait and chain again (16번 presets, 21번 prisoner return, 22번 talent, 통합편의's start check). Only 4번's scenic skip
// still keeps its sites alone: it is the same feature as our 명승 연출 생략.
static bool ip_chain_kept(const ChainRule &r) {return strcmp(r.owner,"scenery")!=0;}
static uint32_t ip_chain_rules() {
    uint32_t mask=0;
    for(unsigned k=0;k<sizeof(chain_rules)/sizeof(chain_rules[0]) && k<32;++k) {
        const ChainRule &r=chain_rules[k];
        if(ip_chain_kept(r))continue;
        if(!(r.module && !_wcsicmp(r.module,L"SAN14_FogTrial.dll")))mask|=1u<<k;
    }
    return mask;
}
static uint32_t chain_rule_mask(const char *owner,uint32_t rva) {
    uint32_t mask=0;
    for(unsigned k=0;k<sizeof(chain_rules)/sizeof(chain_rules[0]) && k<32;++k) {
        const ChainRule &r=chain_rules[k];
        if(strcmp(owner,r.owner) || (r.site_id && GA(r.site_id)!=rva) || !cond_holds(r.cond))continue;
        mask|=1u<<k;
    }
    return mask;
}
// The other mod behind a yield: its module DLL or its R1 ini (for the compat log only).
static const wchar_t *peer_source(const char *owner) {
    for(const auto &r:peer_rules) {
        if(strcmp(owner,r.owner))continue;
        bool all=true;
        for(unsigned i=0;i<r.count && all;++i)all=cond_holds(r.conds[i]);
        if(!all)continue;
        for(unsigned i=0;i<r.count;++i)if(r.conds[i].kind==Cond::Module)return r.conds[i].path;
        return r.conds[0].path;
    }
    return nullptr;
}
// ---- code / pointer writes ----
// compat1212-22 (local570 first start: AV writing EXE+2B4A70 inside cas_block16): another module that patches the same code page at
// start-up can put the page back to read-only between our VirtualProtect and our write (its restore of the protection it saw).
// The write runs under SEH; an access violation re-protects and tries again (a few times) instead of killing the game.
static bool guarded_op(bool (*op)(void *,const void *,const void *),void *at,const void *expected,const void *desired,bool *faulted) {
    *faulted=false;
    __try {return op(at,expected,desired);}
    __except(GetExceptionCode()==EXCEPTION_ACCESS_VIOLATION?EXCEPTION_EXECUTE_HANDLER:EXCEPTION_CONTINUE_SEARCH) {*faulted=true;return false;}
}
static volatile LONG protect_write_retries;
static bool protect_write(void *at,size_t size,bool (*op)(void *,const void *,const void *),const void *expected,const void *desired) {
    DWORD old=0,restored=0;bool ok=false;
    for(unsigned attempt=0;attempt<8;++attempt) {
        DWORD seen=0;
        if(!VirtualProtect(at,size,PAGE_EXECUTE_READWRITE,&seen))return false;
        if(!attempt)old=seen;
        bool faulted=false;
        ok=guarded_op(op,at,expected,desired,&faulted);
        if(!faulted)break;
        const LONG n=InterlockedIncrement(&protect_write_retries);
        if(n<=16 && image)emit("layout_write_retry",static_cast<unsigned>(static_cast<Bytes *>(at)-image),attempt,static_cast<unsigned>(n));
        Sleep(1);
    }
    VirtualProtect(at,size,old,&restored);
    FlushInstructionCache(GetCurrentProcess(),at,size);
    return ok;
}
static bool op_cas8(void *at,const void *expected,const void *desired) {
    void *want=*static_cast<void *const *>(expected),*put=*static_cast<void *const *>(desired);
    return InterlockedCompareExchangePointer(static_cast<void *volatile *>(at),put,want)==want;
}
static bool op_cas16(void *at,const void *expected,const void *desired) {
    alignas(16) LONG64 comparison[2],value[2];
    memcpy(comparison,expected,16);memcpy(value,desired,16);
    return _InterlockedCompareExchange128(static_cast<volatile LONG64 *>(at),value[1],value[0],comparison)!=0;
}
static bool op_raw(void *at,const void *expected,const void *desired) {
    if(memcmp(at,expected,4))return false;
    memcpy(at,desired,4);return true;
}
static bool cas_pointer(void **slot,void *expected,void *desired) {
    return protect_write(slot,sizeof(void *),op_cas8,&expected,&desired);
}
static bool cas_block16(Bytes *block,const Bytes *expected,const Bytes *desired) {
    if(!IsProcessorFeaturePresent(PF_COMPARE_EXCHANGE128))return false;
    return protect_write(block,16,op_cas16,expected,desired);
}
// Multi-block range write (hook_span / hook_bytes): every covering 16-byte block is one CMPXCHG16B; when a later
// block fails the earlier ones are put back. Patches longer than one block are not atomic as a whole (the
// callers register them before the patched path runs; same as the former modpack_write).
#ifdef LAYOUT_FIXTURE
static void (*range_write_probe)(unsigned block);   // fixture seam: runs after each block CAS (inject a foreign write)
#endif
// stuck (optional): set when a later block failed AND restoring an earlier block also failed (review F-02): the bytes are then neither
// ours nor the original, and the caller must not treat the failure as a clean refusal.
static bool range_write(Bytes *at,const Bytes *expected,const Bytes *put,unsigned len,bool *stuck=nullptr) {
    if(stuck)*stuck=false;
    Bytes *first=reinterpret_cast<Bytes *>(reinterpret_cast<uintptr_t>(at)&~uintptr_t(15));
    Bytes *last=reinterpret_cast<Bytes *>(reinterpret_cast<uintptr_t>(at+len-1)&~uintptr_t(15));
    unsigned blocks=static_cast<unsigned>((last-first)/16)+1,done=0;
    if(blocks>3)return false;
    Bytes before[3][16],after[3][16];
    for(unsigned b=0;b<blocks;++b) {
        Bytes *block=first+b*16;memcpy(before[b],block,16);memcpy(after[b],block,16);
        for(unsigned i=0;i<16;++i) {
            Bytes *p=block+i;
            if(p>=at && p<at+len) {
                unsigned n=static_cast<unsigned>(p-at);
                if(*p!=expected[n])return false;
                after[b][i]=put[n];
            }
        }
    }
    for(;done<blocks;++done) {
        if(!cas_block16(first+done*16,before[done],after[done]))break;
#ifdef LAYOUT_FIXTURE
        if(range_write_probe)range_write_probe(done);
#endif
    }
    if(done==blocks)return true;
    while(done>0) {
        --done;
        // Never overwrite foreign bytes: the CAS puts the original back only while the block still holds our patch.
        if(!cas_block16(first+done*16,after[done],before[done]) && stuck)*stuck=true;
    }
    return false;
}
// ---- relay pool near the image (E8 sites reach +-2 GB) ----
static Bytes *pool;
static unsigned pool_used;
static const unsigned kPoolSize=17*4096,kRelay=16;   // gamecheck1227-6: 256 cells ran out (the 250th call hook of a run) and every later hook was refused; now one for each entry of the hook table (assert below)
static Bytes *allocate_near(Bytes *anchor,unsigned bytes) {
    SYSTEM_INFO info;GetSystemInfo(&info);
    uintptr_t start=reinterpret_cast<uintptr_t>(anchor)&~(uintptr_t(info.dwAllocationGranularity)-1);
    for(uintptr_t offset=info.dwAllocationGranularity;offset<0x70000000;offset+=info.dwAllocationGranularity) {
        for(int sign:{1,-1}) {
            uintptr_t address=sign>0?start+offset:(start>offset?start-offset:0);
            if(!address)continue;
            void *memory=VirtualAlloc(reinterpret_cast<void *>(address),bytes,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE);
            if(memory)return static_cast<Bytes *>(memory);
        }
    }
    return nullptr;
}
static bool in_pool(const void *p) {
    auto at=static_cast<const Bytes *>(p);return pool && at>=pool && at<pool+kPoolSize;
}
static Bytes *pool_relay(void *target) {
    if(!pool) {pool=allocate_near(image,kPoolSize);pool_used=0;}
    if(!pool || pool_used+kRelay>kPoolSize)return nullptr;
    Bytes *relay=pool+pool_used;pool_used+=kRelay;
    relay[0]=0xFF;relay[1]=0x25;memset(relay+2,0,4);
    *reinterpret_cast<void **>(relay+6)=target;
    FlushInstructionCache(GetCurrentProcess(),relay,kRelay);
    return relay;
}
static void *relay_target(const Bytes *relay) {return *reinterpret_cast<void *const *>(relay+6);}
// compat1212-31 (user 2026-12-12 「통패 논공가챠만 설치했는데 이거 설치가 안돼..ㅠ」): 13번 MeritTraits looks at the save write CALL
// 3FA342 once (prepare_hooks) and chains through another mod's `E8 rel32 90 90` there (its R40). When that E8 lands between its
// check and its third 16-site patch batch, its whole install is rolled back (12-12 13:30 run with 10 IP modules: no R40 line,
// SKIPPED on the batch holding 3FA342; the 32-module runs before chained). With 13번 on, Layout writes that same shape right after
// the image is ready, to a stub that calls the Convenience sidecar writer once it registers (layout_api.h save_write_slot) and the
// original write (vtable slot 0 of rcx) until then. Same site, same bytes as Convenience's own link 8.
static void **save_write_slot;
static void claim_save_write() {
    if(!peer_present_impl(L"MeritTraits.ini"))return;
    const uint32_t site=GA(GA_3FA342);
    static const Bytes original[7]={0xFF,0x10,0x48,0x83,0x7B,0x18,0x10};
    const unsigned loaded=GetModuleHandleW(L"SAN14_MeritTraits.dll")?1u:0u;
    if(!site || (site&15u)>9u || memcmp(image+site,original,7)) {emit("merit_save_early_claim",0,loaded,site);return;}
    if(!pool) {pool=allocate_near(image,kPoolSize);pool_used=0;}
    if(!pool || pool_used+80>kPoolSize) {emit("merit_save_early_claim",2,loaded,site);return;}
    Bytes *stub=pool+pool_used;pool_used+=80;
    static const Bytes code[60]={
        0x4C,0x8B,0x15,0x41,0x00,0x00,0x00,            //  0 mov r10,[rip+41h]     (slot at +72)
        0x4D,0x85,0xD2,                                //  7 test r10,r10
        0x74,0x0D,                                     // 10 jz native (+25)
        0x48,0x83,0xEC,0x28,                           // 12 sub rsp,28h
        0x41,0xFF,0xD2,                                // 16 call r10              (merit_file_write)
        0x48,0x83,0xC4,0x28,                           // 19 add rsp,28h
        0xEB,0x0D,                                     // 23 jmp tail (+38)
        0x48,0x8B,0x01,                                // 25 mov rax,[rcx]         (the original write: vtable slot 0)
        0x48,0x83,0xEC,0x28,                           // 28 sub rsp,28h
        0xFF,0x10,                                     // 32 call [rax]
        0x48,0x83,0xC4,0x28,                           // 34 add rsp,28h
        0x49,0xBB,0,0,0,0,0,0,0,0,                     // 38 mov r11,site+5
        0x4C,0x39,0x1C,0x24,                           // 48 cmp [rsp],r11         (called from the site, not through 13번's R40 chain)
        0x75,0x05,                                     // 52 jne ret
        0x48,0x83,0x7B,0x18,0x10,                      // 54 cmp qword [rbx+18h],10h (the 5 original bytes the E8 covers)
        0xC3};                                         // 59 ret
    memcpy(stub,code,sizeof(code));
    *reinterpret_cast<Bytes **>(stub+40)=image+site+5;
    *reinterpret_cast<void **>(stub+72)=nullptr;
    FlushInstructionCache(GetCurrentProcess(),stub,80);
    Bytes *block=image+(site&~15u);const unsigned at=site&15u;
    alignas(16) Bytes expected[16],desired[16];
    memcpy(expected,block,16);memcpy(desired,expected,16);
    const int rel=static_cast<int>(stub-(image+site+5));
    desired[at]=0xE8;memcpy(desired+at+1,&rel,4);desired[at+5]=0x90;desired[at+6]=0x90;
    const bool ok=cas_block16(block,expected,desired);
    if(ok)save_write_slot=reinterpret_cast<void **>(stub+72);
    emit("merit_save_early_claim",ok?1u:3u,loaded,site);
}
// ---- hook table ----
enum HookKind : unsigned {kVtable=1,kCall,kBlock,kAbsSlot};
struct Hook {
    HookKind kind;
    volatile LONG state;
    char owner[32];
    uint32_t rva,original_rva,flags,len,reason;
    bool force_peer;              // compat1212-24: a chain rule holds but chaining is given up - this hook yields to the peer
    void *replacement;void **next_out;void *next;
    void *previous;               // slot value / rel32 target to restore on unhook
    Bytes *site;                  // call site or block start
    Bytes *relay;                 // call: pool relay; block: host relay
    void **slot;                  // vtable / abs slot address
    int old_rel,new_rel;
    Bytes opcode;                 // call/jump kind: 0xE8 CALL or 0xE9 JMP rel32
    Bytes expect[32],patch[32];   // block/span/bytes hooks: original bytes and replacement bytes
    bool raw;                     // hook_bytes: patch is applied as given (no E9 relay)
    bool waiting;                 // compat1210: held PENDING until the chain rule's module has written its hook (chain_wait_step)
    uint32_t chain_mask;          // compat1210c: the chain_rules that still hold this hook (bit k = rule k)
    const wchar_t *original_module;
    LONG before_off;              // compat1211-21: state when unhook took it back (INSTALLED/CHAINED; PENDING = never written)
    void *bypass_old;             // compat1211-21: the thunk cell value a bypass replaced (rehook writes it back)
};
// local236 (2026-11-18): 384 → 512. 307 registry rows + 14 traits9 patches + 16 stats200 + 70E9C1 + Present = 339, and the traits9
// all-screens rows (owner traits9_screens, about 70 including the 34 info-panel call sites and 2 unit-tab spans) would pass 384.
static const unsigned kMaxHooks=4096;   // baseid-42: the scenario editor's base numbers are about 1,150 places (native_base_wide.inl)
static Hook hooks[kMaxHooks];
static_assert(kPoolSize>=kMaxHooks*kRelay+80,"a relay for every hook of the table, and the save-write stub");
static unsigned hook_total;
static const char *state_event(LONG state) {
    switch(state) {
    case LAYOUT_STATE_INSTALLED:return "layout_installed";
    case LAYOUT_STATE_CHAINED:return "layout_chained";
    case LAYOUT_STATE_YIELDED:return "layout_yielded";
    case LAYOUT_STATE_REFUSED:return "layout_refused";
    case LAYOUT_STATE_BYPASSED:return "layout_bypassed";
    case LAYOUT_STATE_REMOVED:return "layout_removed";
    case LAYOUT_STATE_STUCK:return "layout_stuck";
    default:return "layout_pending";
    }
}
static unsigned hook_address(const Hook &h) {
    return h.kind==kAbsSlot?static_cast<unsigned>(reinterpret_cast<uintptr_t>(h.slot)):h.rva;
}
// Slot value / call target a hook contended with, for naming the other module in the compat log.
static const void *hooked_value(const Hook &h) {
    if(h.kind==kVtable || h.kind==kAbsSlot)return h.slot?*h.slot:nullptr;
    if(h.kind==kCall && image && h.rva+5<=image_size && (image[h.rva]==0xE8 || image[h.rva]==0xE9))
        return image+h.rva+5+*reinterpret_cast<int *>(image+h.rva+1);
    return nullptr;
}
static void report_decision(const Hook &h,LONG state,uint32_t why) {
    wchar_t owner[32],other[64];
    unsigned length=0;
    for(;length<31 && h.owner[length];++length)owner[length]=static_cast<wchar_t>(static_cast<unsigned char>(h.owner[length]));
    owner[length]=0;
    const wchar_t *other_name=nullptr;
    if(state==LAYOUT_STATE_YIELDED)other_name=peer_source(h.owner);
    else {
        Where w=module_of(hooked_value(h));
        if(w.kind==Kind::Foreign || w.kind==Kind::Ours || w.kind==Kind::Package) {
            wcsncpy_s(other,w.name,_TRUNCATE);
            other_name=other;
        }
    }
    compat_report::add(owner,hook_address(h),why,other_name);
}
static void set_state(Hook &h,LONG state,uint32_t why) {
    h.reason=why;InterlockedExchange(&h.state,state);
    emit(state_event(state),hook_address(h),why,hash32(h.owner));
    // Refusals and yields caused by another mod / a changed original go to the one compat log.
    if(state==LAYOUT_STATE_REFUSED || state==LAYOUT_STATE_YIELDED)report_decision(h,state,why);
}
static void write_next(Hook &h,void *next) {
    h.next=next;if(h.next_out)*h.next_out=next;
}
// Slot hooks (vtable slot in the EXE, or an absolute COM slot such as the swap-chain Present).
static void install_slot(Hook &h) {
    void **slot=h.slot;
    // C-1: slots that other mods guard by module ownership (fog 109-slot table, yuga VirtualQuery) must point into one of our DLLs.
    if((h.flags&LAYOUT_NEED_WHITELIST) && h.kind==kVtable && module_of(h.replacement).kind!=Kind::Ours) {set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_NOT_WHITELISTED);return;}
    const void *original=h.kind==kVtable?image+h.original_rva:nullptr;
    void *value=*slot;
    if((h.force_peer || ((h.flags&LAYOUT_YIELD_IF_PEER) && owner_has_peer(h.owner)))) {write_next(h,value);set_state(h,LAYOUT_STATE_YIELDED,LAYOUT_WHY_PEER);return;}
    Verdict verdict=classify(value,original,h.replacement,h.original_module);
    switch(verdict) {
    case Verdict::Ours:
        h.previous=h.next_out?*h.next_out:nullptr;h.next=h.previous;
        set_state(h,LAYOUT_STATE_INSTALLED,LAYOUT_WHY_NONE);return;
    case Verdict::Heap:set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_HEAP);return;
    case Verdict::OtherOwn:set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_OTHER_OWN);return;
    case Verdict::Foreign:
        if(!(h.flags&LAYOUT_CHAIN_OK) || (h.flags&LAYOUT_REFUSE_IF_FOREIGN)) {set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_FOREIGN);return;}
        break;
    case Verdict::Original:break;
    }
    h.previous=value;
    write_next(h,value);                 // before the slot can reach the replacement
    if(!cas_pointer(slot,value,h.replacement)) {set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_CAS);return;}
    set_state(h,verdict==Verdict::Foreign?LAYOUT_STATE_CHAINED:LAYOUT_STATE_INSTALLED,LAYOUT_WHY_NONE);
}
static bool block_rel_write(Bytes *site,int expected,int value) {
    // CALL at block offset <= 11: the whole instruction is inside one 16-byte block -> CMPXCHG16B.
    Bytes *block=reinterpret_cast<Bytes *>(reinterpret_cast<uintptr_t>(site)&~uintptr_t(15));
    unsigned offset=static_cast<unsigned>(site-block);
    if(offset<=11) {
        Bytes current[16],desired[16];
        memcpy(current,block,16);
        if(memcmp(current+offset+1,&expected,4))return false;
        memcpy(desired,current,16);memcpy(desired+offset+1,&value,4);
        return cas_block16(block,current,desired);
    }
    // rel32 crosses the block: one guarded write at install time, before the patched path can run.
    Bytes want[4],put[4];memcpy(want,&expected,4);memcpy(put,&value,4);
    return protect_write(site+1,4,op_raw,want,put);
}
static void install_call(Hook &h) {
    Bytes *site=image+h.rva;
    if(h.rva+5>image_size || *site!=h.opcode) {set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_BAD_SITE);return;}
    int rel=*reinterpret_cast<int *>(site+1);
    Bytes *target=site+5+rel;
    if((h.force_peer || ((h.flags&LAYOUT_YIELD_IF_PEER) && owner_has_peer(h.owner)))) {write_next(h,target);set_state(h,LAYOUT_STATE_YIELDED,LAYOUT_WHY_PEER);return;}
    Verdict verdict;
    if(in_pool(target)) verdict=relay_target(target)==h.replacement?Verdict::Ours:Verdict::OtherOwn;
    else verdict=classify(target,image+h.original_rva,nullptr,nullptr);
    if(verdict==Verdict::Heap && (h.flags&LAYOUT_CHAIN_RELAY) && relay_into_foreign(target))verdict=Verdict::Foreign;   // compat1210h
    switch(verdict) {
    case Verdict::Ours:set_state(h,LAYOUT_STATE_INSTALLED,LAYOUT_WHY_NONE);return;
    case Verdict::Heap:set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_HEAP);return;
    case Verdict::OtherOwn:set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_OTHER_OWN);return;
    case Verdict::Foreign:
        if(!(h.flags&LAYOUT_CHAIN_OK) || (h.flags&LAYOUT_REFUSE_IF_FOREIGN)) {set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_FOREIGN);return;}
        break;
    case Verdict::Original:break;
    }
    Bytes *relay=pool_relay(h.replacement);
    if(!relay) {set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_RELAY);return;}
    intptr_t delta=reinterpret_cast<intptr_t>(relay)-reinterpret_cast<intptr_t>(site+5);
    if(delta<INT32_MIN || delta>INT32_MAX) {set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_RANGE);return;}
    h.site=site;h.relay=relay;h.old_rel=rel;h.new_rel=static_cast<int>(delta);h.previous=target;
    write_next(h,target);
    if(!block_rel_write(site,rel,h.new_rel)) {set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_CAS);return;}
    set_state(h,verdict==Verdict::Foreign?LAYOUT_STATE_CHAINED:LAYOUT_STATE_INSTALLED,LAYOUT_WHY_NONE);
}
static void install_block(Hook &h) {
    Bytes *at=image+h.rva;
    if((h.force_peer || ((h.flags&LAYOUT_YIELD_IF_PEER) && owner_has_peer(h.owner)))) {set_state(h,LAYOUT_STATE_YIELDED,LAYOUT_WHY_PEER);return;}
    // C-4: never follow an entry that is already E9/FF25/EB; the bytes must be the original ones. compat1210h: a span registered with
    // CHAIN_OK|CHAIN_RELAY may take a foreign E9 (direct into another module or through its FF 25 relay) when expect is exactly those bytes.
    bool chained=false;
    if(at[0]==0xE9 && (h.flags&LAYOUT_CHAIN_RELAY) && (h.flags&LAYOUT_CHAIN_OK) && !(h.flags&LAYOUT_REFUSE_IF_FOREIGN) && h.len>=5) {
        const Bytes *to=at+5+*reinterpret_cast<const int *>(at+1);
        const Where w=module_of(to);
        chained=w.kind==Kind::Foreign || (w.kind==Kind::None && relay_into_foreign(to));
        if(!chained) {set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_REDIRECTED);return;}
    } else if(at[0]==0xE9 || at[0]==0xEB || (at[0]==0xFF && at[1]==0x25)) {set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_REDIRECTED);return;}
    if(memcmp(at,h.expect,h.len)) {set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_BYTES);return;}
    Bytes *target=static_cast<Bytes *>(h.replacement);
    intptr_t delta=reinterpret_cast<intptr_t>(target)-reinterpret_cast<intptr_t>(at+5);
    if(delta<INT32_MIN || delta>INT32_MAX) {   // G5-b: the host relay is out of rel32 reach -> absolute jump through the pool
        target=pool_relay(h.replacement);
        if(!target) {set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_RELAY);return;}
        delta=reinterpret_cast<intptr_t>(target)-reinterpret_cast<intptr_t>(at+5);
        if(delta<INT32_MIN || delta>INT32_MAX) {set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_RANGE);return;}
    }
    memcpy(h.patch,h.expect,h.len);
    h.patch[0]=0xE9;int rel=static_cast<int>(delta);memcpy(h.patch+1,&rel,4);
    for(unsigned i=5;i<h.len;++i)h.patch[i]=0x90;
    h.site=at;h.relay=target;
    bool stuck=false;
    if(!range_write(at,h.expect,h.patch,h.len,&stuck)) {
        if(stuck) {   // F-02: a rollback CAS failed; keep the hook out of PENDING (never reinstalled) and say so
            set_state(h,LAYOUT_STATE_STUCK,LAYOUT_WHY_CAS);emit("layout_range_rollback_failed",h.rva,h.len,hash32(h.owner));
        } else set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_CAS);
        return;
    }
    set_state(h,chained?LAYOUT_STATE_CHAINED:LAYOUT_STATE_INSTALLED,LAYOUT_WHY_NONE);
}
// hook_bytes: a plain byte patch (value constants, short compare immediates). Same classification as a block hook.
static void install_bytes(Hook &h) {
    Bytes *at=image+h.rva;
    if((h.force_peer || ((h.flags&LAYOUT_YIELD_IF_PEER) && owner_has_peer(h.owner)))) {set_state(h,LAYOUT_STATE_YIELDED,LAYOUT_WHY_PEER);return;}
    if(memcmp(at,h.expect,h.len)) {set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_BYTES);return;}
    h.site=at;
    bool stuck=false;
    if(!range_write(at,h.expect,h.patch,h.len,&stuck)) {
        if(stuck) {   // F-02: a rollback CAS failed; keep the hook out of PENDING (never reinstalled) and say so
            set_state(h,LAYOUT_STATE_STUCK,LAYOUT_WHY_CAS);emit("layout_range_rollback_failed",h.rva,h.len,hash32(h.owner));
        } else set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_CAS);
        return;
    }
    set_state(h,LAYOUT_STATE_INSTALLED,LAYOUT_WHY_NONE);
}
// 0: no sibling failed, 1: a sibling was refused, 2: siblings only yielded (the whole owner yields).
static int owner_failed(const Hook &self) {
    if(!(self.flags&LAYOUT_ALL_OR_NONE))return 0;
    int result=0;
    for(unsigned i=0;i<hook_total;++i) {
        const Hook &o=hooks[i];
        if(&o==&self || strcmp(o.owner,self.owner) || !(o.flags&LAYOUT_ALL_OR_NONE))continue;
        if(o.state==LAYOUT_STATE_REFUSED || o.state==LAYOUT_STATE_STUCK)return 1;
        if(o.state==LAYOUT_STATE_YIELDED)result=2;
    }
    return result;
}
static int unhook_locked(Hook &h);
// G4: one owner is one feature. When any of its hooks was refused or yielded, the others are taken back (or
// switched to bypass) and registrations that arrive later are refused. layout_present* owners are single hooks.
static void rollback_group(const Hook &failed) {
    if(!(failed.flags&LAYOUT_ALL_OR_NONE))return;
    unsigned count=0;
    for(unsigned i=0;i<hook_total;++i) {
        Hook &o=hooks[i];
        if(&o==&failed || strcmp(o.owner,failed.owner) || !(o.flags&LAYOUT_ALL_OR_NONE))continue;
        if(o.state==LAYOUT_STATE_INSTALLED || o.state==LAYOUT_STATE_CHAINED) {unhook_locked(o);++count;}
        else if(o.state==LAYOUT_STATE_PENDING) {
            if(failed.state==LAYOUT_STATE_YIELDED)set_state(o,LAYOUT_STATE_YIELDED,LAYOUT_WHY_PEER);   // the whole owner yields
            else set_state(o,LAYOUT_STATE_REFUSED,LAYOUT_WHY_GROUP);
        }
    }
    if(count)emit("layout_group_rollback",count,failed.reason,hash32(failed.owner));
}
static void install_hook(Hook &h) {
    if(int failed=owner_failed(h)) {
        if(failed==2)set_state(h,LAYOUT_STATE_YIELDED,LAYOUT_WHY_PEER);
        else set_state(h,LAYOUT_STATE_REFUSED,LAYOUT_WHY_GROUP);
        return;
    }
    if(h.kind==kCall)install_call(h);
    else if(h.kind==kBlock)h.raw?install_bytes(h):install_block(h);
    else install_slot(h);
    if(h.state==LAYOUT_STATE_REFUSED || h.state==LAYOUT_STATE_YIELDED || h.state==LAYOUT_STATE_STUCK)rollback_group(h);
}
// Entry JMP blocklist (design 4.3 C-4 / 1.5): other mods hold fingerprints of these original entries.
static const uint32_t blocked_entries[]={GA(GA_9332B0),GA(GA_843B60),GA(GA_658DF0),GA(GA_870470),GA(GA_86E920),GA(GA_8704F0),GA(GA_7FC700),GA(GA_304D70),
    GA(GA_306A30),GA(GA_1F1DA0),GA(GA_1F1E90),GA(GA_1F2190),GA(GA_6C6B10),GA(GA_6C6DD0)};
// Review F-07: the protected window is the first kEntryWindow bytes of the entry (the other mods' fingerprints start there and their
// lengths differ per function, so the common first 16-byte line is the floor), tested as a half-open interval overlap in 64 bits.
static const uint64_t kEntryWindow=16;
static bool blocked_range(uint32_t rva,uint32_t len) {
    const uint64_t begin=rva,end=begin+len;
    for(uint32_t entry:blocked_entries)if(entry && begin<uint64_t(entry)+kEntryWindow && uint64_t(entry)<end)return true;
    return false;
}
// Review F-01: an unresolved table id reads 0 and a static GA() constant frozen before ga::adopt/resolve_image stays 0. RVA 0 is the PE header.
static bool unresolved_rva(const char *owner,uint32_t rva) {
    if(rva)return false;
    emit("layout_refused",0,LAYOUT_WHY_BAD_SITE,hash32(owner?owner:""));return true;
}
static bool chain_hold(Hook &h);   // compat1210 chain-after (below publish_hooks)
static bool compat_chains_on() {
#ifdef LAYOUT_FIXTURE
    return compat_chain_seam;
#else
    return false;   // compat1212-24: same-feature code gives up instead of chaining (ip_chain_kept lists what still chains)
#endif
}
static int add_hook(const char *owner,HookKind kind,uint32_t rva,uint32_t original_rva,void *replacement,void **next_out,
    uint32_t flags,uint32_t len,const Bytes *expect,void **slot,const wchar_t *original_module,Bytes opcode=0xE8,bool raw=false) {
    if(!owner || !*owner || !replacement || !image)return -1;
    AcquireSRWLockExclusive(&table_lock);
    if(hook_total>=kMaxHooks) {ReleaseSRWLockExclusive(&table_lock);return -3;}
    Hook &h=hooks[hook_total];
    memset(&h,0,sizeof(h));h.kind=kind;strncpy_s(h.owner,sizeof(h.owner),owner,_TRUNCATE);
    h.rva=rva;h.original_rva=original_rva;h.flags=flags;h.len=len;h.replacement=replacement;h.next_out=next_out;
    h.slot=slot;h.original_module=original_module;h.opcode=opcode;h.raw=raw;if(raw && len)memcpy(h.patch,replacement,len<sizeof(h.patch)?len:sizeof(h.patch));
    if(expect && len)memcpy(h.expect,expect,len<sizeof(h.expect)?len:sizeof(h.expect));
    int handle=static_cast<int>(++hook_total);
    if(InterlockedCompareExchange(&published,0,0) && !chain_hold(h))install_hook(h);   // else installed by publish_hooks / chain_wait_step
    ReleaseSRWLockExclusive(&table_lock);
    return handle;
}
// Registered hooks are installed together: normal ones in registration order, then LATE_INSTALL ones.
static void publish_hooks() {
    AcquireSRWLockExclusive(&table_lock);
    if(InterlockedExchange(&published,1)==0) {
        for(unsigned pass=0;pass<2;++pass)
            for(unsigned i=0;i<hook_total;++i) {
                Hook &h=hooks[i];
                if(h.state!=LAYOUT_STATE_PENDING || ((h.flags&LAYOUT_LATE_INSTALL)!=0)!=(pass==1))continue;
                if(chain_hold(h))continue;
                install_hook(h);
            }
    }
    ReleaseSRWLockExclusive(&table_lock);
}
// ---- compat1210 chain-after worker (chain_rules) ----
// A held owner is released (its hooks installed through the normal path, CHAIN_OK chains on the foreign value) when
//   every one of its held sites carries another value than the original (the R1 module wrote its hook)  -> 이어붙임, or
//   the module has been loaded for kChainGraceMs and left a site original (that R1 part is off)          -> 기다림끝, or
//   the module is still not loaded kChainLoadMs after the worker started (not installed / failed)           -> 기다림끝.
// Rules with after_ic start counting after the Integrated Convenience check (ic_gate). Called with table_lock held.
static const uint32_t kChainLoadMs=90000,kChainGraceMs=15000,kChainPollMs=250;
static const unsigned kChainRuleCount=sizeof(chain_rules)/sizeof(chain_rules[0]);
static uint32_t chain_loaded_at[kChainRuleCount];   // worker time (ms, +1) when the rule's module was first seen loaded; 0 = not yet
#ifdef LAYOUT_FIXTURE
static bool (*fixture_module_loaded)(const wchar_t *module);
static bool chain_module_loaded(const wchar_t *module) {return fixture_module_loaded && fixture_module_loaded(module);}
#else
static bool chain_module_loaded(const wchar_t *module) {return GetModuleHandleW(module)!=nullptr;}
#endif
#ifdef LAYOUT_FIXTURE
static bool (*fixture_in_module)(const wchar_t *module,const void *value);
static bool chain_in_module(const wchar_t *module,const void *value) {return fixture_in_module && fixture_in_module(module,value);}
#else
// compat1210c: value lies inside the loaded image of module (PE SizeOfImage).
static bool chain_in_module(const wchar_t *module,const void *value) {
    const Bytes *base=reinterpret_cast<const Bytes *>(GetModuleHandleW(module));
    if(!base)return false;
    const IMAGE_DOS_HEADER *dos=reinterpret_cast<const IMAGE_DOS_HEADER *>(base);
    if(dos->e_magic!=IMAGE_DOS_SIGNATURE)return false;
    const IMAGE_NT_HEADERS *nt=reinterpret_cast<const IMAGE_NT_HEADERS *>(base+dos->e_lfanew);
    const Bytes *p=static_cast<const Bytes *>(value);
    return nt->Signature==IMAGE_NT_SIGNATURE && p>=base && p<base+nt->OptionalHeader.SizeOfImage;
}
#endif
// The site carries another value than the original; with in_module (module non-null) that value must lie inside the module.
static bool chain_site_taken(const Hook &h,const wchar_t *in_module=nullptr) {
    const void *value=nullptr;
    if(h.kind==kCall) {
        const Bytes *site=image+h.rva;
        if(*site!=h.opcode)return !in_module;
        const int rel=*reinterpret_cast<const int *>(site+1);
        if(site+5+rel==image+h.original_rva)return false;
        value=site+5+rel;
    } else if(h.kind==kBlock)return memcmp(image+h.rva,h.expect,h.len)!=0 && !in_module;
    else if(h.kind==kVtable) {
        if(*h.slot==static_cast<void *>(image+h.original_rva))return false;
        value=*h.slot;
    } else return !in_module;
    return !in_module || chain_in_module(in_module,value);
}
static void chain_report(const Hook &h,bool chained,const wchar_t *how,const wchar_t *module) {
    wchar_t owner[32];unsigned n=0;
    for(;n<31 && h.owner[n];++n)owner[n]=static_cast<wchar_t>(static_cast<unsigned char>(h.owner[n]));
    owner[n]=0;
    compat_report::add_chain(owner,hook_address(h),chained,how,module);
}
// Two passes: every rule is judged on the slot values as they are now, then the released hooks install. Installing one owner first
// would put our Layout value on a shared slot and hide the other module's value from the next rule (two owners on 13D9458).
static bool chain_wait_step(uint32_t now) {
    bool any=false;
    for(unsigned i=0;i<hook_total;++i) {   // a hook held without any rule bit (should not happen): install it
        Hook &h=hooks[i];
        if(h.waiting && !h.chain_mask) {h.waiting=false;if(h.state==LAYOUT_STATE_PENDING)install_hook(h);}
    }
    uint32_t released=0;
    for(unsigned k=0;k<kChainRuleCount && k<32;++k) {
        const uint32_t bit=1u<<k;
        const ChainRule &r=chain_rules[k];
        Hook *lead=nullptr;
        for(unsigned i=0;i<hook_total && !lead;++i)if(hooks[i].waiting && (hooks[i].chain_mask&bit))lead=&hooks[i];
        if(!lead)continue;
        if(!r.module) {   // IC-only rule: the worker already waited for the IC check (or IC is absent)
            emit("layout_chain_release",hook_address(*lead),4u,hash32(lead->owner));
            chain_report(*lead,false,L"통합편의 시작 확인 뒤에 걸음",L"SAN14_IntegratedConvenience.dll");
            released|=bit;continue;
        }
        if(!chain_loaded_at[k] && chain_module_loaded(r.module))chain_loaded_at[k]=now+1;
        bool taken=true;
        for(unsigned j=0;j<hook_total && taken;++j)
            if(hooks[j].waiting && (hooks[j].chain_mask&bit) && hooks[j].state==LAYOUT_STATE_PENDING)
                taken=chain_site_taken(hooks[j],r.in_module?r.module:nullptr);
        const bool loaded=chain_loaded_at[k]!=0;
        const uint32_t grace=r.grace_ms?r.grace_ms:kChainGraceMs,load=r.load_ms?r.load_ms:kChainLoadMs;
        const wchar_t *how=nullptr;
        if(loaded && taken)how=L"상대 훅 위에 이어 붙임";
        else if(loaded && now+1-chain_loaded_at[k]>=grace)how=L"상대 모듈이 이 자리를 안 걸어 원래대로 걸음";
        else if(!loaded && now>=load)how=L"상대 모듈이 안 올라와 원래대로 걸음";
        if(!how) {any=true;continue;}
        emit("layout_chain_release",hook_address(*lead),loaded?(taken?1u:2u):3u,hash32(lead->owner));
        chain_report(*lead,loaded && taken,how,r.module);
        released|=bit;
    }
    // Released hooks install in registration order, as publish_hooks does: the editor (registered first) takes 13D9458/13D9438 and
    // advisor_briefing chains over its value (the editor DLL counts as another module). Rule order would put our Layout value first
    // and the editor would be refused as a second owner (OtherOwn), rolling its whole ALL_OR_NONE group back.
    if(released)
        for(unsigned j=0;j<hook_total;++j) {
            Hook &h=hooks[j];
            if(!h.waiting || !(h.chain_mask&released))continue;
            h.chain_mask&=~released;
            if(h.chain_mask)continue;
            h.waiting=false;
            if(h.state==LAYOUT_STATE_PENDING)install_hook(h);
        }
    for(unsigned j=0;j<hook_total && !any;++j)if(hooks[j].waiting)any=true;   // a hook still held by an unreleased rule
    return any;
}
// 1 while a worker runs. refactor1214-61: the worker ends when nothing waits; a hook held after that (layout_input registers on the first
// input block, the mod window puts a row back) needs a new one. The flag used to stay 1, so such a hook waited for the rest of the run.
static volatile LONG chain_worker;
// One poll with table_lock held. The last one hands the worker's place back under the same lock chain_hold runs in.
static bool chain_poll_locked(uint32_t now) {
    const bool more=chain_wait_step(now);
    if(!more)InterlockedExchange(&chain_worker,0);
    return more;
}
#ifdef LAYOUT_FIXTURE
static unsigned fixture_chain_workers;   // workers asked for; the fixture drives the polls itself
static bool chain_start_worker() {
    if(!InterlockedExchange(&chain_worker,1))++fixture_chain_workers;
    return true;
}
#else
static DWORD WINAPI chain_wait_thread(void *) {
    static ULONGLONG start;   // one worker at a time; chain_loaded_at counts from the first worker's start, so later ones keep it
    if(!start) {
        bool need_ic=false;
        for(const auto &r:chain_rules)if(r.after_ic && cond_holds(r.cond))need_ic=true;
        if(need_ic && ic_gate::installed()) {unsigned ms=0;const unsigned how=ic_gate::wait(ms);emit("layout_chain_ic",how,ms,0);}
        start=GetTickCount64();
    }
    for(;;) {
        AcquireSRWLockExclusive(&table_lock);
        const bool more=chain_poll_locked(static_cast<uint32_t>(GetTickCount64()-start));
        ReleaseSRWLockExclusive(&table_lock);
        if(!more)break;
        Sleep(kChainPollMs);
    }
    return 0;
}
static bool chain_start_worker() {
    if(InterlockedCompareExchange(&chain_worker,0,0))return true;
    HANDLE t=CreateThread(nullptr,0,&chain_wait_thread,nullptr,0,nullptr);
    if(!t)return false;
    CloseHandle(t);InterlockedExchange(&chain_worker,1);   // its first poll needs table_lock, which the caller holds
    return true;
}
#endif
// Holds h when its owner has a chain rule that holds. Returns false (install now) when nothing waits or no worker can run.
static bool chain_hold(Hook &h) {
    if(h.waiting)return true;
    const uint32_t mask=chain_rule_mask(h.owner,h.rva);
    if(!mask)return false;
    // compat1212-24 (사용자 「논공가챠 말고는 겹치는 코드 싹다 우리가 포기하게 만들어줘」): no chaining on top of the other mod any more -
    // the hook yields (the peer keeps its slot/CALL alone). The fixture seam keeps the old wait-and-chain path testable.
    // compat1212-30 (사용자 「sam14 모드랑 호환되는코드는 켜져야하는데 통합패치 코드만 꺼야하는데 군사보고가 sam14랑 지금호환안돼」): only the
    // 통합패치 rules are given up; the sam14 안개 rules (SAN14_FogTrial.dll) keep waiting and chaining as before compat1212-24.
    if(!compat_chains_on() && (mask&ip_chain_rules())) {h.force_peer=true;emit("layout_chain_given_up",hook_address(h),mask,hash32(h.owner));return false;}
    if(!chain_start_worker()) {emit("layout_chain_no_worker",hook_address(h),GetLastError(),hash32(h.owner));return false;}
    h.waiting=true;h.chain_mask=mask;
    emit("layout_chain_wait",hook_address(h),mask,hash32(h.owner));
    return true;
}
static int api_hook_vtable(const char *owner,uint32_t slot_rva,uint32_t original_rva,void *replacement,void **next_out,uint32_t flags) {
    if(!image || slot_rva+8>image_size || original_rva>=image_size || unresolved_rva(owner,slot_rva) || unresolved_rva(owner,original_rva))return -1;
    return add_hook(owner,kVtable,slot_rva,original_rva,replacement,next_out,flags,0,nullptr,
        reinterpret_cast<void **>(image+slot_rva),nullptr);
}
static int api_hook_call(const char *owner,uint32_t site_rva,uint32_t original_target_rva,void *replacement,void **next_out,uint32_t flags) {
    if(!image || site_rva+5>image_size || original_target_rva>=image_size || unresolved_rva(owner,site_rva) || unresolved_rva(owner,original_target_rva))return -1;
    return add_hook(owner,kCall,site_rva,original_target_rva,replacement,next_out,flags,0,nullptr,nullptr,nullptr);
}
static int api_hook_block(const char *owner,uint32_t rva,const uint8_t *expect,uint32_t len,void *relay,uint32_t flags) {
    if(!owner || !*owner || !expect || !relay || len<5 || len>16)return -1;
    if(blocked_range(rva,len)) {                       // C-4: refuse before any registration
        emit("layout_refused",rva,LAYOUT_WHY_BLOCKED_ENTRY,hash32(owner));return -2;
    }
    if(!image || rva+len>image_size || (rva&15u)+len>16 || unresolved_rva(owner,rva))return -1;
    return add_hook(owner,kBlock,rva,0,relay,nullptr,flags,len,expect,nullptr,nullptr);
}
// P3: spans longer than 16 bytes or crossing blocks (E9 + NOP fill, up to 32 bytes), and raw byte patches.
static int api_hook_span(const char *owner,uint32_t rva,const uint8_t *expect,uint32_t len,void *relay,uint32_t flags) {
    if(!owner || !*owner || !expect || !relay || len<5 || len>32)return -1;
    if(blocked_range(rva,len)) {emit("layout_refused",rva,LAYOUT_WHY_BLOCKED_ENTRY,hash32(owner));return -2;}
    if(!image || rva+len>image_size || unresolved_rva(owner,rva))return -1;
    return add_hook(owner,kBlock,rva,0,relay,nullptr,flags,len,expect,nullptr,nullptr);
}
static int api_hook_bytes(const char *owner,uint32_t rva,const uint8_t *expect,const uint8_t *patch,uint32_t len,uint32_t flags) {
    if(!owner || !*owner || !expect || !patch || len<1 || len>32)return -1;
    if(blocked_range(rva,len)) {emit("layout_refused",rva,LAYOUT_WHY_BLOCKED_ENTRY,hash32(owner));return -2;}
    if(!image || rva+len>image_size || unresolved_rva(owner,rva))return -1;
    return add_hook(owner,kBlock,rva,0,const_cast<uint8_t *>(patch),nullptr,flags,len,expect,nullptr,nullptr,0xE8,true);
}
// An absolute COM slot (swap-chain Present): installed at once, chained after anything already there.
static int hook_abs_slot(const char *owner,void **slot,void *replacement,void **next_out,uint32_t flags,const wchar_t *original_module) {
    if(!slot)return -1;
    return add_hook(owner,kAbsSlot,0,0,replacement,next_out,flags,0,nullptr,slot,original_module);
}
// C-5: restore only while the slot/site still holds our value; otherwise switch to bypass.
static int unhook_locked(Hook &h) {
    int result;
    LONG state=h.state;
    if(state==LAYOUT_STATE_PENDING) {h.before_off=LAYOUT_STATE_PENDING;set_state(h,LAYOUT_STATE_REMOVED,LAYOUT_WHY_NONE);return LAYOUT_UNHOOK_REMOVED;}
    if(state!=LAYOUT_STATE_INSTALLED && state!=LAYOUT_STATE_CHAINED)return LAYOUT_UNHOOK_INACTIVE;
    h.before_off=state;h.bypass_old=nullptr;
    bool restored=false;
    if(h.kind==kVtable || h.kind==kAbsSlot)
        restored=h.previous && cas_pointer(h.slot,h.replacement,h.previous);
    else if(h.kind==kCall)
        restored=h.site && block_rel_write(h.site,h.new_rel,h.old_rel);
    else
        restored=range_write(h.site,h.patch,h.expect,h.len);
    if(restored) {set_state(h,LAYOUT_STATE_REMOVED,LAYOUT_WHY_NONE);return LAYOUT_UNHOOK_REMOVED;}
    bool bypass=false;
    if(h.kind==kCall && h.relay && h.next)
        bypass=cas_pointer(reinterpret_cast<void **>(h.relay+6),h.replacement,h.next);   // relay is ours
    else if((h.kind==kVtable || h.kind==kAbsSlot) && h.next) {
        // The host owns a `jmp [rip+cell]` thunk (C-1): rewrite its cell to the next function.
        auto thunk=static_cast<Bytes *>(h.replacement);
        if(thunk[0]==0xFF && thunk[1]==0x25) {
            void **cell=reinterpret_cast<void **>(thunk+6+*reinterpret_cast<int *>(thunk+2));
            void *old=*cell;
            bypass=cas_pointer(cell,old,h.next);
            if(bypass)h.bypass_old=old;
        }
    }
    if(bypass) {set_state(h,LAYOUT_STATE_BYPASSED,LAYOUT_WHY_CAS);result=LAYOUT_UNHOOK_BYPASSED;}
    else {set_state(h,LAYOUT_STATE_STUCK,LAYOUT_WHY_CAS);result=LAYOUT_UNHOOK_STUCK;}
    return result;
}
static int api_unhook(int handle) {
    if(handle<=0)return LAYOUT_UNHOOK_INVALID;
    AcquireSRWLockExclusive(&table_lock);
    int result=LAYOUT_UNHOOK_INVALID;
    if(static_cast<unsigned>(handle)<=hook_total)result=unhook_locked(hooks[handle-1]);
    ReleaseSRWLockExclusive(&table_lock);
    return result;
}
// compat1211-21: the reverse of unhook_locked, for the title-screen mod window (settings_live). Only what unhook wrote is undone; a
// site another writer changed in between stays untouched (LAYOUT_REHOOK_CHANGED, logged).
static int rehook_locked(Hook &h) {
    const LONG state=h.state;
    if(state==LAYOUT_STATE_INSTALLED || state==LAYOUT_STATE_CHAINED)return LAYOUT_REHOOK_ACTIVE;
    if(state==LAYOUT_STATE_REMOVED && h.before_off==LAYOUT_STATE_PENDING) {
        set_state(h,LAYOUT_STATE_PENDING,LAYOUT_WHY_NONE);
        if(InterlockedCompareExchange(&published,0,0) && !chain_hold(h))install_hook(h);
        return h.state==LAYOUT_STATE_PENDING?LAYOUT_REHOOK_PENDING:(h.state==LAYOUT_STATE_INSTALLED || h.state==LAYOUT_STATE_CHAINED)?LAYOUT_REHOOK_DONE:LAYOUT_REHOOK_CHANGED;
    }
    if(h.before_off!=LAYOUT_STATE_INSTALLED && h.before_off!=LAYOUT_STATE_CHAINED)return LAYOUT_REHOOK_STATE;
    bool ok=false;
    if(state==LAYOUT_STATE_REMOVED) {
        if(h.kind==kVtable || h.kind==kAbsSlot)ok=h.slot && h.previous && cas_pointer(h.slot,h.previous,h.replacement);
        else if(h.kind==kCall)ok=h.site && block_rel_write(h.site,h.old_rel,h.new_rel);
        else ok=h.site && range_write(h.site,h.expect,h.patch,h.len);
    } else if(state==LAYOUT_STATE_BYPASSED) {
        if(h.kind==kCall && h.relay && h.next)ok=cas_pointer(reinterpret_cast<void **>(h.relay+6),h.next,h.replacement);
        else if((h.kind==kVtable || h.kind==kAbsSlot) && h.next && h.bypass_old) {
            auto thunk=static_cast<Bytes *>(h.replacement);
            if(thunk[0]==0xFF && thunk[1]==0x25) {
                void **cell=reinterpret_cast<void **>(thunk+6+*reinterpret_cast<int *>(thunk+2));
                ok=cas_pointer(cell,h.next,h.bypass_old);
            }
        }
    } else return LAYOUT_REHOOK_STATE;
    if(!ok) {emit("layout_rehook_changed",hook_address(h),static_cast<unsigned>(state),hash32(h.owner));return LAYOUT_REHOOK_CHANGED;}
    set_state(h,h.before_off,LAYOUT_WHY_NONE);
    return LAYOUT_REHOOK_DONE;
}
static int api_rehook(int handle) {
    if(handle<=0)return LAYOUT_REHOOK_INVALID;
    AcquireSRWLockExclusive(&table_lock);
    int result=LAYOUT_REHOOK_INVALID;
    if(static_cast<unsigned>(handle)<=hook_total)result=rehook_locked(hooks[handle-1]);
    ReleaseSRWLockExclusive(&table_lock);
    return result;
}
static int api_hook_patch(int handle,const uint8_t *patch,uint32_t len) {
    if(handle<=0 || !patch)return -1;
    AcquireSRWLockExclusive(&table_lock);
    int result=-1;
    if(static_cast<unsigned>(handle)<=hook_total) {
        Hook &h=hooks[handle-1];
        if(h.raw && h.len==len && (h.state==LAYOUT_STATE_REMOVED || h.state==LAYOUT_STATE_PENDING)) {memcpy(h.patch,patch,len);result=0;}
    }
    ReleaseSRWLockExclusive(&table_lock);
    return result;
}
// E9 tail-jump site (898957): same classification and chain logic as an E8 call site, opcode 0xE9.
static int api_hook_jump(const char *owner,uint32_t site_rva,uint32_t original_target_rva,void *replacement,void **next_out,uint32_t flags) {
    if(!image || site_rva+5>image_size || original_target_rva>=image_size || unresolved_rva(owner,site_rva) || unresolved_rva(owner,original_target_rva))return -1;
    return add_hook(owner,kCall,site_rva,original_target_rva,replacement,next_out,flags,0,nullptr,nullptr,nullptr,0xE9);
}
static int api_peer_for_owner(const char *owner) {return owner && *owner && owner_has_peer(owner)?1:0;}
// Worst state of an owner's hooks: REFUSED, YIELDED, STUCK, BYPASSED, REMOVED, CHAINED, INSTALLED, PENDING; 0 when none.
static int api_hook_owner_state(const char *owner) {
    if(!owner)return 0;
    static const int order[]={LAYOUT_STATE_REFUSED,LAYOUT_STATE_YIELDED,LAYOUT_STATE_STUCK,LAYOUT_STATE_BYPASSED,
        LAYOUT_STATE_REMOVED,LAYOUT_STATE_CHAINED,LAYOUT_STATE_INSTALLED,LAYOUT_STATE_PENDING};
    int best=-1;bool any=false;
    AcquireSRWLockShared(&table_lock);
    for(unsigned i=0;i<hook_total;++i) {
        if(strcmp(hooks[i].owner,owner))continue;
        any=true;int rank=0;
        for(;rank<8;++rank)if(order[rank]==hooks[i].state)break;
        if(best<0 || rank<best)best=rank;
    }
    ReleaseSRWLockShared(&table_lock);
    return any?order[best]:0;
}
static int api_hook_state(int handle) {
    if(handle<=0 || static_cast<unsigned>(handle)>hook_total)return -1;
    return static_cast<int>(InterlockedCompareExchange(&hooks[handle-1].state,0,0));
}
static int api_slot_owner(uint32_t rva,wchar_t *out,int cap) {
    if(!image || !out || cap<2 || rva+8>image_size)return -1;
    Where w=module_of(*reinterpret_cast<void **>(image+rva));
    const wchar_t *name=w.kind==Kind::None?L"heap":w.name;
    if(wcscpy_s(out,static_cast<size_t>(cap),name))return -1;
    return static_cast<int>(wcslen(out));
}
}
