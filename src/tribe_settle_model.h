// 이민족 세우기 (map1224-16, user 2026-12-24 「그 이민족 5세력에다가 성 넣고 이름바꿔서 이민족 신설하는건 없나? 왜냐면 무도 음평군? 이런데는 산적이
// 많았다고하던데」). Included by scenario_editor_model.h inside namespace sedit, last.
// One of the five tribes is set down on other land: its area takes the cells around the pressed one, the city goes there with its officers, troops and
// numbers (47..51, 46..50), and the land it left goes to the neighbour with the longest border. Only ops the game already replays (hexarea, areamove) and
// the mark tribedef <force> 0 1, by which the neighbour lists and the raids follow (scenario_tribe_model.h).
struct TribeSettlePlan {unsigned why=PlaceBadOp,move_why=0,area=0,city=0,source=0,into=0;std::vector<unsigned> cells;std::vector<Op> ops;};
inline TribeSettlePlan plan_tribe_settle(const World &w,const std::vector<Op> &now,unsigned force,unsigned cell,unsigned radius) {
    TribeSettlePlan p;p.city=tribe_home_city(force);uint8_t *b=base_at(w,p.city),*bd=b?building_at(w,p.city):nullptr;
    if(!b || !bd || !force_alive(w,force) || base_force(w,p.city)!=force) {p.why=PlaceNoTribe;return p;}
    const unsigned old=field<uint16_t>(bd,off::BuildingCell);uint8_t *oh=hex_at(w,old),*h=hex_at(w,cell);if(!oh || !h)return p;
    p.area=field<uint16_t>(oh,off::HexArea);uint8_t *a=area_at(w,p.area);
    if(!a || field<uint16_t>(a,off::AreaCenter)!=old) {p.why=PlaceOriginal;return p;}
    const auto area_of=[&](unsigned x)->unsigned {uint8_t *c=hex_at(w,x);return c?field<uint16_t>(c,off::HexArea):0u;};
    p.source=area_of(cell);uint8_t *from=area_at(w,p.source);
    if(!from) {p.why=PlaceNoArea;return p;}
    if(p.source==p.area) {p.why=PlaceSame;return p;}   // inside its own land 중심 옮기기 does it
    if(area_center_cell(w,cell)) {p.why=PlaceCentre;return p;}
    {const unsigned owner=area_city(w,p.source);if(owner>=TribeCityFirst && owner<TribeCityFirst+5 && base_at(w,owner)) {p.why=PlaceTribeLand;return p;}}   // with a tribe all around it nobody is next door to fight
    // the seven cells of the city: walkable, empty, all of the area that gives them
    std::vector<uint8_t> take(HexCount,0);std::vector<unsigned> seven{cell};
    for(unsigned k=0;k<6;++k)seven.push_back(hex_step(cell,k));
    for(unsigned x:seven) {
        if(x>=HexCount || area_of(x)!=p.source || !cell_may_leave(w,x)) {p.why=PlaceRing;return p;}
        if(!centre_ground(field<uint8_t>(hex_at(w,x),off::HexTerrain))) {p.why=x==cell?PlaceGround:PlaceRing;return p;}
        if(cell_occupied(w,x)) {p.why=PlaceTaken;return p;}
    }
    const unsigned anchor=field<uint16_t>(from,off::AreaCenter);p.why=PlaceSplit;
    for(unsigned r=std::max(1u,radius);r && p.why==PlaceSplit;--r) {
        std::fill(take.begin(),take.end(),static_cast<uint8_t>(0));std::vector<uint8_t> disc(HexCount,0);std::vector<unsigned> cells{cell};take[cell]=1;
        for(unsigned x:hex_disc(cell,r))if(area_of(x)==p.source && cell_may_leave(w,x))disc[x]=1;
        for(size_t i=0;i<cells.size();++i) {unsigned n[6];const unsigned c=hex_neighbors(cells[i],n);for(unsigned k=0;k<c;++k)if(disc[n[k]] && !take[n[k]]) {take[n[k]]=1;cells.push_back(n[k]);}}
        const std::vector<unsigned> cut=area_cut(w,p.source,anchor,take);
        bool ok=cut.size()<=cells.size();for(unsigned x:cut)ok=ok && cell_may_leave(w,x);
        for(unsigned x:seven)ok=ok && take[x];
        if(!ok)continue;
        cells.insert(cells.end(),cut.begin(),cut.end());p.cells=cells;p.why=PlaceOk;
    }
    if(p.why)return p;
    for(unsigned x:p.cells)take[x]=1;
    std::vector<unsigned> sides(MaxArea+1,0),left;
    for(unsigned x=0;x<HexCount;++x)if(area_of(x)==p.area) {
        left.push_back(x);unsigned n[6];const unsigned c=hex_neighbors(x,n);
        for(unsigned k=0;k<c;++k) {const unsigned s=area_of(n[k]);if(s && s!=p.area && s<=MaxArea && area_at(w,s))++sides[s];}
    }
    for(unsigned s=1;s<=MaxArea;++s)if(sides[s] && (!p.into || sides[s]>sides[p.into]))p.into=s;
    if(!p.into) {p.why=PlaceSplit;return p;}
    const auto origin=[&](unsigned x,unsigned was){for(const Op &o:now)if(o.kind==OpKind::HexArea && o.a==x && o.c)was=o.c;return was;};   // the cell's area before every edit, as the brush keeps it
    for(unsigned x:p.cells)p.ops.push_back(Op{OpKind::HexArea,x,p.area,origin(x,p.source)});
    p.ops.push_back(area_move_op(p.area,cell,ring_ground(w,old)));
    for(unsigned x:left) {p.ops.push_back(Op{OpKind::HexArea,x,p.into,origin(x,p.area)});p.cells.push_back(x);}
    p.ops.push_back(Op{OpKind::TribeDef,force,TribeSettled,1});
    if(read_force_field(w,force,ForceFieldKingdom))p.ops.push_back(Op{OpKind::ForceSet,force,ForceFieldKingdom,0});   // map1224-20 「산월을 옮겼는데 "산"이라고 그대로 나오네」
    return p;
}
