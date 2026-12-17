#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <stdint.h>
#include <stdio.h>
#include "stat_growth.h"
static unsigned checks;
static bool check(bool value) {++checks;return value;}
int main() {
    using namespace statgrowth;
    // a small table: rows 99 / 100 = 9800 / 10000, so the carried-on step is 200 (매력 400)
    for(unsigned k=0;k<5;++k)if(!check(threshold(100,9800,10000,k)==10000))return 1;
    if(!check(threshold(101,9800,10000,0)==10200) || !check(threshold(101,9800,10000,kCharm)==10400) ||
       !check(threshold(200,9800,10000,3)==30000) || !check(threshold(200,9800,10000,kCharm)==50000) ||
       !check(advance(100,10199,9800,10000,0)==100) || !check(advance(100,10200,9800,10000,0)==101) ||
       !check(advance(100,10399,9800,10000,kCharm)==100) || !check(advance(100,10400,9800,10000,kCharm)==101) ||
       !check(advance(100,30000,9800,10000,0)==200) || !check(advance(199,29999,9800,10000,0)==199) ||
       !check(advance(200,UINT32_MAX,9800,10000,0)==200) || !check(advance(100,50000,9800,10000,kCharm)==200) ||
       !check(threshold(200,0,UINT32_MAX,0)>UINT32_MAX) ||
       // 2026-11-18 v1.9 safety: unusable rows stop growth at 100, and a need past 32 bits stops it where it overflows
       !check(advance(100,UINT32_MAX,0,10000,0)==100) || !check(advance(100,UINT32_MAX,10000,10000,0)==100) ||
       !check(advance(100,UINT32_MAX,9000,0xF0000000u,0)==100) || !check(advance(100,UINT32_MAX,1000,20000000,0)==100) ||
       !check(advance(100,UINT32_MAX,0xEF000000u,0xEF900000u,0)==129))return 1;
    // s66 (2026-12-16, user 「매력만 조금 성장치를 높여주고 나머진 원작의 최고 경험치를 그대로 이어서 200까지」) with the original's own last steps:
    // 39,701 carried on for the first four, 매력 10,199 doubled. Rows 99/100 are taken as 100 = 1,650,000 / 620,000 with those steps.
    const unsigned t100[5]={1650000,1650000,1650000,1650000,620000},step[5]={39701,39701,39701,39701,10199};
    for(unsigned k=0;k<5;++k) {
        const unsigned a=t100[k]-step[k],b=t100[k],each=k==kCharm?20398u:39701u;
        for(unsigned level=101;level<=200;++level)
            if(!check(threshold(level,a,b,k)-threshold(level-1,a,b,k)==each) || !check(threshold(level,a,b,k)<=UINT32_MAX))return 1;
        // an officer above 100 whose total is below his level's floor (scenario value: 0; old lower need) goes on from that floor
        const unsigned levels[5]={100,101,120,199,200};
        for(unsigned level:levels) {
            const unsigned at=static_cast<unsigned>(threshold(level,a,b,k));
            if(!check(floor_of(level,0,a,b,k)==at) || !check(floor_of(level,at+7,a,b,k)==at+7) || !check(advance(level,at,a,b,k)==level))return 1;
            if(level<200 && (!check(advance(level,at+each-1,a,b,k)==level) || !check(advance(level,at+each,a,b,k)==level+1)))return 1;
        }
        if(!check(floor_of(99,5,a,b,k)==5) || !check(floor_of(120,5,0,b,k)==5) || !check(floor_of(120,5,b,b,k)==5))return 1;
        const unsigned at=static_cast<unsigned>(threshold(120,a,b,k));
        if(!check(percent(120,at,a,b,k)==0) || !check(percent(120,at+each/2,a,b,k)>=49) || !check(percent(120,at+each/2,a,b,k)<=50) ||
           !check(percent(120,at+each-1,a,b,k)==99) || !check(percent(120,0,a,b,k)==0) || !check(percent(120,at+9*each,a,b,k)==99) ||
           !check(percent(99,at,a,b,k)==-1) || !check(percent(200,at,a,b,k)==-1) || !check(percent(120,at,0,b,k)==-1))return 1;
    }
    printf("{\"status\":\"modpack_fixture_passed\",\"checks\":%u,\"gameplay_verified\":false}\n",checks);
    return 0;
}
