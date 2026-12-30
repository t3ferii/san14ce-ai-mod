#pragma once
// 진형 방향 전투 (facing1228): the rules alone, no game and no state. A scenario says what differs from the original (edui1228-11, user 2026-12-28 「방향별 공격기능을 원작 기본값으로 바꿔줘」);
// the table is the user's own design (2026-12-28, development/facing_design_20261228.json): it holds for nobody until 「추천값」 writes it into the scenario.
// The 36 cells around a troop, ring by ring (6, 12, 18), each ring from the cell straight ahead and clockwise. attack 1 = this cell can be attacked;
// zone f / s / r = an enemy there stands in front, at the side, behind; side / rear = percent of an ordinary attack that comes from there.
#include <algorithm>
#include <cstdint>
namespace facing {
constexpr int Width=220,Cells=Width*Width,Rings=3,CellsAround=36,Forms=14;
struct Rule {const char *attack,*zone;uint16_t side,rear;};
constexpr Rule rules[Forms+1]={
    {nullptr,nullptr,100,100},
    {"110001000000000000000000000000000000","ffsrsffffssrrrssffffffsssrrrrrsssfff",100,120},   // 1 어린
    {"100000100000000000000000000000000000","fssrssffsssrrrsssfffssssssrrrssssssf",120,120},   // 2 봉시
    {"100000111000000011000000000000000000","ffsrsffffssrrrssffffffsssrrrrrsssfff",120,150},   // 3 안행
    {"111111000000000000000000000000000000","ffsrsffffssrrrssffffffsssrrrrrsssfff",80,80},   // 4 방원
    {"111111000000000000000000000000000000","ffsrsffffssrrrssffffffsssrrrrrsssfff",70,70},   // 5 학익
    {"111111000000000000000000000000000000","ffsrsffffssrrrssffffffsssrrrrrsssfff",100,120},   // 6 장사
    {"111111000000000000000000000000000000","ffsrsffffssrrrssffffffsssrrrrrsssfff",100,100},   // 7 추행
    {"111111110000000001000000000000000000","ffsrsffffssrrrssffffffsssrrrrrsssfff",100,100},   // 8 정란
    {"100000110000000001000000000000000000","ffsrsffffssrrrssffffffsssrrrrrsssfff",100,100},   // 9 충차
    {"111111000000000000000000000000000000","ffsrsffffssrrrssffffffsssrrrrrsssfff",100,100},   // 10 투석
    {"111111000000000000000000000000000000","ffsrsffffssrrrssffffffsssrrrrrsssfff",100,100},   // 11 주가
    {"111111000000000000000000000000000000","ffsrsffffssrrrssffffffsssrrrrrsssfff",100,100},   // 12 몽충
    {"111111111111111111000000000000000000","ffsrsffffssrrrssffffffsssrrrrrsssfff",100,100},   // 13 누선
    {"111111000000000000000000000000000000","ffsrsffffssrrrssffffffsssrrrrrsssfff",120,120},   // 14 사이
};
inline const Rule *rule_of(unsigned form) {return form>=1 && form<=Forms?&rules[form]:nullptr;}
inline int ring_of(int cell) {return cell<6?1:cell<18?2:3;}
// What a scenario says (the editor, 「앞·옆·뒤」): a cell 1 + zone (0 f, 1 s, 2 r) + 3 when it is attacked, a share 1..400; 0 = as the original. Only what was changed is held.
constexpr unsigned CellMost=6,ShareMost=400;
inline char zone_letter(unsigned z) {return z==1?'s':z==2?'r':'f';}
inline unsigned cell_code(bool attack,char z) {return 1u+(z=='s'?1u:z=='r'?2u:0u)+(attack?3u:0u);}
// The cell straight ahead is always attacked (formrules1228-9, user 2026-12-29 「앞 1칸은 끌수 없게하자」): a troop looks at its enemy, so it can always fight the one beside it. Whatever a
// scenario or the settings say about it, only its zone counts.
constexpr int AheadCell=0;
struct Own {   // a rule of its own text; the pointers of `rule` lead into it, so it is filled where it stands and never copied
    char attack[CellsAround+1],zone[CellsAround+1];Rule rule{};bool plain=true,same=true;   // plain: it comes to the original's fight, whatever the zones are called; same: its cells do, the shares may differ
    Own()=default;Own(const Own &)=delete;Own &operator=(const Own &)=delete;
};
// own = how far the troop reaches in the original's eyes (its formation, what its force and 숙련 설정 add): every cell within it is attacked unless the scenario says otherwise, none beyond it.
// Which cells are the side and the rear comes from the table of `base`: it costs nothing as long as the shares are 100.
template<class Cell> inline const Rule *own_rule(Own &o,unsigned base,int own,Cell cell,unsigned side,unsigned rear) {   // cell(i) = the code of the cell i, 0 = as the original
    const Rule *b=rule_of(base);if(!b)return nullptr;
    o.plain=true;
    for(int i=0;i<CellsAround;++i) {
        const unsigned c=cell(i);const bool said=c>=1 && c<=CellMost,first=ring_of(i)<=own,hit=said?c>3 || i==AheadCell:first;
        o.attack[i]=hit?'1':'0';o.zone[i]=said?zone_letter((c-1)%3):b->zone[i];o.plain=o.plain && hit==first;
    }
    o.attack[CellsAround]=o.zone[CellsAround]=0;
    o.rule={o.attack,o.zone,static_cast<uint16_t>(side && side<=ShareMost?side:100u),static_cast<uint16_t>(rear && rear<=ShareMost?rear:100u)};
    o.same=o.plain;o.plain=o.plain && o.rule.side==100 && o.rule.rear==100;
    return &o.rule;
}
// 「추천값」: say(part, value) for every part of the table of `base` (0 the side, 1 the rear, 2 + the cell), 0 where it is the original's for a troop that reaches `own` cells. 안행 keeps to its two
// cells whatever 숙련 설정 says (as the table did for everybody before edui1228-11), so its third ring is said to be shut.
template<class Say> inline bool recommend(unsigned base,int own,Say say) {
    const Rule *b=rule_of(base);if(!b)return false;
    say(0u,b->side==100?0u:unsigned{b->side});say(1u,b->rear==100?0u:unsigned{b->rear});
    for(int i=0;i<CellsAround;++i) {const bool hit=b->attack[i]=='1',first=ring_of(i)<=own;say(2u+static_cast<unsigned>(i),hit==first && !(base==3 && i>=18)?0u:cell_code(hit,b->zone[i]));}
    return true;
}
struct Place {int ring=0,index=0;};   // ring 0 = the same cell, or farther than three
inline int wrap(int n,int by) {n%=by;return n<0?n+by:n;}
inline int slot(int ring,int index) {return 3*ring*(ring-1)+index;}
// A column of the map with an odd number stands half a cell higher (2B0AB0: 1 NW, 2 N, 3 NE, 4 SW, 5 S, 6 SE). Along NE r stays, along SE it grows by one.
// index: from straight north, clockwise.
inline Place place_of(int from,int to) {
    Place p;if(from<0 || to<0 || from>=Cells || to>=Cells)return p;
    const int q=to%Width-from%Width,r=(to/Width+to%Width/2)-(from/Width+from%Width/2);
    const int aq=q<0?-q:q,ar=r<0?-r:r,ad=q-r<0?r-q:q-r,ring=aq>ar?(aq>ad?aq:ad):(ar>ad?ar:ad);
    if(ring<1 || ring>Rings)return p;
    static constexpr int dq[6]={0,1,1,0,-1,-1},dr[6]={-1,0,1,1,0,-1};
    int cq=0,cr=-ring;
    for(int i=0;i<6*ring;++i) {
        if(cq==q && cr==r) {p.ring=ring;p.index=i;return p;}
        const int side=(i/ring+2)%6;cq+=dq[side];cr+=dr[side];
    }
    return p;
}
inline int ahead(int from,int face,int steps) {   // the cell so many steps straight ahead; -1 = off the map
    static constexpr int dq[6]={0,1,1,0,-1,-1},dr[6]={-1,0,1,1,0,-1};
    if(from<0 || from>=Cells || face<0 || face>5)return -1;
    const int q=from%Width+dq[face]*steps,r=from/Width+from%Width/2+dr[face]*steps,y=r-q/2;
    return q<0 || q>=Width || y<0 || y>=Width?-1:y*Width+q;
}
// Tenths of a degree from north, clockwise: the direction from the middle of one cell to the middle of the other.
inline int angle_of(Place p) {
    static constexpr int one[6]={0,600,1200,1800,2400,3000},two[2]={0,300},three[3]={0,191,409};
    if(p.ring==1)return one[p.index];
    if(p.ring==2)return p.index/2*600+two[p.index%2];
    return p.ring==3?p.index/3*600+three[p.index%3]:0;
}
inline int turn(int a,int b) {const int d=wrap(a-b,3600);return d>1800?3600-d:d;}
inline int seen(Place p,int face) {return slot(p.ring,wrap(p.index-face*p.ring,6*p.ring));}   // the cell as a troop sees it that looks to face (0 north .. 5, clockwise)
inline int reach(const Rule &r) {for(int i=CellsAround-1;i>=0;--i)if(r.attack[i]=='1')return i<6?1:i<18?2:3;return 0;}
inline bool hits(const Rule &r,Place p,int face) {return p.ring>=1 && r.attack[seen(p,face)]=='1';}
inline char zone(const Rule &r,Place p,int face) {return p.ring>=1?r.zone[seen(p,face)]:'f';}
inline unsigned percent(const Rule &r,Place p,int face) {const char z=zone(r,p,face);return z=='s'?r.side:z=='r'?r.rear:100u;}
inline int hurt(int was,unsigned share,int soldiers) {   // nobody hit stays nobody hit; whoever is hit loses one at least and never more than there are
    if(was<=0 || share==100)return was;
    const int most=soldiers>0 && soldiers<9999?soldiers:9999,now=static_cast<int>(static_cast<long long>(was)*share/100);
    return now<1?1:now>most?(was>most?was:most):now;
}
inline int face_of_move(unsigned moved) {static constexpr int8_t to[7]={-1,5,0,1,4,3,2};return moved<=6?to[moved]:-1;}   // troop +0x36; -1 = it has not moved yet
struct Target {int hex=-1;unsigned kind=0,id=0;Place at;};
struct Wish {unsigned kind=0xFF,id=0;};
struct Choice {int target=-1,face=-1;};
// The front goes to the enemy, whatever is attacked from there (formrules1228-6, user 2026-12-29): a formation that attacks behind itself alone does not turn its back to reach him. Where two
// facings have him equally in front (a corner of the second ring), the one that attacks him, then the least turn. -1 = he stands on no cell around.
inline int face_to(const Rule &r,Place p,int now) {
    int best=-1,off=0,by=0;bool can=false;
    if(p.ring>=1)for(int m=0;m<6;++m) {
        const int o=turn(angle_of(p),m*600),t=now<0?0:turn(m*600,now*600);const bool h=hits(r,p,m);
        if(best<0 || o<off || (o==off && (h!=can?h:t<by))) {best=m;off=o;by=t;can=h;}
    }
    return best;
}
// Those it attacks when it looks at them come first: the wishes in their order (the enemy that was named, the one the troop fights already), then the one that needs the least turn. If there
// is none it still looks at one of them, chosen the same way, and attacks whoever stands on its cells then - or nobody. The same question has the same answer.
inline Choice choose(const Rule &r,int now,const Target *targets,int count,const Wish *wishes,int wished) {
    const auto pick=[&](const Wish *w,bool hit) {
        Choice c;int by=0,ring=0;bool still=false;   // a city stands on many cells: the one it needs no turn for, or the answer would move when the list is made anew
        for(int i=0;i<count;++i) {
            if(w && (targets[i].kind!=w->kind || targets[i].id!=w->id))continue;
            const int face=face_to(r,targets[i].at,now);if(face<0 || (hit && !hits(r,targets[i].at,face)))continue;
            const int t=now<0?0:turn(angle_of(targets[i].at),now*600);
            const bool stays=face==now;
            if(c.target<0 || (stays && !still) || (stays==still && (t<by || (t==by && targets[i].at.ring<ring)))) {c.target=i;c.face=face;by=t;ring=targets[i].at.ring;still=stays;}
        }
        return c;
    };
    for(const bool hit:{true,false}) {
        for(int i=0;i<wished;++i)if(wishes[i].kind!=0xFF) {const Choice c=pick(&wishes[i],hit);if(c.target>=0)return c;}
        const Choice c=pick(nullptr,hit);if(c.target>=0)return c;
    }
    return {};
}
// Walking (formrules1228-11, user 2026-12-29 「맞춘 사거리에 맞춰서 이동이 되어야지」): a troop that goes for an enemy stands still where it can attack him by turning alone, and goes on where it cannot.
// The original (2C9330) asks for its own distance only. was = its answer (1 = walk on); seen = he stands on a cell around, met = one of his cells can be attacked from here. A city, a gate and a
// building make it stop earlier only when it attacks farther than the original's reach (longer(), formrules1228-19); else the original's distance holds, unless it cannot attack them from there.
inline bool longer(const Rule &r,int own) {return reach(r)>own;}
// Walls that have 1 left fall only to a troop that touches them (2A0750): then it walks up to them whatever its cells are, as the original's own 안행 does (2C9330, less than 2 left).
inline int walks_up(int was,bool touches) {return touches?0:(was?was:1);}
inline bool meets(const Rule &r,Place p) {const int face=face_to(r,p,-1);return face>=0 && hits(r,p,face);}
inline int walks(int was,bool troop,bool seen_him,bool met) {return !seen_him?was:!met?1:troop?0:was;}
// How far the cells must be looked through: the farthest that is attacked, and the original's reach, whose cells are taken out one by one.
inline int far_reach(const Rule &r,int own) {return (std::min)(Rings,(std::max)(reach(r),own));}
inline bool open(const Rule &r,Place p,int face) {return p.ring<1 || hits(r,p,face);}
// What the map shows of it (scenario_editor_facing.inl). Here so that the fixture holds it against open().
enum View : unsigned char {ViewNone,ViewAttack,ViewSide,ViewRear};
constexpr int ViewSpan=2*Rings+1;
// far = as far_reach(); a troop that has not moved yet (face -1) fights to all sides. The sides and the rear are shown two cells deep: nobody but a few attacks from farther away.
inline View view_of(const Rule &r,int far_cells,Place p,int face) {
    if(p.ring<1)return ViewNone;
    if(p.ring<=far_cells && (face<0 || open(r,p,face)))return ViewAttack;
    if(face<0 || p.ring>2 || percent(r,p,face)==100)return ViewNone;
    return zone(r,p,face)=='r'?ViewRear:ViewSide;
}
struct Shown {unsigned id=0;int hex=-1,face=-1;unsigned char at[ViewSpan*ViewSpan]={};};   // at: the square of cells around it, row by row
inline int view_cell(int hex,int k) {   // the k-th cell of that square; -1 = off the map
    const int x=hex%Width+k%ViewSpan-Rings,y=hex/Width+k/ViewSpan-Rings;
    return x<0 || y<0 || x>=Width || y>=Width?-1:y*Width+x;
}
}
