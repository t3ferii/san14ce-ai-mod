// The place of the duels on an edited map, 2026-12-26 (imjin1226-50, docs/DUEL_STAGE_GROUND.md, src/scenario_duel_stage.h). A player's report: on the
// map of Europe the picture of a duel lies too low. The original holds every duel at one place of the strategy map, a desert in the west; the new
// ground had made it the bottom of the sea. Here the place moves to the best open ground of the running map.
// The original has the coordinates as constants of the EXE (ten of them, only the duel reads them). The 32 instructions that load one read our
// copy instead (hook_bytes: only the distance in the instruction changes). The copy holds the original's numbers until a map needs another place, so
// a game without an edited map holds its duels where it always did. The riders, the camera and the height (BAAF50, asked every frame) all follow from
// these numbers. The troops, castles and towns of the map are not drawn during a duel (1C84E0), so any place will do that is flat and open to the
// camera (gamecheck1227-4: the first charge is filmed from 17 columns east; a mountain there hid the riders).
// Included by scenario_editor_dll.cpp. Game UI thread only; no duel runs on a player's screen, where the place is chosen.
#include "scenario_duel_stage.h"
namespace duel_ground {
static const char *const Owner="scenario_editor_duel_ground";
struct Points {float far_point[4],near_point[4],side_a[4],side_b[4],x,x_b,z,z_b,z_far;};   // read by the game's code; at the start of a page, so movaps finds the four points aligned
enum Cell : unsigned char {Far,Near,SideA,SideB,X,XB,Z,ZB,ZFar};
static constexpr unsigned cell_at[]={0,16,32,48,64,68,72,76,80};
static_assert(offsetof(Points,x)==64 && offsetof(Points,z_far)==80,"the numbers of the duel's place");
static constexpr Points original={{48632,0,46265,1},{48632,0,41265,1},{48452,0,40865,2},{48192,0,40925,2},48632,48192,41265,40925,46265};
struct Site {unsigned id,at;Cell cell;unsigned char len;const char *bytes;};   // movaps xmm,[rip+n] (7) / movss, addss xmm,[rip+n] (8)
static const Site sites[]={
    {GA_3751B0,0xF,Far,7,"\x0F\x28\x05\x3A\x37\x04\x01"},
    {GA_376450,0x5B,X,8,"\xF3\x0F\x10\x05\xE9\x30\x04\x01"},
    {GA_376450,0x66,ZFar,8,"\xF3\x0F\x58\x15\xD6\x30\x04\x01"},
    {GA_378DD0,0x8A,Near,7,"\x0F\x28\x05\xBF\xFA\x03\x01"},
    {GA_378DD0,0x99,Near,7,"\x0F\x28\x0D\xB0\xFA\x03\x01"},
    {GA_378DD0,0x126,Near,7,"\x0F\x28\x05\x23\xFA\x03\x01"},
    {GA_378DD0,0x162,Near,7,"\x0F\x28\x05\xE7\xF9\x03\x01"},
    {GA_378DD0,0x1BB,Near,7,"\x0F\x28\x05\x8E\xF9\x03\x01"},
    {GA_378DD0,0x1CA,SideA,7,"\x0F\x28\x05\x3F\x06\x04\x01"},
    {GA_378DD0,0x210,Near,7,"\x0F\x28\x05\xC9\x05\x04\x01"},
    {GA_378DD0,0x26F,Near,7,"\x0F\x28\x05\xDA\xF8\x03\x01"},
    {GA_378DD0,0x2C3,XB,8,"\xF3\x0F\x58\x05\xFD\x04\x04\x01"},
    {GA_378DD0,0x2CB,ZB,8,"\xF3\x0F\x58\x0D\xE9\x04\x04\x01"},
    {GA_378DD0,0x2EC,SideB,7,"\x0F\x28\x0D\x2D\x05\x04\x01"},
    {GA_378DD0,0x337,Near,7,"\x0F\x28\x05\xA2\x04\x04\x01"},
    {GA_378DD0,0x3A6,Near,7,"\x0F\x28\x05\xA3\xF7\x03\x01"},
    {GA_379350,0x105,Far,7,"\x0F\x28\x05\xA4\xF4\x03\x01"},
    {GA_379F30,0xE1,Far,7,"\x0F\x28\x05\xE8\xE8\x03\x01"},
    {GA_37C0C0,0x368,Near,7,"\x0F\x28\x05\xF1\xC4\x03\x01"},
    {GA_37C0C0,0x398,Near,7,"\x0F\x28\x05\xC1\xC4\x03\x01"},
    {GA_37C0C0,0x3D5,Near,7,"\x0F\x28\x05\x84\xC4\x03\x01"},
    {GA_37C0C0,0x428,ZB,8,"\xF3\x0F\x58\x0D\x9C\xD0\x03\x01"},
    {GA_37C0C0,0x430,XB,8,"\xF3\x0F\x58\x15\xA0\xD0\x03\x01"},
    {GA_37C0C0,0x44A,SideB,7,"\x0F\x28\x0D\xDF\xD0\x03\x01"},
    {GA_37C0C0,0x49B,Near,7,"\x0F\x28\x05\xBE\xC3\x03\x01"},
    {GA_37C0C0,0x4AA,SideA,7,"\x0F\x28\x05\x6F\xD0\x03\x01"},
    {GA_37C640,0x108,X,8,"\xF3\x0F\x58\x05\x4C\xCE\x03\x01"},
    {GA_37C640,0x134,ZFar,8,"\xF3\x0F\x58\x05\x18\xCE\x03\x01"},
    {GA_37C640,0x158,X,8,"\xF3\x0F\x58\x05\xFC\xCD\x03\x01"},
    {GA_37C640,0x184,ZFar,8,"\xF3\x0F\x58\x05\xC8\xCD\x03\x01"},
    {GA_37C9D0,0x2B,X,8,"\xF3\x0F\x58\x0D\x99\xCB\x03\x01"},
    {GA_37C9D0,0x41,Z,8,"\xF3\x0F\x10\x0D\x77\xCB\x03\x01"}};
constexpr unsigned kSites=sizeof(sites)/sizeof(sites[0]);
static int handles[kSites];
static Points *points;                       // within reach of the image; nullptr = the hooks do not stand
static unsigned cell=duel_stage::Home,sign;static bool dirty=true;static ULONGLONG looked;
// The search goes on over some frames: it asks the ground at up to some 20,000 points. The old place holds until it is over.
struct Land {unsigned operator()(unsigned h) const;};struct Middle {float operator()(unsigned h) const;};struct Drawn {double operator()(double x,double z) const;};
static std::vector<uint8_t> land;static Obj map_now,field_now;   // the terrain at the start of the search; the game's two objects, asked again every frame
static std::unique_ptr<duel_stage::Search<Land,Middle,Drawn>> search;static bool blind;static unsigned frames;   // blind: the ground could not be asked
constexpr unsigned Piece=12;                                                                                      // rows, then places a frame
unsigned Land::operator()(unsigned h) const {return land[h];}
float Middle::operator()(unsigned h) const {   // 189A40: the cell's middle on the ground, as the game asks it
    alignas(16) float at[4]={};if(map_now)fn<void(__fastcall *)(Obj,unsigned,float *)>(GA_189A40)(map_now,h,at);return std::isfinite(at[1])?at[1]:0.0f;}
double Drawn::operator()(double x,double z) const {   // BAAF50: any point of the ground, as the duel's camera asks it every frame (37C7F0)
    const float y=field_now?fn<float(__fastcall *)(Obj,float,float)>(GA_BAAF50)(field_now,static_cast<float>(x),static_cast<float>(z)):0.0f;return std::isfinite(y)?y:0.0;}
static Obj field() {   // 37C7F0, 189B60: the ground BAAF50 is asked of
    const Obj root=pointer(image,GA(GA_27D4258)),app=root?fn<Obj(__fastcall *)()>(GA_14DAE0)():nullptr;
    return app?fn<Obj(__fastcall *)(Obj,Obj)>(GA_3FF3C0)(root,pointer(app,0x210)):nullptr;
}
static bool busy() {return search!=nullptr;}
static void put(unsigned to) {
    const float dx=duel_stage::shift_x(to),dz=duel_stage::shift_z(to);Points p=original;
    for(float *v:{p.far_point,p.near_point,p.side_a,p.side_b}) {v[0]+=dx;v[2]+=dz;}
    p.x+=dx;p.x_b+=dx;p.z+=dz;p.z_b+=dz;p.z_far+=dz;*points=p;cell=to;
}
// audit1226-7: every one of the 32 instructions reads our copy, or the copy keeps the original's numbers: riders and camera never part.
static int standing() {   // 1 = all, 0 = not yet, -1 = one of them does not and will not
    int all=1;
    for(int h:handles) {
        const int s=h>0?layout->hook_state(h):LAYOUT_STATE_REFUSED;
        if(s==LAYOUT_STATE_PENDING)all=0;else if(s!=LAYOUT_STATE_INSTALLED && s!=LAYOUT_STATE_CHAINED)return -1;
    }
    return all;
}
static bool running() {const Obj m=GA(GA_2786780)?*reinterpret_cast<Obj *>(image+GA(GA_2786780)):nullptr;return m && sedit::field<int>(m,0x10);}   // a duel is on: the place stays
static unsigned terrain_of(const sedit::World &w,unsigned h) {uint8_t *c=sedit::hex_at(w,h);return c?sedit::field<uint8_t>(c,sedit::off::HexTerrain):14u;}
// The ground of the running map: the place of its duels, one piece of the search a frame. A cell the world does not have counts as water.
static void choose(const sedit::World &w) {
    if(!points) {dirty=false;return;}
    const int all=standing();if(!all || running())return;   // asked again in the next frame
    if(all<0) {dirty=false;search.reset();if(cell!=duel_stage::Home)put(duel_stage::Home);fail_note::add("editor.duel","not standing");editor_log("scenario_editor_duel_ground_out",cell,0);return;}
    map_now=scene();field_now=field();
    if(dirty) {
        dirty=false;search.reset();frames=0;blind=!field_now;land.assign(sedit::HexCount,14);
        for(unsigned h=0;h<sedit::HexCount;++h)if(uint8_t *c=sedit::hex_at(w,h))land[h]=sedit::field<uint8_t>(c,sedit::off::HexTerrain);
        search.reset(new duel_stage::Search<Land,Middle,Drawn>(Land{},Middle{},Drawn{}));
    }
    if(!search || (!blind && !field_now))return;
    ++frames;if(!search->step(Piece))return;
    const duel_stage::Place p=search->best;const unsigned asked=search->asked;search.reset();
    if(p.cell!=cell)put(p.cell);
    sign=duel_stage::ground_sign(cell,Land{});
    editor_log("scenario_editor_duel_ground",p.cell,static_cast<unsigned>(p.cost));
    editor_log("scenario_editor_duel_view",static_cast<unsigned>(p.view),asked<<16|(std::min)(frames,65535u));   // what the ground hides; places looked at, frames
}
// audit1226-8: the ground there can change while the game runs, by the editor or by anything else. Once a second, about 330 cells.
static void watch(const sedit::World &w) {
    const ULONGLONG now=GetTickCount64();if(!points || now-looked<1000)return;
    looked=now;if(duel_stage::ground_sign(cell,[&](unsigned h){return terrain_of(w,h);})!=sign || (blind && field()))dirty=true;
}
static Obj page() {   // the instructions reach +-2 GB
    const uintptr_t base=reinterpret_cast<uintptr_t>(image);
    for(uintptr_t offset=uintptr_t(3)<<24;offset<uintptr_t(7)<<28;offset+=uintptr_t(1)<<16)
        if(Obj r=static_cast<Obj>(VirtualAlloc(reinterpret_cast<void *>((base+offset)&~uintptr_t(0xFFFF)),4096,MEM_COMMIT|MEM_RESERVE,PAGE_READWRITE)))return r;
    return nullptr;
}
static void install() {
    if(points || !layout || layout->size<offsetof(San14LayoutApiV1,hook_bytes)+sizeof(void *) || !layout->hook_bytes || !layout->hook_state || !layout->unhook)return;
    unsigned ok=0;
    for(const Site &s:sites)if(!GA(s.id) || memcmp(image+GA(s.id)+s.at,s.bytes,s.len)) {editor_log("scenario_editor_duel_ground_refused",GA(s.id)+s.at,0);return;}
    points=reinterpret_cast<Points *>(page());if(!points)return;
    *points=original;
    for(unsigned i=0;i<kSites;++i) {
        const Site &s=sites[i];const Obj from=image+GA(s.id)+s.at;uint8_t now[8];memcpy(now,s.bytes,s.len);
        const int rel=static_cast<int>(reinterpret_cast<Obj>(points)+cell_at[s.cell]-(from+s.len));memcpy(now+s.len-4,&rel,4);
        handles[i]=layout->hook_bytes(Owner,GA(s.id)+s.at,reinterpret_cast<const uint8_t *>(s.bytes),now,s.len,LAYOUT_ALL_OR_NONE);
        ok+=handles[i]>0;
    }
    if(ok!=kSites) {   // the manager takes the group back when a place is refused; one it never took in is ours to see
        for(int &h:handles)if(h>0) {layout->unhook(h);h=0;}
        fail_note::add("editor.duel","sites %u",ok);
    }
    editor_log("scenario_editor_duel_ground_hooks",ok,kSites);
}
}
