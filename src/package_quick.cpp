// SAN14F_quick.dll: the quick-use bundle as a feature package (refactor stage 5, third bundle, 2026-12-15; docs/PACKAGE_RULES.md 1.6 to
// 1.9, 2 and 4.6). Modules move in one at a time; each moved text is the one SAN14_Convenience.dll compiled before the move, and the
// convenience table keeps its row (name, place, switch) and runs the install through core.module, inside the row's journal scope, so the
// order, the mod window's live switch and the log lines stay as they were. Without this DLL (load_list.ini off) a moved row installs
// nothing, as with its switch off, and the game's own code runs.
//  - s56b: speed_buttons (배속 버튼, native_speed_buttons.inl). Its four Layout rows go through the convenience module's client
//    (PACKAGE_RULES 1.8). Row GA_1476FE0 needs the whitelist (yuga looks for SAN14_Convenience.dll behind that slot), so the slot holds an
//    entry of the convenience module that calls setup() here (core.runtime layout_entry, package_entry.h). Its guard hashes the day frame
//    body under the convenience module's own hooks (core.runtime original_byte), and its hooks act only while that module is on
//    (core.runtime enabled_flag). The day frame's cost probes and the ledger's logic thread stay in that module's profile (core.runtime cost).
//  - s56d: auto_commands (탐색·포상위임, native_auto_commands.inl) and multiplay (2P, native_multiplay.inl). They sit in one package because
//    each calls the other (the 2P button is built by the 위임 hooks, its label goes through their ui_text); the links the split install
//    hub used to fill are set here. The advisor overlay, the number pad, the drawn search field and the overlay row "delegate_panel"
//    stay in the convenience module (package_ui_links.h). Their save files (.autocmd, .multiplay) join the convenience module's save
//    host as core.save_plugin entries at the positions their built-in rows had (50 and 100), with or without their rows installed.
#define SPLIT_PACKAGE
#include "native_core.inl"
#include "package_core.h"
#include "native_layout_client.inl"
#include "native_speed_buttons.inl"
#include "package_ui_links.h"
#include "package_save.h"
#include "native_auto_commands.inl"
#include "native_multiplay.inl"
namespace {
// Was split_bind_links (native_split_install.inl) in the convenience module.
void bind_links() {
    auto_commands_links::brief_item=&package_ui::brief_item;auto_commands_links::briefing=&mod_features.advisor_briefing;
    auto_commands_links::extra_build=&multiplay::extra_build;auto_commands_links::extra_visible=&multiplay::extra_visible;
    auto_commands_links::extra_dropped=&multiplay::extra_dropped;multiplay_links::label_control=&auto_commands::label_control;
}
bool auto_commands_install() {bind_links();return auto_commands::install();}
bool multiplay_install() {bind_links();return multiplay::install();}
// A save callback may come with every row off (no install ran): the links stand then too, as they did in split_bind_links.
bool save_ready() {if(!package_core::ensure_bound())return false;bind_links();return true;}
const San14CoreSavePluginV1 saves[]={package_save::entry<&auto_commands::sidecar_plugin>(50),package_save::entry<&multiplay::sidecar_plugin>(100)};
// Row owner = the moved module's id (Host owner of its core.module entry; tools/runtime_table.py counts one entry per moved module).
const San14CoreModuleV1 rows[]={{sizeof(San14CoreModuleV1),"speed-buttons","speed_buttons",&package_core::run<&speed_buttons::install>},
                                {sizeof(San14CoreModuleV1),"auto-commands","auto_commands",&package_core::run<&auto_commands_install>},
                                {sizeof(San14CoreModuleV1),"multiplay","multiplay",&package_core::run<&multiplay_install>}};
bool __cdecl start(const San14HostApiV1 *host) {
    // Save plugins first (as package_perf.cpp's flush): a refusal leaves no row, and without rows an entry only resets its own state.
    package_save::ready=&save_ready;
    if(!host || host->size<offsetof(San14HostApiV1,ext_add)+sizeof(host->ext_add) || !host->ext_add)return false;
    for(const San14CoreSavePluginV1 &s:saves)
        if(host->ext_add(s.owner,SAN14_EXT_CORE_SAVE_PLUGIN,san14_core_ext_version,&s,sizeof(s))<=0)return false;
    return package_core::start_rows(host,"quick",rows);
}
const San14FeatureDescV1 desc={sizeof(San14FeatureDescV1),san14_package_abi,"quick",&start};
}
extern "C" __declspec(dllexport) const San14FeatureDescV1 *__cdecl SAN14FeatureDescribe(uint32_t abi) {return abi==san14_package_abi?&desc:nullptr;}
BOOL WINAPI DllMain(HINSTANCE module,DWORD reason,LPVOID) {
    if(reason==DLL_PROCESS_ATTACH)self_module=module;
    return TRUE;
}
