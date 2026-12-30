// Where a duel is held (imjin1226-50). Pure: the map's terrain numbers in, a cell out. Used by native_duel_stage.inl, tools/map_mock/battle_ground.cpp and the tests.
// The original holds every duel at one place of the strategy map: cell (16,34), and its long shots six rows further down (16,40). On its own map that is a
// desert: sand, no hill and no water within seven cells. A map with another ground there held the duel at the bottom of the sea or inside a hill.
// gamecheck1227-4: the place must also be open to the camera. The first charge is filmed from 17 columns east of the riders, coming in; a mountain
// there hid them (the map of Europe). `shots` holds the original's own camera paths, and every place is judged by the lines from the eye to the riders.
#pragma once
#include <stdint.h>
#include <algorithm>
#include <cmath>
#include <vector>
namespace duel_stage {
constexpr unsigned Side=220,Cells=Side*Side,Column=16,Row=34,Rows=6,Home=Row*Side+Column;   // Rows = 5,000 of the map's length (46265 - 41265)
constexpr double ColumnStep=702.0,RowStep=810.5997779422346;                                  // terrain_render::center
constexpr int Edge=14,View=9;constexpr int Bad=1000000;
constexpr int Keep=60,Poor=250;   // the original map's own place costs 40; past Poor a map has no field for a duel (tools/map_mock/battle_ground.cpp stops there)
inline int distance(int ca,int ra,int cb,int rb) {   // an even column lies half a cell lower
    const auto cube=[](int c,int r,int &x,int &z) {x=c;z=r-(c+(c&1))/2;};
    int xa,za,xb,zb;cube(ca,ra,xa,za);cube(cb,rb,xb,zb);
    const int dx=xa-xb,dz=za-zb,dy=-dx-dz;return (std::max)({dx<0?-dx:dx,dy<0?-dy:dy,dz<0?-dz:dz});
}
// What a cell `d` cells from the ground the riders use costs. Bad = no duel here.
inline int cost(unsigned t,int d) {
    const bool water=t==12 || t==13 || t==14 || t==21 || t==24,place=t>=15 && t<=18;
    if(d<=2) {
        if(t==1 || t==3)return 0;
        if(t==2)return 1;                       // a road: troops walk there
        if(t==4 || t==5 || t==7)return 12;      // marsh, wood
        if(place)return d<2?Bad:12;
        if(t==8)return d<2?60:20;               // a low hill
        return Bad;
    }
    const int share=60/(d-1);
    if(t>=1 && t<=4)return 0;
    if(water)return share/3;
    if(place)return share/12;
    if(t==5 || t==7)return share/12;
    if(t==8)return share/6;
    if(t==9 || t==11)return share/2;
    if((t==22 || t==23) && d>=5)return share/12; // the mountains outside the map: the original's own place has them behind it
    return share;                                // high ground, crags, cliffs
}
// The cells around a place, the nearest first: [the column's parity].
struct Around {int dx,dy,d;};
inline std::vector<Around> make_around(int odd) {
    const int c=20+odd,r=20;std::vector<Around> v;
    for(int y=r-View-1;y<=r+static_cast<int>(Rows)+View+1;++y)for(int x=c-View;x<=c+View;++x) {
        int d=View+1;for(int k=0;k<=static_cast<int>(Rows);++k)d=(std::min)(d,distance(x,y,c,r+k));
        if(d<=View)v.push_back({x-c,y-r,d});
    }
    std::stable_sort(v.begin(),v.end(),[](const Around &a,const Around &b){return a.d<b.d;});
    return v;
}
inline const std::vector<Around> &around(int odd) {
    static const std::vector<Around> both[2]={make_around(0),make_around(1)};
    return both[odd&1];
}
template<class Terrain> int place_cost(unsigned cell,const Terrain &terrain,int stop=Bad) {
    const int c=static_cast<int>(cell%Side),r=static_cast<int>(cell/Side);
    if(c<Edge || c>=static_cast<int>(Side)-Edge || r<Edge || r+static_cast<int>(Rows)>=static_cast<int>(Side)-Edge)return Bad;
    int sum=0;
    for(const Around &a:around(c)) {
        sum+=cost(terrain(static_cast<unsigned>(r+a.dy)*Side+static_cast<unsigned>(c+a.dx)),a.d);if(sum>=stop)return Bad;
    }
    return sum;
}
// How uneven the ground under the riders is: 1 for each 10 past what the original's place has (699..920). height(cell) <= 0 = not known.
template<class Height> int slope_cost(unsigned cell,const Height &height) {
    float low=1e9f,high=0;
    for(const Around &a:around(static_cast<int>(cell%Side))) {
        if(a.d>1)break;                         // the nearest come first
        const float v=height(static_cast<unsigned>(static_cast<int>(cell/Side)+a.dy)*Side+cell%Side+static_cast<unsigned>(a.dx));
        if(v>0) {low=(std::min)(low,v);high=(std::max)(high,v);}
    }
    return high>low+250?static_cast<int>((high-low-250)/10):0;
}
// ---- what the camera sees (gamecheck1227-4)
constexpr double FirstX=37400.0,FirstZ=13704.6067555;                                         // cell (0,0); the original's place (16,34) is (48632, 41265)
constexpr double Far=5000.0;                                                                  // the first charge is held this far from the cell, the rest at it
inline double x_of(unsigned cell) {return FirstX+static_cast<double>(cell%Side)*ColumnStep;}
inline double z_of(unsigned cell) {return FirstZ+static_cast<double>(cell/Side)*RowStep-(cell%2?RowStep/2:0.0);}
inline int cell_at(double x,double z) {                                                       // the nearest cell, -1 outside the map
    const int c=static_cast<int>(std::floor((x-FirstX)/ColumnStep+0.5));if(c<0 || c>=static_cast<int>(Side))return -1;
    const int r=static_cast<int>(std::floor((z-FirstZ+(c%2?RowStep/2:0.0))/RowStep+0.5));return r<0 || r>=static_cast<int>(Side)?-1:r*static_cast<int>(Side)+c;
}
// One moment of the original's camera and one rider in it. base: the point the shot is held around (z from the cell); the eye's height counts from the
// ground there, the rider's (the middle of the body) from the ground under it. Read from the camera files CamMot_*_A00 (0002/RRPreview.rdb, G1A 2400,
// spline 0x66) with the turn of the shot table 1A40F60, and checked against a recorded duel (docs/DUEL_STAGE_GROUND.md section 6).
struct Shot {float base,eye_x,eye_y,eye_z,x,z,high;short need;};                              // need: how far the ground has to stay under the line
constexpr Shot shots[]={
    {5000,12059,318,0,-55,3000,120,25},{5000,12059,318,0,55,-3000,120,25},                    // first_nor_0: 0 s, the riders 6,000 apart
    {5000,11364,300,0,-55,2400,120,25},{5000,11364,300,0,55,-2400,120,25},                    //   0.5 s
    {5000,8385,258,0,-55,1800,120,25},{5000,8385,258,0,55,-1800,120,25},                      //   1.0 s
    {5000,5406,212,0,-55,1200,120,25},{5000,5406,212,0,55,-1200,120,25},                      //   1.5 s
    {5000,2427,180,0,-55,600,120,25},{5000,2427,180,0,55,-600,120,25},                        //   2.0 s
    {5000,814,176,0,-55,0,120,25},                                                            //   the lances meet
    {8175,221,94,-785,0,0,100,25},{8175,116,86,-491,0,0,100,25},                              // intro_move_left, the rider alone: 0 s, 2.7 s
    {1825,426,163,631,0,0,100,25},{1825,254,155,391,0,0,100,25},                              // intro_move_right
    {0,-144,33,-789,0,0,60,20},{0,-160,33,-789,-180,-400,40,20},                              // result_lose_die: the eye is 33 above the ground
    {0,-252,74,-768,-440,-340,60,20},                                                         // result_lose_nor
    {0,-138,315,761,0,0,120,25},{0,-138,315,1361,0,600,120,25},{0,-138,315,2001,0,1240,120,25},   // the winner rides off, the camera ahead of him
    {0,-699,225,490,0,0,120,25},{0,-249,231,-812,0,0,120,25},{0,-602,86,711,0,0,120,25},{0,-525,122,628,0,0,120,25},{0,-627,413,172,0,0,120,25},
    {0,-2,199,963,0,0,120,25},{0,576,662,-258,0,0,120,25},{0,-337,154,-897,0,0,120,25},{0,393,508,63,0,0,120,25}};   // attack_nor_1..6, ex_nor, ex_counter
constexpr double Step=130.0;                                                                  // the ground is asked this often along a line
inline double stands(unsigned t) {return t==5 || t==7?160.0:0.0;}                             // the wood's trees are not in the ground's height
// How much of the original's shots the ground hides: 40 to 100 for a line that is cut, up to 26 for one that is only close, 0 = all open. A cut line
// weighs more than a hill or water in the picture. ground(x,z) = the drawn height, terrain(cell) = its number.
template<class Terrain,class Ground> int view_cost(unsigned cell,const Terrain &terrain,const Ground &ground,int stop=Bad) {
    const double cx=x_of(cell),cz=z_of(cell);int sum=0;double held=-1,floor=0;
    for(const Shot &s:shots) {
        const double bz=cz+s.base;if(s.base!=held) {held=s.base;floor=ground(cx,bz);}
        const double ex=cx+s.eye_x,ez=bz+s.eye_z,ey=floor+s.eye_y,tx=cx+s.x,tz=bz+s.z,ty=ground(tx,tz)+s.high;
        const double dx=tx-ex,dz=tz-ez,far_away=std::sqrt(dx*dx+dz*dz);const int n=(std::max)(2,static_cast<int>(far_away/Step)+1);
        double least=1e9;
        for(int i=0;i<n;++i) {                                                                // the eye itself first; not the ground under the rider
            const double t=static_cast<double>(i)/n,x=ex+dx*t,z=ez+dz*t;const int h=cell_at(x,z);
            least=(std::min)(least,ey+(ty-ey)*t-ground(x,z)-(h<0?0.0:stands(terrain(static_cast<unsigned>(h)))));
            if(least<=-60.0)break;
        }
        if(least<0)sum+=40+static_cast<int>((std::min)(60.0,-least));else if(least<s.need)sum+=1+static_cast<int>(s.need-least);
        if(sum>=stop)return Bad;
    }
    return sum;
}
struct Place {unsigned cell=Home;int cost=Bad,view=Bad;};                                     // cost: the ground and the view together
// audit1226-8: a map without one field anywhere. What the riders stand on and ride over (both ends of the way are in `around`) counts most: land before
// water, low before high. Always less than Bad for a cell that is not at the edge, so any land of the map beats the bottom of the sea.
inline int poor_cost(unsigned t,int d) {
    if(d>2)return cost(t,d);
    const bool water=t==12 || t==13 || t==14 || t==21 || t==24;
    const int whole=t>=1 && t<=5?0:t==7?200:t==6 || t==8?500:t>=15 && t<=18?1000:water || !t || t>24?5000:t==9 || t==11?1500:2500;   // high ground 2500: the riders are inside it, but not under water
    return whole/(d+1);
}
template<class Terrain> int poor_place(unsigned cell,const Terrain &terrain,int stop) {
    const int c=static_cast<int>(cell%Side),r=static_cast<int>(cell/Side);
    if(c<Edge || c>=static_cast<int>(Side)-Edge || r<Edge || r+static_cast<int>(Rows)>=static_cast<int>(Side)-Edge)return Bad;
    int sum=0;
    for(const Around &a:around(c)) {sum+=poor_cost(terrain(static_cast<unsigned>(r+a.dy)*Side+static_cast<unsigned>(c+a.dx)),a.d);if(sum>=stop)return Bad;}
    return sum;
}
// The ground around a place, and east of it where the first charge is filmed from, as one number: changed = the place is chosen again
// (native_duel_stage.inl watch).
template<class Terrain> unsigned ground_sign(unsigned cell,const Terrain &terrain) {
    const int c=static_cast<int>(cell%Side),r=static_cast<int>(cell/Side);unsigned h=2166136261u;
    const auto one=[&](int x,int y) {
        h=(h^(x<0 || y<0 || x>=static_cast<int>(Side) || y>=static_cast<int>(Side)?255u:terrain(static_cast<unsigned>(y)*Side+static_cast<unsigned>(x))))*16777619u;
    };
    for(const Around &a:around(c))one(c+a.dx,r+a.dy);
    for(int y=2;y<=10;++y)for(int x=View+1;x<=18;++x)one(c+x,r+y);
    return h;
}
// The original's place while it serves, else the best place of the map: ground and view together, of two alike the one with the better ground, then the
// nearer one. No field at all: the least bad ground (audit1226-8); a map of water alone: the original's place. The search asks the ground along many
// lines, so the game does it in pieces: start, then step until done (native_duel_stage.inl). `choose` is the same in one go.
template<class Terrain,class Height,class Ground> struct Search {
    struct One {int cost,off;unsigned cell;};
    Terrain terrain;Height height;Ground ground;std::vector<One> list;size_t next=0;unsigned row=0;Place best;bool done=false,poor=false;unsigned asked=0;
    Search(Terrain t,Height h,Ground g):terrain(t),height(h),ground(g) {
        const int v=place_cost(Home,terrain);if(v>=Bad)return;
        best.cost=v+slope_cost(Home,height);if(best.cost>Keep) {best.cost=Bad;return;}
        best.view=view_cost(Home,terrain,ground);++asked;best.cost+=best.view;done=best.cost<=Keep;
    }
    static int away(unsigned h) {return distance(static_cast<int>(h%Side),static_cast<int>(h/Side),static_cast<int>(Column),static_cast<int>(Row));}
    static bool water(unsigned t) {return !t || t>24 || t==12 || t==13 || t==14 || t==21 || t==24;}
    void read_row() {   // one row of the map into the list; after the last one the list is put in order, or the search begins again without a field
        for(unsigned h=row*Side;h<(row+1)*Side;++h) {
            const unsigned t=terrain(h);if(h!=Home && (poor?water(t):t<1 || t>5))continue;
            int v=poor?poor_place(h,terrain,Bad):place_cost(h,terrain);if(v>=Bad)continue;
            if(!poor)v+=slope_cost(h,height);
            list.push_back({v,away(h),h});
        }
        if(++row<Side)return;
        if(list.empty() && !poor) {poor=true;row=0;return;}
        std::sort(list.begin(),list.end(),[](const One &a,const One &b){return a.cost!=b.cost?a.cost<b.cost:a.off!=b.off?a.off<b.off:a.cell<b.cell;});
    }
    // `n` pieces more, each a row of the map or one place's view. true = the search is over.
    bool step(unsigned n) {
        for(;!done && n;--n) {
            if(row<Side) {read_row();continue;}
            if(next>=list.size() || list[next].cost>=best.cost) {done=true;if(poor)best.cost=Bad;break;}   // no field: tools/map_mock/battle_ground.cpp says so
            const One &o=list[next++];const int v=view_cost(o.cell,terrain,ground,best.cost-o.cost);++asked;
            if(v<Bad && o.cost+v<best.cost) {best.cell=o.cell;best.view=v;best.cost=o.cost+v;}
        }
        return done;
    }
};
template<class Terrain,class Height,class Ground> Place choose(const Terrain &terrain,const Height &height,const Ground &ground) {
    Search<Terrain,Height,Ground> s(terrain,height,ground);while(!s.step(1000)){}
    return s.best;
}
// How far the original's coordinates move for that cell.
inline float shift_x(unsigned cell) {return static_cast<float>((static_cast<int>(cell%Side)-static_cast<int>(Column))*ColumnStep);}
inline float shift_z(unsigned cell) {
    const int c=static_cast<int>(cell%Side);
    return static_cast<float>((static_cast<int>(cell/Side)-static_cast<int>(Row))*RowStep-(c%2?RowStep/2:0.0));
}
}
