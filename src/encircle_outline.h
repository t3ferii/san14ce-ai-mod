#pragma once
// The border of a set of map cells as closed lines along the sides of the hexes, as the game draws its own (encircle1218-02: the thick area borders of the 포위점령 helper). Pure
// calculation, checked by tests/encircle_outline_fixture.cpp. Cells: 220 x 220, id = row * 220 + column, flat-top hexes; a column whose
// shift is 1 lies half a cell further down (+z). Grid units: x in half radii (3 a column), z in half cells (2 a row).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <unordered_map>
#include <vector>
namespace encircle_outline {
constexpr int kSide=220;
struct Pt {float x,z;int cell[3];};   // a corner in grid units (hex radius 2, half height 1 -> z scaled by the caller) and the cells that meet there (-1 none)
using Loop=std::vector<Pt>;
inline int shift(int col,bool even_down) {return ((col&1)==0)==even_down?1:0;}
// The cell across side k of cell c (k = 0 down, then counter-clockwise seen with z down: down-right, up-right, up, up-left, down-left).
inline int across(int c,int k,bool even_down) {
    const int col=c%kSide,row=c/kSide,s=shift(col,even_down);
    static const int dc[6]={0,1,1,0,-1,-1};
    int q=col+dc[k],r=row;
    switch(k) {case 0:r=row+1;break;case 3:r=row-1;break;case 1:case 5:r=row+s;break;default:r=row+s-1;}
    return q<0 || q>=kSide || r<0 || r>=kSide?-1:r*kSide+q;
}
// in(cell) = inside the area; drop(cell) = a cell that does not count as outside (mountain, sea): a hole ringed only by those is left out.
template<class In,class Drop> std::vector<Loop> loops(const std::vector<int> &cells,bool even_down,In in,Drop drop) {
    // corner k is the start of side k; the side ends at corner k + 1 (half radii, half cells)
    static const int cx[6]={-1,1,2,1,-1,-2},cz[6]={1,1,0,-1,-1,0};
    struct Edge {int64_t to;int cell,out;signed char side;bool used;};
    std::unordered_map<int64_t,Edge> from;from.reserve(cells.size());
    const auto key=[](int x,int z) {return static_cast<int64_t>(x+16)*4096+(z+16);};
    for(int c:cells)for(int k=0;k<6;++k) {
        const int q=across(c,k,even_down);
        if(q>=0 && in(q))continue;
        const int x=(c%kSide)*3,z=(c/kSide)*2+shift(c%kSide,even_down),n=(k+1)%6;
        from[key(x+cx[k],z+cz[k])]={key(x+cx[n],z+cz[n]),c,q,static_cast<signed char>(k),false};
    }
    std::vector<Loop> out;
    for(int c0:cells)for(int k0=0;k0<6;++k0) {   // in cell order, so the result does not depend on the hash order
        const int q0=across(c0,k0,even_down);
        if(q0>=0 && in(q0))continue;
        const int x0=(c0%kSide)*3,z0=(c0/kSide)*2+shift(c0%kSide,even_down);
        int64_t at=key(x0+cx[k0],z0+cz[k0]);
        auto it=from.find(at);
        if(it==from.end() || it->second.used)continue;
        Loop l;float area=0;bool real=false;
        while(it!=from.end() && !it->second.used) {
            Edge &e=it->second;e.used=true;
            const int x=(e.cell%kSide)*3,z=(e.cell/kSide)*2+shift(e.cell%kSide,even_down),n=(e.side+1)%6;
            l.push_back({static_cast<float>(x+cx[e.side]),static_cast<float>(z+cz[e.side]),{e.cell,e.out,across(e.cell,(e.side+5)%6,even_down)}});
            real|=e.out<0 || !drop(e.out);
            area+=static_cast<float>((x+cx[e.side])*(z+cz[n])-(x+cx[n])*(z+cz[e.side]));
            it=from.find(e.to);
        }
        if(l.size()<3 || (area>0 && !real))continue;   // area > 0 = a hole (the outer border runs the other way round)
        out.push_back(std::move(l));
    }
    return out;
}
}
