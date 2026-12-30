#pragma once
// 2026-11-16 unit split (docs/REFACTOR_EQUIVALENCE.md section 4): the main unit and the ui unit both include this client. Its state
// (found, once, handles, handle_count) is C++17 inline, one copy per DLL, so a Transaction or cancel_all in either unit sees every
// registration; the static functions are stateless helpers each unit may compile (tools/unit_equivalence.py audits the objects).
// Client side of SAN14_Layout.dll's hook manager for SAN14_Convenience.dll (user exception 2026-11-05, design 8, P3).
// UI hooks (vtable slots, E8 call sites, the 898957 E9 tail jump, blocks/spans) are registered here by RVA; the
// static parameters (owner, kind, original target, manager flags) come from layout_registry.h, the replacement
// bodies stay in this module (design C-1). Layout installs them all in one publish, chains over or yields to other
// mods, and rolls an owner back together (ALL_OR_NONE). Without Layout the UI features stay off: there is no
// direct-hook fallback. Replacement functions must call `next` (the manager writes it before the hook is
// reachable); calling the original RVA directly would cut other mods out of the chain (design 8.0 G1).
#include "layout_api.h"
#include "layout_registry.h"
#include "patch_journal.h"
// Production convenience builds route their UI hooks through the manager. Split fixtures and the legacy integrated
// build keep the direct path against their synthetic images (no Layout DLL there); the Layout registry fixture
// covers the routed path.
// s55a (2026-12-15, PACKAGE_RULES 1.8): a feature package (SPLIT_PACKAGE) compiles this client too, routed, but it keeps no Layout state of
// its own: get(), remember(), current_mark() and rollback_to() are the convenience module's (core.runtime layout_api ... layout_rollback,
// bound by package_core.h). So a moved module's registrations land in the convenience module's handle list and in the journal of the row
// that is installing it on the same thread, exactly as when its text ran in that module; Transaction and cancel_all cover them. A
// package never sets the Layout log sink (the convenience module's connect_log does).
#if (defined(SPLIT_BASE) || defined(SPLIT_PACKAGE)) && !defined(SPLIT_MODULE_FIXTURE) && !defined(TACTICS_FIXTURE)
#define LAYOUT_ROUTED 1
#endif
namespace layout_client {
inline const San14LayoutApiV1 *found;
inline INIT_ONCE once=INIT_ONCE_STATIC_INIT;
[[maybe_unused]] static BOOL CALLBACK find_api(PINIT_ONCE,PVOID,PVOID *) {
    HMODULE module=GetModuleHandleW(L"SAN14_Layout.dll");
    auto get_api=module?reinterpret_cast<GetLayoutApi>(GetProcAddress(module,"SAN14LayoutGetApi")):nullptr;
    const San14LayoutApiV1 *api=get_api?get_api(san14_layout_abi):nullptr;
    // compat1211-21: rehook is the last entry; an older Layout without it still runs every UI hook (rehook_api() = nullptr then).
    if(api && api->version==san14_layout_abi && api->size>=offsetof(San14LayoutApiV1,rehook) && api->overlay_subscribe &&
       api->wndproc_subscribe && api->wndproc_bind && api->set_log_sink && api->hook_vtable && api->hook_call &&
       api->hook_jump && api->hook_block && api->hook_span && api->hook_bytes && api->peer_for_owner) {
        found=api;
        if(api->ga_table) {unsigned count=0;const uint32_t *table=api->ga_table(&count);ga::adopt(table,count);}   // unknown build: the Layout-resolved address table
    }
    return TRUE;
}
#ifdef SPLIT_PACKAGE
// Unbound (an older core.runtime) = no Layout: every registration below returns 0 and the moved module's install fails as without Layout.
[[maybe_unused]] static const San14LayoutApiV1 *get() {
    return package_layout::api?static_cast<const San14LayoutApiV1 *>(package_layout::api()):nullptr;
}
#else
[[maybe_unused]] static const San14LayoutApiV1 *get() {InitOnceExecuteOnce(&once,find_api,nullptr,nullptr);return found;}
#endif
// refactor stage 4.7: the slot of Layout's early 3FA342 claim (layout_api.h save_write_slot; nullptr = not claimed, or no Layout
// with the field).
[[maybe_unused]] static void **save_write_slot() {
    const San14LayoutApiV1 *a=get();
    return a && a->size>=offsetof(San14LayoutApiV1,save_write_slot)+sizeof(void *) && a->save_write_slot?a->save_write_slot():nullptr;
}
// compat1211-21: rehook (settings_live row toggles) only from a Layout that has it.
[[maybe_unused]] static int (*rehook_api())(int) {
    const San14LayoutApiV1 *api=get();
    return api && api->size>=offsetof(San14LayoutApiV1,rehook)+sizeof(api->rehook)?api->rehook:nullptr;
}
#if !defined(NO_RUNTIME_LOG) && !defined(SPLIT_PACKAGE)
// Layout decisions (installed/chained/yielded/refused/bypassed) go to this module's common log_event writer.
[[maybe_unused]] static void __cdecl sink(const char *kind,unsigned a,unsigned b,unsigned c) {log_event(kind,a,b,c);}
inline void connect_log() {if(const San14LayoutApiV1 *api=get())api->set_log_sink(&sink);}
#endif
[[maybe_unused]] static const LayoutRow *row_for(unsigned rva) {
    for(unsigned i=0;i<layout_row_count;++i)if(layout_rows[i].rva==rva)return &layout_rows[i];
    return nullptr;
}
static const unsigned kMaxHandles=1024;   // local236: with kMaxHooks (native_layout_core.inl)
inline int handles[kMaxHandles];
inline DWORD handle_threads[kMaxHandles];   // compat1210h: the registering thread; a rollback takes back only its own thread's handles
inline unsigned handle_count;
inline SRWLOCK handle_lock=SRWLOCK_INIT;   // compat1210h: battle_deaths registers from its 25번 wait thread too
#ifdef SPLIT_PACKAGE
[[maybe_unused]] static int remember(int handle) {return package_layout::remember?package_layout::remember(handle):handle;}
#else
[[maybe_unused]] static int remember(int handle) {
    AcquireSRWLockExclusive(&handle_lock);
    if(handle>0 && handle_count<kMaxHandles) {handle_threads[handle_count]=GetCurrentThreadId();handles[handle_count++]=handle;}
    ReleaseSRWLockExclusive(&handle_lock);
    patch_journal::note_layout(handle);   // compat1211-21: the row being installed on this thread (settings_live toggles)
    return handle;
}
#endif
// Registers one registry row. `next` (optional) is preset to the original target so a direct call before the
// manager installs the hook still reaches the game. `drop` removes manager flags for this owner instance, `extra` adds some
// (compat1210h: LAYOUT_CHAIN_RELAY for the battle deaths rows chained after 통합패치 25번).
[[maybe_unused]] static int add(unsigned rva,unsigned char kind,void *replacement,void **next,uint32_t drop=0,uint32_t extra=0) {
    const San14LayoutApiV1 *api=get();
    const LayoutRow *row=row_for(rva);
    if(!api || !row || row->kind!=kind || !replacement || !image) {log_event("layout_register_rejected",rva,api?1u:0u,row?1u:0u);return 0;}
    if(next)*next=image+row->original;
    const uint32_t flags=(row->flags&~drop)|extra;
#ifdef SPLIT_PACKAGE
    // s56a: a whitelist slot must hold a function of the convenience module; its entry calls this package's replacement (package_entry.h).
    if(flags&LAYOUT_NEED_WHITELIST) {
        replacement=package_layout::entry?package_layout::entry(rva,replacement):nullptr;
        if(!replacement) {log_event("layout_entry_unavailable",rva);return 0;}
    }
#endif
    int handle=0;
    switch(kind) {
    case LR_VT:handle=api->hook_vtable(row->owner,row->rva,row->original,replacement,next,flags);break;
    case LR_CALL:handle=api->hook_call(row->owner,row->rva,row->original,replacement,next,flags);break;
    default:handle=api->hook_jump(row->owner,row->rva,row->original,replacement,next,flags);break;
    }
    if(handle<=0)log_event("layout_register_failed",rva,static_cast<unsigned>(-handle),0);
    return remember(handle);
}
[[maybe_unused]] static int vt(unsigned slot,void *replacement,void **next,uint32_t drop=0) {return add(slot,LR_VT,replacement,next,drop);}
// indep1222-8: a registry slot whose own owner is not installed, taken by `owner` instead (published and taken back with that owner's rows).
[[maybe_unused]] static int vt_for(const char *owner,unsigned slot,void *replacement,void **next) {
    const San14LayoutApiV1 *api=get();const LayoutRow *row=row_for(slot);
    if(!api || !row || row->kind!=LR_VT || (row->flags&LAYOUT_NEED_WHITELIST) || !replacement || !image) {log_event("layout_register_rejected",slot,api?1u:0u,row?1u:0u);return 0;}
    if(next)*next=image+row->original;
    const int handle=api->hook_vtable(owner,row->rva,row->original,replacement,next,row->flags);
    if(handle<=0)log_event("layout_register_failed",slot,static_cast<unsigned>(-handle),0);
    return remember(handle);
}
inline int call(unsigned site,void *replacement,void **next,uint32_t drop=0,uint32_t extra=0) {return add(site,LR_CALL,replacement,next,drop,extra);}
inline int jump(unsigned site,void *replacement,void **next,uint32_t drop=0) {return add(site,LR_JUMP,replacement,next,drop);}
// Block, span and raw-byte registrations (owner and flags given by the caller; the blocklist applies).
inline int block(const char *owner,unsigned rva,const unsigned char *expect,unsigned len,void *relay,uint32_t flags) {
    const San14LayoutApiV1 *api=get();
    return api?remember(api->hook_block(owner,rva,expect,len,relay,flags)):0;
}
inline int span(const char *owner,unsigned rva,const unsigned char *expect,unsigned len,void *relay,uint32_t flags) {
    const San14LayoutApiV1 *api=get();
    return api?remember(api->hook_span(owner,rva,expect,len,relay,flags)):0;
}
inline int bytes(const char *owner,unsigned rva,const unsigned char *expect,const unsigned char *patch,unsigned len,uint32_t flags) {
    const San14LayoutApiV1 *api=get();
    return api?remember(api->hook_bytes(owner,rva,expect,patch,len,flags)):0;
}
// Same-function peer decision for owners that apply their patches themselves (imported code): true = yield.
// The decision is logged like a manager yield so every owner shows up as installed/yielded in the common log.
inline bool yield_to_peer(const char *owner,unsigned rva) {
    const San14LayoutApiV1 *api=get();
    if(!api || !api->peer_for_owner(owner))return false;
    api->log(owner,"layout_yielded",rva,LAYOUT_WHY_PEER);
    return true;
}
// P4: the owner of the 86C570 call sites reports (layout, name) BEFORE each original load so Layout can name the next built
// event. Layout needs the names in diagnostic builds (KTID offset probe) and whenever a module subscribed to layout events.
inline void note_load(void *layout,const char *name,int async) {
    const San14LayoutApiV1 *api=get();
    if(api && api->note_layout_load)api->note_layout_load(layout,name,async);
}
inline bool names_wanted() {
#ifndef NO_RUNTIME_LOG
    return get()!=nullptr;
#else
    return false;   // production: no subscriber exists yet (P5 adds the subscribing features)
#endif
}
// A module that registers several hooks takes all of them back when one registration fails: otherwise Layout would
// publish a partial owner that never learned its missing hooks (design G4). `done=true` keeps the registrations.
// 2026-11-05 local3 (user: a failed optional feature switches only itself off): `current_mark()` before a feature's registrations,
// `rollback_to(mark)` takes exactly that feature's still unpublished registrations back; every other owner stays registered.
#ifdef SPLIT_PACKAGE
inline unsigned current_mark() {return package_layout::mark?package_layout::mark():0;}
[[maybe_unused]] static void rollback_to(unsigned mark) {if(package_layout::rollback)package_layout::rollback(mark);}
#else
inline unsigned current_mark() {
    AcquireSRWLockShared(&handle_lock);const unsigned n=handle_count;ReleaseSRWLockShared(&handle_lock);
    return n;
}
// compat1210h: another thread's registrations after the mark (battle_deaths' 25번 wait thread) stay registered and move down.
[[maybe_unused]] static void rollback_to(unsigned mark) {
    const San14LayoutApiV1 *api=get();
    const DWORD me=GetCurrentThreadId();
    AcquireSRWLockExclusive(&handle_lock);
    if(handle_count>mark) {
        unsigned kept=mark;
        for(unsigned i=handle_count;i>mark;--i)if(handle_threads[i-1]==me && api) {api->unhook(handles[i-1]);patch_journal::forget_layout(handles[i-1]);}
        for(unsigned i=mark;i<handle_count;++i)
            if(handle_threads[i]!=me) {handles[kept]=handles[i];handle_threads[kept]=handle_threads[i];++kept;}
        handle_count=kept;
    }
    ReleaseSRWLockExclusive(&handle_lock);
}
#endif
struct Transaction {
    unsigned mark;bool done;
    Transaction():mark(current_mark()),done(false) {}
    ~Transaction() {if(!done)rollback_to(mark);}
};
// Rolls back registrations that were not published yet (split_rollback before the Layout publish).
[[maybe_unused]] static void cancel_all() {
    const San14LayoutApiV1 *api=get();
    AcquireSRWLockExclusive(&handle_lock);
    if(api)for(unsigned i=handle_count;i>0;--i)api->unhook(handles[i-1]);
    handle_count=0;
    ReleaseSRWLockExclusive(&handle_lock);
}
// UI ownership (layout_api.h, docs/UI_RESOURCE_LIFECYCLE.md 10): the feature module never creates or destroys game UI itself.
// A scope opens only while the owner's registry hooks are published; every call below is null/-1 outside one.
struct UiScope {
    const San14LayoutApiV1 *api;bool ok;
    explicit UiScope(const char *owner):api(get()),ok(false) {if(api && api->ui_begin && api->ui_release)ok=api->ui_begin(owner)!=0;}
    ~UiScope() {if(ok)api->ui_end();}
    UiScope(const UiScope &)=delete;UiScope &operator=(const UiScope &)=delete;
};
inline void *ui_window(void *parent,int x,int y,int w,int h,const void *desc,int count) {const San14LayoutApiV1 *a=get();return a&&a->ui_create_window?a->ui_create_window(parent,x,y,w,h,desc,count):nullptr;}
// An original layout by name (870470 inside the sub-window assembly 3F90E0/866FA0/92D020), tracked as the scope owner's pane
// (user 2026-12-08 위임 설정: the original 자동탐색 window 06_07_01_jinji_search_cn). Needs an open ui scope; activate it afterwards.
inline void *ui_sublayout(void *parent,const char *name,float x,float y) {const San14LayoutApiV1 *a=get();return a&&a->load_sublayout?a->load_sublayout(parent,name,x,y):nullptr;}
inline int ui_activate(void *pane) {const San14LayoutApiV1 *a=get();return a&&a->ui_activate?a->ui_activate(pane):-1;}
inline void *ui_node(void *layout,int node) {const San14LayoutApiV1 *a=get();return a&&a->ui_node?a->ui_node(layout,node):nullptr;}
inline int ui_node_text(void *layout,int node,const wchar_t *text) {const San14LayoutApiV1 *a=get();return a&&a->ui_set_node_text?a->ui_set_node_text(layout,node,text):-1;}
inline int ui_node_visible(void *layout,int node,int on) {const San14LayoutApiV1 *a=get();return a&&a->ui_set_node_visible?a->ui_set_node_visible(layout,node,on):-1;}
inline int ui_select(void *radio,int on) {const San14LayoutApiV1 *a=get();return a&&a->ui_select?a->ui_select(radio,on):-1;}
inline int ui_follow(void *own,void *source) {const San14LayoutApiV1 *a=get();return a&&a->ui_sync_visibility?a->ui_sync_visibility(own,source):-1;}
inline int ui_release(const char *owner,void *next) {const San14LayoutApiV1 *a=get();return a&&a->ui_release?a->ui_release(owner,next):-1;}
inline int ui_enable(void *control,int on) {const San14LayoutApiV1 *a=get();return a&&a->size>=offsetof(San14LayoutApiV1,ui_enable)+sizeof(void *)&&a->ui_enable?a->ui_enable(control,on):-1;}
inline int ui_tooltip(const wchar_t *text) {const San14LayoutApiV1 *a=get();return a&&a->size>=offsetof(San14LayoutApiV1,ui_tooltip)+sizeof(void *)&&a->ui_tooltip?a->ui_tooltip(text):-1;}
inline void *ui_duel_gauge(void *cell_a,void *cell_b,int x,int y) {const San14LayoutApiV1 *a=get();return a&&a->size>=offsetof(San14LayoutApiV1,ui_duel_gauge)+sizeof(void *)&&a->ui_duel_gauge?a->ui_duel_gauge(cell_a,cell_b,x,y):nullptr;}
inline int ui_move(void *object,int x,int y) {const San14LayoutApiV1 *a=get();return a&&a->set_position?a->set_position(object,x,y):-1;}
inline int ui_pane_scale(void *pane,float scale) {const San14LayoutApiV1 *a=get();return a&&a->size>=offsetof(San14LayoutApiV1,ui_pane_scale)+sizeof(void *)&&a->ui_pane_scale?a->ui_pane_scale(pane,scale):-1;}
inline int ui_node_rects(void *pane,int *out,int max) {const San14LayoutApiV1 *a=get();return a&&a->size>=offsetof(San14LayoutApiV1,ui_node_rects)+sizeof(void *)&&a->ui_node_rects?a->ui_node_rects(pane,out,max):-1;}
// local471 keyboard block (Layout native_layout_input.inl): one state for every module; no Layout or an older one = no block
inline int input_block(const char *owner,int on) {const San14LayoutApiV1 *a=get();return a&&a->size>=offsetof(San14LayoutApiV1,input_block)+sizeof(void *)&&a->input_block?a->input_block(owner,on):-1;}
inline int ui_hover_reset(void *const *controls,int n) {const San14LayoutApiV1 *a=get();return a&&a->size>=offsetof(San14LayoutApiV1,ui_hover_reset)+sizeof(void *)&&a->ui_hover_reset?a->ui_hover_reset(controls,n):-1;}
inline int ui_cells(void *control,const int *spec,int n) {const San14LayoutApiV1 *a=get();return a&&a->size>=offsetof(San14LayoutApiV1,ui_cells)+sizeof(void *)&&a->ui_cells?a->ui_cells(control,spec,n):-1;}
inline int ui_cell_text(void *control,int index,const wchar_t *text,int colour) {const San14LayoutApiV1 *a=get();return a&&a->size>=offsetof(San14LayoutApiV1,ui_cell_text)+sizeof(void *)&&a->ui_cell_text?a->ui_cell_text(control,index,text,colour):-1;}
inline int ui_forget(void *pane) {const San14LayoutApiV1 *a=get();return a&&a->size>=offsetof(San14LayoutApiV1,ui_forget)+sizeof(void *)&&a->ui_forget?a->ui_forget(pane):-1;}
inline int ui_node_image(void *pane,int node,int kind,int art) {const San14LayoutApiV1 *a=get();return a&&a->size>=offsetof(San14LayoutApiV1,ui_node_image)+sizeof(void *)&&a->ui_node_image?a->ui_node_image(pane,node,kind,art):-1;}
inline void *ui_icon_toggle(void *layout,int node,int icon) {const San14LayoutApiV1 *a=get();return a&&a->size>=offsetof(San14LayoutApiV1,ui_icon_toggle)+sizeof(void *)&&a->ui_icon_toggle?a->ui_icon_toggle(layout,node,icon):nullptr;}
inline int ui_icon_mark(void *button,int on) {const San14LayoutApiV1 *a=get();return a&&a->size>=offsetof(San14LayoutApiV1,ui_icon_mark)+sizeof(void *)&&a->ui_icon_mark?a->ui_icon_mark(button,on):-1;}
inline bool input_blocked() {const San14LayoutApiV1 *a=get();return a&&a->size>=offsetof(San14LayoutApiV1,input_blocked)+sizeof(void *)&&a->input_blocked&&a->input_blocked()!=0;}
inline int ui_attach(void *parent,int node,void *child) {const San14LayoutApiV1 *a=get();return a&&a->attach?a->attach(parent,node,child):-1;}
inline void *ui_label(void *parent,int node) {const San14LayoutApiV1 *a=get();return a&&a->create_label?a->create_label(parent,node):nullptr;}
inline int ui_position(void *object,int *x,int *y) {const San14LayoutApiV1 *a=get();return a&&a->get_position?a->get_position(object,x,y):-1;}
inline void *ui_button(void *layout,int node,int style,int kind) {const San14LayoutApiV1 *a=get();return a&&a->clone_control?a->clone_control(layout,node,style,kind):nullptr;}
inline int ui_text(void *control,const wchar_t *text) {const San14LayoutApiV1 *a=get();return a&&a->set_text?a->set_text(control,text):-1;}
inline int ui_show(void *object,int on) {const San14LayoutApiV1 *a=get();return a&&a->set_visible?a->set_visible(object,on):-1;}
inline int ui_click(void *control,void (*cb)(void *,void *),void *ctx) {const San14LayoutApiV1 *a=get();return a&&a->bind_click?a->bind_click(control,cb,ctx):-1;}
}
// Routing helpers for modules that also compile into split fixtures (synthetic images, no Layout DLL).
#ifdef LAYOUT_ROUTED
#define ROUTE_VT(slot,original,replacement,next) (layout_client::vt((slot),reinterpret_cast<void *>(replacement),reinterpret_cast<void **>(next))>0)
#else
#define ROUTE_VT(slot,original,replacement,next) (patch_pointer((slot),(original),reinterpret_cast<void *>(replacement)) && ((*reinterpret_cast<void **>(next)=image+(original)),true))
#endif
