#pragma once
// The convenience module's shared window parts under the names a moved module's text uses (refactor stage 5, s56d, 2026-12-15;
// service_contracts.h San14UiLinksV1, bound by package_core.h). SPLIT_PACKAGE translation units only, before the moved .inl.
// The state stays in SAN14_Convenience.dll: one advisor overlay, one number pad, one drawn search field with its two slots (무장 찾기
// keeps publishing slot 0 there). Unbound (an older convenience module) = no toast, no pad, no field, as with the overlay unavailable.
#ifndef SPLIT_PACKAGE
#error "package_ui_links.h belongs to SPLIT_PACKAGE translation units"
#endif
#include <functional>
#include <memory>
#include <string>
#include "package_core.h"
namespace briefing_overlay {
inline bool available() {return package_ui::links && package_ui::links->briefing_available();}
inline void toast(const std::wstring &text) {if(package_ui::links)package_ui::links->briefing_toast(text.c_str());}
inline void toast_for(const std::wstring &text,unsigned ms) {if(package_ui::links)package_ui::links->briefing_toast_for(text.c_str(),ms);}
inline void hold_input(bool on) {if(package_ui::links)package_ui::links->briefing_hold_input(on);}
inline void hold_input_mode(int mode) {if(package_ui::links)package_ui::links->briefing_hold_input_mode(mode);}
inline void hold_keys(bool on) {if(package_ui::links)package_ui::links->briefing_hold_keys(on);}
inline void hold_keys_by(int owner,bool on) {if(package_ui::links)package_ui::links->briefing_hold_keys_by(owner,on);}
}
namespace unified_dialogs {
using PadDone=std::function<void(bool,int)>;
inline void __cdecl pad_done(void *ctx,bool ok,int value) {try {(*static_cast<PadDone *>(ctx))(ok,value);} catch(...) {}}
inline void __cdecl pad_drop(void *ctx) {delete static_cast<PadDone *>(ctx);}
inline bool number_pad_at(int x,int y,int initial,int minimum,int maximum,std::function<void(bool,int)> done) {
    if(!package_ui::links)return false;
    return package_ui::links->number_pad_at(x,y,initial,minimum,maximum,&pad_done,&pad_drop,new PadDone(std::move(done)));
}
}
namespace drawn_field {   // src/drawn_field.h in the convenience module
enum : int {SOfficerList=0,SPick=1,kSlots=2};
inline void publish(int i,const int r[4],const std::wstring &text,const std::wstring &hint,bool focus,Obj watch,Obj owner=nullptr) {
    if(package_ui::links)package_ui::links->field_publish(i,r,text.c_str(),hint.c_str(),focus,watch,owner);
}
inline void clear(int i) {if(package_ui::links)package_ui::links->field_clear(i);}
inline bool active() {return package_ui::links && package_ui::links->field_active();}
}
namespace package_ui {
[[maybe_unused]] inline bool brief_item(const std::wstring &text) {return links && links->brief_item(text.c_str());}
inline void delegate_panel(bool (*gate)(),bool (*input)(HWND,UINT,WPARAM,LPARAM)) {if(links)links->delegate_panel(gate,input);}
}
