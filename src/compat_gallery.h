#pragma once
// Gallery mod detection (compat1210, user 2026-12-10: 「설치순서에 관계없이 갤에서 만든 모드 … 감지해서」, 「조건은 감지하면이야」).
// docs/references/gallery_compat_20261210.md. Header-only C++17 inline functions; they read files under the game folder only, so a
// decision does not depend on whether the other mod's DLL is already loaded (install and load order independent).
// Layout keeps its own copy of these conditions in peer_rules / chain_rules (SAN14_Layout.dll does not include this header).
#include <windows.h>
#include <wchar.h>
#include "ic_gate.h"
namespace compat_gallery {
inline bool game_file(const wchar_t *relative) {
    wchar_t path[MAX_PATH];
    return ic_gate::game_path(path,relative) && GetFileAttributesW(path)!=INVALID_FILE_ATTRIBUTES;
}
// Integrated patch module switch: <game>\SAN14Mods\modules\<ini_name> [Mod] Enabled (file missing = off, key missing = 0).
inline bool r1_module_on(const wchar_t *ini_name) {
    wchar_t relative[MAX_PATH],path[MAX_PATH];
    if(swprintf_s(relative,MAX_PATH,L"SAN14Mods\\modules\\%s",ini_name)<0 || !ic_gate::game_path(path,relative))return false;
    if(GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES)return false;
    return GetPrivateProfileIntW(L"Mod",L"Enabled",0,path)!=0;
}
// compat1210h: an integer key of another mod's own ini (path relative to the game folder); fallback when the file or the key is missing.
inline int foreign_ini_int(const wchar_t *relative,const wchar_t *section,const wchar_t *key,int fallback) {
    wchar_t path[MAX_PATH];
    if(!ic_gate::game_path(path,relative) || GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES)return fallback;
    return static_cast<int>(GetPrivateProfileIntW(section,key,fallback,path));
}
// 19번 120프레임 (SAN14_FPS120.dll body + SAN14_FPS120Late.dll, registered through FPS120.ini).
inline bool fps120_on() {return r1_module_on(L"FPS120.ini");}
// sam14 mod pack 3.4 modules (D3DCOMPILER_43.dll -> SAN14_Loader.dll loads them from the game folder).
inline bool sam14_batteki() {return game_file(L"SAN14_Batteki.dll");}
inline bool sam14_yuga() {return game_file(L"SAN14_Yuga.dll");}
// compat1210c: integrated patch ModPack parts, switched in <game>\SAN14Mods\modules\ModPackBridge.ini ([Mod] Enabled and the part key in
// [ModPack]; file or key missing = off).
inline bool modpack_part_on(const wchar_t *key) {
    wchar_t path[MAX_PATH];
    if(!ic_gate::game_path(path,L"SAN14Mods\\modules\\ModPackBridge.ini") || GetFileAttributesW(path)==INVALID_FILE_ATTRIBUTES)return false;
    return GetPrivateProfileIntW(L"Mod",L"Enabled",0,path)!=0 && GetPrivateProfileIntW(L"ModPack",key,0,path)!=0;
}
// 11번 FieldLeader3D: its runtime (started by its proxy DLL at every game start) waits for the field, compares 177 original code runs
// once (2AAF30+20 among them), then loads FieldLeader3D_PoC.dll into the game and never compares again.
inline bool field3d_on() {return modpack_part_on(L"Field3D");}
// 14번 TraitHover (SAN14Mods\ModPack\SAN14_TraitHover.dll): requires the first 16 bytes of 9332B0 original at its start and once more
// in its deferred install (InitOnce on the first call of one of its UI slots).
inline bool traithover_on() {return modpack_part_on(L"TraitHover") && game_file(L"SAN14Mods\\ModPack\\SAN14_TraitHover.dll");}
// 계절 맵 (wprkfdid12 san14ce-season-map): SAN14_SeasonRules.dll in the game folder; its step-cost hooks change route costs per day
// and per tile edit and it publishes SeasonRules_RouteCostGen (+1 before and after a change, odd = changing).
inline bool season_map() {return game_file(L"SAN14_SeasonRules.dll");}
// The counter once the season DLL is loaded (it loads after us), nullptr before that or without it.
inline const volatile int *season_cost_gen() {
    static const volatile int *counter=nullptr;
    if(counter)return counter;
    HMODULE m=GetModuleHandleW(L"SAN14_SeasonRules.dll");
    if(m)counter=reinterpret_cast<const volatile int *>(GetProcAddress(m,"SeasonRules_RouteCostGen"));
    return counter;
}
}
