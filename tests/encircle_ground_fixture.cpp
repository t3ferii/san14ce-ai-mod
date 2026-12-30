// encircle_ground.h (mock check, not in-game): the cells painted, colours, width, and that nothing of ours stays and nothing of the game's goes.
#include "../src/encircle_ground.h"
#include <algorithm>
#include <cstdio>
#include <map>
using namespace encircle_ground;
static int failed;
#define CHECK(x) do{if(!(x)){std::printf("FAILED %d: %s\n",__LINE__,#x);++failed;}}while(0)
struct Mock {
    std::vector<int> list[2];unsigned fill[2]={0,0},lines[2]={0,0};float w=0;bool room=true,bit=false;int puts=0;
    bool holds(int i,unsigned f) {return !list[i].empty() && fill[i]==f;}
    bool put(int i,const std::vector<int> &c,unsigned f) {if(!room)return false;list[i]=c;fill[i]=f;bit=false;++puts;return true;}
    void clear(int i) {list[i].clear();fill[i]=0;bit=false;}
    void line(int i,unsigned c) {lines[i]=c;}
    void lines_on() {bit=true;}
    void width(float x) {w=x;}
    bool empty() const {return list[0].empty() && list[1].empty() && !fill[0] && !fill[1] && !lines[0] && !lines[1] && w==0;}
};
int main() {
    CHECK(colour(0x00FFFFFF,0x60)==0x60FFFFFFu);CHECK(colour(0,0xFF)==0xFF000000u);
    const unsigned orange=colour(0x00208CFF,0xFF);   // RGB(255,140,32): red in the lowest byte
    CHECK((orange&255)==255 && (orange>>8&255)==68 && (orange>>16&255)==2 && orange>>24==255);
    CHECK(width(-1)==120 && width(0)==120 && width(2)==200 && width(2.5f)==240 && width(6)==2400 && width(9)==2400 && width(std::nanf(""))==120);
    for(bool down:{true,false}) {
        const int side=encircle_outline::kSide;std::vector<uint16_t> region(static_cast<size_t>(side*side),1);
        const auto box=[&](int r0,int r1,int c0,int c1,int v) {for(int r=r0;r<r1;++r)for(int c=c0;c<c1;++c)region[static_cast<size_t>(r*side+c)]=static_cast<uint16_t>(v);};
        box(50,70,50,70,2);box(50,70,70,90,3);
        box(55,57,55,57,0);        // a mountain inside 2
        box(60,62,80,82,0);        // one inside 3
        box(64,66,69,71,0);        // one between 2 and 3
        box(48,52,75,77,0);        // one at the edge, open to region 1
        box(0,3,0,220,0);          // the rim of the map
        std::vector<int> out[2];
        cells(region,down,[](int r) {return r==2?1:r==3?2:0;},out);
        const auto has=[&](int i,int r,int c) {return std::binary_search(out[i].begin(),out[i].end(),r*side+c);};
        CHECK(std::is_sorted(out[0].begin(),out[0].end()) && std::is_sorted(out[1].begin(),out[1].end()));
        CHECK(has(0,55,55) && has(1,61,81) && has(0,64,69) && has(0,65,70));
        CHECK(!has(0,50,75) && !has(1,50,75) && !has(0,0,0) && !has(1,0,0) && !has(0,49,60));
        CHECK(out[0].size()==400+2 && out[1].size()==400-2-4);   // the shared mountain (2 x 2) goes to the land gained; 2 x 2 of 3 is open mountain
        std::vector<int> none[2];cells(region,down,[](int) {return 0;},none);CHECK(none[0].empty() && none[1].empty());
    }
    Plan a;a.cells[0]={1,2};a.cells[1]={3};a.fill[0]=10;a.fill[1]=11;a.line[0]=20;a.line[1]=21;a.version=1;
    Plan b=a;b.version=2;b.cells[1].clear();
    const int map=0,other=0;Mock g;Painter p;
    p.before(g,&map,nullptr);p.after(g,3);CHECK(g.empty() && !g.bit);                                    // closed: nothing touched
    p.before(g,&map,&a);p.after(g,3);CHECK(g.list[0].size()==2 && g.lines[1]==21 && g.bit && g.w==280 && g.puts==2);
    for(int i=0;i<5;++i) {p.before(g,&map,&a);p.after(g,3);}CHECK(g.puts==2);                            // painted once
    p.before(g,&map,&b);p.after(g,3);CHECK(g.list[1].empty() && g.lines[1]==0 && g.list[0].size()==2);   // another line chosen
    p.before(g,&map,nullptr);p.after(g,3);CHECK(g.empty() && !p.any() && !g.bit);
    p.before(g,&map,&a);g.list[0]={7,8,9};g.fill[0]=99;                                                  // an order screen fills list 0 before we notice
    p.before(g,&map,nullptr);p.after(g,3);
    CHECK(g.list[0].size()==3 && g.fill[0]==99 && g.lines[0]==0 && g.list[1].empty() && g.lines[1]==0 && g.w==0 && !g.bit);
    g=Mock{};p=Painter{};p.before(g,&map,&a);const int once=g.puts;g=Mock{};p.before(g,&map,&a);p.after(g,3);   // a loaded save empties the map: painted again
    CHECK(once==2 && g.puts==2 && g.lines[0]==20 && g.bit);
    Mock fresh;p.before(fresh,&other,nullptr);CHECK(fresh.empty() && !p.any());                          // another map object: ours is gone with the old one
    g=Mock{};p=Painter{};g.room=false;p.before(g,&map,&a);p.after(g,3);CHECK(g.empty() && !g.bit && !p.any());   // no room in the game's list store
    std::printf("{\"ok\":%s}\n",failed?"false":"true");return failed?1:0;
}
