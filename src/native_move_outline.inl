#pragma once
// move1229-1 (user 2026-12-29 「원작의 이동을 바꾸면 안되지. 표시를 실제에 맞춰야지」): the white outline of a turn counted as the army walks.
// [officer_ui] move_estimate. The original B7D0(work), on CalculateHexMoveCostThread, spreads terrain costs with the formation of the cell
// ENTERED; the daily move 2DB9A0 earns 26AB00 with the formation of the cell the army STANDS on (22CAD0). At a shore the two part: with a
// land formation of 96 and a ship of 10.7 the first cell ashore is walked at 10.7, and the outline said 420 cells where the army reaches
// about 106. This entry spreads the walk of move_days_core.inl instead (the one 「이동 N일」 uses): 120 ticks, the same points, the leftover
// points of the army included. Which cells may be entered is the original's own list of questions about a cell, in its order. The army's
// real movement is untouched. Off or no army = the original B7D0 (whose two mobility calls the combat module or its stand-in answer).
// work: +0 busy, +4 one number a cell (-1 = not reached; F400, the only reader, asks nothing else), +2F448 army, +2F450 start cell,
// +2F4C8 stop asked by BED0, which waits for this thread. Only this thread writes the numbers.
#include "move_days_core.inl"
namespace move_outline {
using Flood=void(__fastcall *)(Obj);
static Flood gate;
static constexpr unsigned kCells=48400,kTicks=120;   // ten days of twelve
static constexpr unsigned kArmy=4*0xBD12,kStart=4*0xBD14,kStop=4*0xBD32;   // the work counts its members in ints
static bool alive(Obj p) {return p && fn<int(__fastcall *)(Obj)>(GA(GA_331780))(p)!=0;}
// B7D0's questions about a cell it is about to enter. 0 = no. The rapids (terrain 18h) are asked of 2C89F0, which knows the troop.
static int entry_cost(Obj copy,unsigned cell,int own) {
    Obj tile=table(0xE270,cell,48399);if(!alive(tile))return 0;
    Obj kind=fn<Obj(__fastcall *)(Obj)>(GA(GA_233310))(tile);if(!alive(kind) || !word(kind,0x2A))return 0;
    if(tile[0x10]==0x18 && !fn<int(__fastcall *)(unsigned,int,Obj,int)>(GA(GA_2C89F0))(cell,0,copy,0))return 0;
    const int other=fn<int(__fastcall *)(Obj)>(GA(GA_232F60))(tile);
    if(other>=1 && other<=500 && other!=own)return 0;   // another army stands there
    if(kind[0x42]==8)return 0;
    Obj base=fn<Obj(__fastcall *)(Obj)>(GA(GA_2315A0))(tile);
    if(alive(base)) {Obj type=fn<Obj(__fastcall *)(Obj)>(GA(GA_EDF0))(base);if(alive(type) && type[0x2C]>1 && type[0x2C]<4)return 0;}
    const int cost=fn<int(__fastcall *)(Obj)>(GA(GA_2304F0))(tile);
    return cost>0 && cost<=1000?cost:0;
}
// Which leftover points (bit 0 to 1000) the walks that enter one cell at one tick have.
struct Points {
    unsigned long long w[16];
    // Bits lo to hi-1 of `from` go d places up; a bit past `top` (the cap of 1000 less the price) stops there. True = there were some.
    bool take(const Points &from,int lo,int hi,int d,int top) {
        if(lo<0)lo=0;
        if(hi>1001)hi=1001;
        if(lo>=hi)return false;
        if(top-d<hi-1) {   // the capped ones first
            const int over=(std::max)(lo,top-d);bool any=false;
            for(int b=over;b<hi && !any;++b)any=(from.w[b>>6]>>(b&63)&1)!=0;
            if(any)w[top>>6]|=1ull<<(top&63);
            const bool rest=over>lo && take(from,lo,over,d,1000);
            return any || rest;
        }
        bool any=false;
        for(int i=lo>>6;i<=(hi-1)>>6;++i) {
            unsigned long long v=from.w[i];
            if(i==lo>>6)v&=~0ull<<(lo&63);
            if(i==(hi-1)>>6 && (hi&63))v&=(1ull<<(hi&63))-1;
            if(!v)continue;
            any=true;
            const int to=i*64+d,q=to>>6,r=to&63;   // arithmetic shift: floor
            if(q>=0 && q<16)w[q]|=v<<r;
            if(r && q+1>=0 && q+1<16)w[q+1]|=v>>(64-r);
        }
        return any;
    }
};
// false = nothing was counted and nothing written.
static bool spread(Obj work) {
    Obj army=pointer(work,kArmy);const unsigned start=dword(work,kStart);
    if(start>=kCells || !alive(army))return false;
    alignas(16) unsigned char copy[0x400];
    move_days::State s;move_days::begin(copy,army,start,s);
    const int own=fn<int(__fastcall *)(Obj)>(GA(GA_22F4A0))(army);
    auto points=[&](unsigned cell) {*reinterpret_cast<unsigned short *>(copy+0x2A)=static_cast<unsigned short>(cell);
        return fn<int(__fastcall *)(Obj)>(GA(GA_26AB00))(copy);};
    volatile LONG &busy=*reinterpret_cast<volatile LONG *>(work);
    volatile LONG &stop=*reinterpret_cast<volatile LONG *>(work+kStop);
    InterlockedExchange(&busy,1);
#ifndef NO_RUNTIME_LOG
    LARGE_INTEGER t0;QueryPerformanceCounter(&t0);
#endif
    {
        unsigned *out=reinterpret_cast<unsigned *>(work+4);
        memset(out,0xFF,kCells*4);out[start]=0;
        std::vector<int> cost(kCells,-1),earn(kCells,-1);
        // Every walk is kept, by the tick it enters a cell and the points it has left. No walk is given up for another: more points are not
        // always better (50 enters a cell of 150 one tick on with 0 left, 49 two ticks on with 99, and aboard the slow ship the 99 are worth more).
        // All walks that enter a cell at one tick move on together (Points), so a mobility of 200 is counted too.
        struct Row {unsigned set[kTicks+1];};   // pool index + 1 of the walks that enter the cell at each tick
        std::vector<int> row_of(kCells,-1);std::vector<Row> rows;
        std::vector<Points> pool;std::vector<unsigned> spare,open[kTicks+1];
        auto walks_at=[&](unsigned cell,unsigned tick) -> unsigned {
            if(row_of[cell]<0) {row_of[cell]=static_cast<int>(rows.size());rows.push_back(Row{});}
            unsigned &set=rows[static_cast<size_t>(row_of[cell])].set[tick];
            if(!set) {
                if(spare.empty()) {pool.push_back(Points{});set=static_cast<unsigned>(pool.size());}
                else {set=spare.back();spare.pop_back();pool[set-1]=Points{};}
                open[tick].push_back(cell);
            }
            return set-1;
        };
        pool[walks_at(start,0)].w[s.acc>>6]|=1ull<<(s.acc&63);
        for(unsigned tick=0;tick<=kTicks && !stop;++tick) {
            for(size_t k=0;k<open[tick].size() && !stop;++k) {
                const unsigned cell=open[tick][k],mine=walks_at(cell,tick);
                const Points now=pool[mine];
                spare.push_back(mine+1);
                if(out[cell]>tick)out[cell]=tick;
                if(tick==kTicks)continue;
                if(earn[cell]<0)earn[cell]=(std::min)(1000,(std::max)(0,points(cell)));
                const int gain=earn[cell];
                unsigned near_by[6]={};
                const int n=fn<int(__fastcall *)(unsigned *,int,unsigned)>(GA(GA_2B6C20))(near_by,static_cast<int>(cell),1);
                for(int i=0;i<n && i<6;++i) {
                    const unsigned next=near_by[i];if(next>=kCells)continue;
                    if(cost[next]<0)cost[next]=entry_cost(copy,next,own);
                    const int price=cost[next];if(!price)continue;
                    // 2DB9A0, as move_days::walk: a tick earns only while the points are short of the price, then enters when they reach it.
                    // Points of price - j*gain to price - (j-1)*gain - 1 earn j times and enter j ticks on; points of the price and more enter at the next.
                    Points in{};
                    if(in.take(now,price,1001,-price,1000)) {Points &to=pool[walks_at(next,tick+1)];for(int q=0;q<16;++q)to.w[q]|=in.w[q];}
                    for(int j=1,hi=price;gain && hi>0 && tick+static_cast<unsigned>(j)<=kTicks;++j,hi-=gain) {
                        in=Points{};
                        if(!in.take(now,hi-gain,hi,j*gain-price,1000-price))continue;
                        Points &to=pool[walks_at(next,tick+static_cast<unsigned>(j))];for(int q=0;q<16;++q)to.w[q]|=in.w[q];
                    }
                }
            }
            std::vector<unsigned>().swap(open[tick]);
        }
        InterlockedExchange(&stop,0);
#ifndef NO_RUNTIME_LOG
        {   // the first 80: cells reached | of them on water << 16, points a tick where it stands | 0.1 ms it took << 10, start cell
            static volatile LONG logged;unsigned reached=0,wet=0;LARGE_INTEGER t1,freq;QueryPerformanceCounter(&t1);QueryPerformanceFrequency(&freq);
            if(InterlockedIncrement(&logged)<=80) {
                for(unsigned c=0;c<kCells;++c)if(out[c]!=~0u) {++reached;Obj t=table(0xE270,c,48399);Obj k=t?fn<Obj(__fastcall *)(Obj)>(GA(GA_233310))(t):nullptr;if(k && k[0x2C]&2)++wet;}
                log_event("move_outline",reached|wet<<16,static_cast<unsigned>((std::max)(0,earn[start]))|static_cast<unsigned>((t1.QuadPart-t0.QuadPart)*10000/freq.QuadPart)<<10,start);
            }
        }
#endif
    }
    InterlockedExchange(&busy,0);
    move_days::end(copy);
    return true;
}
static void __fastcall flood(Obj work) { COST_SCOPE("move_outline::flood");
    if(!mod_features.move_estimate || !work || !spread(work))gate(work);
}
static CodeLink link;
static bool install() {   // the row of 경로 표시 and 이동 예상: the switch is asked at each outline, so the mod window turns it on and off in the game
    if(!sortie_days_wanted())return false;
    const unsigned rva=GA(GA_B7D0);
    static const unsigned char entry[6]={0x48,0x8B,0xC4,0x57,0x41,0x54};   // MOV RAX,RSP / PUSH RDI / PUSH R12
    const bool known=GA(GA_331780) && GA(GA_233310) && GA(GA_2C89F0) && GA(GA_232F60) && GA(GA_2315A0) && GA(GA_EDF0) && GA(GA_2304F0) &&
        GA(GA_22F4A0) && GA(GA_26AB00) && GA(GA_2B6C20) && GA(GA_9580) && GA(GA_2B7450) && GA(GA_223560);
    if(!rva || !known || memcmp(image+rva,entry,sizeof(entry))!=0) {log_event("move_outline_skip",rva,known?1u:0u,0);return false;}
    if(const unsigned why=sortie_days::entry_link(link,sortie_days::Entry::Outline,entry,sizeof(entry),reinterpret_cast<void *>(&flood),reinterpret_cast<void **>(&gate))) {
        log_event("move_outline_skip",rva,why,0);return false;}
    const bool in=publish_link(link);   // outside log_event
    log_event(in?"move_outline_installed":"move_outline_skip",rva,in?0u:5u,0);
    return in;
}
}
