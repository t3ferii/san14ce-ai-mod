#pragma once
// [battle_rules] adjacency_ramp (user 2026-12-26 「지역버프 충전을 지역마다 계산해서 넣고 빼야할거같아」, 「그럼 병렬로하고 30일로 바꾸자」).
// Pure: no game access. Every army keeps one charge per region (its own region and the up to eight neighbours the original adds up). A region
// goes from 0 to 100 percent in `days` game days, all regions at the same time, and never above the region's occupation now. A region that is
// no longer in the original's list is dropped at once; a new one starts at 0.
#include <array>
#include <vector>
#include <stdint.h>
#include <string.h>
namespace adjacency_ramp {
constexpr unsigned MaxRegions=9,MaxPeople=6000,MaxRegionId=500;
constexpr unsigned Unit=120;   // units of one percent: 100 percent / 10, 20, 30, 40 days are all whole numbers (1200, 600, 400, 300 a day)
struct List {unsigned count=0;uint16_t region[MaxRegions]={};uint16_t percent[MaxRegions]={};};
struct Record {uint8_t present=0,count=0;uint16_t region[MaxRegions]={};uint16_t charge[MaxRegions]={};};
using Table=std::array<Record,MaxPeople+1>;
using Binding=std::array<uint8_t,32>;
// The key's number: 1 = 30 days (default), 2 = 20, 3 = 10, 4 = 40. 0 = off.
constexpr unsigned days_of(unsigned choice) {return choice==2?20u:choice==3?10u:choice==4?40u:30u;}
constexpr unsigned per_day(unsigned choice) {return 100u*Unit/days_of(choice);}
inline unsigned full(unsigned percent) {return (percent>100u?100u:percent)*Unit;}
inline unsigned find(const Record &r,unsigned region) {for(unsigned i=0;i<r.count;++i)if(r.region[i]==region)return i;return MaxRegions;}
// The day an army that is first seen on `day` left its city: the first day of that 순 (game days count from 0 on the first day of a month's
// first 순), or the last step's day when that step, later in the same 순, did not have it yet.
inline int turn_start(int day,int last_step) {const int start=day-day%10;return last_step>start && last_step<=day?last_step:start;}
// One step of an army to the list it has now, `gained` units after the last step (for an army not known: since it left). all = everything at once.
inline void step(Record &r,const List &now,unsigned gained,bool all) {
    Record next;next.present=1;
    const bool fresh=!r.present;
    for(unsigned i=0;i<now.count && i<MaxRegions;++i) {
        const unsigned cap=full(now.percent[i]);unsigned c=0;
        if(fresh) {c=all||gained>cap?cap:gained;}
        else {const unsigned at=find(r,now.region[i]);if(at<MaxRegions) {c=r.charge[at]+gained;if(c>cap)c=cap;}}
        next.region[i]=now.region[i];next.charge[i]=static_cast<uint16_t>(c);next.count=static_cast<uint8_t>(i+1);
    }
    r=next;
}
// The original's score for this list, lowered to what the army has charged. The original's own sum stays the upper limit.
inline int score(const Record *r,const List &now,int native) {
    if(native<=0)return native;
    unsigned total=0,got=0;
    for(unsigned i=0;i<now.count && i<MaxRegions;++i) {
        const unsigned cap=full(now.percent[i]);total+=cap;
        if(!r || !r->present)continue;
        const unsigned at=find(*r,now.region[i]);
        if(at<MaxRegions)got+=r->charge[at]<cap?r->charge[at]:cap;
    }
    if(!total)return native;   // the original counted regions this list does not have: leave it alone
    return static_cast<int>(static_cast<int64_t>(native)*got/total);
}
// "ADJR" 1 0 0 0 | binding 32 | last day i32 | count u32 | count x {person u16, regions u8, 0, 9 x {region u16, charge u16}}
constexpr unsigned Head=48,Row=4+MaxRegions*4;
inline void put(uint8_t *p,uint32_t v,unsigned n) {for(unsigned i=0;i<n;++i)p[i]=static_cast<uint8_t>(v>>(8*i));}
inline uint32_t get(const uint8_t *p,unsigned n) {uint32_t v=0;for(unsigned i=0;i<n;++i)v|=static_cast<uint32_t>(p[i])<<(8*i);return v;}
inline std::vector<uint8_t> encode(const Table &t,int day,const Binding &binding) {
    unsigned n=0;for(const Record &r:t)n+=r.present?1u:0u;
    std::vector<uint8_t> out(Head+n*Row);
    memcpy(out.data(),"ADJR\1\0\0\0",8);memcpy(out.data()+8,binding.data(),32);put(out.data()+40,static_cast<uint32_t>(day),4);put(out.data()+44,n,4);
    uint8_t *at=out.data()+Head;
    for(unsigned id=0;id<t.size();++id)if(t[id].present) {
        put(at,id,2);at[2]=t[id].count;
        for(unsigned i=0;i<t[id].count;++i) {put(at+4+i*4,t[id].region[i],2);put(at+6+i*4,t[id].charge[i],2);}
        at+=Row;
    }
    return out;
}
inline bool decode(const uint8_t *b,size_t size,const Binding &binding,Table &out,int &day) {   // out untouched on failure
    if(!b || size<Head || memcmp(b,"ADJR\1\0\0\0",8) || memcmp(b+8,binding.data(),32))return false;
    const uint32_t n=get(b+44,4);
    if(n>MaxPeople || size!=Head+static_cast<size_t>(n)*Row)return false;
    std::vector<Record> rows(MaxPeople+1);
    for(uint32_t k=0;k<n;++k) {
        const uint8_t *at=b+Head+k*Row;const unsigned id=get(at,2);
        if(!id || id>MaxPeople || at[2]>MaxRegions || at[3] || rows[id].present)return false;
        Record &r=rows[id];r.present=1;r.count=at[2];
        for(unsigned i=0;i<r.count;++i) {
            r.region[i]=static_cast<uint16_t>(get(at+4+i*4,2));r.charge[i]=static_cast<uint16_t>(get(at+6+i*4,2));
            if(!r.region[i] || r.region[i]>MaxRegionId || r.charge[i]>100u*Unit)return false;
        }
    }
    for(unsigned i=0;i<=MaxPeople;++i)out[i]=rows[i];
    day=static_cast<int>(get(b+40,4));return true;
}
}
