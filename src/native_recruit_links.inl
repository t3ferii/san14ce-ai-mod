#include "game_addresses.h"
// Recruitment hooks (s62a: cut out of native_adapter.cpp): the four slots of the recruit window, the two computer recruitment nodes and the
// three CALLs behind the recruit alert. The combat DLL never publishes them (module_registry.json unity).
#ifdef RECRUITMENT_UI_CANDIDATE
struct RecruitUILink {unsigned slot,original;void *replacement;void **next;};
static const RecruitUILink recruit_ui_links[]={
    {GA(GA_1444070),GA(GA_6F3FF0),reinterpret_cast<void *>(&recruit_layout_init),&next_recruit_layout_init},
    {GA(GA_1443E78),GA(GA_735F60),reinterpret_cast<void *>(&recruit_state_update),&next_recruit_state_update},
    {GA(GA_13AF800),GA(GA_2C2BA0),reinterpret_cast<void *>(&recruit_selector_init),&next_recruit_selector_init},
    {GA(GA_13AF798),GA(GA_6C1040),reinterpret_cast<void *>(&recruit_selector_close),&next_recruit_selector_close}
};
static bool recruit_ui_guards_match() {
#ifndef LAYOUT_ROUTED   // routed: slot ownership is judged by the Layout hook manager
    for(const auto &link:recruit_ui_links)if(pointer(image,link.slot)!=image+link.original)return false;
#endif
    return true;
}
static bool publish_recruit_ui() {
    for(const auto &link:recruit_ui_links)if(!ROUTE_VT(link.slot,link.original,link.replacement,link.next))return false;
    return true;
}
static void restore_recruit_ui() {
#ifndef LAYOUT_ROUTED
    for(const auto &link:recruit_ui_links)restore_pointer(link.slot,link.original,link.replacement);
#endif
}
#endif
// Publish only the two recruitment AI nodes in the integrated build. The
// broader, uninstalled PERSONNEL_CANDIDATE also changes unrelated commands.
#if defined(PERSONNEL_CANDIDATE) || defined(RECRUITMENT_UI_CANDIDATE)
struct RecruitAILink {unsigned slot,original;Execute replacement;const unsigned char *entry;};
static const unsigned char recruit_ai_target_entry[]={0x40,0x57,0x48,0x83,0xEC,0x40,0x48,0xC7,0x44,0x24,0x28,0xFE,0xFF,0xFF,0xFF,0x48};
static const unsigned char recruit_ai_command_entry[]={0x48,0x89,0x5C,0x24,0x10,0x57,0x48,0x83,0xEC,0x40,0x48,0x8B,0xF9,0x48,0xC7,0x44};
static const RecruitAILink recruit_ai_links[]={
    {GA(GA_134FE18),GA(GA_7C300),&recruit_ai_targets,recruit_ai_target_entry},
    {GA(GA_13493D8),GA(GA_2D720),&recruit_ai_command,recruit_ai_command_entry}
};
static bool recruit_ai_guards_match() {
    for(const auto &link:recruit_ai_links)
        if(slot_value(link.slot)!=image+link.original || ga::mcmp_at(image,link.original,link.entry,16))return false;
    return true;
}
static bool publish_recruit_ai() {
    for(const auto &link:recruit_ai_links)
        if(!patch_pointer(link.slot,link.original,reinterpret_cast<void *>(link.replacement)))return false;
    return true;
}
static void restore_recruit_ai() {
    for(const auto &link:recruit_ai_links)
        restore_pointer(link.slot,link.original,reinterpret_cast<void *>(link.replacement));
}
#endif
#ifdef RECRUITMENT_UI_CANDIDATE
struct RecruitAlertEntry {unsigned rva;unsigned char block[16];void *replacement;};
static const RecruitAlertEntry recruit_alert_entries[]={
    {GA(GA_2E1534),{0xD5,0x48,0x8B,0xCF,0xE8,0xF7,0xF4,0xF0,0xFF,0x85,0xC0,0x74,0x3B,0x48,0x85,0xF6},reinterpret_cast<void *>(&recruit_alert_candidate)},
    {GA(GA_2E12DB),{0x8D,0x45,0x50,0x48,0x8D,0x55,0x48,0x48,0x8D,0x4D,0xE0,0xE8,0xB0,0x3F,0xFD,0xFF},reinterpret_cast<void *>(&recruit_alert_search)},
    {GA(GA_2B5601),{0xBF,0xE8,0xFA,0xDF,0xF7,0xFF,0x49,0x8B,0xF7,0x4C,0x89,0x7D,0x9F,0x8B,0x45,0xBF},reinterpret_cast<void *>(&recruit_alert_location)}
};
struct RecruitAlertCode {CodeLink links[3];};
static bool recruit_alert_guards_match() {
    for(const auto &entry:recruit_alert_entries)
        if(ga::mcmp_at(image,(entry.rva&~15u),entry.block,16))return false;
    return true;
}
static bool prepare_recruit_alert(RecruitAlertCode &code,Obj relay) {
    if(!recruit_alert_guards_match())return false;
    for(unsigned i=0;i<3;++i) {
        Obj stub=relay+2944+i*32;absolute_jump(stub,recruit_alert_entries[i].replacement);
        if(!prepare_link(code.links[i],recruit_alert_entries[i].rva,0xE8,stub))return false;
    }
    return true;
}
static bool publish_recruit_alert(RecruitAlertCode &code) {
    for(auto &link:code.links)if(!publish_link(link))return false;
    return true;
}
static void restore_recruit_alert(RecruitAlertCode &code) {for(auto &link:code.links)restore_link(link);}
#endif
