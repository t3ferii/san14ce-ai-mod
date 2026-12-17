// Input loader only. All game guards, hooks and features live in the modules;
// the loader only decides which modules to load (Layout first, then Host, then the scenario editor, then combat/convenience, then the
// feature packages named in AI_TacticsMod\load_list.ini right before Convenience starts).
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include "split_module_api.h"
#include "layout_api.h"
#include "host_api.h"
#include "load_list.h"
static HINSTANCE loader_module;
static HMODULE load_module(const wchar_t *name) {
    wchar_t path[MAX_PATH];
    DWORD length=GetModuleFileNameW(loader_module,path,MAX_PATH);
    if(!length || length>=MAX_PATH)return nullptr;
    wchar_t *slash=wcsrchr(path,L'\\');if(!slash)return nullptr;
    if(wcscpy_s(slash+1,MAX_PATH-static_cast<size_t>(slash+1-path),name))return nullptr;
    return LoadLibraryExW(path,nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR | LOAD_LIBRARY_SEARCH_DEFAULT_DIRS);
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
static bool __cdecl null_prepare(unsigned char *) {return true;}
static bool __cdecl null_publish() {return true;}
static void __cdecl null_call() {}
static void __cdecl null_scope(int) {}
static const SplitCombatApi null_combat={sizeof(SplitCombatApi),split_module_abi,null_prepare,null_publish,null_call,null_call,null_scope};
// AI-CONTRACT [lifecycle]: This worker negotiates the split ABI and publishes validated hooks only. Do not add gameplay getters/orders here. Module handles stay resident because callbacks can remain in flight.
static DWORD WINAPI initialize_modules(LPVOID) {
    const bool use_combat=group_enabled(L"combat");
    const bool use_ai=use_combat || group_enabled(L"convenience") || group_enabled(L"performance");
    const bool use_editor=ini_int(L"scenario_editor",L"enabled",0)!=0;
    if(!use_ai && !use_editor)return 0;
    // SAN14_Layout.dll first (user exception 2026-11-05): it waits for the unpacked image, is pinned, and
    // owns the Present/WndProc hooks the other modules subscribe to. Without it (missing file, failed
    // initialize) the UI features of the other modules stay off; they never hook those places themselves.
    HMODULE layout=load_module(L"SAN14_Layout.dll");
    auto initialize_layout=layout?reinterpret_cast<InitializeLayout>(GetProcAddress(layout,"SAN14LayoutInitialize")):nullptr;
    const bool layout_ready=initialize_layout && initialize_layout(san14_layout_abi);
    auto publish_layout=[layout,layout_ready]{if(layout_ready)if(auto publish=reinterpret_cast<PublishLayout>(GetProcAddress(layout,"SAN14LayoutPublish")))publish();};
    // 2026-12-12: SAN14_Host.dll (service broker: versioned contracts between our DLLs, src/service_contracts.h) right after Layout,
    // before every module that offers or takes a contract. Missing or failing Host: our DLLs do not find each other (src/host_links.h), so
    // the start-menu row, the hiding while editing, the item traits, the terrain redraw, the combat module's links and the feature
    // packages stay off (the fallback to the old exports went in refactor stage 3, after public v18.4). Nothing else here depends on it.
    HMODULE host=layout_ready?load_module(L"SAN14_Host.dll"):nullptr;
    if(host)if(auto initialize_host=reinterpret_cast<InitializeHost>(GetProcAddress(host,"SAN14HostInitialize")))initialize_host(san14_host_abi);
    bool editor_ready=false;
    if(use_editor && layout_ready)if(HMODULE editor=load_module(L"SAN14_ScenarioEditor.dll"))
        if(auto initialize_editor=reinterpret_cast<InitializeEditor>(GetProcAddress(editor,"SAN14EditorInitialize")))editor_ready=initialize_editor(san14_layout_abi);
    // 2026-12-04 standalone editor (user 「맵에디터가 의존하는 다른 기능들 … standalone으로 작동하게」): a ready editor loads the
    // convenience module even with every AI group off - its start menu line and the ground picture of painted cells live there; with every
    // group off that module publishes no own feature hook (null combat API, as with combat off).
    // Packages need a ready Layout (their hooks are Layout registrations) and a starting Convenience (it prepares the shared lists
    // they join); otherwise they are logged as skipped and not loaded.
    if(!use_ai && !editor_ready) {if(layout_ready)start_packages(layout,host,false);return 0;}
    HMODULE combat=use_combat?load_module(L"SAN14_CombatAI.dll"):nullptr;
    HMODULE convenience=load_module(L"SAN14_Convenience.dll");
    if((use_combat && !combat) || !convenience) {if(layout_ready)start_packages(layout,host,false);if(editor_ready)publish_layout();return 0;}   // editor alone (AI modules not installed)
    auto get_api=combat?reinterpret_cast<GetSplitCombatApi>(GetProcAddress(combat,"SAN14CombatGetApi")):nullptr;
    auto start=reinterpret_cast<InitializeSplitConvenience>(GetProcAddress(convenience,"SAN14ConvenienceInitialize"));
    const SplitCombatApi *api=use_combat?(get_api?get_api(split_module_abi):nullptr):&null_combat;
    if(!start || !api || api->size!=sizeof(SplitCombatApi) || api->abi!=split_module_abi ||
       !api->prepare || !api->publish || !api->rollback || !api->activate || !api->departure_scope) {if(layout_ready)start_packages(layout,host,false);if(editor_ready)publish_layout();return 0;}
    if(layout_ready)start_packages(layout,host,true);   // before Convenience prepares (core.* entries, docs/PACKAGE_RULES.md 1.1)
    start(split_module_abi,api);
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
