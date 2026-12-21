// encircle_outline.h (mock check, not in-game): closed loops, points inside the area's cells, holes of mountain dropped, others kept.
#include "../src/encircle_outline.h"
#include <cstdio>
#include <random>
#include <set>
using namespace encircle_outline;
static int failed;
#define CHECK(x) do{if(!(x)){std::printf("FAILED %d: %s\n",__LINE__,#x);++failed;}}while(0)
int main() {
    for(bool down:{true,false}) {
        for(int c:{0,221,48399,24310,24311})for(int k=0;k<6;++k) {const int q=across(c,k,down);if(q>=0)CHECK(across(q,(k+3)%6,down)==c);}
        std::set<int> area;const int mid=110*kSide+110;
        const auto in=[&](int c) {return area.count(c)!=0;};
        const auto list=[&] {return std::vector<int>(area.begin(),area.end());};
        area={mid};
        auto l=loops(list(),down,in,[](int) {return false;});
        CHECK(l.size()==1 && l[0].size()==6);
        for(int r=100;r<120;++r)for(int q=100;q<120;++q)area.insert(r*kSide+q);
        area.erase(mid);
        CHECK(loops(list(),down,in,[](int) {return false;}).size()==2);
        l=loops(list(),down,in,[](int) {return true;});   // the outer border stays even along mountains
        CHECK(l.size()==1 && l[0].size()>60);
        std::mt19937 rng(7);
        for(int t=0;t<40;++t) {
            area.clear();for(int r=0;r<30;++r)for(int q=190;q<220;++q)if(rng()%3)area.insert(r*kSide+q);
            size_t sides=0,points=0;for(int c:area)for(int k=0;k<6;++k) {const int q=across(c,k,down);sides+=q<0 || !in(q);}
            for(const auto &o:loops(list(),down,in,[](int) {return false;})) {
                points+=o.size();
                for(size_t i=0;i<o.size();++i) {
                    CHECK(in(o[i].cell[0]));const Pt &a=o[i],&b=o[(i+1)%o.size()];
                    CHECK(std::fabs(a.x-b.x)+std::fabs(a.z-b.z)==2);   // one side of a hex: 2 across, or 1 across and 1 down (user 2026-12-18 「원작은 6각형에 맞춰서 각져있거든」)
                }
            }
            CHECK(points==sides);
        }
    }
    std::printf("{\"ok\":%s}\n",failed?"false":"true");return failed?1:0;
}
