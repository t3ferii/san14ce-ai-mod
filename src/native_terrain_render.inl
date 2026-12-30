// R2b (user 2026-10-29): creation-time control-map targets and diagnostic GPU readback.
#include "terrain_core.h"   // engine service gate terrain_core_on()
#pragma once
#define SAN14_TERRAIN_RENDER_INCLUDED 1
#include <d3d11.h>
#include <vector>
#include <cmath>
#include <algorithm>
#include "terrain_call_profile.h"
#include "season_dxbc.h"
#include <atomic>
#include <memory>
#include <new>
#include <string>
#include <limits>
#include "terrain_shape.h"   // te1222: the shape of a cell in seven handles
#include "start_picture.h"   // map1223-82
namespace terrain_render {
using CreateTexture2D=HRESULT(STDMETHODCALLTYPE *)(ID3D11Device *,const D3D11_TEXTURE2D_DESC *,const D3D11_SUBRESOURCE_DATA *,ID3D11Texture2D **);
#ifndef NO_RUNTIME_LOG
static unsigned upload_calls;   // local268: UpdateSubresource calls of the current Present upload (under ctrl_lock there)
#endif
static void profile_upload(ID3D11DeviceContext *context,ID3D11Resource *resource,UINT subresource,
    const D3D11_BOX *box,const void *data,UINT pitch,UINT depth) {
#ifndef NO_RUNTIME_LOG
    ++upload_calls;
#endif
    TERRAIN_SCOPE(UploadNative);context->UpdateSubresource(resource,subresource,box,data,pitch,depth);
}
#ifndef SAN14_MULTI_TU   // split builds: tu_terrain_api.h
static constexpr unsigned CreateTexture2DSlot=5;
#endif
static constexpr unsigned MaxTables=4,MaxTextures=64,MaxBCTextures=4;
static SRWLOCK slot_lock=SRWLOCK_INIT,record_lock=SRWLOCK_INIT;
bool permitted=true;
static bool stopping=false;
struct DeviceSlot {
    void **table;
    CreateTexture2D original;
    ID3D11Device *keep;
    unsigned char bytes[16];
    bool published;
};
static DeviceSlot slots[MaxTables]={};
static bool early_attempted;
static void **early_table;
// Keep the system implementation loaded for process lifetime, including calls
// already inside our wrapper during restoration. No temporary device is kept.
static HMODULE early_library;
#ifndef NO_RUNTIME_LOG
struct TextureRecord {
    ID3D11Texture2D *address; // Non-owning identity, never dereferenced or released.
    UINT Width,Height,MipLevels,ArraySize;
    DXGI_FORMAT Format;
    D3D11_USAGE Usage;
    UINT BindFlags,CPUAccessFlags,MiscFlags;
    bool initial_data;
    DWORD thread_id;
    UINT first_words[4];
    UINT sys_mem_pitch;
};
static TextureRecord records[MaxTextures]={};
static unsigned record_count,bc_count;
static bool saw_2049;
static void **reported_tables[MaxTables]={};
static unsigned reported_count;
static bool bc_format(DXGI_FORMAT format) {
    return (format>=70 && format<=84) || (format>=94 && format<=99);
}
static bool target(const D3D11_TEXTURE2D_DESC &d) {
    // User 2026-10-29 local36: keep assets, exclude uninitialized render targets.
    return d.Width>=1024 && d.Height>=1024 && (!bc_format(d.Format) || d.Width>=4096);
}
#endif
bool active() {return enabled && terrain_core_group() && terrain_core_on() && !(mod_features.terrain_diag_mode & 2u);}
static constexpr unsigned CtrlSize=2049,CtrlPitch=CtrlSize*4,HexCount=48400,FrameLimit=256;
static constexpr unsigned kUploadPixels=16384;   // local144: stamped height pixels a frame (about 200 clustered cells)
static constexpr int RestoreOriginal=-1;
static constexpr double RowHeight=810.5997779422346; // sqrt(3)*468
static SRWLOCK ctrl_lock=SRWLOCK_INIT;
static ID3D11Texture2D *ctrl_texture;
static ID3D11Device *ctrl_device; // Texture owns the device lifetime.
// local39 live log: right after the BGRA asset, the render thread creates two
// 2049² R8G8B8A8_TYPELESS DEFAULT SRV|RT|UAV work textures without initial data
// and the ground shader samples those, not the asset. Mirror cells into them.
static constexpr unsigned MaxWork=2;
static ID3D11Texture2D *ctrl_work[MaxWork];
static unsigned ctrl_work_count;
// R3 (user 2026-10-29): same layout for height — R32 asset plus two R32 work textures.
static ID3D11Texture2D *height_texture,*height_work[MaxWork];
static ID3D11Device *height_device;
static unsigned height_work_count;
static std::vector<float> original_height,shadow_height;
// local55: diagnostic requires SOCEAN VS t0 plus fitting; release requires
// exactly one passing creation candidate. Originals remain byte-identical.
static constexpr unsigned MaskSize=2048,MaskPitch=MaskSize*4,MaxMasks=2;
struct WaterMask {
    ID3D11Texture2D *texture=nullptr;
    ID3D11Device *device=nullptr;
    std::vector<float> original,shadow;
};
static WaterMask water_masks[MaxMasks];
static ID3D11Texture2D *mask_work[MaxWork];
static unsigned mask_count,mask_work_count;
static int mask_selected=-1,mask_offset_x,mask_offset_z;
static float mask_scale=1;
static unsigned mask_model; // 0 nearest, 1 bilinear s=0, 2 bilinear s=0.5
static bool mask_overflow,mask_mirror_pending;
static bool mask_fit_attempted,mask_ready;
static float height_delta[HexCount]={},carve_delta[HexCount]={};
static bool cliff[HexCount]={};
// local209: ice on water (terrain 25 over 12/13/14/21/24). 1 = frozen hex; field_at blends it to find pixels near the ice.
static float ice_flag[HexCount]={};static unsigned ice_count;
// local208/209 (user 2026-11-16/17 "결빙타일이 너무 일괄적으로 높아서", "좀 더 낮춰야"): the ice surface, a little above the
// ocean-mask water level 450.
static constexpr float kIceSurface=480.0f;
// local382 (see local_change): each marked cell's terrains, whether it is an edit (local) and the scenario editor's own height on top;
// base_terrain = every cell's original terrain (terrain_edit sends it, edits correct their own cell).
static uint8_t base_terrain[HexCount],mark_terrain[HexCount],mark_original[HexCount];
static bool base_ready,mark_local[HexCount],heights_recompute,coast_dirty=true,coast_known;
// local392: an edit that makes water into ground (see ground_at): its pixels fill up to the cell's level instead of taking an offset.
static bool fill_on[HexCount];
// 2026-12-21 terrain-edit v2 step 5 (user 「성중심 옮겨도 성이 뚫어져나오는」, then 「이것도 같이해줘」): a local mark that makes a land cell a
// town, city, gate or port (15..18: the scenario editor's centre moves, kind changes and new places) is a pad. The cell keeps its ground
// material, and it and the pad cells joined to it stand flat at the median of their centre heights (pad_refresh_locked); ground_at blends
// toward that level by the pads' share of the soft weights (all of it within 200 of a pad centre, half at the edge to a plain cell, none
// beyond 700). The game seats the place's model from the height cache, which the editor clears after the marks (models::refit).
static bool pad_on[HexCount];
static float pad_level[HexCount];
// 2026-12-21 te1221 round 1 (user 「평지로 바꿨는데 높이가 자연스럽게 연결안돼」 with a picture of terraces): a local mark that turns
// mountain ground (ground_kind 2, the impassable 22·23 included) into flat ground is reshaped: its pixels take the smooth surface through
// the reshaped cells' target heights (local_change's estimate + the editor's height) plus a quarter of the original fine relief (the
// original minus its 5x5 mean), instead of the original mountain + one offset per cell. mark_flags: the editor's per-cell flags
// (terrain.marks marks_ex, service_contracts.h San14MarkFlags): edge softness (the kernel radius of the cell), pad forced / pads off.
static bool reshape_on[HexCount];
static uint8_t mark_flags[HexCount];
static unsigned wide_marks;   // cells with a wide edge: ground_at searches the 5x5 block while any
// te1221 round 2 (원작 지형 가져오기·붙이기, user 「진행해」): a land cell that takes the original relief and ground pattern of another cell
// (copy_src), raised by copy_level (the pasted group's level at its new place). Its pixels read the original at the same place around the
// source's centre (heights bilinear, ground pattern the nearest pixel); its edge blends like a shaped cell's. Water is never copied.
static bool copy_on[HexCount];
static uint16_t copy_src[HexCount];
static float copy_level[HexCount];
static short mark_offset[HexCount];
static float coast_height;
// te1222 terrain editing v3 (native_terrain_shape.inl): cells with a shape of their own. shape_word 0 = none, else the stored word with the
// top bit; corner_set -1 = none; touched = the cell's heights differ from the older rules; near_shape = within two rings of a shaped cell.
static constexpr uint32_t kNoShape=0xFFFFFFFFu;static constexpr float kUnknown=-1.0e30f;
static uint32_t shape_word[HexCount],cell_paint[HexCount];static uint8_t shape_fine[HexCount];
static bool bent[HexCount],may_sink[HexCount],near_shape[HexCount],shapes_live,hand_live,any_pads;
static std::vector<short> corner_set;static std::vector<uint32_t> dabs;static std::vector<float> left_centres,left_corners;
static std::vector<unsigned char> wet_now,shore_drawn,shore_first;static terrain_shape::Original originals;
static constexpr int kHeightOffsetMax=3000;
static std::vector<unsigned> original_ctrl,shadow_ctrl;
static signed char goals[HexCount]={};
static bool queued[HexCount]={},has_goal[HexCount]={},resync_needed,render_failed,present_install_requested,world_transition;
static unsigned short dirty_hex[HexCount]={};
static unsigned dirty_head,dirty_count;
static volatile LONG present_pending;
#ifndef NO_RUNTIME_LOG
static volatile LONG present_reported;
static ID3D11Texture2D *readback_texture;
static CreateTexture2D ctrl_create;
static bool readback_failed;
#endif

// 2026-12-23 map1223-37 (user 「렌더가 한줄씩 내려가서 오래걸렸음 (1-2분?)」): a load or the editor's marks that change at least kBulkCells
// cells are drawn in the next frame, all of them (bulk_locked), instead of 3 ms a frame. Set where a whole map is queued: a resync, the end
// of a load's or the editor's batch, a texture that is created after the marks. The season's changes during play keep the 3 ms budget.
static constexpr unsigned kBulkCells=1500;
static bool bulk_draw=true;   // the fixtures turn it off to compare
static bool bulk_due,bulk_ran;
static long long frame_budget_ms=3;   // of the cells one by one; a fixture that counts the cells of a frame lifts it (a busy PC ended the frame early)
static void whole_map_due_locked();
static volatile LONG batch_works;   // a batch of marks is being taken or worked out (another thread than the picture's)
namespace season_bake {static bool wants();static void frame(ID3D11DeviceContext *c);static bool mat_ready();}
namespace rapid_shade {static bool compare;static bool wants();static void drop();static void forget();static void say(unsigned hex,unsigned terrain,unsigned original_terrain);}   // native_terrain_shade.inl
static volatile LONG shade_pending;
namespace small_map {static bool due;static bool wants();static void drop();static unsigned call(void *bytes,unsigned size,unsigned how);}   // native_small_map.inl
namespace backdrop {static bool due;static bool wants();static void drop();static void marked_locked();static void surround(const unsigned char *cells,unsigned wide,unsigned high);static void paint(const char *text,unsigned size);}   // native_start_backdrop.inl
static void shade_due_locked() {InterlockedExchange(&shade_pending,rapid_shade::wants() || small_map::wants() || backdrop::wants()?1:0);}
bool needs_present() {return InterlockedCompareExchange(&present_pending,0,0)!=0 || InterlockedCompareExchange(&shade_pending,0,0)!=0 || season_bake::wants();}
static void publish_pending_locked() {
    InterlockedExchange(&present_pending,ctrl_texture && dirty_count && !render_failed?1:0);shade_due_locked();
}
// 2026-12-23 map1223-38 (user 「원작 관도대전시나리오에 저런게 섞여있음」): the queue is dropped at a world change, but a cell that is being
// given back has no goal any more, so nothing asked for it again and the left map stayed on the screen (the textures live as long as the
// program). The dropped cells are remembered and queued again by the next resync.
static bool retained[HexCount];
static void retain_pending_locked() {for(unsigned i=0;i<dirty_count;++i)retained[dirty_hex[(dirty_head+i)%HexCount]]=true;}
static void clear_queue_locked() {
    memset(queued,0,sizeof(queued));dirty_head=dirty_count=0;
    publish_pending_locked();
}
// R1d (user 2026-11-13 "재해 타일"): season disasters paint a material over the cell (no height, cliff or tree change) and
// give it back when the disaster ends. It sits above the terrain_edit goal, which shows again once the season layer clears.
static short season_goal[HexCount]={};   // up to 255: R2 adds materials 240..243
static bool season_has[HexCount]={};
static int cell_goal(unsigned hex) {return season_has[hex]?season_goal[hex]:has_goal[hex]?goals[hex]:RestoreOriginal;}
static void clear_shapes_locked();
static void clear_targets_locked() {
    memset(season_goal,0,sizeof(season_goal));memset(season_has,0,sizeof(season_has));
    memset(goals,0,sizeof(goals));memset(has_goal,0,sizeof(has_goal));memset(height_delta,0,sizeof(height_delta));
    memset(carve_delta,0,sizeof(carve_delta));memset(cliff,0,sizeof(cliff));memset(ice_flag,0,sizeof(ice_flag));ice_count=0;
    memset(mark_local,0,sizeof(mark_local));memset(mark_offset,0,sizeof(mark_offset));memset(fill_on,0,sizeof(fill_on));
        memset(pad_on,0,sizeof(pad_on));memset(pad_level,0,sizeof(pad_level));
        memset(reshape_on,0,sizeof(reshape_on));memset(mark_flags,0,sizeof(mark_flags));wide_marks=0;memset(copy_on,0,sizeof(copy_on));
    clear_shapes_locked();any_pads=false;rapid_shade::forget();small_map::due=backdrop::due=true;
    world_transition=false;clear_queue_locked();memset(retained,0,sizeof(retained));bulk_due=false;
}
static void whole_map_due_locked() {if(dirty_count>=kBulkCells) {bulk_due=true;backdrop::marked_locked();}}
static void enqueue_locked(unsigned hex) {
    if(!queued[hex]) {
        dirty_hex[(dirty_head+dirty_count)%HexCount]=static_cast<unsigned short>(hex);
        queued[hex]=true;++dirty_count;
    }
}
static void enqueue_around_locked(unsigned hex);   // 2026-12-05 natural edges: the cell and its neighbours (below)
static void discard_ctrl_locked() {
#ifndef NO_RUNTIME_LOG
    if(readback_texture){readback_texture->Release();readback_texture=nullptr;}
    ctrl_create=nullptr;readback_failed=false;
#endif
    for(unsigned i=0;i<ctrl_work_count;++i){ctrl_work[i]->Release();ctrl_work[i]=nullptr;}
    ctrl_work_count=0;
    if(ctrl_texture){ctrl_texture->Release();ctrl_texture=nullptr;}
    ctrl_device=nullptr;original_ctrl.clear();shadow_ctrl.clear();std::vector<unsigned char>().swap(wet_now);publish_pending_locked();
}
static void discard_height_locked() {
    for(unsigned i=0;i<height_work_count;++i){height_work[i]->Release();height_work[i]=nullptr;}
    height_work_count=0;
    if(height_texture){height_texture->Release();height_texture=nullptr;}
    height_device=nullptr;original_height.clear();shadow_height.clear();originals=terrain_shape::Original();std::vector<unsigned char>().swap(wet_now);
    std::fill(left_centres.begin(),left_centres.end(),kUnknown);std::fill(left_corners.begin(),left_corners.end(),kUnknown);
}
static void discard_mask_candidate_locked(WaterMask &m) {
    if(m.texture)m.texture->Release();
    m.texture=nullptr;m.device=nullptr;
    std::vector<float>().swap(m.original);std::vector<float>().swap(m.shadow);
}
static void discard_masks_locked() {
    for(auto &m:water_masks)discard_mask_candidate_locked(m);
    for(auto &w:mask_work)if(w){w->Release();w=nullptr;}
    mask_count=mask_work_count=0;mask_selected=-1;mask_fit_attempted=mask_ready=false;mask_overflow=mask_mirror_pending=false;
}
// Median hex-centre height per terrain in the shipped heightmap (MapExCe × tex[0],
// 2026-10-29). Regional elevation varies widely, so only differences are applied.
static float terrain_height(unsigned terrain) {
    static constexpr float table[26]={-1,786,810,803,773,807,850,840,1166,1447,1528,1243,625,318,78,
        -1,-1,-1,-1,2072,705,139,-1,-1,67,786};   // local137: 25 「결빙」 stands like 평지
    return terrain<26?table[terrain]:-1.0f;
}
static float height_change(unsigned terrain,unsigned original_terrain) {
    float to=terrain_height(terrain),from=terrain_height(original_terrain);
    if(terrain==20 || terrain==original_terrain || to<0 || from<0)return 0.0f;
    // User 2026-10-29: water-to-water edits rose above the river surface; keep the bed.
    auto water=[](unsigned t) {return t==12 || t==13 || t==14 || t==21 || t==24;};
    if(water(terrain) && water(original_terrain))return 0.0f;
    // local208: ice on water rises only to kIceSurface, not to plain height 786 (height_at also caps each pixel).
    if(terrain==25 && water(original_terrain)) {const float d=kIceSurface-from;return d<30.0f?0.0f:d;}
    float delta=to-from;return std::fabs(delta)<30.0f?0.0f:delta;
}
static bool water_terrain(unsigned t) {return t==12 || t==13 || t==14 || t==21 || t==24;}
// User 2026-10-29: the ocean HeightMask (VS t0, level 450) is the ground plus a
// per-terrain carve; medians of (mask-ground) at original hex centres. Rapids'
// rough water comes from this depth, not from the ground or material maps.
static float carve(unsigned terrain) {
    switch(terrain) {
        case 12:return -1785.0f;case 13:return -1518.0f;case 21:return -3266.0f;case 20:return -932.0f;
        default:return 0.0f;
    }
}
static constexpr int kPlaceMaterial=2;   // the trodden ground of a place
static int material(unsigned terrain) {
    switch(terrain) {
        case 1:case 25:return 0;case 3:return 1;case 2:return 2;   // local137: 25 「결빙」 (the season ice paint goes over it)
        case 5:case 6:return 4;
        case 8:case 9:case 10:case 11:return 5;
        case 19:return 6;
        case 20:return 6; // Cliff: inferred, not live-game verified.
        case 4:return 7;case 7:return 8;
        case 12:case 13:case 14:case 24:return 9;
        case 21:return 9; // Rapids: inferred, not live-game verified.
        default:return -2;
    }
}
static void cpu_cell_locked(unsigned hex);
static void refresh_cliffs_locked(unsigned hex);
// local142 (user 2026-11-14 "결빙 해제될때 좀느리더라고"; profile: 300-500 cells a day took up to 150 ms): a batch of marks
// (season flood / ice) only stamps the +/-11 pixel box of each cell; end_batch() works out every stamped pixel once (neighbouring
// cells shared each pixel about nine times) and publishes once. The final heights depend only on the final cell arrays, so the
// result is the same as marking the cells one by one.
static bool batching;static std::vector<unsigned char> batch_dirty;static unsigned batch_l,batch_t,batch_r,batch_b,batch_depth;static void touches_settle_locked();
static bool season_cause;   // the cell being marked is flood water or ice: whatever it redraws around it is the season's too (ctrl_lock held)
static void cpu_stamp_locked(unsigned hex);
static void cpu_or_stamp_locked(unsigned hex) {if(batching)cpu_stamp_locked(hex);else cpu_cell_locked(hex);}
static void cpu_pixels_locked();
// local385 (advisor on local382: at a load the scenario editor writes its tiles before its marks, so the base snapshot can hold the painted
// values and every replayed mark moved a base): inside a batch a local mark that moves a base, and every local mark after it, takes the
// plain height for now; end_batch() works out every edit's local height once (refresh_all_local_locked) before the pixels.
static bool batch_recompute;
#ifndef NO_RUNTIME_LOG
static void log_cliff_locked(unsigned hex);
#endif
static float cell_delta_locked(unsigned hex);
static void recompute_near_locked(unsigned hex);
// UI/save host caller only. No game pointer crosses into the renderer.
// local382: local = an edit (부동산 개발, the scenario editor): its height follows the ground around it (local_change) and its original
// terrain is the cell's base terrain; floods and ice pass false (height_change as before). offset = the scenario editor's own height.
static bool water_now(unsigned hex);
static void forget_left_locked(unsigned hex);static void touch_around_locked(unsigned hex);static void redraw_around_locked(unsigned hex);
static void pad_refresh_locked(unsigned hex,bool all=false);
static int ground_kind(unsigned t);
static void mark(unsigned hex,unsigned terrain,unsigned original_terrain,bool local=true,int offset=0,unsigned flags=0,uint32_t copy=0) {
    if(hex>=HexCount || !active())return;
#ifdef SAN14_TERRAIN_TREES_INCLUDED
    struct Hold {Hold() {terrain_trees::hold(true);}~Hold() {terrain_trees::hold(false);}} trees_wait;   // map1223-59: this cell's ground first
    terrain_trees::mark(hex,terrain,original_terrain,local);
#endif
    if(!local)flags=0;
    // step 5 (see pad_on): a place made on land keeps the cell's ground material. te1221 round 1: the editor can force a pad on an
    // original place (San14MarkPadForce, 「성 터 다시 평평하게」) or turn the automatic pads off (San14MarkPadOff, 「성 터 평평하게」 off).
    const bool place=terrain>=15 && terrain<=18 && !water_terrain(original_terrain);
    const bool pad=local && place && !(flags&8u) && (terrain!=original_terrain || (flags&4u));
    // map1223-61: a cell of a map preset shows another cell's ground (its shape names the source): that ground's own pattern, not what lay here
    const uint32_t own=shape_word[hex]?terrain_shape::cell_source(shape_word[hex]&0x3FFFFFFFu):terrain_shape::NoSource;const bool moved=local && own<HexCount && own!=hex;
    int goal=moved?(terrain>=15 && terrain<=18?kPlaceMaterial:material(terrain)):terrain==original_terrain || pad?RestoreOriginal:material(terrain);
    if(goal<-1)return;
    AcquireSRWLockExclusive(&ctrl_lock);
    // before_world_change precedes terrain_edit's CPU rollback. Those original
    // notifications must not erase the next-load targets requested by R2b.
    if(!render_failed && !(world_transition && goal==RestoreOriginal && !pad)) {   // step 5: a pad is no rollback
        season_cause=!local;
        const bool was_water=water_now(hex);   // local397: the fill cells around re-read only when this changes
        goals[hex]=static_cast<signed char>(goal);has_goal[hex]=true;
        mark_terrain[hex]=static_cast<uint8_t>(terrain);mark_original[hex]=static_cast<uint8_t>(original_terrain);mark_local[hex]=local;
        mark_offset[hex]=static_cast<short>(offset<-kHeightOffsetMax?-kHeightOffsetMax:offset>kHeightOffsetMax?kHeightOffsetMax:offset);
        fill_on[hex]=local && terrain!=original_terrain && water_terrain(original_terrain) && !water_terrain(terrain) && terrain!=20 && terrain!=25 &&
            terrain_height(terrain)>=0;   // local392: water made ground (ground_kind != 0)
        const bool base_moved=local && base_ready && base_terrain[hex]!=original_terrain;
        if(local) {base_terrain[hex]=static_cast<uint8_t>(original_terrain);rapid_shade::say(hex,terrain,original_terrain);small_map::due=backdrop::due=true;}
        if(base_moved)coast_dirty=true;
        if(batching && local && (base_moved || batch_recompute)) {batch_recompute=true;height_delta[hex]=height_change(terrain,original_terrain)+static_cast<float>(mark_offset[hex]);}
        else height_delta[hex]=cell_delta_locked(hex);
        carve_delta[hex]=terrain==original_terrain?0.0f:carve(terrain)-carve(original_terrain);
        cliff[hex]=terrain==20 && original_terrain!=20;
        {auto water=[](unsigned t) {return t==12 || t==13 || t==14 || t==21 || t==24;};
         const float ice=terrain==25 && water(original_terrain)?1.0f:0.0f;
         if(ice!=ice_flag[hex]) {ice_count+=ice>0?1u:0u;ice_count-=ice>0?0u:1u;ice_flag[hex]=ice;}}
#ifndef NO_RUNTIME_LOG
        if(cliff[hex] && !batching)log_cliff_locked(hex);   // map1223-53: 24,000 lines at one load
#endif
        const bool was_pad=pad_on[hex];pad_on[hex]=pad;if(pad)any_pads=true;
        reshape_on[hex]=local && terrain!=original_terrain && !pad && ground_kind(terrain)==1 && ground_kind(original_terrain)==2;   // te1221
        {   // te1221 round 2: copy = the editor's source word + 1 (0 none): low 16 bits the source cell, high 16 bits the signed level
            const uint32_t word=copy?copy-1u:0u;const unsigned src=word&0xFFFFu;
            copy_on[hex]=local && copy && !pad && src<HexCount && src!=hex && !water_terrain(terrain) && !water_terrain(original_terrain) &&
                !(base_ready && water_terrain(base_terrain[src]));
            copy_src[hex]=static_cast<uint16_t>(copy_on[hex]?src:0u);copy_level[hex]=copy_on[hex]?static_cast<float>(static_cast<int16_t>(word>>16)):0.0f;
        }
        const bool own_shape=shape_word[hex]!=0;
        if(own_shape) {   // te1222: the handles give the height; the older rules see plain ground here
            height_delta[hex]=0;carve_delta[hex]=0;cliff[hex]=false;fill_on[hex]=false;reshape_on[hex]=false;copy_on[hex]=false;copy_level[hex]=0;mark_offset[hex]=0;flags&=~51u;
        }
        if((mark_flags[hex]&3u)==2u)--wide_marks;
        mark_flags[hex]=static_cast<uint8_t>(flags);
        if((flags&3u)==2u)++wide_marks;
        if(pad || was_pad)pad_refresh_locked(hex);   // step 5: this cell's group takes its level before the cell's pixels
        if(shapes_live) {forget_left_locked(hex);touch_around_locked(hex);if(bent[hex] || near_shape[hex])redraw_around_locked(hex);}
        cpu_or_stamp_locked(hex);
        enqueue_around_locked(hex);   // 2026-12-05: neighbours' pixels may read this cell
        if(local && water_now(hex)!=was_water) {   // local396: the fill cells within two rings read this cell's water state (their shore distance)
            // local397 (user 2026-12-05 「7칸은 렉이 안걸리는데 1칸 평지로 덮는건 조금 지연이 있네」): a single mark is no batch, so every fill
            // cell around wrote its own 23x23 CPU box (up to 24 overlapping boxes); they now stamp once and write the union of pixels.
            const bool outer=batching;batching=true;
            const int row=static_cast<int>(hex/220),col=static_cast<int>(hex%220);
            for(int r=row-2;r<=row+2;++r)for(int k=col-2;k<=col+2;++k) {
                if(r<0 || r>=220 || k<0 || k>=220)continue;
                const unsigned n=static_cast<unsigned>(r*220+k);
                if(n!=hex && has_goal[n] && fill_on[n]) {cpu_or_stamp_locked(n);enqueue_locked(n);}
            }
            batching=outer;if(!outer)cpu_pixels_locked();
        }
        refresh_cliffs_locked(hex);
        if(base_moved && !batching)recompute_near_locked(hex);   // the cells around read this cell's original terrain (a batch: end_batch)
        season_cause=false;
        if(!batching)publish_pending_locked();
    }
    ReleaseSRWLockExclusive(&ctrl_lock);
}
// R1d: game thread, right after the season rules' day. kind(cell) -> 0 none, 1 burning, 2 landslide, 3 flood, 4 burnt,
// 5 shaken, 6 mud, 7 drought crack; nullptr clears the whole layer (feature off = original). Materials reuse the map's own:
// 0 plain, 1 sand, 2 road, 4 forest, 5 mountain, 6 rock, 7 marsh, 8 poison marsh, 9 water. Returns the cells changed.
unsigned season_sync(int (__cdecl *kind)(int)) {
    // local133: kind 8 river ice (the cell is made 평지 by terrain_edit::flood_sync) - rock until our ice material is ready
    static const short paint[9]={RestoreOriginal,8,6,7,6,2,7,1,6};
    // R2 (user 2026-11-13 "에셋 확장"): our own materials once the arrays and the table carry them - 240 burnt, 241 mud,
    // 242 rubble, 243 cracked earth (fire -> burnt, landslide -> rubble, flood / mud -> mud, burnt -> burnt, quake / drought -> cracked).
    static const short paint_new[9]={RestoreOriginal,240,242,241,240,243,241,243,244};
    const short *paint_table=season_bake::mat_ready()?paint_new:paint;
    if(!kind && !active())return 0;
    unsigned changed=0;
    AcquireSRWLockExclusive(&ctrl_lock);
    if(!render_failed && !world_transition) {
        for(unsigned hex=0;hex<HexCount;++hex) {
            int k=kind && active()?kind(static_cast<int>(hex)):0;
            short goal=k>0 && k<9?paint_table[k]:static_cast<short>(RestoreOriginal);
            bool has=goal!=RestoreOriginal;
            if(has==season_has[hex] && (!has || goal==season_goal[hex]))continue;
            season_has[hex]=has;season_goal[hex]=has?goal:0;enqueue_around_locked(hex);++changed;
        }
        if(changed)publish_pending_locked();
    }
    ReleaseSRWLockExclusive(&ctrl_lock);
    return changed;
}
#ifndef NO_RUNTIME_LOG
// local156 probe (user 2026-11-14 "겨울 두번동안 황하에서 결빙 못봤어"): one cell's render state - bit 0 has_goal, 8..15 goal,
// 16 season_has, 20..31 season_goal (244 = ice); the height change in the second value.
static unsigned probe_cell(unsigned hex,int *height) {
    if(hex>=HexCount)return 0;
    if(height)*height=static_cast<int>(height_delta[hex]);
    return (has_goal[hex]?1u:0u)|(static_cast<unsigned>(static_cast<uint8_t>(goals[hex]))<<8)|((season_has[hex]?1u:0u)<<16)|
        ((static_cast<unsigned>(season_goal[hex])&0xFFFu)<<20)|(season_bake::mat_ready()?2u:0u);   // bit 1: our materials ready
}
#endif
static void cell_refresh_locked(unsigned hex);
static bool refresh_all_local_locked();
static unsigned ctrl_owner(int x,int z);
// Invoked only by terrain_edit's existing UI/load-host paths. First queue raw
// asset restoration of old targets; the current sidecar list overrides these.
static bool take_ui_work(bool &install_present) {
    install_present=false;
    AcquireSRWLockExclusive(&ctrl_lock);
    bool resync=ctrl_texture && !render_failed && resync_needed;
    world_transition=false;
    if(resync) {
        resync_needed=false;retain_pending_locked();clear_queue_locked();
        for(unsigned hex=0;hex<HexCount;++hex)if(retained[hex])enqueue_locked(hex);
        memset(retained,0,sizeof(retained));
        // map1223-47: the heights once at the end; each cell wrote its own 23x23 box (45,000 cells: 13 s at the load after 지도시험 2).
        const bool outer=batching;batching=true;
        if(shapes_live || hand_live) {   // te1222: the shaped cells' neighbours have no goal of their own
            touches_settle_locked();
            std::vector<unsigned> drawn;for(unsigned hex=0;hex<HexCount;++hex)if(bent[hex] || near_shape[hex] || cell_paint[hex])drawn.push_back(hex);
            for(size_t i=0;i<dabs.size();++i)if(dabs[i]) {
                const unsigned o=ctrl_owner(static_cast<int>(i%terrain_shape::DabWide)*3+1,static_cast<int>(i/terrain_shape::DabWide)*2);if(o<HexCount)drawn.push_back(o);
            }
            clear_shapes_locked();for(unsigned hex:drawn) {cpu_or_stamp_locked(hex);enqueue_around_locked(hex);}
        }
        for(unsigned hex=0;hex<HexCount;++hex)if(has_goal[hex]) {
            goals[hex]=RestoreOriginal;has_goal[hex]=false;height_delta[hex]=0.0f;carve_delta[hex]=0.0f;cliff[hex]=false;if(ice_flag[hex]>0){ice_flag[hex]=0;--ice_count;}cpu_or_stamp_locked(hex);enqueue_around_locked(hex);
        }
        memset(mark_local,0,sizeof(mark_local));memset(mark_offset,0,sizeof(mark_offset));memset(fill_on,0,sizeof(fill_on));
        memset(pad_on,0,sizeof(pad_on));memset(pad_level,0,sizeof(pad_level));
        memset(reshape_on,0,sizeof(reshape_on));memset(mark_flags,0,sizeof(mark_flags));wide_marks=0;memset(copy_on,0,sizeof(copy_on));
        clear_shapes_locked();any_pads=false;rapid_shade::forget();small_map::due=backdrop::due=true;
        batching=outer;if(!outer)cpu_pixels_locked();
        whole_map_due_locked();
        if(!original_height.empty())heights_recompute=false;   // the caller marks every cell again next, with the heights
        publish_pending_locked();
    } else if(ctrl_texture && !render_failed && heights_recompute && !original_height.empty()) {
        // local382: the ground heights came after the marks (or a new height asset): the edits' local heights again
        heights_recompute=false;coast_dirty=true;
        refresh_all_local_locked();whole_map_due_locked();
    }
    if(ctrl_texture && !render_failed && !present_install_requested) {
        present_install_requested=true;install_present=true;
    }
    ReleaseSRWLockExclusive(&ctrl_lock);
    return resync;
}
// local382: terrain_edit's UI caller, right after a resync and until the first one arrives: every cell's original terrain (its tile
// value, or the original an edit / editor cell / flood noted). The edits marked so far keep their own original and take new heights.
static unsigned small_map_call(void *bytes,unsigned size,unsigned how) {   // map1223-62: terrain.marks small_map, game UI thread
    AcquireSRWLockExclusive(&ctrl_lock);unsigned r=0;
    try {r=render_failed?0u:small_map::call(bytes,size,how);shade_due_locked();} catch(...) {r=0;}
    ReleaseSRWLockExclusive(&ctrl_lock);return r;
}
static void backdrop_picture(const char *text,unsigned size) {   // map1223-82: terrain.marks picture, game UI thread
    AcquireSRWLockExclusive(&ctrl_lock);
    try {if(!render_failed)backdrop::paint(text,size);shade_due_locked();} catch(...) {}
    ReleaseSRWLockExclusive(&ctrl_lock);
}
static void backdrop_call(const uint8_t *cells,unsigned wide,unsigned high) {   // map1223-73: terrain.marks around, game UI thread
    AcquireSRWLockExclusive(&ctrl_lock);
    try {if(!render_failed)backdrop::surround(cells,wide,high);shade_due_locked();} catch(...) {}
    ReleaseSRWLockExclusive(&ctrl_lock);
}
static void set_base_terrain(const uint8_t *values) {
    AcquireSRWLockExclusive(&ctrl_lock);
    memcpy(base_terrain,values,sizeof(base_terrain));
    for(unsigned hex=0;hex<HexCount;++hex)if(has_goal[hex] && mark_local[hex])base_terrain[hex]=mark_original[hex];
    base_ready=true;coast_dirty=true;rapid_shade::compare=true;
    if(!render_failed)refresh_all_local_locked();
    shade_due_locked();
    ReleaseSRWLockExclusive(&ctrl_lock);
}
static bool base_known() {AcquireSRWLockShared(&ctrl_lock);const bool known=base_ready;ReleaseSRWLockShared(&ctrl_lock);return known;}
static bool control_desc(const D3D11_TEXTURE2D_DESC *d,const D3D11_SUBRESOURCE_DATA *initial) {
    return d && d->Width==CtrlSize && d->Height==CtrlSize && d->Format==DXGI_FORMAT_B8G8R8A8_TYPELESS &&
        d->MipLevels==1 && d->ArraySize==1 && d->Usage==D3D11_USAGE_IMMUTABLE &&
        d->BindFlags==D3D11_BIND_SHADER_RESOURCE && !d->CPUAccessFlags && !d->MiscFlags &&
        d->SampleDesc.Count==1 && !d->SampleDesc.Quality &&
        initial && initial[0].pSysMem && initial[0].SysMemPitch>=CtrlPitch;
}
static bool work_desc(const D3D11_TEXTURE2D_DESC *d,const D3D11_SUBRESOURCE_DATA *initial) {
    return d && d->Width==CtrlSize && d->Height==CtrlSize && d->Format==DXGI_FORMAT_R8G8B8A8_TYPELESS &&
        d->MipLevels==1 && d->ArraySize==1 && d->Usage==D3D11_USAGE_DEFAULT &&
        d->BindFlags==(D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET|D3D11_BIND_UNORDERED_ACCESS) &&
        !d->CPUAccessFlags && d->SampleDesc.Count==1 && !(initial && initial[0].pSysMem);
}
static bool height_desc(const D3D11_TEXTURE2D_DESC *d,const D3D11_SUBRESOURCE_DATA *initial) {
    return d && d->Width==CtrlSize && d->Height==CtrlSize && d->Format==DXGI_FORMAT_R32_TYPELESS &&
        d->MipLevels==1 && d->ArraySize==1 && d->Usage==D3D11_USAGE_IMMUTABLE &&
        d->BindFlags==D3D11_BIND_SHADER_RESOURCE && !d->CPUAccessFlags && !d->MiscFlags &&
        d->SampleDesc.Count==1 && initial && initial[0].pSysMem && initial[0].SysMemPitch>=CtrlPitch;
}
static bool height_work_desc(const D3D11_TEXTURE2D_DESC *d,const D3D11_SUBRESOURCE_DATA *initial) {
    return d && d->Width==CtrlSize && d->Height==CtrlSize && d->Format==DXGI_FORMAT_R32_TYPELESS &&
        d->MipLevels==1 && d->ArraySize==1 && d->Usage==D3D11_USAGE_DEFAULT &&
        d->BindFlags==(D3D11_BIND_SHADER_RESOURCE|D3D11_BIND_RENDER_TARGET|D3D11_BIND_UNORDERED_ACCESS) &&
        !d->CPUAccessFlags && d->SampleDesc.Count==1 && !(initial && initial[0].pSysMem);
}
static bool mask_desc(const D3D11_TEXTURE2D_DESC *d,const D3D11_SUBRESOURCE_DATA *initial) {
    return d && d->Width==MaskSize && d->Height==MaskSize && d->Format==DXGI_FORMAT_R32_TYPELESS &&
        d->MipLevels==1 && d->ArraySize==1 && d->Usage==D3D11_USAGE_IMMUTABLE &&
        d->BindFlags==D3D11_BIND_SHADER_RESOURCE && !d->CPUAccessFlags && !d->MiscFlags &&
        d->SampleDesc.Count==1 && !d->SampleDesc.Quality &&
        initial && initial[0].pSysMem && initial[0].SysMemPitch>=MaskPitch;
}
static bool mask_work_desc(const D3D11_TEXTURE2D_DESC *d,const D3D11_SUBRESOURCE_DATA *initial) {
    return d && d->Width==MaskSize && d->Height==MaskSize &&
        (d->Format==DXGI_FORMAT_R32_TYPELESS || d->Format==DXGI_FORMAT_R32_FLOAT) &&
        d->MipLevels==1 && d->ArraySize==1 && d->Usage==D3D11_USAGE_DEFAULT &&
        (d->BindFlags&D3D11_BIND_SHADER_RESOURCE) &&
        (d->BindFlags&(D3D11_BIND_RENDER_TARGET|D3D11_BIND_UNORDERED_ACCESS)) &&
        !d->CPUAccessFlags && !d->MiscFlags && d->SampleDesc.Count==1 && !d->SampleDesc.Quality &&
        !(initial && initial[0].pSysMem);
}
static float mask_median(std::vector<float> &values) {
    auto middle=values.begin()+values.size()/2;
    std::nth_element(values.begin(),middle,values.end());return *middle;
}
// local55 (user 2026-10-29): ground-space errors, independent of shader UV zw.
struct MaskFit {
    float score=1e30f,median=1e30f,tail=1e30f,scale=1,spread=0;
    int dx=0,dz=0;unsigned model=0;float inliers=0;
};
static float sample_ground(const std::vector<float> &data,int x,int z,unsigned model) {
    size_t at=static_cast<size_t>(z)*CtrlSize+x;
    if(model!=2)return data[at];
    return (data[at]+data[at+1]+data[at+CtrlSize]+data[at+CtrlSize+1])*0.25f;
}
// User 2026-10-29 local56: water hexes are carved 900-3300 below the ground,
// so fit on inliers (|mask-ground|<200) only. The 4856 dump gave offset (+1,+1),
// inlier median 15 and 90% 118, with about 85% of samples inside.
static bool mask_acceptable(float median,float tail,float spread,float inliers) {
    return spread>=50 && inliers>=0.6f && median<=40.0f && tail<=200.0f;
}
static void use_mask_fit(const MaskFit &fit) {
    mask_offset_x=fit.dx;mask_offset_z=fit.dz;mask_scale=fit.scale;mask_model=fit.model;
}
static bool fit_mask_locked(WaterMask &m,const float *uv,unsigned &error,MaskFit *result=nullptr) {
    TERRAIN_SCOPE(MaskFit);
    (void)uv;error=0xffffffffu;
    if(original_height.size()!=static_cast<size_t>(CtrlSize)*CtrlSize ||
       m.original.size()!=static_cast<size_t>(MaskSize)*MaskSize)return false;
    MaskFit best;
    for(unsigned model=0;model<1;++model) {
        MaskFit model_best;model_best.model=model;
        for(int dz=-8;dz<=8;++dz)for(int dx=-8;dx<=8;++dx) {
            std::vector<float> ratios,errors,grounds;
            ratios.reserve(324);errors.reserve(324);grounds.reserve(324);
            for(unsigned z=16;z<MaskSize-16;z+=113)for(unsigned x=16;x<MaskSize-16;x+=113) {
                float ground=sample_ground(original_height,static_cast<int>(x)+dx,static_cast<int>(z)+dz,model);
                float value=m.original[static_cast<size_t>(z)*MaskSize+x];
                if(!std::isfinite(ground) || !std::isfinite(value))return false;
                grounds.push_back(ground);
                if(std::fabs(ground)>50 && std::fabs(value-ground)<200)ratios.push_back(value/ground);
            }
            if(ratios.size()<150)continue;
            float scale=mask_median(ratios);
            if(!std::isfinite(scale) || scale<0.01f || scale>100)continue;
            if(std::fabs(scale-1)<0.0001f)scale=1;
            size_t i=0;
            for(unsigned z=16;z<MaskSize-16;z+=113)for(unsigned x=16;x<MaskSize-16;x+=113) {
                float e=std::fabs(m.original[static_cast<size_t>(z)*MaskSize+x]/scale-grounds[i++]);
                if(e<200)errors.push_back(e);
            }
            if(errors.size()<150)continue;
            float inliers=static_cast<float>(errors.size())/static_cast<float>(grounds.size());
            float median=mask_median(errors);
            std::sort(errors.begin(),errors.end());float tail=errors[errors.size()*9/10];
            float score=median+tail*0.25f;
            if(score<model_best.score) {
                auto bounds=std::minmax_element(grounds.begin(),grounds.end());
                model_best={score,median,tail,scale,*bounds.second-*bounds.first,dx,dz,model,inliers};
            }
        }
#ifndef NO_RUNTIME_LOG
        if(model_best.score<1e29f)log_event("water_mask_fit2",model*1000+(model_best.dx+16)*32+(model_best.dz+16),
            static_cast<unsigned>(model_best.median*10),static_cast<unsigned>(model_best.tail*10));
#endif
        if(model_best.score<best.score)best=model_best;
    }
    if(best.score>=1e29f)return false;
    error=static_cast<unsigned>(best.median);use_mask_fit(best);
    if(result)*result=best;
    return mask_acceptable(best.median,best.tail,best.spread,best.inliers);
}
static void queue_mask_targets_locked() {
    for(unsigned hex=0;hex<HexCount;++hex)if(has_goal[hex])enqueue_around_locked(hex);
    whole_map_due_locked();publish_pending_locked();
}
#ifndef NO_RUNTIME_LOG
static bool mask_dump_attempted; // Once per process, even if the fit is rejected.
static bool write_mask_raw(const wchar_t *directory,const wchar_t *name,const std::vector<float> &data) {
    wchar_t path[MAX_PATH]={};
    if(swprintf_s(path,L"%s\\%s_%lu.bin",directory,name,GetCurrentProcessId())<0)return false;
    HANDLE file=CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    DWORD written=0,bytes=static_cast<DWORD>(data.size()*sizeof(float));
    bool ok=WriteFile(file,data.data(),bytes,&written,nullptr) && written==bytes;
    CloseHandle(file);return ok;
}
static void dump_mask_locked(const WaterMask &m) {
    if(mask_dump_attempted || original_height.empty())return;
    mask_dump_attempted=true;
    // local217 (user 2026-11-17 "덤프 끄기"): the pair (33 MB) was written on the render thread minutes into play and
    // hitched the game in every diagnostic build. It now runs only with [diagnostics] water_diag=1 (물살 렌더 진단, off).
#if defined(TERRAIN_MASK_DUMP_FIXTURE)
#elif defined(SAN14_WATER_DIAG_INCLUDED)
    if(!water_diag::wanted())return;
#else
    return;
#endif
    // One synchronous pair on the confirming render caller. No worker can race
    // DLL unload or retain live game pointers; these are untouched CPU originals.
    wchar_t directory[MAX_PATH]={};
#ifdef TERRAIN_MASK_DUMP_FIXTURE
    GetCurrentDirectoryW(MAX_PATH,directory);
#else
    DWORD length=GetModuleFileNameW(nullptr,directory,MAX_PATH);
    if(!length || length>=MAX_PATH)return;
    wchar_t *slash=wcsrchr(directory,L'\\');if(!slash)return;*slash=0;
    if(wcscat_s(directory,L"\\AI_TacticsMod"))return;
    if(wcscat_s(directory,L"\\data"))return;CreateDirectoryW(directory,nullptr);
    if(wcscat_s(directory,L"\\performance"))return;CreateDirectoryW(directory,nullptr);
#endif
    bool mask_ok=write_mask_raw(directory,L"water_mask",m.original);
    bool ground_ok=write_mask_raw(directory,L"ground_height",original_height);
    log_event("water_mask_dump",mask_ok?1:0,ground_ok?1:0,GetCurrentProcessId());
}
#endif
#ifndef NO_RUNTIME_LOG
// 2026-12-04 (user 「원작은 어떻게 평지 - 대하를 자연스럽게 연결하지?」 -> 「진단덤프 넣어줘」): the shipped control map (2049x2049 BGRA asset
// bytes, the ground material per pixel) once, to read offline how the original blends two materials along banks (which bytes hold the
// second material and the weight). Diagnostic builds only. Written by its own thread from a copy (no render-thread hitch, local217) as
// AI_TacticsMod\data\performance\terrain_ctrl.bin with CREATE_NEW: an existing file is kept, so it is written once, not every launch.
struct DumpJob {std::vector<uint8_t> bytes;wchar_t name[32];unsigned tag;};
static void dump_once(const void *data,size_t bytes,const wchar_t *name,unsigned tag) {
    {   // the game only: a fixture builds these maps too
        wchar_t host[MAX_PATH]={};const DWORD n=GetModuleFileNameW(nullptr,host,MAX_PATH);const wchar_t *exe=n && n<MAX_PATH?wcsrchr(host,L'\\'):nullptr;
        if(!exe || _wcsnicmp(exe+1,L"SAN14",5))return;
    }
    auto *job=new(std::nothrow) DumpJob;if(!job)return;
    try {job->bytes.assign(static_cast<const uint8_t *>(data),static_cast<const uint8_t *>(data)+bytes);if(wcscpy_s(job->name,name)) {delete job;return;}job->tag=tag;}
    catch(...) {delete job;return;}
    HANDLE thread=CreateThread(nullptr,0,[](LPVOID arg)->DWORD {
        DumpJob *j=static_cast<DumpJob *>(arg);
        wchar_t path[MAX_PATH]={};bool ok=false;
        DWORD length=GetModuleFileNameW(nullptr,path,MAX_PATH);
        wchar_t *slash=length && length<MAX_PATH?wcsrchr(path,L'\\'):nullptr;
        if(slash) {
            *slash=0;
            if(!wcscat_s(path,L"\\AI_TacticsMod\\data")) {CreateDirectoryW(path,nullptr);
                if(!wcscat_s(path,L"\\performance")) {CreateDirectoryW(path,nullptr);
                    if(!wcscat_s(path,L"\\") && !wcscat_s(path,j->name)) {
                        HANDLE file=CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_NEW,FILE_ATTRIBUTE_NORMAL,nullptr);
                        if(file!=INVALID_HANDLE_VALUE) {
                            DWORD written=0,size=static_cast<DWORD>(j->bytes.size());
                            ok=WriteFile(file,j->bytes.data(),size,&written,nullptr) && written==size;
                            CloseHandle(file);
                        }
                    }
                }
            }
        }
        log_event("terrain_map_dump",ok?1u:0u,static_cast<unsigned>(j->bytes.size()/1024),j->tag);
        delete j;return 0;
    },job,0,nullptr);
    if(thread)CloseHandle(thread);else delete job;
}
static void dump_ctrl_once(const std::vector<unsigned> &ctrl) {
    static LONG tried;
    if(InterlockedExchange(&tried,1) || ctrl.size()!=static_cast<size_t>(CtrlSize)*CtrlSize)return;
    dump_once(ctrl.data(),ctrl.size()*sizeof(unsigned),L"terrain_ctrl.bin",1);
}
// local391 (user 2026-12-05 「평지가 여전히 튀어나와보여 원작이 평지랑 대하를 어떻게 매끄럽게 처리하는지 좀 더 조사가 필요해」): the shipped
// ground heights (2049x2049 float, the same grid) once, to read how the original slopes flat ground into rivers.
static void dump_height_once(const std::vector<float> &height) {
    static LONG tried;
    if(InterlockedExchange(&tried,1) || height.size()!=static_cast<size_t>(CtrlSize)*CtrlSize)return;
    dump_once(height.data(),height.size()*sizeof(float),L"terrain_height.bin",2);
}
// local393 (user 2026-12-05 「원작의 평지-대하 경계는 헥스타일뿐만 아니라 뭔가 더 처리가 되어있는걸지도?」): the river depth is drawn from
// the ocean HeightMask (VS t0, 2048² float = ground + per-terrain carve), not from the ground heights, which stay within 16..80 of a
// river bed. The fitted mask once, to read the shipped bank slope of the carve; tag = 3 | (dx + 16) << 8 | (dz + 16) << 16.
static void dump_mask_once(const std::vector<float> &mask,int dx,int dz) {
    static LONG tried;
    if(InterlockedExchange(&tried,1) || mask.size()!=static_cast<size_t>(MaskSize)*MaskSize)return;
    dump_once(mask.data(),mask.size()*sizeof(float),L"terrain_mask.bin",3u|(static_cast<unsigned>(dx+16)<<8)|(static_cast<unsigned>(dz+16)<<16));
}
// local394: the fit runs only at the first edited-cell upload, so a load without one left no file (local393 log: two captures, no fit).
// Every captured candidate once at capture as well (terrain_mask1.bin, terrain_mask2.bin; the shader binds the later one, local53/55).
static void dump_mask_capture(const std::vector<float> &mask,unsigned index) {
    static LONG tried[MaxMasks+1];
    if(index<1 || index>MaxMasks || InterlockedExchange(&tried[index],1) || mask.size()!=static_cast<size_t>(MaskSize)*MaskSize)return;
    dump_once(mask.data(),mask.size()*sizeof(float),index==1?L"terrain_mask1.bin":L"terrain_mask2.bin",4u|(index<<8));
}
#endif
// Optional water_diag callback ([diagnostics] water_diag=1): reports whether the
// bound VS t0 is the fitted mask. Selection belongs to the fit (local56).
[[maybe_unused]] static void confirm_mask(ID3D11Texture2D *texture,const float *uv) {
#ifndef NO_RUNTIME_LOG
    if(!active())return;
    AcquireSRWLockShared(&ctrl_lock);
    int bound=-1;for(unsigned i=0;i<MaxMasks;++i)if(texture && water_masks[i].texture==texture)bound=static_cast<int>(i);
    bool selected=bound>=0 && bound==mask_selected;
    ReleaseSRWLockShared(&ctrl_lock);
    unsigned uv_bits[4]={};if(uv)memcpy(uv_bits,uv,sizeof(uv_bits));
    static volatile LONG reported;
    if(!InterlockedExchange(&reported,1))log_event("water_mask_bound",bound>=0?1:0,selected?1:0,uv_bits[2]);
#else
    (void)texture;(void)uv;
#endif
}
// local56: the fit alone selects the mask in every build (water_diag is off by default).
static void restore_mask_writes_locked(ID3D11DeviceContext *context) {
    if(mask_selected<0)return;
    auto &m=water_masks[mask_selected];
    for(unsigned z=0;z<MaskSize;++z)for(unsigned x=0;x<MaskSize;) {
        size_t at=static_cast<size_t>(z)*MaskSize+x;
        if(!memcmp(&m.shadow[at],&m.original[at],4)){++x;continue;}
        unsigned start=x;
        while(x<MaskSize && memcmp(&m.shadow[static_cast<size_t>(z)*MaskSize+x],&m.original[static_cast<size_t>(z)*MaskSize+x],4))++x;
        at=static_cast<size_t>(z)*MaskSize+start;
        memcpy(m.shadow.data()+at,m.original.data()+at,(x-start)*4);
        D3D11_BOX row={start,z,0,x,z+1,1};
        profile_upload(context,m.texture,0,&row,m.original.data()+at,(x-start)*4,0);
        for(unsigned i=0;i<mask_work_count;++i)profile_upload(context,mask_work[i],0,&row,m.original.data()+at,(x-start)*4,0);
    }
}
static void confirm_release_masks_locked(ID3D11DeviceContext *context) {
    if(mask_fit_attempted || original_height.empty() || !mask_count || world_transition || render_failed)return;
    mask_fit_attempted=true;unsigned accepted=0;int selected=-1;MaskFit chosen;
    if(!mask_overflow)try {
        for(unsigned i=0;i<mask_count;++i)if(water_masks[i].device==height_device) {
            unsigned error=0;MaskFit fit;
            if(fit_mask_locked(water_masks[i],nullptr,error,&fit)){++accepted;selected=static_cast<int>(i);chosen=fit;}
        }
    } catch(...) {accepted=0;}
    // A load creates the mask twice (live local53/55: the shader bound the later
    // one). Prefer the newest passing candidate; an older one keeps native bytes.
    if(mask_selected>=0 && (!accepted || mask_selected!=selected))restore_mask_writes_locked(context);
    mask_selected=accepted?selected:-1;mask_ready=accepted>0;
    if(mask_ready){use_mask_fit(chosen);queue_mask_targets_locked();}
#ifndef NO_RUNTIME_LOG
    if(mask_ready)dump_mask_once(water_masks[mask_selected].original,mask_offset_x,mask_offset_z);   // local393 diagnostic (own thread)
#endif
#ifndef NO_RUNTIME_LOG
    log_event("water_mask_fit3",mask_offset_x+16,mask_offset_z+16,static_cast<unsigned>(chosen.median*10));
    log_event("water_mask_ready",mask_ready?1:0,accepted,static_cast<unsigned>(chosen.inliers*100));
    if(mask_selected>=0)dump_mask_locked(water_masks[mask_selected]);
#endif
}
// Asset B,G,R,A bytes -> work-texture R,G,B,A bytes (shader .x stays the material).
static constexpr unsigned to_rgba(unsigned bgra) {
    return (bgra&0xff00ff00u)|((bgra>>16)&0xffu)|((bgra&0xffu)<<16);
}
static_assert(to_rgba(0xff05ff00u)==0xff00ff05u && to_rgba(0xff06ff1au)==0xff1aff06u,"pure material 5 -> R=5; blend byte moves to B");
// Rows or cells worked out side by side: f(i) for every i<n, on the caller and the system's thread pool. f must write only what belongs to
// its own i. The caller waits for the parts that have begun, never for a pool thread to start; a late one finds nothing left.
template<class F> static void spread(unsigned n,const F &f) {
    struct Job {
        std::atomic<unsigned> next{0},done{0};unsigned n=0;const F *f=nullptr;
        static void run(Job &j) {for(unsigned k;(k=j.next.fetch_add(1))<j.n;) {(*j.f)(k);j.done.fetch_add(1);}}
    };
    std::shared_ptr<Job> job;
    try {job=std::make_shared<Job>();} catch(...) {for(unsigned i=0;i<n;++i)f(i);return;}
    job->n=n;job->f=&f;
    SYSTEM_INFO info={};GetSystemInfo(&info);
    const unsigned helpers=(std::min)(7u,info.dwNumberOfProcessors>2?static_cast<unsigned>(info.dwNumberOfProcessors)-2u:0u);
    using Held=std::shared_ptr<Job>;
    for(unsigned i=0;i<helpers && i+1<n;++i) {
        Held *held=new(std::nothrow) Held(job);if(!held)break;
        if(!TrySubmitThreadpoolCallback([](PTP_CALLBACK_INSTANCE,void *p) {
            Held *h=static_cast<Held *>(p);
            Job::run(**h);
            delete h;
        },held,nullptr)) {delete held;break;}
    }
    Job::run(*job);
    while(job->done.load()<n)SwitchToThread();
}
struct Center {double x,z;};
static Center center(unsigned hex) {
    unsigned row=hex/220,col=hex%220;
    return {37594.0+col*702.0,13335.3+row*RowHeight+((col%2==0)?RowHeight/2:0)};
}
static D3D11_BOX pixel_box(int px,int pz) {
    auto clip=[](int value) {return static_cast<UINT>(value<0?0:value>static_cast<int>(CtrlSize)?CtrlSize:value);};
    return {clip(px-6),clip(pz-6),0,clip(px+7),clip(pz+7),1};
}
static D3D11_BOX hex_box(unsigned hex) {
    Center c=center(hex);
    return pixel_box(static_cast<int>(std::floor(c.x/100+0.5)),static_cast<int>(std::floor(c.z/100+0.5)));
}
static bool owns_point(unsigned hex,double px,double pz) {
    Center c=center(hex);double x=px*100.0,z=pz*100.0;
    double nearest=(x-c.x)*(x-c.x)+(z-c.z)*(z-c.z);
    int row=static_cast<int>(hex/220),col=static_cast<int>(hex%220);
    for(int r=row-1;r<=row+1;++r)for(int k=col-1;k<=col+1;++k) {
        if(r<0 || r>=220 || k<0 || k>=220)continue;
        unsigned neighbour_hex=static_cast<unsigned>(r*220+k);if(neighbour_hex==hex)continue;
        Center n=center(neighbour_hex);double distance=(x-n.x)*(x-n.x)+(z-n.z)*(z-n.z);
        if(distance<nearest || (distance==nearest && neighbour_hex<hex))return false;
    }
    return true;
}
[[maybe_unused]] static bool owns_pixel(unsigned hex,unsigned px,unsigned pz) {return owns_point(hex,px,pz);}   // fixtures (the DLL takes ctrl_owns)
// 2026-12-05 natural edges (user 2026-12-04 「원작은 어떻게 평지 - 대하를 자연스럽게 연결하지? 지형편집 아무리해도 자연스럽게 경계가 원작처럼
// 구현이 안돼」, then 「진단덤프 넣어줘」 / 「응 진행해줘」). The shipped control map (terrain_ctrl.bin, read 2026-12-05) is 99.1 % pure pixels
// (R material, G 0xFF, B 0); 0.9 % mix a second material (G) with a weight (B 1..255). Its borders follow pixel-level curves, and water is
// ringed by material 14 (water-14 is the second most common border, 14 lies within 3 px of water more than any other material). Edited
// cells were written as whole hexes of one material, so they kept a hex outline and no shore.
// - The material pixels of a cell (not its heights or cliffs, which keep owns_pixel) are owned through a smooth warp of up to kWarp
//   pixels: an edited cell meets its neighbours on a wavy line. A cell without an edit near it writes the asset pixels as before.
// - A land pixel within 1 px of water becomes shore 14 and within 2 px mixes in 14 (G 14, B kShoreMix), but only where an edit is
//   involved: an edited land cell against any water, or an untouched cell against an edited water cell. Untouched coasts stay the asset.
// - A pixel now depends on the cells around it, so a goal change queues the cell with its neighbours (enqueue_around_locked).
static constexpr double kWarp=2.0;
// On in the game. The fixtures that pin the strict hex pixels of R2 (one queued cell, the exact hex_box, owns_pixel) turn it off.
static bool natural_edges=true;
static constexpr int kShoreMaterial=14,kWaterMaterial=9;
static constexpr unsigned kShoreMix=0x60;
static double warp_noise(int x,int z,unsigned axis) {   // smooth value noise in [-1, 1] on a 6-pixel lattice
    auto lattice=[axis](int i,int j)->double {
        unsigned v=static_cast<unsigned>(i)*73856093u^static_cast<unsigned>(j)*19349663u^(axis+1u)*83492791u;
        v^=v>>13;v*=0x5bd1e995u;v^=v>>15;
        return static_cast<double>(v&0xFFFFu)/32767.5-1.0;
    };
    const int ix=x>=0?x/6:(x-5)/6,iz=z>=0?z/6:(z-5)/6;
    const double fx=(x-ix*6)/6.0,fz=(z-iz*6)/6.0,sx=fx*fx*(3-2*fx),sz=fz*fz*(3-2*fz);
    const double a=lattice(ix,iz)+(lattice(ix+1,iz)-lattice(ix,iz))*sx,b=lattice(ix,iz+1)+(lattice(ix+1,iz+1)-lattice(ix,iz+1))*sx;
    return a+(b-a)*sz;
}
// map1223-53: the owner of every control pixel, worked out once (it depends on nothing but the grid). Asked for a whole map before it was
// ready it is built there; a single cell keeps the direct way until then.
static std::vector<unsigned short> owner_table;static std::atomic<bool> owner_ready{false};static SRWLOCK owner_lock=SRWLOCK_INIT;
static bool outer_cell(unsigned hex) {return hex<220 || hex>=HexCount-220 || hex%220==0 || hex%220==219;}
static bool ctrl_owns(unsigned hex,int x,int z) {
    if(!natural_edges)return owns_point(hex,x,z);
    // The outer cells keep the test itself: beyond the map a pixel can have two owners there.
    if(owner_ready.load(std::memory_order_acquire) && !outer_cell(hex) && x>=0 && z>=0 && x<static_cast<int>(CtrlSize) && z<static_cast<int>(CtrlSize))
        return owner_table[static_cast<size_t>(z)*CtrlSize+x]==hex;
    return owns_point(hex,x+kWarp*warp_noise(x,z,0),z+kWarp*warp_noise(x,z,1));
}
static D3D11_BOX ctrl_box(unsigned hex) {   // hex_box widened by the warp
    D3D11_BOX b=hex_box(hex);if(!natural_edges)return b;
    auto grow=[](UINT v,int d) {const int r=static_cast<int>(v)+d;return static_cast<UINT>(r<0?0:r>static_cast<int>(CtrlSize)?static_cast<int>(CtrlSize):r);};
    b.left=grow(b.left,-2);b.top=grow(b.top,-2);b.right=grow(b.right,2);b.bottom=grow(b.bottom,2);
    return b;
}
static unsigned ctrl_owner(int x,int z) {   // the cell whose material a pixel shows (the warped nearest centre; ties: the lower cell)
    if(natural_edges && owner_ready.load(std::memory_order_acquire) && x>=0 && z>=0 && x<static_cast<int>(CtrlSize) && z<static_cast<int>(CtrlSize))
        return owner_table[static_cast<size_t>(z)*CtrlSize+x];
    const double qx=(x+kWarp*warp_noise(x,z,0))*100.0,qz=(z+kWarp*warp_noise(x,z,1))*100.0;
    int col=static_cast<int>(std::floor((qx-37594.0)/702.0+0.5));col=col<0?0:col>219?219:col;
    int row=static_cast<int>(std::floor((qz-13335.3-((col%2==0)?RowHeight/2:0))/RowHeight+0.5));row=row<0?0:row>219?219:row;
    unsigned best=HexCount;double best_d=0;
    for(int r=row-1;r<=row+1;++r)for(int k=col-1;k<=col+1;++k) {
        if(r<0 || r>=220 || k<0 || k>=220)continue;
        const unsigned h=static_cast<unsigned>(r*220+k);const Center c=center(h);
        const double d=(qx-c.x)*(qx-c.x)+(qz-c.z)*(qz-c.z);
        if(best==HexCount || d<best_d || (d==best_d && h<best)) {best=h;best_d=d;}
    }
    return best;
}
static void owner_build() {
    if(owner_ready.load(std::memory_order_acquire) || !natural_edges)return;
    AcquireSRWLockExclusive(&owner_lock);
    if(!owner_ready.load(std::memory_order_acquire))try {
        std::vector<unsigned short> made(static_cast<size_t>(CtrlSize)*CtrlSize);
        spread(CtrlSize,[&](unsigned z) {for(unsigned x=0;x<CtrlSize;++x)made[static_cast<size_t>(z)*CtrlSize+x]=static_cast<unsigned short>(ctrl_owner(static_cast<int>(x),static_cast<int>(z)));});
        owner_table.swap(made);owner_ready.store(true,std::memory_order_release);
    } catch(...) {}
    ReleaseSRWLockExclusive(&owner_lock);
}
static void enqueue_around_locked(unsigned hex) {   // the cell and the cells whose material pixels may read it
    if(!natural_edges) {enqueue_locked(hex);return;}
    const int row=static_cast<int>(hex/220),col=static_cast<int>(hex%220);
    for(int r=row-1;r<=row+1;++r)for(int k=col-1;k<=col+1;++k)if(r>=0 && r<220 && k>=0 && k<220)enqueue_locked(static_cast<unsigned>(r*220+k));
}
static bool whole(unsigned hex);struct Shift {int x,z;};static Shift shift_of(unsigned hex);
static size_t shifted(unsigned px,unsigned pz,Shift s,unsigned *qx=nullptr,unsigned *qz=nullptr);
static bool sunken(unsigned owner,int x,int z);static unsigned patterned(unsigned hex,int goal,unsigned x,unsigned z);
static unsigned with_hand(unsigned v,int x,int z,unsigned owner);
static unsigned write_cell(std::vector<unsigned> &pixels,const std::vector<unsigned> &original,unsigned hex,int goal) {
    D3D11_BOX box=ctrl_box(hex);unsigned written=0;
    // 2026-12-05 natural edges: warped ownership, and a shore ring only where an edit meets water (see ctrl_owns above)
    bool water_edit_near=false;
    {
        const int row=static_cast<int>(hex/220),col=static_cast<int>(hex%220);
        for(int r=row-1;r<=row+1;++r)for(int k=col-1;k<=col+1;++k)
            if(r>=0 && r<220 && k>=0 && k<220 && cell_goal(static_cast<unsigned>(r*220+k))==kWaterMaterial)water_edit_near=true;
    }
    const bool land_goal=goal!=RestoreOriginal && goal!=kWaterMaterial && goal!=kShoreMaterial;
    bool water_near=water_edit_near;
    if(land_goal && !water_near) {   // cheap test first: asset water anywhere the ring could reach
        const UINT top=box.top>2?box.top-2:0,left=box.left>2?box.left-2:0,bottom=std::min<UINT>(box.bottom+2,CtrlSize),right=std::min<UINT>(box.right+2,CtrlSize);
        for(UINT z=top;z<bottom && !water_near;++z)for(UINT x=left;x<right;++x)
            if(((original[static_cast<size_t>(z)*CtrlSize+x]>>16)&0xFFu)==static_cast<unsigned>(kWaterMaterial)) {water_near=true;break;}
    }
    const bool shore_work=natural_edges && ((land_goal && water_near) || (goal==RestoreOriginal && water_edit_near));
    auto material_at=[&](int x,int z,bool &edited)->int {
        const unsigned o=ctrl_owner(x,z);const int g=o<HexCount?cell_goal(o):RestoreOriginal;edited=g!=RestoreOriginal;
        return edited?g:static_cast<int>((original[static_cast<size_t>(z)*CtrlSize+x]>>16)&0xFFu);
    };
    // te1222: a cell with a shape of its own takes its source's pattern (all of it as a whole copy), a pixel its shape put under water is
    // water with its shore ring, and a hand-painted pattern lies over everything but the season's paint.
    const bool season=season_has[hex],own_shape=shape_word[hex]!=0 && !season,own_copy=own_shape && whole(hex);
    bool sink_near=false;
    if(shapes_live && !season) {
        sink_near=may_sink[hex];
        const int row=static_cast<int>(hex/220),col=static_cast<int>(hex%220);
        for(int r=row-1;r<=row+1 && !sink_near;++r)for(int k=col-1;k<=col+1;++k)if(r>=0 && r<220 && k>=0 && k<220 && may_sink[r*220+k]) {sink_near=true;break;}
    }
    int copy_dx=0,copy_dz=0;   // te1221 round 2: a copied cell takes the original ground pattern around its source's centre
    if(copy_on[hex]) {const Center a=center(hex),b=center(copy_src[hex]);copy_dx=static_cast<int>(std::lround((b.x-a.x)/100.0));copy_dz=static_cast<int>(std::lround((b.z-a.z)/100.0));}
    for(unsigned z=box.top;z<box.bottom;++z)for(unsigned x=box.left;x<box.right;++x)if(ctrl_owns(hex,static_cast<int>(x),static_cast<int>(z))) {
        const size_t at=static_cast<size_t>(z)*CtrlSize+x;
        if(copy_on[hex]) {
            const int sx=std::clamp(static_cast<int>(x)+copy_dx,0,static_cast<int>(CtrlSize)-1),sz=std::clamp(static_cast<int>(z)+copy_dz,0,static_cast<int>(CtrlSize)-1);
            pixels[at]=original[static_cast<size_t>(sz)*CtrlSize+static_cast<size_t>(sx)];++written;continue;
        }
        if(own_copy) {
            pixels[at]=with_hand(original[shifted(x,z,shift_of(hex))],static_cast<int>(x),static_cast<int>(z),hex);++written;continue;
        }
        unsigned v=goal==RestoreOriginal?original[at]:own_shape?patterned(hex,goal,x,z):0xff00ff00u|(static_cast<unsigned>(goal)<<16);
        const bool under=sink_near && sunken(hex,static_cast<int>(x),static_cast<int>(z));
        if(under)v=0xff00ff00u|(static_cast<unsigned>(kWaterMaterial)<<16);
        else if(shore_work || sink_near) {
            const int here=static_cast<int>((v>>16)&0xFFu);
            if(here!=kWaterMaterial && here!=kShoreMaterial) {
                int ring_hit=3;
                for(int dz=-2;dz<=2 && ring_hit>1;++dz)for(int dx=-2;dx<=2;++dx) {
                    const int qx=static_cast<int>(x)+dx,qz=static_cast<int>(z)+dz,ring=(std::max)(std::abs(dx),std::abs(dz));
                    if(!ring || ring>=ring_hit || qx<0 || qz<0 || qx>=static_cast<int>(CtrlSize) || qz>=static_cast<int>(CtrlSize))continue;
                    bool edited=false;const int m=material_at(qx,qz,edited);
                    if((m==kWaterMaterial && (goal!=RestoreOriginal || edited)) || (sink_near && sunken(ctrl_owner(qx,qz),qx,qz)))ring_hit=ring;
                }
                if(ring_hit<=1)v=0xff00ff00u|(static_cast<unsigned>(kShoreMaterial)<<16);
                else if(ring_hit==2)v=0xff000000u|(static_cast<unsigned>(here)<<16)|(static_cast<unsigned>(kShoreMaterial)<<8)|kShoreMix;
            }
        }
        pixels[at]=season?v:with_hand(v,static_cast<int>(x),static_cast<int>(z),hex);++written;
    }
    return written;
}
// Work textures may hold engine-composited pixels, so only the cell's own
// pixels are written, one row run at a time.
static void mirror_cell_locked(ID3D11DeviceContext *context,unsigned hex) {
    if(!ctrl_work_count)return;
    D3D11_BOX box=ctrl_box(hex);unsigned run[16];
    for(unsigned z=box.top;z<box.bottom;++z) {
        for(unsigned x=box.left;x<box.right;) {
            if(!ctrl_owns(hex,static_cast<int>(x),static_cast<int>(z))){++x;continue;}
            unsigned start=x,count=0;
            while(x<box.right && count<16 && ctrl_owns(hex,static_cast<int>(x),static_cast<int>(z)))run[count++]=to_rgba(shadow_ctrl[static_cast<size_t>(z)*CtrlSize+x++]);
            D3D11_BOX row={start,z,0,start+count,z+1,1};
            for(unsigned i=0;i<ctrl_work_count;++i)profile_upload(context,ctrl_work[i],0,&row,run,count*4,0);
        }
    }
}
// User 2026-10-29: per-cell bells left valleys between adjacent mountains. The
// height offset is now one smooth field interpolated from the cell deltas (normalised
// cubic kernel): a centre keeps its own delta, shared edges take the average, so
// edited neighbours form one ridge and an all-zero neighbourhood is the asset.
static float field_at(const float *values,unsigned px,unsigned pz) {
    double x=px*100.0,z=pz*100.0;
    int col=static_cast<int>(std::floor((x-37594.0)/702.0+0.5));
    int row=static_cast<int>(std::floor((z-13335.3-((col%2==0)?RowHeight/2:0))/RowHeight+0.5));
    double weight=0,sum=0;
    for(int r=row-1;r<=row+1;++r)for(int k=col-1;k<=col+1;++k) {
        if(r<0 || r>=220 || k<0 || k>=220)continue;
        unsigned hex=static_cast<unsigned>(r*220+k);Center c=center(hex);
        double d=std::sqrt((x-c.x)*(x-c.x)+(z-c.z)*(z-c.z))/600.0;
        if(d>=1.0)continue;
        double w=(1.0-d)*(1.0-d)*(1.0-d);weight+=w;sum+=w*values[hex];
    }
    return weight>0?static_cast<float>(sum/weight):0.0f;
}
// 2026-12-21 terrain-edit v2 step 3 (user 「높이조절해도 가운데만 움푹페여서」, proposal TERRAIN_EDIT_V2_PROPOSAL.md 3.2, 「1~3단계와 무소속
// 함께」): field_at's radius 600 against the 810.6 spacing of the centres kept every pixel of a cell at its own value and dropped about
// 70 % of it within one pixel at the cell edge (a +300 cell: a hex-shaped plateau or pit, 202 a pixel at its rim). Height offsets now take
// soft weights: a cell weighs 1 within 200 of its centre and fades to 0 at 700 (smoothstep), and the weighted sum is divided by
// max(1, total weight). A centre keeps its own value exactly (the next centres are 810.6 away), a shared edge takes the average, and a lone
// cell falls off over about five pixels into the cells around it (+300: 72 a pixel); seven cells of one value keep a flat top (offline
// model of these formulas). The 3x3 block around the estimated cell holds every centre within 700 (200,000 random points, none missed).
// Ice (field_at(ice_flag) > 0) and the carve keep field_at.
static constexpr double kSoftInner=200.0,kSoftOuter=700.0;
static double soft_weight(double d) {
    if(d>=kSoftOuter)return 0.0;
    if(d<=kSoftInner)return 1.0;
    const double t=(d-kSoftInner)/(kSoftOuter-kSoftInner);
    return 1.0-t*t*(3.0-2.0*t);
}
static float soft_field(const float *values,unsigned px,unsigned pz) {
    double x=px*100.0,z=pz*100.0;
    int col=static_cast<int>(std::floor((x-37594.0)/702.0+0.5));
    int row=static_cast<int>(std::floor((z-13335.3-((col%2==0)?RowHeight/2:0))/RowHeight+0.5));
    double weight=0,sum=0;
    for(int r=row-1;r<=row+1;++r)for(int k=col-1;k<=col+1;++k) {
        if(r<0 || r>=220 || k<0 || k>=220)continue;
        unsigned hex=static_cast<unsigned>(r*220+k);Center c=center(hex);
        const double w=soft_weight(std::sqrt((x-c.x)*(x-c.x)+(z-c.z)*(z-c.z)));
        if(w<=0)continue;
        weight+=w;sum+=w*values[hex];
    }
    return weight>0?static_cast<float>(sum/(std::max)(1.0,weight)):0.0f;
}
static float delta_at(unsigned px,unsigned pz) {return soft_field(height_delta,px,pz);}
// User 2026-10-29 local48: only the owning hex receives a cliff profile. Match
// owns_pixel's nearest-centre rule, including its lower-hex tie break.
static unsigned pixel_owner(double px,double pz) {
    double x=px*100.0,z=pz*100.0;
    int col=static_cast<int>(std::floor((x-37594.0)/702.0+0.5));
    int row=static_cast<int>(std::floor((z-13335.3-((col%2==0)?RowHeight/2:0))/RowHeight+0.5));
    unsigned owner=HexCount;double nearest=0;
    for(int r=row-1;r<=row+1;++r)for(int k=col-1;k<=col+1;++k) {
        if(r<0 || r>=220 || k<0 || k>=220)continue;
        unsigned hex=static_cast<unsigned>(r*220+k);Center c=center(hex);
        double d=(x-c.x)*(x-c.x)+(z-c.z)*(z-c.z);
        if(owner==HexCount || d<nearest || (d==nearest && hex<owner)){owner=hex;nearest=d;}
    }
    return owner;
}
static unsigned center_pixel(double value) {
    int p=static_cast<int>(std::floor(value/100.0+0.5));
    return static_cast<unsigned>(p<0?0:p>=static_cast<int>(CtrlSize)?CtrlSize-1:p);
}
// local382 (user 2026-12-04 「바다를 평지로 바꾸면 평지가 바다보다 엄청 높아보여 … 이민족 고산지대도 평지가 엄청 튀는 … 높이를 따로
// 지정할 수 있게」): height_change adds the map-wide median gap of the two terrains (바다 78 -> 평지 786 = +708 on the sea bed), so a
// cell that changed its kind of ground stood far above or below the same ground next to it. An edit that changes the kind - water, flat
// ground (평지..밀림, median < 1100), mountain (저산..험산) - now stands at the height that kind has around it: the original centre heights
// of the nearest cells whose original terrain is of the new kind (the first ring up to 6 that holds 3 of them, else any within 6), plus
// the small median gap within the kind; without such cells, any land within 3 rings plus the median gap; land on open sea takes the
// median coast height (land next to water). Same-kind edits and water / cliff / ice targets keep height_change, floods and season cells
// too (local=false). Only original heights and original terrains are read, so the order of the edits does not matter.
static int ground_kind(unsigned t) {   // 0 none (water, cliff, ice, unknown), 1 flat ground, 2 mountain
    if(t==22 || t==23)return 2;   // te1221 round 1: 통행불가 stands as mountain ground (the editor paints it now)
    const float h=terrain_height(t);
    if(h<0 || t==20 || t==25 || water_terrain(t))return 0;
    return h>=1100.0f?2:1;
}
static float centre_height(unsigned hex) {Center c=center(hex);return original_height[static_cast<size_t>(center_pixel(c.z))*CtrlSize+center_pixel(c.x)];}
static void coast_locked() {
    coast_dirty=false;coast_known=false;
    if(!base_ready || original_height.empty())return;
    std::vector<float> heights;
    for(unsigned hex=0;hex<HexCount;++hex) {
        if(!ground_kind(base_terrain[hex]))continue;
        const int row=static_cast<int>(hex/220),col=static_cast<int>(hex%220),side=(col%2==0)?1:-1;
        const int offsets[6][2]={{-1,0},{1,0},{0,-1},{side,-1},{0,1},{side,1}};
        for(const auto &o:offsets) {
            const int r=row+o[0],k=col+o[1];
            if(r>=0 && r<220 && k>=0 && k<220 && water_terrain(base_terrain[r*220+k])) {heights.push_back(centre_height(hex));break;}
        }
    }
    if(heights.size()<8)return;
    std::nth_element(heights.begin(),heights.begin()+static_cast<long long>(heights.size()/2),heights.end());
    coast_height=heights[heights.size()/2];coast_known=true;
}
static bool local_change(unsigned hex,unsigned terrain,unsigned original,float &out) {
    if(!base_ready || original_height.empty() || terrain==original)return false;
    const int to=ground_kind(terrain),from=ground_kind(original);
    if(!to || to==from || (!from && !water_terrain(original)))return false;
    struct Sample {float distance,estimate;bool same,bank;};
    static Sample samples[15*17];unsigned count=0;   // ctrl_lock held exclusively
    const int row=static_cast<int>(hex/220),col=static_cast<int>(hex%220);const Center c=center(hex);
    const float table_to=terrain_height(terrain);
    for(int r=row-7;r<=row+7;++r)for(int k=col-8;k<=col+8;++k) {
        if(r<0 || r>=220 || k<0 || k>=220)continue;
        const unsigned n=static_cast<unsigned>(r*220+k);if(n==hex)continue;
        const unsigned b=base_terrain[n];const int kind=ground_kind(b);if(!kind)continue;
        const Center p=center(n);const double d=std::sqrt((p.x-c.x)*(p.x-c.x)+(p.z-c.z)*(p.z-c.z))/RowHeight;
        if(d>6.25)continue;
        bool bank=false;   // local390: an original cell of this ground next to water
        if(water_terrain(original)) {
            const int side=(k%2==0)?1:-1;const int offsets[6][2]={{-1,0},{1,0},{0,-1},{side,-1},{0,1},{side,1}};
            for(const auto &o:offsets) {const int rr=r+o[0],kk=k+o[1];if(rr>=0 && rr<220 && kk>=0 && kk<220 && water_terrain(base_terrain[rr*220+kk])) {bank=true;break;}}
        }
        samples[count++]={static_cast<float>(d),centre_height(n)+table_to-terrain_height(b),kind==to,bank};
    }
    // local390 (user 2026-12-05 「원작 평지 - 대하 이어진거랑 내가 평지 만든거랑 높이가 너무 어색하게차이나」): water made land took the
    // average of every nearby cell of its ground, inland ones too, and stood above the banks. It now takes the banks of that ground (cells
    // next to water): the first ring holding 2 of them, else any within 6; without banks the rule below.
    if(water_terrain(original)) {
        double bank_limit=-1;
        for(int ring=1;ring<=6 && bank_limit<0;++ring) {
            unsigned n=0;for(unsigned i=0;i<count;++i)if(samples[i].same && samples[i].bank && samples[i].distance<=ring+0.25)++n;
            if(n>=2)bank_limit=ring+0.25;
        }
        if(bank_limit<0)for(unsigned i=0;i<count;++i)if(samples[i].same && samples[i].bank) {bank_limit=6.25;break;}
        if(bank_limit>0) {
            double sum=0,weight=0;
            for(unsigned i=0;i<count;++i)if(samples[i].same && samples[i].bank && samples[i].distance<=bank_limit) {
                const double w=1.0/(0.5+samples[i].distance);sum+=w*samples[i].estimate;weight+=w;
            }
            const float delta=static_cast<float>(sum/weight)-centre_height(hex);
            out=std::fabs(delta)<30.0f?0.0f:delta;
            return true;
        }
    }
    double limit=-1;bool same_only=true;
    for(int ring=1;ring<=6 && limit<0;++ring) {
        unsigned same=0;
        for(unsigned i=0;i<count;++i)if(samples[i].same && samples[i].distance<=ring+0.25)++same;
        if(same>=3)limit=ring+0.25;
    }
    if(limit<0)for(unsigned i=0;i<count;++i)if(samples[i].same) {limit=6.25;break;}
    if(limit<0) {same_only=false;limit=3.25;}
    double sum=0,weight=0;
    for(unsigned i=0;i<count;++i)if((!same_only || samples[i].same) && samples[i].distance<=limit) {
        const double w=1.0/(0.5+samples[i].distance);sum+=w*samples[i].estimate;weight+=w;
    }
    float target;
    if(weight>0)target=static_cast<float>(sum/weight);
    else {
        if(!water_terrain(original))return false;
        if(coast_dirty)coast_locked();
        if(!coast_known)return false;
        target=coast_height+table_to-terrain_height(1);
    }
    const float delta=target-centre_height(hex);
    out=std::fabs(delta)<30.0f?0.0f:delta;
    return true;
}
static float cell_delta_locked(unsigned hex) {
    if(shape_word[hex])return 0.0f;   // te1222
    float d=height_change(mark_terrain[hex],mark_original[hex]);
    if(mark_local[hex]) {float local=0;if(local_change(hex,mark_terrain[hex],mark_original[hex],local))d=local;}
    return d+static_cast<float>(mark_offset[hex]);
}
static void cell_refresh_locked(unsigned hex) {   // a marked cell whose inputs changed: new delta, heights, upload, cliffs around
    const float d=cell_delta_locked(hex);
    if(d==height_delta[hex])return;
    height_delta[hex]=d;forget_left_locked(hex);cpu_or_stamp_locked(hex);enqueue_locked(hex);refresh_cliffs_locked(hex);
}
static void recompute_near_locked(unsigned hex) {   // the edits whose samples hold this cell (same window as local_change)
    const int row=static_cast<int>(hex/220),col=static_cast<int>(hex%220);
    const bool outer=batching;batching=true;   // local385: the shared pixels once
    for(int r=row-7;r<=row+7;++r)for(int k=col-8;k<=col+8;++k) {
        if(r<0 || r>=220 || k<0 || k>=220)continue;
        const unsigned n=static_cast<unsigned>(r*220+k);
        if(n!=hex && has_goal[n] && mark_local[n])cell_refresh_locked(n);
    }
    batching=outer;if(!outer)cpu_pixels_locked();
}
// step 5 (see pad_on): the pad cells within two rings of `hex` (every pad cell when `all`) and the pad cells joined to them by the six
// neighbours take the median centre height (original + their own delta) of their group. Cells whose level moved are stamped again,
// except `hex` itself when not `all` (mark() stamps it next).
static void pad_refresh_locked(unsigned hex,bool all) {
    if(original_height.empty())return;
    static bool seen[HexCount];std::vector<unsigned> starts,visited,group,changed;
    if(all) {for(unsigned n=0;n<HexCount;++n)if(has_goal[n] && pad_on[n])starts.push_back(n);}
    else {
        const int row=static_cast<int>(hex/220),col=static_cast<int>(hex%220);
        for(int r=row-2;r<=row+2;++r)for(int k=col-2;k<=col+2;++k) {
            if(r<0 || r>=220 || k<0 || k>=220)continue;
            const unsigned n=static_cast<unsigned>(r*220+k);if(has_goal[n] && pad_on[n])starts.push_back(n);
        }
    }
    for(unsigned start:starts) {
        if(seen[start])continue;
        group.clear();group.push_back(start);seen[start]=true;visited.push_back(start);
        for(size_t i=0;i<group.size() && group.size()<64;++i) {
            const int gr=static_cast<int>(group[i]/220),gc=static_cast<int>(group[i]%220),side=(gc%2==0)?1:-1;
            const int offsets[6][2]={{-1,0},{1,0},{0,-1},{side,-1},{0,1},{side,1}};
            for(const auto &o:offsets) {
                const int r=gr+o[0],k=gc+o[1];if(r<0 || r>=220 || k<0 || k>=220)continue;
                const unsigned n=static_cast<unsigned>(r*220+k);
                if(has_goal[n] && pad_on[n] && !seen[n]) {seen[n]=true;visited.push_back(n);group.push_back(n);}
            }
        }
        std::vector<float> heights;heights.reserve(group.size());
        for(unsigned g:group)heights.push_back(shape_word[g]?terrain_shape::cell_centre(shape_word[g]&0x3FFFFFFFu):centre_height(g)+height_delta[g]);
        std::sort(heights.begin(),heights.end());
        const float level=heights.size()%2?heights[heights.size()/2]:0.5f*(heights[heights.size()/2-1]+heights[heights.size()/2]);
        for(unsigned g:group)if(pad_level[g]!=level) {pad_level[g]=level;changed.push_back(g);}
    }
    for(unsigned v:visited)seen[v]=false;
    if(!all)changed.erase(std::remove(changed.begin(),changed.end(),hex),changed.end());
    if(changed.empty())return;
    const bool outer=batching;batching=true;   // local385: the shared pixels once
    for(unsigned g:changed) {forget_left_locked(g);cpu_or_stamp_locked(g);enqueue_around_locked(g);}
    batching=outer;if(!outer)cpu_pixels_locked();
}
struct CliffSection {float lo,hi;Center low,high;};
static CliffSection cliff_section(unsigned hex) {
    Center c=center(hex);CliffSection section={0,0,c,c};bool found=false;
    int row=static_cast<int>(hex/220),col=static_cast<int>(hex%220);
    // Even columns are shifted down by half a row; diagonal neighbours are
    // row/row+1 there, row-1/row in odd columns. No row wrapping at map edges.
    int side=(col%2==0)?1:-1;
    const int offsets[6][2]={{-1,0},{1,0},{0,-1},{side,-1},{0,1},{side,1}};
    for(const auto &offset:offsets) {
        int r=row+offset[0],k=col+offset[1];
        if(r<0 || r>=220 || k<0 || k>=220)continue;
        Center n=center(static_cast<unsigned>(r*220+k));
        unsigned x=center_pixel(n.x),z=center_pixel(n.z);
        float h=original_height[static_cast<size_t>(z)*CtrlSize+x]+delta_at(x,z);
        if(!found || h<section.lo){section.lo=h;section.low=n;}
        if(!found || h>section.hi){section.hi=h;section.high=n;}
        found=true;
    }
    return section;
}
// local392 (user 2026-12-05 「평지가 여전히 튀어나와보여 원작이 평지랑 대하를 어떻게 매끄럽게 처리하는지 좀 더 조사가 필요해」): the shipped
// heights (terrain_height.bin, 2049² floats) put river water at 0 and rise from the nearest water pixel by a median 16 at 1 pixel, 42 at 3,
// 60 at 6 and 70..80 from 10 on (a hex is about 7 pixels wide). A water cell made ground added one offset to all its pixels, the bank
// pixels too, which already stood 16..60 up: they rose above the new ground as a lip along the old shore. Such a cell (fill_on) now fills
// its pixels up to its level (centre + delta) and never lifts a pixel above it; the level fades with the same kernel as the offsets, so
// the new ground slopes into the remaining water over about one cell, as the shipped banks do. The other edits keep their offsets.
static bool water_now(unsigned hex);
static bool fill_near(int row,int col) {   // local396: a fill cell within two rings
    for(int r=row-2;r<=row+2;++r)for(int k=col-2;k<=col+2;++k)
        if(r>=0 && r<220 && k>=0 && k<220 && has_goal[r*220+k] && fill_on[r*220+k])return true;
    return false;
}
// te1221 round 1 (user 「평지로 바꿨는데 높이가 자연스럽게 연결안돼」, 「평지가 모여있을때 봉우리져있어」): the cell values meet by a normalised
// weighting w = 1 - smoothstep(d / R) over every cell around (unedited cells count with value 0), R = the cell's edge radius (the editor's
// 경계 부드러움: 좁게 520, 보통 700, 넓게 1000). A centre keeps its own value (the next centres are 702 / 810 away), cells of one value
// keep it everywhere between them, and neighbouring cells of other values meet on a slope with no flat disc around each centre (the 200
// plateau of step 3 left terraces once neighbouring values differ, as the new 부드럽게 brush makes them). The nearest centre is within
// 468, so the weight is never 0 (520 > 468).
static constexpr double kEdgeNarrow=520.0,kEdgeNormal=700.0,kEdgeWide=1000.0,kShapeDetail=0.25;
static double edge_radius(unsigned hex) {
    if(!has_goal[hex])return kEdgeNormal;
    const unsigned e=mark_flags[hex]&3u;
    return e==1u?kEdgeNarrow:e==2u?kEdgeWide:kEdgeNormal;
}
static double edge_weight(double d,double radius) {
    if(d>=radius)return 0.0;
    const double t=d/radius;return 1.0-t*t*(3.0-2.0*t);
}
static constexpr double kBumps=70.0;   // te1221 칸 안 울퉁불퉁: the bumps' height (heightmap units)
static double bumps(unsigned px,unsigned pz) {   // smooth value noise, lattice 3 pixels, -1..1, the same for the same pixel every time
    auto lattice=[](int x,int z) {uint32_t h=static_cast<uint32_t>(x)*73856093u^static_cast<uint32_t>(z)*19349663u;h^=h>>13;h*=0x5bd1e995u;h^=h>>15;return (h&0xFFFFu)/32767.5-1.0;};
    const double fx=px/3.0,fz=pz/3.0;const int x0=static_cast<int>(fx),z0=static_cast<int>(fz);
    double tx=fx-x0,tz=fz-z0;tx=tx*tx*(3-2*tx);tz=tz*tz*(3-2*tz);
    const double a=lattice(x0,z0)+(lattice(x0+1,z0)-lattice(x0,z0))*tx,b=lattice(x0,z0+1)+(lattice(x0+1,z0+1)-lattice(x0,z0+1))*tx;
    return a+(b-a)*tz;
}
static float original_mean(unsigned px,unsigned pz) {   // te1221: the 5x5 mean of the original heights (reshape keeps a quarter of the rest)
    double s=0;unsigned n=0;
    for(int dz=-2;dz<=2;++dz)for(int dx=-2;dx<=2;++dx) {
        const int x=static_cast<int>(px)+dx,z=static_cast<int>(pz)+dz;
        if(x<0 || z<0 || x>=static_cast<int>(CtrlSize) || z>=static_cast<int>(CtrlSize))continue;
        s+=original_height[static_cast<size_t>(z)*CtrlSize+static_cast<size_t>(x)];++n;
    }
    return n?static_cast<float>(s/n):0.0f;
}
static double original_sample(double fx,double fz) {   // te1221 round 2: the original height between pixels (bilinear, clamped to the map)
    const double hi=static_cast<double>(CtrlSize-1);
    fx=fx<0?0:fx>hi?hi:fx;fz=fz<0?0:fz>hi?hi:fz;
    const unsigned x0=static_cast<unsigned>(fx),z0=static_cast<unsigned>(fz),x1=x0+1<CtrlSize?x0+1:x0,z1=z0+1<CtrlSize?z0+1:z0;
    const double tx=fx-x0,tz=fz-z0;
    auto h=[](unsigned x,unsigned z) {return static_cast<double>(original_height[static_cast<size_t>(z)*CtrlSize+x]);};
    const double a=h(x0,z0)+(h(x1,z0)-h(x0,z0))*tx,b=h(x0,z1)+(h(x1,z1)-h(x0,z1))*tx;
    return a+(b-a)*tz;
}
static float ground_at(unsigned px,unsigned pz,size_t at) {
    double x=px*100.0,z=pz*100.0;
    int col=static_cast<int>(std::floor((x-37594.0)/702.0+0.5));
    int row=static_cast<int>(std::floor((z-13335.3-((col%2==0)?RowHeight/2:0))/RowHeight+0.5));
    double weight=0,sum=0,fill_weight=0,fill_sum=0,pad_weight=0,pad_sum=0,shape_weight=0,shape_sum=0,shape_detail=0,shape_noise=0;
    const int reach=wide_marks?2:1;
    for(int r=row-reach;r<=row+reach;++r)for(int k=col-reach;k<=col+reach;++k) {
        if(r<0 || r>=220 || k<0 || k>=220)continue;
        unsigned hex=static_cast<unsigned>(r*220+k);Center c=center(hex);
        const double w=edge_weight(std::sqrt((x-c.x)*(x-c.x)+(z-c.z)*(z-c.z)),edge_radius(hex));
        if(w<=0)continue;
        weight+=w;
        if(has_goal[hex] && fill_on[hex]) {fill_weight+=w;fill_sum+=w*(centre_height(hex)+height_delta[hex]);}
        else sum+=w*height_delta[hex];
        if(has_goal[hex] && pad_on[hex]) {pad_weight+=w;pad_sum+=w*pad_level[hex];}
        else if(has_goal[hex] && copy_on[hex]) {   // te1221 round 2: the source's original relief at the same place around its centre + the level
            const Center s=center(copy_src[hex]);
            const double target=original_sample(px+(s.x-c.x)/100.0,pz+(s.z-c.z)/100.0)+copy_level[hex]+mark_offset[hex];
            shape_weight+=w;shape_sum+=w*target;   // no detail of the cell's own original, no bumps
        }
        else if(has_goal[hex] && (reshape_on[hex] || (mark_flags[hex]&48u))) {   // te1221: reshaped, or a cell with an inner shape (flags 16 / 32)
            const unsigned inner=mark_flags[hex]&48u;
            // a flat or bumpy cell that keeps its terrain stands at its centre's 5x5 mean + its own height (not the one centre pixel)
            const Center cc=center(hex);
            const double target=reshape_on[hex]?centre_height(hex)+height_delta[hex]:original_mean(center_pixel(cc.x),center_pixel(cc.z))+height_delta[hex];
            shape_weight+=w;shape_sum+=w*target;
            shape_detail+=w*(inner==16u?0.0:inner==32u?1.0:kShapeDetail);shape_noise+=w*(inner==32u?1.0:0.0);
        }
    }
    float base=original_height[at]+(weight>0?static_cast<float>(sum/weight):0.0f);
    if(shape_weight>0) {   // te1221 (see reshape_on): the smooth surface through the targets, a quarter of the original fine relief
        // te1221: the fine relief kept: 1/4 reshaped, none 칸 안 평평 (16), all of it plus bumps of about 3 pixels 칸 안 울퉁불퉁 (32)
        const double m=shape_weight/weight,surface=shape_sum/shape_weight+(shape_detail/shape_weight)*(original_height[at]-original_mean(px,pz))+
            (shape_noise/shape_weight)*kBumps*bumps(px,pz);
        base=static_cast<float>(base+m*(surface-base));
    }
    if(pad_weight>0) {   // step 5 (see pad_on): toward the place's flat level by the pads' share
        const double m=pad_weight/weight;
        base=static_cast<float>(base+m*(pad_sum/pad_weight-base));
    }
    (void)fill_sum;if(fill_weight<=0 && !fill_near(row,col))return base;
    // local396 (user 2026-12-05 「여전히 그대론데..?」 with screenshots: a wall into the river, a groove along the old shore): the kernel
    // share fell from 1 to 0 within about 2 pixels of the cell edge, so the new ground dropped from the bank level (about 700) to the
    // bed (150..300) at once, and the old bank pixels next to it (400..600) stayed below it. Shipped cross-sections at the painted cells
    // (관도대전 편집 23) climb from the bed to 650..750 over 8..12 pixels. Each pixel near a fill cell now takes the distance to the nearest
    // current water cell (a disc of 430 around its centre): T = h + max(0, level - h) * smoothstep(distance / 10 pixels), h = the pixel's
    // own height (so the new shore meets the water pixels without a step; a water cell's centre is no bed: some stand 550 above their
    // banks' foot). level = the fill cells' levels blended by (1 - d / 1200)³ (neighbouring fill cells of other levels meet smoothly).
    // The fill cells' pixels take T, land pixels within 6 pixels of a fill cell move toward T (fading with that distance), water pixels
    // stay. Never lower. Offline on the painted cells of 관도대전 편집 23: pixel pairs steeper than 100 within 12 pixels of them 1318
    // (shipped 1422, local392 5757).
    // 2026-12-21 terrain-edit v2 step 2 (user 「땅1헥스만 대하에 연결하면 시각적으로 평지가 아닌데 값만 평지」): the rise was measured from the
    // nearest water disc (430) over 1000, so a lone fill cell rose by only 0.32 of the way even at its centre (bed 78, bank 786: 308,
    // under the water level 450), and the outer ring of a 7-cell fill as well. The rise now follows s = the signed distance to the line
    // half way between the nearest fill centre and the nearest current water centre (+ on the fill side), smoothstep over -500..+500:
    // the 450 crossing lands on the shared cell edge (half land, half water, as the shipped shores), a lone fill cell's centre takes 0.97
    // of the way (768) and the ramp is about 10 pixels long, like the shipped banks (8..12). Water pixels inside that band rise too (never
    // lower, fading with the fill share), so no step is left at the cell edge; deeper water stays.
    constexpr double kShoreRamp=500.0;
    double best_fill=1e18,near_fill=1e18,near_water=1e18,level_weight=0,level_sum=0,land_weight=0,all_weight=0;
    for(int r=row-2;r<=row+2;++r)for(int k=col-2;k<=col+2;++k) {
        if(r<0 || r>=220 || k<0 || k>=220)continue;
        unsigned hex=static_cast<unsigned>(r*220+k);Center c=center(hex);
        const double centre=std::sqrt((x-c.x)*(x-c.x)+(z-c.z)*(z-c.z)),d=centre-430.0;
        {const double w=edge_weight(centre,1000.0);all_weight+=w;if(!water_now(hex))land_weight+=w;}   // te1221: the land share (below)
        if(has_goal[hex] && fill_on[hex]) {
            if(d<best_fill)best_fill=d;
            if(centre<near_fill)near_fill=centre;
            if(centre<1200.0) {const double w=(1.0-centre/1200.0)*(1.0-centre/1200.0)*(1.0-centre/1200.0);level_weight+=w;level_sum+=w*(centre_height(hex)+height_delta[hex]);}
        } else if(water_now(hex) && centre<near_water)near_water=centre;
    }
    if(best_fill>=600.0 || level_weight<=0)return base;
    const double s=near_water>=1e17?1e9:(near_water-near_fill)*0.5;
    const unsigned owner=pixel_owner(px,pz);
    if(owner!=HexCount && water_now(owner) && s<=-kShoreRamp)return base;
    auto smooth=[](double t) {t=t<0?0:t>1?1:t;return t*t*(3.0-2.0*t);};
    const double share=best_fill<=0?1.0:1.0-smooth(best_fill/600.0);
    const double level=level_sum/level_weight,rise=level>base?level-base:0.0;
    // te1221 round 1 (user 「평지가 모여있을때 봉우리져있어」): along a filled group's outer cells the shore bends at every cell corner, and
    // between two outer cells the bisector rule above sees the water 200 away, so each outer cell stood up as its own hill. The land share
    // L (land weight / all weight, R 1000 around) is high at those corners (2 of 3 cells land: 0.67) and rounds the shore; a lone filled
    // cell keeps the bisector rule (L 0.52 at its centre), so the larger of the two rises.
    const double land=all_weight>0?land_weight/all_weight:0.0;
    const double target=base+rise*(std::max)(smooth((s+kShoreRamp)/(2.0*kShoreRamp)),smooth((land-0.3)/0.4));
    return static_cast<float>(base+share*(target-base));
}
// local395 (user 2026-12-05 「원작의 평지-대하 경계는 헥스타일뿐만 아니라 뭔가 더 처리가 되어있는걸지도?」): the river depth is the
// ocean HeightMask (ground + carve), and its shipped carve straddles the shore (terrain_mask2.bin, offset (+1,+1), median by distance to
// the nearest pixel of the other side): land -771 at 1 pixel, -609 at 2, -457 at 3, -318 at 4, -207 at 5, -139 at 6, -96 at 7, -65 at 8,
// -41 at 9, -25 at 10, about 0 from 12 on; water -901 at 1, -1009 at 2, about -1045 from 3 on. A water cell made ground took the carve
// change (+1785 for 대하) on the hex kernel: the old shore kept its dip (a crack between the old and the new ground) and the new shore
// fell about 1800 within one cell (a wall). Near such a cell (fill_on, two rings) the carve now follows the same profile from the
// current shore: each pixel takes the distance to the nearest hex of the other side (hex = a disc of 430), the profile value there, and
// is only made shallower, never deeper; the fill cells' own carve change leaves the kernel. Elsewhere the kernel as before.
static bool water_now(unsigned hex) {
    if(has_goal[hex] && fill_on[hex])return false;
    if(has_goal[hex] && mark_local[hex])return water_terrain(mark_terrain[hex]);
    return base_ready && water_terrain(base_terrain[hex]);
}
static float shore_profile(bool water,double pixels) {
    static const float land[15]={-850,-771,-609,-457,-318,-207,-139,-96,-65,-41,-25,-17,-11,-8,-6};
    static const float deep[4]={-850,-901,-1009,-1045};
    const float *t=water?deep:land;const int n=water?4:15;
    if(pixels<=0)return t[0];
    if(pixels>=n-1)return water?t[n-1]:0.0f;
    const int i=static_cast<int>(pixels);const float f=static_cast<float>(pixels-i);
    return t[i]+(t[i+1]-t[i])*f;
}
static float old_carve_at(unsigned px,unsigned pz,float original_carve) {
    double x=px*100.0,z=pz*100.0;
    int col=static_cast<int>(std::floor((x-37594.0)/702.0+0.5));
    int row=static_cast<int>(std::floor((z-13335.3-((col%2==0)?RowHeight/2:0))/RowHeight+0.5));
    double weight=0,sum=0;bool near_fill=false;
    for(int r=row-2;r<=row+2;++r)for(int k=col-2;k<=col+2;++k) {
        if(r<0 || r>=220 || k<0 || k>=220)continue;
        unsigned hex=static_cast<unsigned>(r*220+k);const bool fill=has_goal[hex] && fill_on[hex];
        if(fill)near_fill=true;
        if(r<row-1 || r>row+1 || k<col-1 || k>col+1)continue;
        Center c=center(hex);
        double d=std::sqrt((x-c.x)*(x-c.x)+(z-c.z)*(z-c.z))/600.0;
        if(d>=1.0)continue;
        double w=(1.0-d)*(1.0-d)*(1.0-d);weight+=w;
        if(!fill)sum+=w*carve_delta[hex];
    }
    float out=weight>0?static_cast<float>(sum/weight):0.0f;
    if(!near_fill)return out;
    const unsigned owner=pixel_owner(px,pz);if(owner==HexCount)return out;
    const bool water=water_now(owner);double nearest=1e9;
    for(int r=row-2;r<=row+2;++r)for(int k=col-2;k<=col+2;++k) {
        if(r<0 || r>=220 || k<0 || k>=220)continue;
        unsigned hex=static_cast<unsigned>(r*220+k);if(water_now(hex)==water)continue;
        Center c=center(hex);const double d=std::sqrt((x-c.x)*(x-c.x)+(z-c.z)*(z-c.z))-430.0;
        if(d<nearest)nearest=d;
    }
    const double pixels=(nearest<0?0:nearest)/100.0;
    if(water && pixels>6.0)return out;   // open water keeps its own depth
    const float target=shore_profile(water,pixels),have=original_carve+out;
    if(have<target)out+=target-have;
    return out;
}
static float old_height_at(unsigned px,unsigned pz) {   // before te1222: every cell without a shape of its own
    size_t at=static_cast<size_t>(pz)*CtrlSize+px;
    float base=ground_at(px,pz,at);
    unsigned hex=pixel_owner(px,pz);
    // local209 (user 2026-11-17 screenshot: ice stood as a wall along the river): one offset per hex lifted the bed pixels next
    // to the bank, which already lie high, above the bank. A frozen pixel, or an unedited one the ice blend reaches, rises at
    // most to kIceSurface and never above its own original ground, so the ice is flat and the banks keep their height.
    if(ice_count && hex!=HexCount && (ice_flag[hex]>0 || height_delta[hex]==0.0f) && field_at(ice_flag,px,pz)>0.0f)
        base=(std::min)(base,(std::max)(original_height[at],kIceSurface));
    if(hex==HexCount || !cliff[hex])return base;
    Center c=center(hex);CliffSection section=cliff_section(hex);
    double x=px*100.0-c.x,z=pz*100.0-c.z;
    if(section.hi-section.lo>=150.0f) {
        double dx=section.high.x-section.low.x,dz=section.high.z-section.low.z;
        double t=(x*dx+z*dz)/(std::sqrt(dx*dx+dz*dz)*405.0);
        t=t<-1?-1:t>1?1:t;
        double s0=1.0/(1.0+std::exp(7.0)),s1=1.0-s0;
        double w=(1.0/(1.0+std::exp(-7.0*t))-s0)/(s1-s0);
        float original_center=original_height[static_cast<size_t>(center_pixel(c.z))*CtrlSize+center_pixel(c.x)];
        return static_cast<float>(section.lo+(section.hi-section.lo)*w+(original_height[at]-original_center)*0.3);
    }
    double r=std::sqrt(x*x+z*z)/468.0,w=(0.82-r)/0.12;
    w=w<0?0:w>1?1:w;
    return base+static_cast<float>(400.0*w);
}
#include "native_terrain_shape.inl"
#include "native_terrain_known.inl"
// te1221 round 1: the drawn height at a cell's centre pixel (the editor's 평평하게 / 부드럽게 / 수위 맞추기 brushes, terrain.marks ground);
// -1e30 while the heights are not known.
[[maybe_unused]] static float cell_ground(unsigned hex) {
    if(hex>=HexCount)return -1.0e30f;
    AcquireSRWLockExclusive(&ctrl_lock);   // te1222: height_at keeps the older heights it works out
    float value=-1.0e30f;
    if(!original_height.empty()) {const Center c=center(hex);value=height_at(center_pixel(c.x),center_pixel(c.z));}
    ReleaseSRWLockExclusive(&ctrl_lock);
    return value;
}
// te1221 round 2 (원작 지형 붙이기): the original 5x5 mean height at a cell's centre, the level a pasted group is measured from.
[[maybe_unused]] static float cell_original_ground(unsigned hex) {
    if(hex>=HexCount)return -1.0e30f;
    AcquireSRWLockShared(&ctrl_lock);
    float value=-1.0e30f;
    if(!original_height.empty()) {const Center c=center(hex);value=original_mean(center_pixel(c.x),center_pixel(c.z));}
    ReleaseSRWLockShared(&ctrl_lock);
    return value;
}
static void refresh_cliffs_locked(unsigned hex) {
    // A neighbour's +/-11 box can miss the opposite edge of a cliff. Its six
    // samples also include nearby deltas, so refresh cliff owners up to two
    // rows/columns away rather than leaving stale CPU/GPU profile pixels.
    int row=static_cast<int>(hex/220),col=static_cast<int>(hex%220);
    for(int r=row-2;r<=row+2;++r)for(int k=col-2;k<=col+2;++k) {
        if(r<0 || r>=220 || k<0 || k>=220)continue;
        unsigned neighbour=static_cast<unsigned>(r*220+k);
        if(neighbour==hex || !cliff[neighbour])continue;
        cpu_or_stamp_locked(neighbour);enqueue_locked(neighbour);
    }
}
#ifndef NO_RUNTIME_LOG
static void log_cliff_locked(unsigned hex) {
    if(original_height.empty())return;
    CliffSection section=cliff_section(hex);float range=section.hi-section.lo;
    log_event("terrain_cliff",hex,static_cast<unsigned>(range),range>=150.0f?1:2);
}
#endif
// User 2026-10-29: units sank into raised cells. They stand on the CPU height
// collision objects that 0xBC2380 builds from `mhk` (same 2049² grid and values as
// the GPU heightmap, u32 normalised to [+0x50,+0x54]). Pointers arrive from the
// creation call sites in native_split_install.inl; we never call the game here.
static constexpr unsigned MaxHeightfields=2;
static unsigned char *heightfields[MaxHeightfields];
static const void *heightfield_vtable;
static std::vector<unsigned char> cpu_touched;
static void trees_ground([[maybe_unused]] unsigned x,[[maybe_unused]] unsigned z) {   // map1223-68: this pixel's height changed, its trees follow
#ifdef SAN14_TERRAIN_TREES_INCLUDED
    terrain_trees::ground_moved(x,z);
#endif
}
static void trees_ground_done() {
#ifdef SAN14_TERRAIN_TREES_INCLUDED
    terrain_trees::ground_written();
#endif
}
static bool passing(unsigned hex) {return season_cause || (has_goal[hex] && !mark_local[hex]);}   // flood water or ice: the trees stay as they stand
static bool heightfield_ok(const unsigned char *o) {
    return o && heightfield_vtable && *reinterpret_cast<const void *const *>(o)==heightfield_vtable &&
        !memcmp(o+0x38,"_MHK0100",8) && *reinterpret_cast<const unsigned short *>(o+0x48)==CtrlSize-1 &&
        *reinterpret_cast<const unsigned short *>(o+0x4A)==CtrlSize-1;
}
// UI/load threads, ctrl_lock held exclusively. Offsets only where we changed heights,
// so engine-side CPU edits elsewhere stay intact.
static void cpu_cell_locked(unsigned hex) {
    TERRAIN_SCOPE(CpuCell);
    if(original_height.empty())return;
    if(cpu_touched.empty()) {try {cpu_touched.assign(static_cast<size_t>(CtrlSize)*CtrlSize,0);} catch(...) {return;}}
    Center c=center(hex);int px=static_cast<int>(std::floor(c.x/100+0.5)),pz=static_cast<int>(std::floor(c.z/100+0.5));
    auto clip=[](int value) {return static_cast<unsigned>(value<0?0:value>static_cast<int>(CtrlSize)?CtrlSize:value);};
    unsigned left=clip(px-11),top=clip(pz-11),right=clip(px+12),bottom=clip(pz+12);
    const bool trees=!passing(hex);
    for(auto &o:heightfields) {
        if(o && !heightfield_ok(o))o=nullptr;
        if(!o)continue;
        float low=*reinterpret_cast<const float *>(o+0x50),high=*reinterpret_cast<const float *>(o+0x54);
        if(!(high>low))continue;
        auto data=reinterpret_cast<unsigned *>(o+0x58);
        for(unsigned z=top;z<bottom;++z)for(unsigned x=left;x<right;++x) {
            size_t at=static_cast<size_t>(z)*CtrlSize+x;float height=height_at(x,z);
            if(height==original_height[at] && !cpu_touched[at])continue;
            double t=(height-low)/(high-low);t=t<0?0:t>1?1:t;
            const unsigned value=static_cast<unsigned>(t*4294967295.0+0.5);if(data[at]==value)continue;
            data[at]=value;if(trees)trees_ground(x,z);
        }
    }
    if(trees)trees_ground_done();
    for(unsigned z=top;z<bottom;++z)for(unsigned x=left;x<right;++x)
        cpu_touched[static_cast<size_t>(z)*CtrlSize+x]=height_at(x,z)!=original_height[static_cast<size_t>(z)*CtrlSize+x];
}
static void cpu_stamp_locked(unsigned hex) {
    if(original_height.empty())return;
    if(batch_dirty.empty()) {try {batch_dirty.assign(static_cast<size_t>(CtrlSize)*CtrlSize,0);} catch(...) {cpu_cell_locked(hex);return;}}
    Center c=center(hex);int px=static_cast<int>(std::floor(c.x/100+0.5)),pz=static_cast<int>(std::floor(c.z/100+0.5));
    auto clip=[](int value) {return static_cast<unsigned>(value<0?0:value>static_cast<int>(CtrlSize)?CtrlSize:value);};
    unsigned left=clip(px-11),top=clip(pz-11),right=clip(px+12),bottom=clip(pz+12);
    if(left>=right || top>=bottom)return;
    if(!passing(hex))for(unsigned z=top;z<bottom;++z)memset(&batch_dirty[static_cast<size_t>(z)*CtrlSize+left],2,right-left);   // 2: the trees follow
    else for(unsigned z=top;z<bottom;++z)for(unsigned x=left;x<right;++x) {auto &d=batch_dirty[static_cast<size_t>(z)*CtrlSize+x];if(!d)d=1;}
    if(batch_r<=batch_l) {batch_l=left;batch_t=top;batch_r=right;batch_b=bottom;}
    else {batch_l=(std::min)(batch_l,left);batch_t=(std::min)(batch_t,top);batch_r=(std::max)(batch_r,right);batch_b=(std::max)(batch_b,bottom);}
}
// Every stamped pixel once: the same writes cpu_cell_locked makes (both heightfields first, cpu_touched after).
static void cpu_pixels_locked() {
    TERRAIN_SCOPE(CpuCell);
    if(original_height.empty() || batch_r<=batch_l || batch_dirty.empty()) {batch_l=batch_r=batch_t=batch_b=0;return;}
    if(cpu_touched.empty()) {try {cpu_touched.assign(static_cast<size_t>(CtrlSize)*CtrlSize,0);} catch(...) {return;}}
    // local385: the same float arithmetic as cpu_cell_locked (the double span gave other last bits, seen once the edits' local heights
    // were worked out in a batch).
    unsigned *data[MaxHeightfields]={};float low[MaxHeightfields]={},high[MaxHeightfields]={};
    for(unsigned i=0;i<MaxHeightfields;++i) {
        auto &o=heightfields[i];if(o && !heightfield_ok(o))o=nullptr;if(!o)continue;
        float lo=*reinterpret_cast<const float *>(o+0x50),hi=*reinterpret_cast<const float *>(o+0x54);
        if(!(hi>lo))continue;data[i]=reinterpret_cast<unsigned *>(o+0x58);low[i]=lo;high[i]=hi;
    }
    // map1223-53: the heights the renderer needs again at Present, or knows already (native_terrain_known.inl)
    const bool big=static_cast<size_t>(batch_r-batch_l)*(batch_b-batch_t)>=250000;quick_map::Sources known;float *kept=nullptr;
    if(big && dirty_count>=kBulkCells) {known=quick_map::sources_locked(false);if(!known.height)kept=quick_map::memo_begin_locked();}   // not for a few cells far apart (a season's day)
    auto line=[&](unsigned down) {const unsigned z=batch_t+down;for(unsigned x=batch_l;x<batch_r;++x) {
        size_t at=static_cast<size_t>(z)*CtrlSize+x;const bool trees=batch_dirty[at]==2;if(!batch_dirty[at])continue;batch_dirty[at]=0;
        const float height=quick_map::height_of(known,x,z);const bool same=height==original_height[at];if(kept)kept[at]=height;
        if(!(same && !cpu_touched[at]))for(unsigned i=0;i<MaxHeightfields;++i)if(data[i]) {
            double t=(height-low[i])/(high[i]-low[i]);t=t<0?0:t>1?1:t;const unsigned value=static_cast<unsigned>(t*4294967295.0+0.5);
            if(data[i][at]!=value) {data[i][at]=value;if(trees)trees_ground(x,z);}
        }
        cpu_touched[at]=!same;
    }};
    // map1223-47 / 69: height_at only reads; the older heights a map with shaped cells keeps come out the same on every thread
    if(big)spread(batch_b-batch_t,line);
    else for(unsigned i=0;i<batch_b-batch_t;++i)line(i);
    trees_ground_done();
    batch_l=batch_r=batch_t=batch_b=0;
}
// local385: every edit's local height again (new base terrains or ground heights); the pixels once, here or at the end of an outer batch.
static bool refresh_all_local_locked() {
    const bool outer=batching;batching=true;bool any=false;
    for(unsigned hex=0;hex<HexCount;++hex)if(has_goal[hex] && mark_local[hex]) {cell_refresh_locked(hex);any=true;}
    if(any)pad_refresh_locked(0,true);   // step 5: the pads' levels from the new heights
    if(shapes_live) {shapes_settle_locked();any=true;}
    batching=outer;
    if(!outer) {cpu_pixels_locked();if(any)publish_pending_locked();}
    return any;
}
// te1221 round 2 (지도 전체 다시 다듬기, user 「진행해」): every edited cell's height, shore and place pad worked out again from the current
// marks, and every edited cell's ground pattern written again (terrain.marks retouch, game UI thread).
[[maybe_unused]] static void retouch() {
    AcquireSRWLockExclusive(&ctrl_lock);
    if(!render_failed && !original_height.empty()) {
        coast_dirty=true;
        for(unsigned hex=0;hex<HexCount;++hex)if(has_goal[hex] && mark_local[hex])enqueue_around_locked(hex);
        refresh_all_local_locked();whole_map_due_locked();
    }
    ReleaseSRWLockExclusive(&ctrl_lock);
}
// batch_depth (declared above): local385: a batch inside a batch (a resync while the editor's marks run) ends with the outer one
static void trees_hold([[maybe_unused]] bool on) {
#ifdef SAN14_TERRAIN_TREES_INCLUDED
    terrain_trees::hold(on);   // map1223-59: no tree is set while the ground under it changes
#endif
}
static void begin_batch() {
    AcquireSRWLockExclusive(&ctrl_lock);const bool first=!batch_depth;++batch_depth;batching=true;ReleaseSRWLockExclusive(&ctrl_lock);
    if(first) {InterlockedIncrement(&batch_works);trees_hold(true);}
}
static void end_batch(bool whole=true) {   // whole = a load or the editor; the season's day keeps the 3 ms budget
    AcquireSRWLockExclusive(&ctrl_lock);
    if(batch_depth>1) {--batch_depth;ReleaseSRWLockExclusive(&ctrl_lock);return;}
    const bool held=batch_depth!=0;batch_depth=0;
    if(!render_failed) {COST_SCOPE("terrain_render:end_batch_touch");touches_settle_locked();}   // still batching: the pixels once, below
    if(!render_failed && batch_recompute) {COST_SCOPE("terrain_render:end_batch_heights");refresh_all_local_locked();}   // still batching
    batch_recompute=false;batching=false;
    if(!render_failed) {{COST_SCOPE("terrain_render:end_batch_cpu");cpu_pixels_locked();}if(whole)whole_map_due_locked();publish_pending_locked();}
    else {batch_l=batch_r=batch_t=batch_b=0;if(!batch_dirty.empty())std::fill(batch_dirty.begin(),batch_dirty.end(),static_cast<unsigned char>(0));}
    ReleaseSRWLockExclusive(&ctrl_lock);
    if(held) {InterlockedDecrement(&batch_works);trees_hold(false);}
}
// Called on the loading thread right after A07B70 returns, before the owner publishes it.
void heightfield_created(unsigned index,unsigned char *object,const void *vtable) {
    TERRAIN_SCOPE(HeightCapture);
    if(index>=MaxHeightfields || !active())return;
    AcquireSRWLockExclusive(&ctrl_lock);
    heightfield_vtable=vtable;heightfields[index]=heightfield_ok(object)?object:nullptr;
    bool ok=heightfields[index]!=nullptr;
    if(ok) {
        // A fresh object holds asset heights: reapply every kept offset.
        unsigned char *others[MaxHeightfields];memcpy(others,heightfields,sizeof(others));
        for(unsigned i=0;i<MaxHeightfields;++i)if(i!=index)heightfields[i]=nullptr;
        if(!cpu_touched.empty())memset(cpu_touched.data(),0,cpu_touched.size());
        for(unsigned hex=0;hex<HexCount;++hex)if(bent[hex] || (has_goal[hex] && (height_delta[hex]!=0.0f || cliff[hex] || fill_on[hex] || pad_on[hex] || copy_on[hex] || (mark_flags[hex]&48u))))cpu_cell_locked(hex);
        memcpy(heightfields,others,sizeof(others));
    }
    ReleaseSRWLockExclusive(&ctrl_lock);
#ifndef NO_RUNTIME_LOG
    log_event("terrain_height_cpu",index,ok?1:0,original_height.empty()?0:1);
#endif
}
// The mask is not a copy of the ground (about 15 units apart even on land), so
// write the original mask plus our ground offset and the terrain carve change.
// A zero offset writes the original bits, so restores are exact.
static float original_carve_of(const WaterMask &m,size_t ground) {   // the shipped mask minus the ground at a pixel of the height map
    const int x=static_cast<int>(ground%CtrlSize)-mask_offset_x,z=static_cast<int>(ground/CtrlSize)-mask_offset_z;
    const int cx=x<0?0:x>=static_cast<int>(MaskSize)?static_cast<int>(MaskSize)-1:x,cz=z<0?0:z>=static_cast<int>(MaskSize)?static_cast<int>(MaskSize)-1:z;
    const size_t g=static_cast<size_t>(std::clamp(cz+mask_offset_z,0,static_cast<int>(CtrlSize)-1))*CtrlSize+static_cast<size_t>(std::clamp(cx+mask_offset_x,0,static_cast<int>(CtrlSize)-1));
    return m.original[static_cast<size_t>(cz)*MaskSize+static_cast<size_t>(cx)]/(mask_scale!=0.0f?mask_scale:1.0f)-original_height[g];
}
static float carve_change(const WaterMask &m,unsigned x,unsigned z) {
    const size_t at=static_cast<size_t>(z)*CtrlSize+x;const float own=original_carve_of(m,at);
    if(!shapes_live)return old_carve_at(x,z,own);
    const unsigned owner=pixel_owner(x,z);if(owner>=HexCount || !near_shape[owner] || wet_now.empty())return old_carve_at(x,z,own);
    return carve_now(x,z,[&m](size_t q) {return original_carve_of(m,q);})-own;
}
static unsigned mask_cell_locked(ID3D11DeviceContext *context,const D3D11_BOX &ground_box) {
    if(!mask_ready || mask_selected<0 || world_transition || render_failed)return 0;
    WaterMask &m=water_masks[mask_selected];
    if(!m.texture || m.device!=height_device)return 0;
    unsigned pixels=0;float run[24];
    int left=(std::max)(0,static_cast<int>(ground_box.left)-mask_offset_x);
    int top=(std::max)(0,static_cast<int>(ground_box.top)-mask_offset_z);
    int right=(std::min)(static_cast<int>(MaskSize),static_cast<int>(ground_box.right)-mask_offset_x);
    int bottom=(std::min)(static_cast<int>(MaskSize),static_cast<int>(ground_box.bottom)-mask_offset_z);
    for(int z=top;z<bottom;++z) {
        for(int x=left;x<right;) {
            unsigned start=static_cast<unsigned>(x),count=0;
            while(x<right && count<24) {
                int gx=x+mask_offset_x,gz=z+mask_offset_z;
                if(gx<0 || gz<0 || gx>=static_cast<int>(CtrlSize) || gz>=static_cast<int>(CtrlSize)){if(count)break;++x;start=static_cast<unsigned>(x);continue;}
                size_t at=static_cast<size_t>(z)*MaskSize+x;
                const size_t g=static_cast<size_t>(gz)*CtrlSize+gx;
                float offset=height_at(static_cast<unsigned>(gx),static_cast<unsigned>(gz))-original_height[g]+carve_change(m,static_cast<unsigned>(gx),static_cast<unsigned>(gz));   // local395
                float value=offset!=0.0f?m.original[at]+offset*mask_scale:m.original[at];
                if(!memcmp(&value,&m.shadow[at],4) && (!mask_mirror_pending || !memcmp(&value,&m.original[at],4))){if(count)break;++x;start=static_cast<unsigned>(x);continue;}
                memcpy(&m.shadow[at],&value,4);memcpy(run+count,&value,4);++count;++x;
            }
            if(!count)continue;
            D3D11_BOX row={start,static_cast<UINT>(z),0,start+count,static_cast<UINT>(z)+1,1};
            profile_upload(context,m.texture,0,&row,run,count*4,0);
            for(unsigned i=0;i<mask_work_count;++i)profile_upload(context,mask_work[i],0,&row,run,count*4,0);
            pixels+=count;
        }
    }
    return pixels;
}
static unsigned height_cell_locked(ID3D11DeviceContext *context,unsigned hex) {
    TERRAIN_SCOPE(HeightCell);
    confirm_release_masks_locked(context);
    if(!height_texture || shadow_height.empty())return 0;
    // The field reaches about one neighbour beyond the edited cell.
    Center c=center(hex);int px=static_cast<int>(std::floor(c.x/100+0.5)),pz=static_cast<int>(std::floor(c.z/100+0.5));
    auto clip=[](int value) {return static_cast<unsigned>(value<0?0:value>static_cast<int>(CtrlSize)?CtrlSize:value);};
    D3D11_BOX box={clip(px-11),clip(pz-11),0,clip(px+12),clip(pz+12),1};
    static bool touched[23*23];float run[23];unsigned width=box.right-box.left;
    for(unsigned z=box.top;z<box.bottom;++z)for(unsigned x=box.left;x<box.right;++x) {
        size_t at=static_cast<size_t>(z)*CtrlSize+x;float before=shadow_height[at];
        shadow_height[at]=height_at(x,z);
        // Work textures may carry engine edits: write only pixels we offset now or before.
        touched[(z-box.top)*width+(x-box.left)]=before!=original_height[at] || shadow_height[at]!=original_height[at];
    }
    profile_upload(context,height_texture,0,&box,shadow_height.data()+static_cast<size_t>(box.top)*CtrlSize+box.left,CtrlPitch,0);
    if(!height_work_count)return mask_cell_locked(context,box);
    for(unsigned z=box.top;z<box.bottom;++z) {
        for(unsigned x=box.left;x<box.right;) {
            if(!touched[(z-box.top)*width+(x-box.left)]){++x;continue;}
            unsigned start=x,count=0;
            while(x<box.right && touched[(z-box.top)*width+(x-box.left)])run[count++]=shadow_height[static_cast<size_t>(z)*CtrlSize+x++];
            D3D11_BOX row={start,z,0,start+count,z+1,1};
            for(unsigned i=0;i<height_work_count;++i)profile_upload(context,height_work[i],0,&row,run,count*4,0);
        }
    }
    return mask_cell_locked(context,box);
}
// local144 (Fable plan item 1, user 2026-11-14 "한 빌드로 진행"): a frame's changed cells no longer recompute and upload their 23x23
// boxes one by one (neighbouring cells are 7-8 pixels apart, so a pixel was done about nine times; 0.39 ms a cell). Each cell stamps
// its box into upload_stamp (row spans up_span_l/r); after the frame's cells, every stamped pixel takes height_at once, the height
// texture gets one span a row, the work textures the touched runs, and the mask the stamped pixels - the same values as
// height_cell_locked, which stays for single cells.
static std::vector<unsigned char> upload_stamp;static std::vector<unsigned short> up_span_l,up_span_r;
static unsigned up_t=CtrlSize,up_b=0,up_pixels=0;
static constexpr unsigned kSpreadPixels=100000;
static bool stamp_upload_locked(unsigned hex,int grow=0) {   // grow: te1222, the river depth reads the shore 10 pixels away
    if(!height_texture || shadow_height.empty())return false;
    if(upload_stamp.empty()) {
        try {upload_stamp.assign(static_cast<size_t>(CtrlSize)*CtrlSize,0);up_span_l.assign(CtrlSize,static_cast<unsigned short>(CtrlSize));up_span_r.assign(CtrlSize,0);}
        catch(...) {upload_stamp.clear();up_span_l.clear();up_span_r.clear();return false;}
    }
    Center c=center(hex);int px=static_cast<int>(std::floor(c.x/100+0.5)),pz=static_cast<int>(std::floor(c.z/100+0.5));
    auto clip=[](int value) {return static_cast<unsigned>(value<0?0:value>static_cast<int>(CtrlSize)?CtrlSize:value);};
    const unsigned l=clip(px-11-grow),t=clip(pz-11-grow),r=clip(px+12+grow),b=clip(pz+12+grow);
    if(l>=r || t>=b)return true;
    up_t=(std::min)(up_t,t);up_b=(std::max)(up_b,b);
    for(unsigned z=t;z<b;++z) {
        if(l<up_span_l[z])up_span_l[z]=static_cast<unsigned short>(l);
        if(r>up_span_r[z])up_span_r[z]=static_cast<unsigned short>(r);
        unsigned char *row=upload_stamp.data()+static_cast<size_t>(z)*CtrlSize;
        for(unsigned x=l;x<r;++x)if(!row[x]) {row[x]=1;++up_pixels;}
    }
    return true;
}
// map1223-53 (user 「원작 지도 로딩만큼 빨라진건 아냐」): a whole map was 130,000 uploads of one row's run each, half of its time. Our own
// mirror of a texture goes up whole; the work textures (the engine's own pixels lie between ours) take only the written pixels, as
// rectangles: a run and every row below it that is written over the same width. `touched` is emptied.
template<class Texel> static void upload_marked(ID3D11DeviceContext *context,ID3D11Texture2D *const *textures,unsigned count,const Texel *data,unsigned size,std::vector<unsigned char> &touched) {
    if(!count)return;
    for(unsigned z=0;z<size;++z)for(unsigned x=0;x<size;) {
        unsigned char *row=touched.data()+static_cast<size_t>(z)*size;
        const auto *first=static_cast<const unsigned char *>(memchr(row+x,1,size-x));if(!first)break;
        x=static_cast<unsigned>(first-row);unsigned end=x;while(end<size && row[end])++end;
        unsigned bottom=z;
        do {memset(touched.data()+static_cast<size_t>(bottom)*size+x,0,end-x);++bottom;}
        while(bottom<size && !memchr(touched.data()+static_cast<size_t>(bottom)*size+x,0,end-x));
        const D3D11_BOX box={x,z,0,end,bottom,1};
        for(unsigned i=0;i<count;++i)profile_upload(context,textures[i],0,&box,data+static_cast<size_t>(z)*size+x,size*4,0);
        x=end;
    }
}
static bool flushed_locked() {return up_b<=up_t;}
static quick_map::Sources known_now;   // of the frame being flushed
static unsigned mask_stamped_locked(ID3D11DeviceContext *context) {
    if(!mask_ready || mask_selected<0 || world_transition || render_failed)return 0;
    WaterMask &m=water_masks[mask_selected];
    if(!m.texture || m.device!=height_device)return 0;
    // local268 (Fable advice): a frame's stamped span is several cells wide, so the former 24-pixel buffer cut one changed run
    // into several UpdateSubresource calls per texture. A row-wide buffer (under ctrl_lock) writes the same pixels in one call
    // per run; gaps (unchanged pixels) still end a run as before.
    unsigned pixels=0;static float run[MaskSize];
    auto value_of=[&m](size_t at,size_t g,int gx,int gz) {
        const float offset=shadow_height[g]-original_height[g]+carve_change(m,static_cast<unsigned>(gx),static_cast<unsigned>(gz));   // local395
        return offset!=0.0f?m.original[at]+offset*mask_scale:m.original[at];
    };
    const int top=(std::max)(0,static_cast<int>(up_t)-mask_offset_z),bottom=(std::min)(static_cast<int>(MaskSize),static_cast<int>(up_b)-mask_offset_z);
    std::vector<unsigned char> wrote;
    std::vector<float> values;   // map1223-47: a whole map's depths side by side, then written in order as before
    if(up_pixels>=kSpreadPixels && bottom>top)try {wrote.resize(static_cast<size_t>(MaskSize)*MaskSize);values.resize(wrote.size());} catch(...) {values.clear();}
    if(!values.empty())spread(static_cast<unsigned>(bottom-top),[&](unsigned i) {
        const int z=top+static_cast<int>(i),gz=z+mask_offset_z;if(gz<0 || gz>=static_cast<int>(CtrlSize))return;
        for(int x=0;x<static_cast<int>(MaskSize);++x) {
            const int gx=x+mask_offset_x;if(gx<0 || gx>=static_cast<int>(CtrlSize))continue;
            const size_t at=static_cast<size_t>(z)*MaskSize+x,g=static_cast<size_t>(gz)*CtrlSize+gx;
            if(upload_stamp[g])values[at]=known_now.depth?known_now.depth[at]:value_of(at,g,gx,gz);
        }
    });
    for(int z=top;z<bottom;++z) {
        const int gz=z+mask_offset_z;if(gz<0 || gz>=static_cast<int>(CtrlSize) || up_span_r[gz]<=up_span_l[gz])continue;
        const unsigned char *stamp=upload_stamp.data()+static_cast<size_t>(gz)*CtrlSize;
        const int left=(std::max)(0,static_cast<int>(up_span_l[gz])-mask_offset_x),right=(std::min)(static_cast<int>(MaskSize),static_cast<int>(up_span_r[gz])-mask_offset_x);
        for(int x=left;x<right;) {
            unsigned start=static_cast<unsigned>(x),count=0;
            while(x<right && count<MaskSize) {
                const int gx=x+mask_offset_x;
                if(gx<0 || gx>=static_cast<int>(CtrlSize) || !stamp[gx]){if(count)break;++x;start=static_cast<unsigned>(x);continue;}
                size_t at=static_cast<size_t>(z)*MaskSize+x,g=static_cast<size_t>(gz)*CtrlSize+gx;
                const float value=values.empty()?value_of(at,g,gx,gz):values[at];
                if(!memcmp(&value,&m.shadow[at],4) && (!mask_mirror_pending || !memcmp(&value,&m.original[at],4))){if(count)break;++x;start=static_cast<unsigned>(x);continue;}
                memcpy(&m.shadow[at],&value,4);memcpy(run+count,&value,4);++count;++x;
            }
            if(!count)continue;
            pixels+=count;
            if(!values.empty()) {memset(wrote.data()+static_cast<size_t>(z)*MaskSize+start,1,count);continue;}
            D3D11_BOX row={start,static_cast<UINT>(z),0,start+count,static_cast<UINT>(z)+1,1};
            profile_upload(context,m.texture,0,&row,run,count*4,0);
            for(unsigned i=0;i<mask_work_count;++i)profile_upload(context,mask_work[i],0,&row,run,count*4,0);
        }
    }
    if(!values.empty() && pixels) {
        profile_upload(context,m.texture,0,nullptr,m.shadow.data(),MaskSize*4,0);   // the mirror holds every write to it
        upload_marked(context,mask_work,mask_work_count,m.shadow.data(),MaskSize,wrote);
    }
    return pixels;
}
static unsigned flush_upload_locked(ID3D11DeviceContext *context) {
    if(up_b<=up_t || upload_stamp.empty())return 0;
    COST_SCOPE("terrain_render:upload_flush");
    unsigned result=0;known_now=quick_map::Sources();if(bulk_ran && up_pixels>=kSpreadPixels)known_now=quick_map::sources_locked(false);
    if(height_texture && !shadow_height.empty()) {
        static float run[CtrlSize];
        auto line=[](unsigned z,unsigned char *touched) {
            const unsigned l=up_span_l[z],r=up_span_r[z];
            const unsigned char *stamp=upload_stamp.data()+static_cast<size_t>(z)*CtrlSize;
            float *row=shadow_height.data()+static_cast<size_t>(z)*CtrlSize;const float *base=original_height.data()+static_cast<size_t>(z)*CtrlSize;
            for(unsigned x=l;x<r;++x) {
                if(!stamp[x]) {touched[x]=0;continue;}
                const float before=row[x];row[x]=quick_map::height_of(known_now,x,z);
                touched[x]=(before!=base[x] || row[x]!=base[x])?1:0;   // work textures may carry engine edits
            }
        };
        std::vector<unsigned char> all;   // map1223-47: a whole map's rows side by side first, then the uploads in order as before
        if(up_pixels>=kSpreadPixels)try {all.resize(static_cast<size_t>(CtrlSize)*CtrlSize);} catch(...) {all.clear();}
        if(!all.empty())spread(up_b-up_t,[&](unsigned i) {line(up_t+i,all.data()+static_cast<size_t>(up_t+i)*CtrlSize);});
        if(!all.empty())profile_upload(context,height_texture,0,nullptr,shadow_height.data(),CtrlSize*4,0);   // map1223-53: once, not a row at a time
        for(unsigned z=up_t;z<up_b;++z) {
            const unsigned l=up_span_l[z],r=up_span_r[z];if(r<=l)continue;
            const float *row=shadow_height.data()+static_cast<size_t>(z)*CtrlSize;
            static unsigned char one[CtrlSize];unsigned char *touched=all.empty()?one:all.data()+static_cast<size_t>(z)*CtrlSize;
            if(all.empty())line(z,touched);
            D3D11_BOX span={l,z,0,r,z+1,1};
            if(all.empty())profile_upload(context,height_texture,0,&span,row+l,(r-l)*4,0);   // shadow_height mirrors the whole texture
            if(!all.empty())continue;
            for(unsigned x=l;height_work_count && x<r;) {
                if(!touched[x]){++x;continue;}
                unsigned start=x,count=0;
                while(x<r && touched[x])run[count++]=row[x++];
                D3D11_BOX part={start,z,0,start+count,z+1,1};
                for(unsigned i=0;i<height_work_count;++i)profile_upload(context,height_work[i],0,&part,run,count*4,0);
            }
        }
        if(!all.empty())upload_marked(context,height_work,height_work_count,shadow_height.data(),CtrlSize,all);
        quick_map::check_depths_locked(known_now);
        result=mask_stamped_locked(context);
    }
    for(unsigned z=up_t;z<up_b;++z) {
        if(up_span_r[z]>up_span_l[z])memset(upload_stamp.data()+static_cast<size_t>(z)*CtrlSize+up_span_l[z],0,up_span_r[z]-up_span_l[z]);
        up_span_l[z]=static_cast<unsigned short>(CtrlSize);up_span_r[z]=0;
    }
    up_t=CtrlSize;up_b=0;up_pixels=0;
    return result;
}
#ifndef NO_RUNTIME_LOG
// Diagnostic only, one synchronous pixel per uploading Present. Keeping Map's
// flags at zero avoids a pending readback extending the dirty-only Present gate.
static void readback_locked(ID3D11DeviceContext *context,unsigned hex) {
    TERRAIN_SCOPE(Readback);
    if(readback_failed || !ctrl_create)return;
    // local144 (Fable plan item 2): the synchronous Map(READ) cost about 2 ms an uploading frame; one sample per 5 s is enough.
    static ULONGLONG readback_at;const ULONGLONG now=GetTickCount64();
    if(readback_at && now-readback_at<5000)return;
    readback_at=now;
    if(!readback_texture) {
        D3D11_TEXTURE2D_DESC d={};d.Width=d.Height=d.MipLevels=d.ArraySize=d.SampleDesc.Count=1;
        d.Format=DXGI_FORMAT_B8G8R8A8_TYPELESS;d.Usage=D3D11_USAGE_STAGING;d.CPUAccessFlags=D3D11_CPU_ACCESS_READ;
        // Use the saved system implementation, avoiding slot_lock re-entry
        // while ctrl_lock is held (restore acquires slot_lock then ctrl_lock).
        terrain_profile::Function<CreateTexture2D,terrain_profile::Id::TextureNative> native_create{ctrl_create};
        HRESULT hr=native_create(ctrl_device,&d,nullptr,&readback_texture);
        if(FAILED(hr) || !readback_texture) {
            readback_failed=true;log_event("terrain_render_readback_error",static_cast<unsigned>(hr),1,0);return;
        }
    }
    Center c=center(hex);unsigned x=static_cast<unsigned>(std::floor(c.x/100+0.5)),z=static_cast<unsigned>(std::floor(c.z/100+0.5));
    D3D11_BOX pixel={x,z,0,x+1,z+1,1};
    unsigned expected=shadow_ctrl[static_cast<size_t>(z)*CtrlSize+x];
    {TERRAIN_SCOPE(CopyNative);context->CopySubresourceRegion(readback_texture,0,0,0,0,ctrl_texture,0,&pixel);}
    D3D11_MAPPED_SUBRESOURCE mapped={};HRESULT hr;
    {TERRAIN_SCOPE(MapNative);hr=context->Map(readback_texture,0,D3D11_MAP_READ,0,&mapped);}
    if(SUCCEEDED(hr)) {
        unsigned value=0;memcpy(&value,mapped.pData,sizeof(value));context->Unmap(readback_texture,0);
        log_event("terrain_render_readback",hex,value,expected);
    } else {readback_failed=true;log_event("terrain_render_readback_error",static_cast<unsigned>(hr),2,0);}
}
#endif
// map1223-37: every waiting cell in this frame. The same pixels as the loop in on_present: the asset textures take their shadow whole, the
// work textures (they may hold the engine's own pixels) only the pixels of the drawn cells, one run of a row at a time.
static volatile LONG map_drawing;   // map1223-80: a whole map is being drawn; the editor's twice-a-second sync comes again later instead of waiting for it
[[maybe_unused]] static bool drawing_map() {return InterlockedCompareExchange(&map_drawing,0,0)!=0;}
#ifndef NO_RUNTIME_LOG
static unsigned bulk_us[8];static LARGE_INTEGER bulk_from;   // us of its parts, logged after the lock
static void bulk_step(unsigned n) {LARGE_INTEGER now,hz;QueryPerformanceCounter(&now);QueryPerformanceFrequency(&hz);if(n)bulk_us[n&7u]=static_cast<unsigned>((now.QuadPart-bulk_from.QuadPart)*1000000/hz.QuadPart);bulk_from=now;}
#define BULK_STEP(n) bulk_step(n)
#else
#define BULK_STEP(n) ((void)0)
#endif
static unsigned bulk_locked(ID3D11DeviceContext *context,unsigned &pixels,unsigned &mask_cells,unsigned &mask_pixels) {
    BULK_STEP(0);
    confirm_release_masks_locked(context);   // it may queue cells: before the queue is taken
    std::vector<unsigned short> cells;std::vector<unsigned char> mine;std::vector<unsigned> turned;
    try {
        cells.reserve(dirty_count);mine.resize(HexCount);
        if(ctrl_work_count)turned.resize(static_cast<size_t>(CtrlSize)*CtrlSize);
    } catch(...) {return 0;}   // no memory: cell by cell
    while(dirty_count) {
        const unsigned short hex=dirty_hex[dirty_head];dirty_head=(dirty_head+1)%HexCount;--dirty_count;queued[hex]=false;cells.push_back(hex);mine[hex]=1;
    }
    std::atomic<unsigned> written{0};const unsigned count=static_cast<unsigned>(cells.size());constexpr unsigned kPart=64;
    // Beyond the outer cells a pixel can belong to two cells of the rim (ctrl_owns asks only the cells next to it): the rim keeps its order.
    const auto rim=&outer_cell;
    owner_build();
    auto part=[&](unsigned i) {
        unsigned n=0;for(unsigned k=i*kPart;k<count && k<(i+1)*kPart;++k)if(!rim(cells[k]))n+=write_cell(shadow_ctrl,original_ctrl,cells[k],cell_goal(cells[k]));
        written.fetch_add(n);
    };
    const unsigned parts=(count+kPart-1)/kPart;
    // map1223-53: a picture that is known goes over whole; the cells by a season cell are written after it as always
    quick_map::Sources known=quick_map::sources_locked(true);if(quick_map::make==1 && quick_map::looked_key)quick_map::make=2;
    if(known.ctrl && known.ctrl!=original_ctrl.data() && !quick_map::sample_cells_locked(known.ctrl)) {quick_map::tell(3);quick_map::drop();known=quick_map::Sources();}
    struct Heights {explicit Heights(const float *h) {drawn_heights=h;}~Heights() {drawn_heights=nullptr;}} heights(known.height);(void)heights;
    if(known.ctrl) {
        spread(CtrlSize,[&](unsigned z) {memcpy(shadow_ctrl.data()+static_cast<size_t>(z)*CtrlSize,known.ctrl+static_cast<size_t>(z)*CtrlSize,CtrlSize*4);});
        written=CtrlSize*CtrlSize;
        for(unsigned hex=0;hex<HexCount;++hex)if(quick_map::near_season(hex))write_cell(shadow_ctrl,original_ctrl,hex,cell_goal(hex));
        if(known.ctrl!=original_ctrl.data()) {if(quick_map::depth_ready || !quick_map::mask_locked())quick_map::make=0;++quick_map::used;}   // a file without the depths is made again
    }
    else spread(parts,part);
    if(!known.ctrl)for(unsigned short hex:cells)if(rim(hex))written.fetch_add(write_cell(shadow_ctrl,original_ctrl,hex,cell_goal(hex)));
    pixels+=written.load();BULK_STEP(1);
    profile_upload(context,ctrl_texture,0,nullptr,shadow_ctrl.data(),CtrlPitch,0);
    if(ctrl_work_count) {
        std::vector<unsigned char> own;
        try {own.resize(turned.size());} catch(...) {own.clear();}
        if(own.empty())for(unsigned short hex:cells)mirror_cell_locked(context,hex);
        else {
            spread(CtrlSize,[&](unsigned z) {
                for(unsigned x=0;x<CtrlSize;++x) {
                    const unsigned o=ctrl_owner(static_cast<int>(x),static_cast<int>(z));if(o>=HexCount || !mine[o])continue;
                    const D3D11_BOX b=ctrl_box(o);if(x<b.left || x>=b.right || z<b.top || z>=b.bottom)continue;
                    const size_t at=static_cast<size_t>(z)*CtrlSize+x;own[at]=1;turned[at]=to_rgba(shadow_ctrl[at]);
                }
            });
            // map1223-80 (user 「우리 그림으로 교체할떄 렉이 좀걸리는데」): the rim's cells, a pixel of theirs may lie in no box above, were 24,000 of
            // the 24,768 uploads of a whole map (0.2 s). The colour is the shadow's whoever owns the pixel, so they join the same rectangles.
            for(unsigned short hex:cells)if(rim(hex)) {
                const D3D11_BOX b=ctrl_box(hex);
                for(unsigned z=b.top;z<b.bottom;++z)for(unsigned x=b.left;x<b.right;++x)if(ctrl_owns(hex,static_cast<int>(x),static_cast<int>(z))) {
                    const size_t at=static_cast<size_t>(z)*CtrlSize+x;own[at]=1;turned[at]=to_rgba(shadow_ctrl[at]);
                }
            }
            upload_marked(context,ctrl_work,ctrl_work_count,turned.data(),CtrlSize,own);
        }
    }
    BULK_STEP(2);
    // map1223-80: a marked or bent cell worked out just now has not moved since; the others (a neighbour of a shape bends too; the map's rim, whose pixels belong to two cells) are asked as ever
    std::vector<unsigned char> moved;
    if(shapes_live && wet_ready_locked()) {
        std::vector<unsigned short> rest;std::vector<unsigned> place;std::vector<unsigned char> rest_moved;moved.assign(cells.size(),0);
        for(unsigned k=0;k<cells.size();++k)if(outer_cell(cells[k]) || (!has_goal[cells[k]] && !bent[cells[k]])) {rest.push_back(cells[k]);place.push_back(k);}
        wet_refresh_all_locked(rest,rest_moved);for(size_t i=0;i<rest.size();++i)moved[place[i]]=rest_moved[i];
    } else wet_refresh_all_locked(cells,moved);
    BULK_STEP(3);
    if(shapes_live && !wet_now.empty() && !known.depth)shore_all(shore_drawn,wet_now);
    BULK_STEP(4);
    for(unsigned k=0;k<count;++k) {
        const unsigned short hex=cells[k];
        if(stamp_upload_locked(hex,moved[k]?kShoreReach:0))++mask_cells;
        else {const unsigned updated=height_cell_locked(context,hex);if(updated) {++mask_cells;mask_pixels+=updated;}}
    }
#ifndef NO_RUNTIME_LOG
    readback_locked(context,cells[0]);
#endif
    return count;
}
#include "native_terrain_shade.inl"
#include "native_small_map.inl"
#include "native_start_backdrop.inl"
void on_present(ID3D11DeviceContext *context) {
    TERRAIN_SCOPE(RenderUpload);
    {TERRAIN_SCOPE(SeasonFrame);season_bake::frame(context);}   // local268: its own share of render_on_present (Fable advice)
    if(!context || !active())return;
#ifndef NO_RUNTIME_LOG
    if(InterlockedCompareExchange(&present_reported,1,0)==0)log_event("terrain_render_present",1,0,0);
#endif
    if(!needs_present())return;
    unsigned cells=0,pixels=0,mask_cells=0,mask_pixels=0;
    // map1223-72: while a load works out a whole map the picture goes on moving; the map is drawn in a later frame
    if(!TryAcquireSRWLockExclusive(&ctrl_lock)) {
        if(InterlockedCompareExchange(&batch_works,0,0)>0)return;
        AcquireSRWLockExclusive(&ctrl_lock);
    }
#ifndef NO_RUNTIME_LOG
    // local268 (Fable advice): is a growing UpdateSubresource count more work textures, or more cells? terrain_render_upload's
    // third field = ctrl work textures | height work << 8 | mask work << 16; water_mask_upload's = UpdateSubresource calls.
    upload_calls=0;unsigned bulk_cells=0,bulk_ms=0;
    const unsigned work_counts=(ctrl_work_count&0xFF)|(height_work_count&0xFF)<<8|(mask_work_count&0xFF)<<16;
#endif
    if(ctrl_texture && !render_failed) {
        // local142: a time budget (3 ms, at least 8 cells) besides the 256-cell cap, so a day that changes hundreds of cells
        // spreads its uploads over several frames instead of stalling one; the rest waits in the queue as before.
        // local144: the heights are done once for the frame's cells after the loop (flush_upload_locked), so a cell costs only its
        // control pixels here; the frame also stops at kUploadPixels stamped height pixels.
        LARGE_INTEGER budget_start,budget_now,budget_freq;QueryPerformanceCounter(&budget_start);QueryPerformanceFrequency(&budget_freq);
        bool confirmed=false;
        if(bulk_draw && bulk_due && natural_edges && dirty_count>=kBulkCells) {
            InterlockedExchange(&map_drawing,1);cells=bulk_locked(context,pixels,mask_cells,mask_pixels);bulk_ran=true;BULK_STEP(5);
#ifndef NO_RUNTIME_LOG
            bulk_cells=cells;
#endif
        }
        bulk_due=false;
        while(dirty_count && cells<FrameLimit && up_pixels<(shapes_live?kUploadPixels/2:kUploadPixels)) {
            if(cells>=8) {QueryPerformanceCounter(&budget_now);if((budget_now.QuadPart-budget_start.QuadPart)*1000>budget_freq.QuadPart*frame_budget_ms)break;}
            unsigned hex=dirty_hex[dirty_head];dirty_head=(dirty_head+1)%HexCount;--dirty_count;queued[hex]=false;
            D3D11_BOX box=ctrl_box(hex);unsigned written=write_cell(shadow_ctrl,original_ctrl,hex,cell_goal(hex));   // 2026-12-05: warped box
            if(written) {
                profile_upload(context,ctrl_texture,0,&box,shadow_ctrl.data()+static_cast<size_t>(box.top)*CtrlSize+box.left,CtrlPitch,0);
                mirror_cell_locked(context,hex);
                if(!confirmed) {confirm_release_masks_locked(context);confirmed=true;}
                if(shapes_live)wet_ready_locked();   // te1222
                if(stamp_upload_locked(hex,wet_refresh_locked(hex)?kShoreReach:0))++mask_cells;
                else {unsigned updated=height_cell_locked(context,hex);if(updated){++mask_cells;mask_pixels+=updated;}}
            }
#ifndef NO_RUNTIME_LOG
            if(written && cells==0)readback_locked(context,hex);
#endif
            ++cells;pixels+=written;
        }
        mask_pixels+=flush_upload_locked(context);
        if(bulk_ran) {bulk_ran=false;quick_map::after_draw_locked();quick_map::drawn_locked();}
        else if(quick_map::make==2)quick_map::after_draw_locked();   // a save while a few cells were still to be drawn
        else if(!dirty_count && quick_map::memo_key)quick_map::drawn_locked();   // a season's big day kept them for nothing
#ifndef NO_RUNTIME_LOG
        if(bulk_cells) {BULK_STEP(6);QueryPerformanceCounter(&budget_now);bulk_ms=static_cast<unsigned>((budget_now.QuadPart-budget_start.QuadPart)*1000/budget_freq.QuadPart);}
#endif
    }
    if(!render_failed)rapid_shade::frame(context);   // te1222-7: the dark band of the 격류 cells
    if(!render_failed)small_map::frame(context);   // map1223-62
    if(!render_failed)backdrop::frame(context);   // map1223-73
    if(!dirty_count)mask_mirror_pending=false;
#ifndef NO_RUNTIME_LOG
    const unsigned frame_uploads=upload_calls;if(bulk_cells)BULK_STEP(7);
#endif
    InterlockedExchange(&map_drawing,0);publish_pending_locked();ReleaseSRWLockExclusive(&ctrl_lock);
#ifndef NO_RUNTIME_LOG
    if(bulk_cells) {
        log_event("terrain_render_bulk",bulk_cells,bulk_ms,frame_uploads);
        for(unsigned n=1;n<8;++n)if(bulk_us[n]>=2000)log_event("terrain_bulk_part",n,bulk_us[n],0);   // 1 pattern, 2 its upload, 3 water, 4 shores, 5 cells, 6 heights, 7 the rest
    }
    if(cells)log_event("terrain_render_upload",cells,pixels,work_counts);
    if(mask_cells)log_event("water_mask_upload",mask_cells,mask_pixels,frame_uploads);
#else
    (void)pixels;(void)mask_cells;(void)mask_pixels;
#endif
}
// D3D11 is supplied by Windows, not by an EXE RVA. Admit only its executable
// implementation and its own immutable vtable; retain and recheck 16 original
// bytes before publication. A foreign proxy/slot disables only this observer.
static bool original_site(void **table,CreateTexture2D original) {
#ifdef TERRAIN_RENDER_FIXTURE
    return terrain_render_fixture_site(table,reinterpret_cast<void *>(original));
#else
    HMODULE code=nullptr,data=nullptr;
    auto address=reinterpret_cast<const wchar_t *>(original);
    if(!original || !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,address,&code) ||
       !GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,reinterpret_cast<const wchar_t *>(table),&data) ||
       data!=code)return false;
    // User 2026-10-29: a game-folder forwarding proxy can own the basename.
    // Validate the actual code/table module against the system DLL's full path.
    wchar_t path[MAX_PATH]={},system[MAX_PATH]={};
    DWORD length=GetModuleFileNameW(code,path,MAX_PATH);
    UINT system_length=GetSystemDirectoryW(system,MAX_PATH);
    constexpr wchar_t suffix[]=L"\\d3d11.dll";
    if(!length || length>=MAX_PATH || !system_length ||
       system_length+sizeof(suffix)/sizeof(*suffix)>MAX_PATH ||
       wcscat_s(system,MAX_PATH,suffix) || _wcsicmp(path,system))return false;
    MEMORY_BASIC_INFORMATION info={};
    if(!VirtualQuery(reinterpret_cast<void *>(original),&info,sizeof(info)) || info.State!=MEM_COMMIT ||
       (info.Protect&(PAGE_GUARD|PAGE_NOACCESS)))return false;
    return (info.Protect&(PAGE_EXECUTE|PAGE_EXECUTE_READ|PAGE_EXECUTE_READWRITE|PAGE_EXECUTE_WRITECOPY))!=0;
