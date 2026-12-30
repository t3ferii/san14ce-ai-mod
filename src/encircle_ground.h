#pragma once
// The 포위점령 helper's areas painted by the game itself (uiview1226-13, user 2026-12-26 「그리는방식만 원작식대로하고 색은 지금방식 유지」): the map's
// cell layer 3 has two cell lists with a colour each (18D2F0), as the game's own unit order screens use it; list 0 = the land gained, list 1 = the
// regions to take. Pure: what to paint, the colours, the width and when to paint or take back; the game calls are in native_encircle.inl
// (struct Game). Checked by tests/encircle_ground_fixture.cpp.
#include <cmath>
#include <cstdint>
#include <vector>
#include "encircle_outline.h"
namespace encircle_ground {
constexpr unsigned kFill=0x60,kLine=0xFF;   // the inside: the strength of the game's own unit order screen (7C8050: 60808080)
struct Plan {std::vector<int> cells[2];unsigned fill[2]={0,0},line[2]={0,0};unsigned version=0;};
// 0xAABBGGRR from a colour of the screen (0x00BBGGRR), with the game's own gamma table for force land (3333B0: (v / 255) ^ 2.2 * 255, cut off).
inline unsigned colour(unsigned bgr,unsigned alpha) {
    unsigned out=alpha<<24;
    for(int k=0;k<24;k+=8)out|=static_cast<unsigned>(std::pow(static_cast<float>(bgr>>k&255)/255.0f,2.2f)*255.0f)<<k;
    return out;
}
// The game's line width of 세력 테두리 (map mode 1, 1A4C500.. of 18DC40), mixed between the camera's zoom steps 0..6 as the game does.
inline float width(float step) {
    static const float at[7]={120,120,200,280,320,1600,2400};
    if(!(step>0))return at[0];
    if(step>=6)return at[6];
    const int n=static_cast<int>(step);const float part=step-static_cast<float>(n);return at[n]*(1-part)+at[n+1]*part;
}
// region: of every cell (0 = mountain, water), kind(region) = 0 not painted, 1 land gained, 2 to take. Cells in rising order (the game sorts its list by
// insertion). A patch of region 0 closed in by painted cells is painted too, so no border runs around a mountain inside the area.
template<class Kind> void cells(const std::vector<uint16_t> &region,bool even_down,Kind kind,std::vector<int> (&out)[2]) {
    const int n=static_cast<int>(region.size());std::vector<unsigned char> as(region.size(),0),seen(region.size(),0);
    for(int c=0;c<n;++c)if(region[static_cast<size_t>(c)])as[static_cast<size_t>(c)]=static_cast<unsigned char>(kind(region[static_cast<size_t>(c)]));
    std::vector<int> patch;
    for(int c0=0;c0<n;++c0) {
        if(region[static_cast<size_t>(c0)] || seen[static_cast<size_t>(c0)])continue;
        patch.assign(1,c0);seen[static_cast<size_t>(c0)]=1;bool closed=true,gain=false;
        for(size_t i=0;i<patch.size();++i)for(int k=0;k<6;++k) {
            const int q=encircle_outline::across(patch[i],k,even_down);
            if(q<0 || q>=n) {closed=false;continue;}
            const size_t s=static_cast<size_t>(q);
            if(region[s]) {closed=closed && as[s]!=0;gain=gain || as[s]==1;}
            else if(!seen[s]) {seen[s]=1;patch.push_back(q);}
        }
        if(closed)for(int c:patch)as[static_cast<size_t>(c)]=gain?1:2;
    }
    for(auto &o:out)o.clear();
    for(int c=0;c<n;++c)if(as[static_cast<size_t>(c)])out[as[static_cast<size_t>(c)]-1].push_back(c);
}
// Once a frame around the game's own step 18D9A0. Game: holds(i, fill) = list i still has the cells and the colour put there; put(i, cells, fill)
// (false = no room); clear(i); line(i, colour); lines_on() = the line bit of layer 3, which the game never sets; width(w).
// The game's unit order screens use the same two lists: what is no longer ours is left to them.
struct Painter {
    const void *map=nullptr;bool on[2]={false,false};unsigned fill[2]={0,0},version=0;
    bool any() const {return on[0] || on[1];}
    template<class Game> void off(Game &g,int i) {g.line(i,0);on[i]=false;}
    template<class Game> void before(Game &g,const void *m,const Plan *p) {   // p == nullptr: nothing of ours may stay
        if(m!=map) {map=m;on[0]=on[1]=false;version=0;}
        const bool was=any();
        for(int i=0;i<2;++i)if(on[i] && !g.holds(i,fill[i])) {off(g,i);version=0;}   // an order screen took it, or a new game emptied it
        if(!p)for(int i=0;i<2;++i)if(on[i]) {g.clear(i);off(g,i);}
        if(!p)version=0;
        else if(version!=p->version) {
            version=p->version;
            for(int i=0;i<2;++i) {
                const bool fits=!p->cells[i].empty() && g.put(i,p->cells[i],p->fill[i]);
                if(fits) {g.line(i,p->line[i]);fill[i]=p->fill[i];on[i]=true;}
                else if(on[i]) {g.clear(i);off(g,i);}
            }
        }
        if(was && !any())g.width(0);   // as the game leaves it
    }
    template<class Game> void after(Game &g,float step) {if(any()) {g.lines_on();g.width(encircle_ground::width(step));}}
};
}
