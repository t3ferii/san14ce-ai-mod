#pragma once
// 영역 모양 다루기 (baseid-64, baseid-63; docs/SCENARIO_EDITOR_REDESIGN.md 3-5): pure calculations of the editor's 영역 mode on the model world,
// checked by tests/scenario_editor_fixture.cpp. Local builds until the redesigned editor is confirmed in the game.
#include "scenario_editor_model.h"
namespace sedit {
inline unsigned cell_area(const World &w,unsigned hex) {uint8_t *h=hex_at(w,hex);return h?field<uint16_t>(h,off::HexArea):0u;}
inline unsigned cell_terrain(const World &w,unsigned hex) {uint8_t *h=hex_at(w,hex);return h?field<uint8_t>(h,off::HexTerrain):0u;}
// A cell the area brush may give to another area (the rule of apply_map_op HexArea, without its messages).
inline bool area_cell_free(const World &w,unsigned hex) {
    uint8_t *h=hex_at(w,hex);if(!h)return false;
    return field<uint16_t>(h,off::HexArea) && paintable_terrain(field<uint8_t>(h,off::HexTerrain)) && !field<uint16_t>(h,off::HexFacility) && !area_center_cell(w,hex);
}
// The cells from a to b (both included), one step after another: a fast mouse leaves no gaps.
inline std::vector<unsigned> hex_line(unsigned a,unsigned b) {
    std::vector<unsigned> out;if(a>=HexCount || b>=HexCount)return out;
    out.push_back(a);
    while(a!=b && out.size()<400) {
        unsigned n[6],best=a,near_by=hex_distance(a,b);const unsigned c=hex_neighbors(a,n);
        for(unsigned k=0;k<c;++k) {const unsigned d=hex_distance(n[k],b);if(d<near_by) {near_by=d;best=n[k];}}
        if(best==a)break;
        a=best;out.push_back(a);
    }
    return out;
}
inline bool touches_area(const World &w,unsigned hex,unsigned area) {
    unsigned n[6];const unsigned c=hex_neighbors(hex,n);
    for(unsigned k=0;k<c;++k)if(cell_area(w,n[k])==area)return true;
    return false;
}
// 넓히기: the free cells under the brush that join on to the area, each one touching it when its turn comes (the land stays in one piece).
inline std::vector<Op> plan_area_grow(const World &w,unsigned area,unsigned hex,unsigned radius) {
    std::vector<Op> out;if(!area_at(w,area))return out;
    std::vector<unsigned> left;
    for(unsigned h:hex_disc(hex,radius))if(cell_area(w,h)!=area && area_cell_free(w,h))left.push_back(h);
    const auto ours=[&](unsigned h){if(cell_area(w,h)==area)return true;for(const Op &o:out)if(o.a==h)return true;return false;};
    for(bool more=true;more;) {
        more=false;
        for(size_t i=0;i<left.size();) {
            unsigned n[6];const unsigned c=hex_neighbors(left[i],n);bool near_by=false;
            for(unsigned k=0;k<c && !near_by;++k)near_by=ours(n[k]);
            if(!near_by) {++i;continue;}
            out.push_back(Op{OpKind::HexArea,left[i],area,0});left.erase(left.begin()+static_cast<long long>(i));more=true;
        }
    }
    return out;
}
// 떼어내기: the area's cells under the brush, outermost first, each to the neighbour it shares most sides with (a tie: the lower number).
inline std::vector<Op> plan_area_cut(const World &w,unsigned area,unsigned hex,unsigned radius) {
    std::vector<Op> out;if(!area_at(w,area))return out;
    std::vector<unsigned> left;
    for(unsigned h:hex_disc(hex,radius))if(cell_area(w,h)==area && area_cell_free(w,h))left.push_back(h);
    const auto now=[&](unsigned h){for(const Op &o:out)if(o.a==h)return static_cast<unsigned>(o.b);return cell_area(w,h);};
    for(bool more=true;more;) {
        more=false;std::vector<Op> ring;
        for(unsigned h:left) {
            unsigned n[6],best=0,sides=0;const unsigned c=hex_neighbors(h,n);
            for(unsigned k=0;k<c;++k) {
                const unsigned a=now(n[k]);if(!a || a==area || !area_at(w,a))continue;
                unsigned s=0;for(unsigned j=0;j<c;++j)s+=now(n[j])==a;
                if(s>sides || (s==sides && a<best)) {sides=s;best=a;}
            }
            if(best)ring.push_back(Op{OpKind::HexArea,h,best,0});
        }
        for(const Op &o:ring) {out.push_back(o);left.erase(std::find(left.begin(),left.end(),o.a));more=true;}
    }
    return out;
}
// Ground an army can stand on without a ship: 험산, 절벽, the closed tiles and water are out (rules_movement.md: no move cost there).
inline bool land_passable(unsigned terrain) {return (terrain>=1 && terrain<=11) || (terrain>=TerrainTown && terrain<=TerrainPort);}
constexpr unsigned GateNeedAreas=2;   // the original's ten gates all lead to two areas or more (검각 2 .. 동관 6)
// The areas an army reaches from a gate's centre through the gate's own area, walls (terrain 17 beside the centre) closed.
inline std::vector<unsigned> gate_leads_to(const World &w,unsigned area) {
    std::vector<unsigned> out;uint8_t *a=area_at(w,area);if(!a)return out;
    const unsigned centre=field<uint16_t>(a,off::AreaCenter);
    if(centre>=HexCount || cell_area(w,centre)!=area)return out;
    std::vector<unsigned> todo(1,centre),seen(1,centre);
    for(size_t i=0;i<todo.size();++i) {
        unsigned n[6];const unsigned c=hex_neighbors(todo[i],n);
        for(unsigned k=0;k<c;++k) {
            const unsigned t=cell_terrain(w,n[k]),at=cell_area(w,n[k]);
            if(!land_passable(t))continue;
            if(at==area) {if(t!=TerrainGate && std::find(seen.begin(),seen.end(),n[k])==seen.end()) {seen.push_back(n[k]);todo.push_back(n[k]);}}
            else if(at && std::find(out.begin(),out.end(),at)==out.end())out.push_back(at);
        }
    }
    std::sort(out.begin(),out.end());return out;
}
// The gate areas an army cannot pass through to another area (baseid-63): every gate of the map, the original's too when an edit closed one.
struct DeadGate {unsigned area=0,leads=0;};
inline std::vector<DeadGate> dead_gates(const World &w) {
    std::vector<DeadGate> out;
    for(unsigned a=1;a<=MaxArea;++a)if(area_at(w,a) && area_kind_now(w,a)==TerrainGate) {
        const unsigned n=static_cast<unsigned>(gate_leads_to(w,a).size());
        if(n<GateNeedAreas)out.push_back({a,n});
    }
    return out;
}
// ---- baseid-115 소속 성 정하기 (user 2026-12-19 「지금처럼 성이 여러개면 1차로 이어진 거점이 여러 성에 둘러 쌓일 수 있어서 이건 편집기에서 관문처럼 경고 띄워서 플레이어가 정하게
// 해줘야겠다」): the places whose city the edits left open. Asked about: a place the edits made or gave to a city by themselves, and a place next door to a city the
// edits built. Open: two or more cities next door, or a city next door that is not its own, or its own city two steps farther than the nearest one. Not asked
// about: what the player named himself (areabase c = 1) and the original's own land, however it lies (62 places have two nearest cities there too).
struct HomeDoubt {unsigned area=0,home=0;std::vector<NearCity> near_by;};
inline std::vector<HomeDoubt> home_doubts(const World &w,const std::vector<Op> &ops) {
    std::vector<HomeDoubt> out;std::vector<uint8_t> ask(MaxArea+1,0),built(LastCity+1,0);bool any=false;
    for(const Op &o:ops) {
        if(o.kind==OpKind::AreaBase && o.a<=MaxArea) {ask[o.a]=o.c?2:1;any=true;}
        else if(o.kind==OpKind::AreaCreate && o.a<=MaxArea) {ask[o.a]=ask[o.a]?ask[o.a]:1;any=true;}
        else if(o.kind==OpKind::BaseStand && o.a<=LastCity) {built[o.a]=1;any=true;}
    }
    if(!any)return out;
    std::vector<uint8_t> beside(MaxArea+1,0);
    for(unsigned a=1;a<=MaxArea;++a)if(const unsigned b=area_castle(w,a))if(built[b])for(unsigned x:linked_areas(w,a))beside[x]=1;
    for(unsigned a=1;a<=MaxArea;++a) {
        if(ask[a]==2 || (!ask[a] && !beside[a]) || !area_at(w,a) || !area_kind_now(w,a) || area_castle(w,a))continue;
        HomeDoubt d;d.area=a;d.home=area_city(w,a);
        if(d.home>=FirstTribeCity && d.home<=LastTribeCity && !ask[a])continue;
        d.near_by=near_cities(w,a);if(d.near_by.empty())continue;
        const unsigned best=d.near_by[0].steps;unsigned ties=0,own=0;
        for(const NearCity &n:d.near_by) {ties+=n.steps==best;if(n.city==d.home)own=n.steps;}
        if(best==1?ties>1 || own!=1:!own || own>best+1)out.push_back(d);
    }
    return out;
}
// ---- baseid-116 거점 이름 (user 2026-12-19 「새관 이라고 이름이 여러개인데 그래서 태수가 여러명인것처럼 보였던거 아냐? … 이름 중복문제도 다뤄야겠네」). The game tells the
// places apart by number (one governor each); only the names were the same.
inline const wchar_t *place_stem(unsigned kind) {return kind==TerrainGate?L"새관":kind==TerrainPort?L"새항":kind==TerrainCity?L"새성":L"새마을";}
// The name on the map: a city / gate shows the name of its base.
inline unsigned place_base_of(const World &w,unsigned area) {
    uint8_t *a=area_at(w,area);if(!a)return 0;
    const unsigned t=area_kind_now(w,area),b=t==TerrainCity || t==TerrainGate?building_on(w,field<uint16_t>(a,off::AreaCenter)):0u;
    return b && b<=LastNewBase && base_at(w,b)?b:0u;
}
inline std::wstring shown_name(const World &w,unsigned area) {const unsigned b=place_base_of(w,area);return b?place_name(w,PlaceBase|b):place_name(w,area);}
inline std::vector<std::wstring> shown_names(const World &w,unsigned but=0) {
    std::vector<std::wstring> out;
    for(unsigned a=1;a<=MaxArea;++a)if(a!=but && area_at(w,a) && area_kind_now(w,a)) {std::wstring n=shown_name(w,a);if(!n.empty())out.push_back(std::move(n));}
    return out;
}
// The stem with the first number nobody has: 새관1 … 새관9, then 관10 (a city / gate name holds three characters, a town / port four).
inline std::wstring numbered_name(const std::wstring &stem,unsigned limit,const std::vector<std::wstring> &used,unsigned first=1) {
    for(unsigned k=first;k<1000;++k) {
        const std::wstring n=std::to_wstring(k);if(n.size()>=limit)break;
        const size_t room=limit-n.size();
        const std::wstring name=(stem.size()>room?(stem[0]==L'새'?stem.substr(stem.size()-room):stem.substr(0,room)):stem)+n;
        if(std::find(used.begin(),used.end(),name)==used.end())return name;
    }
    return stem.substr(0,limit);
}
inline std::wstring new_place_name(const World &w,unsigned kind,unsigned but=0) {return numbered_name(place_stem(kind),kind==TerrainCity || kind==TerrainGate?BaseNameMax:AreaNameMax,shown_names(w,but));}
// A name the editor gave, with or without its number: 새관, 새관2, 관12, 새마을3, 새도시, cut to a base's three characters or not.
inline bool made_up_name(const std::wstring &name) {
    size_t end=name.size();while(end && name[end-1]>=L'0' && name[end-1]<=L'9')--end;
    const std::wstring s=name.substr(0,end);
    for(const wchar_t *n:{L"새관",L"새항",L"새성",L"새마을",L"새도시"})if(s==n)return true;
    if(end<name.size())for(const wchar_t *n:{L"관",L"항",L"성",L"마을",L"을",L"도시",L"시"})if(s==n)return true;
    return s==L"새마" || s==L"새도";
}
// The places that share a name, where the edits made or named one of them: one entry each, `own` = the edits gave it that name (it can be numbered).
struct NameClash {unsigned area=0;bool own=false;std::wstring name;};
inline std::vector<NameClash> name_clashes(const World &w,const std::vector<Op> &ops) {
    std::vector<NameClash> all,out;std::vector<uint8_t> own(MaxArea+1,0),named(LastNewBase+1,0);bool any=false;
    for(const Op &o:ops) {
        if(o.kind==OpKind::AreaCreate && o.a<=MaxArea)own[o.a]=1,any=true;
        else if(o.kind==OpKind::BaseStand && o.b<=MaxArea)own[o.b]=1,any=true;
        else if(o.kind==OpKind::PlaceName) {if(!place_is_base(o.a))own[place_id(o.a)]=1;else if(place_id(o.a)<=LastNewBase)named[place_id(o.a)]=1;any=true;}
    }
    if(!any)return out;
    for(unsigned a=1;a<=MaxArea;++a)if(area_at(w,a) && area_kind_now(w,a)) {
        NameClash n;n.area=a;n.name=shown_name(w,a);if(n.name.empty())continue;
        const unsigned b=place_base_of(w,a);n.own=own[a] || (b && named[b]);all.push_back(std::move(n));
    }
    std::stable_sort(all.begin(),all.end(),[](const NameClash &x,const NameClash &y){return x.name<y.name;});
    for(size_t i=0;i<all.size();) {
        size_t j=i;bool mine=false;for(;j<all.size() && all[j].name==all[i].name;++j)mine=mine || all[j].own;
        if(j-i>1 && mine)for(size_t k=i;k<j;++k)out.push_back(all[k]);
        i=j;
    }
    return out;
}
// What 「번호 붙이기」 calls them: a name the editor gave takes the next number of its kind, any other name a number behind it; one of each name stays as it is
// when the edits did not give it or the player typed it.
struct NewName {unsigned area=0;std::wstring name;};
inline std::vector<NewName> clash_names(const World &w,const std::vector<Op> &ops) {
    const std::vector<NameClash> list=name_clashes(w,ops);std::vector<NewName> out;std::vector<std::wstring> used=shown_names(w);
    for(size_t i=0;i<list.size();) {
        size_t j=i;while(j<list.size() && list[j].name==list[i].name)++j;
        const bool made=made_up_name(list[i].name);bool kept=made;
        for(size_t k=i;k<j;++k)kept=kept || !list[k].own;
        for(size_t k=i;k<j;++k) {
            if(!list[k].own)continue;
            if(!kept) {kept=true;continue;}
            const unsigned a=list[k].area,kind=area_kind_now(w,a),limit=place_base_of(w,a)?BaseNameMax:AreaNameMax;
            const std::wstring n=made?numbered_name(place_stem(kind),limit,used):numbered_name(list[k].name,limit,used,2);
            used.push_back(n);out.push_back({a,n});
        }
        i=j;
    }
    return out;
}
}
