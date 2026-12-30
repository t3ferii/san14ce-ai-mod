// 2026-11-16: fixture globals (s, blocked) share names with locals in the season/flood sources; shadowing is harmless here.
#pragma warning(disable:4459)
// User/Claude 2026-10-29: standalone fixture instrumentation declaration.
#ifndef COST_SCOPE
#define COST_SCOPE(name) do {} while(0)
#define COST_ORIG(name) do {} while(0)
#define COST_EXTRA(name) do {} while(0)
#endif
// User/Claude 2026-10-29: real tree queue/wrapper, synthetic objects and setters.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <thread>
#include <vector>
using Obj=unsigned char *;
static Obj image;
static bool enabled=true;
static struct {bool convenience=true,terrain_edit=true;unsigned terrain_diag_mode=0;bool season_map=false,season_tiles=false,season_rain=false,season_cloud=false;unsigned season_probe=0;} mod_features;
// 2026-11-16: native_terrain_render.inl carries the season bake/probe (local110+); they read the world only when a season switch is on.
using Obj=unsigned char *;
static Obj world(){return nullptr;}
static bool diagnostic_logging=false;   // 2026-11-16: the local146 spike sampler runs only with diagnostics logging
static unsigned checks,set_calls,native_calls,captures,applies,last_cells,last_writes;
static DWORD callback_thread;
static bool in_callback,expect_work;
static void require(bool b,const char *label) {++checks;if(!b){fprintf(stderr,"FAIL %s (%u)\n",label,checks);ExitProcess(1);}}
static Obj pointer(Obj p,unsigned off) {return *reinterpret_cast<Obj *>(p+off);}
static void put(Obj p,unsigned off,Obj v) {memcpy(p+off,&v,sizeof(v));}
static void number(Obj p,unsigned off,unsigned v) {memcpy(p+off,&v,sizeof(v));}
static void *fixture_function(unsigned);
template<class T> static T fn(unsigned r) {return reinterpret_cast<T>(fixture_function(r));}
#ifndef NO_RUNTIME_LOG
static unsigned seen[6];
static void log_event(const char *kind,unsigned a,unsigned b,unsigned c=0) {
    if(!strcmp(kind,"terrain_trees_planted")){seen[0]=a;seen[1]=b;seen[2]=c;}
    if(!strcmp(kind,"terrain_trees_height")){seen[3]=a;seen[4]=b;seen[5]=c;}
    require(strcmp(kind,"terrain_trees_look_failed")!=0,"the look at the planted trees reads its objects safely");
    if(!strcmp(kind,"terrain_trees_capture")){++captures;require(b==1 && c==0,"capture log payload");}
    if(!strcmp(kind,"terrain_trees_apply")){++applies;last_cells=a;last_writes=b;require(c==0,"apply log payload");}
}
#endif
#include "../src/native_terrain_trees.inl"
static bool terrain_render_fixture_site(void **,void *) {return true;}
#define TERRAIN_RENDER_FIXTURE
#include "../src/native_terrain_render.inl"
static unsigned char s[0x7400],r[0x98],s2[0x7400],r2[0x98];
static std::vector<unsigned char> pixels(1024*1024),other_pixels(1024*1024),baseline;
static Obj expected_s;
static constexpr uint64_t Result=0xFEDCBA9876543210ull;
// map1223-68: the original plants the 8 x 8 tiles named in its list of set places, at the ground's height of that moment, and empties the list.
static std::vector<unsigned> set_places;static std::vector<int> planted(128*128,0),ground(128*128,0);static unsigned toggles;
static void (*during_native)()=nullptr;
// map1223-72: the original plants only while its screen's gate is open (BB3AC0: view +22A0 -> +240 -> bit 2 of +14; a null link passes). Closed
// (every screen before the game starts) it returns at once and the list stays. Its season change (C110) empties the list without planting.
static unsigned char view[0x22A8],stage[0x248],layer[0x18];static size_t longest_list;static bool ready_to_plant=true;
static void gate(bool open) {ready_to_plant=open;number(layer,0x14,open?0xFFFFFFFFu:~4u);}
static uint64_t __fastcall native_update(Obj a,Obj b,Obj c,Obj d,Obj e,unsigned f,unsigned g,unsigned h) {
    require(in_callback && GetCurrentThreadId()==callback_thread,"native callback thread preserved");
    require(a==expected_s && b==image+11 && c==image+23 && d==view && e==image+53 &&
        f==0x80000001u && g==0xFEDCBA98u && h==0x7FFFFFFFu,"all eight arguments preserved, including three masks");
    if(expect_work){require(set_calls>0 && !terrain_trees::dirty_count,"pending writes completed before original callback");expect_work=false;}
    longest_list=(std::max)(longest_list,set_places.size());
    if(ready_to_plant && (a==s || a==s2) && a[0x70B4]) {for(unsigned t:set_places)planted[t]=ground[t];set_places.clear();number(r,0x80,0);number(r2,0x80,0);}
    if(during_native) {auto run=during_native;during_native=nullptr;run();}
    ++native_calls;return Result;
}
static void __fastcall native_set(Obj map,uint64_t packed,unsigned char value) {
    require(in_callback && GetCurrentThreadId()==callback_thread,"setter runs only on native callback thread");
    require(map==r || map==r2,"setter receives validated resource map");
    unsigned x=static_cast<unsigned>(packed),z=static_cast<unsigned>(packed>>32);
    require(x<1024 && z<1024,"packed x/z order and range");
    pointer(map,0x58)[static_cast<size_t>(z)*1024+x]=value;++set_calls;set_places.push_back(z/8*128+x/8);number(map,0x80,static_cast<unsigned>(set_places.size()));
}
static void *fixture_function(unsigned rva) {
    if(rva==terrain_trees::UpdateRva)return reinterpret_cast<void *>(&native_update);
    if(rva==terrain_trees::SetterRva)return reinterpret_cast<void *>(&native_set);
    require(false,"unexpected native call");return nullptr;
}
static void bind(Obj object,Obj map,Obj data) {
    memset(object,0,0x7400);memset(map,0,0x98);
    put(object,0,image+0x1697930);number(object,0x7084,1024);number(object,0x7088,1024);
    number(object,0x708C,128);number(object,0x7090,128);number(object,0x7048,1);number(object,0x7070,1);put(object,0x70C8,image);put(object,0x70D8,image);object[0x70B4]=1;put(object,0x70D0,map);
    put(map,0,image+0x16955C0);number(map,0x14,1024);number(map,0x18,1024);put(map,0x58,data);
}
static void callback(Obj object=s) {
    expected_s=object;callback_thread=GetCurrentThreadId();in_callback=true;
    require(terrain_trees::update(object,image+11,image+23,view,image+53,0x80000001u,0xFEDCBA98u,0x7FFFFFFFu)==Result,"opaque native return preserved");
    in_callback=false;
}
static void reset() {
    using namespace terrain_trees;
    enabled=true;mod_features={true,true};permitted=true;
    memset(goals,0,sizeof(goals));memset(has_goal,0,sizeof(has_goal));clear_queue_locked();
    memset(tile_moved,0,sizeof(tile_moved));tiles_due=0;tiles_planted=0;set_places.clear();
    std::fill(planted.begin(),planted.end(),0);std::fill(ground.begin(),ground.end(),0);
    captured_s=captured_r=captured_data=nullptr;original_resource.clear();world_transition=resync_needed=false;
    set_calls=native_calls=captures=applies=last_cells=last_writes=0;
    std::fill(pixels.begin(),pixels.end(),static_cast<unsigned char>(255));std::fill(other_pixels.begin(),other_pixels.end(),static_cast<unsigned char>(255));
    put(view,0x22A0,stage);put(stage,0x240,layer);gate(true);longest_list=0;season_cold=captured_cold=false;
    bind(s,r,pixels.data());bind(s2,r2,other_pixels.data());
}
static constexpr unsigned Hex=100*220+100;
static void sample(unsigned char value,unsigned count) {
    auto c=terrain_trees::center(Hex);unsigned x=static_cast<unsigned>(c.x/200),z=static_cast<unsigned>(c.z/200);
    for(unsigned i=0;i<count;++i)pixels[(z-6+i/11)*1024+x-5+i%11]=value;
}
static void check_hex(unsigned hex,int wanted,const std::vector<unsigned char> &original) {
    // Whole-map comparison proves that every neighbouring cell stays unchanged.
    auto c=terrain_trees::center(hex);int cx=static_cast<int>(c.x/200),cz=static_cast<int>(c.z/200);
    bool okay=true;unsigned owned=0;
    for(unsigned z=0;z<1024;++z)for(unsigned x=0;x<1024;++x) {
        bool own=abs(static_cast<int>(x)-cx)<=4 && abs(static_cast<int>(z)-cz)<=4 && terrain_trees::owns_cell(hex,x,z);
        unsigned char value=own && wanted>=0?static_cast<unsigned char>(wanted):original[z*1024+x];
        if(pixels[z*1024+x]!=value)okay=false;
        if(own)++owned;
    }
    require(okay,"target cells match; all other cells unchanged");require(owned>=12 && owned<=17,"hex owns expected 200-world cells");
}
static void validation_tests() {
    for(unsigned off:{0u,0x7084u,0x7088u,0x708Cu,0x7090u,0x70B4u,0x70D0u}) {
        reset();s[off]^=0x10;terrain_trees::mark(Hex,5,1);callback();
        require(set_calls==0 && terrain_trees::original_resource.empty() && terrain_trees::dirty_count==1,"invalid placement object leaves queue untouched");
    }
    for(unsigned off:{0u,0x14u,0x18u,0x58u}) {
        reset();if(off==0x58)put(r,off,nullptr);else r[off]^=0x10;
        terrain_trees::mark(Hex,5,1);callback();require(set_calls==0 && terrain_trees::original_resource.empty(),"invalid resource object unprocessed");
    }
    reset();terrain_trees::mark(Hex,5,1);callback(nullptr);callback(reinterpret_cast<Obj>(1));
    require(set_calls==0 && native_calls==2,"null/unreadable object passes through original without setter");
    reset();s[0x70B4]=0;terrain_trees::mark(Hex,5,1);callback();require(set_calls==0,"initial scan must finish first");
    s[0x70B4]=1;callback();require(set_calls>0,"queued goal survives initial scan");
}
static void rule_tests() {
    reset();sample(4,70);baseline=pixels;terrain_trees::mark(Hex,5,1);
    require(set_calls==0,"UI mark never calls setter");expect_work=true;callback();check_hex(Hex,4,baseline);
    require(native_calls==1 && !terrain_trees::dirty_count,"queue drains before one original invocation");
    require(terrain_trees::original_resource==baseline,"original snapshot retained after writes");
#ifndef NO_RUNTIME_LOG
    require(captures==1 && applies==1 && last_cells==1 && last_writes>0,"capture once and apply once per nonempty frame");
#endif
    terrain_trees::mark(Hex,1,1);callback();check_hex(Hex,-1,baseline);
    require(terrain_trees::original_resource==baseline,"restoration does not recapture edited map");
    reset();sample(6,70);sample(5,30);baseline=pixels;terrain_trees::mark(Hex,6,1);callback();check_hex(Hex,5,baseline);
    reset();sample(0,60);baseline=pixels;terrain_trees::mark(Hex,6,1);callback();check_hex(Hex,0,baseline);
    for(unsigned target:{5u,6u}) {reset();baseline=pixels;terrain_trees::mark(Hex,target,1);callback();check_hex(Hex,target==5?0:5,baseline);}
    reset();sample(6,50);baseline=pixels;terrain_trees::mark(Hex,1,5);callback();check_hex(Hex,255,baseline);
    terrain_trees::mark(Hex,5,5);callback();check_hex(Hex,-1,baseline);
    reset();sample(4,60);baseline=pixels;terrain_trees::mark(Hex,3,1);callback();check_hex(Hex,-1,baseline);
    // map1223-66: an edited cell keeps only the plants the original grows on its new ground; a passing flood or ice touches none
    const struct {unsigned char value,from,to;bool stays;} plants[]={{2,19,1,false},{2,19,14,false},{2,23,19,true},{3,4,1,false},{3,4,13,false},
        {0,1,14,false},{4,1,8,true},{0,1,19,false},{7,7,3,false},{5,1,2,true},{4,1,16,false}};
    for(const auto &p:plants) {
        reset();sample(p.value,110);baseline=pixels;
        terrain_render::mark(Hex,p.to,p.from,false);callback();check_hex(Hex,-1,baseline);require(!terrain_trees::has_goal[Hex],"a flood leaves the plants");
        terrain_render::mark(Hex,p.to,p.from);callback();check_hex(Hex,p.stays?-1:255,baseline);
        const auto edited=pixels;terrain_render::mark(Hex,14,p.to,false);callback();require(pixels==edited,"a flood over the edit gives nothing back");
        terrain_render::mark(Hex,p.from,p.from);callback();require(pixels==baseline,"the original ground gives them back");
    }
    for(unsigned value:{0u,5u,6u}) {
        reset();sample(static_cast<unsigned char>(value),60);baseline=pixels;
        terrain_trees::mark(Hex,5,1);callback();check_hex(Hex,static_cast<int>(value),baseline);
    }
    reset();sample(5,60);callback();std::fill(pixels.begin(),pixels.end(),static_cast<unsigned char>(0));
    require(terrain_trees::nearby_value(Hex,6)==5,"mode uses pristine snapshot rather than edited live bytes");
    reset();sample(6,55);baseline=pixels;terrain_trees::mark(Hex,6,5);callback();check_hex(Hex,5,baseline);
    terrain_trees::mark(Hex,5,5);callback();check_hex(Hex,-1,baseline);
    reset();terrain_trees::mark(Hex,5,1);terrain_trees::mark(Hex,6,1);require(terrain_trees::dirty_count==1,"latest goal deduplicated");
    callback();require(pixels[static_cast<unsigned>(terrain_trees::center(Hex).z/200)*1024+static_cast<unsigned>(terrain_trees::center(Hex).x/200)]==5,"latest jungle target wins");
}
static void lifecycle_tests() {
    reset();baseline=pixels;terrain_trees::mark(Hex,5,1);terrain_trees::mark(Hex+1,6,1);callback();
    auto snapshot=terrain_trees::original_resource;
    terrain_trees::before_world_change();terrain_trees::mark(Hex,1,1);callback();
    require(terrain_trees::has_goal[Hex] && terrain_trees::goals[Hex].terrain==5 && terrain_trees::dirty_count==0,"load rollback keeps targets and pauses queue");
    require(terrain_trees::take_ui_work(false),"load host requests complete sidecar replay");
    terrain_trees::mark(Hex,5,1);callback();check_hex(Hex,0,baseline);
    require(terrain_trees::original_resource==snapshot,"same-object load preserves pristine snapshot");
    require(terrain_trees::take_ui_work(true),"renderer resync also resets tree goals");callback();require(pixels==baseline,"missing sidecar goals restore original after save switch");
    for(bool boundary:{false,true}) {
        reset();baseline=pixels;terrain_trees::mark(Hex,5,1);callback();terrain_trees::take_ui_work(true);
        if(boundary)terrain_trees::before_world_change();
        terrain_trees::take_ui_work(true);callback();
        require(pixels==baseline,"pending restoration survives another resync or load before callback");
    }
    reset();terrain_trees::mark(Hex,6,1);callback();other_pixels.assign(other_pixels.size(),4);auto original2=other_pixels;
    callback(s2);require(terrain_trees::captured_s==s2 && terrain_trees::captured_r==r2 && terrain_trees::original_resource==original2,"new S/R captured and targets reapplied");
    require(other_pixels!=original2,"replacement scene receives retained target");
    reset();terrain_trees::mark(Hex,5,1);callback();other_pixels.assign(other_pixels.size(),6);auto replacement=other_pixels;
    put(r,0x58,other_pixels.data());callback();require(terrain_trees::original_resource==replacement,"buffer replacement also refreshes snapshot");
    reset();for(unsigned i=0;i<130;++i)terrain_trees::mark(Hex+i,5,1);
    callback();require(terrain_trees::dirty_count==66,"first callback processes at most 64 hexes");
#ifndef NO_RUNTIME_LOG
    require(last_cells==64 && applies==1,"one bounded frame log");
#endif
    callback();require(terrain_trees::dirty_count==2,"second callback also capped at 64");callback();require(!terrain_trees::dirty_count,"remaining goals processed");
    // map1223-59: no tree is set while the ground changes (the original plants them by the height of that moment)
    reset();baseline=pixels;terrain_trees::mark(Hex,5,1);terrain_trees::hold(true);callback();require(pixels==baseline && terrain_trees::dirty_count==1,"the trees wait for the ground");
    terrain_trees::hold(true);terrain_trees::hold(false);callback();require(pixels==baseline,"until the last one is done");
    terrain_trees::hold(false);callback();require(pixels!=baseline && !terrain_trees::dirty_count,"then they are set");
    // map1223-52: a whole map's cells take a few calls, not 64 a frame; leaving it writes the shipped bytes back the same way
    reset();baseline=pixels;for(unsigned i=0;i<2000;++i)terrain_trees::mark(4000+i,5,1);
    callback();require(terrain_trees::dirty_count==976,"a whole map goes 1,024 cells a call");
    {unsigned calls=1;while(terrain_trees::dirty_count && calls<40){callback();++calls;}require(calls<=17,"and is done in a few calls");}
    require(pixels!=baseline,"the whole map has its trees");require(!terrain_trees::resync_needed,"the first capture asks for no second replay of the map (map1223-53)");
    terrain_trees::before_world_change();terrain_trees::take_ui_work(false);while(terrain_trees::dirty_count)callback();
    require(pixels==baseline,"leaving it gives every tree byte back");
    // map1223-66: every cell of the map on another ground, thick with old plants: gone and back in bounded calls and time
    reset();std::fill(pixels.begin(),pixels.end(),static_cast<unsigned char>(2));baseline=pixels;
    {   LARGE_INTEGER f,t0,t1;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&t0);unsigned calls=0;
        for(unsigned h=0;h<48400;++h)terrain_trees::mark(h,1,19);
        while(terrain_trees::dirty_count && calls<100){callback();++calls;}
        while(terrain_trees::tiles_due && calls<200){callback();++calls;}
        require(!terrain_trees::dirty_count && pixels!=baseline,"the whole map's old plants are gone");const unsigned written=set_calls-2*terrain_trees::tiles_planted;
        terrain_trees::before_world_change();terrain_trees::take_ui_work(false);while((terrain_trees::dirty_count || terrain_trees::tiles_due) && calls<400){callback();++calls;}
        QueryPerformanceCounter(&t1);const double ms=(t1.QuadPart-t0.QuadPart)*1000.0/f.QuadPart;
        require(pixels==baseline && set_calls-2*terrain_trees::tiles_planted==written*2,"and back, each place set once");printf("{\"whole_map_plants_ms\":%.1f,\"calls\":%u,\"places\":%u}\n",ms,calls,written);
        require(ms<3000.0,"whole map there and back under 3 s");}
    reset();std::thread ui([](){for(unsigned i=0;i<1000;++i)terrain_render::mark(Hex,i%2?6:5,1);});ui.join();
    require(set_calls==0 && terrain_trees::dirty_count==1,"render mark forwards UI work under tree SRW lock without native call");
    callback();require(!terrain_trees::dirty_count,"callback drains work from different UI thread");
    for(unsigned gate=0;gate<4;++gate) {
        reset();if(gate==0)enabled=false;if(gate==1)mod_features.convenience=false;if(gate==2)mod_features.terrain_edit=false;if(gate==3)terrain_trees::permitted=false;
        terrain_trees::mark(Hex,5,1);callback();require(!set_calls && native_calls==1 && !terrain_trees::dirty_count,"feature gate passes original through without tree work");
    }
}
static void move_ground(unsigned tile,int height) {   // what the renderer does: the pixels, each one told, then the end
    ground[tile]=height;const unsigned x=tile%128*16+8,z=tile/128*16+8;terrain_trees::ground_moved(x,z);terrain_trees::ground_written();
}
static void settle(unsigned most=200) {unsigned n=0;do callback();while((terrain_trees::dirty_count || terrain_trees::tiles_due) && ++n<most);require(n<most,"the work ends");}
static void replant_tests() {
    // the ground moved, no value changed (pictures 3 and 7): planted again at the new height, the map's bytes untouched; the bare tile beside not
    reset();const unsigned tile=60*128+60,bare=tile+5;for(unsigned i=0;i<64;++i)pixels[(60*8+i/8)*1024+60*8+i%8]=i==0?255:4;baseline=pixels;
    move_ground(tile,700);move_ground(bare,300);settle();
    require(planted[tile]==700 && pixels==baseline,"trees follow the ground that moved under them");require(set_calls==2,"one place there and back, nothing on a bare tile");
    // back to the original map: the original's height again
    move_ground(tile,0);settle();require(planted[tile]==0 && pixels==baseline,"and return with it");
    // nothing moved: no call at all, however long
    const unsigned before=set_calls;for(unsigned i=0;i<50;++i) {terrain_trees::hold(true);terrain_trees::take_ui_work(false);terrain_trees::hold(false);callback();}
    require(set_calls==before,"a still map is never planted again");
    // while the ground is being changed nothing is planted; every tile near the pixel's edge is told
    terrain_trees::hold(true);move_ground(tile,50);callback();require(planted[tile]==0,"not while the ground moves");terrain_trees::hold(false);settle();require(planted[tile]==50,"then once it lies still");
    memset(terrain_trees::tile_moved,0,sizeof(terrain_trees::tile_moved));terrain_trees::ground_moved(960,975);
    require(terrain_trees::tile_moved[tile] && terrain_trees::tile_moved[tile-1] && terrain_trees::tile_moved[tile+128] && terrain_trees::tile_moved[tile+127] && !terrain_trees::tile_moved[tile-128],"a pixel by the edge moves the tiles on both sides");
    terrain_trees::ground_moved(0,0);terrain_trees::ground_moved(2048,2048);
    // values set first, the ground told afterwards (picture 2's order): planted by the last ground
    reset();terrain_trees::mark(Hex,5,1);callback();const auto c=terrain_trees::center(Hex);const unsigned own=static_cast<unsigned>(c.z/1600)*128+static_cast<unsigned>(c.x/1600);
    move_ground(own,900);settle();require(planted[own]==900,"cells set before their ground are planted again after it");
    // two calls at once: the second adds nothing to the list the first is emptying
    reset();terrain_trees::mark(Hex,5,1);during_native=[] {
        terrain_trees::mark(Hex+3,5,1);const unsigned sets=set_calls;Obj keep=expected_s;const DWORD thread=callback_thread;callback();expected_s=keep;callback_thread=thread;in_callback=true;
        require(set_calls==sets && terrain_trees::dirty_count==1,"a second call while one runs sets nothing");};
    callback();settle();require(!terrain_trees::dirty_count,"and it is done right after");
    // a whole map's ground: bounded calls
    reset();std::fill(pixels.begin(),pixels.end(),static_cast<unsigned char>(0));baseline=pixels;for(unsigned t=0;t<128*128;++t)move_ground(t,static_cast<int>(t%50)+1);
    unsigned calls=0;while(terrain_trees::tiles_due && calls<200){callback();++calls;}
    require(calls<=66 && planted==ground && pixels==baseline,"the whole map's trees in at most 66 calls, every tile at its ground");
}
static void season(unsigned now) {   // C110 of the original, value for value
    static const unsigned char cold[6]={11,12,13,8,9,10},warm[6]={1,3,2,0,4,6};const auto *from=now<2?cold:warm,*to=now<2?warm:cold;
    if(!(now&~2u)) {set_places.clear();number(r,0x80,0);}
    for(unsigned at=0;at<pixels.size();++at)for(unsigned k=0;k<6;++k)if(pixels[at]==from[k]) {pixels[at]=to[k];set_places.push_back(at/1024/8*128+at%1024/8);break;}
    number(r,0x80,static_cast<unsigned>(set_places.size()));
}
// map1223-72 (user, local712 「나무가 아까보다 더떠있어 … 저장 불러오기하면 문제 없는데」): a preset is drawn on the screens before the game, where
// the original plants nothing, and its season change at the start throws the list of set places away.
static void gate_tests() {
    const unsigned tile=60*128+60;auto grow=[&] {pixels[0]=1;for(unsigned i=0;i<64;++i)pixels[(60*8+i/8)*1024+60*8+i%8]=4;};
    for(unsigned start:{0u,2u}) {
        reset();grow();baseline=pixels;gate(false);for(unsigned i=0;i<2000;++i)terrain_trees::mark(4000+i,5,1);move_ground(tile,700);
        for(unsigned i=0;i<300;++i)callback();
        const unsigned early=set_calls;
        season(start);gate(true);settle();callback();
        require(planted[tile]==700,"the trees stand on the preset's ground after the start");require(!early,"nothing is set while the original does not plant");
        require(!terrain_trees::dirty_count && !terrain_trees::tiles_due,"all of it done once the original plants");
        require(longest_list<=18000,"a call's list stays bounded");
        const auto c=terrain_trees::center(5000);const unsigned value=pixels[static_cast<unsigned>(c.z/200)*1024+static_cast<unsigned>(c.x/200)];
        require(value==(start?8u:0u),"the preset's woods are there in the season's own shape");
    }
    // the list holds the original's own places (its season change): they are planted first, then ours
    reset();grow();gate(false);season(2);gate(true);move_ground(tile,300);callback();settle();require(planted[tile]==300,"after the original's own list");
    // a link that is not there leaves the gate open, as in the original
    reset();grow();put(view,0x22A0,nullptr);move_ground(tile,90);settle();require(planted[tile]==90,"no stage: open");
    reset();grow();put(stage,0x240,nullptr);move_ground(tile,91);settle();require(planted[tile]==91,"no layer: open");
    // another season: edits follow it, and leaving the map gives the season's bytes back
    reset();sample(2,110);for(unsigned i=0;i<40;++i)pixels[i]=static_cast<unsigned char>(i%7);baseline=pixels;terrain_trees::mark(Hex,1,19);terrain_trees::mark(Hex+3,5,1);settle();
    const auto edited=pixels;season(2);const auto cold=pixels;callback();settle();require(pixels==cold,"the season's shapes are not set back to the summer's");
    terrain_trees::before_world_change();terrain_trees::take_ui_work(false);settle();
    std::vector<unsigned char> want=baseline;{const auto keep=pixels;pixels=want;season(2);want=pixels;pixels=keep;}
    require(pixels==want,"leaving the map in autumn gives the autumn bytes");
    season(0);callback();settle();require(pixels==baseline && edited!=baseline,"and spring the shipped ones");
    // first seen in autumn, edited, then spring
    reset();sample(2,110);season(2);baseline=pixels;terrain_trees::mark(Hex,9,1);callback();settle();require(pixels==baseline,"mountain trees stay on a mountain in their autumn shape");
    terrain_trees::mark(Hex,1,19);callback();settle();require(pixels!=baseline,"and leave a plain");season(0);const auto spring=pixels;callback();settle();require(pixels==spring,"in spring too");
}
// the renderer's side: a height pixel that gets another value tells its tile, one that keeps it does not, flood water never does
static void height_link_tests() {
    namespace tr=terrain_render;constexpr size_t N=static_cast<size_t>(tr::CtrlSize)*tr::CtrlSize;static int vtable;
    std::vector<unsigned char> object(0x58+N*4);Obj o=object.data();put(o,0,reinterpret_cast<Obj>(&vtable));memcpy(o+0x38,"_MHK0100",8);
    *reinterpret_cast<unsigned short *>(o+0x48)=*reinterpret_cast<unsigned short *>(o+0x4A)=static_cast<unsigned short>(tr::CtrlSize-1);
    *reinterpret_cast<float *>(o+0x50)=0;*reinterpret_cast<float *>(o+0x54)=1000;
    tr::heightfield_vtable=&vtable;tr::heightfields[0]=o;tr::original_height.assign(N,250.0f);
    auto tiles=[] {unsigned n=0;for(unsigned char m:terrain_trees::tile_moved)n+=m;return n;};
    for(bool batch:{false,true})for(bool flood:{false,true}) {
        reset();tr::cpu_touched.assign(N,1);memset(o+0x58,0,N*4);tr::has_goal[Hex]=flood;tr::mark_local[Hex]=false;
        auto write=[&] {if(batch) {tr::cpu_stamp_locked(Hex);tr::cpu_pixels_locked();}else tr::cpu_cell_locked(Hex);};
        write();const auto c=terrain_trees::center(Hex);const unsigned own=static_cast<unsigned>(c.z/1600)*128+static_cast<unsigned>(c.x/1600);
        require(flood?!tiles():tiles()>=4 && tiles()<=9 && terrain_trees::tile_moved[own] && terrain_trees::tiles_due,"changed heights tell the tiles around the cell, flood water none");
        memset(terrain_trees::tile_moved,0,sizeof(terrain_trees::tile_moved));tr::cpu_touched.assign(N,1);write();require(!tiles(),"the same heights again tell nothing");
    }
    // on a map with shapes a cell's change redraws its neighbours too: the season's stay the season's (every preset has shapes)
    for(bool batch:{true,false}) {
        reset();tr::permitted=true;tr::world_transition=tr::render_failed=false;memset(o+0x58,0,N*4);tr::set_shape(Hex+1,terrain_shape::cell_word(1400,Hex+1,false),0,0);
        tr::mark(Hex,5,1,true);for(unsigned h:{Hex+1,Hex+220,Hex-1})tr::mark(h,5,1,true);
        require(tr::shapes_live && tr::near_shape[Hex+2] && tiles(),"a shaped cell among edited ones, their trees follow");
        for(unsigned terrain:{13u,25u,1u}) {
            memset(terrain_trees::tile_moved,0,sizeof(terrain_trees::tile_moved));std::vector<unsigned char> before(o+0x58,o+0x58+N*4);
            if(batch)tr::begin_batch();
            tr::mark(Hex+2,terrain,1,false);
            if(batch)tr::end_batch(false);
            require(terrain!=13 || memcmp(before.data(),o+0x58,N*4),"the flood moves the ground");
            require(!tiles(),"the flood, the ice and their end beside a shaped cell tell no tile");
        }
        tr::mark(Hex+2,9,1,true);require(tiles(),"an edit there does");
        AcquireSRWLockExclusive(&tr::ctrl_lock);tr::clear_shapes_locked();for(unsigned h:{Hex,Hex+1,Hex+2,Hex+220,Hex-1}) {tr::has_goal[h]=false;tr::height_delta[h]=tr::carve_delta[h]=0;}ReleaseSRWLockExclusive(&tr::ctrl_lock);
    }
    tr::has_goal[Hex]=false;tr::heightfields[0]=nullptr;tr::original_height.clear();tr::cpu_touched.clear();
}
#ifndef NO_RUNTIME_LOG
static float __fastcall flat_ground(float x,float,Obj d) {return *reinterpret_cast<float *>(d)+(x>0?0.0f:9999.0f);}
static void look_tests() {   // three trees on a tile (one 800 off its ground), one more on a tile whose places are all bare
    reset();static unsigned char grid[0x60],flags[2]={0,1};static std::vector<unsigned char> rows(128*128*16);static unsigned counts[2][2];static float lists[2][3][12];static Obj arrays[2][2];static int ids[2]={7,9};static float level=100;
    put(s,0x70C8,grid);put(grid,0x58,rows.data());put(s,0x7060,reinterpret_cast<Obj>(ids));put(s,0x7068,flags);put(s,0x7240,reinterpret_cast<Obj>(&level));put(s,0x7238,reinterpret_cast<Obj>(&flat_ground));
    number(s,0x7054,2);number(s,0x7070,2);*reinterpret_cast<int *>(s+0x584C)=7;*reinterpret_cast<int *>(s+0x584C+0x44)=9;*reinterpret_cast<float *>(s+0x585C)=5;
    for(unsigned k=0;k<2;++k) {arrays[k][0]=reinterpret_cast<Obj>(lists[0]);arrays[k][1]=reinterpret_cast<Obj>(lists[1]);const unsigned t=k?900:500;put(rows.data(),t*16,reinterpret_cast<Obj>(counts[k]));put(rows.data(),t*16+8,reinterpret_cast<Obj>(arrays[k]));}
    counts[0][0]=2;counts[0][1]=1;counts[1][0]=1;
    for(unsigned i=0;i<2;++i) {lists[0][i][0]=50;lists[0][i][1]=105;lists[0][i][2]=50;}lists[1][0][3]=50;lists[1][0][7]=900;lists[1][0][11]=50;
    pixels[500/128*8*1024+500%128*8]=4;
    callback();terrain_trees::look_due=5000;for(unsigned i=0;i<95;++i)callback();
    require(seen[0]==4 && seen[1]==1 && seen[2]==2 && seen[3]==1 && seen[4]==800 && seen[5]==500,"the look counts trees, trees where the map has none, and trees off their ground");
}
#endif
static void geometry_tests() {
    for(unsigned hex:{Hex,Hex+1,0u,48399u}) {
        auto c=terrain_trees::center(hex);unsigned cx=static_cast<unsigned>(c.x/200),cz=static_cast<unsigned>(c.z/200);
        bool okay=true;
        for(unsigned z=cz-3;z<=cz+3;++z)for(unsigned x=cx-3;x<=cx+3;++x) {
            double best=1e99;unsigned nearest=48400;
            for(unsigned h=0;h<48400;++h) {
                auto n=terrain_trees::center(h);double dx=x*200.0+100-n.x,dz=z*200.0+100-n.z,d=dx*dx+dz*dz;
                if(d<best){best=d;nearest=h;}
            }
            if(terrain_trees::owns_cell(hex,x,z)!=(nearest==hex))okay=false;
        }
        require(okay,"cell ownership agrees with independent whole-grid nearest centre, both parities and map edges");
    }
}
int main() {
    image=static_cast<Obj>(VirtualAlloc(nullptr,0x1700000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));require(image!=nullptr,"synthetic image");
    validation_tests();rule_tests();lifecycle_tests();replant_tests();gate_tests();height_link_tests();
#ifndef NO_RUNTIME_LOG
    look_tests();
#endif
    geometry_tests();
    printf("{\"terrain_trees_checks\":%u,\"failed\":0}\n",checks);
}
