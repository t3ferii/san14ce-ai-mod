#include "game_addresses.h"
// Links of the save host (native_save_host.inl): the two archive CALLs (3FA342 write, 3FCAC4 read), the save and load host slots and the
// game-start holder guard. Refactor s61a (2026-12-16): cut out of native_merit_links.inl. The save host is prepared and published on its
// own, before the merit switch's links, so neither can take the other back (s53c, refactor1214-11, had them in one function).
struct SaveHostCode {CodeLink links[2]{};};   // 0 = the write CALL, 1 = the read CALL
// Routed builds (Layout manager): vtable slot ownership is judged by the manager, not compared here.
// compat1212-31: Layout's early 3FA342 claim (13번 MeritTraits on): link 8 is the stub's slot instead of our own E8.
static void **merit_layout_save_slot() {
#ifdef SPLIT_BASE
    static void **const slot=layout_client::save_write_slot();   // refactor stage 4.7: Layout's API
    return slot;
#else
    return nullptr;
#endif
}
static bool merit_save_guards_match() {
    const unsigned char save[]={0xFF,0x10,0x48,0x83,0x7B,0x18,0x10},load[]={0xFF,0x50,0x08,0x85,0xC0};
    return (merit_layout_save_slot() || !ga::mcmp(image,GA_3FA342,0,save,sizeof(save))) && !ga::mcmp(image,GA_3FCAC4,0,load,sizeof(load))
#ifndef LAYOUT_ROUTED
        && pointer(image,GA(GA_13E9A30))==image+GA(GA_50DD30) && pointer(image,GA(GA_13E9188))==image+GA(GA_50BD20)
#endif
        ;
}
static unsigned make_merit_archive_bridge(Obj at,bool save) {
    const unsigned char begin[]={0x48,0x83,0xEC,0x28,0x48,0xB8};
    memcpy(at,begin,sizeof(begin));unsigned n=sizeof(begin);
    *reinterpret_cast<void **>(at+n)=save?reinterpret_cast<void *>(&merit_file_write):
                                        reinterpret_cast<void *>(&merit_file_read);n+=8;
    const unsigned char end[]={0xFF,0xD0,0x48,0x83,0xC4,0x28};
    memcpy(at+n,end,sizeof(end));n+=sizeof(end);
    if(save) {const unsigned char cmp[]={0x48,0x83,0x7B,0x18,0x10};memcpy(at+n,cmp,sizeof(cmp));n+=sizeof(cmp);}
    else {at[n++]=0x85;at[n++]=0xC0;}
    at[n++]=0xC3;return n;
}
// relay+1024 / +1056 (64 bytes) of the convenience module's shared relay page.
static bool prepare_save_host(SaveHostCode &code,Obj relay) {
    if(!merit_save_guards_match())return false;
    make_merit_archive_bridge(relay+1024,true);make_merit_archive_bridge(relay+1056,false);
    const bool slot=merit_layout_save_slot()!=nullptr;   // compat1212-31
    if((!slot && !prepare_link(code.links[0],GA(GA_3FA342),0xE8,relay+1024)) ||
       !prepare_link(code.links[1],GA(GA_3FCAC4),0xE8,relay+1056))return false;
    if(!slot) {code.links[0].modified[7]=0x90;code.links[0].modified[8]=0x90;}
    return true;
}
// Every save sidecar rides on these (the warehouse of the awards too), so they go in whenever the convenience group is on.
static bool publish_save_host(SaveHostCode &code) {
    for(unsigned i=0;i<2;++i) {
        if(void **slot=i==0?merit_layout_save_slot():nullptr) {   // compat1212-31
            InterlockedExchangePointer(slot,reinterpret_cast<void *>(&merit_file_write));log_event("merit_save_slot_used",1);continue;
        }
        if(!publish_link(code.links[i]))return false;
    }
    if(!ROUTE_VT(GA(GA_13E9A30),GA(GA_50DD30),&merit_save_host,&next_merit_save_host) ||
       !ROUTE_VT(GA(GA_13E9188),GA(GA_50BD20),&merit_load_host,&next_merit_load_host))return false;
    // local166: the game-start holder guard rides with the always-published load host; its own failure is only logged.
    {const bool start_guard=ROUTE_VT(GA(GA_13EA960),GA(GA_50AE80),&start_state_guard,&next_start_state);
     log_event("start_guard_published",start_guard?1u:0u);}
    return true;
}
static void restore_save_host(SaveHostCode &code) {
#ifndef LAYOUT_ROUTED   // routed: the caller cancels the manager registrations
    restore_pointer(GA(GA_13E9A30),GA(GA_50DD30),reinterpret_cast<void *>(&merit_save_host));
    restore_pointer(GA(GA_13E9188),GA(GA_50BD20),reinterpret_cast<void *>(&merit_load_host));
    restore_pointer(GA(GA_13EA960),GA(GA_50AE80),reinterpret_cast<void *>(&start_state_guard));
#endif
    for(auto &link:code.links)restore_link(link);
    if(void **slot=merit_layout_save_slot())InterlockedExchangePointer(slot,nullptr);   // compat1212-31: back to the original write
}
