// baseid-40 (user 2026-12-18 「바로 맵으로 들어가는 화면 띄우는게 가능한지도 조사해봐」 -> 「만들어 줘」): the 시나리오 편집 row goes from the
// scenario list to the game start without opening 무장설정, 세력선택, 통상 모드 and 설정확인. This file holds the part that needs no game:
// the order of the steps and the settings values 통상 모드 fills in. The hooks and the original calls: scenario_editor_dll.cpp, direct::.
#pragma once
#include <cstdint>
#include <cstring>
namespace start_model {
constexpr unsigned SettingsSize=0x6F0;   // the settings object (a plain record: 3E6CE0 fills it, 3E6F00 copies it field by field)
// What the 통상 모드 screen's enter (609830) writes into its copy of the settings before its widgets show them; 결정 reads the widgets back.
// s50 / s44 / s48 / flags = the scenario object's +0x50, +0x44 (type), +0x48 (scenario number), +0x16A8.
inline void scenario_settings(uint8_t *s,int s50,int s44,int s48,uint32_t flags) {
    const auto put=[&](unsigned at,int v){memcpy(s+at,&v,4);};
    if(s50==0)put(0x34,1);
    if(s44==2)put(0x24,2);
    if(s48==0x3F)s[0x71]=1;
    if(flags&0x40000u)put(0x34,1);
}
// The title state's list handler (533AF0) writes the title's phase 0x13 (menu) after everything it called, and the game start needs the
// phase 0xF it sets itself. So a start that became ready inside the list handler waits until that handler has returned; one that became
// ready in the result of the 새 아이템 screen (the only screen left, when custom items wait to be placed) goes at once.
struct Flow {
    bool in_list=false,waiting=false;
    void list_begin() {in_list=true;waiting=false;}
    bool ready() {if(in_list) {waiting=true;return false;}return true;}   // true: start now
    bool list_end() {in_list=false;const bool go=waiting;waiting=false;return go;}   // true: start now
};
}
