#pragma once
// te1222 terrain editing v3 (docs/TERRAIN_EDIT_V3_PROPOSAL.md): the drawing ops of the ground in tables, read from the edit list in one pass.
// The list has no index of its own (many places change it), so a flush, a stroke step or a load reads it once instead of searching it for
// every cell. Pure: the fixture uses it too. The arithmetic of the shapes is terrain_shape.h.
#include "scenario_editor_model.h"
#include "terrain_shape.h"
namespace sedit {
struct GroundOps {
    static constexpr uint32_t None=0xFFFFFFFFu;
    std::vector<uint32_t> word,fine,paint,style,look,copy,corner;std::vector<int16_t> height;std::vector<uint8_t> painted;   // painted: has a Terrain op
    std::map<uint32_t,uint32_t> dabs;bool pads_off=false;
    void read(const std::vector<Op> &ops) {
        for(std::vector<uint32_t> *v:{&word,&fine,&paint,&style,&look,&copy})v->assign(HexCount,None);
        corner.assign(terrain_shape::Corners,None);height.assign(HexCount,static_cast<int16_t>(0));painted.assign(HexCount,static_cast<uint8_t>(0));dabs.clear();pads_off=false;
        for(const Op &o:ops) {
            if(o.kind==OpKind::Terrain && o.a<HexCount) {height[o.a]=static_cast<int16_t>(op_height(o));painted[o.a]=1;}
            else if(o.kind==OpKind::TerrainDab)dabs[o.a]=o.c;
            else if(o.kind==OpKind::TerrainOption && o.a==TerrainOptionPadsOff)pads_off=o.c!=0;
            else if(uint32_t *s=slot(o.kind,o.a))*s=o.c;
        }
    }
    uint32_t *slot(OpKind k,uint32_t a) {
        if(k==OpKind::TerrainCorner)return a<corner.size()?&corner[a]:nullptr;
        if(a>=word.size())return nullptr;
        switch(k) {
        case OpKind::TerrainCell:return &word[a];case OpKind::TerrainFine:return &fine[a];case OpKind::TerrainPaint:return &paint[a];
        case OpKind::TerrainStyle:return &style[a];case OpKind::TerrainLook:return &look[a];case OpKind::TerrainCopy:return &copy[a];default:return nullptr;
        }
    }
    bool shaped(unsigned hex) const {return word[hex]!=None;}
    bool corner_used(unsigned id) const {   // by a cell that still holds a shape
        unsigned q[3];const unsigned n=terrain_shape::cells_of_corner(id,q);for(unsigned i=0;i<n;++i)if(shaped(q[i]))return true;
        return false;
    }
    bool touched(unsigned hex) const {return shaped(hex) || fine[hex]!=None || paint[hex]!=None || copy[hex]!=None || height[hex] || (style[hex]!=None && (style[hex]&~4u));}   // 4 = San14MarkPadForce
};
// The pixels of the small brush that lie in a cell: (dab, its fields).
inline std::map<uint32_t,unsigned> dabs_of_cell(unsigned hex) {
    namespace ts=terrain_shape;std::map<uint32_t,unsigned> out;const ts::Point c=ts::centre_of(hex);
    for(int z=static_cast<int>(c.z/100)-5;z<=static_cast<int>(c.z/100)+5;++z)for(int x=static_cast<int>(c.x/100)-5;x<=static_cast<int>(c.x/100)+5;++x)
        if(x>=0 && z>=0 && x<static_cast<int>(ts::Map) && z<static_cast<int>(ts::Map) && ts::cell_at(x*100.0,z*100.0)==static_cast<int>(hex))
            out[static_cast<uint32_t>((z/2)*static_cast<int>(ts::DabWide)+x/3)]|=1u<<((z%2)*3+x%3);
    return out;
}
}
