#include "game_addresses.h"
/* Logical storage retains native ruler ownership for capture/succession and
 * vanilla save compatibility. Equipped-item iterators hide stored items.
 * Storage flags are bound to the exact native archive hash, on host threads. */
#include "award_policy.h"
#include "host_links.h"   // item.extra_trait v1 (scenario editor traits on the 명품 board)
#include <algorithm>
#include <map>
static awards::Inventory award_storage,award_observed;
static std::array<bool,awards::MaxItems> award_observed_found;
static Obj award_world;
static bool award_initialized,award_syncing;
static int award_ai_days[52];
static Obj award_selected_item;
static Obj award_selected_person;
static unsigned award_ai_transfer;
static volatile LONG award_reset_epoch;
#ifdef TACTICS_FIXTURE
static unsigned award_full_sync_runs;
#endif
using AwardTransfer=int(__fastcall *)(Obj *);
using AwardList=unsigned(__fastcall *)(Obj,GameList *);
using AwardIterator=Obj(__fastcall *)(Obj,Obj);
using AwardOne=void(__fastcall *)(Obj);
using AwardState=int(__fastcall *)(Obj);
static AwardTransfer original_award_transfer;
static AwardList original_award_items,original_award_recipients;
using PostPeople=void(__fastcall *)(Obj,GameList *);
using PostSelect=int(__fastcall *)(Obj,Obj,Obj);
using PostPicker=Obj(__fastcall *)(Obj);
static PostPicker original_post_picker;
static PostPeople original_post_people;
using PostPlan=void(__fastcall *)(Obj,Obj,Obj);
static PostSelect original_post_select;
static AwardIterator original_award_iterator;
static AwardIterator original_award_view;
using OwnerName=void *(__fastcall *)(Obj);
static OwnerName original_owner_name;
static AwardOne original_post_batch,original_award_ui;
static AwardState original_award_manual;
static void *award_equipped_vtable[4],*award_storage_vtable[4];
// local204: no COST_SCOPE in the per-item helpers below (item id, stored test, predicates, owned-item walk, filter) - the
// ability getter 231770 reaches them through award_iterator for every officer it rates, tens of thousands of times a
// strategy turn, and in diagnostic builds the scope itself cost more than the helper (same as award_serving, local165).
static unsigned award_item_id(Obj item) {
    Obj root=world(),first=root?pointer(root,0x77B18):nullptr;
    uintptr_t p=reinterpret_cast<uintptr_t>(item),b=reinterpret_cast<uintptr_t>(first);
    if(!first || p<b || (p-b)%128 || (p-b)/128>=awards::MaxItems)return awards::MaxItems;
    return static_cast<unsigned>((p-b)/128);
}
static std::vector<Obj> award_items() {
    COST_SCOPE("award_items");
    std::vector<Obj> result;Obj root=world();if(!root)return result;
    auto &list=*reinterpret_cast<GameList *>(root+0x108);
    for(Link *l=list_first(list);l && result.size()<awards::MaxItems;l=l->next)
        if(valid(l->value) && award_item_id(l->value)<awards::MaxItems)result.push_back(l->value);
    return result;
}
static unsigned award_mask(Obj item) {return awards::slots(item[0x45],item[0x46],item[0x47]);}
static unsigned award_force_id(Obj person) {return valid(person)?fn<unsigned(__fastcall *)(Obj)>(GA(GA_22E870))(person):0;}
static Obj award_ruler(unsigned force) {COST_SCOPE("award_ruler");Obj f=table(0xDF30,force,51);return valid(f)?table(0x158,word(f,0x10),6000):nullptr;}
static bool award_stored(Obj item) {
    unsigned id=award_item_id(item);return id<awards::MaxItems && award_storage[id] &&
        (award_storage[id]==word(item,0x4A) || item==award_selected_item);
}
static void award_put_storage(Obj item,unsigned force) { COST_SCOPE("awards:award_put_storage");
    Obj ruler=award_ruler(force);unsigned id=award_item_id(item);
    if(!valid(ruler) || id>=awards::MaxItems)return;
    unsigned owner=word(ruler,0x10);*reinterpret_cast<uint16_t *>(item+0x4A)=static_cast<uint16_t>(owner);
    award_storage[id]=award_observed[id]=static_cast<uint16_t>(owner);
}
// 2026-12-07 (user 「명품 자동배분은 코드를 나누자」): whose items the warehouse bookkeeping manages. With the warehouse (personnel.awards)
// on, every force as before; with only the computer distribution (awards_ai) on, computer forces only - a player's officers keep
// their items exactly as the original game hands them, and no warehouse hook is installed (the ruler keeps every item's effect).
static bool award_managed_force(unsigned force) {
    if(mod_features.awards)return true;
#ifdef TACTICS_FIXTURE
    (void)force;return false;
#else
    return force && force<=51 && !injury_player_force(table(0xDF30,force,51));
#endif
}
static bool award_deployed(Obj p) {return valid(fn<Obj(__fastcall *)(Obj)>(GA(GA_22C4B0))(p));}
// "Active" = what the original post list 1EEEF0 leaves out (233BE0 away from its post or in a type-0x10 army, 234AB0
// special id, +0x15E bit 14) plus an army. The original keeps +0x15E bit 0 (given a command this turn) and +0x1E8
// (region duty list, 2C5D60) officers selectable, so 도시·지역담당관 are not active for posts or treasures either
// (user 2026-11-20 "원작에선 담당관을 활동중으로 보지 않아. 명품수여에도 같은 기준을 줘").
static bool award_active(Obj p) { COST_SCOPE("awards:award_active");
    return award_deployed(p) || fn<int(__fastcall *)(Obj,int)>(GA(GA_234AB0))(p,0)!=0 ||
        fn<int(__fastcall *)(Obj)>(GA(GA_233BE0))(p)!=0 || (word(p,0x15E)&0x4000)!=0;
}
// Officers the original keeps out of posts and treasures for who they are, not for where they are: hired officers (고용 무장,
// +0x15E bit 14) and the special ids (234AB0). 1EEEF0 (posts), 72F6C0 (the player's post window) and 6D9DB0 (treasures) all skip
// them; the lists we widen for officers in the field must not bring them back (report1224-1, 2026-12-24).
static bool award_hired(Obj p) {return (word(p,0x15E)&0x4000)!=0;}
static bool award_never_listed(Obj p) {return award_hired(p) || fn<int(__fastcall *)(Obj,int)>(GA(GA_234AB0))(p,0)!=0;}
#ifndef NO_RUNTIME_LOG
// Diagnostic: which term made an officer active (1 army, 2 special id, 4 away, 8 bit 14) and the two duty
// markers that no longer count (16 = +0x15E bit 0, 32 = region duty +0x1E8).
static unsigned award_busy_bits(Obj p) {
    if(!valid(p))return 0;
    return (award_deployed(p)?1u:0u) | (fn<int(__fastcall *)(Obj,int)>(GA(GA_234AB0))(p,0)?2u:0u) |
        (fn<int(__fastcall *)(Obj)>(GA(GA_233BE0))(p)?4u:0u) | ((word(p,0x15E)&0x4000)?8u:0u) |
        ((word(p,0x15E)&1)?16u:0u) | (dword(p,0x1E8)?32u:0u);
}
#endif
// local165: no COST_SCOPE here - it runs up to 36,000 times per force a day and the scope itself was most of its cost.
static bool award_serving(Obj p,unsigned force) {
    return valid(p) && p[0xE6]>=1 && p[0xE6]<=4 && award_force_id(p)==force;
}
static void award_reset(bool initialized=false) { COST_SCOPE("awards:award_reset");
    InterlockedIncrement(&award_reset_epoch);
    award_storage.fill(0);award_observed.fill(0);award_observed_found.fill(false);award_world=world();award_initialized=initialized;
    for(auto &d:award_ai_days)d=-1;
}
// Compare exact inputs rather than a hash or a time-based throttle. Native
// capture/succession can change ownership without entering a mod write hook.
struct AwardSyncInput {
    Obj item,person,ruler;unsigned id,owner,force,mask,score,status,stored,observed,ruler_id;
    bool found,observed_found,alive,ruler_alive;
    bool operator==(const AwardSyncInput &b) const {
        return item==b.item && person==b.person && ruler==b.ruler && id==b.id && owner==b.owner &&
            force==b.force && mask==b.mask && score==b.score && status==b.status && stored==b.stored &&
            observed==b.observed && ruler_id==b.ruler_id && found==b.found && observed_found==b.observed_found &&
            alive==b.alive && ruler_alive==b.ruler_alive;
    }
};
struct AwardSyncCache {
    struct Owner {unsigned stamp=0,force=0,status=0;Obj person=nullptr;bool alive=false;};
    struct Ruler {unsigned stamp=0,id=0;Obj person=nullptr;bool alive=false;};
    Owner owners[6001];Ruler rulers[52];unsigned stamp=0;
    std::vector<AwardSyncInput> previous,current;Obj root=nullptr,selected=nullptr;
    LONG epoch=0;bool ready=false;
};
static void award_capture_inputs(const std::vector<Obj> &items,AwardSyncCache &cache) {
    if(++cache.stamp==0) {for(auto &c:cache.owners)c.stamp=0;for(auto &c:cache.rulers)c.stamp=0;++cache.stamp;}
    cache.current.clear();cache.current.reserve(items.size());
    for(Obj item:items) {
        unsigned id=award_item_id(item),owner=word(item,0x4A);
        AwardSyncCache::Owner invalid;auto &c=owner<=6000?cache.owners[owner]:invalid;
        if(c.stamp!=cache.stamp) {
            c.stamp=cache.stamp;c.person=table(0x158,owner,6000);c.alive=valid(c.person);
            c.force=c.alive?award_force_id(c.person):0;c.status=c.alive?c.person[0xE6]:0;
        }
        Obj ruler=nullptr;unsigned ruler_id=0;bool ruler_alive=false;
        if(c.force && c.force<=51) {auto &r=cache.rulers[c.force];
            if(r.stamp!=cache.stamp) {r.stamp=cache.stamp;r.person=award_ruler(c.force);
                r.alive=valid(r.person);r.id=r.alive?word(r.person,0x10):0;}
            ruler=r.person;ruler_id=r.id;ruler_alive=r.alive;
        }
        cache.current.push_back({item,c.person,ruler,id,owner,c.force,award_mask(item),
            static_cast<unsigned>(item[0x46])+item[0x48],c.status,award_storage[id],award_observed[id],ruler_id,
            (item[0x4F]&1)!=0,award_observed_found[id],c.alive,ruler_alive});
    }
}
static void award_full_synchronize(std::vector<Obj> &items) {
        COST_SCOPE("award_full_synchronize");
#ifdef TACTICS_FIXTURE
        ++award_full_sync_runs;
#endif
        for(Obj item:items) {
            unsigned id=award_item_id(item),owner=word(item,0x4A);
            if(item==award_selected_item && owner==0)continue;
            Obj person=table(0x158,owner,6000);unsigned force=award_force_id(person);
            bool ruler=force && force<=51 && person==award_ruler(force);
            if(!(item[0x4F]&1) || !force || !award_serving(person,force) || !award_managed_force(force))award_storage[id]=0;
            else if(!award_initialized || award_observed[id]!=owner || !award_observed_found[id])award_storage[id]=ruler?static_cast<uint16_t>(owner):0;
            else if(award_storage[id] && !ruler)award_storage[id]=0;
            award_observed[id]=static_cast<uint16_t>(owner);
            award_observed_found[id]=(item[0x4F]&1)!=0;
        }
        award_initialized=true;
        // Keep the strongest per slot; excess equipment returns to its force.
        // local37 (user 2026-11-10 "군주도 1개만 적용되는건 자연스러워. 나머지가 세력창고로"): the ruler follows the same
        // one-per-slot rule. Its strongest item of each slot, worn or in the warehouse, is worn; the rest is stored.
        std::sort(items.begin(),items.end(),[](Obj a,Obj b) {
            int sa=a[0x46]+a[0x48],sb=b[0x46]+b[0x48];
            return sa!=sb?sa>sb:award_item_id(a)<award_item_id(b);
        });
        std::array<unsigned,6001> used={};
        for(Obj item:items) {
            unsigned owner=word(item,0x4A),mask=award_mask(item);if(!mask || owner>6000 || item==award_selected_item || !(item[0x4F]&1))continue;
            Obj p=table(0x158,owner,6000);unsigned force=award_force_id(p);
            if(!force || !award_serving(p,force) || !award_managed_force(force))continue;
            const bool stored=award_stored(item);
            if(stored && p!=award_ruler(force))continue;
            if(used[owner]&mask){if(!stored)award_put_storage(item,force);}
            else {used[owner]|=mask;if(stored)award_storage[award_item_id(item)]=0;}
        }
}
static void award_synchronize() {
    COST_SCOPE("award_synchronize");
    if(!enabled || award_syncing || !world())return;
    award_syncing=true;
    try {
        if(award_world!=world())award_reset();
        static thread_local AwardSyncCache cache;
        auto items=award_items();award_capture_inputs(items,cache);
        if(!cache.ready || cache.root!=world() || cache.epoch!=award_reset_epoch ||
           cache.selected!=award_selected_item || cache.previous!=cache.current) {
            cache.ready=false;award_full_synchronize(items);
            // Normalization can move excess items to the ruler. Capture its
            // final state in native list order, avoiding another false miss.
            items=award_items();award_capture_inputs(items,cache);cache.previous.swap(cache.current);
            cache.root=world();cache.epoch=award_reset_epoch;cache.selected=award_selected_item;cache.ready=true;
        }
    } catch(...) {log_event("warehouse_sync_failed");}
    award_syncing=false;
}
static void award_owned_items(Obj iterator,std::vector<Obj> &items) {
    items.clear();Link *l=reinterpret_cast<Link *>(pointer(iterator,8));Obj end=pointer(iterator,16);
    unsigned visited=0;
    for(;l && reinterpret_cast<Obj>(l)!=end && visited++<awards::MaxItems;l=l->next)
        if(fn<int(__fastcall *)(Obj,Link *)>(GA(GA_3355A0))(iterator,l) && valid(l->value) &&
           award_item_id(l->value)<awards::MaxItems)items.push_back(l->value);
}
// Effect queries already have a native owner-filtered iterator. Reconcile only
// those items; unrelated officers are handled when queried or at the existing
// full save/award/AI boundaries. Officers with no items require no ruler lookup.
struct AwardReadState {std::vector<AwardSyncInput> previous;Obj selected=nullptr;bool ready=false;};
struct AwardReadCache {
    AwardSyncCache scratch;std::vector<Obj> items;std::map<Obj,AwardReadState> people;
    Obj root=nullptr;LONG epoch=0;
};
static void award_synchronize_person(Obj person,Obj iterator) {
    COST_SCOPE("award_synchronize_person");
    if(!enabled || award_syncing || !world() || !valid(person))return;
    award_syncing=true;
    try {
        if(award_world!=world())award_reset();
        static thread_local AwardReadCache cache;
        if(cache.root!=world() || cache.epoch!=award_reset_epoch || cache.people.size()>6000) {
            cache.people.clear();cache.root=world();cache.epoch=award_reset_epoch;
        }
        award_owned_items(iterator,cache.items);
        auto &state=cache.people[person];award_capture_inputs(cache.items,cache.scratch);
        if(!state.ready || state.selected!=award_selected_item || state.previous!=cache.scratch.current) {
            state.ready=false;
            if(!cache.items.empty())award_full_synchronize(cache.items);
            award_owned_items(iterator,cache.items);award_capture_inputs(cache.items,cache.scratch);
            state.previous=cache.scratch.current;state.selected=award_selected_item;state.ready=true;
        }
    } catch(...) {log_event("warehouse_sync_failed");}
    award_syncing=false;
}
static bool award_allowed(Obj person,Obj item) { COST_SCOPE("awards:award_allowed");
    unsigned mask=award_mask(item);int current=0;
    for(Obj old:award_items())if(old!=item && !award_stored(old) && word(old,0x4A)==word(person,0x10) &&
        (award_mask(old)&mask))current=(std::max)(current,int(old[0x46]));
    return awards::may_award(award_active(person),mask,item[0x46],current);
}
static bool award_ui_allowed(Obj person,Obj item) {
    return (!award_stored(item) && person==award_ruler(award_force_id(person))) || award_allowed(person,item);
}
static int __fastcall award_transfer(Obj *pair) { COST_SCOPE("awards_award_transfer");
    if(!enabled || !pair || !valid(pair[0]) || !valid(pair[1]))return original_award_transfer(pair);
    award_synchronize();Obj person=pair[0],item=pair[1];unsigned id=award_item_id(item);
    if(id>=awards::MaxItems)return original_award_transfer(pair);
    unsigned force=award_force_id(person),source=award_force_id(table(0x158,award_stored(item)?award_storage[id]:word(item,0x4A),6000));
    bool same=force && force==source;
    bool recall=same && !award_stored(item) && person==award_ruler(force) && !award_ai_transfer;
    if(same && !recall && (!award_serving(person,force) || !award_allowed(person,item))) {
#ifndef NO_RUNTIME_LOG
        // 2026-12-07 diagnostic (user: 담당관 treated as 출진 중 for treasures): + why the officer counts as active (award_busy_bits)
        log_event("active_item_award_blocked",word(person,0x10),award_mask(item)|(award_busy_bits(person)<<8),item[0x46]|(award_serving(person,force)?0u:0x100u));
#else
        log_event("active_item_award_blocked",word(person,0x10),award_mask(item),item[0x46]);
#endif
        return 0;
    }
    auto items=award_items();std::vector<std::pair<Obj,uint16_t>> displaced;
    if(same && !recall)for(Obj old:items)
        if(old!=item && !award_stored(old) && word(old,0x4A)==word(person,0x10) && (award_mask(old)&award_mask(item))) {
            displaced.emplace_back(old,word(old,0x4A));award_put_storage(old,force);
        }
    int result=original_award_transfer(pair);
    if(!result)for(auto &old:displaced) {
        *reinterpret_cast<uint16_t *>(old.first+0x4A)=old.second;
        unsigned oldid=award_item_id(old.first);award_storage[oldid]=0;award_observed[oldid]=old.second;
    }
    if(result) {
        award_observed[id]=word(item,0x4A);award_storage[id]=0;
        if(recall || (!same && person==award_ruler(force)))award_put_storage(item,force);
        log_event(recall?"item_returned_to_warehouse":"item_awarded",word(person,0x10),id,force);
    }
    return result;
}
static int __fastcall award_equipment_predicate(Obj iterator,Link *link) {
    return fn<int(__fastcall *)(Obj,Link *)>(GA(GA_3355A0))(iterator,link) && !award_stored(link->value);
}
static int __fastcall award_storage_predicate(Obj iterator,Link *link) {
    return fn<int(__fastcall *)(Obj,Link *)>(GA(GA_3355A0))(iterator,link) && award_stored(link->value);
}
static void award_filter_iterator(Obj out,bool storage) {
    *reinterpret_cast<void ***>(out)=storage?award_storage_vtable:award_equipped_vtable;
    auto pred=storage?&award_storage_predicate:&award_equipment_predicate;
    Link *l=reinterpret_cast<Link *>(pointer(out,8));Obj end=pointer(out,16);
    while(l && reinterpret_cast<Obj>(l)!=end && !pred(out,l))l=l->next;
    *reinterpret_cast<Link **>(out+8)=l;
}
// 2026-12-08 (slow1208 trace): the original turn-start evaluation (CF840 -> 2DEE10 -> 231770) calls this 1-2.5 million times
// per 10 days on a large war save. The two ledger scopes were ~43% of each 1.1 s turn-start freeze, so this hook has no
// COST_SCOPE/COST_ORIG (like the local204 helpers), and the ten caller addresses are resolved once instead of on every call.
struct AwardCallers {uintptr_t storage[4],equipped[6];};
static const AwardCallers &award_callers() {
    static const AwardCallers c={{GA(GA_6DD83B),GA(GA_6DD9C5),GA(GA_6DBDBF),GA(GA_B258C)},
        {GA(GA_22EEA5),GA(GA_23184B),GA(GA_231ACA),GA(GA_2B7099),GA(GA_34BDDF),GA(GA_6E377B)}};
    return c;
}
static Obj __fastcall award_iterator(Obj person,Obj out) {
    uintptr_t caller=reinterpret_cast<uintptr_t>(_ReturnAddress())-reinterpret_cast<uintptr_t>(image);
    // Only effect/personal views and diplomacy change. Native death, capture,
    // succession and force destruction retain the native ownership iterator.
    // Diplomacy offers warehouse items only, for every force (user 2026-11-10): the three diplomacy screens and the
    // computer offer builder B2440 (sums the force's gold/food, then the ruler's treasures, 324320 offer value).
    const AwardCallers &calls=award_callers();
    bool storage=false,equipped=false;
    for(uintptr_t a:calls.storage)storage=storage || (a && caller==a);
    for(uintptr_t a:calls.equipped)equipped=equipped || (a && caller==a);
    Obj result=original_award_iterator(person,out);
    // local204 (render_stall: this reconcile sat in the strategy-turn stall under 231770): the native iterator (93650) stops at
    // the first item whose owner is this person (3355A0) and leaves +8 null when there is none. Such a person has nothing to
    // reconcile or filter - a stored item is owned by its ruler - so most officers skip the per-person cache entirely.
    if(enabled && (storage || equipped) && pointer(out,8)) {
        award_synchronize_person(person,out);award_filter_iterator(out,storage);
    }
    return result;
}
static Obj __fastcall award_personal_view(Obj person,Obj out) { COST_SCOPE("awards_award_personal_view");
    if(enabled)award_synchronize();
    Obj result=original_award_view(person,out);if(enabled) {
        award_filter_iterator(out,false);award_filter_iterator(out+32,false);
    }
    return result;
}
// User 2026-11-10: the owner name of an item (360930, the treasure list and item screens) shows the force warehouse
// for a stored item instead of the ruler. The native owner stays the ruler (capture, succession and diplomacy rely
// on it); only the text differs. 360930 returns a wide string (230950 formats L"%s%s").
static void *__fastcall award_owner_name(Obj item) { COST_SCOPE("awards_award_owner_name");
    static wchar_t warehouse[]=L"세력창고";
    if(enabled && item && award_stored(item))return warehouse;
    return original_owner_name(item);
}
// local315 (docs/PERFORMANCE_EQUIVALENCE_REVIEW.md O07): which values a game list holds, read once into a sorted copy and
// kept in step with each successful list_add, instead of walking the whole list for every candidate. Used only while
// nothing else changes the list. If the copy cannot be allocated it falls back to walking the list, as before.
struct AwardMembers {
    std::vector<Obj> sorted;bool ready=false;
    explicit AwardMembers(GameList &list) {
        try {for(Link *l=list_first(list);l;l=l->next)sorted.push_back(l->value);std::sort(sorted.begin(),sorted.end(),std::less<Obj>());ready=true;}
        catch(...) {sorted.clear();ready=false;}
    }
    bool contains(GameList &list,Obj value) const {
        if(ready)return std::binary_search(sorted.begin(),sorted.end(),value,std::less<Obj>());
        for(Link *l=list_first(list);l;l=l->next)if(l->value==value)return true;
        return false;
    }
    // list_add that keeps the copy in step; the value is recorded only when the game list took it.
    void add(GameList &list,Obj value) {
        if(!list_add(list,value) || !ready)return;
        try {sorted.insert(std::upper_bound(sorted.begin(),sorted.end(),value,std::less<Obj>()),value);}
        catch(...) {sorted.clear();ready=false;}
    }
};
// local37 (user 2026-11-10 "플레이어가 직접 배분하는건 군주 명품도 뺄 수 있어야지"): the player's distribution list
// offers the ruler's worn items again. Only the computer's automatic distribution (award_ai_city) leaves them alone:
// it gives warehouse items only.
static unsigned __fastcall award_warehouse_items(Obj district,GameList *out) { COST_SCOPE("awards_award_warehouse_items");
    unsigned count=original_award_items(district,out);if(!enabled || !out || !valid(district))return count;
    award_synchronize();Link *l=list_first(*out);
    while(l) {if((valid(award_selected_person) && !award_ui_allowed(award_selected_person,l->value))) {personnel_remove(*out,l->value);l=list_first(*out);}else l=l->next;}
    // The management selector includes equipped items for native recall and
    // redistribution. Diplomacy's separate iterator exposes storage only.
    AwardMembers members(*out);   // local315 (O07): read after the removals above
    for(Obj item:award_items())if((item[0x4F]&1) && award_force_id(table(0x158,award_stored(item)?award_storage[award_item_id(item)]:word(item,0x4A),6000))==district[0x10] &&
        (!valid(award_selected_person) || award_ui_allowed(award_selected_person,item))) {
        if(!members.contains(*out,item))members.add(*out,item);
    }
    count=0;for(l=list_first(*out);l;l=l->next)++count;return count;
}
static unsigned __fastcall award_recipients(Obj district,GameList *out) { COST_SCOPE("awards_award_recipients");
    unsigned count=original_award_recipients(district,out);if(!enabled || !out || !valid(district))return count;
    AwardMembers members(*out);   // local315 (O07)
    for(unsigned id=1;id<=6000;++id) {
        Obj p=table(0x158,id,6000);if(!award_serving(p,district[0x10]) || p[0x161]>=2)continue;
        if(award_never_listed(p))continue;
        if(award_selected_item && !award_ui_allowed(p,award_selected_item))continue;
        if(!members.contains(*out,p))members.add(*out,p);
    }
    if(award_selected_item) {
        Link *l=list_first(*out);while(l) {if(!award_ui_allowed(l->value,award_selected_item)) {personnel_remove(*out,l->value);l=list_first(*out);}else l=l->next;}
    }
    count=0;for(Link *l=list_first(*out);l;l=l->next)++count;return count;
}
// ---- 명품 분배 한 화면 (user ui1209-103 「사진4를 보면 명품 창인데 기존 명품창을 개조한거야 … 저런식으로 명품창을 클릭 반복수 줄이도록 해줄 수
// 있어? 이것도 명품 편의성에 합쳐줘」, approved proposal: left treasures, right receivers, column sort, preview, 결정 keeps the window) ----
// CStrategyItemState (vtable 1447268): update slot 5 = 736FB0 (hooked as award_ui), mode at layout(+0x478)+0x180: 0 idle, 1/2 the two original
// pickers (753370 / 752EE0 with 6D9DB0 / 6D8C30 on the district +0x470), 3 confirm 6CF900 = message + narration + 1F16B0. Leave = slot 2
// (1447278 -> 721B50), registered for the Layout owner "award_board" so the board pane is released before the layout dies.
// The board opens on the first idle frame of the screen and hides the original layout. Lists come from the same functions the original pickers
// call (award_warehouse_items / award_recipients, this module's hooks of 6D8C30 / 6D9DB0, so the warehouse and active-officer rules hold).
// 수여 does what 6CF900 does without the message and narration: the award_manual refusal rule, the order check (6D5A60, 230270(22E450)) and the
// transfer 1F16B0 through award_transfer (loyalty, owner, orders by the original). The window stays; lists are read again.
// 「닫기」 presses the original footer back button (8592D0(+0x1B8, 4)), the same call the idle frame makes on a cancel (right click).
// local504 dropped the 「원작 창」 button (mockup v1); a board that cannot be built still leaves the original window.
#ifdef SPLIT_PACKAGE   // s62b: briefing_overlay::hold_input_mode of package_ui_links.h (the convenience module's overlay): the DirectInput wheel hold
#define AWARD_BOARD_WHEEL_HOLD 1
#endif
namespace award_board {
// local504 (user 2026-12-10 「명품창 디자인이 너무구림. 특히 칸을 이어붙인듯한 네모칸 직렬연결 극혐임. 하나로 인식되게끔해주고 위에 탭 디자인도
// 테두리감싸든해서 … 탭에 통솔 버튼이나 지력버튼 누르면 그걸로 내림차순 오름차순 정렬 … 좌우가 아니라 스크롤방식으로」, 「이전 다음 정렬바꾸기
// 반대로 이런거 너무 짜침. 또 명품이랑 초상화 원작 교환창에서는 뜨는데」, mockup v1 「시안대로 진행」): a trade window in the ScreenLayout bank
// (tools/build_native_panels.py BOARD_PRESETS, list_re copy as local501). Left the items (category tabs, header tabs 명품/효과/가진 무장),
// right the officers (무장/통솔..매력/같은 칸/오름), one original radio per row (style 0x13, one unit) whose column texts are made the way
// the original list row makes them (Layout ui_cells = 871CD0 in the button), header tabs sort (first press high-to-low for numbers,
// again = reverse), the wheel scrolls the list under the mouse (slim track + thumb nodes), the bottom strip shows the item picture and
// both portraits (Layout ui_node_image = 932D40, the face control's call) with what changes; 수여 keeps the window open, the cancel input
// (right click) presses the original back button (736FB0 mode 0, unchanged). Node numbers = BOARD_PRESETS order from 37; another
// node count = the original window.
static const char kName[]="11_01_06_00_info_gundan0_en";
const int kRows=10,kCats=8,kThumbs=9,kHeadI=4,kHeadP=7,kCellsI=4,kCellsP=8,kX=20,kY=140;
// local506 (ui1210-11/13, mockup v2 「제안대로 진행」): three framed columns (items, the trade column, officers), keyword chips on face-frame
// copies, the chosen item over the chosen officer's square portrait in the middle, 수여 / 해제 / 모두 해제 and 닫기 there; ten rows per list.
enum : int {
    nFrameI=37,nFrameM=38,nFrameP=39,nBack=40,nChipOrders=41,nChipICap=42,nChipIEff=43,nChipIHold=44,nChipPCap=45,nChipPChg=46,nChipPSlot=47,nChipCost=48,nPicFrameI=49,nPicFrameP=50,nPic=51,nTaker=52,nDivL=53,nDivR=54,nTitle=55,nOrders=56,nICap=57,nIName=58,nIEff=59,nIHold=60,nArrow=61,nPCap=62,nPName=63,nPChg=64,nPSlot=65,nCost=66,nNote=67,nListCap=68,nTrackI=69,nTrackP=70,nThumbI0=71,nThumbP0=80,nCat0=89,nHeadI0=97,nHeadP0=101,nRowI0=108,nRowP0=118,nGo=128,nClose=129,nNodes=130
};
static_assert(nThumbI0+kThumbs==nThumbP0 && nThumbP0+kThumbs==nCat0 && nCat0+kCats==nHeadI0 && nHeadI0+kHeadI==nHeadP0 &&
              nHeadP0+kHeadP==nRowI0 && nRowI0+kRows==nRowP0 && nRowP0+kRows==nGo && nGo+1==nClose && nClose+1==nNodes,"BOARD_PRESETS order");
// ui1210-12 (local506, user 「명품에서 통솔 지력 정치 매력 명마 그밖은 작동하는데 통솔 지력은 작동하지 않음. 지력은 여러번 누르면 명품창을
// 꺼버림」, 통솔 read as 무력): 수여 / 닫기 were made with their node numbers 102 / 103 as click codes, the codes of the 무력 / 지력 category tabs
// (cCat0+2 / +3), and handle() checked them first: 무력 ran 수여 (nothing chosen: nothing), 지력 pressed the back button (award_board_close).
// Every click code has its own range now.
const int kBackArt=149;   // title1217-5: the trade column's picture (item picture no item uses, tools/build_native_panels.py BACK_*)
enum : int {cCat0=100,cHeadI0=200,cHeadP0=300,cRowI0=1000,cRowP0=2000,cGo=900,cClose=901,cDeco0=950};
const int kDeco=7;   // ui1210-30: nChipICap..nChipCost, the caption tabs (명품 / 받을 무장 / 명령서) and the keyword bars
// Font colour preset (931710(node, preset) -> 32E350 table 141A29E60, 0x4E presets; the fc number of the layout text records).
// ui1210-18 (local508, user 2026-12-10 「명품칸에서 왜 선택하면 하이라이트 되는거에서 글자가 어두운색으로 바뀌는거지? 다른창은 주황색에 딱
// 어울리게 되는데」): local506 kept fc004 (the dark ink of the light rows) on the chosen orange row and it could not be read. The local506
// basis was a misread: 6C5390's 3 / 4 / 5 goes to 933590, the alignment (San14Library ui_native.md), not to the colour. The chosen row now
// took fc014, which is grey (646464). ui1210-21 (local509, user 「원작은 선택됐을때 밝은색인지 흰색인지 그렇게해서 주황이랑 어울리는데」): the
// preset table (141A29E60, read from the unpacked EXE) has 4 = 231310 -> a03520 (the light rows' ink) and 5 = ffdf70; the chosen row of the
// original officer list measures (250,217,109) in the user's photo = preset 5. The chosen row now takes 5.
const int kInk=4,kInkChosen=5,kCellSize=24;
// Row cells, relative to the row's top-left (x, y, w, h, size, align 3 left / 4 centre); they line up with the header tabs above.
static const int kCellI[kCellsI*6]={16,10,240,28,kCellSize,3, 252,10,168,28,kCellSize,4, 408,10,96,28,kCellSize,4, 492,10,192,28,kCellSize,4};
// ui1210-19 (local508, user 「무장이름 가운데 정렬해줬으면 좋겠고」「이름탭 왼쪽에다가 숫자로 세련되게 보여줄 수 있나? … 1자리 또는 2자리숫자가
// 다일테니 공간좀 활용해서」): the name is centred in its tab and the last cell is the number of items the officer wears, a larger figure in
// its own 40-wide column at the tab's left edge (empty when none).
static const int kCellP[kCellsP*6]={48,10,132,28,kCellSize,4, 180,10,96,28,kCellSize,4, 264,10,96,28,kCellSize,4, 348,10,96,28,kCellSize,4,
    432,10,96,28,kCellSize,4, 516,10,96,28,kCellSize,4, 600,10,112,28,kCellSize,4, 8,8,40,32,30,4};
// List areas on the 1920x1080 design screen (rows and their tracks): the wheel scrolls the list under the mouse.
const int kListTop=kY+182,kListBottom=kY+182+kRows*52,kItemLeft=kX+28,kItemRight=kX+728,kPersonLeft=kX+1124,kPersonRight=kX+1852;
static const wchar_t *const kCatNames[kCats]={L"전체",L"통솔",L"무력",L"지력",L"정치",L"매력",L"명마",L"그 밖"};
static const wchar_t *const kHeadINames[kHeadI]={L"명품",L"효과",L"가치",L"가진 무장"};
static const wchar_t *const kHeadPNames[kHeadP]={L"무장",L"통솔",L"무력",L"지력",L"정치",L"매력",L"충성"};
static int seg_style(int c,int n) {return c==0?0x12:c==n-1?0x14:0x13;}
struct ItemRow {Obj item;Obj holder;std::wstring name,holder_name,effect,effect_mid,trait_name;int value;int cat;int price;unsigned trait;};
struct PersonRow {Obj p;std::wstring name,slot,loyal_text;int stat[5];int gain;bool slot_item;int worn;int loyal;bool loyal_dash,keeps_loyalty;};
struct Board {
    Obj state=nullptr,layout=nullptr,pane=nullptr,go=nullptr,close=nullptr;
    Obj cat[kCats]={},head_i[kHeadI]={},head_p[kHeadP]={},row_i[kRows]={},row_p[kRows]={},deco[kDeco]={};
    bool built=false,broken=false,open=false,cells=false,held=false;
    std::vector<ItemRow> all,items;std::vector<PersonRow> people;
    Obj item=nullptr,person=nullptr;int category=0,sort_i=1,sort_p=0,top_i=0,top_p=0;bool asc_i=false,asc_p=true;
    int thumb_i=-2,thumb_p=-2;Obj pic_item=nullptr,pic_taker=nullptr;bool pic_known=false;
    int go_label=-1;std::wstring note;
};
static Board b;
static int pending[16];static unsigned pending_count;
static volatile LONG visible,wheel_i,wheel_p,subscribed,drag_list,drag_pos;
static void (__fastcall *next_leave)(Obj,Obj);
static long long (__fastcall *next_enter)(Obj,Obj,Obj,Obj);
void __cdecl clicked(void *,void *ctx) {if(pending_count<16)pending[pending_count++]=static_cast<int>(reinterpret_cast<intptr_t>(ctx));}
std::wstring wide_name(Obj at,unsigned max) {std::wstring s;const wchar_t *t=reinterpret_cast<const wchar_t *>(at);for(unsigned i=0;i<max && t[i];++i)s+=t[i];return s;}
std::wstring person_name(Obj p) {
    if(!valid(p))return std::wstring();
    const wchar_t *n=fn<const wchar_t *(__fastcall *)(Obj)>(GA(GA_230950))(p);
    return n?std::wstring(n):std::wstring();
}
const wchar_t *ability_name(unsigned a) {static const wchar_t *const n[]={L"통솔",L"무력",L"지력",L"정치",L"매력"};return a>=1 && a<=5?n[a-1]:L"";}
// ui1210-43 (local519, user 2026-12-10 「통무지정매 1개만 줄 수 있는 현방식을 유지하자 역제안대로 해줘」 = 1안): an item has one ability
// (+0x45 which, +0x46 how much), one special effect (+0x47: 1 퇴각 확실, 2 수명 연장) and, through the scenario editor, one trait
// (SAN14_ScenarioEditor.dll, item.extra_trait (1, item id); no editor = none). The list's 효과 column shows the first effect with
// 「외 N」 for the rest (「무력 +5 외 2」), the middle effect bar the ability and the special effect together (「무력+5·퇴각」), a trait
// its own bar (「개성 수전」) and the taker side the trait he gains (「+수전」).
// 2026-12-12: the trait comes from the item.extra_trait extension point on SAN14_Host.dll's service broker (service_contracts.h; the
// first nonzero answer; host_links.h).
unsigned item_trait(Obj item) {
    static host_links::ItemTrait link;
    const unsigned id=award_item_id(item);
    return id<awards::MaxItems?link.trait(1,id):0u;
}
std::wstring item_trait_name(unsigned t) {   // trait table root+0x7DD18 (355 traits), name at +0x10
    Obj trait=t && t<=355?table(0x7DD18,t,355):nullptr;std::wstring out;if(!valid(trait))return out;
    const wchar_t *n=reinterpret_cast<const wchar_t *>(trait+0x10);for(unsigned i=0;i<6 && n[i];++i)out.push_back(n[i]);   // u16[6]: 5 letters + 0
    return out;
}
std::wstring effect_text(Obj item,unsigned trait,const std::wstring &trait_name) {
    const unsigned a=item[0x45],v=item[0x46],e=item[0x47];
    const bool ability=a>=1 && a<=5 && v,special=e==1 || e==2,gives_trait=trait && !trait_name.empty();
    std::wstring first;int rest=0;
    if(ability) {first=std::wstring(ability_name(a))+L" +"+std::to_wstring(v);rest=(special?1:0)+(gives_trait?1:0);}
    else if(special) {first=e==1?L"퇴각 확실":L"수명 연장";rest=gives_trait?1:0;}
    else if(gives_trait)first=L"개성 "+trait_name;
    else return L"-";
    return rest?first+L" 외 "+std::to_wstring(rest):first;
}
std::wstring effect_mid(Obj item) {
    const unsigned a=item[0x45],v=item[0x46],e=item[0x47];
    const wchar_t *special=e==1?L"퇴각":e==2?L"수명":nullptr;
    if(a>=1 && a<=5 && v)return std::wstring(ability_name(a))+L"+"+std::to_wstring(v)+(special?std::wstring(L"·")+special:std::wstring());
    if(e==1)return L"퇴각 확실";
    if(e==2)return L"수명 연장";
    return std::wstring();
}
// Category tab of an item: 1..5 the ability it raises, 6 a horse (퇴각 확실, the 명마 slot 32 of awards::slots), 7 anything else.
int category_of(Obj item) {const unsigned a=item[0x45],v=item[0x46],e=item[0x47];return a>=1 && a<=5 && v?int(a):e==1?6:7;}
// 231770(person, index 0..4, 0xFFF) = effective ability with every bonus (San14Library functions.md: base +0xEC+idx, injury, item, rank).
int stat_of(Obj p,unsigned i) {return fn<int(__fastcall *)(Obj,unsigned,unsigned)>(GA(GA_231770))(p,i,0xFFF);}
// The officer's worn item in the item's slot (award_allowed's "current"; mask 0 = items of that kind stack, no slot).
Obj same_slot_item(Obj p,Obj item) {
    const unsigned mask=award_mask(item),id=word(p,0x10);Obj best=nullptr;
    if(!mask)return nullptr;
    for(Obj old:award_items())if(old!=item && !award_stored(old) && word(old,0x4A)==id && (award_mask(old)&mask) && (!best || old[0x46]>best[0x46]))best=old;
    return best;
}
int same_slot_bonus(Obj p,Obj item) {Obj old=same_slot_item(p,item);return old?int(old[0x46]):0;}
// ui1210-33/34 (local516): a value after a change with the change behind it in the original colour codes, ^00 back to the text colour:
// 99(+5) / 94(-5); no change = the bare value. ui1210-39 (local519, user 「파란색 뭔가 시인성이 개판인데..? … 시인성 좋은색으로」): ^02/^03
// (presets 38 67cbff / 40 ff6445, made for dark boards) were pale on the cream bars. The parser AD8160 hands ^07~N~ to 154EA0 as preset
// N-1 of the original colour table 141A29E60 (the game's own strings 「^07~66~」「^07~70~」): cream rows and bars use ^07~66~ = preset 65
// 012eaf (dark blue) and ^07~68~ = preset 67 b92407 (dark red); the chosen row (dark red, gold words) keeps ^02 light blue and takes
// ^07~69~ = preset 68 ffa881 for a fall. The width measure 30B860 skips ^NN but not ~N~, so a centred cell may sit a little left.
std::wstring raised(int now,int delta,bool dark=false) {
    if(!delta)return std::to_wstring(now);
    const wchar_t *code=delta>0?(dark?L"(^02+":L"(^07~66~+"):(dark?L"(^07~69~":L"(^07~68~");
    return std::to_wstring(now)+code+std::to_wstring(delta)+L"^00)";
}
// ui1210-41 (local519, user 「충성도 - 표시된건 히든충성도 가진 무장인가? 우리모드가 히든충성도를 표시하니까 그 정보를 여기 적으면」): the
// game's own loyalty text 35EE80 (the officer list's 충성: min(L, 100), 「－」 = string 0x353 for the ruler, a captive and the like). The
// mod's 「숨겨진 충성도 숫자 표시」 ([officer_ui] loyalty) removes its 100 cap (35EF25), so with that switch the hidden 120 / 150 / 250
// shows here as in every original list; without it the original 100. Copied at once (35EE80 formats into a shared buffer).
std::wstring loyalty_shown(Obj p) {const wchar_t *t=fn<const wchar_t *(__fastcall *)(Obj)>(GA(GA_35EE80))(p);return t?std::wstring(t):std::wstring();}
// The gift rule for the receiver (1F16B0, ruler = 230390(p)): no change when 234FF0(p, 1), or 278110(p, ruler) (blood kin) without
// 2343A0(p, ruler) (hate), or 234880(p, ruler) (애호); else max(L, 2B20C0 = min(100, L + min(50, 가치))). Those kept officers are the ones
// the scenario gives 150 / 250 (user 「히든 충성도 무장들은 충성도 안떨어지잖아」: the rule is the relation, not the number).
bool keeps_loyalty(Obj p) {   // int results tested != 0 as 1F16B0 does
    if(fn<int(__fastcall *)(Obj,unsigned)>(GA(GA_234FF0))(p,1)!=0)return true;
    Obj ruler=fn<Obj(__fastcall *)(Obj)>(GA(GA_230390))(p);
    if(fn<int(__fastcall *)(Obj,Obj)>(GA(GA_278110))(p,ruler)!=0 && fn<int(__fastcall *)(Obj,Obj)>(GA(GA_2343A0))(p,ruler)==0)return true;
    return fn<int(__fastcall *)(Obj,Obj)>(GA(GA_234880))(p,ruler)!=0;
}
// ui1210-32: loyalty of an officer, and after this item is given to him (a kept officer, a 「－」 and 100 and up do not change)
std::wstring loyalty_text(const PersonRow &r,const ItemRow *it,bool dark) {
    if(r.loyal_dash || !it || r.keeps_loyalty)return r.loyal_text;
    const int now=(std::min)(100,r.loyal+(std::min)(50,it->price));
    return now>r.loyal?raised(now,now-r.loyal,dark):r.loyal_text;
}
// 오름 / 같은 칸 of one officer for the chosen item: what the stat gains (a slot item replaces the worn one), and the worn one.
void judge(PersonRow &r,Obj item) {
    r.gain=0;r.slot_item=false;r.slot.clear();
    if(!valid(item))return;
    const unsigned a=item[0x45],v=item[0x46],e=item[0x47];
    const unsigned mask=award_mask(item);
    if(mask) {
        Obj old=same_slot_item(r.p,item);
        r.slot=old?wide_name(old+0x10,7)+(old[0x46]?L" +"+std::to_wstring(old[0x46]):std::wstring()):std::wstring(L"비었음");
        r.slot_item=old!=nullptr;
    }
    else r.slot=L"여러 개 가능";
    if(a>=1 && a<=5 && v)r.gain=int(v)-(mask?same_slot_bonus(r.p,item):0);
    else if(e==1)r.gain=r.slot_item?0:1;
}
void read_lists() {
    Obj district=pointer(b.state,0x470);
    b.all.clear();b.people.clear();
    if(!valid(district))return;
    Obj keep_item=award_selected_item,keep_person=award_selected_person;
    {
        award_selected_person=nullptr;
        GameList list;list_init(list);
        award_warehouse_items(district,&list);
        for(Link *l=list_first(list);l;l=l->next) {
            Obj it=l->value;if(!valid(it) || award_item_id(it)>=awards::MaxItems)continue;
            ItemRow r{};r.item=it;r.name=wide_name(it+0x10,7);r.cat=category_of(it);
            r.trait=item_trait(it);if(r.trait)r.trait_name=item_trait_name(r.trait);
            r.effect=effect_text(it,r.trait,r.trait_name);r.effect_mid=effect_mid(it);
            r.value=it[0x45]>=1 && it[0x45]<=5?int(it[0x46]):int(it[0x48]);r.price=int(it[0x49]);   // 가치 (San14Library structs.md runtime +0x49)
            r.holder=award_stored(it)?nullptr:table(0x158,word(it,0x4A),6000);
            if(valid(r.holder))r.holder_name=person_name(r.holder);
            else {r.holder=nullptr;r.holder_name=L"세력창고";}   // ui1210-38 (user 「창고로만 나와? 세력창고로 나와야 눈에 더 띌거같은데」)
            b.all.push_back(r);
        }
        list_free(list);
    }
    {
        award_selected_item=valid(b.item)?b.item:nullptr;
        GameList list;list_init(list);
        award_recipients(district,&list);
        const unsigned holder=valid(b.item) && !award_stored(b.item)?word(b.item,0x4A):0u;
        std::vector<unsigned short> worn(6000,0);   // items worn per officer id (the warehouse's are not counted)
        for(Obj it:award_items())if(!award_stored(it) && word(it,0x4A)<6000)++worn[word(it,0x4A)];
        for(Link *l=list_first(list);l;l=l->next) {
            Obj p=l->value;if(!valid(p) || (holder && word(p,0x10)==holder))continue;
            PersonRow r{};r.p=p;r.name=person_name(p);r.worn=word(p,0x10)<6000?worn[word(p,0x10)]:0;r.loyal=int(p[0xE8]);
            r.loyal_text=loyalty_shown(p);r.loyal_dash=r.loyal_text.empty() || r.loyal_text[0]<L'0' || r.loyal_text[0]>L'9';
            r.keeps_loyalty=keeps_loyalty(p);
            for(unsigned i=0;i<5;++i)r.stat[i]=stat_of(p,i);
            judge(r,b.item);
            b.people.push_back(r);
        }
        list_free(list);
    }
    award_selected_item=keep_item;award_selected_person=keep_person;
    if(b.item && std::none_of(b.all.begin(),b.all.end(),[](const ItemRow &r){return r.item==b.item;}))b.item=nullptr;
    if(b.person && std::none_of(b.people.begin(),b.people.end(),[](const PersonRow &r){return r.p==b.person;}))b.person=nullptr;
}
bool numeric_i(int c) {return c==1 || c==2;}
bool numeric_p(int c) {return (c>=1 && c<=6);}
void sort_lists() {
    b.items.clear();
    for(const auto &r:b.all)if(!b.category || r.cat==b.category)b.items.push_back(r);
    std::stable_sort(b.items.begin(),b.items.end(),[](const ItemRow &x,const ItemRow &y) {
        const int c=b.sort_i;
        if(c==1)return x.value!=y.value?(b.asc_i?x.value<y.value:x.value>y.value):x.name<y.name;
        if(c==2)return x.price!=y.price?(b.asc_i?x.price<y.price:x.price>y.price):x.name<y.name;
        const std::wstring &l=c==3?x.holder_name:x.name,&r=c==3?y.holder_name:y.name;
        return b.asc_i?l<r:r<l;
    });
    std::stable_sort(b.people.begin(),b.people.end(),[](const PersonRow &x,const PersonRow &y) {
        const int c=b.sort_p;
        if(c>=1 && c<=5)return x.stat[c-1]!=y.stat[c-1]?(b.asc_p?x.stat[c-1]<y.stat[c-1]:x.stat[c-1]>y.stat[c-1]):x.name<y.name;
        if(c==6) {const int lx=x.loyal_dash?-1:x.loyal,ly=y.loyal_dash?-1:y.loyal;return lx!=ly?(b.asc_p?lx<ly:lx>ly):x.name<y.name;}   // 충성 (hidden value), 「－」 last
        return b.asc_p?x.name<y.name:y.name<x.name;
    });
}
int clamp_top(int top,size_t n) {return (std::max)(0,(std::min)(top,static_cast<int>(n)-kRows));}
void text(int node,const std::wstring &v) {layout_client::ui_node_text(b.pane,node,v.empty()?L" ":v.c_str());}
void cell(Obj row,int i,const std::wstring &v,bool chosen=false) {layout_client::ui_cell_text(row,i,v.empty()?L" ":v.c_str(),chosen?kInkChosen:kInk);}
// ui1210-30 (local515): a caption is a header tab shown chosen (dark red, gold words), a keyword a list-row bar; the words are the button's
// own, the text record under it stays blank, an empty one is hidden. Clicks on them change nothing (handle) and the next show re-marks them.
static bool deco_tab(int frame) {return frame==nChipICap || frame==nChipPCap || frame==nChipCost;}
void chip(int frame,int node,const std::wstring &v) {
    text(node,L"");
    Obj c=b.deco[frame-nChipICap];
    if(!c)return;
    layout_client::ui_text(c,v.empty()?L" ":v.c_str());
    layout_client::ui_select(c,deco_tab(frame)?1:0);
    layout_client::ui_show(c,v.empty()?0:1);
}
const PersonRow *selected_person() {for(const auto &r:b.people)if(r.p==b.person)return &r;return nullptr;}
const ItemRow *selected_item() {for(const auto &r:b.all)if(r.item==b.item)return &r;return nullptr;}
// Same refusal as award_manual; the ruler may take back his own worn item (award_ui_allowed).
bool pair_allowed(Obj person,Obj item) {return (!award_stored(item) && person==award_ruler(award_force_id(person))) || award_allowed(person,item);}
// The slim track and its thumb (one of kThumbs fixed thumb nodes is shown): no track when the list fits.
void thumb(int track,int first,int &shown,size_t n,int top) {
    const int want=n<=static_cast<size_t>(kRows)?-1:static_cast<int>((static_cast<long long>(top)*(kThumbs-1)+(static_cast<int>(n)-kRows)/2)/(static_cast<int>(n)-kRows));
    if(want==shown)return;
    layout_client::ui_node_visible(b.pane,track,want>=0?1:0);
    for(int k=0;k<kThumbs;++k)layout_client::ui_node_visible(b.pane,first+k,k==want?1:0);
    shown=want;
}
// Portrait (kind 10, art = person +0xA6, the square face of list_re's dummy_face) and the item picture (kind 0x11) of the trade column.
// ui1210-13 (local506): the item art number as the original item pane 79F720 (also 6EE3B0): +0x51, plus 0xC9 when +0x4F bit 0x10 is set.
// local504/505 read +0x53 (the 탐색 발견 path 6EE150 for another object): award_board_picture logged art 0 for every item.
// title1217-5 (user 「이미지도 나노바나나한테서왔어 이대로 해보자」): the user's picture behind the trade column. It has its own ornament where
// the ▼ line was, so the line shows only when the picture could not be loaded.
void background() {
    const int r=layout_client::ui_node_image(b.pane,nBack,0x11,kBackArt);
    layout_client::ui_node_visible(b.pane,nBack,r==0?1:0);
    for(int n:{nArrow,nDivL,nDivR})layout_client::ui_node_visible(b.pane,n,r==0?0:1);
    log_event("award_board_back",static_cast<unsigned>(kBackArt),static_cast<unsigned>(r));
}
void picture(int node,Obj &shown,Obj what,int kind) {
    if(b.pic_known && shown==what)return;
    shown=what;
    int art=-1;
    if(valid(what))art=kind==0x11?int(what[0x51])+((what[0x4F]&0x10)?0xC9:0):int(word(what,0xA6));
    const int r=art>=0?layout_client::ui_node_image(b.pane,node,kind,art):-1;
    layout_client::ui_node_visible(b.pane,node,r==0?1:0);
    log_event("award_board_picture",static_cast<unsigned>(node),static_cast<unsigned>(art),static_cast<unsigned>(r));
}
// ---- the trade column: what 수여 / 해제 would do with the current choice (ui1210-13, user 「명품 선택하지 않고 무장만 선택하거나 명품만
// 선택하면 수여가 아니라 해제가 떠서 착용하는 무장한테서 해제되고 (명품이 세력창고나 군주에 있으면 해제할수없음)」) ----
enum Act {ActNone,ActGive,ActRelease,ActReleaseAll};
Obj item_holder(Obj item) {Obj h=award_stored(item)?nullptr:table(0x158,word(item,0x4A),6000);return valid(h)?h:nullptr;}
// Items the officer wears (not the warehouse's): 「모두 해제」 returns all of them.
std::vector<Obj> worn_items(Obj p) {
    std::vector<Obj> out;if(!valid(p))return out;
    const unsigned id=word(p,0x10);
    for(Obj it:award_items())if(!award_stored(it) && word(it,0x4A)==id)out.push_back(it);
    return out;
}
// 해제 = the original recall: the force ruler receives the item and the warehouse keeps it (award_transfer's recall branch around 1F16B0,
// so the order cost and the loyalty change are the original's). Warehouse items and the ruler's own items cannot be released.
Obj release_ruler(Obj item) {
    Obj holder=item_holder(item);
    if(!holder || award_stored(item))return nullptr;
    Obj ruler=award_ruler(award_force_id(holder));
    if(!valid(ruler) || ruler==holder)return nullptr;
    return ruler;
}
int orders_of(Obj who) {   // the order pool 1F16B0 spends from: 230270(22E450(receiver)) +0x14
    Obj r=valid(who)?fn<Obj(__fastcall *)(Obj)>(GA(GA_230270))(fn<Obj(__fastcall *)(Obj)>(GA(GA_22E450))(who)):nullptr;
    return valid(r)?int(r[0x14]):0;
}
struct Plan {Act act=ActNone;Obj payer=nullptr;int one=0,cost=0,orders=0;bool ready=false;std::wstring why;std::vector<Obj> items;};
Plan plan(const ItemRow *it,const PersonRow *pr) {
    Plan p;
    p.act=it && pr?ActGive:it?ActRelease:pr?ActReleaseAll:ActNone;
    p.one=fn<int(__fastcall *)()>(GA(GA_6D5A60))();
    if(p.act==ActGive) {
        p.payer=pr->p;p.items.push_back(it->item);
        if(!pair_allowed(pr->p,it->item))p.why=L"활동 중 무장 제한";
    }
    else if(p.act==ActRelease) {
        p.payer=release_ruler(it->item);p.items.push_back(it->item);
        if(!p.payer)p.why=award_stored(it->item)?L"창고 명품":L"군주 명품";
    }
    else if(p.act==ActReleaseAll) {
        Obj ruler=award_ruler(award_force_id(pr->p));
        if(!valid(ruler) || ruler==pr->p)p.why=L"군주 명품";
        else {p.payer=ruler;p.items=worn_items(pr->p);if(p.items.empty())p.why=L"명품 없음";}
    }
    Obj district=pointer(b.state,0x470);
    Obj who=p.payer?p.payer:(valid(district)?award_ruler(district[0x10]):nullptr);   // nothing chosen: the ruler's pool (district+0x10 = force)
    p.orders=orders_of(who);
    p.cost=p.one*static_cast<int>(p.items.empty()?1:p.items.size());
    if(p.act!=ActNone && p.why.empty()) {
        if(p.one<0 || p.orders<p.one)p.why=L"명령서 부족";
        else p.ready=true;
    }
    return p;
}
void show() {
    b.top_i=clamp_top(b.top_i,b.items.size());b.top_p=clamp_top(b.top_p,b.people.size());
    for(int c=0;c<kCats;++c)layout_client::ui_select(b.cat[c],c==b.category?1:0);
    for(int c=0;c<kHeadI;++c) {
        layout_client::ui_text(b.head_i[c],(std::wstring(kHeadINames[c])+(c==b.sort_i?(b.asc_i?L" ▲":L" ▼"):L"")).c_str());
        layout_client::ui_select(b.head_i[c],c==b.sort_i?1:0);
    }
    const ItemRow *it=selected_item();const PersonRow *pr=selected_person();
    for(int c=0;c<kHeadP;++c) {
        layout_client::ui_text(b.head_p[c],(std::wstring(kHeadPNames[c])+(c==b.sort_p?(b.asc_p?L" ▲":L" ▼"):L"")).c_str());
        layout_client::ui_select(b.head_p[c],c==b.sort_p?1:0);
    }
    for(int r=0;r<kRows;++r) {   // title1217-6: empty rows are hidden (disabled they were black bars)
        const size_t i=static_cast<size_t>(b.top_i+r);const ItemRow *row=i<b.items.size()?&b.items[i]:nullptr;
        const bool on=row && row->item==b.item;
        layout_client::ui_show(b.row_i[r],row?1:0);layout_client::ui_enable(b.row_i[r],row?1:0);layout_client::ui_select(b.row_i[r],on?1:0);
        cell(b.row_i[r],0,row?row->name:L"",on);cell(b.row_i[r],1,row?row->effect:L"",on);
        cell(b.row_i[r],2,row?std::to_wstring(row->price):L"",on);cell(b.row_i[r],3,row?row->holder_name:L"",on);
    }
    const int raise=it && it->item[0x45]>=1 && it->item[0x45]<=5 && it->item[0x46]?int(it->item[0x45])-1:-1;   // the stat column that rises
    for(int r=0;r<kRows;++r) {
        const size_t i=static_cast<size_t>(b.top_p+r);const PersonRow *row=i<b.people.size()?&b.people[i]:nullptr;
        const bool on=row && row->p==b.person;
        layout_client::ui_show(b.row_p[r],row?1:0);layout_client::ui_enable(b.row_p[r],row?1:0);layout_client::ui_select(b.row_p[r],on?1:0);
        cell(b.row_p[r],0,row?row->name:L"",on);
        for(int k=0;k<5;++k)cell(b.row_p[r],1+k,!row?L"":k==raise?raised(row->stat[k]+row->gain,row->gain,on):std::to_wstring(row->stat[k]),on);
        cell(b.row_p[r],6,row?loyalty_text(*row,it,on):L"",on);
        cell(b.row_p[r],7,row && row->worn?std::to_wstring(row->worn):L"",on);
    }
    thumb(nTrackI,nThumbI0,b.thumb_i,b.items.size(),b.top_i);
    thumb(nTrackP,nThumbP0,b.thumb_p,b.people.size(),b.top_p);
    text(nListCap,(it?L"받을 무장 ":L"무장 ")+std::to_wstring(b.people.size())+L"명");
    const Plan p=plan(it,pr);
    // the item: picture, name, effect, who wears it
    std::wstring hold;
    if(it)hold=!it->holder?std::wstring(L"세력창고"):it->holder==award_ruler(award_force_id(it->holder))?L"군주 "+it->holder_name:it->holder_name+L" 착용";
    const bool trait=it && it->trait && !it->trait_name.empty();
    // 1안: with a trait the second bar is the trait and who holds the item moves to the caption tab (a release names the holder on the
    // officer side already); no new node (local519 choice: the caption tab holds 6 letters, a smaller text under the name had no font)
    chip(nChipICap,nICap,p.act==ActRelease?L"해제할 명품":trait?hold:L"명품");
    picture(nPic,b.pic_item,it?it->item:nullptr,0x11);
    text(nIName,it?it->name:std::wstring(L"명품 고르기"));
    chip(nChipIEff,nIEff,it?(it->effect_mid.empty() && !trait?std::wstring(L"-"):it->effect_mid):std::wstring());
    chip(nChipIHold,nIHold,trait?L"개성 "+it->trait_name:hold);
    // the officer: square portrait, name, what changes
    Obj face=nullptr;std::wstring pname=L"무장 고르기",chg,slot,side_note;
    const unsigned a=it?it->item[0x45]:0,v=it?it->item[0x46]:0;
    if(p.act==ActGive) {
        face=pr->p;pname=pr->name;
        if(a>=1 && a<=5 && v)chg=std::wstring(ability_name(a))+L" "+raised(pr->stat[a-1]+pr->gain,pr->gain);
        else chg=it->effect_mid;
        slot=pr->slot_item?pr->slot:award_mask(it->item)?std::wstring(L"칸 비었음"):std::wstring();
        // 1안: the trait he gains (2346A0 = whether a slot holds it, the editor's post / item traits included); the worn item of the same
        // slot then goes to the note line
        if(trait && !fn<unsigned long long(__fastcall *)(Obj,unsigned)>(GA(GA_2346A0))(pr->p,it->trait)) {
            if(pr->slot_item)side_note=L"같은 칸: "+pr->slot;
            slot=L"+"+it->trait_name;
        }
        if(chg.empty() && !slot.empty() && slot[0]==L'+') {chg=slot;slot=pr->slot_item?pr->slot:std::wstring();side_note.clear();}
    }
    else if(p.act==ActRelease) {
        face=it->holder;pname=it->holder?it->holder_name:std::wstring(L"세력창고");
        if(it->holder && a>=1 && a<=5 && v) {
            const int hold_stat=stat_of(it->holder,a-1);
            chg=std::wstring(ability_name(a))+L" "+raised(hold_stat-int(v),-int(v));
        }
        else chg=!it->effect_mid.empty()?it->effect_mid:trait?L"-"+it->trait_name:std::wstring();
        slot=p.payer?std::wstring(L"→ 세력창고"):std::wstring();
    }
    else if(p.act==ActReleaseAll) {
        face=pr->p;pname=pr->name;
        if(!p.items.empty()) {
            chg=L"명품 "+std::to_wstring(p.items.size())+L"개";
            slot=wide_name(p.items[0]+0x10,7)+(p.items.size()>1?L" 외 "+std::to_wstring(p.items.size()-1):std::wstring());
        }
    }
    chip(nChipPCap,nPCap,p.act==ActRelease || p.act==ActReleaseAll?L"해제할 무장":L"받을 무장");
    picture(nTaker,b.pic_taker,face,10);
    b.pic_known=true;
    text(nPName,pname);
    chip(nChipPChg,nPChg,chg);
    chip(nChipPSlot,nPSlot,slot);
    chip(nChipCost,nCost,p.act==ActNone?std::wstring():L"명령서 "+std::to_wstring(p.cost)+L"장");
    text(nOrders,L"남은 명령서 "+std::to_wstring(p.orders)+L"장");
    text(nNote,!b.note.empty()?b.note:!p.why.empty()?p.why:side_note);
    const int label=p.act==ActRelease?1:p.act==ActReleaseAll?2:0;
    if(label!=b.go_label){b.go_label=label;layout_client::ui_text(b.go,label==1?L"해제":label==2?L"모두 해제":L"수여");}
    layout_client::ui_enable(b.go,p.ready?1:0);
}
// ---- the wheel (game window thread): counted here, applied on the item screen frame ----
// ui1210-28 (local513, user 「휠뿐만 아니라 마우스로 클릭잡아서 움직이게해도 해줘」): a left press on a track (or its thumb) grabs it; moving
// the mouse sets the list top from the thumb centre's place on the track until the button is released. Track geometry = BOARD_PRESETS
// track_i / track_p (x + 4 right of the rows, 12 wide, the rows' height), with 10 px of grip on each side.
const int kTrackH=kRows*52-4,kThumbH=80,kTrackIX=kX+28+684+4,kTrackPX=kX+1124+712+4;
static int track_at(int x,int y) {
    if(y<kListTop-10 || y>kListTop+kTrackH+10)return 0;
    if(x>=kTrackIX-10 && x<kTrackIX+22)return 1;
    if(x>=kTrackPX-10 && x<kTrackPX+22)return 2;
    return 0;
}
static LONG track_pos(int y) {   // 1..10001: the thumb centre's fraction of the track, +1 (0 = nothing pending)
    const int span=kTrackH-kThumbH;int v=(y-kListTop-kThumbH/2)*10000/span;
    return (std::max)(0,(std::min)(10000,v))+1;
}
static int __cdecl window_proc(void *window,unsigned message,uintptr_t wparam,intptr_t lparam,void *) {
    if(InterlockedCompareExchange(&visible,0,0)==0){InterlockedExchange(&drag_list,0);return 0;}
    if(message!=WM_MOUSEWHEEL && message!=WM_LBUTTONDOWN && message!=WM_MOUSEMOVE && message!=WM_LBUTTONUP)return 0;
    if(message!=WM_MOUSEWHEEL && message!=WM_LBUTTONDOWN && InterlockedCompareExchange(&drag_list,0,0)==0)return 0;
    POINT pt{static_cast<short>(LOWORD(static_cast<DWORD>(lparam))),static_cast<short>(HIWORD(static_cast<DWORD>(lparam)))};
    HWND hwnd=static_cast<HWND>(window);RECT client{};
    if(message!=WM_MOUSEWHEEL) {   // client coordinates already
        if(!hwnd || !GetClientRect(hwnd,&client) || client.bottom<=0)return 0;
        const double sc=client.bottom/1080.0,ox=(client.right-1920.0*sc)/2.0;
        const int x=static_cast<int>((pt.x-ox)/sc),y=static_cast<int>(pt.y/sc);
        if(message==WM_LBUTTONDOWN) {
            const int t=track_at(x,y);if(!t)return 0;
            InterlockedExchange(&drag_list,t);InterlockedExchange(&drag_pos,track_pos(y));
            return 1;   // the press belongs to the track
        }
        if(message==WM_MOUSEMOVE){InterlockedExchange(&drag_pos,track_pos(y));return 0;}
        InterlockedExchange(&drag_list,0);return 1;   // WM_LBUTTONUP ends the grab
    }
    if(!hwnd || !ScreenToClient(hwnd,&pt) || !GetClientRect(hwnd,&client) || client.bottom<=0)return 1;
    const double sc=client.bottom/1080.0,ox=(client.right-1920.0*sc)/2.0;
    const int x=static_cast<int>((pt.x-ox)/sc),y=static_cast<int>(pt.y/sc);
    const int step=GET_WHEEL_DELTA_WPARAM(static_cast<WPARAM>(wparam))>0?-2:2;
    if(y>=kListTop && y<kListBottom && x>=kItemLeft && x<kItemRight)InterlockedExchangeAdd(&wheel_i,step);
    else if(y>=kListTop && y<kListBottom && x>=kPersonLeft && x<kPersonRight)InterlockedExchangeAdd(&wheel_p,step);
    return 1;   // no map zoom under the window
}
void subscribe() {   // once, when the board is built (UI_ADD_GUIDE 7.2: the input gate opens with the window, not after a click)
    const San14LayoutApiV1 *api=layout_client::get();
    if(!api || InterlockedCompareExchange(&subscribed,0,0))return;
    if(api->wndproc_subscribe(&window_proc,nullptr)<0)return;
    InterlockedExchange(&subscribed,1);
    // The process's foreground top-level window (the game has one). If the overlay already bound the swap chain's window the bind is
    // refused and the subscription stays on that window (officer_filter::ready, same way).
    HWND hwnd=nullptr,fg=GetForegroundWindow();DWORD pid=0;
    if(fg)GetWindowThreadProcessId(fg,&pid);
    if(fg && pid==GetCurrentProcessId())hwnd=GetAncestor(fg,GA_ROOT);
    const int bound=hwnd?api->wndproc_bind(hwnd):-1;
    log_event("award_board_input",bound<0?0u:1u,static_cast<unsigned>(bound),0);
}
void hold(bool on) {   // the wheel gate (window messages) and the DirectInput wheel (map zoom, as the 위임 window): on while the board is up,
    InterlockedExchange(&visible,on?1:0);   // off on every way out (leave, screen change, no owner, rebuild)
    if(b.held==on)return;
    b.held=on;
#ifdef AWARD_BOARD_WHEEL_HOLD
    briefing_overlay::hold_input_mode(on?2:0);   // 2 = wheel only; the board's clicks stay with the game
#endif
}
bool build() {
    unsigned why=0,made=0,cells=0;
    Obj p=static_cast<Obj>(layout_client::ui_sublayout(nullptr,kName,static_cast<float>(kX),static_cast<float>(kY)));
    if(!p)why=3;
    else if(dword(p+0x130,0x10)!=static_cast<unsigned>(nNodes)){why=4;layout_client::ui_show(p,0);}   // the bank lacks our body
    else {
        b.pane=p;
        auto make=[&](int node,int code,int style,int kind)->Obj {
            Obj c=static_cast<Obj>(layout_client::ui_button(p,node,style,kind));
            if(c){layout_client::ui_click(c,&clicked,reinterpret_cast<void *>(static_cast<intptr_t>(code)));++made;}
            return c;
        };
        for(int c=0;c<kCats;++c){b.cat[c]=make(nCat0+c,cCat0+c,seg_style(c,kCats),1);if(b.cat[c])layout_client::ui_text(b.cat[c],kCatNames[c]);}
        for(int c=0;c<kHeadI;++c)b.head_i[c]=make(nHeadI0+c,cHeadI0+c,seg_style(c,kHeadI),1);
        for(int c=0;c<kHeadP;++c)b.head_p[c]=make(nHeadP0+c,cHeadP0+c,seg_style(c,kHeadP),1);
        for(int r=0;r<kRows;++r) {   // one radio per row (one unit), its column texts made inside it
            b.row_i[r]=make(nRowI0+r,cRowI0+r,0x13,1);
            b.row_p[r]=make(nRowP0+r,cRowP0+r,0x13,1);
            if(b.row_i[r]){layout_client::ui_text(b.row_i[r],L" ");if(layout_client::ui_cells(b.row_i[r],kCellI,kCellsI)==kCellsI)++cells;}
            if(b.row_p[r]){layout_client::ui_text(b.row_p[r],L" ");if(layout_client::ui_cells(b.row_p[r],kCellP,kCellsP)==kCellsP)++cells;}
        }
        for(int k=0;k<kDeco;++k)b.deco[k]=make(nChipICap+k,cDeco0+k,0x13,1);
        b.go=make(nGo,cGo,3,0);b.close=make(nClose,cClose,3,0);
        if(b.go)layout_client::ui_text(b.go,L"수여");
        if(b.close)layout_client::ui_text(b.close,L"닫기");
        text(nTitle,L"명품 수여");
        text(nArrow,L"▼");
        for(int n:{nBack,nPic,nTaker,nTrackI,nTrackP})layout_client::ui_node_visible(p,n,0);
        for(int k=0;k<kThumbs;++k){layout_client::ui_node_visible(p,nThumbI0+k,0);layout_client::ui_node_visible(p,nThumbP0+k,0);}
        if(layout_client::ui_activate(p)<0)why=5;
        else if(made!=static_cast<unsigned>(kCats+kHeadI+kHeadP+2*kRows+kDeco+2))why=6;
        else if(cells!=static_cast<unsigned>(2*kRows))why=7;   // rows without their texts: the original window instead
    }
    if(why)fail_note::add("award_board","why=%u made=%u cells=%u",why,made,cells);
    log_event("award_board_build",why,made|(cells<<16),p?dword(p,0x40):0u);
    if(why){if(p)layout_client::ui_show(p,0);return false;}
    b.built=true;b.cells=true;
    subscribe();
    return true;
}
void open() {
    if(!b.built && !build()){b.broken=true;log_event("award_board_broken");layout_client::ui_show(b.layout,1);return;}
    layout_client::ui_show(b.layout,0);
    layout_client::ui_show(b.pane,1);
    b.open=true;b.item=b.person=nullptr;b.note.clear();b.top_i=b.top_p=0;b.pic_known=false;
    InterlockedExchange(&wheel_i,0);InterlockedExchange(&wheel_p,0);
    hold(true);background();
    read_lists();sort_lists();show();
    log_event("award_board_open",static_cast<unsigned>(b.all.size()),static_cast<unsigned>(b.people.size()));
}
// 수여 does what 6CF900 does without its message (award_manual's refusal rule, the order check, 1F16B0 through award_transfer); 해제 /
// 모두 해제 give the item(s) back to the ruler the same way (the recall branch puts them in the warehouse). The window stays open.
void act() {
    const ItemRow *it=selected_item();const PersonRow *pr=selected_person();
    const Plan p=plan(it,pr);
    if(!p.ready){b.note=p.why;return;}
    if(p.act==ActGive) {
        Obj item=it->item,person=pr->p;
        Obj pair[]={person,item};
        const int ok=award_transfer(pair);   // the 1F16B0 hook: warehouse rule, loyalty, owner and orders by the original
        log_event("award_board_given",word(person,0x10),award_item_id(item),ok?1u:0u);
        b.note=ok?std::wstring(L"수여 완료"):std::wstring(L"수여 못 함");
        if(ok){b.item=nullptr;b.person=nullptr;}
    }
    else {
        unsigned done=0;
        for(Obj item:p.items) {
            if(orders_of(p.payer)<p.one)break;
            Obj ruler=release_ruler(item);if(!ruler)continue;
            const unsigned holder=word(item,0x4A);
            Obj pair[]={ruler,item};
            const int ok=award_transfer(pair);
            log_event("award_board_unequipped",holder,award_item_id(item),(ok?1u:0u)|(p.act==ActReleaseAll?2u:0u));
            if(ok)++done;
        }
        b.note=done?L"해제 "+std::to_wstring(done)+L"개":std::wstring(L"해제 못 함");
        if(done){b.item=nullptr;b.person=nullptr;}
    }
    read_lists();sort_lists();
}
// Header tab: a new column sorts numbers high first and names in text order; the same tab again reverses it.
void head(int &sort,bool &asc,int c,bool numeric) {
    if(sort==c)asc=!asc;
    else {sort=c;asc=!numeric;}
}
void handle(int code) {
    if(code>=cDeco0 && code<cDeco0+kDeco)return;   // ui1210-30: tabs and bars only show words
    b.note.clear();
    if(code==cGo){act();return;}
    if(code==cClose) {   // the original footer back button; the leave hook releases the board
        if(Obj footer=pointer(b.layout,0x1B8))fn<void(__fastcall *)(Obj,int)>(GA(GA_8592D0))(footer,4);
        log_event("award_board_close",0);
        return;
    }
    if(code>=cCat0 && code<cCat0+kCats){b.category=code-cCat0;b.top_i=0;sort_lists();return;}
    if(code>=cHeadI0 && code<cHeadI0+kHeadI){head(b.sort_i,b.asc_i,code-cHeadI0,numeric_i(code-cHeadI0));b.top_i=0;sort_lists();return;}
    if(code>=cHeadP0 && code<cHeadP0+kHeadP){head(b.sort_p,b.asc_p,code-cHeadP0,numeric_p(code-cHeadP0));b.top_p=0;sort_lists();return;}
    if(code>=cRowI0 && code<cRowI0+kRows) {
        const size_t i=static_cast<size_t>(b.top_i+(code-cRowI0));
        if(i<b.items.size()) {
            b.item=b.items[i].item==b.item?nullptr:b.items[i].item;
            // ui1210-23 (local509, user 「통솔 정렬 무력정렬해서 무장 선택했는데 명품선택하고 수여인가 누르면 오름으로 포커스 바뀌는거 은근 불편하다
            // 그냥 그대로 놔두지」): the officer sort the player chose stays (mockup v1 switched it to 오름 here).
            read_lists();sort_lists();
        }
        return;
    }
    if(code>=cRowP0 && code<cRowP0+kRows) {
        const size_t i=static_cast<size_t>(b.top_p+(code-cRowP0));
        if(i<b.people.size())b.person=b.people[i].p==b.person?nullptr:b.people[i].p;
    }
}
void attach(Obj state) {
    Obj layout=pointer(state,0x478);
    if(state!=b.state || layout!=b.layout) {
        if(b.state && b.state!=state)log_event("award_board_stale",b.open?1u:0u);
        hold(false);
        b=Board();b.state=state;b.layout=layout;pending_count=0;
    }
}
// Item screen enter (72D430 makes and activates the original window): user 2026-12-09 「명품 누르면 처음에 원작 명품창이 한번 뜨는건
// 왜그러는거야」. The board opens here, before the first frame is drawn, so the original window is never seen.
long long __fastcall enter(Obj state,Obj a,Obj c,Obj d) {
    const long long r=next_pick(next_enter,GA(GA_72D430))(state,a,c,d);
    if(mod_features.awards && pointer(state,0x478)) {
        attach(state);
        layout_client::UiScope scope("award_board");
        if(scope.ok && !b.broken && !b.built){open();log_event("award_board_enter_open",b.open?1u:0u);}
    }
    return r;
}
// Called by award_ui every frame of the item screen, before the original update (736FB0 mode 0 only watches the cancel input and presses the
// same footer back button; modes 1-3 start from the hidden layout's buttons, so the original update needs no skip).
void tick(Obj state) {
    if(!mod_features.awards)return;
    attach(state);
    if(!b.layout || b.broken)return;
    if(!b.open && (dword(b.layout,0x180)!=0 || b.built))return;   // fallback: opens on the first idle frame when the enter hook is absent
    layout_client::UiScope scope("award_board");
    if(!scope.ok) {   // report1220-11: our hooks lost the screen while the board was up: the original window comes back (876580, as Layout calls it)
        b.broken=true;hold(false);
        if(b.open) {
            b.open=false;
            if(b.pane)fn<void(__fastcall *)(Obj,int)>(GA(GA_876580))(b.pane,0);
            fn<void(__fastcall *)(Obj,int)>(GA(GA_876580))(b.layout,1);
        }
        fail_note::add("award_board","no_scope");
        log_event("award_board_no_owner");return;
    }
    if(!b.open){open();return;}
    bool dirty=false;
    if(pending_count) {
        int nodes[16];const unsigned cnt=pending_count;memcpy(nodes,pending,sizeof(int)*cnt);pending_count=0;
        for(unsigned i=0;i<cnt && b.open;++i)handle(nodes[i]);
        dirty=true;
    }
    const LONG wi=InterlockedExchange(&wheel_i,0),wp=InterlockedExchange(&wheel_p,0);
    if(wi){b.top_i=clamp_top(b.top_i+wi,b.items.size());dirty=true;}
    if(wp){b.top_p=clamp_top(b.top_p+wp,b.people.size());dirty=true;}
    if(const LONG dl=InterlockedCompareExchange(&drag_list,0,0)) {   // ui1210-28: the grabbed track
        const LONG dp=InterlockedExchange(&drag_pos,0);
        const size_t n=dl==1?b.items.size():b.people.size();
        if(dp && n>static_cast<size_t>(kRows)) {
            const int top=clamp_top(static_cast<int>(((dp-1)*static_cast<long long>(n-kRows)+5000)/10000),n);
            int &cur=dl==1?b.top_i:b.top_p;
            if(top!=cur){cur=top;dirty=true;}
        }
    }
    if(dirty && b.open)show();
    // ui1210-3: bars clicked earlier kept the hover light after the mouse left (Layout ui_hover_reset, original leave 873230)
    Obj lit[kCats+kHeadI+kHeadP+2*kRows+kDeco+2];int n=0;
    for(Obj o:b.deco)lit[n++]=o;
    for(Obj o:b.cat)lit[n++]=o;
    for(Obj o:b.head_i)lit[n++]=o;
    for(Obj o:b.head_p)lit[n++]=o;
    for(Obj o:b.row_i)lit[n++]=o;
    for(Obj o:b.row_p)lit[n++]=o;
    lit[n++]=b.go;lit[n++]=b.close;
    layout_client::ui_hover_reset(reinterpret_cast<void *const *>(lit),n);
}
// Item screen leave (721B50): the board pane goes with the original destroy sequence while its parent still exists.
void __fastcall leave(Obj state,Obj next) {
    if(b.state==state && b.built) {
        layout_client::UiScope scope("award_board");
        const int released=scope.ok?layout_client::ui_release("award_board",next):-1;
        log_event("award_board_released",static_cast<unsigned>(released));
    }
    if(b.state==state){hold(false);b=Board();pending_count=0;}
    next_pick(next_leave,GA(GA_721B50))(state,next);
}
bool install() {
    const bool left=layout_client::vt(GA(GA_1447278),reinterpret_cast<void *>(&leave),reinterpret_cast<void **>(&next_leave))>0;
    const bool entered=left && layout_client::vt(GA(GA_1447270),reinterpret_cast<void *>(&enter),reinterpret_cast<void **>(&next_enter))>0;
    if(left && !entered)log_event("award_board_enter_rejected");   // the board still opens on the first idle frame
    return left;
}
}   // namespace award_board
static void __fastcall award_ui(Obj state) { COST_SCOPE("awards_award_ui");
    if(!enabled) {original_award_ui(state);return;}
    award_board::tick(state);   // ui1209-103: one-screen distribution board on top of the idle item screen
    award_synchronize();Obj layout=pointer(state,0x478),item=layout?pointer(layout,0x188):nullptr;
    Obj person=layout?pointer(layout,0x190):nullptr;unsigned mode=layout?dword(layout,0x180):0;
    Obj previous=award_selected_item,previous_person=award_selected_person;
    award_selected_item=valid(item)?item:nullptr;award_selected_person=valid(person)?person:nullptr;
    uint16_t owner=valid(item)?word(item,0x4A):0;
    bool stored=valid(item) && award_stored(item);
    // The original selector removes Item.owner. A stored item has no equipped
    // owner, allowing the ruler to receive one item per slot as well.
    Obj owner_person=table(0x158,owner,6000),owner_ruler=award_ruler(award_force_id(owner_person));
    bool clear_owner=mode==1 && valid(item) && (stored || (valid(owner_ruler) && owner_person==owner_ruler));
    if(clear_owner)*reinterpret_cast<uint16_t *>(item+0x4A)=0;
    original_award_ui(state);
    if(clear_owner && word(item,0x4A)==0)*reinterpret_cast<uint16_t *>(item+0x4A)=owner;
    Obj selected=layout?pointer(layout,0x188):nullptr;
    if(mode==2 && valid(person) && !pointer(layout,0x190) && valid(selected) && award_stored(selected) && person==award_ruler(award_force_id(person))) {
        *reinterpret_cast<Obj *>(layout+0x190)=person;
        fn<void(__fastcall *)(Obj)>(GA(GA_7A0100))(layout);
    }
    award_selected_item=previous;award_selected_person=previous_person;
}
static int __fastcall award_manual(Obj state) { COST_SCOPE("award_manual");
    if(enabled) {
        Obj layout=pointer(state,0x478),item=layout?pointer(layout,0x188):nullptr,person=layout?pointer(layout,0x190):nullptr;
        if(valid(item) && valid(person) && (award_stored(item) || person!=award_ruler(award_force_id(person))) && !award_allowed(person,item)) {
#ifndef NO_RUNTIME_LOG
            log_event("award_item_refused",word(person,0x10),award_item_id(item),award_busy_bits(person));
#endif
            native_ui::officer_notice(word(person,0x10),L"활동 중에는 능력치가 더 높은 명품만 수여할 수 있습니다.");return 0;
        }
    }
    return original_award_manual(state);
}
static void __fastcall award_post_people(Obj force,GameList *out) { COST_SCOPE("award_post_people");
    original_post_people(force,out);if(!enabled || !out || !valid(force))return;
    // Resolve identity by table equality; no assumption about Force+10 (ruler).
    unsigned forceid=0;for(unsigned f=1;f<=51;++f)if(table(0xDF30,f,51)==force)forceid=f;
    if(!forceid)return;
    AwardMembers members(*out);   // local315 (O07)
    for(unsigned id=1;id<=6000;++id) {
        Obj p=table(0x158,id,6000);if(!award_serving(p,forceid) || p[0xE6]==1 || p[0xE6]==6 || p[0x1BC]==1 || award_never_listed(p))continue;
        if(!members.contains(*out,p))members.add(*out,p);
    }
}
static unsigned award_post_capacity(unsigned id) { COST_SCOPE("awards:award_post_capacity");
    Obj post=table(0x784F8,id,255);if(!valid(post))return 0;
    Obj begin=pointer(post,0x40),end=pointer(post,0x48);
    if(!begin || reinterpret_cast<uintptr_t>(end)-reinterpret_cast<uintptr_t>(begin)!=20)return word(post,0x34);
    // Serializer 23F380 encodes the plain +34 value into this vector using
    // vtable+50. Decode its first word with +58, as +48 decodes the attributes.
    auto get=*reinterpret_cast<uint16_t(__fastcall **)(Obj,uint16_t,unsigned,unsigned)>(pointer(post,0)+0x58);
    return get(post,word(begin,0),13,id);
}
static Obj __fastcall award_post_picker(Obj state) { COST_SCOPE("award_post_picker");
    if(!enabled || !state)return original_post_picker(state);
    Obj layout=pointer(state,0x4C0),post=layout?pointer(layout,0x1B8):nullptr;
    if(!valid(post))return original_post_picker(state);
    unsigned id=fn<unsigned(__fastcall *)(Obj)>(GA(GA_22FA10))(post);
    Obj occupant=fn<Obj(__fastcall *)(Obj)>(GA(GA_6DE3D0))(post),force=pointer(state,0x470);
    // 74B120 copies +498 into modal config+38 (disabled rows), independently
    // of the initial command/AI candidate list handled by 1EDB40.
    auto &blocked=*reinterpret_cast<GameList *>(state+0x498);
    GameList saved=blocked;list_init(blocked);
#ifndef NO_RUNTIME_LOG
    unsigned greyed_logged=0;
#endif
    for(Link *l=list_first(saved);l;l=l->next) {
        Obj p=l->value;
        bool allow=valid(p) && award_serving(p,award_force_id(p)) &&
            table(0xDF30,award_force_id(p),51)==force && p[0xE6]!=1 && p[0xE6]!=6 && p[0x1BC]!=1 &&
            award_active(p) && awards::may_post(true,award_deployed(p),id,award_post_capacity(id),award_post_capacity(p[0xE7]),mod_features.awards_v16) &&
            (!valid(occupant) || occupant==p || !award_deployed(occupant));
        if(!allow)list_add(blocked,p);
#ifndef NO_RUNTIME_LOG
        // Rows the original greyed and we leave greyed: officer, post, why (award_busy_bits; 64 = a deployed occupant).
        if(!allow && valid(p) && greyed_logged<40) {
            ++greyed_logged;
            log_event("award_post_greyed",word(p,0x10),id,award_busy_bits(p)|(valid(occupant) && occupant!=p && award_deployed(occupant)?64u:0u));
        }
#endif
    }
    Obj result=original_post_picker(state);
    list_free(blocked);blocked=saved;return result;
}
static int __fastcall award_post_select(Obj state,Obj person,Obj post) { COST_SCOPE("award_post_select");
    if(enabled && valid(person) && valid(post)) {
        unsigned id=fn<unsigned(__fastcall *)(Obj)>(GA(GA_22FA10))(post);
        Obj occupant=fn<Obj(__fastcall *)(Obj)>(GA(GA_6DE3D0))(post);
        if(!awards::may_post(award_active(person),award_deployed(person),id,award_post_capacity(id),award_post_capacity(person[0xE7]),mod_features.awards_v16) ||
            (valid(occupant) && occupant!=person && award_deployed(occupant))) {
#ifndef NO_RUNTIME_LOG
            log_event("award_post_refused",word(person,0x10),id,award_busy_bits(person)|(valid(occupant) && occupant!=person && award_deployed(occupant)?64u:0u));
#endif
            native_ui::officer_notice(word(person,0x10),L"활동 중에는 지휘병사가 같거나 늘어나는 관직만 부여할 수 있습니다.");return 0;
        }
    }
    return original_post_select(state,person,post);
}
static void award_collect_post_tree(Obj node,Obj head,unsigned &count,std::vector<Obj> &nodes) { COST_SCOPE("awards:award_collect_post_tree");
    if(!node || node==head || node[0x19] || ++count>6000)return;
    award_collect_post_tree(pointer(node,0),head,count,nodes);
    if(valid(pointer(node,0x20)) && dword(node,0x28)<=255)nodes.push_back(node);
    award_collect_post_tree(pointer(node,0x10),head,count,nodes);
}
// An officer in the field keeps a post that would shrink his army, and then so does everyone the batch gave a kept post to
// (awards::settle_posts): one post, one officer.
static void award_guard_posts(Obj map) { COST_SCOPE("awards:award_guard_posts");
    Obj head=pointer(map,8);if(!head)return;
    unsigned count=0;std::vector<Obj> nodes;award_collect_post_tree(pointer(head,8),head,count,nodes);
    if(nodes.empty())return;
    const unsigned force=award_force_id(pointer(nodes[0],0x20));
    std::vector<awards::PostMove> moves(nodes.size());
    for(size_t i=0;i<nodes.size();++i) {
        Obj p=pointer(nodes[i],0x20);awards::PostMove &m=moves[i];m.now=p[0xE7];m.next=dword(nodes[i],0x28);
        m.held=!awards::may_post(award_active(p),award_deployed(p),m.next,award_post_capacity(m.next),award_post_capacity(m.now),mod_features.awards_v16);
    }
    bool outside[256]={};
    for(unsigned id=1;id<=6000;++id) {
        Obj p=table(0x158,id,6000);if(!award_serving(p,force) || p[0xE7]==73)continue;
        bool in_batch=false;for(Obj n:nodes)if(pointer(n,0x20)==p) {in_batch=true;break;}
        if(!in_batch)outside[p[0xE7]]=true;
    }
    awards::settle_posts(moves,[&outside](unsigned post) {return post<256 && outside[post];});
    for(size_t i=0;i<nodes.size();++i) {
        const unsigned asked=dword(nodes[i],0x28);if(asked==moves[i].next)continue;
        *reinterpret_cast<unsigned *>(nodes[i]+0x28)=moves[i].next;
#ifndef NO_RUNTIME_LOG
        Obj p=pointer(nodes[i],0x20);
        log_event("active_post_reduction_blocked",word(p,0x10),asked,moves[i].next);
        log_event("award_post_busy",word(p,0x10),asked,award_busy_bits(p));   // 0 = not busy: the asked post stays with its holder
#endif
    }
}
// Posts that hired officers of a computer force got before report1224-1: the original never lists them (1EEEF0) and never gives a held
// post away (1EFAE0), so such a post would stay with them. They are planned to post 73 (none) the way 1EE5A0 plans it, 1F5720(map,
// officer, post 73), and 1F2B10 writes it; the free post goes to a regular officer at the next batch. One in the field keeps his until he is back.
// After award_guard_posts: that guard counts a hired officer as busy.
static void award_release_hired_posts(Obj map) { COST_SCOPE("awards:award_release_hired_posts");
    Obj head=pointer(map,8);if(!head)return;
    unsigned count=0;std::vector<Obj> nodes;award_collect_post_tree(pointer(head,8),head,count,nodes);
    if(nodes.empty())return;
    const unsigned force=award_force_id(pointer(nodes[0],0x20));Obj f=table(0xDF30,force,51),none=table(0x784F8,73,255);
    if(!force || force>51 || !valid(f) || injury_player_force(f) || !valid(none))return;
    static const unsigned char plan_bytes[]={0x48,0x89,0x74,0x24,0x18};
    if(ga::mcmp(image,GA_1F5720,0,plan_bytes,sizeof(plan_bytes)))return;
    for(unsigned id=1;id<=6000;++id) {
        Obj p=table(0x158,id,6000);
        if(!award_serving(p,force) || !award_hired(p) || p[0xE7]==73 || award_deployed(p))continue;
        log_event("hired_post_released",word(p,0x10),p[0xE7],force);
        fn<PostPlan>(GA(GA_1F5720))(map,p,none);
    }
}
static void __fastcall award_post_batch(Obj map) { COST_SCOPE("award_post_batch");
    if(enabled && map) {award_guard_posts(map);award_release_hired_posts(map);}
    original_post_batch(map);
}
static uint64_t __fastcall award_native_ai_command(Obj node,Obj context,Obj subject) { COST_SCOPE("award_native_ai_command");
    if(enabled) {Obj item=personnel_context_object(node,context,0x3C);if(valid(item) && award_mask(item))return 2;}
    return fn<Execute>(GA(GA_54250))(node,context,subject);
}
// Computer forces hand retreat-certain horses (item ids 1..10) to this list
// first, per force and day (user 2026-11-09). Ids are checked through
// award_serving; the order here is the user's priority.
static const uint16_t award_horse_ids[]={596,987,769,902,440,271,379,607,663,114,189,518,442,601,371,586};
static bool award_horse_item(unsigned id) {return id>=1 && id<=10;}
static bool award_horse_priority_has(const std::vector<uint16_t> &ids,unsigned id) { COST_SCOPE("awards:award_horse_priority_has");
    for(uint16_t v:ids)if(v==id)return true;
    return false;
}
static std::vector<uint16_t> award_horse_priority(unsigned force) { COST_SCOPE("awards:award_horse_priority");
    std::vector<uint16_t> ids;Obj f=table(0xDF30,force,51);if(!valid(f))return ids;
    auto add=[&ids,force](unsigned id) {
        if(!id)return;
        Obj p=table(0x158,id,6000);
        if(award_serving(p,force) && !award_horse_priority_has(ids,id))ids.push_back(static_cast<uint16_t>(id));
    };
    add(word(f,0x10));add(word(f,0x52));
    for(uint16_t id:award_horse_ids)add(id);
    return ids;
}
static bool award_horse_held(Obj person,const std::vector<Obj> &items) { COST_SCOPE("awards:award_horse_held");
    unsigned id=word(person,0x10);
    for(Obj item:items)
        if(award_horse_item(award_item_id(item)) && !award_stored(item) && word(item,0x4A)==id)return true;
    return false;
}
static void award_horse_select(unsigned force,const std::vector<Obj> &items,const std::vector<uint16_t> &priority) { COST_SCOPE("awards:award_horse_select");
    for(unsigned round=0;round<priority.size();++round) {
        std::vector<awards::HorsePerson> people;
        std::vector<awards::HorseItem> horses;
        for(uint16_t id:priority) {
            Obj p=table(0x158,id,6000);
            people.push_back({id,award_horse_held(p,items),award_active(p)});
        }
        for(Obj item:items) {
            unsigned iid=award_item_id(item);if(!award_horse_item(iid))continue;
            unsigned owner=word(item,0x4A);bool stored=award_stored(item);Obj holder=table(0x158,owner,6000);
            if(!stored && !award_serving(holder,force))continue;
            if(stored && award_force_id(holder)!=force)continue;
            horses.push_back({static_cast<uint16_t>(iid),static_cast<uint16_t>(owner),stored,
                !stored && award_active(holder),award_horse_priority_has(priority,owner)});
        }
        awards::HorsePick pick=awards::horse_pick(people,horses);if(!pick.found)return;
        Obj person=table(0x158,pick.recipient,6000),item=nullptr;
        for(Obj candidate:items)if(award_item_id(candidate)==pick.item) {item=candidate;break;}
        if(!valid(person) || !valid(item))return;
        unsigned from=pick.source==2?word(item,0x4A):0;
        // Source B leaves a serving officer's equipment; put it in this force's
        // warehouse (mod-side, no native call) before the normal transfer.
        if(pick.source==2)award_put_storage(item,force);
        Obj resources=fn<Obj(__fastcall *)(Obj)>(GA(GA_230270))(fn<Obj(__fastcall *)(Obj)>(GA(GA_22E450))(person));
        int cost=fn<int(__fastcall *)()>(GA(GA_6D5A60))();
        if(!valid(resources) || cost<0)return;
        unsigned char before=resources[0x14];
        if(before<cost)resources[0x14]=static_cast<unsigned char>(cost>200?200:cost);
        Obj pair[]={person,item};++award_ai_transfer;int success=award_transfer(pair);--award_ai_transfer;
        resources[0x14]=before;
        if(!success) {
            if(pick.source==2) {
                unsigned id=award_item_id(item);
                *reinterpret_cast<uint16_t *>(item+0x4A)=static_cast<uint16_t>(from);
                award_storage[id]=0;award_observed[id]=static_cast<uint16_t>(from);
            }
            return;
        }
        log_event("award_horse_priority",word(person,0x10),pick.item|(pick.source<<8),from);
    }
}
static void award_ai_city(Obj city) {
    COST_SCOPE("award_ai_city");
    NativePhase phase("ai_award_distribution");
    award_synchronize();if(!valid(city))return;
    // 2026-12-07: with the warehouse off its hooks are not installed; the transfer calls the native 1F16B0 directly.
    if(!original_award_transfer)original_award_transfer=reinterpret_cast<AwardTransfer>(image+GA(GA_1F16B0));
    Obj district=(*reinterpret_cast<Obj(__fastcall **)(Obj)>(pointer(city,0)+0x80))(city);
    if(!automated_domestic_district(district))return;
    unsigned force=valid(district)?district[0x10]:0;if(!force || force>51)return;
    // local17 awards_v16 (user 2026-11-09): computer forces receive their awards free (no 명령서), and a player's
    // delegated corps keep the original game's own award behaviour ("플레이어 위임군단은 명품 배분기능을 적용하면 안돼.
    // 컴퓨터 위임군단만"). awards_v16 off = v15.7.1 cost path for computer forces (player forces are always excluded, below).
#ifdef TACTICS_FIXTURE
    // The unit-test shells do not register the player-force getter (GA_330B90),
    // so there they keep the player cost path that the award fixtures exercise.
    bool computer_force=false;
#else
    bool computer_force=!injury_player_force(table(0xDF30,force,51));
#endif
#ifndef TACTICS_FIXTURE
    // User 2026-11-10: the mod's automatic distribution never runs for a player force (direct 1st corps or delegated
    // corps), whatever awards_v16 says; the player hands out treasures themselves.
    if(!computer_force)return;
#else
    if(mod_features.awards_v16 && !computer_force)return;
#endif
    bool free_cost=mod_features.awards_v16 && computer_force;
    bool horse_rule=computer_force && mod_features.awards_horse;   // retreat-certain horses: computer forces only
    int day=game_day();if(day<0 || award_ai_days[force]==day)return;
    auto items=award_items();
    std::sort(items.begin(),items.end(),[](Obj a,Obj b) {int sa=a[0x46]+a[0x48],sb=b[0x46]+b[0x48];return sa!=sb?sa>sb:award_item_id(a)<award_item_id(b);});
    std::array<bool,awards::MaxItems> processed={};
    // Diagnostic (2026-11-09, "only the 1st corps gets items?"): stored items seen, gifts, refusals.
    unsigned stored_seen=0,given=0,refused_active=0,refused_equipped=0,refused_cost=0,people_count=0;
    // Computer forces: give spares to the priority list before the normal
    // slots run, and keep horses for them while one still lacks a horse.
    std::vector<uint16_t> horse_priority;
    auto priority_horseless=[&]() {
        for(uint16_t id:horse_priority) {
            Obj p=table(0x158,id,6000);
            if(award_serving(p,force) && !award_horse_held(p,items))return true;
        }
        return false;
    };
    if(horse_rule) {
        horse_priority=award_horse_priority(force);
        award_horse_select(force,items,horse_priority);
    }
    // local165 (user 2026-11-15 "포상처리도 줄여보자"): the passes below only hand out this force's warehouse items, so a
    // force without one stops here (before, six 6,000-officer scans ran anyway). The serving list is built once, and each
    // officer's ability is read once per slot instead of inside the sort comparator. Same order and result as before.
    bool any_stored=false;
    for(Obj item:items)
        if(award_stored(item) && (item[0x4F]&1) && award_force_id(table(0x158,word(item,0x4A),6000))==force) {any_stored=true;break;}
    if(!any_stored) {award_ai_days[force]=day;return;}
    std::vector<Obj> serving;
    for(unsigned id=1;id<=6000;++id) {Obj p=table(0x158,id,6000);if(award_serving(p,force) && !award_never_listed(p))serving.push_back(p);}
    for(unsigned slot=0;slot<6;++slot) {
        unsigned ability=slot<4?slot:0;
        struct Ranked {int score;unsigned id;Obj p;};
        std::vector<Ranked> ranked;ranked.reserve(serving.size());
        for(Obj p:serving)ranked.push_back({fn<int(__fastcall *)(Obj,unsigned,unsigned)>(GA(GA_231770))(p,ability,0xFFD),word(p,0x10),p});
        std::sort(ranked.begin(),ranked.end(),[](const Ranked &a,const Ranked &b) {return a.score!=b.score?a.score>b.score:a.id<b.id;});
        std::vector<Obj> people;people.reserve(ranked.size());
        for(const Ranked &r:ranked)people.push_back(r.p);
        if(people.size()>people_count)people_count=static_cast<unsigned>(people.size());
        size_t next=0;
        for(Obj item:items) {
            unsigned iid=award_item_id(item);
            if(processed[iid] || !award_stored(item) || !(item[0x4F]&1) || !(award_mask(item)&(1u<<slot)) ||
               award_force_id(table(0x158,word(item,0x4A),6000))!=force)continue;
            processed[iid]=true;++stored_seen;
            while(next<people.size()) {
                Obj person=people[next++];if(word(item,0x4A)==word(person,0x10) && !award_stored(item))break;
                // Reservation: a horse stays in the warehouse while a priority
                // officer of this force still has none.
                if(horse_rule && award_horse_item(iid) && !award_horse_priority_has(horse_priority,word(person,0x10)) &&
                   priority_horseless())continue;
                if(!award_allowed(person,item)) {++refused_active;continue;}
                bool equipped=false;
                for(Obj old:items)if(!award_stored(old) && word(old,0x4A)==word(person,0x10) &&
                   (award_mask(old)&(1u<<slot)) && (slot<4?old[0x46]>=item[0x46]:old[0x48]>=item[0x48])) {equipped=true;break;}
                if(equipped) {++refused_equipped;continue;}
                // Native 1F0300 spends the force's ruling district resources,
                // not the recipient's physical/detachment district (40160).
                Obj resources=fn<Obj(__fastcall *)(Obj)>(GA(GA_230270))(fn<Obj(__fastcall *)(Obj)>(GA(GA_22E450))(person));
                int cost=fn<int(__fastcall *)()>(GA(GA_6D5A60))();
                if(!valid(resources) || cost<0) {++refused_cost;continue;}
                if(!free_cost && resources[0x14]<cost) {++refused_cost;continue;}
                // Native 1F16B0 subtracts the command cost itself; a computer force
                // is lent just enough for the call and restored right after it.
                unsigned char before=0;
                if(free_cost) {
                    before=resources[0x14];
                    if(before<cost)resources[0x14]=static_cast<unsigned char>(cost>200?200:cost);
                }
                Obj pair[]={person,item};++award_ai_transfer;int success=award_transfer(pair);--award_ai_transfer;
                if(free_cost)resources[0x14]=before;
                if(success) {
                    ++given;unsigned who=word(person,0x10),corps=person[0xE0];
                    log_event("award_ai_given",who,corps,(iid<<8)|slot);break;
                }
            }
        }
    }
    award_ai_days[force]=day;
    unsigned refused=refused_active|(refused_equipped<<10)|(refused_cost<<20)|(free_cost?1u<<30:0u);
    if(stored_seen)log_event("award_ai_run",force|(people_count<<8),stored_seen|(given<<16),refused);
}
