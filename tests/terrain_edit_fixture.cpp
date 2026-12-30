#ifndef COST_SCOPE
#define COST_SCOPE(name) do {} while(0)
#endif
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <array>
#include <vector>
#include "../src/terrain_edit_policy.h"
using Obj=unsigned char *;
static unsigned checks=0;
static void require(bool ok,const char *name) {++checks;if(!ok) {fprintf(stderr,"FAIL %s (%u)\n",name,checks);ExitProcess(1);}}
static bool enabled=true;
static struct {bool convenience=true,terrain_edit=false,scenario_editor=false;} mod_features;
// 2026-12-04: the adapter's engine users and group with the standalone scenario editor (src/native_core.inl), so its case runs here too.
#define SAN14_TERRAIN_CORE_USERS (mod_features.terrain_edit || mod_features.scenario_editor)
#define SAN14_TERRAIN_CORE_GROUP (mod_features.convenience || mod_features.scenario_editor)
#define SAVE_HOST_FIXTURE   // save_host counts path() calls: the same path-IO counter the former merit_sidecar_path stub kept
static unsigned world_reads=0,native_reads=0;
#define io_paths save_host::path_calls
static unsigned char root[2],tile_data[8][32],unit_data[64],building_data[64];
static Obj current_world=root;
static std::array<Obj,48400> tiles={};
static std::array<Obj,501> units={};
static std::array<Obj,3001> buildings={};
static Obj world() {++world_reads;return current_world;}
static Obj table(unsigned offset,unsigned id,unsigned maximum) {
    ++native_reads;if(id>maximum)return nullptr;
    if(offset==0xE270)return tiles[id];
    if(offset==0x7E838)return units[id];
    if(offset==0x6DA98)return buildings[id];
    return nullptr;
}
static bool valid(Obj obj) {++native_reads;return obj && obj[0]!=0;}
static unsigned short word(Obj obj,unsigned off) {uint16_t v;memcpy(&v,obj+off,2);return v;}
static void set_word(Obj obj,unsigned off,unsigned v) {uint16_t value=static_cast<uint16_t>(v);memcpy(obj+off,&value,2);}
#ifndef NO_RUNTIME_LOG
static unsigned apply_logs=0,reject_logs=0,load_logs=0,last_applied=0,last_failed=0;
static void fixture_log(const char *kind,unsigned a=0,unsigned b=0,unsigned=0) {
    if(!strcmp(kind,"terrain_edit_apply"))++apply_logs;
    if(!strcmp(kind,"terrain_edit_reject"))++reject_logs;
    if(!strcmp(kind,"terrain_edit_load")) {++load_logs;last_applied=a;last_failed=b;}
}
#define log_event(...) fixture_log(__VA_ARGS__)
#else
#define log_event(...) ((void)0)
#endif
// User 2026-10-29 R2: observe actual apply/restore/rollback UI goal delivery.
#define SAN14_TERRAIN_RENDER_INCLUDED 1
#define SPLIT_BASE
namespace terrain_render {
struct Mark {unsigned hex,terrain,original;bool local;int offset;};
static std::vector<Mark> marks;
static bool resync,install_needed;
static unsigned boundaries;
static void mark(unsigned h,unsigned t,unsigned o,bool local=true,int offset=0,unsigned flags=0,uint32_t copy=0){(void)flags;(void)copy;marks.push_back({h,t,o,local,offset});}   // te1221: flags (marks_ex), copy (marks_copy)
// local382: the base-terrain snapshot the renderer's local heights read.
static bool active(){return true;}
static unsigned base_pushes;static uint8_t pushed[48400];static bool known;
static void set_base_terrain(const uint8_t *v){memcpy(pushed,v,sizeof(pushed));known=true;++base_pushes;}
static bool base_known(){return known;}
static void before_world_change(){++boundaries;}
static bool take_ui_work(bool &install){install=install_needed;install_needed=false;bool result=resync;resync=false;return result;}
// 2026-11-16: the batch/probe calls the flood sync (local132/142/156) makes on the renderer.
static unsigned batches,batch_ends;
static void begin_batch(){++batches;}
static void end_batch(bool=true){++batch_ends;}
static unsigned probe_cell(unsigned,int *height){if(height)*height=0;return 0;}
static float cell_ground(unsigned hex){return static_cast<float>(hex);}   // te1221 round 1: terrain.marks ground
static float cell_original_ground(unsigned hex){return static_cast<float>(hex)+0.5f;}   // te1221 round 2
static unsigned retouches;static void retouch(){++retouches;}
// te1222: the shapes the engine sends, as the renderer would hold them
static uint32_t shape_words[48400];static std::vector<std::pair<unsigned,int>> corners;static std::vector<std::pair<unsigned,uint32_t>> dabs;
static void set_shape(unsigned h,uint32_t word,uint32_t,uint32_t){shape_words[h]=word==0xFFFFFFFFu?0u:word+1u;}
static void set_corner(unsigned id,int v){corners.push_back({id,v});}
static void set_dab(unsigned id,uint32_t v){dabs.push_back({id,v});}
static bool cell_handles(unsigned,float *seven){for(int i=0;i<7;++i)seven[i]=static_cast<float>(i);return true;}
static bool original_handles(float *,float *){return false;}
static bool original_picture(unsigned,unsigned,float *,uint8_t *){return false;}
namespace quick_map {static unsigned call(const wchar_t *,unsigned){return 0;}}
static unsigned small_map_call(void *,unsigned,unsigned){return 0;}   // map1223-62
static void backdrop_call(const uint8_t *,unsigned,unsigned){}   // map1223-73
static bool drawing;static bool drawing_map(){return drawing;}   // map1223-80
static void backdrop_picture(const char *,unsigned){}   // map1223-82
}
// map1223-66: the cells the engine reports to the placed 3D rocks.
#define SAN14_TERRAIN_ROCKS_INCLUDED 1
namespace terrain_rocks {
static bool told[48400];static unsigned told_count;
template<class Changed> static void sync(Changed changed) {told_count=0;for(unsigned h=0;h<48400;++h)if((told[h]=changed(h))!=false)++told_count;}
}
// 2026-11-16: the flood sync (local132) breaks a building through fn(GA(296AA0)); fixtures never stand a building under flood water.
template<class T> static T fn(unsigned){return nullptr;}
static unsigned present_installs;
static DWORD present_install_thread;
namespace unified_overlay {static void install(){++present_installs;present_install_thread=GetCurrentThreadId();}}
static unsigned cost_cache_clears=0;
static void terrain_edit_fixture_cost_cache_clear() {++cost_cache_clears;}
#define TERRAIN_EDIT_FIXTURE_COST_CACHE 1
#include "../src/native_terrain_edit.inl"
// W4-5: the sidecar path is the save host's (<exe folder>\AI_TacticsMod\data\merit\<name>.<sha256>.terrain); the fixture runs from its build folder.
static HMODULE self_module=GetModuleHandleW(nullptr);
#include "../src/native_terrain_edit_save.inl"
static void write_bytes(const wchar_t *path,const std::vector<uint8_t> &bytes) {
    HANDLE f=CreateFileW(path,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    require(f!=INVALID_HANDLE_VALUE,"fixture file open");DWORD wrote=0;
    bool ok=WriteFile(f,bytes.data(),static_cast<DWORD>(bytes.size()),&wrote,nullptr)!=0 && wrote==bytes.size();CloseHandle(f);
    require(ok,"fixture file write");
}
static unsigned corners_kept() {unsigned n=0;for(uint32_t v:terrain_edit::external_corners)n+=v!=0;return n;}   // map1223-80: a table by number, 0 = none
int main() {
    using namespace terrain_edit;
    for(unsigned old=0;old<256;++old)for(unsigned next=0;next<256;++next) {
        bool a=(old>=1 && old<=14) || old==19 || old==20 || old==21 || old==24;
        bool b=(next>=1 && next<=14) || next==19 || next==20 || next==21 || next==24;
        Result expected=!a || !b?Result::Terrain:old==next?Result::Unchanged:Result::Applied;
        require(validate(true,0,old,next,false)==expected,"all terrain pairs");
    }
    require(validate(false,0,1,2,false)==Result::Disabled,"disabled");
    require(validate(true,48399,1,2,false)==Result::Applied,"last hex");
    require(validate(true,48400,1,2,false)==Result::HexRange,"sentinel");
    require(validate(true,~0u,1,2,false)==Result::HexRange,"negative hex cast");
    require(validate(true,0,1,~0u,false)==Result::Terrain,"wide terrain");
    require(validate(true,0,1,2,true)==Result::Occupied,"occupied");
    require(validate(true,0,1,1,true)==Result::Unchanged,"same occupied no-op");
    Changes list;require(list.edit(true,0,1,2,false)==Result::Applied,"insert");
    require(list.edit(true,0,2,5,false)==Result::Applied && list.size()==1 && list[0].original==1 && list[0].next==5,"preserve original");
    require(list.edit(true,0,4,1,false)==Result::Conflict && list.size()==1,"external writer conflict");
    require(list.edit(true,0,5,1,false)==Result::Applied && !list.size(),"return removes");
    for(unsigned h=0;h<MaxChanges;++h)require(list.edit(true,h,1,2,false)==Result::Applied,"capacity insert");
    require(list.edit(true,4096,1,2,false)==Result::Full,"capacity reject");
    require(list.edit(true,4095,2,3,false)==Result::Applied,"full update");
    require(list.edit(true,0,2,1,false)==Result::Applied && list.size()==4095,"full remove");
    Binding binding={};binding[0]=7;auto encoded=list.encode(binding);Changes decoded;
    require(encoded.size()==HeaderSize+4095*4 && decoded.decode(encoded.data(),encoded.size(),binding) && decoded.size()==4095,"max roundtrip");
    for(unsigned i=0;i<decoded.size();++i)require(decoded[i].hex==list[i].hex && decoded[i].next==list[i].next && decoded[i].original==list[i].original,"roundtrip entries");
    auto bad_binding=binding;bad_binding[1]=1;
    require(!decoded.decode(encoded.data(),encoded.size(),bad_binding) && decoded.size()==4095,"binding atomic reject");
    for(size_t size=0;size<HeaderSize;++size)require(!decoded.decode(encoded.data(),size,binding),"short header");
    require(!decoded.decode(nullptr,encoded.size(),binding),"null bytes");
    for(unsigned i=0;i<HeaderSize;++i) {
        auto bad=encoded;bad[i]^=0x80;
        require(!decoded.decode(bad.data(),bad.size(),binding),"corrupt header");
    }
    require(!decoded.decode(encoded.data(),encoded.size()-1,binding),"truncated item");
    auto bad=encoded;bad.push_back(0);require(!decoded.decode(bad.data(),bad.size(),binding),"trailing bytes");
    bad=encoded;bad[40]=1;bad[41]=16;require(!decoded.decode(bad.data(),bad.size(),binding),"excess count");
    bad=encoded;bad[42]=0x10;bad[43]=0xBD;require(!decoded.decode(bad.data(),bad.size(),binding),"bad item hex");
    bad=encoded;bad[44]=15;require(!decoded.decode(bad.data(),bad.size(),binding),"bad new terrain");
    bad=encoded;bad[45]=22;require(!decoded.decode(bad.data(),bad.size(),binding),"bad original terrain");
    bad=encoded;bad[44]=bad[45];require(!decoded.decode(bad.data(),bad.size(),binding),"redundant item");
    bad=encoded;bad[46]=bad[42];bad[47]=bad[43];require(!decoded.decode(bad.data(),bad.size(),binding),"duplicate item");
    Changes empty;auto zero=empty.encode(binding);require(decoded.decode(zero.data(),zero.size(),binding) && !decoded.size(),"empty roundtrip");
    for(unsigned h=0;h<8;++h) {tiles[h]=tile_data[h];tiles[h][0x10]=1;}
    // Default OFF: no world/table/native getter or sidecar path access.
    save_host::Job job;job.name="save001.s14";job.binding=binding;
    require(apply(0,2)==Result::Disabled,"native default off");snapshot();write_sidecar(job);restore_sidecar(&job);begin_load();
    require(!world_reads && !native_reads && !io_paths,"off zero reads/io");
    mod_features.terrain_edit=true;
    // User/Claude 2026-10-29: only transient picker context survives UI callbacks.
    // s63a (2026-12-16): the records are the editing screen's; the engine asks for the reset through terrain_edit_bridge.h.
    static bool menu_armed,highlight_armed;
    static const terrain_edit_bridge::Screen screen={sizeof(screen),[]() {menu_armed=false;},[]() {highlight_armed=false;}};
    auto arm_context=[&]() {menu_armed=highlight_armed=true;};
    auto context_empty=[&]() {return !menu_armed;};
    require(!terrain_edit_bridge::screen,"no screen in an engine-only build");
    before_world_change();begin_load();restore_sidecar(nullptr);reset_ui_context();   // nothing to reset: every path runs without a screen
    terrain_edit_bridge::screen=&screen;
    const terrain_edit_bridge::Engine *calls=terrain_edit_bridge::engine;
    require(calls && calls->size==sizeof(*calls) && calls->check_world && calls->apply_tile,"the engine offers its calls");
    require(calls->tile_hex(tile_data[3])==3 && !calls->occupied(0),"the screen's calls are the engine's own");
    arm_context();before_world_change();require(context_empty() && !highlight_armed,"empty world boundary clears picker context");
    arm_context();begin_load();require(context_empty(),"save load clears picker context");
    arm_context();restore_sidecar(nullptr);require(context_empty(),"restore clears picker context");
    arm_context();mod_features.terrain_edit=false;restore_sidecar(nullptr);
    require(context_empty(),"disabled restore also clears picker context");mod_features.terrain_edit=true;
    require(apply(48400,2)==Result::HexRange && apply(8,2)==Result::MissingTile,"native bounds/missing");
    unit_data[0]=1;set_word(unit_data,0x2A,0);units[500]=unit_data;
    require(apply(0,2)==Result::Occupied && tiles[0][0x10]==1 && !changes.size(),"unit last slot occupied");units[500]=nullptr;
    building_data[0]=1;set_word(building_data,0x10,0);buildings[3000]=building_data;
    require(apply(0,2)==Result::Occupied && tiles[0][0x10]==1,"building last slot occupied");buildings[3000]=nullptr;
    require(apply(0,2)==Result::Applied && apply(0,5)==Result::Applied && changes.size()==1 && changes[0].original==1,"native apply");
    require(terrain_render::marks.size()==2 && terrain_render::marks.back().hex==0 && terrain_render::marks.back().terrain==5 && terrain_render::marks.back().original==1,"apply mark preserves first original terrain across repeated edits");
    require(apply(0,5)==Result::Unchanged,"native same");
    require(apply(0,1)==Result::Applied && changes.size()==0 && tiles[0][0x10]==1,"native revert remove");
    require(terrain_render::marks.back().terrain==1 && terrain_render::marks.back().original==1,"return to original delivers original-pixel restore goal");
    require(apply(0,2)==Result::Applied && apply(1,3)==Result::Applied,"two changes");
    terrain_render::marks.clear();terrain_render::resync=terrain_render::install_needed=true;
    check_world();
    require(present_installs==1 && present_install_thread==GetCurrentThreadId() && terrain_render::marks.size()==2,"texture capture replays current changes and installs Present on existing UI caller");
    check_world();require(present_installs==1 && terrain_render::marks.size()==2,"unchanged UI checks neither reinstall nor replay");
    snapshot();require(write_sidecar(job),"atomic native save");
    require(save_snapshot.size()==2,"snapshot contains terrain edits only");
    wchar_t path[MAX_PATH],tmp[MAX_PATH];require(save_path(job,path,false),"terrain path");
    swprintf_s(tmp,L"%s.tmp",path);require(GetFileAttributesW(tmp)==INVALID_FILE_ATTRIBUTES,"no temporary left");
    require(wcsstr(path,L".terrain")!=nullptr,"terrain extension");
    // Preserve another writer; roll back only our own remaining value.
    terrain_render::marks.clear();unsigned previous_boundaries=terrain_render::boundaries;
    tiles[1][0x10]=4;begin_load();require(tiles[0][0x10]==1 && tiles[1][0x10]==4 && !changes.size(),"before load conditional rollback");
    require(terrain_render::marks.size()==1 && terrain_render::marks[0].hex==0 && terrain_render::marks[0].terrain==1 && terrain_render::marks[0].original==1 && terrain_render::boundaries==previous_boundaries+1,"rollback marks only restored cells and then clears world goals");
    terrain_render::marks.clear();terrain_render::resync=terrain_render::install_needed=true;
    restore_sidecar(&job);require(tiles[0][0x10]==2 && tiles[1][0x10]==4 && changes.size()==1,"restore original conflict skip");
    require(present_installs==2 && present_install_thread==GetCurrentThreadId() && terrain_render::marks.size()==2 && terrain_render::marks.back().hex==0 && terrain_render::marks.back().terrain==2 && terrain_render::marks.back().original==1,"completed save restore marks and resyncs accepted changes on UI host only");
#ifndef NO_RUNTIME_LOG
    require(last_applied==1 && last_failed==1,"restore counters");
#endif
    begin_load();tiles[1][0x10]=1;units[500]=unit_data;buildings[3000]=building_data;
    restore_sidecar(&job);require(changes.size()==2 && tiles[0][0x10]==2 && tiles[1][0x10]==3,"restore occupied persisted tiles");
    units[500]=nullptr;buildings[3000]=nullptr;
    begin_load();tiles[0][0x10]=2;restore_sidecar(&job);require(changes.size()==2,"native already new restore");
    begin_load();require(tiles[0][0x10]==1 && tiles[1][0x10]==1,"second conditional rollback");
    // The next world's same tile addresses are never changed through old records.
    require(apply(0,2)==Result::Applied,"world change setup");current_world=root+1;begin_load();
    require(tiles[0][0x10]==2 && !changes.size(),"different root no stale rollback");tiles[0][0x10]=1;current_world=root;
    // Missing sidecar, binding mismatch and malformed files never apply anything.
    Changes single;require(single.edit(true,0,1,2,false)==Result::Applied,"single save");auto saved_bytes=single.encode(binding);
    auto mismatch=single.encode(bad_binding);write_bytes(path,mismatch);restore_sidecar(&job);
    require(!changes.size() && tiles[0][0x10]==1,"native binding reject");
    saved_bytes.push_back(0);write_bytes(path,saved_bytes);restore_sidecar(&job);
    require(!changes.size() && tiles[0][0x10]==1,"native size reject");
    DeleteFileW(path);restore_sidecar(&job);require(!changes.size() && tiles[0][0x10]==1,"native missing file");
    restore_sidecar(nullptr);require(!changes.size(),"unbound load");
    // Save replacement really writes empty after returning all tiles to original.
    require(apply(0,2)==Result::Applied,"empty replacement setup");snapshot();require(write_sidecar(job),"write nonempty again");
    require(apply(0,1)==Result::Applied,"empty replacement revert");snapshot();require(write_sidecar(job),"replace with empty");
    begin_load();restore_sidecar(&job);require(!changes.size() && tiles[0][0x10]==1,"empty file clears persistence");
    DeleteFileW(path);
    // v4 scenario editor (terrain.marks mark): the editor writes the tile, then marks it with the original it noted first.
    // Drawn and kept over resyncs, reconciled against the tile, never written back or saved here.
    auto has_mark=[&](unsigned h,unsigned t,unsigned o) {for(const auto &m:terrain_render::marks)if(m.hex==h && m.terrain==t && m.original==o)return true;return false;};
    terrain_render::marks.clear();
    tiles[2][0x10]=5;external_mark(2,5,1);
    require(external_hexes.size()==1 && external_from[2]==1 && external_to[2]==5 && terrain_render::marks.size()==1 && has_mark(2,5,1) && !changes.size(),"editor mark draws without an own change");
    tiles[2][0x10]=6;external_mark(2,6,1);
    require(external_hexes.size()==1 && external_from[2]==1 && external_to[2]==6 && terrain_render::marks.back().terrain==6 && terrain_render::marks.back().original==1,"editor repaint keeps the first original");
    terrain_render::marks.clear();terrain_render::resync=true;check_world();
    require(terrain_render::marks.size()==1 && has_mark(2,6,1) && external_hexes.size()==1,"renderer resync redraws editor cells");
    terrain_render::marks.clear();tiles[2][0x10]=3;check_world();
    require(external_hexes.empty() && !external_to[2] && terrain_render::marks.size()==1 && has_mark(2,3,1) && tiles[2][0x10]==3,"tile change drops the editor cell and draws what the tile holds");
    tiles[2][0x10]=5;external_mark(2,5,1);tiles[2][0x10]=1;external_mark(2,1,1);
    require(external_hexes.empty() && !external_to[2] && terrain_render::marks.back().terrain==1 && terrain_render::marks.back().original==1,"editor gives the original back (undo)");
    tiles[2][0x10]=5;external_mark(2,5,1);terrain_render::marks.clear();before_world_change();
    require(external_hexes.empty() && tiles[2][0x10]==5 && terrain_render::marks.empty(),"world change forgets the editor's cells without a mark each (the resync gives them back) and never writes their tile");
    tiles[2][0x10]=1;
    require(apply(3,2)==Result::Applied && changes.size()==1,"own edit under an editor paint");
    tiles[3][0x10]=5;external_mark(3,5,2);
    require(!changes.size() && external_from[3]==1 && external_to[3]==5 && terrain_render::marks.back().terrain==5 && terrain_render::marks.back().original==1,"editor paint over an own edit keeps the own original");
    before_world_change();tiles[3][0x10]=1;
    require(external_hexes.empty(),"editor cells cleared");
    mod_features.terrain_edit=false;tiles[4][0x10]=5;external_mark(4,5,1);
    require(external_hexes.empty(),"editor mark is ignored while terrain edit is off");
    tiles[4][0x10]=1;mod_features.terrain_edit=true;
    external_mark(48400,5,1);external_mark(4,0,1);external_mark(4,5,0);require(external_hexes.empty(),"editor mark range");
    // local382: the editor's own height (Marks) keeps a cell that holds its original terrain and goes with every redraw; edits redraw as
    // local; the renderer gets every cell's original terrain before the resync marks (an own edit's and an editor cell's original).
    for(const auto &m:terrain_render::marks)require(m.local,"edits and editor cells are local marks");
    tiles[5][0x10]=1;external_mark(5,1,1,300);
    require(external_hexes.size()==1 && external_to[5]==1 && external_offset[5]==300 && terrain_render::marks.back().local && terrain_render::marks.back().offset==300,"a height alone keeps an editor cell");
    tiles[5][0x10]=5;external_mark(5,5,1,300);require(external_to[5]==5 && external_from[5]==1 && external_offset[5]==300,"repaint keeps the height");
    external_mark(5,5,1,-200);require(external_offset[5]==-200 && terrain_render::marks.back().offset==-200,"a new height replaces the old");
    external_mark(5,5,1,9000);require(external_offset[5]==3000,"height range");external_mark(5,5,1,-200);
    static unsigned char sea[32]={1};sea[0x10]=14;
    for(unsigned h=8;h<48400;++h)tiles[h]=sea;
    require(apply(6,2)==Result::Applied && terrain_render::base_known(),"own edit; the first sync with a whole map sends the snapshot");
    terrain_render::marks.clear();terrain_render::resync=true;const unsigned pushes=terrain_render::base_pushes;check_world();
    require(terrain_render::base_pushes==pushes+1 && terrain_render::pushed[6]==1 && terrain_render::pushed[5]==1 && terrain_render::pushed[7]==1 && terrain_render::pushed[100]==14,
        "resync sends every cell's original terrain (own edit and editor cell originals)");
    require(has_mark(5,5,1) && has_mark(6,2,1),"resync redraws own and editor cells");
    for(const auto &m:terrain_render::marks)require(m.local && (m.hex!=5 || m.offset==-200),"resync redraws local, with the editor's height");
    sync_render();require(terrain_rocks::told[5] && terrain_rocks::told[6] && terrain_rocks::told_count==2,"an editor cell and an own edit of another terrain tell the rocks");
    tiles[5][0x10]=1;external_mark(5,1,1,300);sync_render();require(terrain_rocks::told[5] && terrain_rocks::told_count==2,"a height alone tells the rocks");
    flood_from[7]=1;flood_to[7]=14;sync_rocks();require(!terrain_rocks::told[7],"flood water does not");flood_from[7]=flood_to[7]=0;
    external_mark(5,1,1,0);require(!external_to[5] && !external_offset[5] && external_hexes.empty(),"original terrain without a height drops the cell");
    require(apply(6,1)==Result::Applied,"own edit back");
    sync_render();require(!terrain_rocks::told_count,"the original ground takes both cells back");
    {   // local385 (terrain.marks marks): one flush = one renderer batch; bad records skipped; the originals come back the same way
        const unsigned b0=terrain_render::batches,e0=terrain_render::batch_ends;terrain_render::marks.clear();
        tiles[5][0x10]=5;tiles[7][0x10]=4;
        const ExternalMark bulk[5]={{5,5,1,250},{7,4,1,0},{48400,5,1,0},{7,0,1,0},{7,4,0,0}};
        external_marks(bulk,5);
        require(terrain_render::batches==b0+1 && terrain_render::batch_ends==e0+1,"editor marks: one batch");
        require(terrain_render::marks.size()==2 && has_mark(5,5,1) && has_mark(7,4,1) && external_offset[5]==250 && terrain_render::marks[0].offset==250 &&
            external_to[7]==4 && external_from[7]==1 && external_hexes.size()==2,"editor marks draw each good record");
        external_marks(nullptr,3);external_marks(bulk,0);require(terrain_render::batches==b0+1,"an empty flush does nothing");
        tiles[5][0x10]=1;tiles[7][0x10]=1;
        const ExternalMark back[2]={{5,1,1,0},{7,1,1,0}};external_marks(back,2);
        require(external_hexes.empty() && !external_to[5] && !external_offset[5] && has_mark(5,1,1) && has_mark(7,1,1),"editor marks give the originals back");
    }
    {   // 2026-12-04 standalone editor (terrain.marks sync): a sync is the world check; after a new game / load the editor's cells
        // are drawn back to the original - a cell with only a height too (its tile still holds the terrain) - and the renderer replays.
        terrain_render::marks.clear();tiles[5][0x10]=1;external_mark(5,1,1,300);tiles[7][0x10]=4;external_mark(7,4,1);
        require(external_hexes.size()==2,"editor sync setup");
        terrain_render::drawing=true;const unsigned w9=world_reads;editor_sync(false);terrain_render::drawing=false;
        require(world_reads==w9,"while a whole map is drawn the half-second sync does not wait for it");
        const unsigned w0=world_reads;editor_sync(false);
        require(external_hexes.size()==2 && world_reads>w0,"a sync is a world check that keeps the editor cells");
        const unsigned b0=terrain_render::boundaries,bt=terrain_render::batches;terrain_render::marks.clear();
        editor_sync(true);
        require(external_hexes.empty() && !external_offset[5] && !external_to[7] && has_mark(5,1,1) && has_mark(7,1,1) &&
            terrain_render::boundaries==b0+1 && terrain_render::batches==bt+1,"a new world draws the editor cells back (height-only too) and replays the renderer");
        tiles[7][0x10]=1;external_mark(5,1,1,300);mod_features.terrain_edit=false;editor_sync(true);
        require(external_hexes.size()==1 && external_offset[5]==300,"engine off: the sync does nothing");
        mod_features.terrain_edit=true;editor_sync(true);require(external_hexes.empty(),"the sync clears again");
        // the editor alone (편의성 group and 부동산 개발 off): its cells are drawn, the 부동산 개발 edit stays off
        mod_features.terrain_edit=false;mod_features.convenience=false;mod_features.scenario_editor=true;
        tiles[5][0x10]=5;external_mark(5,5,1,120);
        require(external_hexes.size()==1 && external_to[5]==5 && external_offset[5]==120 && has_mark(5,5,1) && apply(6,2)==Result::Disabled && tiles[6][0x10]==1,
            "editor alone: its cells are drawn, no own edit");
        tiles[5][0x10]=1;editor_sync(true);require(external_hexes.empty(),"editor alone: a new world clears its cells");
        mod_features.scenario_editor=false;mod_features.convenience=true;mod_features.terrain_edit=true;
    }
    {   // te1222: a painted river freezes and thaws - the world check keeps the editor's cell, and it comes back as the editor drew it
        tiles[5][0x10]=14;tiles[6][0x10]=14;   // 6 = a river of the original map
        const ExternalMark river{5,14,1,-120};const San14TerrainShape shape{77,0,0};const San14TerrainValue corner{9,300};external_marks(&river,1,nullptr,nullptr,&shape,&corner,1);
        require(external_hexes.size()==1 && terrain_render::shape_words[5]==78 && corners_kept()==1 && terrain_render::corners.back().second==300,"a painted river with a shape");
        terrain_render::marks.clear();flood_sync([](int h){return h==5 || h==6?1:0;});
        require(flood_count==2 && flood_from[5]==14 && tiles[5][0x10]!=14 && terrain_render::marks.back().original==14 && !terrain_render::marks.back().local,"both freeze over the river they are");
        const unsigned frozen=tiles[5][0x10];
        check_world();editor_sync(false);
        require(external_hexes.size()==1 && external_to[5]==14 && external_from[5]==1 && external_offset[5]==-120 && tiles[5][0x10]==frozen && terrain_render::shape_words[5]==78,"the world check under ice keeps the editor's cell");
        terrain_render::marks.clear();flood_sync([](int){return 0;});
        require(!flood_count && tiles[5][0x10]==14 && tiles[6][0x10]==14,"thawed");
        const auto drawn=[](unsigned hex){for(auto i=terrain_render::marks.rbegin();i!=terrain_render::marks.rend();++i)if(i->hex==hex)return *i;return decltype(terrain_render::marks)::value_type{};};
        require(drawn(5).terrain==14 && drawn(5).original==1 && drawn(5).local && drawn(5).offset==-120 && terrain_render::shape_words[5]==78 && corners_kept()==1,"the painted river is drawn as the editor made it");
        require(drawn(6).terrain==14 && drawn(6).original==14 && !drawn(6).local,"the original river is the original again");
        flood_sync([](int h){return h==5?1:0;});tiles[5][0x10]=3;check_world();require(external_hexes.empty() && !terrain_render::shape_words[5],"a tile somebody else wrote under the ice is not the editor's any more");
        flood_sync(nullptr);external_clear(true);tiles[5][0x10]=tiles[6][0x10]=1;require(!flood_count && external_hexes.empty(),"left clean");
    }
    {   // map1223-63: leaving a map preset sends the renderer nothing cell by cell (unbatched it took five minutes); its resync takes all away
        tiles[5][0x10]=14;const ExternalMark river{5,14,1,-120};const San14TerrainShape shape{77,0,0};const San14TerrainValue corner{9,300};external_marks(&river,1,nullptr,nullptr,&shape,&corner,1);
        terrain_render::marks.clear();terrain_render::corners.clear();before_world_change();
        require(external_hexes.empty() && !corners_kept() && !external_shape[5].word,"the preset's cells are forgotten");
        require(terrain_render::marks.empty() && terrain_render::corners.empty() && terrain_render::shape_words[5]==78,"no mark, corner or shape call at the world change");
        terrain_render::shape_words[5]=0;tiles[5][0x10]=1;
    }
    for(unsigned h=8;h<48400;++h)tiles[h]=nullptr;
    tiles[5][0x10]=1;
    mod_features.terrain_edit=false;unsigned before_reads=world_reads+native_reads,before_paths=io_paths;
    require(apply(0,2)==Result::Disabled,"off again");snapshot();write_sidecar(job);restore_sidecar(&job);begin_load();
    require(world_reads+native_reads==before_reads && io_paths==before_paths,"off after load no reads/io");
    mod_features.terrain_edit=true;mod_features.convenience=false;require(apply(0,2)==Result::Disabled,"group off");mod_features.convenience=true;
    enabled=false;require(apply(0,2)==Result::Disabled,"global off");enabled=true;
#ifndef NO_RUNTIME_LOG
    require(apply_logs>0 && reject_logs>0 && load_logs>0,"diagnostic events");
    require(cost_cache_clears>0,"successful edits clear the area-pair path cost cache");
#endif
    printf("{\"terrain_edit_checks\":%u,\"failed\":0,\"runtime_logs\":%s}\n",checks,
#ifdef NO_RUNTIME_LOG
        "false"
#else
        "true"
#endif
    );return 0;
}
