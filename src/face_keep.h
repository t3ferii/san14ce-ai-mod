#pragma once
// [performance] face_keep core: bounded, reusable face image references (UI thread only).
// No game access (native binding: native_face_keep.inl; fixture: tests/face_keep_fixture.cpp).
#include <cstddef>
namespace face_keep_core {
// U35 2026-11-10: keep selection/strategy portraits only AFTER the chained
// native setter returns. The same Pins pool and 256-reference cap are reused.
template<class Setter,class Retain,class Object>
inline void set_then_retain(Setter setter,Retain retain,Object node,Object person) {
    setter(node,person);retain(person);
}
// User decision 2026-10-25: after another PC's ~10-turn crash report (cause unknown), keep
// the 256 cap (~600 MB estimate), but replace LRU pins and trim on physical-memory pressure.
constexpr size_t kMax=256;
// User/Claude thresholds, 2026-10-25: leave RAM headroom for the game/OS on smaller PCs.
// These are precautionary limits, not a demonstrated cause or cure of that crash.
// local336 (user 2026-11-25 "①+② 둘 다"): the 85 % load condition is gone. On a 32 GB PC it meant "low" below
// 4.9 GB available, and the local335 run (87 % load, ~4.3 GB available) kept no pin and prefetched no face for the whole
// game. Only the absolute available-RAM condition (kAvailPhys) remains; the load is still read for the log.
// User decision 2026-10-25: one-second checks are too frequent; sample at most every 10 seconds.
constexpr unsigned long long kAvailPhys=1536ull*1024*1024,kMemoryIntervalMs=10000;
struct Pins {
    const void *table=nullptr;   // the manager's reference-count array; a new one starts over
    int ids[kMax];unsigned long long used[kMax],sequence=0;size_t count=0;
    void reset(const void *t) {if(t!=table) {table=t;count=0;sequence=0;}}
    bool has(int id) const {for(size_t i=0;i<count;++i)if(ids[i]==id)return true;return false;}
    bool touch(int id) {
        for(size_t i=0;i<count;++i)if(ids[i]==id) {used[i]=++sequence;return true;}
        return false;
    }
    void erase(size_t i) {--count;ids[i]=ids[count];used[i]=used[count];}
};
// Commit only after the native add-reference succeeds. A prefetch's request reference is its pin.
inline void add_pin(Pins &p,int id) {
    if(!p.touch(id) && p.count<kMax) {p.ids[p.count]=id;p.used[p.count++]=++p.sequence;}
}
// Requested jobs whose wait was skipped. Before the face is set, the original wait runs for it once.
// local254: at = GetTickCount64 of the request; a request no face setter consumed is waited on by age (native drain_pending).
struct Pending {
    const void *table=nullptr;int ids[kMax];const void *jobs[kMax];bool done[kMax];unsigned long long at[kMax];size_t count=0;
    void reset(const void *t) {if(t!=table) {table=t;count=0;}}
    void forget(int id) {
        for(size_t i=0;i<count;++i)if(ids[i]==id) {
            --count;ids[i]=ids[count];jobs[i]=jobs[count];done[i]=done[count];at[i]=at[count];return;
        }
    }
    void add(int id,const void *job,unsigned long long now=0) {
        forget(id);
        size_t i=0;while(i<count && !done[i])++i;
        if(i==count) {if(count==kMax)return;++count;}
        ids[i]=id;jobs[i]=job;done[i]=false;at[i]=now;
    }
    // Requests not consumed by a setter for age_ms: the ones whose skipped wait must run now.
    bool due(size_t i,unsigned long long now,unsigned long long age_ms) const {return i<count && !done[i] && now-at[i]>=age_ms;}
    // Index of an unfinished request for id (and the same job still in the table), or -1.
    long waiting(int id,const void *job) const {
        for(size_t i=0;i<count;++i)if(ids[i]==id)return !done[i] && jobs[i]==job?static_cast<long>(i):-1;
        return -1;
    }
};
struct Memory {
    unsigned long long checked_ms=0;bool checked=false,low=false;
    bool changed=false;unsigned last_load=0;unsigned long long last_available=0;   // local336: for the state-change log
    // read(load,available) returns false on query failure; preserve the last successful state.
    template<class Read> bool sample(unsigned long long now,Read read) {
        if(checked && now-checked_ms<kMemoryIntervalMs)return false;
        checked=true;checked_ms=now;
        unsigned load=0;unsigned long long available=0;
        if(!read(load,available))return false;
        const bool was=low,first=last_available==0;
        low=available<kAvailPhys;last_load=load;last_available=available;
        if(first || was!=low)changed=true;
        return true;
    }
};
// Callbacks execute synchronously on the caller's UI thread. An unfinished matching prefetch
// is ineligible even if its texture already exists. A stale zero ref only loses its list entry.
template<class Waiting,class Count,class Release,class Removed>
inline size_t trim(Pins &p,size_t n,unsigned reason,Waiting waiting,Count refs,Release release,Removed removed) {
    size_t dropped=0;
    while(dropped<n) {
        size_t oldest=p.count;
        for(size_t i=0;i<p.count;++i)
            if(!waiting(p.ids[i]) && (oldest==p.count || p.used[i]<p.used[oldest]))oldest=i;
        if(oldest==p.count)break;
        const int id=p.ids[oldest];
        if(refs(id)>0)release(id);   // recheck immediately before the native decrement
        p.erase(oldest);++dropped;removed(id,reason,p.count);
    }
    return dropped;
}
// Decide before adding a new reference. Reuse updates LRU on both set_face and prefetch paths.
// Pressure is sampled at most once/10 seconds; trim once per successful low-memory sample, not once
// per army in the same frame. The cached low state stops new pins until a healthy sample arrives.
template<class Read,class Waiting,class Count,class Release,class Removed>
inline bool prepare_pin(Pins &p,const void *table,int id,int refs,bool prefetch,Memory &memory,
                        unsigned long long now,Read read,Waiting waiting,Count count_of,Release release,Removed removed) {
    p.reset(table);
    if(!table || id<=0)return false;
    if(p.touch(id))return false;
    if(prefetch?refs!=0:refs<=0)return false;
    const bool sampled=memory.sample(now,read);
    if(memory.low) {
        if(sampled)trim(p,(p.count+1)/2,2,waiting,count_of,release,removed);   // odd count rounds up
        return false;
    }
    if(p.count==kMax)trim(p,1,1,waiting,count_of,release,removed);
    return p.count<kMax;   // all pins may still be waiting: leave the new face to the original
}
// local336 (Fable advice 1): a face the prefetch may not pin (RAM low, or every pin still waiting) is still requested,
// with a temporary reference instead of a pin. The army flag set for it takes the original's own reference; ours is then
// released, so the face costs no memory beyond what the original loads a few frames later anyway. A temporary no flag
// consumed is released only after its job finished (an unfinished job is never released: local254 blank portraits).
// At most kTemps at a time, which also bounds the requests per appear list (Pending drops beyond 256 silently).
constexpr size_t kTemps=32;
constexpr unsigned long long kTempAgeMs=3000;   // an unconsumed temporary older than this is released once its job is done
struct Temps {
    const void *table=nullptr;int ids[kTemps];const void *jobs[kTemps];unsigned long long at[kTemps];size_t count=0;
    void reset(const void *t) {if(t!=table) {table=t;count=0;}}
    long find(int id) const {for(size_t i=0;i<count;++i)if(ids[i]==id)return static_cast<long>(i);return -1;}
    bool add(int id,const void *job,unsigned long long now) {
        if(count==kTemps || find(id)>=0)return false;
        ids[count]=id;jobs[count]=job;at[count++]=now;return true;
    }
    void erase(size_t i) {--count;ids[i]=ids[count];jobs[i]=jobs[count];at[i]=at[count];}
};
enum class Ask {Skip,Pin,Temp};
template<class Read,class Waiting,class Count,class Release,class Removed>
inline Ask prepare_prefetch(Pins &p,Temps &t,const void *table,int id,int refs,Memory &memory,unsigned long long now,
                            Read read,Waiting waiting,Count count_of,Release release,Removed removed) {
    t.reset(table);
    if(prepare_pin(p,table,id,refs,true,memory,now,read,waiting,count_of,release,removed))return Ask::Pin;
    if(!table || id<=0 || refs!=0 || p.has(id) || t.find(id)>=0 || t.count==kTemps)return Ask::Skip;
    return Ask::Temp;   // unloaded, not pinned: request it without keeping it
}
// After the army flag set the face (the original took its reference): release ours when the count shows both.
// Fewer than two references: keep ours (never take the flag's only reference away) and drop only the bookkeeping.
template<class Release>
inline unsigned consume_temp(Temps &t,int id,int refs,Release release) {
    const long i=t.find(id);if(i<0)return 0;
    t.erase(static_cast<size_t>(i));
    if(refs>=2) {release(id);return 1;}
    return 3;
}
// Unconsumed temporaries older than kTempAgeMs whose job finished: release (refs > 0) and forget.
template<class Waiting,class Count,class Release,class Done>
inline unsigned expire_temps(Temps &t,unsigned long long now,Waiting waiting,Count refs,Release release,Done done) {
    unsigned n=0;
    for(size_t i=0;i<t.count;) {
        const int id=t.ids[i];
        if(now-t.at[i]<kTempAgeMs || waiting(id,t.jobs[i])) {++i;continue;}
        t.erase(i);
        if(refs(id)>0) {release(id);++n;}
        done(id);
    }
    return n;
}
}
