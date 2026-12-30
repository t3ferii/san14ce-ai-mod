// map1223-66: the original's placed 3D hills and cliffs against a changed ground (src/native_terrain_rocks.inl). Made-up models, the original's
// two type slots and its scale function mocked by what they do to the object; runs with and without NO_RUNTIME_LOG.
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <vector>
using Obj=unsigned char *;
static Obj image;
static bool enabled=true;
static struct {bool convenience=true,terrain_edit=true,scenario_editor=false;unsigned terrain_diag_mode=0;} mod_features;
static unsigned checks,sets,destroys;
static bool finish=true;static unsigned char fail_flag=0;
static void require(bool v,const char *label) {++checks;if(!v) {fprintf(stderr,"FAIL %u: %s\n",checks,label);ExitProcess(1);}}
static Obj pointer(Obj p,unsigned offset) {Obj v;memcpy(&v,p+offset,8);return v;}
static void put(Obj p,unsigned offset,Obj v) {memcpy(p+offset,&v,8);}
static void log_event(const char *,unsigned=0,unsigned=0,unsigned=0) {}
static void *function(unsigned);
template<class T> static T fn(unsigned rva) {return reinterpret_cast<T>(function(rva));}
#define COST_SCOPE(x)
#include "../src/native_terrain_rocks.inl"
using namespace terrain_rocks;
struct Model {unsigned char object[0x370],handle[0x40];};
static bool __fastcall original_complete(Obj a,Obj b,Obj c,Obj,int *state,unsigned char *failed) {
    require(a==image+1 && b==image+2 && c==image+3,"complete arguments");*state=6;*failed=fail_flag;return finish;
}
static uint64_t __fastcall original_destroy(Obj a,Obj b,Obj c,Obj handle) {
    require(a==image+1 && b==image+2 && c==image+3,"destroy arguments");
    for(const auto &r:rocks)require(r.handle!=handle,"forgotten before the original frees it");
    ++destroys;return 0xFEDCBA9876543210ull;
}
static void __fastcall original_scale(Obj o,const float *v) {
    require((reinterpret_cast<uintptr_t>(v)&15)==0 && v[0]>0 && v[1]>0 && v[2]>0,"a positive aligned scale");float s[3]={v[0],v[1],v[2]};if(Obj p=pointer(o,0x1C0)) {float k;memcpy(&k,p+0x10,4);for(float &x:s)x/=k;}memcpy(o+0x34,s,12);++sets;
}
// A parent (+0x1C0, its scale +0x10, its place +0x20) counts as in the original: the scale is given and asked for on the map.
static float parent_scale(Obj o) {Obj p=pointer(o,0x1C0);float v=1.0f;if(p)memcpy(&v,p+0x10,4);return v;}
static void __fastcall original_place(Obj o,float *out) {
    require((reinterpret_cast<uintptr_t>(out)&15)==0,"aligned place");memcpy(out,o+0x18,12);out[3]=1.0f;
    if(Obj p=pointer(o,0x1C0))for(unsigned i=0;i<3;++i) {float v;memcpy(&v,p+0x20+i*4,4);out[i]+=v;}
}
static void __fastcall original_size(Obj o,float *out) {memcpy(out,o+0x34,12);for(unsigned i=0;i<3;++i)out[i]*=parent_scale(o);}
static void *function(unsigned rva) {
    switch(rva) {
    case 0xDC4F60:return reinterpret_cast<void *>(&original_complete);
    case 0xDAB0C0:return reinterpret_cast<void *>(&original_destroy);
    case 0xDB24E0:return reinterpret_cast<void *>(&original_place);
    case 0xDB27E0:return reinterpret_cast<void *>(&original_size);
    case 0xDC2FB0:return reinterpret_cast<void *>(&original_scale);
    default:require(false,"unexpected native function");return nullptr;
    }
}
static void make(Model &m,const Site &s,float scale=0.8f,float off=0.0f) {
    memset(&m,0,sizeof(m));put(m.object,0,image+0x16CCFC8);put(m.handle,0x20,m.object);
    const float pos[3]={s.x+off,s.y+off,s.z-off},size[3]={scale,scale*1.5f,scale*0.7f};
    memcpy(m.object+0x18,pos,12);memcpy(m.object+0x34,size,12);
}
static bool load(Model &m) {int state=5;unsigned char failed=0;return complete(image+1,image+2,image+3,m.handle,&state,&failed);}
static void drop(Model &m) {require(destroy(image+1,image+2,image+3,m.handle)==0xFEDCBA9876543210ull,"destroy result kept");}
static float x_scale(const Model &m) {float v;memcpy(&v,m.object+0x34,4);return v;}
static bool small(const Model &m) {return x_scale(m)<0.01f;}
int main() {
    image=static_cast<Obj>(VirtualAlloc(nullptr,0x2000000,MEM_RESERVE|MEM_COMMIT,PAGE_READWRITE));require(image!=nullptr,"image");
    for(auto &h:hooks) {put(image,h.slot,image+h.rva);memcpy(image+h.rva,h.bytes,16);}
    memcpy(image+ScaleRva,ScaleBytes,16);memcpy(image+PlaceRva,PlaceBytes,16);memcpy(image+SizeRva,SizeBytes,16);
    for(unsigned i=1;i<SiteCount;++i)require(sites[i-1].x<=sites[i].x && sites[i].hex<48400,"sites sorted by x, on the map");

    // Another mod's slot: nothing of ours goes in.
    put(image,hooks[1].slot,image+0x500);install();require(!active() && pointer(image,hooks[0].slot)==image+hooks[0].rva,"a foreign slot refuses the feature");
    put(image,hooks[1].slot,image+hooks[1].rva);permitted=true;install();require(active() && guards_match(),"installed");

    static unsigned char other[48400];memset(other,0,sizeof(other));
    auto changed=[](unsigned hex) {return other[hex]!=0;};
    const Site &A=sites[100],&B=sites[500];require(A.hex!=B.hex,"two cells");
    static Model a1,a2,b1,far_one,army,child,failed_one;
    make(a1,A,0.8f,0.4f);make(a2,A,1.3f);make(b1,B);make(far_one,A);make(army,A);make(child,A);make(failed_one,A);
    float far_x=A.x+400.0f;memcpy(far_one.object+0x18,&far_x,4);        // no site there
    put(army.object,0,image+0x16CD4C0);                                    // another class
    alignas(16) static unsigned char parent[0x40];const float twice=2.0f,shift[3]={1000.0f,0.0f,2000.0f};   // hangs on a parent
    memcpy(parent+0x10,&twice,4);memcpy(parent+0x20,shift,12);put(child.object,0x1C0,parent);
    {float p[3];memcpy(p,child.object+0x18,12);p[0]-=shift[0];p[2]-=shift[2];memcpy(child.object+0x18,p,12);}
    {float y=A.y+500.0f;memcpy(a1.object+0x1C,&y,4);}   // seated on the ground again: only the height differs
    const Model before=a1,child_before=child;
    require(load(a1) && load(a2) && load(b1) && load(far_one) && load(army) && load(child),"completion result kept");
    fail_flag=1;load(failed_one);fail_flag=0;finish=false;require(!load(failed_one),"unfinished result kept");finish=true;
    load(a1);require(rocks.size()==4,"only the placed models, each once, whatever their height or parent");
    sync(changed);require(sets==0,"an untouched map changes nothing");

    other[A.hex]=1;sync(changed);require(small(a1) && small(a2) && small(child) && !small(b1) && sets==3,"every model of the changed cell hides, the other stays");
    sync(changed);require(sets==3,"no second call for the same state");
    {const float again[3]={0.9f,0.9f,0.9f};memcpy(a2.object+0x34,again,12);}sync(changed);require(small(a2) && sets==4,"scaled again by the game: hidden again");
    memset(other,0,sizeof(other));sync(changed);require(x_scale(a2)==0.9f,"and gets back what the game gave it");
    {const float first[3]={1.3f,1.95f,0.91f};memcpy(a2.object+0x34,first,12);}other[A.hex]=1;sync(changed);require(small(a2) && small(child),"hidden");
    static Model late;make(late,A,0.9f);load(late);require(small(late),"a model loaded onto the changed map hides at once");
    drop(a2);require(rocks.size()==4 && destroys==1,"destroyed while hidden");
    make(a2,A,1.3f);load(a2);require(small(a2) && rocks.size()==5,"made again: hidden again");
    memset(other,0,sizeof(other));sync(changed);
    require(!memcmp(before.object,a1.object,sizeof(before.object)),"the original ground brings back the exact object");require(!memcmp(child_before.object,child.object,sizeof(child.object)),"with a parent too");
    require(x_scale(a2)==1.3f && x_scale(late)==0.9f && x_scale(b1)==0.8f,"every original scale");

    // A model the game took elsewhere gets its scale back; one that became something else is left alone.
    other[B.hex]=other[A.hex]=1;sync(changed);require(small(b1),"hidden before the move");
    const float moved=B.x+5000.0f;memcpy(b1.object+0x18,&moved,4);sync(changed);require(x_scale(b1)==0.8f && rocks.size()==4,"shown again and forgotten");
    put(late.object,0,image+0x16CD4C0);const unsigned held=sets;sync(changed);require(sets==held && rocks.size()==3,"another class: no call");
    memset(other,0,sizeof(other));sync(changed);

    // The whole map changed and back, both map versions loaded.
    rocks.clear();static Model all[SiteCount*2];
    for(unsigned i=0;i<SiteCount*2;++i) {make(all[i],sites[i%SiteCount],0.5f);load(all[i]);}
    require(rocks.size()==SiteCount*2,"every site twice");
    LARGE_INTEGER f,t0,t1;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&t0);
    memset(other,1,sizeof(other));sync(changed);for(const auto &m:all)require(small(m),"whole map hidden");
    memset(other,0,sizeof(other));sync(changed);for(const auto &m:all)require(x_scale(m)==0.5f,"whole map back");
    QueryPerformanceCounter(&t1);const double ms=(t1.QuadPart-t0.QuadPart)*1000.0/f.QuadPart;require(ms<200.0,"whole map there and back under 200 ms");

    // Off while hidden: the original's scales and slots come back.
    memset(other,1,sizeof(other));sync(changed);require(small(all[0]),"hidden again");
    enabled=false;sync(changed);for(const auto &m:all)require(x_scale(m)==0.5f,"engine off shows them");enabled=true;sync(changed);
    const unsigned calls=sets;restore();require(sets==calls,"the install rollback calls nothing of the game");
    require(!active() && pointer(image,hooks[0].slot)==image+hooks[0].rva && pointer(image,hooks[1].slot)==image+hooks[1].rva,"slots given back");
    printf("{\"status\":\"terrain_rocks_fixture_passed\",\"checks\":%u,\"sites\":%u,\"whole_map_ms\":%.2f,\"live_game\":false}\n",checks,SiteCount,ms);
    return 0;
}
