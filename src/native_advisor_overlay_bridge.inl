// The table of advisor_overlay_bridge.h over the overlay of this module (refactor s63c, 2026-12-16): SAN14F_advisor.dll's report reaches
// it through core.runtime bridge_cell "advisor_overlay.table". An allocation failure leaves the overlay as it is; no exception crosses.
#include "advisor_overlay_bridge.h"
namespace briefing_overlay {
static Model handed_over;   // the model the report gave last, republished while nothing in it changes; written under the report's publish lock
static bool __cdecl table_publish(const advisor_overlay_bridge::ModelView *next,bool show,bool accepted_input) {
    try {
        if(next) {
            if(next->size!=sizeof(*next))return false;
            advisor_overlay_bridge::rebuild(*next,handed_over);
        }
        publish(handed_over,show,accepted_input);
        return true;
    } catch(...) {return false;}
}
static unsigned __cdecl table_take(unsigned *generation) {return take(*generation);}
static void __cdecl table_toast(const wchar_t *text) {try {toast(text);} catch(...) {}}
static unsigned __cdecl table_warm_glyphs(const wchar_t *chars,uint32_t count,unsigned kinds) {try {return warm_glyphs(std::wstring(chars,count),kinds);} catch(...) {return 0;}}
static void __cdecl table_request_portrait(const float *r,int revision) {request_portrait({r[0],r[1],r[2],r[3]},revision);}
static const advisor_overlay_bridge::Overlay overlay_table={sizeof(advisor_overlay_bridge::Overlay),&unified_overlay::install,&available,&is_visible,&table_publish,
    &forget,&table_take,&table_toast,&set_extended,&progress_flags,&player_context,&mask_report,&set_duel,&table_warm_glyphs,&captured,&table_request_portrait,
    &offer_face,&offer_face_pixels,&offer_row_face,&offer_row_face_pixels,&row_face_ready,&row_face_busy,&row_view_first,&forget_row_faces};
[[maybe_unused]] static const bool overlay_bound=(advisor_overlay_bridge::overlay=&overlay_table,true);
}
