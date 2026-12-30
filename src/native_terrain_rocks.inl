// map1223-66 (user 2026-12-23, pictures 7-9: round lumps standing on the flat land of a map preset). The original's hills, cliffs and
// house groups are 3D models it places at fixed spots of the map (San14Library data_formats_archives.md, bundles 66d814eb / 6dbf662e); a
// cell's terrain value does not move them. A model whose cell got another ground is made invisibly small with the original's own scale
// function and gets its own scale back with the original ground. No key of its own: part of the terrain engine, like the foam.
#pragma once
#include "terrain_core.h"   // engine service gate terrain_core_on()
#include "game_addresses.h"
#ifndef SPLIT_COMBAT
#define SAN14_TERRAIN_ROCKS_INCLUDED 1
#include <cmath>
#include <vector>
#include "terrain_rock_sites.h"   // generated: tools/gen_rock_sites.py
namespace terrain_rocks {
// Stays positive: the scale is also a factor of the bounds the original culls with.
static constexpr float Tiny=0.001f;
static constexpr int Reach=2;   // map units (a cell is 702 wide) between a model and its row
struct Hook {unsigned slot,rva;unsigned char bytes[16];void *wrapper;bool published;};
using Complete=bool(__fastcall *)(Obj,Obj,Obj,Obj,int *,unsigned char *);
using Destroy=uint64_t(__fastcall *)(Obj,Obj,Obj,Obj);
using Setter=void(__fastcall *)(Obj,const float *);
using Getter=void(__fastcall *)(Obj,float *);
static int __fastcall complete(Obj,Obj,Obj,Obj,int *,unsigned char *);
static uint64_t __fastcall destroy(Obj,Obj,Obj,Obj);
// Slots of the model type (class c4b9b28d, table 16CD420): +0x78 completion, +0x60 destruction.
static Hook hooks[]={
    {GA(GA_16CD498),GA(GA_DC4F60),{0x40,0x55,0x53,0x56,0x57,0x41,0x55,0x41,0x56,0x41,0x57,0x48,0x8D,0xAC,0x24,0xE0},reinterpret_cast<void *>(&complete),false},
    {GA(GA_16CD480),GA(GA_DAB0C0),{0x48,0x89,0x5C,0x24,0x08,0x4C,0x89,0x4C,0x24,0x20,0x55,0x56,0x57,0x41,0x54,0x41},reinterpret_cast<void *>(&destroy),false}
};
static const unsigned ScaleRva=GA(GA_DC2FB0);   // the model's own vtable entry +0x78: stores +0x34 and tells its parts (DB55B0)
static const unsigned PlaceRva=GA(GA_DB24E0),SizeRva=GA(GA_DB27E0);   // entries +0x80 and +0x90: read only
static constexpr unsigned char PlaceBytes[16]={0x4C,0x8B,0xDC,0x49,0x89,0x5B,0x08,0x49,0x89,0x7B,0x10,0x55,0x49,0x8D,0x6B,0xC8};
static constexpr unsigned char SizeBytes[16]={0x48,0x8B,0x81,0xC0,0x01,0x00,0x00,0x48,0x85,0xC0,0x74,0x33,0x83,0x78,0x08,0xFF};
static constexpr unsigned char ScaleBytes[16]={0x48,0x8B,0x81,0xC0,0x01,0x00,0x00,0x48,0x85,0xC0,0x74,0x41,0x83,0x78,0x08,0xFF};
bool permitted=true;
static bool installed=false;
static SRWLOCK lock=SRWLOCK_INIT;
struct Rock {Obj object,handle;unsigned short site;float scale[3];};   // scale = the original's
static std::vector<Rock> rocks;               // both map versions place a model on most sites, and a few sites carry two
static unsigned char want[SiteCount]={};      // 1 = this site's cell has another ground now
static bool any_hidden=false;
bool active() {return installed && permitted && enabled && terrain_core_group() && terrain_core_on();}
static bool guards_match() {
    for(const auto &h:hooks)if(pointer(image,h.slot)!=(h.published?reinterpret_cast<Obj>(h.wrapper):image+h.rva) ||
        ga::mcmp_at(image,h.rva,h.bytes,16))return false;
    return !ga::mcmp_at(image,ScaleRva,ScaleBytes,16) && !ga::mcmp_at(image,PlaceRva,PlaceBytes,16) && !ga::mcmp_at(image,SizeRva,SizeBytes,16);
}
static bool positive(const float *v) {return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]) && v[0]>0 && v[1]>0 && v[2]>0;}
// The height is not asked: the original seats some map models on the ground again after it placed them (1CF510 -> BAAF50).
static bool near_site(const Site &s,const float *p) {return std::fabs(p[0]-s.x)<=Reach && std::fabs(p[2]-s.z)<=Reach;}
static int site_of(const float *p) {   // rows are sorted by x: every model of the game that finishes loading asks once
    if(!std::isfinite(p[0]) || !std::isfinite(p[2]))return -1;
    unsigned a=0,b=SiteCount;
    while(a<b) {const unsigned m=(a+b)/2;if(sites[m].x<p[0]-Reach)a=m+1;else b=m;}
    for(;a<SiteCount && sites[a].x<=p[0]+Reach;++a)if(near_site(sites[a],p))return static_cast<int>(a);
    return -1;
}
// Place and scale on the map as the model's own functions say them (vtable +0x80 / +0x90): with a parent they count it in, as the scale
// function takes it out again. 0 = read, else why not: 1 no object, 2 another class, 3 the read failed.
static int read_model(Obj handle,Obj &object,float *pos,float *scale) {
    __try {
        Obj p=handle?pointer(handle,0x20):nullptr;
        if(!p)return 1;
        if(pointer(p,0)!=image+GA(GA_16CCFC8))return 2;
        fn<Getter>(PlaceRva)(p,pos);fn<Getter>(SizeRva)(p,scale);object=p;return 0;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return 3;}
}
static void put_scale(const Rock &r,bool hide) {
    alignas(16) float v[4]={r.scale[0],r.scale[1],r.scale[2],0.0f};
    if(hide)for(unsigned i=0;i<3;++i)v[i]*=Tiny;
    fn<Setter>(ScaleRva)(r.object,v);
}
#ifndef NO_RUNTIME_LOG
static unsigned counts[7],told;   // completions: all, no object, another class, unreadable, no site, no positive scale, kept
#define ROCKS_SEEN(i) (++counts[i])
#else
#define ROCKS_SEEN(i) ((void)0)
#endif
static int __fastcall complete(Obj a,Obj b,Obj c,Obj handle,int *state,unsigned char *failed) { COST_SCOPE("terrain_rocks::complete");
    const bool result=fn<Complete>(GA(GA_DC4F60))(a,b,c,handle,state,failed);
    if(!result || (failed && *failed) || !active())return result;
    Rock r={};alignas(16) float pos[4]={},size[4]={};
    const int why=read_model(handle,r.object,pos,size),site=why?-1:site_of(pos);
    AcquireSRWLockExclusive(&lock);
    ROCKS_SEEN(0);
    if(why)ROCKS_SEEN(why);
    else if(site<0)ROCKS_SEEN(4);
    else if(!positive(size))ROCKS_SEEN(5);
    else {
        bool known=false;for(const auto &o:rocks)if(o.object==r.object) {known=true;break;}
        if(!known) {
            ROCKS_SEEN(6);memcpy(r.scale,size,12);r.handle=handle;r.site=static_cast<unsigned short>(site);
            rocks.push_back(r);
            if(want[site]) {put_scale(r,true);any_hidden=true;}   // loaded onto a map that is changed already
        }
    }
    ReleaseSRWLockExclusive(&lock);
    return result;
}
static uint64_t __fastcall destroy(Obj a,Obj b,Obj c,Obj handle) { COST_SCOPE("terrain_rocks::destroy");
    AcquireSRWLockExclusive(&lock);
    for(size_t i=rocks.size();i-->0;)if(rocks[i].handle==handle) {rocks[i]=rocks.back();rocks.pop_back();}
    ReleaseSRWLockExclusive(&lock);
    return fn<Destroy>(GA(GA_DAB0C0))(a,b,c,handle);
}
// The terrain editor's sync, on the game's UI / load-host thread: there the original binds its own map models and seats them with these
// functions too (225860 -> 1C3020 changes the map's list of them without a lock, and the objects of that list are what 1CE9F0 / 1CF510 seat).
// changed(hex) = the cell stands on another ground than the original's. Each model is asked for its scale now, so one the game scaled
// again meanwhile hides again; an untouched map costs one pass over the sites.
template<class Changed> static void sync(Changed changed) {
    if(!installed)return;
    const bool on=active();
    AcquireSRWLockExclusive(&lock);
    unsigned hidden=0,shown=0,lost=0,wanted=0,small_now=0;
    for(unsigned i=0;i<SiteCount;++i) {want[i]=on && changed(static_cast<unsigned>(sites[i].hex))?1:0;wanted+=want[i];}
    if(wanted || any_hidden)for(size_t i=rocks.size();i-->0;) {
        Rock &r=rocks[i];Obj object=nullptr;alignas(16) float pos[4]={},now[4]={};
        if(read_model(r.handle,object,pos,now) || object!=r.object) {rocks[i]=rocks.back();rocks.pop_back();++lost;continue;}   // not our model any more
        const bool here=near_site(sites[r.site],pos),hide=here && want[r.site]!=0,small=now[0]<r.scale[0]*Tiny*2;
        if(hide && !small) {
            if(positive(now))memcpy(r.scale,now,12);   // what the game gives it now
            put_scale(r,true);++hidden;
        } else if(!hide && small) {put_scale(r,false);++shown;}
        if(hide)++small_now;
        if(!here) {rocks[i]=rocks.back();rocks.pop_back();++lost;}   // the game took it elsewhere: its scale is back, it is no longer this site's
    }
    any_hidden=small_now!=0;
#ifndef NO_RUNTIME_LOG
    if(hidden || shown || lost) {
        log_event("terrain_rocks_apply",hidden,shown,lost);log_event("terrain_rocks_state",static_cast<unsigned>(rocks.size()),small_now,wanted);
        unsigned stand=0;   // read back from the game: how many models are not as wanted now
        for(const auto &r:rocks) {Obj o=nullptr;alignas(16) float p[4]={},s[4]={};if(read_model(r.handle,o,p,s) || (s[0]<r.scale[0]*Tiny*2)!=(want[r.site]!=0))++stand;}
        log_event("terrain_rocks_check",stand,0,0);
    }
    static unsigned last,logs;   // why models were not taken, once their number stands still
    if(counts[0]==last && told!=last && logs<12) {
        told=last;++logs;log_event("terrain_rocks_seen",counts[0],counts[6],counts[4]);log_event("terrain_rocks_left",counts[1],counts[2]|(counts[3]<<16),counts[5]);
    }
    last=counts[0];
#else
    (void)hidden;(void)shown;(void)lost;
#endif
    ReleaseSRWLockExclusive(&lock);
}
// Install rollback only: like the foam's, it calls nothing of the game.
void restore() {
    installed=false;
    for(auto &h:hooks)if(h.published) {
        auto slot=reinterpret_cast<void **>(image+h.slot);DWORD old=0,ignored=0;
        if(VirtualProtect(slot,8,PAGE_READWRITE,&old)) {   // as the foam: a later mod's hook on top of ours stays, ours passes through
            void *found=InterlockedCompareExchangePointer(slot,image+h.rva,h.wrapper);
            VirtualProtect(slot,8,old,&ignored);
            if(found==h.wrapper || found==image+h.rva)h.published=false;
            else log_event("terrain_rocks_restore_bypass",h.slot,0,0);
        }
    }
}
void install() {
    if(installed || !permitted || !enabled || !terrain_core_group() || !terrain_core_on())return;
    if(!guards_match()) {permitted=false;log_event("terrain_rocks_guard_mismatch");return;}
    rocks.reserve(SiteCount*2+256);
    for(auto &h:hooks) {
        auto slot=reinterpret_cast<void **>(image+h.slot);DWORD old=0,ignored=0;
        bool ok=VirtualProtect(slot,8,PAGE_READWRITE,&old)!=0;
        if(ok) {
            h.published=InterlockedCompareExchangePointer(slot,h.wrapper,image+h.rva)==image+h.rva;
            ok=h.published;VirtualProtect(slot,8,old,&ignored);
        }
        if(!ok) {restore();permitted=false;log_event("terrain_rocks_hook_failed",h.slot,0,0);return;}
    }
    installed=true;log_event("terrain_rocks_installed",SiteCount,0,0);
}
}
bool terrain_rocks_guards_match() {return terrain_rocks::guards_match();}
#endif
