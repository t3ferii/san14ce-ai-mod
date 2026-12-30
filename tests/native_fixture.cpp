/* Exercises the actual adapter with simulated native helpers. Never attaches
 * to a game process. Passing these tests does not establish the game's ABI. */
#define BASE_ROSTER_TEST 1   // base_roster.h: the table of new bases comes from the test
#include <vector>
#include <map>
#include <stdlib.h>
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
struct FixtureFlush {const void *address;SIZE_T size;};
static std::vector<FixtureFlush> fixture_flushes;
static BOOL WINAPI fixture_flush(HANDLE process,LPCVOID address,SIZE_T size) {
    fixture_flushes.push_back({address,size});
    return FlushInstructionCache(process,address,size);
}
#define FlushInstructionCache fixture_flush
#include "../src/native_adapter.cpp"
#undef FlushInstructionCache
namespace lord_change {static void map_tick() {}}
#include "../src/native_fast_menu.inl"
#include "../src/computer_tactics.h"   // local362 trade_fit
static std::map<unsigned, void *> functions;
static std::map<Obj, unsigned> army_ids;
static void *fixture_function(unsigned rva) {
    auto found = functions.find(rva);
    if (found == functions.end()) { fprintf(stderr, "Missing fixture RVA %X\n", rva); abort(); }
    return found->second;
}
static Obj root, player, area, origin, district, goal, current_army, goal_owner;
static Obj heads[4096];
static unsigned next_handle, frees, native_cuts, original_nodes, finalized, selected_target;
static unsigned legal_facilities = ~0u;
static int money = 10000;
static bool cut_available;
static bool cap_reached;
static std::vector<unsigned> candidates_requested;
static std::map<Obj,Obj> tile_areas;
static std::vector<Obj> region_tiles;
static int fixture_day=100;
static bool region_available=true;
static bool path_available=true, wrong_waypoint=false, field_alternative=false;
static unsigned alternative_calls;
static unsigned build_permission_calls;
static Obj permission_force,permission_tile,permission_definition;
static int permission_policy;
static int __fastcall mock_build_permission(Obj force,Obj tile,Obj definition,int policy) {
    ++build_permission_calls;permission_force=force;permission_tile=tile;
    permission_definition=definition;permission_policy=policy;return policy==7;
}
static void put16(Obj p, unsigned offset, unsigned value) { *reinterpret_cast<unsigned short *>(p + offset) = static_cast<unsigned short>(value); }
static void putptr(Obj p, unsigned offset, void *value) { *reinterpret_cast<void **>(p + offset) = value; }
static Obj object(unsigned id) { Obj p = static_cast<Obj>(calloc(1, 0x400)); put16(p, 0x10, id); return p; }
static void slot(unsigned offset, unsigned id, Obj obj) { putptr(root, offset + id * 8, obj); }
static int __fastcall mock_valid(Obj p) { return p && word(p, 0x10); }
static unsigned __fastcall mock_force(Obj army) { return army[0x150]; }
static Obj __fastcall mock_player(Obj) { return player; }
static unsigned __fastcall mock_id(Obj obj) { return word(obj, 0x10); }
static unsigned __fastcall mock_army_id(Obj obj) { return army_ids.at(obj); }
static int __fastcall mock_resource(Obj) { return money; }
static int __fastcall mock_hostile(unsigned a, unsigned b) { return a != b; }
static Obj __fastcall mock_area(Obj tile) { auto found=tile_areas.find(tile);return found==tile_areas.end()?area:found->second; }
static int __fastcall mock_distance(int a, int b) { return abs(a - b); }
static Obj fixture_representative;   // local340 camp gate: what the mocked 22FC40 answers
static Obj __fastcall mock_representative(Obj) { return fixture_representative; }
static Obj __fastcall mock_origin(Obj) { return origin; }
static Obj __fastcall mock_district(Obj) { return district; }
static Obj __fastcall mock_goal(Obj, unsigned) { return goal; }
static Obj __fastcall mock_goal_force(Obj) { return goal_owner; }
static int __fastcall mock_day(Obj) { return fixture_day; }
static unsigned __fastcall mock_goal_hex(Obj) { return 200; }
static unsigned siege_castle_hex = 200;
static unsigned __fastcall mock_siege_castle_hex(Obj) { return siege_castle_hex; }
static float __fastcall mock_route_speed(Obj,Obj,int,int,Obj tile) {return region_available && (!tile || valid(tile))?1.0f:0.0f;}
static int __fastcall mock_daily_points(Obj army) {float s=*reinterpret_cast<float *>(army+0x180);return s>0?static_cast<int>(s*100):100;}
static Obj __fastcall mock_terrain(Obj tile) {return tile;}
static unsigned __fastcall mock_max_morale(Obj) {return 100;}   // 2026-12-07 band rule (230460)
static int __fastcall mock_hex_cost(Obj) {return 100;}
static int __fastcall mock_zone_flag(Obj a) { return a && a[0x34]?1:0; }
static bool __fastcall mock_cap(Obj) {return cap_reached;}
static float __fastcall mock_adjacency(Obj,int,int *score) {*score=300;return 1.72f;}
static float __fastcall mock_partial_adjacency(Obj,int,int *score) {*score=245;return 1.588f;}
static float __fastcall mock_medium_adjacency(Obj,int,int *score) {*score=300;return 2.064f;}
static float observed_adjacency;
static void __fastcall mock_pair(Obj,Obj,Obj) {int score=0;observed_adjacency=contextual_adjacency(table(0xE270,100,48399),2,&score);}
static Obj active_formation;
static bool apply_actual_damage=true;
static unsigned damage_calls;
static uint64_t __fastcall mock_damage(Obj manager,Obj pair,Obj output) {
    ++damage_calls;
    if(manager!=output)abort(); // three argument forwarding, including null
    if(apply_actual_damage && pair && dword(pair+8,4)==27) {
        Obj victim=table(0x7E838,word(pair+8,0),500);
        if(valid(victim) && word(victim,0x16)>10)put16(victim,0x16,word(victim,0x16)-10);
    }
    return 0x123456789ABCDEF0ull;
}
static Obj __fastcall mock_active_formation(Obj) {return active_formation;}
static void __fastcall mock_nearby(Obj anchor,int radius,GameList *out) {
    if(radius==1) {
        unsigned hex=mock_id(anchor);
        Obj adjacent=table(0xE270,hex-1,48399);
        if(valid(adjacent))list_add(*out,adjacent);
        return; // The native ring excludes its anchor center.
    }
    for(Obj tile:region_tiles)if(tile!=anchor)list_add(*out,tile);
}
static int __fastcall mock_region(Obj,Obj army,Obj tile,int radius,int mode,int apply) {
    if(radius!=1 || mode!=0 || apply!=1)abort();
    if(!region_available)return 0;
    unsigned selected=mock_id(tile)+1;
    Obj center=table(0xE270,selected,48399);
    if(!valid(center) || center[0x14]==mock_force(army))return 0;
    put16(army,0x2C,wrong_waypoint?101:selected);return 1;
}
static void __fastcall mock_init(GameList *list) { list->handle = new unsigned(++next_handle); heads[next_handle] = nullptr; }
static Obj __fastcall mock_append(Obj, unsigned handle, unsigned char) {
    Link *link = new Link{nullptr, nullptr};
    auto end = reinterpret_cast<Link **>(&heads[handle]);
    while (*end) end = &(*end)->next;
    *end = link; return reinterpret_cast<Obj>(link);
}
static void __fastcall mock_free(GameList *list) {
    if (!list->handle) return;
    auto link = reinterpret_cast<Link *>(heads[*list->handle]);
    while (link) { auto next = link->next; delete link; link = next; }
    heads[*list->handle] = nullptr; delete list->handle; list->handle = nullptr; ++frees;
}
static int __fastcall mock_predicate(unsigned, GameList *, GameList *enemies, Obj *target) {
    ++native_cuts; auto first = list_first(*enemies);
    if (!cut_available || !first) return 0;
    for (auto link = first; link; link = link->next) {
        if (in_cut && mock_force(link->value) != 1) abort();
    }
    *target = first->value; selected_target = mock_army_id(*target); return 1;
}
static int __fastcall mock_cut(Obj army, GameList *route, Obj *target) {
    GameList enemies; list_init(enemies);
    for (unsigned i = 1; i <= 500; ++i) {
        Obj candidate = table(0x7E838, i, 500);
        if (valid(candidate) && candidate != army) list_add(enemies, candidate);
    }
    int result = cut_player_predicate(mock_force(army), route, &enemies, target);
    if(result)put16(army,0x2C,104);
    list_free(enemies); return result;
}
static void __fastcall mock_clear(Obj army) {
    for(unsigned j=0;j<5;++j)put16(army,0x2C+j*2,48400);
    *reinterpret_cast<unsigned *>(army+0x1F0)=0;
}
static void __fastcall mock_waypoint(Obj army,int index,unsigned hex) {put16(army,0x2C+index*2,hex);}
static void __fastcall mock_action(Obj army, int action) { army[0x37] = static_cast<unsigned char>(action); }
static void __fastcall mock_target(Obj army, int type, int id) { army[0x38] = static_cast<unsigned char>(type); put16(army, 0x3A, static_cast<unsigned>(id)); }
static void __fastcall mock_finalize(Obj army) {
    ++finalized;bool permitted=path_available && region_available;unsigned target=word(army,0x2C);
    if(target>=48400 && army[0x38]==9)target=word(army,0x3A);
    unsigned here=word(army,0x2A),next=target;
    if(target<48400 && distance(here,target)>1) {
        int range=distance(here,target);
        for(unsigned d=0;d<6;++d) {unsigned h=sortie::neighbor(here,d);if(h<48400 && distance(h,target)<range) {next=h;range=distance(h,target);}}
    }
    if(campaign_native_trace && permitted && !wrong_waypoint && target<48400) {
        campaign_native_trace->clear();campaign_native_trace->push_back(here);unsigned h=here;
        for(unsigned step=0;h!=target && step<48400;++step) {
            unsigned best=h;int range=distance(h,target);
            for(unsigned d=0;d<6;++d) {unsigned cell=sortie::neighbor(h,d);if(cell<48400 && distance(cell,target)<range) {best=cell;range=distance(cell,target);}}
            if(best==h)break;h=best;campaign_native_trace->push_back(h);
        }
    }
    put16(army,0x48,permitted?(wrong_waypoint?48400:next):48400);
}
static int __fastcall mock_cost(Obj, Obj) { return 100; }
static unsigned locked_facilities = 0;   // local214/216: kinds the original refuses with the unlock check on (not unlocked)
static int seen_policy = -1;
static int __fastcall capture_permission(Obj, Obj, Obj, int policy) { seen_policy = policy; return true; }
static bool mock_native_build_hook;
static int __fastcall mock_possible(GameList *people, Obj tile, Obj def) {
    if(mock_native_build_hook && !build_permission(table(0xDF30,2,51),tile,def,7))return 0;
    if(build_unlock_scope && (locked_facilities & (1u << word(def, 0x10))))return 0;   // local216: unlock checked only inside our scope
    return list_first(*people) && (legal_facilities & (1u << word(def, 0x10)));
}
// local264: the person's force (22E450) and the original unlock check 2C6D40 alone (catapult open -> no watchtower).
static Obj __fastcall mock_person_force(Obj) { return table(0xDF30, 2, 51); }
static int __fastcall mock_unlocked(Obj force, Obj def) { return force && !(locked_facilities & (1u << word(def, 0x10))); }
static void __fastcall mock_candidates(Obj, Obj, Obj def, GameList *out, Obj, Obj, Obj next) {
    if (next) abort(); candidates_requested.push_back(word(def, 0x10)); list_add(*out, table(0xE270, 105, 48399));
}
static Obj building;
static Obj __fastcall mock_building(Obj) { return building; }
static int __fastcall mock_maximum(Obj) { return 1000; }
static uint64_t __fastcall mock_original(Obj, Obj, Obj) { ++original_nodes; return 2; }
static uint64_t __fastcall mock_city_capture(Obj, Obj, Obj) {
    table(0xE270,100,48399)[0x14] = 2; ++original_nodes; return 1;
}
static uint64_t __fastcall mock_alternative(Obj, Obj, Obj army) {
    ++alternative_calls;
    if(!field_alternative)return 2;
    mock_action(army,1);mock_target(army,9,150);put16(army,0x2C,150);mock_finalize(army);return 1;
}
static Obj __fastcall mock_resolve(Obj, Obj supplied) { return supplied; }
static Obj __fastcall mock_blackboard(Obj context) { return context; }
static void __fastcall mock_variable(Obj, unsigned, Obj *out, int) { *out = current_army; }
#define BIND(rva, name) functions[rva] = reinterpret_cast<void *>(&name)
static void setup() {
    image = static_cast<Obj>(VirtualAlloc(nullptr, 0x2800000, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    root = static_cast<Obj>(calloc(1, 0x90000)); putptr(image, 0x2780F60, root);
    putptr(image, 0x27D4138, image); putptr(image, 0x27D4140, heads);
    *reinterpret_cast<unsigned *>(image + 0x27D4170) = 4096;
    wcscpy_s(log_path, L"native_fixture.log");
    player = object(1); player[0x3A]=1; Obj forcevt = static_cast<Obj>(calloc(1, 0x100)); putptr(forcevt, 0x60, reinterpret_cast<void *>(&mock_id)); putptr(player, 0, forcevt);
    putptr(root, 0x871E8, player);Obj ownforce=object(2);putptr(ownforce,0,forcevt);slot(0xDF30,2,ownforce);goal_owner=player;
    area = object(1); put16(area, 0x3A, 100);slot(0x6CAF0,1,area);
    origin = object(1); Obj originvt = static_cast<Obj>(calloc(1, 0x100)); putptr(originvt, 0x90, reinterpret_cast<void *>(&mock_resource)); putptr(origin, 0, originvt);
    district = object(1); goal = object(1);*reinterpret_cast<unsigned *>(goal+0x3C)=1000000; building = object(1);put16(origin,0x4E,9);
    for (unsigned i=100;i<=119;++i) { Obj tile = object(i);put16(tile,0x12,1);tile[0x14] = 2; slot(0xE270, i, tile); }
    for (unsigned i : {6u,4u,7u,3u,11u,12u,14u,13u}) slot(0x73958, i, object(i));
    slot(0x158, 1, object(1)); Obj troops = object(1); put16(troops, 0x14, 8); put16(troops, 0x16, 1); slot(0x7F8D8, 1, troops);
    BIND(0x331780,mock_valid); BIND(0x22E690,mock_force); BIND(0x330B90,mock_player); BIND(0x2CC630,mock_hostile);
    BIND(0x22B8E0,mock_area); BIND(0x2ACB80,mock_distance); BIND(0x01AC60,mock_init); BIND(0x18D50,mock_append); BIND(0x1BFFF0,mock_free);
    BIND(0xC1D10,mock_predicate); BIND(0xD1760,mock_cut); BIND(0x22F4A0,mock_army_id); BIND(0x22F830,mock_id);
    BIND(0xA3370,mock_clear); BIND(0x2ECEA0,mock_action); BIND(0x2ECF00,mock_target); BIND(0x26E260,mock_finalize);
    BIND(0x2F05A0,mock_waypoint);
    BIND(0x22BFE0,mock_origin); BIND(0x22D4E0,mock_district); BIND(0x32E3B0,mock_goal); BIND(0x22E3E0,mock_goal_force);
    BIND(0x2AD6C0,mock_cost); BIND(0x27A8D0,mock_possible); BIND(0xBA100,mock_candidates); BIND(0x2315A0,mock_building); BIND(0x2AE450,mock_maximum);
BIND(0x22E450,mock_person_force); BIND(0x2C6D40,mock_unlocked);
    BIND(0x201C0,mock_original); BIND(0x1F380,mock_original); BIND(0x69AB0,mock_original); BIND(0xB7100,mock_resolve);
    BIND(0x1137FF0,mock_blackboard); BIND(0xB28D20,mock_variable);
    BIND(0x61C90,mock_original); BIND(0x32DD00,mock_day); BIND(0x22F190,mock_goal_hex);
    BIND(0x2A9C90,mock_nearby); BIND(0x234020,mock_zone_flag); BIND(0x234590,mock_zone_flag); BIND(0xCC560,mock_region);
    original_damage=mock_damage;BIND(0x22CAD0,mock_active_formation);BIND(0x2B2550,mock_route_speed);
    BIND(0x26AB00,mock_daily_points);BIND(0x233310,mock_terrain);BIND(0x230460,mock_max_morale);BIND(0xBF1B0,mock_hex_cost);
    BIND(0x2CC1E0,mock_cap);BIND(0x16AFE0,mock_pair);original_adjacency=mock_adjacency;
    Obj manager=object(1);putptr(manager,0x28,manager);putptr(image,0x1B9D4F0,manager);
    for(unsigned rva : {0x20040u,0x1FFC0u,0x1FF40u,0x1F100u,0x1FE80u,0x1FEE0u}) BIND(rva,mock_alternative);
    enabled = 1;
}
static unsigned checks,failures;
static void check(bool condition, const char *description) {
    if (!condition) { fprintf(stderr, "FAIL: %s\n", description); ++failures; }
    ++checks;
    order_layer::reset();   // local360: each case is its own AI turn (the cases share army ids and fixture_day)
}
static std::map<unsigned,Obj> catapult_bases;
static unsigned catapult_base_lookups;
static Obj __fastcall mock_catapult_base(Obj,unsigned id) {
    ++catapult_base_lookups;auto it=catapult_bases.find(id);return it==catapult_bases.end()?nullptr:it->second;
}
static Obj __fastcall mock_catapult_base_owner(Obj base) {return table(0xDF30,base[0x150],51);}
static unsigned __fastcall mock_catapult_base_hex(Obj base) {return word(base,0x2A);}
static int corps_node_seen=-1;
static uint64_t __fastcall mock_corps_node(Obj,Obj,Obj) {corps_node_seen=corps_build_scope;return 7;}
static void catapult_policy_tests(Obj army) {
    auto saved_features=mod_features;auto saved_tile_areas=tile_areas;
    int saved_day=fixture_day;unsigned saved_lookups=catapult_base_lookups;
    const bool saved_strict=strict_build_rules;strict_build_rules=false;   // local166 base cache would add its own lookups
    auto saved_goal=functions[0x32E3B0],saved_owner=functions[0x22E3E0],saved_hex=functions[0x22F190];
    BIND(0x32E3B0,mock_catapult_base);BIND(0x22E3E0,mock_catapult_base_owner);BIND(0x22F190,mock_catapult_base_hex);
    Obj areas[10],tiles[10],old_areas[10],old_tiles[10];
    for(unsigned i=0;i<10;++i) {
        old_areas[i]=table(0x6CAF0,450+i,500);old_tiles[i]=table(0xE270,48000+i,48399);
        areas[i]=object(450+i);tiles[i]=object(48000+i);put16(areas[i],0x3A,48000+i);put16(tiles[i],0x12,450+i);
        tiles[i][0x14]=(i==2 || i==4)?1:2;slot(0x6CAF0,450+i,areas[i]);slot(0xE270,48000+i,tiles[i]);tile_areas[tiles[i]]=areas[i];
    }
    // User decision 2026-10-29: first neighbours of owned base regions, regardless of owner.
    areas[0][0x66]=0x1B;put16(areas[0],0x56,451);put16(areas[0],0x58,452);
    put16(areas[0],0x5A,459);put16(areas[0],0x5C,501);put16(areas[0],0x5E,499);
    areas[1][0x66]=1;put16(areas[1],0x56,453);
    areas[5][0x66]=1;put16(areas[5],0x56,456);
    areas[7][0x66]=1;put16(areas[7],0x56,458);
    Obj missing_area=table(0x6CAF0,499,500);slot(0x6CAF0,499,nullptr);
    Obj castle=object(1),gate=object(1),computer_castle=object(1);
    put16(castle,0x4E,1);put16(castle,0x2A,48000);castle[0x150]=1;
    put16(gate,0x4E,52);put16(gate,0x2A,48005);gate[0x150]=1;
    put16(computer_castle,0x4E,2);put16(computer_castle,0x2A,48007);computer_castle[0x150]=2;
    catapult_bases={{1,castle},{2,computer_castle},{52,gate}};
    Obj force=table(0xDF30,2,51),definition=table(0x73958,6,30);
    auto allows=[&](unsigned i,Obj actor=nullptr) {return build_permission(actor?actor:force,tiles[i],definition,7);};
    unsigned calls=build_permission_calls;
    check(!mod_features.ai_build_control,"stage 1: ai_build_control code default is off");
    {   // 2026-12-09: 투석대 is refused whatever the switches, so the forwarding is checked with the fort
        Obj fort_def=table(0x73958,4,30);
        check(build_permission(force,tiles[0],fort_def,7) && build_permission_calls==calls+1 && permission_force==force && permission_tile==tiles[0] &&
              permission_definition==fort_def && permission_policy==7,"option off forwards original arguments");
        check(!build_permission(force,tiles[0],fort_def,0),"option off preserves native rejection");
        check(!allows(0),"2026-12-09: a computer 투석대 is refused with the switch off too");
    }
    // stage 1 (2026-11-30 combat redesign, decision 「투석대는 건설 허가에서 늘 막음」, user 「함정도 제거하고」): every computer
    // 투석대 and trap is refused before the original runs; the player force and other kinds keep the original answer.
    mod_features.ai_wall_block=false;mod_features.ai_build_control=true;calls=build_permission_calls;
    check(!allows(0) && !allows(4) && !allows(9) && build_permission_calls==calls,"stage 1: a computer 투석대 is refused everywhere");
    check(allows(0,player),"stage 1: player 투석대 forwarded");
    check(allows(0,object(51)),"stage 1: unregistered force 투석대 forwarded");
    for(unsigned id:{11u,12u,13u,14u,17u})check(!build_permission(force,tiles[0],table(0x73958,id,30),7),"stage 1: every computer trap kind refused");
    for(unsigned id:{11u,12u,13u,14u,17u})check(build_permission(player,tiles[0],table(0x73958,id,30),7),"stage 1: player traps forwarded");
    for(unsigned id:{3u,4u,7u})check(build_permission(force,tiles[0],table(0x73958,id,30),7),"stage 1: camp, fort and band keep the original answer");
    check(!build_permission(force,tiles[0],table(0x73958,5,30),7),"2026-12-09: a computer watchtower is refused");
    enabled=0;check(allows(0),"stage 1: disabled module forwards 투석대");enabled=1;
    Obj normal_player=player,context=pointer(root,0x871E8);unsigned control=context[0x3A];
    {   // stage 1: original corps build sorties. Inside 2AB90 / 37210 / 3A200 a computer force gets no permission at all; the mod's
        // own check (build_possible), the daily re-check and the arrival re-check (outside those nodes) keep the original answer.
        Obj camp=table(0x73958,3,30);
        ++corps_build_scope;calls=build_permission_calls;
        check(!build_permission(force,tiles[0],camp,7) && build_permission_calls==calls,"stage 1: inside a corps build node a computer camp is refused");
        // hookret1225: the game reads the answer in EAX (27A987 `test eax,eax`), so a refusal is 0 in all 32 bits, the second one of a day too.
        using WholeAnswer=unsigned(__fastcall *)(Obj,Obj,Obj,int);WholeAnswer volatile whole=reinterpret_cast<WholeAnswer>(&build_permission);
        check(whole(force,tiles[0],camp,7)==0 && whole(force,tiles[0],camp,7)==0,"hookret1225: a refusal clears the whole EAX");
        check(build_permission(player,tiles[0],camp,7),"stage 1: inside a corps build node the player force (direct and delegated) keeps the original answer");
        ++build_unlock_scope;check(build_permission(force,tiles[0],camp,7),"stage 1: the mod's own check keeps the original answer inside a corps node");--build_unlock_scope;
        mod_features.ai_build_control=false;check(build_permission(force,tiles[0],camp,7),"stage 1: switch off = original answer inside a corps node");
        mod_features.ai_build_control=true;
        enabled=0;check(build_permission(force,tiles[0],camp,7),"stage 1: disabled module = original answer inside a corps node");enabled=1;
        --corps_build_scope;
        check(build_permission(force,tiles[0],camp,7),"stage 1: outside the corps nodes (daily and arrival re-checks) the camp keeps the original answer");
        // the three node wrappers raise the scope only around the original call and hand its result back unchanged
        auto saved_area=functions[0x2AB90],saved_list=functions[0x37210],saved_hexes=functions[0x3A200];
        BIND(0x2AB90,mock_corps_node);BIND(0x37210,mock_corps_node);BIND(0x3A200,mock_corps_node);
        corps_node_seen=-1;
        check(corps_build_area_node(force,nullptr,nullptr)==7 && corps_node_seen==1 && corps_build_scope==0,"stage 1: 2AB90 wrapper scopes the original");
        corps_node_seen=-1;
        check(corps_build_candidate_node(force,nullptr,nullptr)==7 && corps_node_seen==1 && corps_build_scope==0,"stage 1: 37210 wrapper scopes the original");
        corps_node_seen=-1;
        check(corps_build_hex_node(force,nullptr,nullptr)==7 && corps_node_seen==1 && corps_build_scope==0,"stage 1: 3A200 wrapper scopes the original");
        functions[0x2AB90]=saved_area;functions[0x37210]=saved_list;functions[0x3A200]=saved_hexes;
    }
    Progress p={};p.campaign=true;p.city=9;p.facility=6;p.construction_hex=48001;p.credit=true;p.build_chain=true;p.finished_build=true;
    army[0x150]=2;army[0x37]=8;army[0x46]=6;put16(army,0x42,48001);
    mod_features.ai_build_control=false;army[0x46]=12;
    check(!cancel_banned_build_order(army,&p) && army[0x37]==8 && army[0x46]==12,"stage 1: option off preserves a trap order");
    army[0x46]=6;
    mod_features.ai_build_control=true;unsigned finish=finalized;
    check(cancel_banned_build_order(army,&p) && army[0x37]==13 && army[0x46]==0 && word(army,0x42)==48400 &&
          !p.facility && p.construction_hex==48400 && !p.credit && !p.build_chain && !p.finished_build &&
          p.campaign && p.city==9 && finalized==finish+1,"stage 1: a computer 투석대 order is cancelled, the campaign kept");
    army[0x37]=9;army[0x46]=12;put16(army,0x42,48005);
    check(cancel_banned_build_order(army,&p),"stage 1: a computer trap order under way is cancelled");
    army[0x37]=8;army[0x46]=6;put16(army,0x42,48001);army[0x150]=1;
    check(!cancel_banned_build_order(army,&p) && army[0x37]==8 && army[0x46]==6,"stage 1: player 투석대 order retained");army[0x150]=2;
    player=object(0);
    check(allows(0) && !cancel_banned_build_order(army,&p) && army[0x37]==8,"stage 1: missing player force (not observer) forwards and keeps the order");
    context[0x3A]=0;
    check(!allows(0) && cancel_banned_build_order(army,&p),"stage 1: observer mode = every force is a computer force: 투석대 refused and cancelled");
    player=normal_player;context[0x3A]=static_cast<unsigned char>(control);
    army[0x37]=4;army[0x46]=6;check(!cancel_banned_build_order(army,&p),"stage 1: a stale kind field cannot cancel a city attack");
    army[0x37]=8;army[0x46]=4;check(!cancel_banned_build_order(army,&p),"stage 1: a fort order is retained");
    mod_features.ai_build_control=false;
    {   // local166 strict build rules (user 2026-11-15): computer force only, after the original permission accepts.
        strict_build_rules=true;mod_features.ai_build_control=false;mod_features.ai_wall_block=false;++fixture_day;
        Obj cat_def=table(0x73958,6,30),plain_def=table(0x73958,4,30);const unsigned char saved_class=cat_def[0x2C];cat_def[0x2C]=2;
        // 2026-12-09: 투석대 is refused for a computer force whatever the switches; the spacing is checked with the camp (military class)
        Obj mil_def=table(0x73958,3,30);const unsigned char saved_mil=mil_def[0x2C];mil_def[0x2C]=2;
        Obj t_near=object(47000),t_touch=object(47003),t_clear=object(47005),t_site=object(47002);t_site[0x12]=6;
        Obj saved_building=table(0x6DA98,2999,3000);slot(0x6DA98,2999,t_site);
        check(!build_permission(force,t_near,mil_def,7),"local166: military site two hexes from an unfinished military facility refused");
        check(!build_permission(force,t_touch,mil_def,7),"local166: military site next to a military facility refused");
        check(build_permission(force,t_clear,mil_def,7),"local166: military site three hexes away allowed");
        check(build_permission(force,t_near,plain_def,7),"local166: non-military facility not held to the military spacing");
        check(build_permission(player,t_near,cat_def,7),"local166: player force keeps the original check only");
        check(!build_permission(force,t_clear,mil_def,0),"local166: original rejection still wins");
        Obj t_inside=object(48011),t_outside=object(48012);
        check(!build_permission(force,t_inside,plain_def,7),"local166: any facility within 3 hexes of a castle footprint refused");
        check(build_permission(force,t_outside,plain_def,7),"local166: castle centre distance 5 allowed");
        Obj other=object(9001),saved_army=table(0x7E838,499,500);other[0x37]=8;other[0x46]=6;put16(other,0x42,47100);slot(0x7E838,499,other);
        check(military_order_near(nullptr,6,47101) && military_order_near(nullptr,6,47102),"local166: pending military order within 2 hexes blocks a new pick");
        check(!military_order_near(nullptr,6,47100) && !military_order_near(nullptr,6,47103) && !military_order_near(nullptr,4,47101),
              "local166: same hex, 3 hexes and non-military picks pass");
        check(!military_order_near(other,6,47101),"local166: an army's own order does not block it");
        enabled=0;check(build_permission(force,t_near,cat_def,7),"local166: combat AI off = original");enabled=1;
        slot(0x7E838,499,saved_army);slot(0x6DA98,2999,saved_building);cat_def[0x2C]=saved_class;mil_def[0x2C]=saved_mil;
        free(t_near);free(t_touch);free(t_clear);free(t_site);free(t_inside);free(t_outside);free(other);
    }
    for(unsigned i=0;i<10;++i) {slot(0x6CAF0,450+i,old_areas[i]);slot(0xE270,48000+i,old_tiles[i]);}
    slot(0x6CAF0,499,missing_area);tile_areas=saved_tile_areas;catapult_bases.clear();catapult_base_lookups=saved_lookups;
    functions[0x32E3B0]=saved_goal;functions[0x22E3E0]=saved_owner;functions[0x22F190]=saved_hex;
    fixture_day=saved_day;mod_features=saved_features;strict_build_rules=saved_strict;
}
#include "domestic_fixture.inl"
#include "obstacle_fixture.inl"
#include "multiplay_fixture.inl"
#include "campaign_revision_fixture.inl"
#include "campaign_support_fixture.inl"
#include "campaign_operation_fixture.inl"
#include "crash_diagnostic_fixture.inl"
#include "expert_settings_fixture.inl"
#ifdef SORTIE_FORMATION
#include "sortie_fixture.inl"
#include "district_intercept_fixture.inl"
#endif
// attack_recheck_fix: blackboard with two ints; originals replay #10114 (assign) and #10115 (A -= B).
static int recheck_vars[2];static bool recheck_set[2];
static int recheck_index(unsigned key) {return key==0x47EAF02Bu?0:key==0xB57EAF65u?1:-1;}
static Obj __fastcall recheck_blackboard(Obj) {static unsigned char board[8];return board;}
static char __fastcall recheck_read(Obj,unsigned key,int *out,int) {int i=recheck_index(key);if(i<0||!recheck_set[i])return 0;*out=recheck_vars[i];return 1;}
static char __fastcall recheck_write(Obj,unsigned key,int v) {int i=recheck_index(key);if(i<0)return 0;recheck_vars[i]=v;recheck_set[i]=true;return 1;}
static uint64_t __fastcall recheck_strength(Obj node,Obj,Obj) {recheck_write(nullptr,*reinterpret_cast<unsigned *>(node+0x3C),3000);return 1;}
static uint64_t __fastcall recheck_minus(Obj node,Obj,Obj) {
    int a=0,b=0;recheck_read(nullptr,*reinterpret_cast<unsigned *>(node+0x38),&a,0);recheck_read(nullptr,*reinterpret_cast<unsigned *>(node+0x3C),&b,0);
    recheck_write(nullptr,*reinterpret_cast<unsigned *>(node+0x38),a-b);return 1;
}
// mission_v2 corridor: S(401 city) .. G(402 castle); 403 own, 404/405 hostile, 406 hostile port,
// 410 gate with 411 behind it, 407-408-412-409 a two-region detour.
static Obj corridor_origin_city;
static int __fastcall corridor_core(Obj a) {return a && a[0x34]==1;}
static Obj __fastcall corridor_origin(Obj) {return corridor_origin_city;}
static unsigned __fastcall corridor_hex(Obj o) {return word(o,0x20);}
static int __fastcall corridor_gate(Obj a) {return a && a[0x34]==3;}
static void corridor_tests() {
    BIND(0x234590,corridor_gate);
    BIND(0x234020,corridor_core);BIND(0x22BFE0,corridor_origin);BIND(0x22F190,corridor_hex);
    const unsigned edges[][2]={{401,403},{401,406},{401,410},{403,404},{403,405},{404,402},{404,406},{405,402},
        {410,411},{411,402},{401,407},{407,408},{408,412},{412,409},{409,402}};
    Obj areas[13];
    for(unsigned i=0;i<13;++i) {unsigned id=400+i;Obj a=object(id);put16(a,0x3A,40000+i);slot(0x6CAF0,id,a);areas[i]=a;
        Obj t=object(40000+i);put16(t,0x12,id);t[0x14]=2;slot(0xE270,40000+i,t);}
    for(auto &e:edges)for(unsigned k=0;k<2;++k) {Obj a=areas[e[k]-400];unsigned n=a[0x67];
        put16(a,0x56+n*2,e[1-k]);a[0x66]|=static_cast<unsigned char>(1u<<n);a[0x67]=static_cast<unsigned char>(n+1);}
    areas[1][0x34]=1;areas[2][0x34]=1;areas[10][0x34]=1;areas[6][0x34]=2;   // cities, gate, port
    table(0xE270,40001,48399)[0x14]=1;table(0xE270,40003,48399)[0x14]=1;  // departure city, own region
    corridor_origin_city=object(1);put16(corridor_origin_city,0x20,40001);
    Obj lead=object(77),troops=object(5);lead[0x150]=1;put16(lead,0x58,5);put16(troops,0x16,9);army_ids[lead]=77;put16(lead,0x12,301);put16(lead,0x2A,40001);
    for(unsigned i=0;i<10;++i)put16(troops,0x18+i*2,48400);put16(troops,0x18,40099);
    mission_route_corridor(troops,lead,40002);
    check(word(troops,0x18)==40099 && word(troops,0x1A)==40006 && word(troops,0x1C)==40004 && word(troops,0x1E)==40005 &&
          word(troops,0x20)==48400,"mission_v2 corridor: shortest+1 regions fill empty slots after the original entry, port included, gate and detour excluded");
    for(unsigned i=1;i<10;++i)put16(troops,0x18+i*2,48400);
    mission_route_corridor(troops,lead,40002);
    check(word(troops,0x1A)==48400,"mission_v2 corridor: offered once per goal, the original list consumption is not refilled");
    put16(troops,0x16,8);mission_route_corridor(troops,lead,40002);
    check(word(troops,0x1A)==40006,"mission_v2 corridor: a new goal gets a fresh offer");
    {   // siegepath1224-7: the groups that leave one castle for one goal share the roads out
        const auto offer=[&](unsigned leader,std::initializer_list<unsigned> list) {
            put16(lead,0x12,leader);put16(troops,0x16,9);unsigned i=0;for(unsigned h:list)put16(troops,0x18+i++*2,h);for(;i<10;++i)put16(troops,0x18+i*2,48400);
            mission_route_corridor(troops,lead,40002);return word(troops,0x18);
        };
        mission_roads=march_relay::Book{};memset(static_cast<void *>(mission_corridor_seen),0,sizeof(mission_corridor_seen));
        check(offer(302,{40004})==40004 && mission_roads.pairs.size()==1 && mission_roads.pairs[0].roads.size()==1,"road share: the first group keeps what the original drew");
        put16(lead,0x2A,100);
        check(offer(303,{40004})==40004 && mission_roads.pairs[0].roads.size()==2,"road share: a group already on its way keeps its list, its road is written down");
        put16(lead,0x2A,40001);mission_roads=march_relay::Book{};offer(304,{40004});
        const unsigned other=offer(305,{40004});
        check(other==40005 && mission_roads.pairs[0].roads.size()==2,"road share: the same troops number with other officers takes the road with the fewest areas in common");
        check(offer(305,{40004})==40004 && mission_roads.pairs[0].roads.size()==2,"road share: the same group is asked once");
    }
    for(unsigned i=0;i<13;++i) {slot(0x6CAF0,400+i,nullptr);slot(0xE270,40000+i,nullptr);}
    BIND(0x234020,mock_zone_flag);BIND(0x234590,mock_zone_flag);BIND(0x22BFE0,mock_origin);BIND(0x22F190,mock_goal_hex);
}
static void recheck_tests() {
    BIND(0x1137FF0,recheck_blackboard);BIND(0xB28BB0,recheck_read);BIND(0xB29250,recheck_write);
    BIND(0x7EBA0,recheck_strength);BIND(0x92080,recheck_minus);
    Obj strength=object(1),minus=object(1);
    *reinterpret_cast<unsigned *>(strength+0x3C)=0x47EAF02Bu;*reinterpret_cast<unsigned *>(strength+0x40)=5;
    *reinterpret_cast<unsigned *>(minus+0x38)=0xB57EAF65u;*reinterpret_cast<unsigned *>(minus+0x3C)=0x47EAF02Bu;
    for(int fix=0;fix<2;++fix) {
        mod_features.attack_recheck_fix=fix!=0;
        recheck_write(nullptr,0x47EAF02Bu,40000);recheck_write(nullptr,0xB57EAF65u,30000);
        for(int base=0;base<2;++base) {foothold_strength_node(strength,strength,strength);variable_minus_node(minus,minus,minus);}
        if(fix) check(recheck_vars[0]==40000 && recheck_vars[1]==24000,"attack_recheck_fix: base power still reduces enemy, friendly attack sum survives the base loop");
        else check(recheck_vars[0]==3000 && recheck_vars[1]==24000,"attack_recheck_fix off: original overwrites the friendly sum with one base");
    }
    mod_features.attack_recheck_fix=false;
}
static unsigned long long __fastcall mock_map_busy(Obj) {return 1;}
static void fast_menu_tests() {
    auto saved=mod_features;
    (void)&fast_menu::install;
    mod_features.fast_menu=true;mod_features.lord_change=false;
    BIND(0x5727C0,mock_map_busy);
    Obj state=object(0);
    for(unsigned i=0;i<3;++i) {
        Obj table=image+fast_menu::kSlots[i]-0x30;putptr(state,0,table);
        *reinterpret_cast<int *>(state+0x6C)=1;
        if(i==0)fast_menu::busy<0>(state);else if(i==1)fast_menu::busy<1>(state);else fast_menu::busy<2>(state);   // 2026-11-05 Layout design 8: one body per slot (own next pointer)
        check(dword(state,0x6C)==2,"fast menu skips original map wait");
    }
    mod_features=saved;free(state);
}
int main() {
    setup();
    // 2026-12-06 combat unification stage 1: the legacy build sequence below exercises the retired computer writers and the
    // original permission without the ledger; the new rules are checked in the 10.9 block (stage 1 permission section).
    check(mod_build_ledger::rule_on && mod_build_ledger::retire_old_writers && !layer_retired::legacy_writers,
          "10.9: game defaults: build ledger rule on, old computer builds and pre-layer siege writers off");
    {   // 2026-12-07 (user 「컴퓨터 군세는 망루 투석대 짓지말고 지금처럼 요새/진, 군악대만」), 2026-12-09 (switches retired): 망루·투석대 always banned
        const bool c=mod_features.ai_build_control;
        mod_features.ai_build_control=false;
        check(build_kind_banned(5) && build_kind_banned(6) && !build_kind_banned(3) && !build_kind_banned(4) && !build_kind_banned(7) && !build_kind_banned(13),
              "10.18: game default: 망루 and 투석대 banned with every switch off, 진·요새·군악대 allowed; traps follow ai_build_control");
        mod_features.ai_build_control=true;
        check(build_kind_banned(13) && build_kind_banned(17),"stage 1: traps banned with ai_build_control");
        mod_features.ai_build_control=c;
    }
    mod_build_ledger::rule_on=false;mod_build_ledger::retire_old_writers=false;
    layer_retired::legacy_writers=true;   // 10.9 stage 4: the legacy siege-writer sequences (off in the game)
    fast_menu_tests();
    crash_diagnostic_tests();
    Obj army = object(1); army[0x150] = 2; put16(army,0x12,1); put16(army,0x58,1); put16(army,0x2A,101); slot(0x7E838,1,army); current_army = army;
    put16(army,0x16,6000);
    Obj ai_enemy = object(2); ai_enemy[0x150] = 3; slot(0x7E838,2,ai_enemy);
    Obj human = object(3); human[0x150] = 1; slot(0x7E838,3,human);
    army_ids[army]=1;army[0x1A]=100; army_ids[ai_enemy]=2;ai_enemy[0x1A]=100; army_ids[human]=3;human[0x1A]=100;
    put16(army,0x10,1); put16(ai_enemy,0x10,1); put16(human,0x10,1);
    expert_settings_tests();
    cut_available = true;
    check(try_cut(army) && selected_target == 3, "cut candidates exclude other computers");
    check((dword(army,0x1F0)&8) && dword(army,0x1F4)==3,"cut flags and target assigned");
    unsigned calls = native_cuts;
    check(!try_cut(human) && calls==native_cuts,"player orders preserved");
    check(cut_node(nullptr,nullptr,human)==2 && original_nodes==1,"player cut node invokes original");
    cut_available = false;
    check(!try_cut(army),"no feasible native cut falls through");
    auto p = observe_capture(army); check(!p->credit,"existing friendly region does not grant capture");
    auto other_progress = observe_capture(ai_enemy);
    check(p!=other_progress && p->army==army && other_progress->army==ai_enemy,
          "units with the same state field keep distinct capture histories");
    check(observe_capture(army)==p && p->army==army,
          "observing another unit does not reset the first unit's history");
    auto center = table(0xE270,100,48399); center[0x14] = 3; observe_capture(army); center[0x14]=2; observe_capture(army);
    check(p->credit,"ownership transition near army grants capture");
    // Saved 278FA0 calls 279190; emulate that edge to exercise builder fallback.
    {
        Progress saved=*p;unsigned char order[0x34];memcpy(order,army+0x2C,sizeof(order));
        Obj old_tile=table(0xE270,200,48399);unsigned old_city=word(goal,0x4E);
        slot(0xE270,200,center);put16(goal,0x4E,1);
        original_build_permission=mock_build_permission;mock_native_build_hook=true;mod_features.ai_build_control=true;
        check(!try_build(army,*p) && !p->facility,"2026-12-09: try_build starts no siege facility (morale band only)");
        p->facility=6;p->construction_hex=105;
        check(!continue_build(army,*p) && !p->facility,"stage 1: a continued 투석대 plan is dropped");
        mod_features.ai_build_control=false;mock_native_build_hook=false;
        slot(0xE270,200,old_tile);put16(goal,0x4E,old_city);*p=saved;memcpy(army+0x2C,order,sizeof(order));
    }
    {   // [combat] mission_v2 siege ground (user 2026-11-01): sites stand 3..6 hexes from the hostile castle;
        // (builder_ruler_fill, the 건설 5 ruler exception, archived 2026-12-07: development/retired/20261207_builder_timer)
        Progress saved=*p;unsigned char order[0x34];memcpy(order,army+0x2C,sizeof(order));
        auto saved_hex=functions[0x22F190];BIND(0x22F190,mock_siege_castle_hex);mod_features.mission_v2=true;
        Obj force=table(0xDF30,2,51),ruler=object(77);unsigned short saved_ruler=word(force,0x10);
        put16(force,0x10,77);slot(0x158,77,ruler);unsigned short saved_city=word(goal,0x4E);put16(goal,0x4E,9);
        auto attempt=[&](unsigned castle) {
            siege_castle_hex=castle;*p=saved;memcpy(army+0x2C,order,sizeof(order));
            p->campaign=true;p->city=9;p->credit=true;p->facility=0;p->build_retry_day=0;
            return try_build(army,*p);
        };
        check(hostile_city(army,9),"siege-ground fixture goal is hostile");
        check(!attempt(107) && !attempt(110) && !attempt(111) && !p->facility,"2026-12-09: the retired siege ring builds nothing (try_build is band only)");
        Obj saved_owner=goal_owner,own=object(2);putptr(own,0,pointer(force,0));put16(own,0x10,2);goal_owner=own;
        check(!attempt(110),"mission_v2: without a hostile goal castle the army builds nothing");goal_owner=saved_owner;
        *reinterpret_cast<short *>(ruler+0x180)=20;
        check(!attempt(107),"a 건설 5 ruler keeps the siege-ground range (no builder exception)");
        mod_features.mission_v2=false;
        put16(force,0x10,saved_ruler);put16(goal,0x4E,saved_city);functions[0x22F190]=saved_hex;*p=saved;memcpy(army+0x2C,order,sizeof(order));
    }
    legal_facilities = (1u<<4)|(1u<<7)|(1u<<3);
    // 2026-12-09: try_build is band only; the continue path below starts from a fort order the layer would write
    check(set_build(army,4,105),"set_build writes a fort order");
    p->facility=4;p->construction_hex=105;p->credit=false;p->build_chain=true;p->built_once=true;p->finished_build=false;
    check(!p->credit && army[0x37]==8 && army[0x38]==9 && word(army,0x42)==105,"build consumes one capture and sets native target");
    check(continue_build(army,*p),"keep planned construction before city attack");
    auto tile = table(0xE270,105,48399); put16(tile,0x1A,1); building[0x12]=4; building[0x13]=2; put16(building,0x14,500);
    check(continue_build(army,*p),"unfinished building continues");
    put16(building,0x14,1000); check(!continue_build(army,*p) && !p->facility,"completed building releases army"); put16(tile,0x1A,0);
    p->credit=true; money=0; check(!try_build(army,*p) && p->credit,"insufficient money does not issue building"); money=10000;
    fixture_day+=10;legal_facilities=~0u;
    p->facility=0;p->credit=false;p->build_chain=true;
    army[0x37]=4; army[0x38]=5; p->credit=false;
    check(apply_priority(army,nullptr,nullptr) && p->build_chain && army[0x37]!=11,"temporarily blocked captured-base construction cannot fall through into native retreat");
    Obj node=object(1); cut_available=true;
    check(first_army_node(node,node,army)==1,"army decision returns success for player cut");
    cut_available=false;
    Obj troops2=object(1); put16(troops2,0x14,8); put16(troops2,0x16,1); slot(0x7F8D8,2,troops2);
    put16(army,0x58,2); army[0x37]=4; army[0x38]=5;
    memset(&progress[1],0,sizeof(progress[1])); center[0x14]=3;
    check(belongs_to_troops(army,troops2) && !belongs_to_troops(ai_enemy,troops2),
          "troop membership resolves object identity despite shared state fields");
    BIND(0x69AB0,mock_city_capture);
    check(city_node(node,node,troops2)==1 && army[0x46]!=6,
          "2026-12-09: city hook observes capture; the retired capture build starts no 투석대");
    BIND(0x69AB0,mock_original);
    // A new operation after the previous construction test. Target city 9
    // remains the strategic goal even when native construction changes action.
    put16(goal,0x4E,9);put16(troops2,0x16,9);put16(troops2,0x14,10);put16(army,0x16,6000);
    memset(&progress[1],0,sizeof(progress[1]));*reinterpret_cast<unsigned *>(army+0x1F0)=0;p=observe_capture(army);remember_campaign(army,*p);
    check(p->campaign && p->city==9,"offensive goal remembered independently of construction action");
    Obj region1=object(110),region2=object(120);region1[0x14]=3;region2[0x14]=3;
    slot(0xE270,110,region1);slot(0xE270,120,region2);
    Obj area1=object(1),area2=object(1);put16(area1,0x3A,110);put16(area2,0x3A,120);
    tile_areas[region1]=area1;tile_areas[region2]=area2;
    slot(0x6CAF0,1,area);slot(0x6CAF0,2,area1);slot(0x6CAF0,3,area2);
    Obj city_area=object(4);city_area[0x34]=1;put16(city_area,0x3A,200);slot(0x6CAF0,4,city_area);
    put16(area,0x56,2);area[0x66]=1;
    put16(area1,0x56,1);put16(area1,0x58,3);area1[0x66]=3;
    put16(area2,0x56,2);put16(area2,0x58,4);area2[0x66]=3;
    put16(city_area,0x56,3);city_area[0x66]=1;
    for(unsigned h=100;h<=300;++h) {
        Obj t=table(0xE270,h,48399);if(!valid(t)) {t=object(h);t[0x14]=2;slot(0xE270,h,t);}
        unsigned id=h<110?1:h<120?2:h==200?4:3;put16(t,0x12,id);
        tile_areas[t]=table(0x6CAF0,id,500);
    }

    region_tiles={region1,region2};
    check(campaign_step(army,*p) && p->region_target==110 && word(army,0x2C)==48400 && word(army,0x3A)==110,
          "nearest enemy region chosen before a city attack");
    check(campaign_step(army,*p) && p->region_target==110,"unfinished region mission retained");
    region1[0x14]=2;put16(army,0x2A,110);observe_capture(army);
    check(p->credit,"next captured region grants fresh construction credit");
    p->facility=4;p->construction_hex=105;p->credit=false;p->build_chain=true;   // 2026-12-09: a fort order, as the layer writes it
    put16(tile,0x1A,1);building[0x12]=4;building[0x13]=2;put16(building,0x14,1000);
    check(!continue_build(army,*p) && p->finished_build,"finished construction keeps remembered campaign");
    check(campaign_step(army,*p) && p->region_target==120 && p->city==9,
          "construction completion proceeds to another region instead of returning home");
    region2[0x14]=2;region_tiles.clear();p->region_target=48400;p->facility=0;p->credit=false;p->build_chain=false;p->staging_hex=48400;
    put16(army,0x2A,195);put16(troops2,0x14,10);fixture_day=100;
    check(campaign_step(army,*p) && army[0x37]==4 && word(army,0x3A)==9,
          "no feasible field tasks permit city fallback without any assembly wait");
    fixture_day=120;
    check(campaign_step(army,*p) && army[0x37]==4,"later callback cannot reintroduce a rally hold");
    // Use two additional independent troop groups to verify the order batch
    // can coordinate troops, rather than only members of one native group.
    Obj partners[2];
    for(unsigned j=0;j<2;++j) {
        unsigned id=j+4;Obj mate=object(1);partners[j]=mate;army_ids[mate]=id;mate[0x1A]=100;slot(0x7E838,id,mate);
        mate[0x150]=2;put16(mate,0x12,1);put16(mate,0x16,5000);put16(mate,0x2A,194-j);put16(mate,0x58,3+j);
        Obj troop=object(1);put16(troop,0x14,10);put16(troop,0x16,9);slot(0x7F8D8,3+j,troop);
        auto mp=observe_capture(mate);remember_campaign(mate,*mp);mp->staging_hex=static_cast<unsigned short>(194-j);
    }
    check(campaign_step(army,*p) && army[0x37]==4 && partners[0][0x37]==0 && partners[1][0x37]==0,
          "one army decides independently without forcing other troop groups into an assault batch");
    p->built_once=true;p->finished_build=true;p->return_deadline_day=fixture_day+10;put16(troops2,0x14,7);put16(troops2,0x16,101);
    remember_campaign(army,*p);
    check(p->campaign && word(troops2,0x14)==10 && word(troops2,0x16)==9,
          "construction-triggered return goal is replaced with the remembered enemy city");
    calls=original_nodes;
    check(retreat_node(node,node,army)==1 && original_nodes==calls,
          "completed campaign construction does not enter native return node");
    put16(army,0x16,999);calls=original_nodes;
    check(retreat_node(node,node,army)==2 && original_nodes==calls+1,
          "depleted army retains native retreat behavior");
    remember_campaign(army,*p);check(!p->campaign,"depleted army leaves the assembly roster");
    put16(army,0x16,6000);remember_campaign(army,*p);goal_owner=table(0xDF30,2,51);
    check(!hostile_city(army,9),"captured or friendly city is not a campaign target");
    remember_campaign(army,*p);
    check(!p->campaign,"city capture ends the operation and clears its release state");
    goal_owner=player;remember_campaign(army,*p);
    for(Obj mate:partners)put16(mate,0x16,2999);
    put16(army,0x2A,195);p->region_target=48400;p->facility=0;p->credit=false;p->build_chain=false;p->staging_hex=48400;
    fixture_day=200;
    check(campaign_step(army,*p) && army[0x37]==4,"no field work does not invent an unreachable rally");
    fixture_day=220;
    check(campaign_step(army,*p) && army[0x37]==4 && word(army,0x3A)==9,
          "city fallback remains independent of a twenty-day deadline");
    p->motion_day=fixture_day;
    p->built_once=true;p->finished_build=true;p->return_deadline_day=219;calls=original_nodes;
    check(retreat_node(node,node,army)==1 && original_nodes==calls,
          "healthy army remains useful after construction protection expires");
    {   // 2026-12-08 (user 「군악대를 왜 완공안하고 바로 다른행동하는거야」): a band under way is finished before the original retreat
        std::vector<Progress> saved_progress(progress,progress+501);
        unsigned char saved_army[0x400];memcpy(saved_army,army,sizeof(saved_army));
        const bool saved_morale=mod_features.morale;mod_features.morale=true;
        Obj band=object(120);band[0x12]=7;band[0x13]=static_cast<unsigned char>(army_force(army));put16(band,0x14,400);slot(0x6DA98,120,band);
        mock_clear(army);put16(army,0x16,3000);army[0x37]=9;army[0x38]=0x0B;put16(army,0x3A,120);put16(army,0x42,120);
        memset(p,0,sizeof(*p));observe_capture(army);p->facility=0;p->forced_return=false;
        check(building_own_band(army),"2026-12-08 act 9 on an unfinished own band is a band build");
        calls=original_nodes;
        check(retreat_node(node,node,army)==1 && original_nodes==calls && army[0x37]==9,
              "2026-12-08 a 3,000-soldier band builder skips the original retreat until the band stands");
        put16(band,0x14,1000);
        check(!building_own_band(army),"2026-12-08 a finished band is no build");
        put16(band,0x14,400);army[0x37]=8;army[0x46]=7;
        check(building_own_band(army),"2026-12-08 act 8 with build kind 7 is a band build");
        army[0x37]=9;band[0x12]=4;
        check(!building_own_band(army),"2026-12-08 act 9 on another kind is not a band build");
        band[0x12]=7;put16(army,0x16,999);calls=original_nodes;
        check(retreat_node(node,node,army)==2 && original_nodes==calls+1,"2026-12-08 under 1,000 soldiers the original retreat stands");
        put16(army,0x16,3000);mod_features.morale=false;calls=original_nodes;
        check(retreat_node(node,node,army)==2 && original_nodes==calls+1,"2026-12-08 morale switch off = original retreat");
        slot(0x6DA98,120,nullptr);free(band);mod_features.morale=saved_morale;
        memcpy(army,saved_army,sizeof(saved_army));memcpy(progress,saved_progress.data(),sizeof(progress));
    }
    {   // User decision 2026-10-29: no work must fall through without forty idle days.
        std::vector<Progress> saved_progress(progress,progress+501);
        unsigned char saved_army[0x400];memcpy(saved_army,army,sizeof(saved_army));
        Obj saved_owner=goal_owner;bool saved_alternative=field_alternative;
        goal_owner=table(0xDF30,2,51);field_alternative=false;
        mock_clear(army);mock_action(army,4);mock_target(army,5,9);
        army[0x46]=0;put16(army,0x42,48400);
        memset(p,0,sizeof(*p));observe_capture(army);remember_campaign(army,*p);
        check(word(army,0x16)>3000 && !p->campaign && !p->credit && !p->build_chain &&
              !p->facility && !p->forced_return && !campaign_field_city(army,*p),
              "2026-10-29 healthy retreat fixture has no mod mission or hostile city candidate");
        calls=original_nodes;unsigned alternatives=alternative_calls;
        check(retreat_node(node,node,army)==2 && original_nodes==calls+1 && alternative_calls>alternatives,
              "2026-10-29 healthy army with no work and failed alternatives forwards native retreat result");
        field_alternative=true;calls=original_nodes;alternatives=alternative_calls;
        check(retreat_node(node,node,army)==1 && original_nodes==calls && alternative_calls>alternatives &&
              army[0x37]==1 && army[0x38]==9 && word(army,0x3A)==150,
              "2026-10-29 healthy army with successful native alternative still vetoes retreat");
        goal_owner=saved_owner;field_alternative=saved_alternative;
        memcpy(army,saved_army,sizeof(saved_army));memcpy(progress,saved_progress.data(),sizeof(progress));
    }
    // Continuous construction, actual cap vs no money, ownership/threat gates.
    put16(army,0x2A,101);p->build_center=100;p->build_chain=true;p->cycle_mask=1u<<4;p->credit=false;
    legal_facilities=(1u<<4)|(1u<<7);put16(tile,0x1A,0);region_tiles.clear();
    // 2026-12-09: the captured-base build chain (fort -> band, capacity release) is retired with the old try_build
    p->facility=0;army[0x46]=0;p->credit=false;p->build_chain=false;
    Obj native_builder=object(1);army_ids[native_builder]=6;native_builder[0x1A]=100;slot(0x7E838,6,native_builder);
    native_builder[0x150]=2;put16(native_builder,0x12,1);put16(native_builder,0x2A,101);
    Progress *np=observe_capture(native_builder);check(!np->facility,"idle native unit has no construction assignment");
    native_builder[0x37]=9;native_builder[0x38]=11;native_builder[0x46]=4;
    put16(native_builder,0x42,105);put16(native_builder,0x3A,99);
    Obj partial_fort=object(105);partial_fort[0x12]=4;partial_fort[0x13]=2;put16(partial_fort,0x14,400);slot(0x6DA98,99,partial_fort);
    put16(tile,0x1A,99);
    observe_capture(native_builder);
    check(np->facility==4 && np->built_once,"native construction that starts later is adopted and excluded from rally readiness");
    native_builder[0x37]=4;native_builder[0x38]=5;put16(native_builder,0x3A,9);put16(native_builder,0x2A,104);
    np->facility=0;np->build_chain=false;np->finished_build=true;
    observe_capture(native_builder);
    check(np->facility==4 && np->build_chain && !np->finished_build,
          "native city reset before observation cannot abandon a nearby assigned unfinished facility");
    np->facility=0;np->build_chain=false;put16(native_builder,0x2A,108);observe_capture(native_builder);
    check(!np->facility,"stale construction fields cannot reclaim a distant abandoned building");
    put16(native_builder,0x2A,104);partial_fort[0x13]=1;observe_capture(native_builder);
    check(!np->facility,"retained fields cannot resume a building now owned by the player");
    partial_fort[0x13]=2;partial_fort[0x12]=7;observe_capture(native_builder);
    check(!np->facility,"retained fields cannot adopt a replacement of another facility type");
    partial_fort[0x12]=4;put16(partial_fort,0x14,1000);observe_capture(native_builder);
    check(!np->facility,"a completed facility cannot restart work after native city reset");
    put16(partial_fort,0x14,0);observe_capture(native_builder);
    check(!np->facility,"destroyed construction cannot be reclaimed from stale fields");
    put16(partial_fort,0x14,400);put16(partial_fort,0x10,106);observe_capture(native_builder);
    check(!np->facility,"reused building ID at a different hex cannot be adopted");
    put16(tile,0x1A,0);observe_capture(native_builder);
    check(!np->facility,"missing facility cannot resume an abandoned city-order construction");
    slot(0x6DA98,99,nullptr);slot(0x7E838,6,nullptr);
    Obj wall=object(110);put16(wall,0x10,105);wall[0x12]=10;wall[0x13]=0;put16(wall,0x14,1000);slot(0x6DA98,110,wall);
    p->destroy_id=0;p->obstacle={};p->progress_day=fixture_day;
    cap_reached=true;
    check(!try_destroy(army,*p),"area cap alone never orders neutral demolition");
    mock_action(army,6);mock_target(army,11,110);
    check(cancel_unqualified_neutral_order(army,*p) && army[0x37]!=6,"unqualified neutral demolition already stored in an old save is cancelled");
    cap_reached=false;fixture_day+=100;
    check(!try_destroy(army,*p),"ten turns without oscillation never orders neutral demolition");
    p->campaign=true;p->returning=false;
    for(unsigned i=0;i<10;++i)obstacle_sample(p->obstacle,fixture_day+static_cast<int>(i)*10,101+i%2,200,99-static_cast<int>(i%2),p->progress_day);
    fixture_day+=90;
    check(!try_destroy(army,*p),"nine complete turns of oscillation do not qualify");
    fixture_day+=10;obstacle_sample(p->obstacle,fixture_day,101,200,99,p->progress_day);
    check(try_destroy(army,*p) && army[0x37]==6 && army[0x38]==11 && word(army,0x3A)==110,
          "ten turns of same-goal oscillation select a blocking neutral stonewall");
    check(try_destroy(army,*p) && p->destroy_id==110,"validated neutral demolition remains a native attack mission");
    check(!cancel_unqualified_neutral_order(army,*p),"qualified saved native attack survives the order cancellation guard");
    put16(army,0x2A,104);p->obstacle.count=0;
    check(try_destroy(army,*p),"approaching an already authorized obstacle does not erase its mission");
    put16(army,0x2A,101);
    p->returning=true;check(!try_destroy(army,*p) && !p->destroy_id && army[0x37]!=6,"withdrawal cancels obsolete neutral demolition order");p->returning=false;
    wall[0x13]=2;check(!destructible(army,wall),"own facility cannot be a demolition target");
    wall[0x13]=1;cap_reached=true;
    check(try_destroy(army,*p),"enemy-owned facility still eligible at native area cap");
    check(!cancel_unqualified_neutral_order(army,*p),"neutral order guard never cancels enemy-owned facility attacks");
    p->destroy_id=0;cap_reached=false;p->progress_day=fixture_day;
    fixture_day+=59;check(!try_destroy(army,*p),"legacy enemy facility timeout does not trigger early");
    fixture_day+=1;check(try_destroy(army,*p),"legacy enemy facility timeout unchanged at six turns");
    p->destroy_id=0;wall[0x13]=0;wall[0x12]=3;
    check(!destructible(army,wall),"neutral non-barrier facility is never targeted");wall[0x12]=16;
    check(destructible(army,wall),"neutral iron chain participates in obstacle demolition");
    p->obstacle={};p->campaign=false;put16(army,0x2A,110);put16(human,0x2A,100);
    Obj hit_pair=object(1),hit_source=object(1);putptr(hit_pair,0,hit_source);
    put16(hit_source,0,3);*reinterpret_cast<unsigned *>(hit_source+4)=27;
    put16(hit_pair+8,0,1);*reinterpret_cast<unsigned *>(hit_pair+12)=27;
    slot(0x77428,3,object(3));slot(0x77428,13,object(13));active_formation=table(0x77428,3,20);
    ranged_hits[1]={};apply_actual_damage=false;
    check(combat_apply_damage(nullptr,hit_pair,nullptr)==0x123456789ABCDEF0ull && !ranged_hits[1].present,
          "forecast or cancelled damage forwards native result without recording a hit");
    apply_actual_damage=true;
    check(combat_apply_damage(nullptr,hit_pair,nullptr)==0x123456789ABCDEF0ull && ranged_hits[1].present,
          "actual player active-arrow formation damage records defender identity");
    check(try_destroy(army,*p,true) && p->destroy_id==110,"actual ranged hit enables emergency iron chain demolition without waiting ten turns");
    fixture_day+=11;check(try_destroy(army,*p,true),"authorized firing barrier mission continues during its bounded travel window");
    put16(wall,0x10,115);p->destroy_id=0;
    check(!try_destroy(army,*p),"nearby wall beyond victim is not mistaken for a firing barrier");put16(wall,0x10,105);
    fixture_day+=11;check(!try_destroy(army,*p),"old ranged hit expires after one native turn");
    active_formation=table(0x77428,13,20);ranged_hits[1]={};combat_apply_damage(nullptr,hit_pair,nullptr);
    check(ranged_hits[1].present && try_destroy(army,*p),"actual active water tower ship hit qualifies for neutral chain demolition");
    ranged_hits[1]={};p->destroy_id=0;active_formation=object(1);human[0x1C]=13;
    combat_apply_damage(nullptr,hit_pair,nullptr);
    check(!ranged_hits[1].present,"equipped tower ship on land does not qualify when active formation differs");
    active_formation=table(0x77428,3,20);put16(hit_source,0,2);
    combat_apply_damage(nullptr,hit_pair,nullptr);check(!ranged_hits[1].present,"AI ranged attacker never creates player defensive-wall exception");
    put16(hit_source,0,3);combat_apply_damage(nullptr,hit_pair,nullptr);
    put16(army,0x12,99);check(!ranged_wall(army,wall),"reused defender slot cannot inherit another commander's hit");put16(army,0x12,1);
    p->campaign=true;p->obstacle={};
    for(unsigned i=0;i<11;++i)obstacle_sample(p->obstacle,fixture_day-100+static_cast<int>(i)*10,101+i%2,200,99-static_cast<int>(i%2),p->progress_day);
    ranged_hits[1]={};put16(army,0x2A,101);
    put16(wall,0x14,0);p->destroy_id=110;p->destroy_type=16;p->destroy_owner=0;p->destroy_hex=105;
    check(!try_destroy(army,*p) && !p->destroy_id && p->finished_demolition,
          "destroyed barrier releases mission without directly deleting a facility");
    put16(human,0x2A,0);human[0x1C]=0;
    cap_reached=false;slot(0x6DA98,110,nullptr);p->build_chain=false;p->credit=false;p->facility=0;
    // A group release cannot overwrite a just-selected logistics cut.
    put16(army,0x2A,195);put16(troops2,0x14,10);remember_campaign(army,*p);cut_available=true;
    check(try_cut(army),"player cut is feasible for assembly regression");remember_cut(army,*p);
    check(priority_mission(army,*p),"player cut marks army ineligible for group city assault");
    unsigned saved_goal=word(army,0x3A);mock_clear(army);mock_action(army,4);mock_target(army,5,9);
    check(restore_cut(army,*p) && word(army,0x2C)==104 && word(army,0x3A)==saved_goal,
          "later native order reset restores validated player logistics route in the same decision day");
    cut_available=false;for(Obj mate:partners)put16(mate,0x16,5000);
    auto mp=observe_capture(partners[0]);remember_campaign(partners[0],*mp);mp->staging_hex=word(partners[0],0x2A);
    p->staging_hex=195;
    check(campaign_step(partners[0],*mp) && (dword(army,0x1F0)&8) && word(army,0x2C)==104,
          "independent city fallback cannot overwrite another army logistics mission");
    // Combat-scoped adjacency: same terrain, different actual opponent.
    unsigned char pair[64]={},first[32]={};putptr(pair,0,first);put16(first,0,1);
    *reinterpret_cast<unsigned *>(first+4)=27;put16(pair+8,0,2);*reinterpret_cast<unsigned *>(pair+12)=27;
    combat_pair_scores(pair,nullptr,nullptr);
    check(observed_adjacency>1.119f && observed_adjacency<1.121f,"AI vs AI three full regions use 12 percent in actual pair scope");
    check(!combat_scope.fixed,"combat TLS restored after the native pair evaluation");
    int adj_score=0;
    check(contextual_adjacency(center,2,&adj_score)==1.72f,"screen and unscoped requests retain difficulty bonus");
    put16(pair+8,0,3);combat_pair_scores(pair,nullptr,nullptr);
    check(observed_adjacency==1.72f,"same AI unit facing actual player retains native 24 percent per region");
    put16(pair+8,0,1);combat_pair_scores(pair,nullptr,nullptr);
    check(observed_adjacency==1.72f,"same force or invalid combat pair never enables AI enemy normalization");
    put16(pair+8,0,2);original_adjacency=mock_partial_adjacency;combat_pair_scores(pair,nullptr,nullptr);
    check(observed_adjacency>1.097f && observed_adjacency<1.099f,"partial occupancy is preserved when replacing the regional rate");
    original_adjacency=mock_medium_adjacency;combat_pair_scores(pair,nullptr,nullptr);
    check(observed_adjacency>1.119f && observed_adjacency<1.121f,"AI pair ignores medium or large difficulty settings for its fixed rate");
    put16(pair+8,0,3);combat_pair_scores(pair,nullptr,nullptr);
    check(observed_adjacency==2.064f,"player battle keeps native whole-multiplier medium setting");
    Obj fort=object(100);fort[0x12]=4;fort[0x13]=3;put16(fort,0x14,1000);slot(0x6DA98,100,fort);
    put16(pair+8,0,100);*reinterpret_cast<unsigned *>(pair+12)=11;combat_pair_scores(pair,nullptr,nullptr);
    check(observed_adjacency>1.119f && observed_adjacency<1.121f,"actual AI facility opponent also resolves to its owner");
    fort[0x13]=1;combat_pair_scores(pair,nullptr,nullptr);
    check(observed_adjacency==2.064f,"actual player facility opponent keeps configured adjacency");
    original_adjacency=mock_adjacency;
    {   // build 25953386 conflict 1: native 2B2A90 applies the AI 16/24 percent rate in every mode. User 2026-11-05: AI-vs-AI fixed path stays 4 percent on both builds (intended design); adjacency_native_rate still gives the real native rate for player-battle subtraction.
        put16(pair+8,0,2);*reinterpret_cast<unsigned *>(pair+12)=27;
        Obj cfg=image+GA(GA_1A4AAE8)-0xE58;unsigned saved_e58=dword(cfg,0xE58),saved_l134=dword(cfg,0x134),saved_l28=dword(cfg,0x28);
        auto level=[&](unsigned v){*reinterpret_cast<unsigned *>(cfg+0x134)=v;};
        level(3);combat_pair_scores(pair,nullptr,nullptr);
        check(observed_adjacency>1.119f && observed_adjacency<1.121f && adjacency_native_rate(2)==16,
              "1a4a447d semantics: AI level 3 (special): AI-vs-AI fixed path stays 4 percent (user 2026-11-05), native rate value is 16");
        level(4);combat_pair_scores(pair,nullptr,nullptr);
        check(observed_adjacency>1.119f && observed_adjacency<1.121f && adjacency_native_rate(2)==24,
              "1a4a447d semantics: AI level 4 (ultimate): AI-vs-AI fixed path stays 4 percent (user 2026-11-05), native rate value is 24");
        level(2);combat_pair_scores(pair,nullptr,nullptr);
        check(observed_adjacency>1.119f && observed_adjacency<1.121f && adjacency_native_rate(2)==4,
              "1a4a447d semantics: AI level 2 and below stay at 4 percent");
        level(4);
        check(adjacency_native_rate(player_force())==4,"1a4a447d semantics: the player force never gets the AI rate");
        *reinterpret_cast<unsigned *>(cfg+0xE58)=1;*reinterpret_cast<unsigned *>(cfg+0x28)=3;level(0);
        check(adjacency_native_rate(2)==16,"1a4a447d semantics: with the E58 flag set the level is read from cfg+0x28");
        *reinterpret_cast<unsigned *>(cfg+0xE58)=saved_e58;*reinterpret_cast<unsigned *>(cfg+0x28)=saved_l28;level(saved_l134);
        {   // User 2026-11-05 conditions (1)-(4): old/new build x expert mode on/off x own/other force.
            // E58==0 is expert mode. Native model: old build raises AI 16/24 only when E58!=0, new build in every mode; player 4.
            static Obj model_cfg;
            struct M {static float __fastcall native(Obj,int force,int *score) {
                *score=300;int rate=4;
                if(static_cast<unsigned>(force)!=player_force()) {
                    int lvl=static_cast<int>(dword(model_cfg,0xE58)==0?dword(model_cfg,0x134):dword(model_cfg,0x28));
                    rate=lvl==3?16:lvl>3?24:4;
                }
                return 1.0f+300.0f*static_cast<float>(rate)*0.0001f;}};
            model_cfg=cfg;original_adjacency=M::native;
            unsigned pf=player_force(),af=pf==2?3:2;Obj opt=image+GA(GA_1A49C98);
            unsigned saved4=dword(opt,0x24C),saved5=dword(opt,0x264);
            auto setopt=[&](unsigned v){*reinterpret_cast<unsigned *>(opt+0x24C)=v;*reinterpret_cast<unsigned *>(opt+0x264)=v;};
            expert_combat::Settings st;st.base=100;st.region=10;
            CombatScope saved_scope=combat_scope;
            for(int e58=0;e58<2;e58++)for(int own=0;own<2;own++) {
                *reinterpret_cast<unsigned *>(cfg+0xE58)=e58;level(4);*reinterpret_cast<unsigned *>(cfg+0x28)=4;
                unsigned force=own?pf:af;int sc=0;
                combat_scope={pf,af,false,true,true,true};
                setopt(expert_combat::encode(st));
                float encoded_result=contextual_adjacency(center,static_cast<int>(force),&sc);
                setopt(0);float default_result=contextual_adjacency(center,static_cast<int>(force),&sc);
                float native_rate4=1.12f,native_ai=1.0f+300.0f*(own?4.0f:24.0f)*0.0001f;
                if(e58==0) {   // expert mode
                    check(encoded_result>1.2999f && encoded_result<1.3001f,
                          "expert mode + our adjacency setting: final effect is exactly our setting (no native 16/24 on top), both builds and forces");
                    check(default_result>native_rate4-0.0001f && default_result<native_rate4+0.0001f,
                          "expert mode + default setting: same result as the old build (4 percent), both builds and forces");
                } else {       // not expert mode: native untouched, old and new alike
                    check(encoded_result>native_ai-0.0001f && encoded_result<native_ai+0.0001f &&
                          default_result>native_ai-0.0001f && default_result<native_ai+0.0001f,
                          "non-expert mode keeps the original result (old and new build identical)");
                }
                combat_scope={pf,af,true,false,false,false};
                float fixed_result=contextual_adjacency(center,static_cast<int>(force),&sc);
                check(fixed_result>native_rate4-0.0001f && fixed_result<native_rate4+0.0001f,
                      "AI-vs-AI fixed path stays 4 percent in every build, mode and force");
            }
            *reinterpret_cast<unsigned *>(cfg+0xE58)=saved_e58;*reinterpret_cast<unsigned *>(cfg+0x28)=saved_l28;level(saved_l134);
            combat_scope=saved_scope;*reinterpret_cast<unsigned *>(opt+0x24C)=saved4;*reinterpret_cast<unsigned *>(opt+0x264)=saved5;
        }
        original_adjacency=mock_adjacency;
    }
    // Demo has a loaded context with controlling-force byte 0. It still runs
    // computer construction/campaign work, but has no player logistics target.
    Obj saved_player=player,context=pointer(root,0x871E8);
    check(!computer_army(human),"normal play continues to exclude the human force");
    player=object(0);context[0x3A]=0;
    check(observer_mode() && computer_army(army) && computer_army(human),
          "explicit zero controlling force recognizes all valid demo armies as computer");
    calls=native_cuts;cut_available=true;
    check(!try_cut(army) && native_cuts==calls,"demo never invokes player logistics search without a player");
    check(!restore_cut(army,*p) && !priority_mission(army,*p),"old player cut does not reserve a demo army");
    cut_available=false;cap_reached=false;legal_facilities=~0u;money=10000;
    put16(army,0x2A,101);army[0x37]=4;army[0x38]=5;army[0x46]=0;put16(army,0x42,48400);
    memset(&progress[1],0,sizeof(progress[1]));center[0x14]=3;
    p=observe_capture(army);center[0x14]=2;observe_capture(army);
    check(p->credit,"demo region capture grants credit");
    check(!try_build(army,*p) && !p->facility,"2026-12-09: the demo capture starts no retired build");
    put16(pair+8,0,2);*reinterpret_cast<unsigned *>(pair+12)=27;combat_pair_scores(pair,nullptr,nullptr);
    check(observed_adjacency>1.119f && observed_adjacency<1.121f,"demo AI battle uses four percent per full region");
    put16(pair+8,0,3);combat_pair_scores(pair,nullptr,nullptr);
    check(observed_adjacency>1.119f && observed_adjacency<1.121f,"formerly human force is AI when demo has no controlling player");
    check(!combat_scope.fixed && contextual_adjacency(center,2,&adj_score)==1.72f,
          "demo restores combat scope and keeps screen calculation native");
    context[0x3A]=52;
    check(!observer_mode() && !computer_army(army),"invalid controlling-force value is not mistaken for demo");
    combat_pair_scores(pair,nullptr,nullptr);
    check(observed_adjacency==1.72f,"unknown control context preserves native battle adjacency");
    putptr(root,0x871E8,nullptr);
    check(!observer_mode() && !computer_army(army),"missing game context cannot enable demo commands");
    putptr(root,0x871E8,context);context[0x3A]=1;player=saved_player;
    check(!computer_army(human) && computer_army(army),"returning from demo restores human order exclusion");
    {   // tribe_hands_off (user 2026-11-22): the five tribes 46..50 are never computer armies; bandits (51) are unchanged.
        const unsigned char saved_force=army[0x150];
        for(unsigned f=46;f<=50;++f) {army[0x150]=static_cast<unsigned char>(f);check(!computer_army(army) && !computer_side_force(f),"tribe armies keep the original orders");}
        army[0x150]=51;check(computer_army(army) && computer_side_force(51),"bandit armies stay computer armies");
        army[0x150]=45;check(computer_army(army) && computer_side_force(45),"regular force 45 stays a computer army");
        army[0x150]=saved_force;
        check(tribe_force_id(46) && tribe_force_id(50) && !tribe_force_id(45) && !tribe_force_id(51),"tribe range is exactly 46..50");
    }
    // Late-loaded friendly region is a construction opportunity without
    // inventing a capture, and released groups must recheck regional work.
    Obj recovery=object(1);army_ids[recovery]=7;recovery[0x1A]=100;slot(0x7E838,7,recovery);
    recovery[0x150]=2;put16(recovery,0x12,1);put16(recovery,0x16,6000);
    put16(recovery,0x58,7);put16(recovery,0x2A,101);
    Obj recovery_troops=object(1);put16(recovery_troops,0x14,10);put16(recovery_troops,0x16,9);slot(0x7F8D8,7,recovery_troops);
    auto rp=observe_capture(recovery);remember_campaign(recovery,*rp);
    check(rp->campaign && !rp->credit,"late-loaded offensive unit has a goal without fictitious capture credit");
    prepare_local_build(recovery,*rp);
    check(rp->build_chain && !rp->credit,"friendly offensive region permits a fresh native construction review");
    {   // [combat] mission_v2 (2026-10-21): passing a friendly region away from the castle builds nothing,
        // and a native order on the troops' hostile goal city counts as on-mission.
        Progress saved=*rp;mod_features.mission_v2=true;
        rp->build_chain=false;rp->credit=false;rp->work_reviewed_center=48400;prepare_local_build(recovery,*rp);
        check(!rp->build_chain && !rp->credit,"mission_v2: a friendly region far from the siege castle grants no construction");
        {   // user 2026-11-01: own ground within ten hexes of the hostile castle (was eight).
            auto saved_hex=functions[0x22F190];BIND(0x22F190,mock_siege_castle_hex);
            // Earlier cases left siege facilities in this region; hide them for this opportunity check.
            std::vector<std::pair<Obj,unsigned char>> owners;std::vector<std::pair<unsigned,unsigned char>> plans;
            for(unsigned i=1;i<=3000;++i) {Obj b=table(0x6DA98,i,3000);if(valid(b) && b[0x13]) {owners.push_back({b,b[0x13]});b[0x13]=0;}}
            for(unsigned i=1;i<=500;++i)if(progress[i].facility && &progress[i]!=rp) {plans.push_back({i,progress[i].facility});progress[i].facility=0;}
            siege_castle_hex=word(recovery,0x2A)+11;rp->build_chain=false;rp->work_reviewed_center=48400;prepare_local_build(recovery,*rp);
            bool beyond=rp->build_chain;
            siege_castle_hex=word(recovery,0x2A)+10;rp->build_chain=false;rp->work_reviewed_center=48400;prepare_local_build(recovery,*rp);
            check(!beyond && rp->build_chain,"mission_v2: own ground ten hexes from the castle is a build opportunity, eleven is not");
            for(auto &o:owners)o.first[0x13]=o.second;
            for(auto &f:plans)progress[f.first].facility=f.second;
            rp->build_chain=false;functions[0x22F190]=saved_hex;
        }
        unsigned char a37=recovery[0x37],a38=recovery[0x38];unsigned short a3a=word(recovery,0x3A);
        recovery[0x37]=4;recovery[0x38]=5;put16(recovery,0x3A,9);
        bool on=native_on_mission(recovery);put16(recovery,0x3A,8);bool off=native_on_mission(recovery);
        check(on==hostile_city(recovery,9) && !off,"mission_v2: only an attack on the troops' own goal city is on-mission");
        recovery[0x37]=a37;recovery[0x38]=a38;put16(recovery,0x3A,a3a);
        // Option B: a stationary army attacking a hostile city is besieging and is not sent home.
        Progress siege_state=*rp;rp->forced_return=false;rp->motion_day=fixture_day-60;
        recovery[0x37]=4;recovery[0x38]=5;put16(recovery,0x3A,9);
        if(hostile_city(recovery,9)) {campaign_individual_priority(recovery,*rp);
            check(!rp->forced_return && rp->motion_day==fixture_day,"mission_v2: a castle assault never triggers the forty-day stationary retreat");}
        recovery[0x37]=a37;recovery[0x38]=a38;put16(recovery,0x3A,a3a);*rp=siege_state;
        {   // build 25953386 conflict 2: the original 27D490 sends a member against a hostile foothold/watchtower (action 6, kind 11).
            Obj tr=table(0x7F8D8,word(recovery,0x58),500);unsigned short saved_mode=word(tr,0x14);put16(tr,0x14,8);
            unsigned own=army_force(recovery),enemy=own==1?2:1;
            Obj fortress=object(150);fortress[0x13]=static_cast<unsigned char>(enemy);slot(0x6DA98,150,fortress);
            recovery[0x37]=6;recovery[0x38]=11;put16(recovery,0x3A,150);
            check(native_fort_assault(recovery) && native_on_mission(recovery),"mission_v2: action 6 kind 11 against a hostile foothold is an original mission");
            fortress[0x13]=static_cast<unsigned char>(own);
            check(!native_fort_assault(recovery),"mission_v2: a friendly foothold is no mission");
            fortress[0x13]=static_cast<unsigned char>(enemy);recovery[0x37]=9;
            check(!native_fort_assault(recovery),"mission_v2: the mod's own destroy order (action 9) is not an original mission");
            recovery[0x37]=6;put16(tr,0x14,1);
            check(!native_fort_assault(recovery),"mission_v2: a non-attacking troop is not on mission");
            put16(tr,0x14,8);put16(recovery,0x3A,0);
            check(!native_fort_assault(recovery),"mission_v2: target zero is not a mission");
            put16(recovery,0x3A,150);
            Progress fort_state=*rp;rp->forced_return=false;rp->motion_day=fixture_day-60;
            campaign_individual_priority(recovery,*rp);
            check(!rp->forced_return && rp->motion_day==fixture_day,"mission_v2: a foothold assault never triggers the forty-day stationary retreat");
            *rp=fort_state;slot(0x6DA98,150,nullptr);put16(tr,0x14,saved_mode);
            recovery[0x37]=a37;recovery[0x38]=a38;put16(recovery,0x3A,a3a);
        }
        mod_features.mission_v2=false;*rp=saved;
        // ai_max_aggression: the behaviour-tree "AI setting stage == n" condition answers as stage 4 only.
        mod_features.ai_max_aggression=true;int stage[1]={4},low[1]={1};
        check(bt_condition(0x73,0,nullptr,nullptr,stage,1)==1 && bt_condition(0x73,0,nullptr,nullptr,low,1)==0,
            "ai_max_aggression: stage condition reads as 궁극(4)");
        mod_features.ai_max_aggression=false;
    }
    army[0x46]=0;army[0x37]=4;progress[1].facility=0;put16(army,0x42,48400);
    cap_reached=false;legal_facilities=1u<<4;money=10000;cut_available=false;
    legal_facilities=(1u<<6)|(1u<<4)|(1u<<7)|(1u<<3);rp->facility=0;rp->build_chain=true;rp->cycle_mask=0;
    check(!try_build(recovery,*rp) && !rp->facility,"2026-12-09: the retired siege order (투석대 > 요새 > 군악대 > 진) starts nothing");
    pause_assembly(*rp);
    check(rp->staging_hex==48400,"construction keeps no artificial staging marker");
    rp->facility=0;rp->build_chain=false;rp->credit=false;recovery[0x46]=0;put16(recovery,0x42,48400);
    for(Obj mate:partners)put16(mate,0x2A,0);
    put16(recovery,0x2A,195);region1[0x14]=3;region_tiles={region1};
    progress[1].region_target=48400;
    check(campaign_step(recovery,*rp) && rp->region_target==110 && recovery[0x37]==1 && word(recovery,0x48)<48400,
          "native ring excluding its center still produces exact regional movement and next step");
    rp->region_target=48400;progress[1].region_target=110;
    check(next_region(recovery,*rp,200)==1,"sole ally-reserved center receives cooperative occupation instead of waiting");
    check(campaign_step(recovery,*rp) && recovery[0x37]==1 && rp->region_target==110,
          "reserved region causes active regional movement, never a rally hold");
    progress[1].region_target=48400;rp->region_target=48400;region_available=false;
    check(next_region(recovery,*rp,200)==2,"failed native region path is not mistaken for absence of work");
    region_available=true;region1[0x14]=0;
    check(next_region(recovery,*rp,200)==1 && rp->region_owner==0,"neutral regional centers are also selected before siege");
    put16(recovery,0x2A,110);region1[0x14]=2;observe_capture(recovery);
    check(rp->credit,"captured neutral mission grants construction review credit");
    rp->credit=false;rp->build_chain=false;rp->region_target=48400;put16(recovery,0x2A,195);
    region1[0x14]=3;region_available=false;
    Obj home=object(200);put16(home,0x12,4);tile_areas[home]=city_area;home[0x14]=2;slot(0xE270,200,home);
    fixture_day+=20;field_alternative=true;
    check(campaign_step(recovery,*rp,node,node) && !rp->returning && recovery[0x37]==1 && word(recovery,0x3A)==150,
          "blocked original route reconsiders native field work instead of indefinitely holding");
    field_alternative=false;
    region_available=true;region_tiles.clear();rp->returning=false;rp->region_blocked_day=-1;
    recovery[0x37]=13;recovery[0x38]=255;put16(recovery,0x3A,0);mock_clear(recovery);
    put16(recovery,0x16,999);
    check(recover_idle(recovery,*rp) && rp->returning && recovery[0x37]==11 && word(recovery,0x3A)==9,
          "goal-less depleted army immediately receives a friendly return HEX");
    recovery[0x37]=4;recovery[0x38]=5;put16(recovery,0x3A,9);
    check(recover_idle(recovery,*rp) && recovery[0x37]==11 && word(recovery,0x3A)==9,
          "later native city order cannot erase a validated recovery return");
    {   // A gate home uses the original gate-retreat form (action 12, kind 6, gate number) (2026-10-22).
        unsigned short saved_base=word(origin,0x4E);put16(origin,0x4E,54);rp->returning=false;
        recovery[0x37]=13;recovery[0x38]=255;put16(recovery,0x3A,0);mock_clear(recovery);
        check(recover_idle(recovery,*rp) && recovery[0x37]==12 && recovery[0x38]==6 && word(recovery,0x3A)==3,
              "return to a gate home writes action 12 / gate kind 6 / gate number");
        put16(origin,0x4E,saved_base);rp->returning=false;
        recovery[0x37]=13;recovery[0x38]=255;put16(recovery,0x3A,0);mock_clear(recovery);
        check(recover_idle(recovery,*rp) && recovery[0x37]==11 && word(recovery,0x3A)==9,"city home keeps the city return form");
    }
    home[0x14]=3;
    check(!recover_idle(recovery,*rp),"a captured origin cannot remain a return destination");
    home[0x14]=2;rp->returning=false;put16(recovery,0x16,6000);
    recovery[0x37]=13;recovery[0x38]=255;put16(recovery,0x3A,0);mock_clear(recovery);
    rp->motion_day=fixture_day;
    check(!recover_idle(recovery,*rp),"fresh stationary army is not immediately retargeted");
    put16(partners[0],0x16,5000);put16(partners[0],0x2A,194);partners[0][0x37]=4;partners[0][0x38]=5;
    fixture_day+=10;
    check(!recover_idle(recovery,*rp) && rp->campaign && rp->city==9 && word(recovery_troops,0x16)==9,
          "one stationary turn joins a nearby healthy ally's offensive city goal");
    check(recovery[0x37]!=4,"joining a strategic goal does not issue an immediate city assault");
    recovery[0x38]=9;put16(recovery,0x3A,195);rp->motion_day=fixture_day-100;
    check(!recover_idle(recovery,*rp),"valid HEX command does not trigger idle recovery timers");
    recovery[0x38]=255;put16(recovery,0x3A,0);put16(recovery,0x2C,196);
    check(!recover_idle(recovery,*rp),"a valid movement waypoint is not treated as idle");
    mock_clear(recovery);put16(partners[0],0x16,2999);put16(partners[1],0x16,2999);
    put16(army,0x16,2999);rp->motion_day=fixture_day-20;
    check(!recover_idle(recovery,*rp) && !rp->returning,"healthy army is never sent home just because two idle turns elapsed");
    put16(recovery,0x2A,200);
    check(!recover_idle(recovery,*rp) && !rp->returning,"reaching home releases recovery to the native controller");
    put16(recovery,0x2A,195);home[0x14]=3;recovery[0x38]=255;put16(recovery,0x3A,0);
    check(!recover_idle(recovery,*rp),"no safe origin leaves native handling in control");
    home[0x14]=2;put16(partners[0],0x16,5000);put16(partners[0],0x58,7);
    partners[0][0x37]=4;partners[0][0x38]=5;put16(recovery_troops,0x16,7);
    rp->returning=false;rp->motion_day=fixture_day-20;
    check(!recover_idle(recovery,*rp) && word(recovery_troops,0x16)==7,
          "active shared troop member blocks retargeting and keeps its strategic goal unchanged");
    put16(partners[0],0x58,3);
    home[0x14]=2;slot(0x7E838,7,nullptr);
    // Regression: old CC560(center,1) misses the center. Also reproduce the
    // user's saved action 13 / HEX / empty route without an elapsed timer.
    for(Obj mate:partners)put16(mate,0x2A,0);
    region1[0x14]=3;region2[0x14]=2;region_tiles={region1};
    Obj active=object(1);army_ids[active]=8;active[0x1A]=100;slot(0x7E838,8,active);active[0x150]=2;
    put16(active,0x12,1);put16(active,0x16,8000);put16(active,0x58,8);put16(active,0x2A,195);
    Obj active_troops=object(1);put16(active_troops,0x14,10);put16(active_troops,0x16,9);slot(0x7F8D8,8,active_troops);
    active[0x37]=13;active[0x38]=9;put16(active,0x3A,195);mock_clear(active);
    auto ap=observe_capture(active);remember_campaign(active,*ap);
    check(!mock_region(nullptr,active,region1,1,0,1),"faithful native ring cannot choose its excluded anchor center");
    progress[1].region_target=48400;cap_reached=false;cut_available=false;money=10000;legal_facilities=~0u;
    bool active_changed=apply_priority(active,node,node);
    check(active_changed && active[0x37]==1 && word(active,0x3A)==110 && word(active,0x48)<48400,
          "saved eight-thousand-soldier HEX hold immediately becomes active region movement without waiting");
    put16(active,0x2A,110);region1[0x14]=2;observe_capture(active);
    check(ap->credit && word(active,0x2A)==110,"regional movement reaches its center and records observed ownership change");
    apply_priority(active,node,node);   // 2026-12-09: the occupation build (투석대 first) is retired
    ap->facility=0;ap->credit=false;ap->build_chain=false;active[0x46]=0;put16(active,0x42,48400);
    region2[0x14]=3;region_tiles={region1,region2};
    check(campaign_step(active,*ap) && ap->region_target==120 && active[0x37]==1,
          "completed regional work continues to another center without a rally or return");
    ap->region_target=48400;region1[0x14]=3;region_tiles={region1};
    put16(active,0x2A,101);
    unsigned char prior_order[0x34];memcpy(prior_order,active+0x2C,sizeof(prior_order));
    wrong_waypoint=true;
    check(!assign_region(active,*ap,110) && !memcmp(prior_order,active+0x2C,sizeof(prior_order)),
          "a successful planner with a different waypoint is rejected and original orders restored");
    wrong_waypoint=false;path_available=false;
    check(!assign_region(active,*ap,110) && !memcmp(prior_order,active+0x2C,sizeof(prior_order)),
          "missing native next step cannot be reported as an active region mission");
    path_available=true;region_tiles.clear();slot(0x7E838,8,nullptr);
    campaign_revision_tests();
    campaign_support_tests();
    campaign_operation_tests();
    // Wall prohibition identifies the actor, not the tile owner. Human walls
    // and every non-wall facility retain the exact native permission result.
    Obj ai_force=table(0xDF30,2,51),earth=object(9),stone=object(10);
    slot(0x73958,9,earth);slot(0x73958,10,stone);slot(0xDF30,1,player);
    original_build_permission=mock_build_permission;enabled=1;
    calls=build_permission_calls;
    check(!build_permission(ai_force,center,earth,7) && build_permission_calls==calls,
          "AI earthen wall denied before native candidates or construction validation");
    check(!build_permission(ai_force,center,stone,7) && build_permission_calls==calls,
          "AI stone wall denied without calling original eligibility");
    check(build_permission(player,center,earth,7) && build_permission_calls==calls+1,
          "player earthen wall eligibility is forwarded");
    check(permission_force==player && permission_tile==center && permission_definition==earth && permission_policy==7,
          "human construction forwards force tile definition and fourth argument exactly");
    check(!build_permission(player,center,stone,0),"human illegal stone wall remains illegal under native rules");
    check(build_permission(player,center,stone,7),"player legal stone wall remains buildable");
    mod_features.ai_build_control=false; // Existing non-wall baseline keeps the stage 1 bans off.
    for(unsigned facility:{4u,7u,3u,11u,12u,14u,13u})
        check(build_permission(ai_force,center,table(0x73958,facility,30),7),"AI non-wall native eligibility preserved");
    check(!build_permission(ai_force,center,table(0x73958,6,30),7),"2026-12-09: AI 투석대 refused whatever the switches");
    center[0x14]=1;
    check(!build_permission(ai_force,center,earth,7),"AI wall stays blocked on a player-owned tile");
    center[0x14]=2;
    check(build_permission(player,center,earth,7),"human wall forwarding does not depend on tile ownership");
    Obj unregistered_force=object(51);
    check(build_permission(unregistered_force,center,earth,7),"unknown force cannot be mistaken for AI");
    Obj wall_context=pointer(root,0x871E8);wall_context[0x3A]=0;Obj normal_player=player;player=object(0);
    check(!build_permission(ai_force,center,earth,7) && !build_permission(normal_player,center,stone,7),
          "explicit observer mode blocks walls for every actual AI force");
    wall_context[0x3A]=52;
    check(build_permission(ai_force,center,earth,7),"invalid control context preserves native wall eligibility");
    putptr(root,0x871E8,nullptr);
    check(build_permission(ai_force,center,stone,7),"missing context does not block construction on guessed control state");
    putptr(root,0x871E8,wall_context);wall_context[0x3A]=1;player=normal_player;enabled=0;
    check(build_permission(ai_force,center,earth,7),"disabled policy safely forwards native wall eligibility");enabled=1;
    Obj wall_builder=object(1);army_ids[wall_builder]=9;wall_builder[0x1A]=100;slot(0x7E838,9,wall_builder);
    wall_builder[0x150]=2;put16(wall_builder,0x12,1);put16(wall_builder,0x16,5000);
    put16(wall_builder,0x58,2);put16(wall_builder,0x2A,101);
    wall_builder[0x37]=8;wall_builder[0x38]=9;wall_builder[0x46]=9;put16(wall_builder,0x42,105);
    auto wp=observe_capture(wall_builder);wp->campaign=true;wp->city=9;
    check(cancel_wall_order(wall_builder,*wp) && !wp->facility && wall_builder[0x46]==0 &&
          wall_builder[0x37]==13 && wp->campaign && wp->city==9,
          "existing AI wall travel order cancelled without discarding its offensive city");
    wall_builder[0x37]=9;wall_builder[0x46]=10;put16(wall_builder,0x42,105);
    check(cancel_wall_order(wall_builder,*wp),"existing AI stone wall construction order cancelled");
    wall_builder[0x150]=1;wall_builder[0x37]=8;wall_builder[0x46]=9;
    check(!cancel_wall_order(wall_builder,*wp) && wall_builder[0x37]==8 && wall_builder[0x46]==9,
          "player wall order is never cancelled");
    wall_builder[0x150]=2;wall_builder[0x46]=4;
    check(!cancel_wall_order(wall_builder,*wp),"AI fortress order is never cancelled");
    wall_builder[0x37]=4;wall_builder[0x46]=9;
    check(!cancel_wall_order(wall_builder,*wp),"stale wall field cannot cancel a city attack");
    check(!set_build(wall_builder,9,105) && !set_build(wall_builder,10,105),
          "mod direct build setter independently rejects AI walls");
    Obj neutral_wall=object(1);neutral_wall[0x12]=9;neutral_wall[0x13]=0;put16(neutral_wall,0x14,1000);put16(neutral_wall,0x10,105);
    check(destructible(wall_builder,neutral_wall),"neutral earthen wall destruction remains available");
    neutral_wall[0x12]=10;check(destructible(wall_builder,neutral_wall),"neutral stone wall destruction remains available");
    neutral_wall[0x13]=1;check(destructible(wall_builder,neutral_wall),"hostile player wall destruction remains available");
    {   // local340 / stage 1 (2026-11-30 combat redesign): ai_build_control bans 투석대 and every trap from every computer build,
        // siege_no_watchtower the watchtower; the original camp of a computer 61F10 group is refused (camp gate); our own 공성군세
        // builds are no longer stopped (siege_no_build retired).
        const unsigned char saved37=wall_builder[0x37],saved46=wall_builder[0x46];const unsigned short saved42=word(wall_builder,0x42);
        const Progress saved_p=*wp;
        for(unsigned k:{5u,17u})if(!valid(table(0x73958,k,30)))slot(0x73958,k,object(k));
        auto def=[](unsigned k) {return table(0x73958,k,30);};
        check(!mod_features.ai_build_control,"stage 1: ban switch default off in code");
        for(unsigned k:{13u,17u})check(build_permission(ai_force,center,def(k),7),"stage 1: switches off = original trap permission");
        for(unsigned k:{5u,6u})check(!build_permission(ai_force,center,def(k),7),"2026-12-09: computer 망루·투석대 refused whatever the switches");
        mod_features.ai_build_control=true;calls=build_permission_calls;
        check(!build_permission(ai_force,center,def(6),7) && build_permission_calls==calls,"stage 1: computer catapult refused before the original permission");
        check(build_permission(player,center,def(6),7),"stage 1: player catapult keeps the original answer");
        for(unsigned k:{11u,12u,13u,14u,17u})check(!build_permission(ai_force,center,def(k),7),"stage 1: computer trap refused");
        check(!build_permission(ai_force,center,def(5),7),"local340: computer watchtower refused");
        for(unsigned k:{3u,4u,7u})check(build_permission(ai_force,center,def(k),7),"stage 1: camp, fort and band keep the original answer");
        check(build_permission(player,center,def(13),7),"stage 1: player trap keeps the original answer");
        enabled=0;check(build_permission(ai_force,center,def(6),7),"stage 1: combat AI off = original permission");enabled=1;
        check(!set_build(wall_builder,6,105) && !set_build(wall_builder,5,105) && !set_build(wall_builder,17,105),
              "stage 1: set_build refuses banned kinds for a computer army");
        wall_builder[0x37]=8;wall_builder[0x46]=6;put16(wall_builder,0x42,105);wp->facility=6;
        check(cancel_banned_build_order(wall_builder,wp) && !wp->facility && wall_builder[0x46]==0 && wall_builder[0x37]==13,
              "stage 1: a computer army's catapult order is taken back");
        wall_builder[0x37]=9;wall_builder[0x46]=12;
        check(cancel_banned_build_order(wall_builder,wp),"stage 1: a trap continue order is taken back");
        wall_builder[0x37]=8;wall_builder[0x46]=4;
        check(!cancel_banned_build_order(wall_builder,wp) && wall_builder[0x37]==8 && wall_builder[0x46]==4,"stage 1: a fort order is kept");
        wall_builder[0x150]=1;wall_builder[0x46]=6;
        check(!cancel_banned_build_order(wall_builder,wp) && wall_builder[0x46]==6,"stage 1: the player's catapult order is kept");
        wall_builder[0x150]=2;
        // wp is a campaign army (its group attacks city 9): its fort order stays (siege_no_build retired).
        wall_builder[0x37]=8;wall_builder[0x46]=4;wp->campaign=true;
        check(!cancel_banned_build_order(wall_builder,wp) && wall_builder[0x37]==8,"stage 1: a 공성군세's fort order is kept");
        {   // 2026-12-06 combat unification stage 1 (COMBAT_REDESIGN 10.9): the mod build ledger and the retired computer writers
            const bool saved_control=mod_features.ai_build_control;mod_features.ai_build_control=true;mod_build_ledger::rule_on=true;
            const unsigned char s37=wall_builder[0x37],s46=wall_builder[0x46];const unsigned short s42=word(wall_builder,0x42);
            const unsigned ch=fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F830))(center);
            unsigned char saved_class[3];for(unsigned i=0;i<3;++i) {saved_class[i]=def(3u+(i==2?4u:i))[0x2C];def(3u+(i==2?4u:i))[0x2C]=2;}   // camp 3, fort 4, band 7: military class
            mod_build_ledger::adopted_root=nullptr;wall_builder[0x37]=4;   // a fresh world, nothing pending for this army
            for(unsigned k:{3u,4u,7u})check(!build_permission(ai_force,center,def(k),7),"10.9: an original computer camp, fort or band outside the ledger is refused");
            check(build_permission(player,center,def(4),7),"10.9: the player's fort keeps the original answer");
            ++build_unlock_scope;check(build_permission(ai_force,center,def(4),7),"10.9: the mod's own site check (build_unlock_scope) is not refused");--build_unlock_scope;
            mod_build_ledger::note(wall_builder,4,ch);
            check(build_permission(ai_force,center,def(4),7),"10.9: a fort the mod ordered passes the daily and arrival re-check");
            check(!build_permission(ai_force,center,def(3),7),"10.9: another kind on the same hex stays refused");
            enabled=0;check(build_permission(ai_force,center,def(3),7),"10.9: combat AI off = original permission");enabled=1;
            mod_build_ledger::adopted_root=nullptr;   // a load: the ledger starts again and adopts the pending computer orders
            wall_builder[0x37]=8;wall_builder[0x46]=7;put16(wall_builder,0x42,static_cast<unsigned short>(ch));
            check(build_permission(ai_force,center,def(7),7),"10.9: a computer band order pending at load is adopted and keeps going");
            mod_build_ledger::retire_old_writers=true;
            wall_builder[0x37]=4;wall_builder[0x46]=0;put16(wall_builder,0x42,48400);
            const Progress kept=*wp;wp->credit=true;wp->build_chain=true;wp->facility=0;
            check(!try_build(wall_builder,*wp) && !wp->facility && wall_builder[0x37]==4,"10.9: a computer army's capture-credit build is retired");
            *wp=kept;mod_build_ledger::retire_old_writers=false;
            wall_builder[0x37]=s37;wall_builder[0x46]=s46;put16(wall_builder,0x42,s42);
            for(unsigned i=0;i<3;++i)def(3u+(i==2?4u:i))[0x2C]=saved_class[i];
            mod_build_ledger::rule_on=false;mod_build_ledger::adopted_root=nullptr;mod_features.ai_build_control=saved_control;
        }
        {   // 2026-12-07 army_mod_label: the journal of one army and its label text
            mod_features.army_mod_label=true;
            const unsigned id=army_id(wall_builder);
            wchar_t text[2048];
            check(id && army_journal::describe(id,text,2048) && wcsstr(text,L"불러오기 전 출진"),"army label: no departure record = 불러오기 전 출진");
            {army_journal::Reason why(L"모드 편성(시험)");army_journal::origin(wall_builder,army_journal::reason);}
            for(unsigned i=0;i<8;++i)army_journal::note(wall_builder,L"판단 %u",i);
            check(army_journal::describe(id,text,2048) && wcsstr(text,L"출진: 모드 편성(시험)") && !wcsstr(text,L"판단 1\n") &&
                  wcsstr(text,L"판단 2") && wcsstr(text,L"판단 7"),"army label: the reason and the last six decisions (older ones drop)");
            const unsigned char s37=wall_builder[0x37];const unsigned short s3a=word(wall_builder,0x3A);
            army_journal::written(wall_builder,order_layer::kLayer,28);army_journal::flush();
            check(army_journal::describe(id,text,2048) && wcsstr(text,L"모드(공성 레이어 · 레이어 이동"),"army label: the order the mod wrote is shown as the mod's");
            put16(wall_builder,0x3A,static_cast<unsigned short>(s3a+1));
            check(army_journal::describe(id,text,2048) && wcsstr(text,L"원작이 다시 씀"),"army label: an order changed after the mod's write is the original's");
            put16(wall_builder,0x3A,s3a);wall_builder[0x37]=s37;
            army_journal::entries[id].root=nullptr;   // a load
            check(army_journal::describe(id,text,2048) && wcsstr(text,L"불러오기 전 출진") && !wcsstr(text,L"최근:"),"army label: a load starts the journal over");
            {   // group kinds: an intercept group's target is a caution-troops id, never a castle
                wchar_t g[128];army_journal::group_text(1,7,g,128);
                check(wcsstr(g,L"요격") && wcsstr(g,L"경계군세 7"),"army label: kind 1 reads +0x16 as a caution-troops id");
                army_journal::group_text(5,22050,g,128);check(wcsstr(g,L"건설") && wcsstr(g,L"(50,100)"),"army label: kind 5 reads a hex");
                const unsigned char s10=wall_builder[0x10];wall_builder[0x10]=2;
                check(army_journal::describe(id,text,2048) && wcsstr(text,L"수송대"),"army label: a transport says so");
                wall_builder[0x10]=s10;
            }
            mod_features.army_mod_label=false;
            check(!army_journal::describe(id,text,2048),"army label: switch off = no text");
        }
        {   // 2026-12-07 band rule: morale <= 70, or <= 80 % of the maximum (100 here), or a cut supply; never on a mountain way
            const unsigned char s1a=wall_builder[0x1A],s26=wall_builder[0x26];unsigned short relays[5];
            for(unsigned i=0;i<5;++i){relays[i]=word(wall_builder,0x2C+i*2);put16(wall_builder,0x2C+i*2,48400);}
            wall_builder[0x26]=2;
            wall_builder[0x1A]=81;check(!band_needed(wall_builder),"band rule: morale 81 of 100, supplied = no band");
            wall_builder[0x1A]=80;check(band_needed(wall_builder),"band rule: morale 80 of 100 (80 %) = band");
            wall_builder[0x1A]=95;wall_builder[0x26]=0;check(band_needed(wall_builder),"band rule: a cut supply = band");
            for(unsigned i=0;i<5;++i)put16(wall_builder,0x2C+i*2,relays[i]);
            wall_builder[0x1A]=s1a;wall_builder[0x26]=s26;
        }
        {   // 2026-12-07 cut test (retake_supplied_without): the foe of force 5 walks its own tiles to its base; a one-hex neck is cut
            // by turning it and its neighbours, a four-hex-wide way is not.
            std::vector<std::pair<unsigned,Obj>> made;
            auto own_tile=[&](unsigned x,unsigned y){const unsigned h=y*220+x;Obj t=object(h);t[0x14]=5;slot(0xE270,h,t);made.push_back({h,t});};
            for(unsigned x=60;x<=72;++x) {own_tile(x,150);if(x!=66)own_tile(x,151);}   // width 2, one hex wide at x = 66
            const CutFoe narrow{150*220+60,150*220+72,5,8000};
            check(retake_supplied_without(narrow,nullptr,0),"cut test: the foe is supplied along its own tiles");
            unsigned turned[7];turned[0]=150*220+66;for(unsigned d=0;d<6;++d)turned[d+1]=sortie::neighbor(turned[0],d);
            check(!retake_supplied_without(narrow,turned,7),"cut test: turning the one-hex neck and its neighbours cuts the foe off");
            std::vector<unsigned> line;
            // (the fixture distance is the hex number difference, so the reach is given in those units)
            check(retake_cut_line_for(narrow,150*220+66,100000,line) && line.size()==1 && line[0]==150*220+66,"cut line: the one-hex neck is the line");
            check(!retake_cut_line_for(narrow,0,0,line),"cut line: a line out of the unit's reach is not taken");
            for(auto &m:made)slot(0xE270,m.first,nullptr);made.clear();
            for(unsigned x=60;x<=72;++x)for(unsigned y=146;y<=154;++y)own_tile(x,y);   // nine hexes wide
            check(retake_supplied_without(narrow,turned,7),"cut test: a wide way stays supplied");
            {std::vector<unsigned> wide;check(!retake_cut_line_for(narrow,150*220+66,100000,wide),"cut line: no line of five hexes or fewer across a nine-hex way");}
            for(auto &m:made)slot(0xE270,m.first,nullptr);
        }
        // original camp gate (61F10 CALLs 64907 / 64912): 11 hexes for a computer army, the real distance otherwise.
        void *saved_rep=functions[0x22FC40];BIND(0x22FC40,mock_representative);fixture_representative=wall_builder;
        put16(wall_builder,0x2A,101);
        check(camp_gate_hook::representative(nullptr)==wall_builder,"stage 1: the watched representative CALL returns the original army");
        check(camp_gate_hook::distance_gate(101,105)==11,"stage 1: camp reservation distance answers 11 for a computer army");
        check(camp_gate_hook::distance_gate(101,105)==4,"stage 1: without the representative CALL just before, the real distance");
        camp_gate_hook::representative(nullptr);
        check(camp_gate_hook::distance_gate(101,120)==19,"stage 1: a real distance over 10 stays as it is");
        camp_gate_hook::representative(nullptr);
        check(camp_gate_hook::distance_gate(102,105)==3,"stage 1: a hex that is not the representative's keeps the real distance");
        {   // no mod progress and a group that is not attacking (after a load): still a computer army, still refused
            wp->campaign=false;wp->siege_unit=false;
            Obj wt=table(0x7F8D8,word(wall_builder,0x58),500);
            const unsigned short saved_mode=word(wt,0x14);
            put16(wt,0x14,0);
            camp_gate_hook::representative(nullptr);
            check(camp_gate_hook::distance_gate(101,105)==11,"stage 1: the camp gate holds for any computer army");
            put16(wt,0x14,saved_mode);
        }
        wall_builder[0x150]=1;camp_gate_hook::representative(nullptr);
        check(camp_gate_hook::distance_gate(101,105)==4,"stage 1: the player's army keeps the real distance");
        wall_builder[0x150]=2;
        camp_gate_hook::failed=true;camp_gate_hook::representative(nullptr);
        check(camp_gate_hook::distance_gate(101,105)==4,"stage 1: a refused gate CALL turns only the camp refusal off");
        check(!build_permission(ai_force,center,def(6),7),"stage 1: the 투석대 ban stays when the camp gate is off");
        camp_gate_hook::failed=false;
        mod_features.ai_build_control=false;camp_gate_hook::representative(nullptr);
        check(camp_gate_hook::distance_gate(101,105)==4,"stage 1: switch off = the real distance");
        functions[0x22FC40]=saved_rep;fixture_representative=nullptr;
        *wp=saved_p;wall_builder[0x37]=saved37;wall_builder[0x46]=saved46;put16(wall_builder,0x42,saved42);
    }
    {   // local351 military_layer / saturated_departures (docs/COMBAT_REDESIGN.md 10): the pure stage rules, and the switch-off, player
        // and stamp cases of the layer's game side (its stages call the original only in-game; not verified here).
        using namespace military_layer_policy;
        check(fall_days(3000,0)==9999 && fall_days(3000,300)==10 && fall_days(3000,301)==10 && fall_days(0,10)==0,"local351: fall days round up, no damage = never");
        check(fort_first(10,0,30000) && !fort_first(9,14999,30000) && fort_first(1,15000,30000) && !fort_first(1,0,0),
              "local351: fort first when the target holds 10+ days or its garrison is half our army or more");
        check(walk_days(0)==0 && walk_days(5)==2 && walk_days(10)==4,"local351: walk estimate 3 hexes a day");
        check(spring_exit(5,2,0)==1 && spring_exit(4,2,19)==0 && spring_exit(0,2,20)==2,"local351: spring ends on buff >= walk + 3 or after 20 days");
        check(fallback(kMarch,false,20) && fallback(kAssault,false,20) && !fallback(kMarch,false,19) && !fallback(kMarch,true,30) &&
              !fallback(kBuild,false,30) && !fallback(kSpring,false,30),"local355: the safety valve only for a moving stage with nobody busy, after two turns still");
        check(engaged(4,4) && engaged(5,0) && !engaged(4,5) && !engaged(1,0) && !engaged(8,1),"local355: a city / gate attack within 4 hexes of the target is busy for the valve");
        check(own_spaced(5) && !own_spaced(4) && !own_spaced(1),"local355: the force's own military sites stand 5 hexes apart");
        check(kSiteCapRange==5 && kOwnSpacing==4,"local357: the site-centred cap counts the force's own capped sites within 5 hexes; own sites stay 5 apart");
        check(sight_radius(0)==3 && sight_radius(64)==3 && sight_radius(65)==6 && sight_radius(74)==6 && sight_radius(75)==9 && sight_radius(84)==9 &&
              sight_radius(85)==12 && sight_radius(120)==12,"2026-12-09: the response sight by the commander's 지력 = 3/6/9/12 (user 「6/9/12/15 -> 3/6/9/12」)");
        check(reachable(0.0f) && reachable(1.0f) && !reachable(1.01f) && !reachable(-1.0f),"local359: respond only to a foe the member reaches within 1순 (71270)");
        check(response_allowed(kMarch,true) && response_allowed(kSpring,true) && response_allowed(kAssault,false) && !response_allowed(kAssault,true) &&
              !response_allowed(kBuild,false),"local359: no response while building, nor in the target region during the assault");
        check(kAssignRange==8 && kReachTries==3,"local359: the response takes hostile armies within 8 hexes of the foe (738A0); at most 3 reach checks");
        check(helm_policy::reach_hexes(0,10,16,30)==16 && helm_policy::reach_hexes(10,0,16,30)==16 && helm_policy::reach_hexes(1,13,16,30)==16 &&
              helm_policy::reach_hexes(2,13,16,30)==24 && helm_policy::reach_hexes(10,13,16,30)==30,
              "local359: the helm reach = 1.3순 (156 ticks) of mobility over the hex cost, 16..30 hexes");
        check(helm_policy::hold(true,0,99999,3000)==1 && helm_policy::hold(false,1,99999,3000)==2 && helm_policy::hold(false,0,8999,3000)==3 &&
              helm_policy::hold(false,0,9000,3000)==0,"local355: a 조타 ship sails only with no foe within 10, none of its ships out and 3,000 + 6,000 at home");
        check(helm_policy::crew(3000,20000,3000)==4000 && helm_policy::crew(8000,20000,3000)==9000 && helm_policy::crew(12000,20000,3000)==13000 &&
              helm_policy::crew(2100,20000,3000)==3100 && helm_policy::crew(700,20000,3000)==3000,"gamecheck1227-20: the ship's own threshold + 1,000");
        check(helm_policy::crew(3000,3400,3000)==3400 && helm_policy::crew(8000,8500,3000)==8500 && helm_policy::crew(8000,7999,3000)==3000 &&
              helm_policy::crew(0,20000,3000)==3000 && helm_policy::crew(3000,2999,3000)==0,"gamecheck1227-20: a short room gives a smaller crew, down to 3,000");
        {   // local360 order layer: one mod order family per army and AI turn
            namespace ol = order_layer_policy;
            check(ol::verdict(ol::kNone,ol::kCampaign)==ol::kTake && ol::verdict(ol::kCampaign,ol::kCampaign)==ol::kKeep &&
                  ol::verdict(ol::kCampaign,ol::kHelm)==ol::kTake && ol::verdict(ol::kHelm,ol::kRetake)==ol::kDeny &&
                  ol::verdict(ol::kLayer,ol::kCampaign)==ol::kDeny && ol::verdict(ol::kLayer,ol::kWork)==ol::kDeny &&
                  ol::verdict(ol::kLayer,ol::kReturn)==ol::kTake && ol::verdict(ol::kReturn,ol::kLayer)==ol::kDeny &&
                  ol::verdict(ol::kReturn,ol::kReturn)==ol::kKeep,"local360: a higher family takes the army over within the turn, a lower one skips");
            check(ol::verdict(ol::kLayer,ol::kUrgent)==ol::kTake && ol::verdict(ol::kRetake,ol::kUrgent)==ol::kTake &&
                  ol::verdict(ol::kHelm,ol::kUrgent)==ol::kTake && ol::verdict(ol::kNone,ol::kUrgent)==ol::kTake &&
                  ol::verdict(ol::kReturn,ol::kUrgent)==ol::kDeny && ol::verdict(ol::kUrgent,ol::kUrgent)==ol::kKeep &&
                  ol::verdict(ol::kUrgent,ol::kLayer)==ol::kDeny && ol::verdict(ol::kUrgent,ol::kWork)==ol::kDeny &&
                  ol::verdict(ol::kUrgent,ol::kRelay)==ol::kDeny && ol::verdict(ol::kUrgent,ol::kCorrection)==ol::kKeep &&
                  ol::verdict(ol::kUrgent,ol::kReturn)==ol::kTake,"2026-12-07: the urgent morale band ranks below a return, above every other family");
            check(ol::verdict(ol::kLayer,ol::kCorrection)==ol::kKeep && ol::verdict(ol::kCampaign,ol::kCorrection)==ol::kKeep &&
                  ol::verdict(ol::kNone,ol::kCorrection)==ol::kKeep && ol::verdict(ol::kReturn,ol::kCorrection)==ol::kDeny,
                  "local360: a route correction (and the original's planned cut) rides on any owner but a return and claims nothing");
            check(ol::verdict(ol::kNone,ol::kRelay)==ol::kKeep && ol::verdict(ol::kHelm,ol::kRelay)==ol::kKeep &&
                  ol::verdict(ol::kLayer,ol::kRelay)==ol::kKeep && ol::verdict(ol::kRetake,ol::kRelay)==ol::kDeny &&
                  ol::verdict(ol::kCampaign,ol::kRelay)==ol::kDeny && ol::verdict(ol::kWork,ol::kRelay)==ol::kDeny &&
                  ol::verdict(ol::kReturn,ol::kRelay)==ol::kDeny,"local360: a supply relay only behind an original order, a 조타 ship or a military-layer member");
            // local361: a rule's cancel inside the work scope (apply_priority) is no work write: it rides on a campaign owner, never on a return
            order_layer::reset();
            const bool claimed=order_layer::claim(army,ol::kCampaign,40);
            bool work_refused,cancel_kept;
            {order_layer::Scope work(ol::kWork);work_refused=!order_layer::allow(army,ol::kWork,3);cancel_kept=order_layer::allow_cancel(army,3);}
            const bool still_campaign=order_layer::owner(1,game_day())==ol::kCampaign;
            const bool returned=order_layer::claim(army,ol::kReturn,11),cancel_refused=!order_layer::allow_cancel(army,3);
            order_layer::reset();
            check(claimed && work_refused && cancel_kept && still_campaign && returned && cancel_refused,
                  "local361: a banned-kind / wall / neutral-wall cancel is refused only under a return and claims nothing");
            check(ctac::trade_fit(137,50,0) && !ctac::trade_fit(137,49,100) && ctac::trade_fit(138,0,60) && !ctac::trade_fit(138,100,59) &&
                  ctac::trade_fit(139,0,0) && ctac::trade_fit(17,0,0),"local362: 아수라진 needs 무력 50, 안식사법 지력 60, 구갑대열 and the rest nothing");
            check(military_layer_policy::sight_radius(64)==3 && military_layer_policy::sight_radius(85)==12,
                  "local362 / 2026-12-09: the supply relay search radius = the layer sight by 지력 (3 below 65, 12 from 85, user 「같은 범위로 바꿔」)");
        }
        check(breach(100,5000,1,50,0)==100 && breach(100,5000,2,50,0)==150 && breach(100,5000,2,0,0)==100 && breach(100,5000,3,0,-200)==1 &&
              breach(100,5000,3,0,20)==120 && breach(100,60,2,0,0)==60 && breach(0,100,2,10,0)==0,"local351: breach = the damage preview arithmetic");
        check(saturated(70000) && !saturated(69999) && campaign::available(70000)==66000,"local351: a saturated city sends all but 4,000");
        check(another_column(10000,2) && !another_column(9999,0) && !another_column(50000,3),"local351: up to 3 columns while 10,000+ can leave");
        check(build_room(0,1) && build_room(2,1) && !build_room(3,1) && build_room(1,2) && !build_room(2,2),"local353: the building force's own facilities near the target stay below 4 in total");
        // local367 (local363 log review): one fort per target, the band, the near base, the layer cut range, the detachments
        check(build_exit(20,false,false)==0 && build_exit(21,false,false)==5 && build_exit(40,true,true)==0 && build_exit(40,true,false)==11 &&
              build_exit(61,true,true)==5 && build_exit(60,true,true)==0,"local367: build waits while the fort rises (walk 20, stall, cap 60)");
        check(kBandMembers==2 && kBandMin==1 && kBandMax==6,"2026-12-09: with a fort order and 2+ free members a band goes to the legal tile nearest the fort (searched up to 6)");
        check(near_base(8,10,13) && !near_base(9,10,13) && !near_base(8,11,13) && !near_base(-1,0,10) && near_base(0,10,10) && kNearTries==2,   // 2026-12-07: 8 / 5
              "local367: a base within 6 hexes and a detour of 3 or less comes before the route list");
        check(cut_victim(true,false,-1) && !cut_victim(false,false,3) && cut_victim(false,true,6) && !cut_victim(false,true,7) && !cut_victim(false,true,-1),
              "local367: a layer member also cuts a hostile computer army within 6 hexes; others player armies only");
        check(detach_room(5000,0) && !detach_room(4999,0) && !detach_room(9000,1) && !detach_room(200000,1),"sortie1228-2: one detachment, while 4,000 + 1,000 stay");
        check(detach_formation(0,false)==2 && detach_formation(1,false)==6 && detach_formation(2,false)==7 && detach_formation(3,false)==5 &&
              detach_formation(0,true)==6 && detach_formation(1,true)==2 && detach_formation(4,false)==0 && kDetachSoldiers==1000,
              "2026-12-07: 봉시·장사·추행·학익, 장사 first on a mountain base");
        Obj wt=table(0x7F8D8,word(wall_builder,0x58),500);
        const unsigned short layer_saved_kind=word(wt,0x14),layer_saved_goal=word(wt,0x16);
        put16(wt,0x14,10);put16(wt,0x16,9);
        check(!mod_features.military_layer && !mod_features.saturated_departures && !mod_features.siege_detachments,"local351: both switches default off in code (local367: siege_detachments too)");
        check(!military_layer::run(wt) && !military_layer::member(wall_builder),"local351: switch off = the original group tree, no layer member");
        mod_features.military_layer=true;
#ifndef SORTIE_FORMATION
        check(!military_layer::run(wt) && !military_layer::member(wall_builder),"local351: without SORTIE_FORMATION the layer is absent (original tree)");
#else
        check(!military_layer::member(wall_builder),"local351: a group the layer never stepped keeps the older mod writers");
        const unsigned char saved150=wall_builder[0x150];wall_builder[0x150]=1;
        check(!military_layer::run(wt),"local351: a group with a player army runs the original tree");
        wall_builder[0x150]=saved150;
        military_layer::Mission &m=military_layer::missions[word(wall_builder,0x58)];
        const military_layer::Mission saved_m=m;
        m=military_layer::Mission{};m.root=world();m.group=wt;m.city=9;m.stamp=game_day();
        check(military_layer::member(wall_builder),"local351: a member of a group the layer stepped today");
        m.stamp=game_day()-1;check(military_layer::member(wall_builder),"local351: yesterday's step still counts (tree order unknown)");
        m.stamp=game_day()-2;check(!military_layer::member(wall_builder),"local351: two days without a step = the older writers again");
        m.stamp=-1000000;check(!military_layer::member(wall_builder),"local351: a fallback day clears the stamp");
        m.stamp=game_day();put16(wt,0x16,8);check(!military_layer::member(wall_builder),"local351: a new group target ends the membership");
        put16(wt,0x16,9);
        m.stamp=-1000000;m.fallback_day=game_day()-10;
        check(!military_layer::member(wall_builder) && military_layer::recent(wall_builder),"local355: ten days after a fallback the older build writers still skip the group");
        m.fallback_day=game_day()-11;check(!military_layer::recent(wall_builder),"local355: eleven days after the last step or fallback the older writers return");
        m.stamp=game_day()-3;check(military_layer::recent(wall_builder),"local355: a recent step counts as recent too");
        m.stamp=game_day();m.fallback_day=-1000000;mod_features.military_layer=false;
        check(!military_layer::recent(wall_builder),"local355: switch off = no recent layer group");
        check(!military_layer::member(wall_builder),"local351: switch off = no layer member");
        m=saved_m;
#endif
        mod_features.military_layer=false;put16(wt,0x14,layer_saved_kind);put16(wt,0x16,layer_saved_goal);
    }
    catapult_policy_tests(wall_builder);
    slot(0x7E838,9,nullptr);
    unsigned allocated=next_handle;
    check(frees==allocated,"all temporary native lists released");
    obstacle_policy_tests();
    multiplay_policy_tests();
    domestic_tests();
    recheck_tests();
    corridor_tests();
#ifdef SORTIE_FORMATION
    sortie_tests();
    district_intercept_tests();
#endif
    enabled=0;
    memcpy(image+0xD3516,kCutCallBytes,5);
    memcpy(image+0x175950,kDamageEntryBytes,5);
    memcpy(image+0x16AEF4,kPairCallBytes,5);memcpy(image+0x2B2A90,kAdjacencyEntryBytes,5);
    memcpy(image+0x27AAC0,kBuildPermissionEntryBytes,5);
    memcpy(image+0x297070,kDomesticTickEntryBytes,5);
    memcpy(image+0x36F83,kDomesticBudgetBranchBytes,6);
    memcpy(image+0x1EE815,kDomesticCostLoadBytes,6);memcpy(image+0x304D70,population_entry,16);
    putptr(image,0x1347518,image+0x201C0); putptr(image,0x1346C98,image+0x1F380); putptr(image,0x134E518,image+0x69AB0);
    putptr(image,0x134DF20,image+0x61C90);
    putptr(image,0x1349E98,image+0x36E80);putptr(image,0x134F918,image+0x7B0B0);
    image[0x175950]=0xCC;
    check(!install() && !enabled && image[0xD3516]==0xE8,"unexpected damage call rejects installation before publishing any hooks");
    memcpy(image+0x175950,kDamageEntryBytes,5);
    image[0x2B2A90]=0xCC;
    check(!install() && !enabled && image[0xD3516]==0xE8 && pointer(image,0x1347518)==image+0x201C0,
          "unexpected adjacency entry rejects the complete installation without changing other links");
    memcpy(image+0x2B2A90,kAdjacencyEntryBytes,5);
    image[0x27AAC0]=0xCC;
    check(!install() && !enabled && pointer(image,0x1347518)==image+0x201C0,
          "unexpected build permission entry rejects installation before any patch is published");
    memcpy(image+0x27AAC0,kBuildPermissionEntryBytes,5);
    image[0x297070]=0xCC;
    check(!install() && !enabled && pointer(image,0x1349E98)==image+0x36E80,"unexpected domestic tick signature rejects all new hooks");
    memcpy(image+0x297070,kDomesticTickEntryBytes,5);
    image[0x304D70]=0xCC;
    check(!install() && !enabled && pointer(image,0x1347518)==image+0x201C0,
          "changed monthly population entry rejects installation before publishing any hooks");
    memcpy(image+0x304D70,population_entry,16);
    const unsigned char population_tail[]={0x48,0x8B,0xC1,0x5F,0x5E,0x5B,0x5D,0xC3};
    DWORD population_old=0;
    check(VirtualProtect(image+0x304000,0x1000,PAGE_EXECUTE_READWRITE,&population_old)!=0,
          "synthetic population continuation page executable");
    // Original prologue writes saved RBP into the caller's shadow space.
    // The synthetic tail tests the fourth integer argument and restores RBP.
    unsigned char build_tail[]={0x41,0x83,0xF9,7,0x0F,0x94,0xC0,0x0F,0xB6,0xC0,0x48,0x8B,0x6C,0x24,0x10,0xC3};   // cmp r9d,7; sete al; movzx eax,al (the original fills EAX at both ends, 27AC23 / 27B352); mov rbp,[rsp+10h]; ret
    memcpy(image+0x27AAC5,build_tail,sizeof(build_tail));
    // The exact stolen store saves the third argument in the caller's shadow
    // space; synthetic native tail returns preview+11 and writes the output.
    unsigned char domestic_tail[]={0x41,0xC7,0,0x7B,0,0,0,0x8D,0x42,0x0B,0xC3};
    memcpy(image+0x297075,domestic_tail,sizeof(domestic_tail));
    unsigned char damage_tail[]={0x41,0xC7,0,0x7B,0,0,0,0x48,0xB8,0xF0,0xDE,0xBC,0x9A,0x78,0x56,0x34,0x12,0x41,0x5E,0x5F,0x5D,0xC3};
    memcpy(image+0x175955,damage_tail,sizeof(damage_tail));
    DWORD damage_old=0;
    check(VirtualProtect(image+0x175000,0x1000,PAGE_EXECUTE_READWRITE,&damage_old)!=0,"synthetic damage page executable");
    DWORD domestic_old=0;
    check(VirtualProtect(image+0x297000,0x1000,PAGE_EXECUTE_READWRITE,&domestic_old)!=0,"synthetic domestic page executable");
    DWORD build_old=0;
    check(VirtualProtect(image+0x27A000,0x1000,PAGE_EXECUTE_READWRITE,&build_old)!=0,
          "synthetic native build permission page made executable for ABI test");
    // Execute a synthetic native tail with the exact stolen PUSH prologue.
    // This checks actual trampoline/argument/stack behavior, not just opcodes.
    unsigned char tail[]={0x41,0xC7,0,0x2C,1,0,0,0xB8,0,0,0,0,0x66,0x0F,0x6E,0xC0,0x41,0x5F,0x5D,0x5B,0xC3};
    float native_value=1.72f;memcpy(tail+8,&native_value,4);memcpy(image+0x2B2A95,tail,sizeof(tail));
    DWORD executable_old=0;check(VirtualProtect(image+0x2B0000,0x10000,PAGE_EXECUTE_READWRITE,&executable_old)!=0,
                              "synthetic native function page made executable for ABI test");
    check(install() && enabled,"atomic code and vtable installation on fixture image");
    bool population_flushed=false;
    for(const auto &call:fixture_flushes) {
        uintptr_t begin=reinterpret_cast<uintptr_t>(call.address);
        uintptr_t end=begin+call.size;
        uintptr_t trampoline=reinterpret_cast<uintptr_t>(original_population_growth);
        if(begin<=trampoline-32 && end>=trampoline+19)population_flushed=true;
    }
    check(population_flushed,"production install flushes both monthly population relay and full trampoline before publication");
    memcpy(image+0x304D75,population_tail,sizeof(population_tail));
    FlushInstructionCache(GetCurrentProcess(),image+0x304D70,32);
    enabled=0;
    check(original_population_growth(origin)==reinterpret_cast<uint64_t>(origin) &&
          reinterpret_cast<PopulationGrowth>(image+0x304D70)(origin)==reinterpret_cast<uint64_t>(origin),
          "monthly growth trampoline and installed entry preserve argument, 64 bit return and all four pushed registers");
    enabled=1;
    int damage_output=0;
    check(original_damage(nullptr,nullptr,reinterpret_cast<Obj>(&damage_output))==0x123456789ABCDEF0ull && damage_output==123,
          "damage trampoline preserves third argument pointer, 64-bit return and nonvolatile PUSH registers");
    original_damage=mock_damage; // wrapper relay forwarding uses the private native mock
    intptr_t damage_delta=*reinterpret_cast<int32_t *>(image+0x175951);
    auto installed_damage=reinterpret_cast<uint64_t(__fastcall *)(Obj,Obj,Obj)>(image+0x175955+damage_delta);
    check(installed_damage(nullptr,nullptr,nullptr)==0x123456789ABCDEF0ull,"installed damage relay preserves three arguments and 64-bit native return");
    check(pointer(image,0x1347518)==reinterpret_cast<Obj>(&first_army_node),"first node hook installed");
    check(pointer(image,0x134DF20)==reinterpret_cast<Obj>(&retreat_node),"construction return hook installed");
    check(image[0x16AEF4]==0xE8 && image[0x2B2A90]==0xE9,"combat scope and adjacency trampoline links installed atomically");
    check(image[0x27AAC0]==0xE9,"central native construction permission hook installed");
    check(pointer(image,0x1349E98)==reinterpret_cast<Obj>(&domestic_officer_node) &&
          pointer(image,0x134F918)==reinterpret_cast<Obj>(&domestic_selection_node),"automatic officer and selection vtable hooks installed");
    check(image[0x297070]==0xE9 && image[0x1EE815]==0xE8 && image[0x1EE81A]==0x90 &&
          memcmp(image+0x36F83,"\x90\x90\x90\x90\x90\x90",6)==0,"complete domestic code links installed");
    int domestic_output=0;
    check(original_domestic_tick(nullptr,7,&domestic_output)==18 && domestic_output==123,
          "domestic tick trampoline preserves integer argument output pointer and shadow space");
    domestic_output=0;
    check(reinterpret_cast<DomesticTick>(image+0x297070)(nullptr,7,&domestic_output)==18 && domestic_output==123,
          "installed domestic entry forwards preview without synchronizing or corrupting arguments");
    check(original_build_permission(player,center,earth,7) && !original_build_permission(player,center,earth,0),
          "native build trampoline preserves RBP shadow space fourth argument and boolean return");
    auto installed_permission=reinterpret_cast<BuildPermission>(image+0x27AAC0);
    check(!installed_permission(ai_force,center,earth,7) && !installed_permission(ai_force,center,stone,7),
          "actual installed native entry refuses both AI wall definitions");
    check(installed_permission(player,center,earth,7) && !installed_permission(player,center,stone,0),
          "actual installed native entry preserves human eligibility and native rejection");
    {   // local216: the fourth argument the hook hands to the original
        const BuildPermission keep=original_build_permission;original_build_permission=&capture_permission;
        ++build_unlock_scope;build_permission(player,center,earth,0);const int inside=seen_policy;
        build_permission(player,center,earth,7);const int inside_kept=seen_policy;--build_unlock_scope;
        build_permission(player,center,earth,0);const int outside=seen_policy;original_build_permission=keep;
        check(inside==1 && inside_kept==7 && outside==0,"local216: inside the mod's own build check 0 becomes 1 (unlock check on); other calls keep their argument");
    }
    check(!installed_permission(ai_force,center,table(0x73958,6,30),7) && installed_permission(ai_force,center,table(0x73958,4,30),7),
          "2026-12-09: actual installed native entry refuses an AI catapult, keeps the AI fort");
    adj_score=0;check(original_adjacency(center,2,&adj_score)==1.72f && adj_score==300,
                      "native trampoline preserves original return value, output pointer and stack");
    combat_scope={2,3,true};
    float hooked=reinterpret_cast<Adjacency>(image+0x2B2A90)(center,2,&adj_score);
    check(hooked>1.119f && hooked<1.121f,"actual installed entry jump calls contextual modifier and native trampoline");
    combat_scope={};
#ifdef SORTIE_FORMATION
    sortie_abi_tests();
#endif
    check(!install(),"installation refuses duplicate or unexpected bytes");
#ifdef SORTIE_FORMATION
    printf("{\"status\":\"sortie_fixture_passed\",\"checks\":%u,\"failures\":%u,\"gameplay_validated\":false}\n",checks,failures);
#else
    printf("{\"status\":\"native_adapter_fixture_passed\",\"checks\":%u,\"failures\":%u,\"gameplay_validated\":false}\n",checks,failures);
#endif
    return failures?1:0;
}

