// Input loader only. All game guards, hooks and features live in the modules;
// the loader only decides which modules to load (Layout first, then Host, then the scenario editor, then combat/convenience, then the
// feature packages named in AI_TacticsMod\load_list.ini right before Convenience starts).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "split_module_api.h"
#include "layout_api.h"
#include "host_api.h"
#include "load_list.h"
#include "start_state.h"
static HINSTANCE loader_module;
static HMODULE load_module(const wchar_t *name) {
    wchar_t path[MAX_PATH];
    DWORD length=GetModuleFileNameW(loader_module,path,MAX_PATH);
    if(!length || length>=MAX_PATH)return nullptr;
    wchar_t *slash=wcsrchr(path,L'\\');if(!slash)return nullptr;
    if(wcscpy_s(slash+1,MAX_PATH-static_cast<size_t>(slash+1-path),name))return nullptr;
    HMODULE module=LoadLibraryExW(path,nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
    if(!module) {const DWORD error=GetLastError();start_state::add("load %ls failed err=%lu",name,error);}   // 2 = the file is not there, 126 = something it needs is not, 5/225/1260 = blocked
    return module;
}
// AI_TacticsMod\기능설정.ini [groups]: combat=0 never loads the combat module and
// hands the coordinator a hookless API. The convenience module is the guard/publish
// coordinator and also owns the performance hooks, so it loads unless all three
// groups are 0 (with convenience=0 it publishes none of its own feature hooks).
// Missing file or key = 1.
static int ini_int(const wchar_t *section,const wchar_t *key,int missing) {
    wchar_t path[MAX_PATH];
    DWORD length=GetModuleFileNameW(loader_module,path,MAX_PATH);
    if(!length || length>=MAX_PATH)return missing;
    wchar_t *slash=wcsrchr(path,L'\\');if(!slash)return missing;
    if(wcscpy_s(slash+1,MAX_PATH-static_cast<size_t>(slash+1-path),L"AI_TacticsMod\\기능설정.ini"))return missing;
    return static_cast<int>(GetPrivateProfileIntW(section,key,missing,path));
}
static bool group_enabled(const wchar_t *key) {return ini_int(L"groups",key,1)!=0;}
// 리팩토링 2단계 (2026-12-14): feature packages SAN14F_<id>.dll (src/package_api.h, src/load_list.h). The installer's
// AI_TacticsMod\load_list.ini [packages] names them in load order; missing file or section = none = the loader acts as before.
// Each listed line logs one package_load(position, status) through Layout's log with the package file name as owner.
struct PackageOps {
    const San14LayoutApiV1 *layout;
    void *load(const char *name) {
        wchar_t wide[load_list::kNameMax+1];
        size_t i=0;for(;name[i] && i<static_cast<size_t>(load_list::kNameMax);++i)wide[i]=static_cast<wchar_t>(name[i]);
        wide[i]=0;
        return load_module(wide);
    }
    DescribeFeature describe(void *module) {
        return reinterpret_cast<DescribeFeature>(GetProcAddress(static_cast<HMODULE>(module),"SAN14FeatureDescribe"));
    }
    void log(const char *name,int position,int status) {
        if(status!=load_list::Started)start_state::add("package %s status=%d",name,status);
        if(layout && layout->log)layout->log(name,"package_load",static_cast<uint32_t>(position),static_cast<uint32_t>(status));
    }
};
static const San14LayoutApiV1 *layout_api_of(HMODULE layout) {
    auto get_api=layout?reinterpret_cast<GetLayoutApi>(GetProcAddress(layout,"SAN14LayoutGetApi")):nullptr;
    const San14LayoutApiV1 *a=get_api?get_api(san14_layout_abi):nullptr;
    return a && a->size>=offsetof(San14LayoutApiV1,log)+sizeof(a->log)?a:nullptr;
}
// run=false: Convenience will not start, so listed packages are not loaded (each is logged as skipped).
static int start_packages(HMODULE layout,HMODULE host,bool run) {
    wchar_t path[MAX_PATH];
    DWORD length=GetModuleFileNameW(loader_module,path,MAX_PATH);
    if(!length || length>=MAX_PATH)return 0;
    wchar_t *slash=wcsrchr(path,L'\\');if(!slash)return 0;
    if(wcscpy_s(slash+1,MAX_PATH-static_cast<size_t>(slash+1-path),L"AI_TacticsMod\\load_list.ini"))return 0;
    static wchar_t section[8192];
    const DWORD got=GetPrivateProfileSectionW(L"packages",section,8192,path);
    if(!got)return 0;
    static load_list::Entry entries[load_list::kMax];
    int too_many=0;
    const int count=load_list::parse(section,entries,&too_many);
    if(got>=8192-2)++too_many;   // section longer than the buffer: the cut tail is not read
    auto get_host=host?reinterpret_cast<GetHostApi>(GetProcAddress(host,"SAN14HostGetApi")):nullptr;
    PackageOps ops{layout_api_of(layout)};
    return load_list::start_all(entries,count,too_many,get_host?get_host(san14_host_abi):nullptr,run,ops);
}
// 2026-12-02 user exception: SAN14_ScenarioEditor.dll (independent scenario editor, docs/SCENARIO_EDITOR.md) needs only Layout.
// [scenario_editor] enabled, missing = 0: off = the editor is never loaded and the loader behaves as before.
typedef bool (__cdecl *InitializeEditor)(uint32_t);
typedef unsigned (__cdecl *EditorAlone)(uint32_t);   // edui1228-16: the editor's own rows without SAN14_Convenience.dll (its file or its start function is missing); an older editor has no such export
static bool __cdecl null_prepare(unsigned char *) {return false;}   // indep1222-3: nothing prepared = SAN14_Convenience.dll stands in (native_combat_standin.inl)
static bool __cdecl null_publish() {return false;}
static void __cdecl null_call() {}
static void __cdecl null_scope(int) {}
static const SplitCombatApi null_combat={sizeof(SplitCombatApi),split_module_abi,null_prepare,null_publish,null_call,null_call,null_scope};
// AI-CONTRACT [lifecycle]: This worker negotiates the split ABI and publishes validated hooks only. Do not add gameplay getters/orders here. Module handles stay resident because callbacks can remain in flight.
static DWORD WINAPI initialize_modules(LPVOID) {
    const bool use_combat=group_enabled(L"combat");
    const bool use_ai=use_combat || group_enabled(L"convenience") || group_enabled(L"performance");
    const bool use_editor=ini_int(L"scenario_editor",L"enabled",0)!=0;
    start_state::begin();
    start_state::add("groups combat=%d ai=%d editor=%d",use_combat?1:0,use_ai?1:0,use_editor?1:0);
    if(!use_ai && !use_editor)return 0;
    // SAN14_Layout.dll first (user exception 2026-11-05): it waits for the unpacked image, is pinned, and
    // owns the Present/WndProc hooks the other modules subscribe to. Without it (missing file, failed
    // initialize) the UI features of the other modules stay off; they never hook those places themselves.
    HMODULE layout=load_module(L"SAN14_Layout.dll");
    auto initialize_layout=layout?reinterpret_cast<InitializeLayout>(GetProcAddress(layout,"SAN14LayoutInitialize")):nullptr;
    const bool layout_ready=initialize_layout && initialize_layout(san14_layout_abi);
    start_state::add("layout loaded=%d ready=%d",layout?1:0,layout_ready?1:0);
    auto publish_layout=[layout,layout_ready]{if(layout_ready)if(auto publish=reinterpret_cast<PublishLayout>(GetProcAddress(layout,"SAN14LayoutPublish")))publish();};
    // 2026-12-12: SAN14_Host.dll (service broker: versioned contracts between our DLLs, src/service_contracts.h) right after Layout,
    // before every module that offers or takes a contract. Missing or failing Host: our DLLs do not find each other (src/host_links.h), so
    // the start-menu row, the hiding while editing, the item traits, the terrain redraw, the combat module's links and the feature
    // packages stay off (the fallback to the old exports went in refactor stage 3, after public v18.4). Nothing else here depends on it.
    HMODULE host=layout_ready?load_module(L"SAN14_Host.dll"):nullptr;
    if(host)if(auto initialize_host=reinterpret_cast<InitializeHost>(GetProcAddress(host,"SAN14HostInitialize")))initialize_host(san14_host_abi);
    bool editor_ready=false;
    HMODULE editor=use_editor && layout_ready?load_module(L"SAN14_ScenarioEditor.dll"):nullptr;
    if(editor)if(auto initialize_editor=reinterpret_cast<InitializeEditor>(GetProcAddress(editor,"SAN14EditorInitialize")))editor_ready=initialize_editor(san14_layout_abi);
    // Never after a convenience module that started and failed: some of its hooks may stand.
    auto editor_alone=[&] {
        if(!editor_ready)return;
        if(auto alone=reinterpret_cast<EditorAlone>(GetProcAddress(editor,"SAN14EditorAlone")))start_state::add("editor alone=%u",alone(san14_layout_abi));
        publish_layout();
    };
    // 2026-12-04 standalone editor (user 「맵에디터가 의존하는 다른 기능들 … standalone으로 작동하게」): a ready editor loads the
    // convenience module even with every AI group off - its start menu line and the ground picture of painted cells live there; with every
    // group off that module publishes no own feature hook (null combat API, as with combat off).
    // Packages need a ready Layout (their hooks are Layout registrations) and a starting Convenience (it prepares the shared lists
    // they join); otherwise they are logged as skipped and not loaded.
    start_state::add("host loaded=%d editor ready=%d",host?1:0,editor_ready?1:0);
    if(!use_ai && !editor_ready) {if(layout_ready)start_packages(layout,host,false);return 0;}
    HMODULE combat=use_combat?load_module(L"SAN14_CombatAI.dll"):nullptr;
    HMODULE convenience=load_module(L"SAN14_Convenience.dll");
    if(!convenience) {start_state::add("stopped convenience=0");if(layout_ready)start_packages(layout,host,false);editor_alone();return 0;}   // editor alone (AI modules not installed)
    auto get_api=combat?reinterpret_cast<GetSplitCombatApi>(GetProcAddress(combat,"SAN14CombatGetApi")):nullptr;
    auto start=reinterpret_cast<InitializeSplitConvenience>(GetProcAddress(convenience,"SAN14ConvenienceInitialize"));
    // indep1222-3: a missing or unusable combat module takes only 모드 전투 지휘 out; the convenience module runs as with that switch off.
    const SplitCombatApi *api=get_api?get_api(split_module_abi):nullptr;
    const bool usable=api && api->size==sizeof(SplitCombatApi) && api->abi==split_module_abi &&
        api->prepare && api->publish && api->rollback && api->activate && api->departure_scope;
    if(use_combat && !usable)start_state::add("combat missing loaded=%d api=%d",combat?1:0,api?1:0);
    if(!usable)api=&null_combat;
    if(!start) {start_state::add("stopped start=0");if(layout_ready)start_packages(layout,host,false);editor_alone();return 0;}
    if(layout_ready)start_state::add("packages started=%d",start_packages(layout,host,true));   // before Convenience prepares (core.* entries, docs/PACKAGE_RULES.md 1.1)
    const bool started=start(split_module_abi,api);
    start_state::add("convenience started=%d",started?1:0);
    // Registered hooks are published together once every module has registered (design 4.2).
    publish_layout();
    // Modules remain loaded for process lifetime; callbacks can be in flight.
    return 0;
}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH) {
        loader_module=module;
        HANDLE worker=CreateThread(nullptr,0,initialize_modules,nullptr,0,nullptr);
        if(worker)CloseHandle(worker);
    }
    return TRUE;
}