#endif
}
#include "native_season_probe.inl"
#include "native_season_bake.inl"
static bool season_site(void **table,void *function) {return original_site(table,reinterpret_cast<CreateTexture2D>(function));}
static bool probe_on() {
#ifndef NO_RUNTIME_LOG
    return season_probe::on();
#else
    return false;
#endif
}
#ifndef NO_RUNTIME_LOG
static bool probe_site(void **table,void *function) {return original_site(table,reinterpret_cast<CreateTexture2D>(function));}
#endif
#if !defined(NO_RUNTIME_LOG) && !defined(SPLIT_COMBAT)
// local266 diagnostics: 56,000 textures in 7.4 minutes went through this hook (local263); texture_caller names who asks.
static terrain_profile::CallerTally texture_callers{"texture_caller",8192};
// local268 diagnostics (user 2026-11-19 "지형그리기 쪽도", Fable advice): are the ~2.6 creations per frame from 94DC79 the
// game's own? One call in 64 walks 16 frames above the hook's caller for the first SAN14 DLL frame and keeps the desc;
// every 256 samples the eight commonest are logged as texture_origin (caller code, first SAN14 code or 0xFFFFFFFF = none,
// samples) and texture_origin_desc (width | height << 16, format | initial data << 16 | mip levels << 20, bind flags).
// A creation of 20 ms or more logs texture_slow (width | height << 16, format | initial << 16, us), at most 64 a run.
// Not in the render fixtures (no diagnostics switch there).
#if !defined(TERRAIN_RENDER_FIXTURE)
namespace texture_origin {
struct Slot {unsigned ret,san,size,format,bind,count;};
static Slot slots[32];static unsigned used,samples;static SRWLOCK lock=SRWLOCK_INIT;
static volatile LONG calls,slow_lines;static LONGLONG frequency;
__declspec(noinline) static void sample(void *ret,const D3D11_TEXTURE2D_DESC *desc,bool initial) {
    void *frames[32]={};
    const USHORT got=RtlCaptureStackBackTrace(1,32,frames,nullptr);
    unsigned at=0;while(at<got && frames[at]!=ret)++at;
    const unsigned code=terrain_profile::CallerTally::code(ret);unsigned san=(code&0x80000000u) && code!=0xFFFFFFFFu?code:0xFFFFFFFFu;
    for(unsigned i=at+1;san==0xFFFFFFFFu && i<got && i<=at+16;++i) {
        const unsigned c=terrain_profile::CallerTally::code(frames[i]);
        if(c!=0xFFFFFFFFu && (c&0x80000000u))san=c;
    }
    const unsigned size=desc?(desc->Width&0xFFFF)|(desc->Height<<16):0;
    const unsigned format=desc?(static_cast<unsigned>(desc->Format)&0xFFFF)|(initial?1u<<16:0u)|((desc->MipLevels&0xFFF)<<20):0;
    const unsigned bind=desc?desc->BindFlags:0;
    AcquireSRWLockExclusive(&lock);
    unsigned i=0;
    while(i<used && !(slots[i].ret==code && slots[i].san==san && slots[i].size==size && slots[i].format==format && slots[i].bind==bind))++i;
    if(i<used)++slots[i].count;
    else if(used<32)slots[used++]={code,san,size,format,bind,1};
    if(++samples>=256) {
        for(unsigned rank=0;rank<8 && rank<used;++rank) {
            unsigned best=rank;for(unsigned k=rank+1;k<used;++k)if(slots[k].count>slots[best].count)best=k;
            std::swap(slots[rank],slots[best]);const Slot &s=slots[rank];
            log_event("texture_origin",s.ret,s.san,s.count);
            log_event("texture_origin_desc",s.size,s.format,s.bind);
        }
        used=samples=0;
    }
    ReleaseSRWLockExclusive(&lock);
}
struct Watch {
    const D3D11_TEXTURE2D_DESC *desc;bool initial;LARGE_INTEGER start;
    Watch(void *ret,const D3D11_TEXTURE2D_DESC *d,bool i):desc(d),initial(i) {
        QueryPerformanceCounter(&start);
        if(diagnostic_logging && (static_cast<unsigned>(InterlockedIncrement(&calls))&63u)==0)sample(ret,d,i);
    }
    ~Watch() {
        if(!diagnostic_logging)return;
        LARGE_INTEGER end;QueryPerformanceCounter(&end);
        if(!frequency) {LARGE_INTEGER f;QueryPerformanceFrequency(&f);frequency=f.QuadPart;}
        const unsigned long long us=frequency>0?static_cast<unsigned long long>(end.QuadPart-start.QuadPart)*1000000ull/static_cast<unsigned long long>(frequency):0;
#ifdef APPEAR_PROBE
        if(desc)appear_probe::texture(desc->Width,desc->Height,desc->BindFlags,end.QuadPart-start.QuadPart);   // army appearance parts
#endif
        if(us>=20000 && InterlockedIncrement(&slow_lines)<=64)
            log_event("texture_slow",desc?(desc->Width&0xFFFF)|(desc->Height<<16):0,
                      desc?(static_cast<unsigned>(desc->Format)&0xFFFF)|(initial?1u<<16:0u):0,us>0xFFFFFFFFull?0xFFFFFFFFu:static_cast<unsigned>(us));
    }
};
}
#endif
#endif
static HRESULT STDMETHODCALLTYPE create_texture_2d(ID3D11Device *dev,const D3D11_TEXTURE2D_DESC *desc,
    const D3D11_SUBRESOURCE_DATA *initial,ID3D11Texture2D **out) { COST_SCOPE("terrain_render::create_texture_2d");
    TERRAIN_CALLER(texture_callers);
#if !defined(NO_RUNTIME_LOG) && !defined(SPLIT_COMBAT) && !defined(TERRAIN_RENDER_FIXTURE)
    texture_origin::Watch texture_watch(_ReturnAddress(),desc,initial!=nullptr);
#endif
    TERRAIN_SCOPE(TextureHook);
    terrain_profile::Function<CreateTexture2D,terrain_profile::Id::TextureNative> original{nullptr};
    bool observing=false;
    auto table=*reinterpret_cast<void ***>(dev);
    AcquireSRWLockShared(&slot_lock);
    for(const auto &s:slots)if(s.table==table){original=s.original;break;}
    observing=permitted && !stopping && !season_bake::inside;   // our own season copies pass straight through
    ReleaseSRWLockShared(&slot_lock);
    // An installed slot always has a saved original, including during restore.
    bool capture=false;
    if(observing && active() && out && control_desc(desc,initial)) {
        AcquireSRWLockShared(&ctrl_lock);capture=!render_failed;ReleaseSRWLockShared(&ctrl_lock);
    }
    bool capture_attempt=capture;
    D3D11_TEXTURE2D_DESC writable={};D3D11_SUBRESOURCE_DATA patched={};
    const D3D11_SUBRESOURCE_DATA *create_initial=initial;
    std::vector<unsigned> base,shadow;unsigned initial_cells=0;
    if(capture) {
        try {
            base.resize(static_cast<size_t>(CtrlSize)*CtrlSize);
            auto bytes=static_cast<const unsigned char *>(initial[0].pSysMem);
            for(unsigned row=0;row<CtrlSize;++row)memcpy(base.data()+static_cast<size_t>(row)*CtrlSize,
                bytes+static_cast<size_t>(row)*initial[0].SysMemPitch,CtrlPitch);
            shadow=base;
            AcquireSRWLockShared(&ctrl_lock);
            std::vector<uint8_t> around(HexCount,0);   // 2026-12-05 natural edges: an edited cell and its neighbours
            for(unsigned hex=0;hex<HexCount;++hex)if(cell_goal(hex)!=RestoreOriginal) {
                const int row=static_cast<int>(hex/220),col=static_cast<int>(hex%220);
                for(int r=row-1;r<=row+1;++r)for(int k=col-1;k<=col+1;++k)if(r>=0 && r<220 && k>=0 && k<220 && (natural_edges || (r*220+k)==static_cast<int>(hex)))around[static_cast<size_t>(r*220+k)]=1;
            }
            for(unsigned hex=0;hex<HexCount;++hex)if(around[hex]) {
                if(write_cell(shadow,base,hex,cell_goal(hex)) && cell_goal(hex)!=RestoreOriginal)++initial_cells;
            }
            ReleaseSRWLockShared(&ctrl_lock);
            writable=*desc;writable.Usage=D3D11_USAGE_DEFAULT;
            if(initial_cells){patched={shadow.data(),CtrlPitch,0};create_initial=&patched;}
        } catch(...) {
            AcquireSRWLockExclusive(&ctrl_lock);render_failed=true;discard_ctrl_locked();ReleaseSRWLockExclusive(&ctrl_lock);capture=false;
        }
#ifndef NO_RUNTIME_LOG
        if(capture)log_event("terrain_render_initial",initial_cells,0,0);
#endif
    }
    // R3: the height asset is made writable the same way; its pixels stay native.
    bool height_capture=!capture && observing && active() && out && height_desc(desc,initial);
    std::vector<float> height_base;
    if(height_capture) {
        AcquireSRWLockShared(&ctrl_lock);height_capture=!render_failed;ReleaseSRWLockShared(&ctrl_lock);
    }
    if(height_capture) {
        try {
            height_base.resize(static_cast<size_t>(CtrlSize)*CtrlSize);
            auto bytes=static_cast<const unsigned char *>(initial[0].pSysMem);
            for(unsigned row=0;row<CtrlSize;++row)memcpy(height_base.data()+static_cast<size_t>(row)*CtrlSize,
                bytes+static_cast<size_t>(row)*initial[0].SysMemPitch,CtrlPitch);
            writable=*desc;writable.Usage=D3D11_USAGE_DEFAULT;
        } catch(...) {height_capture=false;}
    }
    bool mask_capture=observing && active() && out && mask_desc(desc,initial);
    WaterMask mask_base;
    if(mask_capture) {
        AcquireSRWLockExclusive(&ctrl_lock);
        // A newly created immutable asset after a confirmed one is a new load
        // generation. Never carry its old mapping or original bytes across it.
        mask_fit_attempted=mask_ready=false;
        if(mask_count>=MaxMasks)mask_overflow=true;
        queue_mask_targets_locked();
        mask_capture=!render_failed && mask_count<MaxMasks;
        ReleaseSRWLockExclusive(&ctrl_lock);
    }
    if(mask_capture) {
        try {
            mask_base.original.resize(static_cast<size_t>(MaskSize)*MaskSize);
            auto bytes=static_cast<const unsigned char *>(initial[0].pSysMem);
            for(unsigned row=0;row<MaskSize;++row)memcpy(mask_base.original.data()+static_cast<size_t>(row)*MaskSize,
                bytes+static_cast<size_t>(row)*initial[0].SysMemPitch,MaskPitch);
            mask_base.shadow=mask_base.original;
            writable=*desc;writable.Usage=D3D11_USAGE_DEFAULT;
        } catch(...) {mask_capture=false;}
    }
    // te1222-7: the picture of the dark band becomes DEFAULT with the same bytes; rapid_shade redraws it near changed 격류 cells.
    bool shade_capture=false;std::vector<unsigned char> shade_bytes,shade_light;
    if(!capture && !height_capture && !mask_capture && observing && active() && out && rapid_shade::described(desc,initial)) {
        try {shade_capture=rapid_shade::take(initial,shade_bytes,shade_light);} catch(...) {shade_capture=false;}
        if(shade_capture) {writable=*desc;writable.Usage=D3D11_USAGE_DEFAULT;}
    }
    // map1223-62: the UI atlas with the small map's picture, the same way.
    bool small_capture=false;std::vector<unsigned char> small_bytes;
    if(!capture && !height_capture && !mask_capture && !shade_capture && observing && active() && out && small_map::described(desc,initial)) {
        try {small_capture=small_map::take(initial,small_bytes);} catch(...) {small_capture=false;}
        if(small_capture) {writable=*desc;writable.Usage=D3D11_USAGE_DEFAULT;}
    }
    // map1223-73: the painted picture around the map of the screens before a game.
    bool backdrop_capture=false;std::vector<unsigned char> backdrop_bytes;
    if(!capture && !height_capture && !mask_capture && !shade_capture && !small_capture && observing && active() && out && backdrop::described(desc,initial)) {
        try {backdrop_capture=backdrop::take(initial,backdrop_bytes);} catch(...) {backdrop_capture=false;}
        if(backdrop_capture) {writable=*desc;writable.Usage=D3D11_USAGE_DEFAULT;}
#ifndef NO_RUNTIME_LOG
        else log_event("start_backdrop_other",static_cast<unsigned>(desc->Format),0,0);
#endif
    }
#ifndef NO_RUNTIME_LOG
    if(!small_capture)small_map::missed(desc,initial,!(observing && active())?3u:small_map::described(desc,initial)?1u:2u);
#endif
#ifndef NO_RUNTIME_LOG
    // Season G0: tint only textures this module does not already capture.
    season_probe::TintStore tint_store;unsigned tint_ordinal=0;int tinted=-1;
    if(observing && out && !capture && !height_capture && !mask_capture)
        if(auto t=season_probe::tint(desc,initial,tint_store,tint_ordinal)){create_initial=t;tinted=static_cast<int>(tint_ordinal);}
    double probe_start=season_probe::now_ms();
#endif
    // 4계절 G1a: the two ground map textures become DEFAULT (same contents) so baked seasons can be copied in.
    const int season_kind=observing && out && !capture && !height_capture && !mask_capture && create_initial==initial?season_bake::kind(desc,initial):-1;
    if(season_kind>=0){writable=*desc;writable.Usage=D3D11_USAGE_DEFAULT;writable.CPUAccessFlags=0;}
    // R2 materials: the three 19-layer detail arrays are created with 4 generated layers more.
    const bool mat_match=season_kind<0 && observing && out && !capture && !height_capture && !mask_capture && create_initial==initial && season_bake::mat_match(desc,initial);
    season_bake::MatExt mat_ext;bool mat_built=false;
    if(mat_match){try {mat_built=season_bake::mat_extend(desc,initial,mat_ext);} catch(...) {mat_built=false;}}
    if(mat_built) {
        HRESULT r=original(dev,&mat_ext.desc,mat_ext.init.data(),out);
        season_bake::mat_created(true,SUCCEEDED(r),mat_ext.cls);
        if(SUCCEEDED(r))return r;
    } else if(mat_match)season_bake::mat_created(true,false,-1);
    HRESULT result;
    {COST_ORIG("create_texture_2d:original");   // the D3D11 driver call; the mod part is the capture and copy around it
     result=original(dev,(capture || height_capture || mask_capture || shade_capture || small_capture || backdrop_capture || season_kind>=0)?&writable:desc,create_initial,out);}
    if(season_kind>=0) {
        if(FAILED(result))result=original(dev,desc,initial,out);
        else if(*out)season_bake::map_created(dev,season_kind,desc,initial,*out);
    }
    if(observing && SUCCEEDED(result) && out && *out)season_bake::source_created(dev,desc,create_initial);
#ifndef NO_RUNTIME_LOG
    if(tinted>=0 && FAILED(result))result=original(dev,desc,initial,out);
    if(observing)season_probe::texture_created(desc,initial,result,season_probe::now_ms()-probe_start,tinted);
#endif
    if(shade_capture) {
        if(FAILED(result))result=original(dev,desc,initial,out);
        else if(*out) {
            AcquireSRWLockExclusive(&ctrl_lock);
            if(!render_failed)rapid_shade::created(*out,dev,shade_bytes,shade_light);
            shade_due_locked();ReleaseSRWLockExclusive(&ctrl_lock);
        }
#ifndef NO_RUNTIME_LOG
        log_event("rapid_shade_capture",desc->Format,SUCCEEDED(result)?1u:0u,desc->Usage);
#endif
    }
    if(small_capture) {
        if(FAILED(result))result=original(dev,desc,initial,out);
        else if(*out) {
            AcquireSRWLockExclusive(&ctrl_lock);
            if(!render_failed)small_map::created(*out,dev,small_bytes);
            shade_due_locked();ReleaseSRWLockExclusive(&ctrl_lock);
        }
#ifndef NO_RUNTIME_LOG
        log_event("small_map_capture",desc->Format,SUCCEEDED(result)?1u:0u,desc->Usage);
#endif
    }
    if(backdrop_capture) {
        if(FAILED(result))result=original(dev,desc,initial,out);
        else if(*out) {
            AcquireSRWLockExclusive(&ctrl_lock);
            if(!render_failed)try {backdrop::created(*out,dev,backdrop_bytes);} catch(...) {backdrop::drop();}
            shade_due_locked();ReleaseSRWLockExclusive(&ctrl_lock);
        }
#ifndef NO_RUNTIME_LOG
        log_event("start_backdrop_capture",desc->Format,SUCCEEDED(result)?1u:0u,desc->Usage);
#endif
    }
    if(mask_capture) {
        if(FAILED(result))result=original(dev,desc,initial,out);
        else if(*out) {
            AcquireSRWLockExclusive(&ctrl_lock);
            if(!render_failed && mask_count<MaxMasks) {
                WaterMask &m=water_masks[mask_count++];
                (*out)->AddRef();m.texture=*out;m.device=dev;
                m.original.swap(mask_base.original);m.shadow.swap(mask_base.shadow);
                // Publish the changed candidate set atomically with invalidation.
                mask_fit_attempted=mask_ready=false;queue_mask_targets_locked();
            }
#ifndef NO_RUNTIME_LOG
            log_event("water_mask_capture",mask_count,0,0);
            if(mask_count)dump_mask_capture(water_masks[mask_count-1].original,mask_count);   // local394 diagnostic (own thread)
#endif
            ReleaseSRWLockExclusive(&ctrl_lock);
        }
    }
    if(height_capture) {
        if(FAILED(result))result=original(dev,desc,initial,out);
        else if(*out) {
            AcquireSRWLockExclusive(&ctrl_lock);
#ifdef NO_RUNTIME_LOG
            if(height_texture)discard_masks_locked();
#endif
            (*out)->AddRef();discard_height_locked();height_texture=*out;height_device=dev;
            original_height.swap(height_base);shadow_height=original_height;
#ifndef NO_RUNTIME_LOG
            dump_height_once(original_height);   // local391 diagnostic: the shipped heights once (own thread)
#endif
            mask_fit_attempted=mask_ready=false;
            heights_recompute=true;coast_dirty=true;   // local382: the edits' local heights read these heights
            ReleaseSRWLockExclusive(&ctrl_lock);
        }
#ifndef NO_RUNTIME_LOG
        log_event("terrain_render_capture",desc->Format,SUCCEEDED(result) && height_texture?1:0,1);
#endif
    }
    if(capture_attempt) {
        bool saved=false;
        if(capture && FAILED(result)) {
            AcquireSRWLockExclusive(&ctrl_lock);render_failed=true;discard_ctrl_locked();ReleaseSRWLockExclusive(&ctrl_lock);
            // Session fallback: preserve the native descriptor, arguments and HRESULT.
            result=original(dev,desc,initial,out);
        } else if(capture && *out) {
                AcquireSRWLockExclusive(&ctrl_lock);
                if(!render_failed) {
                    (*out)->AddRef();discard_ctrl_locked();ctrl_texture=*out;ctrl_device=dev;
#ifndef NO_RUNTIME_LOG
                    ctrl_create=original;
#endif
                    original_ctrl.swap(base);shadow_ctrl.swap(shadow);retain_pending_locked();clear_queue_locked();world_transition=false;resync_needed=true;saved=true;
#ifndef NO_RUNTIME_LOG
                    dump_ctrl_once(original_ctrl);   // 2026-12-04 diagnostic: the shipped control map once (own thread)
#endif
                }
                ReleaseSRWLockExclusive(&ctrl_lock);
        }
#ifndef NO_RUNTIME_LOG
        log_event("terrain_render_capture",desc->Format,saved?1:0,0);
#else
        (void)saved;
#endif
    }
    if(SUCCEEDED(result) && observing && out && *out && active() && work_desc(desc,initial)) {
        unsigned kept=0;
        AcquireSRWLockExclusive(&ctrl_lock);
        // Pair only with the asset captured for this device; any later pair is ignored.
        if(ctrl_texture && ctrl_device==dev && !render_failed && ctrl_work_count<MaxWork) {
            (*out)->AddRef();ctrl_work[ctrl_work_count++]=*out;kept=ctrl_work_count;
            // Cells uploaded before this texture existed must be mirrored again.
            for(unsigned hex=0;hex<HexCount;++hex)if(has_goal[hex])enqueue_around_locked(hex);
            whole_map_due_locked();publish_pending_locked();
        }
        ReleaseSRWLockExclusive(&ctrl_lock);
#ifndef NO_RUNTIME_LOG
        log_event("terrain_render_work",static_cast<unsigned>(desc->Format),kept,0);
#else
        (void)kept;
#endif
    }
    if(SUCCEEDED(result) && observing && out && *out && active() && height_work_desc(desc,initial)) {
        unsigned kept=0;
        AcquireSRWLockExclusive(&ctrl_lock);
        if(height_texture && height_device==dev && !render_failed && height_work_count<MaxWork) {
            (*out)->AddRef();height_work[height_work_count++]=*out;kept=height_work_count;
            for(unsigned hex=0;hex<HexCount;++hex)if(has_goal[hex])enqueue_around_locked(hex);
            whole_map_due_locked();publish_pending_locked();
        }
        ReleaseSRWLockExclusive(&ctrl_lock);
#ifndef NO_RUNTIME_LOG
        log_event("terrain_render_work",static_cast<unsigned>(desc->Format),kept,1);
#else
        (void)kept;
#endif
    }
    if(SUCCEEDED(result) && observing && out && *out && active() && mask_work_desc(desc,initial)) {
        unsigned kept=0;
        AcquireSRWLockExclusive(&ctrl_lock);
        bool same_device=false;
        for(const auto &m:water_masks)if(m.texture && m.device==dev)same_device=true;
        if(same_device && !render_failed && mask_work_count<MaxWork) {
            (*out)->AddRef();mask_work[mask_work_count++]=*out;kept=mask_work_count;
            // Preserve the actual shadow for exact rollback if a late candidate
            // makes release selection ambiguous before this mirror is uploaded.
            mask_mirror_pending=true;
            for(unsigned hex=0;hex<HexCount;++hex)if(has_goal[hex])enqueue_around_locked(hex);
            whole_map_due_locked();publish_pending_locked();
        }
        ReleaseSRWLockExclusive(&ctrl_lock);
#ifndef NO_RUNTIME_LOG
        log_event("water_mask_work",desc->Format,kept,0);
#else
        (void)kept;
#endif
    }
#ifndef NO_RUNTIME_LOG
    if(SUCCEEDED(result) && desc && out && *out && observing && active() &&
       (target(*desc) || (desc->Width==2049 && desc->Height==2049))) {
        bool saved=false;unsigned saved_count=0;UINT words[4]={},pitch=0;
        AcquireSRWLockExclusive(&record_lock);
        if(desc->Width==2049 && desc->Height==2049)saw_2049=true;
        bool bc=bc_format(desc->Format);
        if(initial && initial[0].pSysMem && record_count<MaxTextures && target(*desc) && (!bc || bc_count<MaxBCTextures)) {
            // Only read the admitted first subresource, after the original call.
            // memcpy accepts unaligned source data; no texture/resource mapping.
            memcpy(words,initial[0].pSysMem,sizeof(words));pitch=initial[0].SysMemPitch;
            records[record_count++]={*out,desc->Width,desc->Height,desc->MipLevels,desc->ArraySize,desc->Format,
                desc->Usage,desc->BindFlags,desc->CPUAccessFlags,desc->MiscFlags,true,GetCurrentThreadId(),
                {words[0],words[1],words[2],words[3]},pitch};
            if(bc)++bc_count;
            saved=true;saved_count=record_count;
        }
        ReleaseSRWLockExclusive(&record_lock);
        if(saved) {
            log_event("terrain_texture",desc->Format,desc->Width,desc->Usage*100000u+desc->BindFlags*10u+(initial?1u:0u));
            log_event("terrain_texture_flags",desc->MipLevels*1000u+desc->ArraySize,desc->Height,desc->CPUAccessFlags*100000u+desc->MiscFlags);
            log_event("terrain_texture_data",words[0],words[1],words[2]);
            log_event("terrain_texture_pitch",pitch,desc->Format,words[3]);
            if(saved_count==MaxTextures)log_event("terrain_texture_full",saved_count,0,0);
        }
    }
#endif
    return result;
}
// local268 (user 2026-11-19 "페이블 조언 다해봐", Fable advice: about 46 us per Present, 1.0 s per run): the slot pointer and the
// 16 kept bytes are checked on every call as before; the module checks of original_site (module handles, file and system
// paths, page protection) ran on every Present for a (table, original) pair that was already admitted at publication and
// cannot change while the device lives. They now run on the first call and then on one call in 256.
static bool guards_locked() {
    static volatile LONG guard_calls;
    const bool full=(static_cast<unsigned>(InterlockedIncrement(&guard_calls))&0xFFu)==1;
    for(const auto &s:slots)if(s.published &&
        (s.table[CreateTexture2DSlot]!=reinterpret_cast<void *>(&create_texture_2d) ||
         (full && !original_site(s.table,s.original)) || memcmp(s.bytes,reinterpret_cast<void *>(s.original),sizeof(s.bytes))))return false;
    return true;
}
static bool guards_match() {
    AcquireSRWLockShared(&slot_lock);bool ok=guards_locked();ReleaseSRWLockShared(&slot_lock);return ok;
}
bool hooks_active() {
    AcquireSRWLockShared(&slot_lock);
    bool active=false;for(const auto &s:slots)if(s.published){active=true;break;}
    ReleaseSRWLockShared(&slot_lock);return active;
}
static bool install_device(ID3D11Device *dev,bool early) {
    bool installed=false,rejected=false,usable=false;
    AcquireSRWLockExclusive(&slot_lock);
    if(permitted && !stopping) {
        auto table=*reinterpret_cast<void ***>(dev);
        DeviceSlot *free=nullptr;bool known=false;
        for(auto &s:slots) {if(s.table==table)known=true;else if(!s.table && !free)free=&s;}
        if(!guards_locked())rejected=true;
        else if(known)usable=true;
        else if(!known && free) {
            auto original=reinterpret_cast<CreateTexture2D>(table[CreateTexture2DSlot]);
            if(!original_site(table,original))rejected=true;
            else {
                unsigned char bytes[16];memcpy(bytes,reinterpret_cast<void *>(original),sizeof(bytes));
                DWORD prior=0;
                if(VirtualProtect(table+CreateTexture2DSlot,sizeof(void *),PAGE_READWRITE,&prior)) {
                    // Validate again at publication; preserve foreign replacements.
                    if(table[CreateTexture2DSlot]==reinterpret_cast<void *>(original) &&
                       !memcmp(bytes,reinterpret_cast<void *>(original),sizeof(bytes))) {
                        if(!early)dev->AddRef();
                        *free={table,original,early?nullptr:dev,{},false};memcpy(free->bytes,bytes,sizeof(bytes));
                        void *previous=InterlockedCompareExchangePointer(table+CreateTexture2DSlot,
                            reinterpret_cast<void *>(&create_texture_2d),reinterpret_cast<void *>(original));
                        if(previous==reinterpret_cast<void *>(original)) {
                            usable=installed=free->published=true;
                        }
                        else {if(!early)dev->Release();*free={};rejected=true;}
                    } else rejected=true;
                    DWORD ignored=0;VirtualProtect(table+CreateTexture2DSlot,sizeof(void *),prior,&ignored);
                }
            }
        }
        // A failed probe must leave the real-device fallback available.
        if(rejected && !early)permitted=false;
    }
    ReleaseSRWLockExclusive(&slot_lock);
#ifndef NO_RUNTIME_LOG
    if(installed)log_event("terrain_texture_hook",early?2:1,0,0);
    if(rejected && !early)log_event("feature_guard_mismatch",28,0,0);
#else
    (void)installed;
#endif
    return usable;
}
void install_early() {
#ifdef SAN14_WATER_DIAG_INCLUDED
    water_diag::mask_sample=&confirm_mask;
    water_diag::install_early();
#endif
    if(!active() && !probe_on() && !season_bake::on())return;
    AcquireSRWLockExclusive(&slot_lock);
    bool attempt=!early_attempted && permitted && !stopping;
    if(attempt)early_attempted=true;
    ReleaseSRWLockExclusive(&slot_lock);
    if(!attempt)return;
    wchar_t system[MAX_PATH]={};
    UINT length=GetSystemDirectoryW(system,MAX_PATH);
    constexpr wchar_t suffix[]=L"\\d3d11.dll";
    if(!length || length+sizeof(suffix)/sizeof(*suffix)>MAX_PATH || wcscat_s(system,MAX_PATH,suffix))return;
    HMODULE library=LoadLibraryW(system);if(!library)return;
    auto create=reinterpret_cast<decltype(&D3D11CreateDevice)>(GetProcAddress(library,"D3D11CreateDevice"));
    ID3D11Device *temporary=nullptr;
    HRESULT result=create?create(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&temporary,nullptr,nullptr):E_FAIL;
    bool installed=SUCCEEDED(result) && temporary && install_device(temporary,true);
    if(installed)season_bake::install_ps(temporary,&season_site);
#ifndef NO_RUNTIME_LOG
    if(installed)season_probe::install(temporary,&probe_site);
#endif
    if(installed) {
        AcquireSRWLockExclusive(&slot_lock);
        early_table=*reinterpret_cast<void ***>(temporary);early_library=library;
        ReleaseSRWLockExclusive(&slot_lock);
    }
    if(temporary)temporary->Release();
    if(!installed)FreeLibrary(library);
}
void on_device(ID3D11Device *dev) {
    TERRAIN_SCOPE(RenderDevice);
#ifdef SAN14_WATER_DIAG_INCLUDED
    water_diag::mask_sample=&confirm_mask;
    water_diag::on_device(dev);
#endif
    if(!dev)return;
#ifndef NO_RUNTIME_LOG
    if(season_probe::on())season_probe::install(dev,&probe_site);
#endif
    season_bake::install_ps(dev,&season_site);
    if(!active()) {if(probe_on() || season_bake::on())install_device(dev,false);return;}
    AcquireSRWLockExclusive(&ctrl_lock);
    if(ctrl_texture && ctrl_device!=dev) {discard_ctrl_locked();resync_needed=true;}
    if(height_texture && height_device!=dev)discard_height_locked();
    for(const auto &m:water_masks)if(m.texture && m.device!=dev){discard_masks_locked();break;}
    if(rapid_shade::texture && rapid_shade::owner_device!=dev)rapid_shade::drop();
    if(small_map::texture && small_map::owner_device!=dev)small_map::drop();
    if(backdrop::texture && backdrop::owner_device!=dev)backdrop::drop();
    ReleaseSRWLockExclusive(&ctrl_lock);
#ifndef NO_RUNTIME_LOG
    int match=-1;
    AcquireSRWLockExclusive(&slot_lock);
    if(early_table && !stopping) {
        auto table=*reinterpret_cast<void ***>(dev);bool seen=false;
        for(unsigned i=0;i<reported_count;++i)if(reported_tables[i]==table)seen=true;
        if(!seen && reported_count<MaxTables) {
            reported_tables[reported_count++]=table;match=table==early_table?1:0;
        }
    }
    ReleaseSRWLockExclusive(&slot_lock);
    if(match>=0)log_event("terrain_texture_table",static_cast<unsigned>(match),0,0);
#endif
    if(!install_device(dev,false)) {
        AcquireSRWLockExclusive(&ctrl_lock);render_failed=true;discard_ctrl_locked();ReleaseSRWLockExclusive(&ctrl_lock);
    }
}
static void before_world_change() {
    // R2b diagnostic: retain targets across a same-session reload. A different
    // save/new game can briefly inherit these until its sidecar resynchronizes.
    AcquireSRWLockExclusive(&ctrl_lock);world_transition=true;memset(cliff,0,sizeof(cliff));retain_pending_locked();clear_queue_locked();resync_needed=true;base_ready=false;ReleaseSRWLockExclusive(&ctrl_lock);
#ifndef NO_RUNTIME_LOG
    if(!active())return;
    AcquireSRWLockShared(&record_lock);bool missing=!saw_2049;ReleaseSRWLockShared(&record_lock);
    if(missing)log_event("terrain_texture_none",0,0,0);
#endif
}
void restore() {
#ifdef SAN14_WATER_DIAG_INCLUDED
    water_diag::restore();
#endif
#ifndef NO_RUNTIME_LOG
    season_probe::restore();
#endif
    season_bake::restore();
    AcquireSRWLockExclusive(&slot_lock);stopping=true;
    AcquireSRWLockExclusive(&ctrl_lock);render_failed=true;clear_targets_locked();discard_ctrl_locked();discard_height_locked();discard_masks_locked();rapid_shade::drop();small_map::drop();backdrop::drop();ReleaseSRWLockExclusive(&ctrl_lock);
    for(auto &s:slots)if(s.published) {
        DWORD prior=0;
        if(!VirtualProtect(s.table+CreateTexture2DSlot,sizeof(void *),PAGE_READWRITE,&prior))continue;
        InterlockedCompareExchangePointer(s.table+CreateTexture2DSlot,reinterpret_cast<void *>(s.original),reinterpret_cast<void *>(&create_texture_2d));
        DWORD ignored=0;VirtualProtect(s.table+CreateTexture2DSlot,sizeof(void *),prior,&ignored);
        s.published=false;
        // Keep saved call targets for any wrapper already entered before restore.
        if(s.keep){s.keep->Release();s.keep=nullptr;}
    }
    ReleaseSRWLockExclusive(&slot_lock);
}
struct Lifetime {~Lifetime(){restore();}};
static Lifetime lifetime;
}
#if defined(SPLIT_MODULE_FIXTURE)
namespace terrain_render {
// Fixture action 4 (native_split_install.inl): the device vtable already points at our hook -> mark the slot published.
void fixture_mark_published(void **table) {
    for(auto &s:slots)if(s.table==table && table[CreateTexture2DSlot]==reinterpret_cast<void *>(&create_texture_2d))s.published=true;
}
}
#endif
bool terrain_render_guards_match() {return terrain_render::guards_match();}
