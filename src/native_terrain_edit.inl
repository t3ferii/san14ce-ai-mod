// Convenience engine only. Call on the native UI/save host caller thread.
// Menu binding is separate in native_terrain_edit_ui.inl. No worker is used.
#include "game_addresses.h"
#include "terrain_edit_policy.h"
#include "terrain_call_profile.h"
#include "terrain_edit_bridge.h"   // the editing screen's two resets and this engine's four calls for it
#include "terrain_core.h"   // engine service gates terrain_core_on() / terrain_core_group() (engine_on below)
#include "service_contracts.h"   // terrain.marks v2: the editor's mark record (one definition for both DLLs)
#include "host_services.h"
#include <map>
#if defined(SPLIT_BASE)
namespace unified_overlay {void install();}
#endif
namespace terrain_edit {
static Changes changes;
static Obj changed_world;
// local132 (user 2026-11-14 "홍수 일어나면 육지타일을 강으로 바꾸고 싶어 자연스럽게"): while the season rules' flood water stands on flat
// open land the cell is 여울 (12) or 강 (13) - walkable land in the original (cost 375 / 450) - drawn as water by terrain_render like an
// edit. Not an edit: never in the .terrain sidecar, given back when the water leaves and before any world change. Cells with an army or
// a building wait (as the editor refuses them); a cell something else changed is let go; the editor refuses a flooded cell.
static uint8_t flood_from[HexCount],flood_to[HexCount];
unsigned flood_count;
static Obj flood_world;
// v4 scenario editor (user 2026-12-02 「지형편집도 안돼」): cells SAN14_ScenarioEditor.dll wrote into the running world (the contract
// terrain.marks below, game UI thread). Drawn like edits (renderer + foam) and kept over the renderer's resyncs, but never written
// back, rolled back or saved here (the editor owns the values and its scenario files). An entry goes when its tile no longer holds the value
// (reconcile), when the editor gives the original back, or before a world change (the drawing returns to the original first).
// from = the drawn original: the first original seen for the cell (an own edit's original wins over the editor's); 0 = no entry.
static uint8_t external_from[HexCount],external_to[HexCount];
// local382 (user 2026-12-04 「높이를 따로 지정할 수 있게」): the editor's own height for the cell (terrain.marks marks()); an
// entry with a height stays even when the cell holds its original terrain.
static int16_t external_offset[HexCount];
static uint8_t external_flags[HexCount];   // te1221 round 1: the editor's flags (terrain.marks marks_ex, San14MarkFlags); kept like the height
static uint32_t external_copy[HexCount];   // te1221 round 2: the editor's 원작 지형 붙이기 source (marks_copy; 0 = none, else the source word + 1)
static std::vector<uint32_t> external_hexes;
// te1222: the editor's shapes (marks_shape), kept like the rest and sent again after the renderer's resync
static San14TerrainShape external_shape[HexCount];   // word 0 = none here (stored + 1), fine / paint as sent
static std::map<uint32_t,uint32_t> external_dabs;
static std::vector<uint32_t> external_corners;   // by corner number, value + 1 (0 none); map1223-80: a preset has 97,000, a tree of them took its time at every load
static void corner_keep(uint32_t id,uint32_t value) {   // San14NoShape = none
    if(id>=222u*222u*2u)return;   // terrain_shape::Corners
    if(value==San14NoShape) {if(id<external_corners.size())external_corners[id]=0;return;}
    if(id>=external_corners.size())external_corners.resize(id+1u,0u);
    external_corners[id]=value+1u;
}
static void shape_draw(unsigned hex) {
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    const San14TerrainShape &s=external_shape[hex];terrain_render::set_shape(hex,s.word?s.word-1u:San14NoShape,s.fine,s.paint);
#else
    (void)hex;
#endif
}
static void corner_draw(uint32_t id,uint32_t value) {
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    terrain_render::set_corner(id,value==San14NoShape?-1:static_cast<int>(value));
#else
    (void)id;(void)value;
#endif
}
static void dab_draw(uint32_t id,uint32_t value) {
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    terrain_render::set_dab(id,value);
#else
    (void)id;(void)value;
#endif
}
// The editing screen's records (native_terrain_edit_ui.inl); no screen = nothing to forget.
static void reset_highlight_context() {if(const auto *s=terrain_edit_bridge::screen)s->reset_highlight();}
void reset_ui_context() {if(const auto *s=terrain_edit_bridge::screen)s->reset_menu();}
static bool active() {
    bool on=enabled && mod_features.convenience && mod_features.terrain_edit;
    if(!on) {reset_ui_context();}
    return on;
}
// 2026-12-04 (user 「맵에디터가 의존하는 … 부동산개발 … standalone으로 작동하게」): the shared engine runs (any user - 부동산 개발 or the
// scenario editor, src/terrain_core.h), whatever runs the 부동산 개발 UI. The editor's cells are drawn while it runs.
static bool engine_on() {return enabled && terrain_core_group() && terrain_core_on();}
static uint8_t *tile_value(unsigned hex) {
    Obj tile=table(0xE270,hex,48399);return tile?tile+0x10:nullptr;
}
static bool occupied(unsigned hex) {
    // Same live-object predicate/table/hex as native_adapter::reserved_hex.
    for(unsigned id=1;id<=500;++id) {
        Obj unit=table(0x7E838,id,500);
        if(valid(unit) && word(unit,0x2A)==hex)return true;
    }
    // native_facilities::local_facilities and NATIVE_FUNCTIONS 22D740.
    // Include every valid building, regardless of owner, type or durability.
    for(unsigned id=1;id<=3000;++id) {
        Obj building=table(0x6DA98,id,3000);
        if(valid(building) && word(building,0x10)==hex)return true;
    }
    return false;
}
// AE5C0/AE8D0/8E5C1 cache area-pair path costs as u32 at [1B9A4A0]+C0 (500x500,
// 0 = not computed). Native C0150 zeroes it only at game start, so edited terrain
// would keep old costs all session: clear it the same way (C05A8 REP STOSB).
static constexpr unsigned char cost_cache_clear_bytes[]={
    0x48,0x8B,0x3D,0xB1,0xBE,0xAD,0x01,0x48,0x81,0xC7,0xC0,0x00,0x00,0x00,0x33,0xC0,0xB9,0x40,0x42,0x0F,0x00,0xF3,0xAA};
static void clear_cost_cache() { COST_SCOPE("terrain_edit:clear_cost_cache");
#ifdef TERRAIN_EDIT_FIXTURE_COST_CACHE
    terrain_edit_fixture_cost_cache_clear();
#else
    if(ga::mcmp(image,GA_C1638,0,cost_cache_clear_bytes,sizeof(cost_cache_clear_bytes)))return;
    Obj cache=pointer(image,GA(GA_1B9D4F0));
    if(cache)memset(cache+0xC0,0,500u*500u*4u);
#ifndef NO_RUNTIME_LOG
    log_event("terrain_cost_cache_clear",cache?1:0,0,0);
#endif
#endif
}
// local382: local = an edit (the renderer's local height and base terrain); floods and ice keep the median heights (false).
static void flood_mark(unsigned hex,unsigned terrain,unsigned original,bool local=false,int offset=0,unsigned flags=0,uint32_t copy=0) {
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    terrain_render::mark(hex,terrain,original,local,offset,flags,copy);
#ifdef SAN14_TERRAIN_FOAM_INCLUDED
    terrain_foam::mark(hex,terrain,original);
#endif
#else
    (void)hex;(void)terrain;(void)original;(void)local;(void)offset;(void)flags;(void)copy;
#endif
}
static void external_drop(size_t i) {
    const uint32_t hex=external_hexes[i];external_from[hex]=external_to[hex]=0;external_offset[hex]=0;external_flags[hex]=0;external_copy[hex]=0;external_shape[hex]={};
    external_hexes[i]=external_hexes.back();external_hexes.pop_back();
}
static unsigned external_reconcile() {   // a tile that no longer holds the editor's value: draw what it holds, forget the entry
    unsigned dropped=0;   // map1223-47: a dropped whole map works out its heights once, at the end
    for(size_t i=external_hexes.size();i-->0;) {
        const uint32_t hex=external_hexes[i];uint8_t *value=tile_value(hex);
        // te1222: under flood water or ice the cell still is the editor's (its own terrain waits in flood_from). Before, a painted river that
        // froze was forgotten here within half a second and thawed as the original ground.
        const unsigned holds=value && flood_from[hex] && *value==flood_to[hex]?flood_from[hex]:value?*value:0u;
        if(value && (holds==external_to[hex] || (external_flags[hex]&San14MarkLook)))continue;   // te1221 round 2: 판정만 / 그림만 draw another terrain on purpose
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
        if(!dropped)terrain_render::begin_batch();
#endif
        external_shape[hex]={};shape_draw(hex);   // te1222
        if(value)flood_mark(hex,*value,external_from[hex],true);
        external_drop(i);++dropped;
    }
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    if(dropped)terrain_render::end_batch();
#endif
    return dropped;
}
static void external_clear(bool draw_original) {
    if(draw_original) {   // te1222: the shapes first, so each mark sees the older rules again
        for(uint32_t id=0;id<external_corners.size();++id)if(external_corners[id])corner_draw(id,San14NoShape);
        for(const auto &d:external_dabs)dab_draw(d.first,0);
        for(uint32_t hex:external_hexes) {external_shape[hex]={};shape_draw(hex);flood_mark(hex,external_from[hex],external_from[hex],true);}
    }
    external_corners.clear();external_dabs.clear();
    for(uint32_t hex:external_hexes) {external_from[hex]=external_to[hex]=0;external_offset[hex]=0;external_flags[hex]=0;external_copy[hex]=0;external_shape[hex]={};}
    external_hexes.clear();
}
// local382: every cell's original terrain for the renderer's local heights - the tile value; under flood water the terrain before it;
// an editor cell's or an own edit's original (an own edit wins, as in external_mark). A missing tile (no world yet) sends nothing.
static void push_base_terrain() {
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    if(!terrain_render::active())return;
    static uint8_t base[HexCount];
    for(unsigned hex=0;hex<HexCount;++hex) {uint8_t *value=tile_value(hex);if(!value)return;base[hex]=*value;}
    if(flood_count)for(unsigned hex=0;hex<HexCount;++hex)if(flood_from[hex])base[hex]=flood_from[hex];
    for(uint32_t hex:external_hexes)base[hex]=external_from[hex];
    for(unsigned i=0;i<changes.size();++i)base[changes[i].hex]=static_cast<uint8_t>(changes[i].original);
    terrain_render::set_base_terrain(base);
#endif
}
#ifdef SAN14_TERRAIN_ROCKS_INCLUDED
// map1223-66: the cells whose placed 3D hill or cliff no longer belongs there - another terrain, height or shape than the original's, by the
// editor or by 부동산 개발. Flood water and ice are not in either list, so they never hide one.
static void sync_rocks() {
    static bool own[HexCount];
    for(unsigned i=0;i<changes.size();++i)own[changes[i].hex]=changes[i].next!=changes[i].original;
    terrain_rocks::sync([](unsigned hex) {
        return own[hex] || (external_to[hex] && (external_to[hex]!=external_from[hex] || external_offset[hex] || external_copy[hex] || external_shape[hex].word));
    });
    for(unsigned i=0;i<changes.size();++i)own[changes[i].hex]=false;
}
#endif
static void sync_render() {
    TERRAIN_SCOPE(TerrainSync);
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    bool install_present=false;
#ifdef SAN14_TERRAIN_TREES_INCLUDED
    struct Hold {Hold() {terrain_trees::hold(true);}~Hold() {terrain_trees::hold(false);}} trees_wait;   // map1223-59: the ground first
#endif
    bool resync=terrain_render::take_ui_work(install_present);
#ifdef SAN14_TERRAIN_TREES_INCLUDED
    resync=terrain_trees::take_ui_work(resync) || resync;
#endif
    if(resync || !terrain_render::base_known())push_base_terrain();   // local382: before the marks below
    if(resync)terrain_render::begin_batch();   // local385: every cell drawn again, the CPU pixels once at the end
    if(resync)for(unsigned i=0;i<changes.size();++i) {
        const Change &c=changes[i];terrain_render::mark(c.hex,c.next,c.original);
#ifdef SAN14_TERRAIN_FOAM_INCLUDED
        terrain_foam::mark(c.hex,c.next,c.original);
#endif
    }
    if(resync)for(uint32_t id=0;id<external_corners.size();++id)if(external_corners[id])corner_draw(id,external_corners[id]-1u);   // te1222
    if(resync)for(const auto &d:external_dabs)dab_draw(d.first,d.second);
    if(resync)for(uint32_t hex:external_hexes)shape_draw(hex),flood_mark(hex,external_to[hex],external_from[hex],true,external_offset[hex],external_flags[hex],external_copy[hex]);   // v4 scenario editor cells
    // Flooded cells are re-marked for the renderer and the foam alike (the foam was missing here before 2026-11-16).
    if(resync && flood_count)for(unsigned hex=0;hex<HexCount;++hex)if(flood_from[hex]) {
        terrain_render::mark(hex,flood_to[hex],flood_from[hex],false);
#ifdef SAN14_TERRAIN_FOAM_INCLUDED
        terrain_foam::mark(hex,flood_to[hex],flood_from[hex]);
#endif
    }
    if(resync)terrain_render::end_batch();
#ifdef SAN14_TERRAIN_ROCKS_INCLUDED
    sync_rocks();
#endif
#if defined(SPLIT_BASE)
    // UI state/load-host only, never the archive IO worker or DllMain.
    if(install_present)unified_overlay::install();
#else
    (void)install_present;
#endif
#endif
}
static void check_world() {
    TERRAIN_SCOPE(TerrainWorld);
    Obj current=world();
    if(changed_world!=current) {
#ifdef SAN14_TERRAIN_FOAM_INCLUDED
        if(changed_world)terrain_foam::before_world_change();
#endif
        reset_highlight_context();reset_ui_context();changes.clear();external_clear(false);changed_world=current;
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
        terrain_render::before_world_change();
#ifdef SAN14_TERRAIN_TREES_INCLUDED
        terrain_trees::before_world_change();
#endif
#endif
    }
    // The world root is allocated once, so a new game keeps the same pointer.
    // Any edit whose tile no longer holds our value is stale: forget it and
    // return the render/CPU heights to the tile's actual terrain.
    unsigned dropped=changes.reconcile(tile_value,[](const Change &c,unsigned current) {
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
        terrain_render::mark(c.hex,current,c.original);
#ifdef SAN14_TERRAIN_FOAM_INCLUDED
        terrain_foam::mark(c.hex,current,c.original);
#endif
#else
        (void)c;(void)current;
#endif
    });
    const unsigned external_dropped=external_reconcile();
#ifndef NO_RUNTIME_LOG
    if(dropped || external_dropped)log_event("terrain_edit_reconcile",dropped,changes.size(),external_dropped|(static_cast<unsigned>(external_hexes.size())<<16));
#else
    (void)dropped;(void)external_dropped;
#endif
    sync_render();
}
// The editor's marks (terrain.marks mark() / marks()). Only while the terrain engine runs (engine_on: 부동산 개발 or,
// since 2026-12-04, the editor itself); otherwise only the cell data changed. local382: offset = the editor's own height for the cell (the
// single mark() sends 0).
static unsigned external_base(unsigned hex,unsigned original) {   // the drawn original; taken before check_world drops an own edit
    unsigned base=external_to[hex]?external_from[hex]:original;
    if(!external_to[hex])for(unsigned i=0;i<changes.size();++i)if(changes[i].hex==hex) {base=changes[i].original;break;}
    return base;
}
static void external_put(unsigned hex,unsigned next,unsigned base,int offset,unsigned flags=0,uint32_t copy=0,const San14TerrainShape *shape=nullptr) {   // after check_world
    San14TerrainShape own={};if(shape)own={shape->word==San14NoShape?0u:shape->word+1u,shape->fine,shape->paint};
    external_shape[hex]=own;shape_draw(hex);   // te1222: before the mark, which takes the cell's height from it
    if(next==base && !offset && !flags && !copy && !own.word && !own.paint) {
        for(size_t i=0;i<external_hexes.size();++i)if(external_hexes[i]==hex) {external_drop(i);break;}
    } else {
        if(!external_to[hex])external_hexes.push_back(hex);
        external_from[hex]=static_cast<uint8_t>(base);external_to[hex]=static_cast<uint8_t>(next);external_offset[hex]=static_cast<int16_t>(offset);
        external_flags[hex]=static_cast<uint8_t>(flags);external_copy[hex]=copy;external_shape[hex]=own;
    }
    if(flood_from[hex])return;   // under flood water: the flood draws the cell, flood_release the editor's
    flood_mark(hex,next,base,true,offset,flags,copy);
#ifndef NO_RUNTIME_LOG
    static unsigned logged;
    if(logged<12) {++logged;log_event("terrain_edit_external",hex,next|(base<<8),static_cast<unsigned>(external_hexes.size()));}
#endif
}
static int external_offset_clamp(int offset) {return offset<-3000?-3000:offset>3000?3000:offset;}
[[maybe_unused]] static void external_mark(unsigned hex,unsigned next,unsigned original,int offset=0) {   // used by the SPLIT_BASE exports only
    if(hex>=HexCount || !next || !original || !engine_on())return;
    const unsigned base=external_base(hex,original);
    check_world();
    external_put(hex,next,base,external_offset_clamp(offset));
}
// local385: the editor's marks of one flush (a whole scenario at a load, or a brush step): the originals first, one world check, then one
// renderer batch - the local heights and the CPU pixels are worked out once at its end (terrain_render end_batch).
using ExternalMark=San14TerrainMark;   // 2026-12-12: the record lives in service_contracts.h (was written twice, unversioned)
[[maybe_unused]] static void external_marks(const ExternalMark *marks,unsigned count,const uint8_t *flags=nullptr,const uint32_t *source=nullptr,const San14TerrainShape *shapes=nullptr,
    const San14TerrainValue *corners=nullptr,unsigned corner_count=0,const San14TerrainValue *dabs=nullptr,unsigned dab_count=0) {   // used by the SPLIT_BASE exports only
    if((!marks || !count) && (!corners || !corner_count) && (!dabs || !dab_count))return;
    if(!engine_on())return;
    if(!marks)count=0;
    std::vector<unsigned> bases(count,0);
    for(unsigned i=0;i<count;++i) {
        const ExternalMark &m=marks[i];
        if(m.hex<HexCount && m.next && m.original)bases[i]=external_base(m.hex,m.original);
    }
#ifndef NO_RUNTIME_LOG
    LARGE_INTEGER part_from;QueryPerformanceCounter(&part_from);
    const auto part=[&](unsigned n) {LARGE_INTEGER now,hz;QueryPerformanceCounter(&now);QueryPerformanceFrequency(&hz);const unsigned us=static_cast<unsigned>((now.QuadPart-part_from.QuadPart)*1000000/hz.QuadPart);if(us>=5000)log_event("terrain_marks_part",n,us,count);part_from=now;};   // map1223-80
#endif
    check_world();
#ifndef NO_RUNTIME_LOG
    part(1);
#endif
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    terrain_render::begin_batch();
#endif
    if(corners)for(unsigned i=0;i<corner_count;++i) {   // te1222
        corner_keep(corners[i].id,corners[i].value);
        corner_draw(corners[i].id,corners[i].value);
    }
    if(dabs)for(unsigned i=0;i<dab_count;++i) {if(dabs[i].value)external_dabs[dabs[i].id]=dabs[i].value;else external_dabs.erase(dabs[i].id);dab_draw(dabs[i].id,dabs[i].value);}
#ifndef NO_RUNTIME_LOG
    part(2);
#endif
    for(unsigned i=0;i<count;++i)if(bases[i])external_put(marks[i].hex,marks[i].next,bases[i],external_offset_clamp(marks[i].height),flags?flags[i]:0u,
        source && (source[i]&0xFFFFu)<HexCount?source[i]+1u:0u,shapes?&shapes[i]:nullptr);   // te1221 round 2: stored + 1 (0 none); the low 16 bits never reach 0xFFFF here
#ifndef NO_RUNTIME_LOG
    part(3);
#endif
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    terrain_render::end_batch();
#endif
#ifndef NO_RUNTIME_LOG
    part(4);
#endif
}
// 2026-12-04 standalone editor (terrain.marks sync(), game UI thread, after the editor sent marks once in the process): without
// 부동산 개발 no hex menu hook and no load host call the world check, so the editor calls it (about twice a second) - the renderer's resync
// after a new control texture then draws its cells again. new_world = the editor's new game / load hook ran since the last call: the
// tiles are the new world's (the world root is reused, so check_world sees no change, and a cell with only a height of its own still holds
// its terrain, so the reconcile keeps it). Its cells are drawn back to the original first, then the renderer and the trees replay every
// cell and read the base terrain again, as before a load through the load host. Own 부동산 edits stay (check_world reconciles them).
[[maybe_unused]] static void editor_sync(bool new_world) {   // used by the SPLIT_BASE exports only
    if(!engine_on())return;
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    if(!new_world && terrain_render::drawing_map())return;   // map1223-80: asked again in half a second
#endif
    if(new_world) {
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
        terrain_render::begin_batch();
#endif
        external_clear(true);
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
        terrain_render::end_batch();
        terrain_render::before_world_change();
#ifdef SAN14_TERRAIN_TREES_INCLUDED
        terrain_trees::before_world_change();
#endif
#endif
    }
    check_world();
}
[[maybe_unused]] static Result apply(unsigned hex,unsigned terrain) {
    Result result=Result::Disabled;
    if(active()) {
        check_world();
        if(hex>=HexCount)result=Result::HexRange;
        else {
            uint8_t *value=tile_value(hex);
            if(!value)result=Result::MissingTile;
            else {
                unsigned old=*value;
                unsigned original=old;
                for(unsigned i=0;i<changes.size();++i)if(changes[i].hex==hex){original=changes[i].original;break;}
                result=validate(true,hex,old,terrain,false);
                if(result==Result::Applied && flood_from[hex])result=Result::Occupied;   // local132: under flood water
                if(result==Result::Applied)result=changes.edit(true,hex,old,terrain,occupied(hex));
                if(result==Result::Applied) {
                    *value=static_cast<uint8_t>(terrain);
                    clear_cost_cache();
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
                    terrain_render::mark(hex,terrain,original);
#ifdef SAN14_TERRAIN_FOAM_INCLUDED
        terrain_foam::mark(hex,terrain,original);
#endif
#else
                    (void)original;
#endif
#ifndef NO_RUNTIME_LOG
                    log_event("terrain_edit_apply",hex,old,terrain);
#endif
                    return result;
                }
            }
        }
    }
#ifndef NO_RUNTIME_LOG
    if(result!=Result::Unchanged)log_event("terrain_edit_reject",hex,static_cast<unsigned>(result),terrain);
#endif
    return result;
}
static void flood_release(unsigned hex,bool restore) {
    if(!flood_from[hex])return;
    if(restore) {uint8_t *value=tile_value(hex);if(value && *value==flood_to[hex]) {
        *value=flood_from[hex];
        if(external_to[hex] && (external_to[hex]==flood_from[hex] || (external_flags[hex]&San14MarkLook)))   // te1222: the editor's cell comes back as it was drawn
            flood_mark(hex,external_to[hex],external_from[hex],true,external_offset[hex],external_flags[hex],external_copy[hex]);
        else flood_mark(hex,flood_from[hex],flood_from[hex]);
    }}
    flood_from[hex]=flood_to[hex]=0;--flood_count;
}
// local137 (user 2026-11-14 "결빙타일 우리가 새로 만들어서 설명 쓰면 되잖아"): the 「결빙」 terrain. The original terrain table (fixdata
// table 8) has 31 rows and the map uses 1..24; rows 25..30 are empty (name 「지형」, cost 0). The terrain objects (world+0x73860, 0x48
// bytes each, laid out one after another - 22FB60 numbers them by (object - first) / 0x48) carry the row from +0x10 (the name, UTF-16,
// twice at +0x10 / +0x18; cost +0x2A; flags +0x2C; morale +0x40; fire +0x41; kind +0x42). Object 25 takes 평지's values (the bytes that
// count the row - equal to 1 / 2 / 3 in objects 1 / 2 / 3 - are left alone), no fire, and the name 「결빙」, so the cell panel and every
// rule read it as frozen ground. Checked first: the objects are contiguous, row 25 is still the empty row, 평지's name is where expected.
// Off: row 25 is given back byte for byte.
static constexpr unsigned kIceTerrain=25;
static uint8_t ice_saved[0x48];static bool ice_patched;static Obj ice_object;
static bool ice_terrain(bool on) {
    Obj plain=table(0x73860,1,30),road=table(0x73860,2,30),sand=table(0x73860,3,30),ice=table(0x73860,kIceTerrain,30);
    if(!on) {
        if(ice_patched && ice==ice_object && valid(ice)) {memcpy(ice,ice_saved,sizeof(ice_saved));log_event("season_ice_terrain",0,0,0);}
        ice_patched=false;return false;
    }
    if(!valid(plain) || !valid(road) || !valid(sand) || !valid(ice))return false;
    static const wchar_t name[4]=L"결빙\0",plain_name[2]={L'평',L'지'};
    if(ice_patched && ice==ice_object && !memcmp(ice+0x10,name,sizeof(name)))return true;
    static bool refused;
    if(road!=plain+0x48 || ice!=plain+0x48*(kIceTerrain-1) || memcmp(plain+0x10,plain_name,sizeof(plain_name)) || word(ice,0x2A)!=0 || word(plain,0x2A)==0) {
        if(!refused) {refused=true;log_event("season_ice_terrain_refused",static_cast<unsigned>(road-plain),word(ice,0x2A),*reinterpret_cast<const unsigned *>(plain+0x10));}
        return false;
    }
    memcpy(ice_saved,ice,sizeof(ice_saved));ice_object=ice;
    for(unsigned o=0x10;o<0x48;++o)if(!(plain[o]==1 && road[o]==2 && sand[o]==3))ice[o]=plain[o];
    memcpy(ice+0x10,name,sizeof(name));memcpy(ice+0x18,name,sizeof(name));ice[0x41]=0;   // ice does not burn
    ice_patched=true;log_event("season_ice_terrain",1,word(ice,0x2A),ice[0x2C]);
    return true;
}
// Game thread, right after the season rules' day. want(cell) -> 0 / 12 / 13 (flood on 평지..습지) / 1 (local133: ice on 대하 14);
// nullptr gives every cell back. Returns cells changed.
// local135 (user 2026-11-14 "지형이 바뀌거나 원래대로 돌아올때 양쪽다 건물은 파괴하자. 야전부대도 무시하고"): field armies no longer
// hold a cell back (the game reads the new terrain itself); a building on a cell that changes either way (owner any, neutral too) is
// removed first with the original removal 294B90 (GA_296AA0, the call 건물파괴 makes at durability 0). Only facility kinds 2..4 of the
// type table 73958 (+0x2C) are removed - never cities or gates; a cell with any other building keeps its terrain. The player's own
// terrain edits are never touched.
unsigned flood_sync(int (__cdecl *want)(int)) {
    if(!want && !flood_count) {if(ice_patched)ice_terrain(false);return 0;}
    if(flood_count && flood_world!=world()) {for(unsigned hex=0;hex<HexCount;++hex)if(flood_from[hex]){flood_from[hex]=flood_to[hex]=0;}flood_count=0;}
    static uint8_t blocked[HexCount];memset(blocked,0,sizeof(blocked));   // 2 player edit, 3 removable facility, 4 city / gate / other
    static uint16_t building_on[HexCount];
    for(unsigned id=1;id<=3000;++id) {
        Obj building=table(0x6DA98,id,3000);if(!valid(building) || word(building,0x10)>=HexCount)continue;
        const unsigned hex=word(building,0x10);Obj definition=building[0x12]<=30?table(0x73958,building[0x12],30):nullptr;
        const bool facility=valid(definition) && definition[0x2C]>=2 && definition[0x2C]<=4;
        if(blocked[hex]!=4) {blocked[hex]=facility?3:4;building_on[hex]=static_cast<uint16_t>(id);}
    }
    for(unsigned i=0;i<changes.size();++i)blocked[changes[i].hex]=2;   // the player's own edit: never flooded
    const unsigned remove=GA(GA_296AA0);unsigned changed=0,broken=0;
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    terrain_render::begin_batch();   // local142: the heights of all changed cells at once, at the end
#endif
    const unsigned ice_id=want && ice_terrain(true)?kIceTerrain:1u;   // local137: 「결빙」 when row 25 took it, else 평지
    auto clear=[&](unsigned hex)->bool {   // true when nothing stands on the cell any more
        if(blocked[hex]==4)return false;
        if(blocked[hex]!=3)return true;
        Obj building=table(0x6DA98,building_on[hex],3000);
        if(!valid(building) || word(building,0x10)!=hex) {blocked[hex]=0;return true;}
        if(!remove)return false;
        fn<void(__fastcall *)(Obj,Obj,int)>(remove)(building,nullptr,0);++broken;
        Obj again=table(0x6DA98,building_on[hex],3000);
        if(valid(again) && word(again,0x10)==hex)return false;   // still standing: leave the terrain as it is
        blocked[hex]=0;return true;
    };
    // local143 (user 2026-11-14 "평지를 습지로 습지를 여울로 여울을 강으로 강을 대하로 ... 건축물이 너무 자주 부숴지면 안되니까"): the
    // rules step a flooded cell up 평지/가도/모래 -> 습지 4 -> 여울 12 -> 강 13 -> 대하 14 (a river cell too). A building is removed
    // only when its cell becomes water (12/13/14, the ice forms) or comes back from it; a cell turning 습지 or drying from 습지 keeps it.
    auto wet=[](unsigned t) {return t==12 || t==13 || t==14;};
    for(unsigned hex=0;hex<HexCount;++hex) {
        int goal=want && blocked[hex]!=2?want(static_cast<int>(hex)):0;
        if(goal==1)goal=static_cast<int>(ice_id);
        const bool ice=goal==1 || goal==static_cast<int>(kIceTerrain);
        const bool water=goal==4 || wet(static_cast<unsigned>(goal)) || ice;
        if(flood_from[hex]) {
            uint8_t *value=tile_value(hex);
            if(!value || *value!=flood_to[hex]) {flood_release(hex,false);continue;}
            if(water && goal==flood_to[hex])continue;
            const unsigned next=water?static_cast<unsigned>(goal):flood_from[hex];
            const bool razes=ice || wet(next) || flood_to[hex]==1 || flood_to[hex]==kIceTerrain || (wet(flood_to[hex]) && !wet(next) && next!=4);
            if(razes && !clear(hex))continue;
            if(blocked[hex]==4)continue;
            if(water && goal==flood_from[hex]) {flood_release(hex,true);++changed;continue;}
            if(water) {*value=static_cast<uint8_t>(goal);flood_to[hex]=static_cast<uint8_t>(goal);flood_mark(hex,goal,flood_from[hex]);++changed;continue;}
            flood_release(hex,true);++changed;
        } else if(water && blocked[hex]!=2 && blocked[hex]!=4) {
            uint8_t *value=tile_value(hex);
            if(!value || *value==goal || (ice?*value!=14:!((*value>=1 && *value<=4) || *value==12 || *value==13)))continue;
            if((ice || wet(static_cast<unsigned>(goal))) && !clear(hex))continue;
            if(!flood_count)flood_world=world();
            flood_from[hex]=*value;flood_to[hex]=static_cast<uint8_t>(goal);*value=static_cast<uint8_t>(goal);++flood_count;flood_mark(hex,goal,flood_from[hex]);++changed;
        }
    }
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    terrain_render::end_batch(false);   // during play: 3 ms a frame
#if !defined(NO_RUNTIME_LOG)
    {   // local156 probe: the first iced cell (hex = y*220+x), its game value and from-terrain, its render state
        static unsigned probes;
        if(changed && probes<400)for(unsigned hex=0;hex<HexCount;++hex)if(flood_from[hex] && flood_to[hex]==kIceTerrain) {
            uint8_t *value=tile_value(hex);int height=0;const unsigned state=terrain_render::probe_cell(hex,&height);
            log_event("season_ice_probe",hex,(value?*value:255u)|(static_cast<unsigned>(flood_from[hex])<<8)|(static_cast<unsigned>(height&0xFFFF)<<16),state);
            ++probes;break;
        }
    }
#endif
#endif
    if(changed)clear_cost_cache();
    if(broken)log_event("season_terrain_building_broken",broken,flood_count,0);
    if(!want && !flood_count)ice_terrain(false);   // every cell given back: row 25 is the original row again
    return changed;
}
// Tile identity is resolved through the native table, never guessed Tile fields.
static unsigned tile_hex(Obj tile) {
    if(tile)for(unsigned hex=0;hex<HexCount;++hex)if(table(0xE270,hex,48399)==tile)return hex;
    return HexCount;
}
static Result apply_tile(Obj tile,unsigned terrain) {
    if(!active())return Result::Disabled;
    return apply(tile_hex(tile),terrain);
}
// Loads come through the merit load host. A new game has no such caller; stale
// edits are then dropped by check_world's reconcile against live tile values.
// Must run BEFORE native load/new-world initialization. Empty/default-off
// state does not read the world or invoke any native getter.
static void before_world_change() {
#ifdef SAN14_TERRAIN_FOAM_INCLUDED
    terrain_foam::before_world_change();
#endif
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    // R2b: preserve render goals BEFORE CPU rollback emits original notifications.
    terrain_render::before_world_change();
#ifdef SAN14_TERRAIN_TREES_INCLUDED
    terrain_trees::before_world_change();
#endif
#endif
    reset_highlight_context(); // No getter or manager write: the old manager may already be invalid.
    reset_ui_context();
    if(changes.size() && changed_world==world())for(unsigned i=0;i<changes.size();++i) {
        const Change &c=changes[i];uint8_t *value=tile_value(c.hex);
        if(value && *value==c.next) {
            *value=c.original;
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
            terrain_render::mark(c.hex,c.original,c.original);
#ifdef SAN14_TERRAIN_FOAM_INCLUDED
        terrain_foam::mark(c.hex,c.original,c.original);
#endif
#endif
        }
    }
    changes.clear();
    // v4 scenario editor cells: the tiles are the editor's. Nothing is drawn back here (map1223-63, user 2026-12-23 「관도 확대전장에서 esc 시작화면
    // 가니까 매우느림 응답없음이 뜸」): the renderer, the trees and the foam were told of the world change above, drop marks back to the original and
    // take every goal and shape away at once at the next resync. One by one, outside a batch, a map preset took about five minutes.
    external_clear(false);
    changed_world=nullptr;
    if(flood_count) {   // local132: flood water given back to the old world before it goes
        const bool same=flood_world==world();
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
        terrain_render::begin_batch();
#endif
        for(unsigned hex=0;hex<HexCount;++hex)if(flood_from[hex])flood_release(hex,same);
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
        terrain_render::end_batch();
#endif
        flood_count=0;flood_world=nullptr;
    }
}
// The editing screen's calls (terrain_edit_bridge.h). No exception crosses: the marks allocate (std::vector).
static void screen_call_failed([[maybe_unused]] unsigned which) {
#ifndef NO_RUNTIME_LOG
    log_event("terrain_edit_screen_call_failed",which,0,0);
#endif
}
static void __cdecl screen_check_world() {try {check_world();} catch(...) {screen_call_failed(1);}}
static void __cdecl screen_apply_tile(uint8_t *tile,unsigned terrain) {try {apply_tile(tile,terrain);} catch(...) {screen_call_failed(2);}}
static unsigned __cdecl screen_tile_hex(uint8_t *tile) {return tile_hex(tile);}
static bool __cdecl screen_occupied(unsigned hex) {return occupied(hex);}
static const terrain_edit_bridge::Engine screen_engine={sizeof(terrain_edit_bridge::Engine),&screen_check_world,&screen_apply_tile,
    &screen_tile_hex,&screen_occupied};
[[maybe_unused]] static const bool screen_engine_bound=(terrain_edit_bridge::engine=&screen_engine,true);
}
#if defined(SPLIT_BASE)
// The scenario editor's calls (SAN14_ScenarioEditor.dll, game UI thread), offered as the contract terrain.marks v2 (service_contracts.h) on
// SAN14_Host.dll's service broker. mark: redraw one cell it wrote (next) over the original terrain. marks (local385): a flush at once, each
// with the editor's own height for the cell (heightmap units, -3000..3000; 0 = the height the edit gets by itself). sync (2026-12-04
// standalone editor): the world check without the real-estate feature's hooks; new_world != 0 after the editor's new game / load hook.
// No C++ exception may cross into another DLL (each has its own CRT): every contract entry catches here (external_marks allocates,
// std::vector) and logs which call failed (terrain_edit_marks_failed: a = count, b = 0 marks / 1 mark / 2 sync / 3 marks_ex).
namespace terrain_edit_service {
static void failed([[maybe_unused]] unsigned count,[[maybe_unused]] unsigned which) {
#ifndef NO_RUNTIME_LOG
    log_event("terrain_edit_marks_failed",count,which,0);
#endif
}
static void __cdecl mark(unsigned hex,unsigned next,unsigned original) {
    try {terrain_edit::external_mark(hex,next,original);} catch(...) {failed(1,1);}
}
static void __cdecl marks(const San14TerrainMark *m,unsigned count) {
    try {terrain_edit::external_marks(m,count);} catch(...) {failed(count,0);}
}
static void __cdecl sync(unsigned new_world) {
    try {terrain_edit::editor_sync(new_world!=0);} catch(...) {failed(0,2);}
}
static void __cdecl marks_ex(const San14TerrainMark *m,const uint8_t *flags,unsigned count) {   // te1221 round 1 (failed which 3)
    try {terrain_edit::external_marks(m,count,flags);} catch(...) {failed(count,3);}
}
static float __cdecl ground(unsigned hex) {   // te1221 round 1: the editor's height brushes (평평하게, 부드럽게, 수위 맞추기)
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    try {return terrain_render::cell_ground(hex);} catch(...) {return -1.0e30f;}
#else
    (void)hex;return -1.0e30f;
#endif
}
static void __cdecl marks_copy(const San14TerrainMark *m,const uint8_t *flags,const uint32_t *source,unsigned count) {   // te1221 round 2 (failed which 4)
    try {terrain_edit::external_marks(m,count,flags,source);} catch(...) {failed(count,4);}
}
static void __cdecl retouch() {   // te1221 round 2 지도 전체 다시 다듬기 (failed which 5)
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    try {terrain_render::retouch();} catch(...) {failed(0,5);}
#endif
}
static float __cdecl original_ground(unsigned hex) {   // te1221 round 2 원작 지형 붙이기: the level of the source
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    try {return terrain_render::cell_original_ground(hex);} catch(...) {return -1.0e30f;}
#else
    (void)hex;return -1.0e30f;
#endif
}
static void __cdecl marks_shape(const San14TerrainMark *m,const uint8_t *flags,const uint32_t *source,const San14TerrainShape *shapes,unsigned count,
    const San14TerrainValue *corners,unsigned corner_count,const San14TerrainValue *dabs,unsigned dab_count) {   // te1222 (failed which 6)
    try {terrain_edit::external_marks(m,count,flags,source,shapes,corners,corner_count,dabs,dab_count);} catch(...) {failed(count,6);}
}
static bool __cdecl handles(unsigned hex,float *seven) {
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    try {return seven && terrain_render::cell_handles(hex,seven);} catch(...) {return false;}
#else
    (void)hex;(void)seven;return false;
#endif
}
static bool __cdecl original_handles(float *centres,float *corners) {
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    try {return centres && corners && terrain_render::original_handles(centres,corners);} catch(...) {return false;}
#else
    (void)centres;(void)corners;return false;
#endif
}
static bool __cdecl original_picture(unsigned hex,unsigned side,float *heights,uint8_t *materials) {
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    try {return heights && materials && side && side<=256 && terrain_render::original_picture(hex,side,heights,materials);} catch(...) {return false;}
#else
    (void)hex;(void)side;(void)heights;(void)materials;return false;
#endif
}
static unsigned __cdecl quick_map(const wchar_t *file,unsigned how) {
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    try {return terrain_render::quick_map::call(file,how);} catch(...) {return 0;}
#else
    (void)file;(void)how;return 0;
#endif
}
static unsigned __cdecl small_map(void *bytes,unsigned size,unsigned how) {   // map1223-62
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    try {return terrain_render::small_map_call(bytes,size,how);} catch(...) {return 0;}
#else
    (void)bytes;(void)size;(void)how;return 0;
#endif
}
static void __cdecl around(const uint8_t *cells,unsigned wide,unsigned high) {   // map1223-73
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    terrain_render::backdrop_call(cells,wide,high);
#else
    (void)cells;(void)wide;(void)high;
#endif
}
static void __cdecl picture(const char *text,unsigned size) {   // map1223-82
#ifdef SAN14_TERRAIN_RENDER_INCLUDED
    terrain_render::backdrop_picture(text,size);
#else
    (void)text;(void)size;
#endif
}
static const San14TerrainMarksV2Picture table={{{{{sizeof(San14TerrainMarksV2Picture),&mark,&marks,&sync,&marks_ex,&ground,&marks_copy,&retouch,&original_ground,&marks_shape,&handles,&original_handles,&original_picture},&quick_map},&small_map},&around},&picture};   // te1221: the longer table
// overlay.first v1 (refactor stage 4.7): subscribe the unified overlay (terrain renderer, sprites, advisor) to Layout before the editor
// subscribes its panel, so the panel draws last (Layout keeps subscription order). install() runs once; later calls do nothing.
static void __cdecl overlay_install() {
    try {unified_overlay::install();} catch(...) {}
}
static const San14OverlayFirstV1 overlay_table={sizeof(San14OverlayFirstV1),&overlay_install};
// split_publish (any order with the editor's own registration). Once per process.
void provide(const San14HostApiV1 *api) {
    static bool provided,overlay;
    if(!host_services::available(api))return;
    if(!provided)provided=api->svc_provide("terrain",SAN14_SVC_TERRAIN_MARKS,san14_terrain_marks_version,&table,sizeof(table))>0;
    if(!overlay)overlay=api->svc_provide("overlay",SAN14_SVC_OVERLAY_FIRST,san14_overlay_first_version,&overlay_table,sizeof(overlay_table))>0;
}
}
#endif
