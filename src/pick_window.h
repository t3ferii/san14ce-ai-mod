#pragma once
// The game's list window (CDataSelectDlgBase) opened by our own pickers, and the rules of the 담당관 panel around it (s65,
// refactor1214-30/32/38). No game addresses here: the caller passes the slot and the application context.
// 45D850(config, n) builds a window into the shared slot n (27D6CF0[n]) and leaves it there after it closes. 45D850 itself replaces
// whatever is in the slot, but the 등용 screen (74FDD0) does not: with a window in slot 0 it calls 45E090, which shows that window again
// with its old candidates, columns and title. So a picker of ours takes its window out of the slot once the window has closed.
namespace pick_window {
// The layouts of the 본성 panel: the panel (twice), its trait chip, and the game's officer list its 담당 buttons open. layout_wait reads
// them ahead on the map (refactor1214-38).
inline constexpr char kPanelLayout[]="06_03_05_naisei_city_en",kChipLayout[]="cmn_mrker_en",kListLayout[]="00_03_00_list_re";
using Bytes=unsigned char;
enum Released {kWait,kGone,kDestroyed};
// Ours = the slot still holds the window we made and its configuration (+0x1A8) still answers into our result list (+0x80). A window
// the game built later may lie at the same address; 45E090 also puts the next caller's list there.
inline bool owned(const Bytes *in_slot,const Bytes *dialog,const void *result) {
    if(!dialog || in_slot!=dialog)return false;
    const Bytes *config=*reinterpret_cast<Bytes *const *>(dialog+0x1A8);
    return config && *reinterpret_cast<const void *const *>(config+0x80)==result;
}
// The sequence of 45D850 / 583D20: leave(window, context) = vt+0x28, scalar deleting destructor = vt+0, slot = 0. Only after the
// window's own state has left (the caller's state is on top again), never from its result callback. kWait: no context yet, ask again.
inline Released release(Bytes **slot,Bytes *&dialog,const void *result,Bytes *context) {
    if(!dialog)return kGone;
    if(!owned(*slot,dialog,result)) {dialog=nullptr;return kGone;}
    if(!context)return kWait;
    Bytes *object=dialog;dialog=nullptr;
    reinterpret_cast<void(__fastcall *)(Bytes *,Bytes *)>((*reinterpret_cast<void ***>(object))[5])(object,context);
    reinterpret_cast<void(__fastcall *)(Bytes *,int)>((*reinterpret_cast<void ***>(object))[0])(object,1);
    *slot=nullptr;
    return kDestroyed;
}
// One officer holds one post: choosing the officer of the other post frees that post at once, as the city screen does (75E380).
inline void assign(unsigned (&want)[2],int post,unsigned id) {
    want[post]=id;
    if(id && want[1-post]==id)want[1-post]=0;
}
// The pending posts (모병담당, 훈련담당) become the city's own (report-13, 2026-12-24). read(k) = the officer the city holds, set(k, id) =
// the original's own setter (0 = refused, e.g. no 명령서). Only a post the user changed is set, and only while the city still holds what
// the user saw. Both posts are read before either is set, because setting one clears the same officer's other post. done: 0 nothing to
// do or refused, 0xEE the city changed meanwhile. Afterwards the choices start again from the city, so nothing is paid twice.
template<class Read,class Set>
inline bool settle(unsigned (&orig)[2],unsigned (&want)[2],unsigned (&done)[2],Read read,Set set) {
    const unsigned now[2]={read(0),read(1)};
    bool any=false;
    for(int k=0;k<2;++k) {
        done[k]=0;
        if(want[k]==orig[k])continue;
        any=true;
        done[k]=now[k]!=orig[k]?0xEEu:set(k,want[k]);
    }
    for(int k=0;k<2;++k)orig[k]=want[k]=read(k);
    return any;
}
// A post the user did not touch follows the city (the 지역내정 screen's 결정 can clear it while the menu waits). true = one moved.
inline bool follow(unsigned (&orig)[2],unsigned (&want)[2],unsigned first,unsigned second) {
    const unsigned now[2]={first,second};
    bool moved=false;
    for(int k=0;k<2;++k)if(want[k]==orig[k] && now[k]!=orig[k]) {orig[k]=want[k]=now[k];moved=true;}
    return moved;
}
// Faces of one frame: a face that is not in memory makes 932DD0 wait for its file (about 20 ms), so at most one per frame, and none in
// the frame that builds the panel. An empty post needs no file.
struct FaceTurn {
    bool free;
    bool take(bool has_face) {
        if(!has_face)return true;
        const bool mine=free;free=false;return mine;
    }
};
// report1220-7 (user 2026-12-20, photo: the 습득 button over the tactic description): the game's balloons of the info page are registered
// once and then only shown and hidden, while our button is registered again after clicks, so it was drawn over them. A balloon goes to
// the end of the draw list once each time it appears, and once more when the button was raised while it is shown.
struct TipOver {
    unsigned over=0;
    bool raise(unsigned i,bool shown) {
        const unsigned bit=1u<<i;
        if(!shown) {over&=~bit;return false;}
        if(over&bit)return false;
        over|=bit;return true;
    }
    void button_raised() {over=0;}
};
// Is another state of the game (number pad 4603F0, question, list) over our screen's state? Only said of a screen that was seen on top
// of the state stack once (572670), so a screen that never is on top keeps working as if nothing covered it.
struct Cover {
    const void *seen=nullptr;
    bool over(const void *screen,bool on_top) {
        if(on_top) {seen=screen;return false;}
        return seen==screen;
    }
};
}
