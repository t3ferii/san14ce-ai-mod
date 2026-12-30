// audit1226-24: which castles send 조타 ships out in the running game (river_castles.h has the rule). Read from the game's own cells, castles and
// ports: once a day whether the castles still stand where they stood, every ten days and at a change the water too. The AI thread only, as every
// caller. Until the first look, and on the original map, it is the user's table of the original 장강.
#include "river_castles.h"
#include "host_links.h"   // editor.rivers
namespace river {
static river_castles::Chosen original_table() {
    river_castles::Chosen c;c.original=true;for(const river_castles::Home &h:river_castles::table)c.add(h.id);
    c.helped=river_castles::TableHelped;c.closed[river_castles::TableClosed]=1;return c;
}
static river_castles::Chosen state=original_table();
static unsigned version;   // changes with the answer or the water: helm_ring_of lists its cells again
static unsigned mix(unsigned h,unsigned v) {return (h^v)*16777619u;}
static const river_castles::Chosen &now() { COST_SCOPE("campaign:river_now");
    static Obj root;static int day=-1,looked=-1;static unsigned places,water;
    const int today=game_day();if(root==world() && day==today)return state;
    const bool other=root!=world() || today<day;root=world();day=today;
    std::vector<river_castles::Castle> castles;std::vector<river_castles::Port> ports;unsigned sign=2166136261u;
    for(unsigned id=1;id<=base_roster::last_city();++id) {
        Obj city=campaign_goal(id);if(!city)continue;
        const unsigned cell=fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F190))(city);if(cell>=48400)continue;
        castles.push_back({id,cell});sign=mix(mix(sign,id),cell);
    }
    for(unsigned n=1;n<=500;++n) {
        Obj a=table(0x6CAF0,n,500);if(!valid(a))continue;
        const unsigned cell=word(a,0x3A);Obj t=cell<48400?table(0xE270,cell,48399):nullptr;if(!valid(t) || t[0x10]!=18)continue;   // 18 = a port
        ports.push_back({a[0x35],cell});sign=mix(mix(sign,a[0x35]),cell);
    }
    if(castles.empty())return state;   // no world to read: the answer it has
    const host_links::Rivers said=host_links::editor_rivers();sign=mix(sign,said.stamp);
    if(!other && sign==places && today-looked<10)return state;
    std::vector<uint8_t> ground(48400,0);unsigned wet=2166136261u;
    for(unsigned h=0;h<48400;++h) {Obj t=table(0xE270,h,48399);if(valid(t))ground[h]=t[0x10];if(river_castles::big(ground[h]))wet=mix(wet,h);}
    looked=today;
    if(version && sign==places && wet==water)return state;
    places=sign;water=wet;++version;
    river_castles::Written w;w.castle=said.castle;w.closed=said.closed;w.helped=said.helped;
    state=river_castles::choose([&](unsigned h){return static_cast<unsigned>(ground[h]);},castles,ports,w);
    // army = castles | 1 the original map, 2 the scenario's own list << 8, value = the first four, hex = helped | ports << 8
    log_event("helm_castles",state.n|(state.original?1u<<8:0u)|(state.written?2u<<8:0u),state.id[0]|(state.id[1]<<8)|(state.id[2]<<16)|(static_cast<unsigned>(state.id[3])<<24),state.helped|(static_cast<unsigned>(ports.size())<<8));
    return state;
}
}
