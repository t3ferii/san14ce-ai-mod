// te1222 terrain editing v3 (docs/TERRAIN_EDIT_V3_PROPOSAL.md): the ground edits of the scenario editor. Included by scenario_editor_dll.cpp.
// One action (a stroke, a slider, a button) works out the whole result again from the map as it stood before the action, so passing a cell twice,
// the speed of the mouse and the order of the cells change nothing. The arithmetic is terrain_shape.h, the tables scenario_editor_ground.h, the
// drawing SAN14_Convenience.dll (marks::flush sends the shapes).
static void begin_stroke();static void end_stroke();static bool pads_off();
static unsigned original_terrain_of(const sedit::World &w,unsigned hex);
static void requeue_places();
namespace ground_edit {
namespace ts=terrain_shape;
using sedit::OpKind;
constexpr float SeaLevel=ts::WaterLevel;   // the editor shows heights minus this: 0 = the water's surface
static sedit::GroundOps table;             // the edit list in tables: read at the start of an action, kept in step by commit()
static ts::Original original_map;static unsigned original_world=~0u;
static bool originals() {   // the original map in handles; false without a renderer that knows shapes
    if(original_world==marks::world_serial && original_map.ready())return true;
    const San14TerrainMarksV2Shape *x=marks::shape_link();if(!x)return false;
    ts::Original o;o.centre.resize(ts::Hexes);o.corner.resize(ts::Corners);
    if(!x->original_handles(o.centre.data(),o.corner.data()))return false;
    const sedit::World w=game_world();o.terrain.resize(ts::Hexes);
    for(unsigned h=0;h<ts::Hexes;++h)o.terrain[h]=static_cast<uint8_t>(original_terrain_of(w,h));
    o.index();original_map=std::move(o);original_world=marks::world_serial;return true;
}
static unsigned rule_of(unsigned hex) {uint8_t *h=sedit::hex_at(game_world(),hex);return h?sedit::field<uint8_t>(h,sedit::off::HexTerrain):0u;}
static unsigned drawn_as(unsigned hex) {const unsigned r=rule_of(hex);return hex<sedit::HexCount && table.look[hex]!=sedit::GroundOps::None?table.look[hex]:r;}
static bool place_cell(unsigned hex) {const unsigned t=rule_of(hex);return t>=15 && t<=18;}
static bool shape_allowed(unsigned hex) {return hex<sedit::HexCount && sedit::hex_at(game_world(),hex) && !place_cell(hex) && !sedit::cell_occupied(game_world(),hex);}
// The drawn map, a cell read once and kept: what an action started from.
struct Drawn:ts::View {
    struct Seen {uint8_t now=0;bool shaped=false,known=false;uint32_t source=ts::NoSource+1u;float h[ts::Handles]={};};
    mutable std::unordered_map<unsigned,Seen> seen;
    const Seen &at(unsigned hex) const {
        const auto it=seen.find(hex);if(it!=seen.end())return it->second;
        Seen s;s.now=static_cast<uint8_t>(drawn_as(hex));s.shaped=table.shaped(hex);
        if(const San14TerrainMarksV2Shape *x=marks::shape_link())s.known=x->handles(hex,s.h);
        if(!s.known && original_map.ready())original_map.handles(hex,s.h);
        return seen.emplace(hex,s).first->second;
    }
    void take(const std::vector<unsigned> &cells,unsigned reach) const {for(unsigned c:cells)for(unsigned h:sedit::hex_disc(c,reach))if(h<sedit::HexCount)at(h);}
    unsigned now(unsigned hex) const override {return at(hex).now;}
    float centre(unsigned hex) const override {return at(hex).h[6];}
    bool shaped(unsigned hex) const override {return at(hex).shaped;}
    unsigned source(unsigned hex) const override {   // worked out only for the cells that get a shape
        Seen &s=const_cast<Seen &>(at(hex));if(s.source<=ts::NoSource)return s.source;
        const uint32_t word=table.word[hex],copy=table.copy[hex];s.source=hex;
        if(s.shaped)s.source=ts::cell_source(word);
        else if(copy!=sedit::GroundOps::None && (copy&0xFFFFu)<ts::Hexes)s.source=copy&0xFFFFu;
        else if(original_map.ready() && ts::kind(original_map.terrain[hex])!=ts::kind(s.now)) {   // its own relief is that of another ground
            const std::vector<unsigned> near_by=ts::similar(original_map,s.now,s.h,0,1);if(!near_by.empty())s.source=near_by[0];
        }
        return s.source;
    }
    void sources(const std::vector<unsigned> &cells) const {for(unsigned c:cells)source(c);}   // while the tables still say how it was
    float corner(unsigned id) const override {
        unsigned q[3];if(!ts::cells_of_corner(id,q))return SeaLevel;
        const Seen &s=at(q[0]);for(unsigned k=0;k<6;++k)if(ts::corner_of(q[0],k)==id)return s.h[k];
        return s.h[6];
    }
};
// ---- one action
using Target=std::pair<int,uint32_t>;                 // OpKind, a
struct Want {bool on;uint32_t value;};
using Batch=std::map<Target,Want>;                     // what the edit list shall hold afterwards
struct Stroke {
    Drawn view;std::set<unsigned> cells;std::map<unsigned,uint8_t> terrain;std::set<Target> recorded;std::map<unsigned,ts::Memo> memo;
    unsigned first=sedit::HexCount;float target=0;bool clamped=false;
};
static Stroke stroke;
static void stroke_opened() {stroke=Stroke();table.read(edit::current.ops);}   // begin_stroke
static void want(Batch &b,OpKind k,uint32_t a,bool on,uint32_t value=0) {b[Target(static_cast<int>(k),a)]=Want{on,value};}
static uint32_t held(OpKind k,uint32_t a) {
    if(k==OpKind::TerrainDab) {const auto i=table.dabs.find(a);return i==table.dabs.end()?sedit::GroundOps::None:i->second;}
    if(k==OpKind::TerrainOption)return a==sedit::TerrainOptionPadsOff && table.pads_off?1u:sedit::GroundOps::None;
    const uint32_t *s=table.slot(k,a);return s?*s:sedit::GroundOps::None;
}
static void hold(OpKind k,uint32_t a,bool on,uint32_t value) {
    if(k==OpKind::TerrainDab) {if(on)table.dabs[a]=value;else table.dabs.erase(a);}
    else if(k==OpKind::TerrainOption)table.pads_off=on && value;
    else if(uint32_t *s=table.slot(k,a))*s=on?value:sedit::GroundOps::None;
}
static void queue_cell(unsigned hex) {
    if(uint8_t *h=sedit::hex_at(game_world(),hex)) {const unsigned t=sedit::field<uint8_t>(h,sedit::off::HexTerrain);marks::note(hex,t);marks::queue(hex,t,table.height[hex]);}
}
// The ground ops of the edit list in one pass (it may hold tens of thousands), the marks to send and the old values for 되돌리기.
static bool commit(const Batch &asked,std::vector<edit::UndoCell> *undo) {
    Batch b;
    for(const auto &w:asked) {
        const OpKind k=static_cast<OpKind>(w.first.first);const uint32_t was=held(k,w.first.second);
        if(w.second.on?was==w.second.value:was==sedit::GroundOps::None)continue;
        if(w.second.on && !sedit::op_valid(sedit::Op{k,w.first.second,0,w.second.value}))continue;
        b.insert(w);
    }
    if(b.empty())return false;
    std::vector<sedit::Op> &ops=edit::current.ops;size_t to=0;std::set<Target> placed;
    for(size_t i=0;i<ops.size();++i) {
        const sedit::Op o=ops[i];
        if(sedit::ground_draw_op(o.kind)) {
            const auto w=b.find(Target(static_cast<int>(o.kind),o.a));
            if(w!=b.end()) {
                if(undo && stroke.recorded.insert(w->first).second)undo->push_back({o.kind,o.a,o.c,true,o});
                placed.insert(w->first);if(!w->second.on)continue;
                ops[i].c=w->second.value;
            }
        }
        if(to!=i)ops[to]=ops[i];
        ++to;
    }
    ops.resize(to);++edit::change_serial;
    for(const auto &w:b) {
        const OpKind k=static_cast<OpKind>(w.first.first);const uint32_t a=w.first.second;
        if(!placed.count(w.first)) {
            if(undo && stroke.recorded.insert(w.first).second)undo->push_back({k,a,0u,false,sedit::Op{k,0,0,0}});
            if(w.second.on)ops.push_back(sedit::Op{k,a,0,w.second.value});
        }
        hold(k,a,w.second.on,w.second.value);
        if(k==OpKind::TerrainCorner)marks::pending_corners.push_back(a);
        else if(k==OpKind::TerrainDab)marks::pending_dabs.push_back(a);
        else if(sedit::ground_cell_op(k))queue_cell(a);
    }
    return true;
}
static std::vector<edit::UndoCell> *undo_cells() {return &edit::undo.back().cells;}
static void told(bool rules) {++edit::dirty;if(rules)clear_cost_cache();marks::flush();}
static void add_change(Batch &b,const ts::Change &c) {
    for(const auto &x:c.cell) {
        want(b,OpKind::TerrainCell,x.first,true,ts::cell_word(x.second.centre,x.second.source,x.second.whole && x.second.source<ts::Hexes));
        want(b,OpKind::TerrainStyle,x.first,false);want(b,OpKind::TerrainCopy,x.first,false);
    }
    for(const auto &x:c.corner)if(ts::corner_valid(x.first))want(b,OpKind::TerrainCorner,x.first,true,ts::height_word(x.second));
}
static void hold_places(ts::Change &c,const Drawn &v) {   // a corner shared with a town, city, gate or port stays: buildings stand there
    for(auto &x:c.corner) {unsigned q[3];const unsigned n=ts::cells_of_corner(x.first,q);for(unsigned i=0;i<n;++i)if(place_cell(q[i])) {x.second=v.corner(x.first);break;}}
}
static void add_ground(Batch &b,const std::vector<unsigned> &cells,const std::vector<uint8_t> &as,const Drawn &v,std::map<unsigned,ts::Memo> *memo=nullptr) {
    ts::Change c=ts::paint(original_map,v,cells,as,memo);hold_places(c,v);add_change(b,c);
}
static void clear_patterns(Batch &b,unsigned hex) {
    want(b,OpKind::TerrainPaint,hex,false);if(table.dabs.empty())return;
    for(const auto &d:sedit::dabs_of_cell(hex)) {
        const auto i=table.dabs.find(d.first);if(i==table.dabs.end())continue;
        const auto had=b.find(Target(static_cast<int>(OpKind::TerrainDab),d.first));uint32_t word=had==b.end()?i->second:had->second.on?had->second.value:0u;
        for(unsigned k=0;k<6;++k)if(d.second>>k&1u)word=ts::paint_with(word,k,0);
        want(b,OpKind::TerrainDab,d.first,word!=0,word);
    }
}
// ---- 땅 칠하기. look: 0 the rule and the picture, 1 판정만, 2 그림만. refused counts the cells that cannot take it.
static bool paint_cells(const std::vector<unsigned> &cells,const std::vector<uint8_t> &terrain,unsigned look,unsigned &refused) {
    begin_stroke();areas_joined=false;const bool shapes=originals();
    std::vector<unsigned> fresh;std::vector<uint8_t> value;
    for(size_t i=0;i<cells.size();++i) {
        const auto had=stroke.terrain.find(cells[i]);
        if(cells[i]<sedit::HexCount && (had==stroke.terrain.end() || had->second!=terrain[i])) {fresh.push_back(cells[i]);value.push_back(terrain[i]);}
    }
    if(fresh.empty())return false;
    if(shapes && look!=1)stroke.view.take(fresh,8);
    Batch b;bool any=false,rules=false;
    for(size_t i=0;i<fresh.size();++i) {
        const unsigned cell=fresh[i],t=value[i],rule=rule_of(cell),drawn=drawn_as(cell);
        if(!sedit::hex_at(game_world(),cell)) {++refused;continue;}
        if(look==2) {
            if(!shape_allowed(cell)) {++refused;continue;}
            want(b,OpKind::TerrainLook,cell,t!=rule,t);
        } else {
            unsigned skip=0;const bool done=live_cell(sedit::Op{OpKind::Terrain,cell,t,0},undo_cells(),skip,look==1);
            if(done) {any=rules=true;table.height[cell]=look==1?table.height[cell]:static_cast<int16_t>(0);table.painted[cell]=1;}
            if(rule_of(cell)!=t || (!done && sedit::cell_occupied(game_world(),cell))) {++refused;continue;}
            want(b,OpKind::TerrainLook,cell,look==1 && drawn!=t,drawn);
        }
        stroke.terrain[cell]=static_cast<uint8_t>(t);
        if(look!=1)stroke.cells.insert(cell);
    }
    if(shapes && look!=1 && !stroke.cells.empty()) {
        std::vector<unsigned> all;std::vector<uint8_t> to;
        for(unsigned c:stroke.cells) {all.push_back(c);to.push_back(stroke.terrain[c]);}
        add_ground(b,all,to,stroke.view,&stroke.memo);
        for(unsigned c:all) {want(b,OpKind::TerrainFine,c,false);clear_patterns(b,c);}
    } else if(look!=1)for(unsigned c:stroke.cells)want(b,OpKind::TerrainCopy,c,false);
    any=commit(b,undo_cells()) || any;
    if(any)told(rules);
    if(areas_joined) {refresh_owners();refresh_links();}
    return any;
}
// The cells a move of the mouse passed over, each once: the disc of the brush along the way from the last cell (HexCount = a new press).
static std::vector<unsigned> passed(unsigned last,unsigned hex,unsigned radius) {
    std::set<unsigned> out;for(unsigned h:last<sedit::HexCount?sedit::hex_line(last,hex):std::vector<unsigned>(1,hex))for(unsigned c:sedit::hex_disc(h,radius))if(c<sedit::HexCount)out.insert(c);
    return std::vector<unsigned>(out.begin(),out.end());
}
static bool paint_same(const std::vector<unsigned> &cells,unsigned terrain,unsigned look) {
    const std::vector<uint8_t> to(cells.size(),static_cast<uint8_t>(terrain));unsigned refused=0;
    const bool any=paint_cells(cells,to,look,refused);
    if(refused && !any)session::say(L"이 칸은 바꿀 수 없습니다 (마을·도시·관문·항구, 시설·부대가 있는 칸).");
    return any;
}
// ---- 끌기 붓: every cell once a stroke, always from the ground before the stroke
enum Brush:unsigned {BrushFlatten=0,BrushRaise,BrushLower,BrushHeight,BrushSmooth,Brushes};
static bool no_shapes() {session::say(L"지형을 그리는 기능(편의 DLL)이 없어서 땅 모양을 바꿀 수 없습니다.");return false;}
static const wchar_t *limit_word(unsigned hex) {return ts::water(drawn_as(hex))?L"물 칸의 바닥은 수면 위로 올라오지 않습니다. 땅으로 바꾸려면 「땅 칠하기」를 쓰세요.":
    L"땅 칸의 가운데는 수면 아래로 내려가지 않습니다. 물로 바꾸려면 「땅 칠하기」를 쓰세요.";}
static bool brush(unsigned hex,const std::vector<unsigned> &over,unsigned kind,int step,int height) {   // hex: the pressed cell of a new stroke
      // step of 올리기·내리기; height = 높이 칠하기, over the water
    begin_stroke();if(!originals())return no_shapes();
    std::vector<unsigned> fresh;unsigned refused=0;
    for(unsigned c:over) {if(c>=sedit::HexCount || stroke.cells.count(c))continue;if(shape_allowed(c))fresh.push_back(c);else ++refused;}
    if(stroke.first>=sedit::HexCount && kind==BrushFlatten) {
        if(hex>=sedit::HexCount)return false;
        stroke.first=hex;stroke.target=stroke.view.centre(hex);
    }
    if(fresh.empty()) {if(refused && stroke.cells.empty())session::say(L"이 칸은 모양을 바꿀 수 없습니다 (마을·도시·관문·항구, 시설·부대가 있는 칸).");return false;}
    stroke.view.take(fresh,3);stroke.view.sources(fresh);for(unsigned c:fresh)stroke.cells.insert(c);
    const std::vector<unsigned> all(stroke.cells.begin(),stroke.cells.end());const Drawn &v=stroke.view;
    const float to=kind==BrushHeight?SeaLevel+static_cast<float>(height):stroke.target;
    ts::Change c=kind==BrushRaise?ts::move(v,all,static_cast<float>(step)):kind==BrushLower?ts::move(v,all,-static_cast<float>(step)):kind==BrushSmooth?ts::smooth(v,all):ts::level(v,all,to);
    hold_places(c,v);Batch b;add_change(b,c);
    if(kind==BrushFlatten)for(unsigned h:all) {   // the small relief inside goes too, the seam stays as it was
        const uint32_t f=table.fine[h]==sedit::GroundOps::None?ts::FineNormal:table.fine[h];want(b,OpKind::TerrainFine,h,true,ts::fine_word(0,ts::fine_seam(f)));
    }
    if(!stroke.clamped && kind!=BrushSmooth)for(unsigned h:fresh) {
        const float asked=kind==BrushRaise?v.centre(h)+step:kind==BrushLower?v.centre(h)-step:to;
        if(std::fabs(asked-c.cell[h].centre)>1 && asked>=0 && asked<=ts::Highest) {stroke.clamped=true;session::say(limit_word(h));break;}
    }
    if(!commit(b,undo_cells()))return false;
    told(false);return true;
}
static float height_of(unsigned hex) {   // the middle of a cell as it is drawn, over the water; NAN when nobody knows it
    if(hex<sedit::HexCount)if(const San14TerrainMarksV2Shape *x=marks::shape_link()) {float h[7];if(x->handles(hex,h))return h[6]-SeaLevel;}
    const float g=marks::ground(hex);return g>-1.0e29f?g-SeaLevel:std::numeric_limits<float>::quiet_NaN();
}
// ---- 칸을 골라 다듬기: the chosen cells and the values of the page. The values count from the ground as it was when the cells were chosen.
struct Values {int shape=-1;bool fit=false,equal=false;double angle=0;int difference=300,lift=0,rough=-1,seam=-1;unsigned like=ts::NoSource;};   // like: the original cell chosen for the first cell's relief; shape -1: keeps its own; fit: 둘레에 맞춰 자동
struct Picked {
    std::vector<unsigned> cells;Drawn view;Values v;std::map<unsigned,uint32_t> fine;float middle=0;unsigned mark=0,world=~0u;bool ready=false;unsigned serial=0;
};
static Picked picked;
static void picked_mark() {picked.mark=edit::change_serial;}
static bool picked_fresh() {   // another edit or 되돌리기 came between: count from the ground as it is now
    if(picked.cells.empty() || !originals())return false;
    if(picked.ready && picked.mark==edit::change_serial && picked.world==marks::world_serial)return true;
    table.read(edit::current.ops);const unsigned way=static_cast<unsigned>(picked.v.angle);const int difference=picked.v.difference;
    picked.view=Drawn();picked.view.take(picked.cells,3);picked.view.sources(picked.cells);picked.v=Values();picked.v.angle=way;picked.v.difference=difference;picked.fine.clear();
    double sum=0;for(unsigned h:picked.cells) {picked.fine[h]=table.fine[h];sum+=picked.view.centre(h);}
    picked.middle=static_cast<float>(sum/static_cast<double>(picked.cells.size()));picked.world=marks::world_serial;picked.ready=true;++picked.serial;picked_mark();return true;
}
static void pick_cells(const std::vector<unsigned> &cells,int how) {   // 0 these alone, 1 these too, -1 without these
    std::vector<unsigned> next=how?picked.cells:std::vector<unsigned>();unsigned refused=0;
    for(unsigned h:cells) {
        const auto it=std::find(next.begin(),next.end(),h);
        if(how<0) {if(it!=next.end())next.erase(it);continue;}
        if(it!=next.end())continue;
        if(shape_allowed(h) && next.size()<400)next.push_back(h);else ++refused;
    }
    if(refused && next.empty())session::say(L"이 칸은 모양을 바꿀 수 없습니다 (마을·도시·관문·항구, 시설·부대가 있는 칸).");
    if(next==picked.cells)return;
    picked.cells.swap(next);picked.ready=false;++picked.serial;picked_fresh();
}
static void unpick() {picked.cells.clear();picked.ready=false;++picked.serial;}
static bool picked_apply() {   // the values of the page onto the chosen cells, in the open stroke
    if(!picked.ready || picked.cells.empty())return false;
    begin_stroke();if(!originals())return no_shapes();
    const Drawn &v=picked.view;const Values &p=picked.v;const float level=picked.middle+static_cast<float>(p.lift);ts::Change c;
    if(p.fit) {
        c=ts::stretch(v,picked.cells);
        if(p.lift) {for(auto &x:c.cell)x.second.centre=ts::keep_side(x.second.centre+p.lift,v.now(x.first));}
    }
    else if(p.shape>=0)c=ts::form(v,picked.cells,static_cast<unsigned>(p.shape),p.angle,static_cast<float>(p.difference),level);
    else if(p.equal)c=ts::level(v,picked.cells,level);
    else c=ts::move(v,picked.cells,static_cast<float>(p.lift));
    hold_places(c,v);
    if(p.fit || p.shape>=0)for(auto &x:c.cell) {   // the small relief of an original cell with this shape
        float h[ts::Handles];for(unsigned k=0;k<6;++k)h[k]=c.corner[ts::corner_of(x.first,k)];
        h[6]=x.second.centre;
        if(p.like<ts::Hexes && x.first==picked.cells[0]) {x.second.source=p.like;continue;}
        const std::vector<unsigned> found=ts::similar(original_map,v.now(x.first),h,0,1);if(!found.empty())x.second.source=found[0];
    }
    Batch b;add_change(b,c);
    for(unsigned h:picked.cells) {
        const uint32_t was=picked.fine[h],base=was==sedit::GroundOps::None?ts::FineNormal:was;
        const uint32_t f=ts::fine_word(p.rough>=0?static_cast<unsigned>(p.rough):ts::fine_rough(base),p.seam>=0?static_cast<unsigned>(p.seam):ts::fine_seam(base));
        want(b,OpKind::TerrainFine,h,f!=ts::FineNormal,f);
    }
    if(!commit(b,undo_cells()))return false;
    told(false);picked_mark();return true;
}
static std::vector<unsigned> picked_like(unsigned count) {   // the original cells offered for the first chosen cell
    if(!picked.ready || picked.cells.empty() || !originals())return {};
    float h[ts::Handles];const unsigned c=picked.cells[0];Drawn now;const Drawn::Seen &s=now.at(c);memcpy(h,s.h,sizeof(h));return ts::similar(original_map,s.now,h,0,count);
}
// ---- 처음 모습으로: the original relief where the ground is the original one, else the ground as freshly painted. Patterns go too.
static bool back_to_first(const std::vector<unsigned> &cells) {
    if(cells.empty())return false;
    end_stroke();begin_stroke();if(!originals())return no_shapes();
    std::vector<unsigned> made;std::vector<uint8_t> made_as;std::set<unsigned> cleared;Batch b;unsigned skip=0;bool any=false;
    stroke.view.take(cells,1);
    for(unsigned h:cells)if(h<sedit::HexCount) {
        const unsigned t=drawn_as(h);if(t!=original_map.terrain[h]) {made.push_back(h);made_as.push_back(static_cast<uint8_t>(t));} else cleared.insert(h);
        if(table.height[h] && live_cell(sedit::Op{OpKind::Terrain,h,rule_of(h),0},undo_cells(),skip,false)) {any=true;table.height[h]=0;}
        for(OpKind k:{OpKind::TerrainStyle,OpKind::TerrainCopy,OpKind::TerrainFine})want(b,k,h,false);
        clear_patterns(b,h);
    }
    for(unsigned h:cleared)want(b,OpKind::TerrainCell,h,false);
    for(unsigned id:ts::corners_of(std::vector<unsigned>(cleared.begin(),cleared.end()))) {
        unsigned q[3];const unsigned n=ts::cells_of_corner(id,q);bool used=false;for(unsigned i=0;i<n;++i)used=used || (table.shaped(q[i]) && !cleared.count(q[i]));
        if(!used)want(b,OpKind::TerrainCorner,id,false);
    }
    any=commit(b,undo_cells()) || any;if(any)marks::flush();
    if(!made.empty()) {
        Drawn v;v.take(made,8);Batch p;add_ground(p,made,made_as,v);any=commit(p,undo_cells()) || any;
    }
    if(any)told(false);
    end_stroke();return any;
}
// ---- 어긋난 칸: a land cell whose middle is drawn under the water, a water cell whose bed is over it (older files)
static bool amiss(unsigned hex) {
    const unsigned t=drawn_as(hex);if(ts::mixed(t))return false;
    const float g=height_of(hex);return std::isfinite(g) && (ts::water(t)?g>1:g<-1);
}
static const std::vector<unsigned> &amiss_cells() {
    static std::vector<unsigned> list;static unsigned key=~0u,world=~0u;
    if((key==edit::change_serial && world==marks::world_serial) || edit::stroke_open)return list;
    list.clear();float seven[ts::Handles];const San14TerrainMarksV2Shape *x=marks::shape_link();if(!x || !x->handles(0,seven))return list;   // asked again until the heights are known
    key=edit::change_serial;world=marks::world_serial;table.read(edit::current.ops);
    for(unsigned h=0;h<sedit::HexCount;++h)if((table.painted[h] || table.touched(h)) && !place_cell(h) && amiss(h))list.push_back(h);
    return list;
}
static bool settle_amiss() {
    const std::vector<unsigned> list=amiss_cells();if(list.empty())return false;
    end_stroke();begin_stroke();if(!originals())return no_shapes();
    stroke.view.take(list,8);std::vector<uint8_t> as;for(unsigned h:list)as.push_back(static_cast<uint8_t>(drawn_as(h)));
    Batch b;add_ground(b,list,as,stroke.view);const bool any=commit(b,undo_cells());if(any)told(false);
    end_stroke();return any;
}
// ---- 한 칸 자세히: one handle of a cell (0..5 a corner, 6 the middle) at a height over the water. The ground before the stroke is the base.
static bool set_handle(unsigned hex,unsigned k,int height) {
    if(!shape_allowed(hex) || k>=ts::Handles)return false;
    begin_stroke();if(!originals())return no_shapes();
    const std::vector<unsigned> one(1,hex);stroke.view.take(one,2);stroke.view.sources(one);stroke.cells.insert(hex);
    ts::Change c;c.cell[hex]=ts::kept(stroke.view,hex);const float to=std::min(std::max(SeaLevel+static_cast<float>(height),0.0f),ts::Highest);
    for(unsigned i=0;i<6;++i) {const unsigned id=ts::corner_of(hex,i);c.corner[id]=i==k?to:stroke.view.corner(id);}
    if(k==6)c.cell[hex].centre=ts::keep_side(to,stroke.view.now(hex));
    hold_places(c,stroke.view);Batch b;add_change(b,c);if(!commit(b,undo_cells()))return false;
    told(false);return true;
}
static bool handles_of(unsigned hex,float out[ts::Handles]) {   // over the water
    const San14TerrainMarksV2Shape *x=marks::shape_link();if(!x || hex>=sedit::HexCount || !x->handles(hex,out))return false;
    for(unsigned k=0;k<ts::Handles;++k)out[k]-=SeaLevel;
    return true;
}
// ---- 원작 지형 복사: the cells keep the step from the source (hex_translate); the first pressed cell of the stroke takes the source
static bool copy_step(unsigned hex,const std::vector<unsigned> &over,unsigned source,unsigned look,bool fit,unsigned &refused) {
    refused=0;if(source>=sedit::HexCount)return false;
    begin_stroke();if(!originals())return no_shapes();
    if(stroke.first>=sedit::HexCount) {stroke.first=hex;stroke.target=fit?stroke.view.centre(hex)-original_map.centre[source]:0.0f;}
    const sedit::World w=game_world();areas_joined=false;Batch b;bool any=false,rules=false;ts::Change c;std::vector<unsigned> fresh;
    for(unsigned cell:over)if(cell<sedit::HexCount && !stroke.cells.count(cell))fresh.push_back(cell);
    stroke.view.take(fresh,2);
    for(unsigned cell:fresh) {
        const unsigned src=sedit::hex_translate(source,stroke.first,cell),rule=rule_of(cell);
        if(src>=sedit::HexCount || !shape_allowed(cell)) {++refused;continue;}
        const unsigned from=original_terrain_of(w,src),before=drawn_as(cell);
        if((from>=15 && from<=18) || !sedit::repaintable_terrain(from)) {++refused;continue;}
        if(look==2)want(b,OpKind::TerrainLook,cell,from!=rule,from);
        else {
            unsigned skip=0;if(live_cell(sedit::Op{OpKind::Terrain,cell,from,0},undo_cells(),skip,look==1)) {any=rules=true;table.painted[cell]=1;if(look!=1)table.height[cell]=0;}
            if(rule_of(cell)!=from) {++refused;continue;}
            want(b,OpKind::TerrainLook,cell,look==1 && before!=from,before);
        }
        stroke.cells.insert(cell);if(look==1)continue;
        ts::Cell x;x.source=src;x.whole=!fit;x.centre=fit?ts::keep_side(original_map.centre[src]+stroke.target,from):original_map.centre[src];c.cell[cell]=x;
        for(unsigned k=0;k<6;++k)c.corner[ts::corner_of(cell,k)]=std::min(std::max(original_map.corner[ts::corner_of(src,k)]+stroke.target,0.0f),ts::Highest);
        want(b,OpKind::TerrainFine,cell,false);clear_patterns(b,cell);
    }
    if(fit)hold_places(c,stroke.view);
    add_change(b,c);any=commit(b,undo_cells()) || any;if(any)told(rules);
    if(areas_joined) {refresh_owners();refresh_links();}
    return any;
}
// ---- 바닥 무늬: how = 0 whole cells, 1 a sixth of a cell, 2 the small brush; value 0 = by itself, else the material + 1
static bool pattern_step(const std::vector<unsigned> &over,const std::vector<ts::Point> &points,unsigned how,unsigned radius,unsigned value) {
    begin_stroke();Batch b;
    if(how==0) {
        for(unsigned c:over)if(c<sedit::HexCount) {
            clear_patterns(b,c);uint32_t word=0;for(unsigned k=0;k<6;++k)word=ts::paint_with(word,k,value);
            want(b,OpKind::TerrainPaint,c,word!=0,word);
        }
    } else if(how==1) {
        std::map<unsigned,uint32_t> words;
        for(const ts::Point &at:points) {
            const int c=ts::cell_at(at.x,at.z);if(c<0)continue;
            const unsigned h=static_cast<unsigned>(c);const ts::Point m=ts::centre_of(h);auto i=words.find(h);
            if(i==words.end())i=words.emplace(h,table.paint[h]==sedit::GroundOps::None?0u:table.paint[h]).first;
            i->second=ts::paint_with(i->second,ts::triangle_of(at.x-m.x,at.z-m.z),value);
        }
        for(const auto &x:words)want(b,OpKind::TerrainPaint,x.first,x.second!=0,x.second);
    } else {
        const double r=1.0+radius*1.2;std::map<uint32_t,uint32_t> words;
        for(const ts::Point &at:points) {
            const int px=static_cast<int>(std::lround(at.x/100)),pz=static_cast<int>(std::lround(at.z/100)),n=static_cast<int>(std::ceil(r));
            for(int z=pz-n;z<=pz+n;++z)for(int x=px-n;x<=px+n;++x) {
                if(x<0 || z<0 || x>=static_cast<int>(ts::Map) || z>=static_cast<int>(ts::Map) || (x-at.x/100)*(x-at.x/100)+(z-at.z/100)*(z-at.z/100)>r*r)continue;
                const uint32_t id=static_cast<uint32_t>((z/2)*static_cast<int>(ts::DabWide)+x/3);auto i=words.find(id);
                if(i==words.end()) {const auto had=table.dabs.find(id);i=words.emplace(id,had==table.dabs.end()?0u:had->second).first;}
                i->second=ts::paint_with(i->second,static_cast<unsigned>((z%2)*3+x%3),value);
            }
        }
        for(const auto &x:words)want(b,OpKind::TerrainDab,x.first,x.second!=0,x.second);
    }
    if(!commit(b,undo_cells()))return false;
    told(false);return true;
}
// ---- 되돌리기 and bundles (presets, 원본 값으로)
static bool put_back(const std::vector<edit::UndoCell> &cells) {   // the ground ops of one step; the first value of a target is the one before the step
    Batch b;bool pads=false;
    for(auto i=cells.rbegin();i!=cells.rend();++i)if(sedit::ground_draw_op(i->kind)) {want(b,i->kind,i->target,i->had,i->prev.c);pads=pads || i->kind==OpKind::TerrainOption;}
    if(b.empty())return false;
    table.read(edit::current.ops);const bool any=commit(b,nullptr);if(pads)requeue_places();return any;
}
static unsigned bundle(const std::vector<sedit::Op> &list,bool wipe=false) {   // in the open stroke; the terrains of the list are on the map already; wipe: all drawing ops go first
    Batch b;bool pads=false,ground=wipe;std::set<unsigned> bare,shaped;
    for(const sedit::Op &o:list) {
        ground=ground || o.kind==OpKind::Terrain || sedit::ground_draw_op(o.kind);
        if(o.kind==OpKind::TerrainCell)shaped.insert(o.a);else if(o.kind==OpKind::Terrain && o.a<sedit::HexCount)bare.insert(o.a);
    }
    if(!ground)return 0;
    table.read(edit::current.ops);
    if(wipe)for(const sedit::Op &o:edit::current.ops)if(sedit::ground_draw_op(o.kind) && o.kind!=OpKind::TerrainOption)want(b,o.kind,o.a,false);
    for(auto i=bare.begin();i!=bare.end();)if(shaped.count(*i) || (!table.shaped(*i) && table.fine[*i]==sedit::GroundOps::None && table.paint[*i]==sedit::GroundOps::None))i=bare.erase(i);else ++i;
    // te1222: the drawing of a cell the list draws is the list's alone; what this scenario had there beside it goes (its corners too)
    std::set<unsigned> drawn;for(const sedit::Op &o:list)if(sedit::ground_cell_op(o.kind) && o.a<sedit::HexCount && !bare.count(o.a))drawn.insert(o.a);
    for(unsigned h:drawn) {
        for(OpKind k:{OpKind::TerrainCell,OpKind::TerrainFine,OpKind::TerrainStyle,OpKind::TerrainCopy,OpKind::TerrainLook})want(b,k,h,false);
        clear_patterns(b,h);
    }
    for(unsigned id:ts::corners_of(std::vector<unsigned>(drawn.begin(),drawn.end())))want(b,OpKind::TerrainCorner,id,false);
    for(unsigned h:bare) {   // an older file over a cell with a shape: the height of its Terrain op counts again
        for(OpKind k:{OpKind::TerrainCell,OpKind::TerrainFine,OpKind::TerrainStyle,OpKind::TerrainCopy})want(b,k,h,false);
        clear_patterns(b,h);
    }
    for(unsigned id:ts::corners_of(std::vector<unsigned>(bare.begin(),bare.end()))) {
        unsigned q[3];const unsigned n=ts::cells_of_corner(id,q);bool used=false;for(unsigned i=0;i<n;++i)used=used || shaped.count(q[i]) || (table.shaped(q[i]) && !bare.count(q[i]));
        if(!used)want(b,OpKind::TerrainCorner,id,false);
    }
    for(const sedit::Op &o:list)if(sedit::ground_draw_op(o.kind)) {want(b,o.kind,o.a,true,o.c);pads=pads || o.kind==OpKind::TerrainOption;}
    const unsigned n=static_cast<unsigned>(b.size());if(!n || !commit(b,undo_cells()))return 0;
    if(pads)requeue_places();
    return n;
}
}
