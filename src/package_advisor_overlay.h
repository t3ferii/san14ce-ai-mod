#pragma once
// The advisor overlay's functions under the names the report's text uses, in SAN14F_advisor.dll (refactor s63c, 2026-12-16;
// docs/PACKAGE_RULES.md 1.17). The overlay is SAN14_Convenience.dll's (advisor_overlay_bridge.h). bind() runs in the report's stage before
// any of its hooks go in; unbound = nothing is shown, as with the overlay unavailable.
#ifndef SPLIT_PACKAGE
#error "package_advisor_overlay.h belongs to SPLIT_PACKAGE translation units"
#endif
#include <d3d11.h>
#include "package_core.h"
#include "advisor_overlay_bridge.h"
namespace briefing_overlay {
using advisor_briefing_core::Rect;
static const advisor_overlay_bridge::Overlay *table;
static bool bind() {
    if(table)return true;
    const services::FnCell<const advisor_overlay_bridge::Overlay *> cell{"advisor_overlay.table"};
    const advisor_overlay_bridge::Overlay *t=cell;
    if(t && t->size==sizeof(*t))table=t;
    return table!=nullptr;
}
static bool available() {return table && table->available();}
[[maybe_unused]] static bool is_visible() {return table && table->is_visible();}
static void publish(const Model &next,bool show,bool accepted_input=false) {
    static advisor_overlay_bridge::Sender sender;
    if(table)sender.send(*table,next,show,accepted_input);
}
static void forget() {if(table)table->forget();}
static unsigned take(unsigned &generation) {return table?table->take(&generation):0;}
static void toast(const std::wstring &text) {if(table)table->toast(text.c_str());}
static void set_extended(bool on) {if(table)table->set_extended(on);}
static void progress_flags(bool show,bool clean,bool update_visible=true) {if(table)table->progress_flags(show,clean,update_visible);}
static void player_context(bool player) {if(table)table->player_context(player);}
static void mask_report(bool value) {if(table)table->mask_report(value);}
static bool set_duel(bool on) {return table && table->set_duel(on);}
static unsigned warm_glyphs(const std::wstring &chars,unsigned kinds) {return table?table->warm_glyphs(chars.data(),static_cast<uint32_t>(chars.size()),kinds):0;}
static bool captured(int revision) {return table && table->captured(revision);}
static void request_portrait(Rect r,int revision) {const float at[4]={r.x,r.y,r.w,r.h};if(table)table->request_portrait(at,revision);}
static void offer_face(ID3D11Texture2D *texture,int revision) {if(table)table->offer_face(texture,revision);else if(texture)texture->Release();}
static bool offer_face_pixels(const unsigned char *pixels,size_t bytes,int revision) {return table && table->offer_face_pixels(pixels,bytes,revision);}
static bool offer_row_face(ID3D11Texture2D *texture,unsigned person) {return table && table->offer_row_face(texture,person);}
static bool offer_row_face_pixels(const unsigned char *pixels,size_t bytes,unsigned person) {return table && table->offer_row_face_pixels(pixels,bytes,person);}
static bool row_face_ready(unsigned person) {return table && table->row_face_ready(person);}
static bool row_face_busy() {return table && table->row_face_busy();}
static long row_view_first() {return table?table->row_view_first():-1;}
static void forget_row_faces() {if(table)table->forget_row_faces();}
}
namespace unified_overlay {static void install() {if(briefing_overlay::table)briefing_overlay::table->start();}}
