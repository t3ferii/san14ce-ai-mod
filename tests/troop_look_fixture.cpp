// troops1227: the pool of the models (src/scenario_editor_ship_models.inl) and what makes a troop on land one of our models (src/scenario_editor_troop_hooks.inl), on stand-ins of
// the original's functions that behave as its code reads (1C7390 gives the last ready piece, 1CB0D0 puts one back once, 1CA380 stops at the first refusal, 1C9F70 per state). The
// relay of 1CC0D0 is run as the machine code it is. A mock check, not an in-game check.
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <psapi.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <initializer_list>
#include <map>
#include <memory>
#include <string>
#include <vector>
static DWORD clock_now=100000;static DWORD fake_clock() {return clock_now;}
#define GetTickCount fake_clock
#include "../src/scenario_editor_model.h"
#include "../src/layout_api.h"
static int failures=0,checks=0;
#define CHECK(c) do{++checks;if(!(c)){++failures;printf("FAIL %s:%d %s\n",__FILE__,__LINE__,#c);}}while(0)
using Obj=uint8_t *;
static uint8_t image_bytes[64];static Obj image=image_bytes;static const San14LayoutApiV1 *layout;
static Obj pointer(Obj p,unsigned off) {return *reinterpret_cast<Obj *>(p+off);}
static uint32_t &dword(Obj p,uint64_t off) {return *reinterpret_cast<uint32_t *>(p+off);}
static std::map<std::string,unsigned> logged;
static void editor_log(const char *event,unsigned=0,unsigned=0) {++logged[event];}
static bool bad_sets,no_troops;
static bool read_file(const std::wstring &path,std::string &out) {   // the index files of the game with our two banks in them
    const bool sets=path.find(L"KIDSSystemResource.rdb")!=std::wstring::npos;out.assign(16,0);const uint32_t head=16;memcpy(&out[0],"_DRK0000",8);memcpy(&out[8],&head,4);
    const auto put=[&](uint32_t id,const char *where,uint32_t record) {const uint32_t text=static_cast<uint32_t>(strlen(where)+1),size=40+text;const size_t at=out.size();out.resize(at+((size+3u)&~3u),0);
        memcpy(&out[at],"IDRK0000",8);memcpy(&out[at+8],&size,4);memcpy(&out[at+16],&text,4);memcpy(&out[at+24],&record,4);memcpy(&out[at+36],&id,4);memcpy(&out[at+40],where,text);};
    char where[40];snprintf(where,sizeof(where),"1a0@%x#1e",sedit::ShipSetsRecord);
    if(sets)put(sedit::ShipSetsKtid,where,sedit::ShipSetsRecord);
    else {for(unsigned k=0;k<sedit::NewShips;++k)put(sedit::ship_g1m()[k],"1a0@3c04#1e",0);if(!no_troops)for(unsigned k=1;k<=sedit::TroopShapes;++k)put(sedit::troop_row(k).g1m,"1a0@3c04#1f",0);}
    return true;
}
// ---- the original's side: one ready list of pieces, a list of a display
struct Piece {uint8_t b[0x38];};
static std::vector<Piece> pieces;static std::vector<unsigned> ready_line;static unsigned walked;
static Obj __fastcall o_take(Obj,unsigned id,int) {if(id!=9 || ready_line.empty())return nullptr;const unsigned p=ready_line.back();ready_line.pop_back();return pieces[p].b;}
static void put_back(Obj o) {const unsigned p=dword(o,0xC);for(unsigned q:ready_line) {++walked;if(q==p)return;}ready_line.push_back(p);}
static Obj the_manager;static uint8_t manager_bytes[0x40];
struct Display {alignas(16) uint8_t b[0x900]{};uint32_t handle=0;std::vector<Obj> held;};
static std::vector<Display *> displays;static uint64_t counted[16];static Obj count_table=reinterpret_cast<Obj>(counted);
static Display *of(Obj d) {for(Display *x:displays)if(x->b==d)return x;return nullptr;}
static void clear_list(Display *d) {for(Obj o:d->held)put_back(o);d->held.clear();counted[d->handle]=0;}
static void __fastcall o_clear(Obj list) {clear_list(of(list-0x818));}
static void __fastcall o_show(Obj d,int state) {   // 1C9F70
    dword(d,0x740)=static_cast<uint32_t>(state);Display *x=of(d);if(state!=1) {if(state!=3)clear_list(x);return;}
    const uint8_t ship=pointer(d,0x40)[0x1C];if(ship>=11 && ship<=13) {dword(d,0x830)=1;dword(d,0x838)=0;dword(d,0x834)=ship==11?8u:ship==12?7u:9u;}else clear_list(x);
}
static bool on_water;static int land_state;
static void __fastcall o_look(Obj d);
static std::vector<float> ground_said;static float __fastcall o_ground(Obj,float,float) {return 431.0f;}
static unsigned __fastcall o_now(Obj army) {return army[sedit::ArmyLandAt];}
static unsigned sunk;static void __fastcall o_sink(Obj,unsigned kind,Obj,float,Obj,int) {CHECK(kind==0x57);++sunk;}
static unsigned __fastcall o_pieces(Obj,Obj,int) {return 0;}
enum {GA_1C4E9D=1,GA_1C4F70,GA_1C9210,GA_1CA4F0,GA_27D4158};
constexpr unsigned rva(unsigned id) {return id==GA_27D4158?16u:id;}
#define GA(x) rva(x)
template<class T> static T fn(unsigned id) {return reinterpret_cast<T>(id==GA_1C9210?reinterpret_cast<void *>(&o_clear):id==GA_1CA4F0?reinterpret_cast<void *>(&o_look):nullptr);}
#include "../src/scenario_editor_ship_models.inl"
static sedit::World game_world() {static uint8_t root[64];return sedit::World{root,nullptr};}
namespace ships {
static bool hooks=true,rules=true;static bool on() {return rules;}
static unsigned army_form(const sedit::World &,Obj army,unsigned place) {return army[0x30]?army[0x30]:place;}   // +30h here: the formation that stands in its place
using NowFn=unsigned(__fastcall *)(Obj);using ShowFn=void(__fastcall *)(Obj,int);static ShowFn next_show=&o_show;
#include "../src/scenario_editor_troop_hooks.inl"
static bool troop_looks() {return hooks;}
static void hook_show(Obj display,int state) {if(our_look(display))fn<void(__fastcall *)(Obj)>(GA_1C9210)(display+sedit::DisplayPieces);if(show_shape(display,state))return;next_show(display,state);}
}
static void __fastcall o_look(Obj d) {ships::hook_show(d,on_water?1:land_state);}   // 1CA4F0
static void frame(Display &d) {   // 1CB940: our hook, then 1CA380 for the list at +818h
    ships::look_again(d.b+0x750,nullptr,1);
    if(dword(d.b,0x740)==1 && d.held.empty())if(Obj o=ship_models::take(&o_take,the_manager,dword(d.b,0x834),0)) {d.held.push_back(o);counted[d.handle]=1;}
}
static int __fastcall o_load(Obj,Obj,unsigned set,unsigned piece,unsigned id,unsigned,Obj) {
    CHECK(id==9 || id==3);if(bad_sets && set==sedit::troop_row(7).set)return 0;
    memset(pieces[piece].b,0,0x38);dword(pieces[piece].b,8)=id;dword(pieces[piece].b,0xC)=piece;dword(pieces[piece].b,0x20)=set;return 1;
}
struct Regs {uint64_t rsi,word,seen;};
static uint64_t run_relay(Obj code,Obj display,uint32_t word) {   // as 1CC0D0 stands: rsi = the display, the sixth word at [rsp+28h] of the caller; the target gives its [rsp+30h] back
    static const uint8_t target[]={0x8B,0x44,0x24,0x30,0xC3};
    Obj t=code+256;memcpy(t,target,sizeof(target));ships::next_action=t;
    uint8_t *p=code+300;const auto put=[&](std::initializer_list<int> b) {for(int x:b)*p++=static_cast<uint8_t>(x);};
    put({0x56,0x48,0x83,0xEC,0x30,0x48,0x89,0xCE,0x89,0x54,0x24,0x28,0x48,0xB8});memcpy(p,&code,8);p+=8;put({0xFF,0xD0,0x48,0x83,0xC4,0x30,0x5E,0xC3});   // push rsi; sub rsp,30h; mov rsi,rcx; mov [rsp+28h],edx; call relay
    return reinterpret_cast<uint64_t(*)(Obj,uint32_t)>(code+300)(display,word)&0xFFFFFFFFu;
}
int main() {
    using namespace sedit;the_manager=manager_bytes;
    // the numbers: every piece has one model, every model its pieces
    {std::map<unsigned,unsigned> n;for(unsigned p=0;p<ship_models::Most;++p) {++n[piece_model(p)];CHECK(model_piece_fits(piece_model(p),p));}
     CHECK(n.size()==1+NewShips+TroopShapes && n[9]==50 && n[0x61]==50 && n[0x64]==50 && n[0x65]==TroopModels && n[0x65+31]==TroopModels && piece_model(ship_models::Most)==9);
     for(unsigned s=1;s<=TroopShapes;++s) {CHECK(model_shape(troop_model(s))==s && std::wstring(troop_row(s).name).size()<=9);for(unsigned q=1;q<s;++q)CHECK(troop_row(q).set!=troop_row(s).set && troop_row(q).g1m!=troop_row(s).g1m && std::wstring(troop_row(q).name)!=troop_row(s).name);}
     CHECK(!troop_shape(0) && !troop_shape(TroopShapes+1) && !model_shape(0x64) && !model_shape(9) && !shows_shape(0,0x65) && shows_shape(1,0x65) && !shows_shape(1,0x64));}
    // the pool, filled: one set does not load
    ship_models::handle=1;ship_models::next_load=&o_load;CHECK(ship_models::in_archives()==3 && ship_models::more_places(9,true)==ship_models::Most-50 && ship_models::more_places(9,false)==200 && !ship_models::more_places(3,true));
    CHECK(!ship_models::shape_ready(1));ship_models::grew(ship_models::Most-50);bad_sets=true;pieces.resize(ship_models::Most);
    for(unsigned p=0;p<ship_models::Most;++p) {CHECK(ship_models::hook_load(nullptr,nullptr,777,p,9,1,nullptr)==1);ready_line.push_back(p);}
    CHECK(dword(pieces[0].b,0x20)==777 && dword(pieces[50].b,0x20)==ship_sets()[0] && dword(pieces[250].b,0x20)==troop_row(1).set && dword(pieces[250+24*6].b,0x20)==777 && dword(pieces[250+24*31].b,0x20)==troop_row(32).set);
    CHECK(!ship_models::shape_ready(7) && ship_models::shape_ready(1) && ship_models::shape_ready(32) && ship_models::ready(15) && logged["scenario_editor_models_filled"]==1 && logged["scenario_editor_ship_missing"]==1);
    // taking: each its own, none before the loader is through, all of them once, and the long line is walked no more
    const auto take=[&](unsigned id) {return ship_models::take(&o_take,the_manager,id,0);};
    CHECK(!take(9));dword(the_manager,0x14)=1;
    {std::vector<Obj> got;std::map<Obj,unsigned> once;for(unsigned k=0;k<24;++k) {Obj o=take(0x65);CHECK(o && piece_model(dword(o,0xC))==0x65);got.push_back(o);++once[o];}
     CHECK(once.size()==24 && !take(0x65) && ship_models::shape_dry(1) && !ship_models::shape_dry(2) && !take(troop_model(7)));
     for(unsigned k=0;k<50;++k) {Obj o=take(0x61);CHECK(o && piece_model(dword(o,0xC))==0x61);got.push_back(o);}
     Obj o=take(0x61);CHECK(o && piece_model(dword(o,0xC))==9);got.push_back(o);   // all fifty are out: 누선
     for(unsigned k=0;k<49;++k) {o=take(9);CHECK(o && piece_model(dword(o,0xC))==9);got.push_back(o);}CHECK(!take(9));
     walked=0;for(Obj q:got)put_back(q);CHECK(walked<=got.size()*got.size()/2);for(Obj q:got)put_back(q);CHECK(ready_line.size()==got.size());   // given back twice: there once
     for(unsigned k=0;k<24;++k)CHECK(take(0x65));CHECK(!take(0x65));ship_models::dry[1]=0;ready_line.clear();for(unsigned p=0;p<ship_models::Most;++p)ready_line.push_back(p);
     ship_models::grew(ship_models::Most-50);}
    // a display: army with formation 5 in the place of 1
    FormRules &r=form_rules();reset_forms(r);r.on=1;const auto first=[](unsigned,unsigned) {return 1u;};
    const auto edit=[&](const Op &o) {CHECK(op_valid(o) && put_form_op(r,o,first));};
    *reinterpret_cast<Obj *>(image+16)=count_table;ships::next_pieces=&o_pieces;ships::next_ground=&o_ground;ships::next_height=ships::next_arrows=&o_now;ships::next_sink=&o_sink;
    static uint8_t army[64]{};army[ArmyLandAt]=1;army[ArmyShipAt]=11;army[0x30]=21;std::vector<std::unique_ptr<Display>> all;
    const auto make=[&]() {all.push_back(std::make_unique<Display>());Display &d=*all.back();displays.push_back(&d);d.handle=0;*reinterpret_cast<Obj *>(d.b+0x40)=army;return &d;};
    static uint32_t handles[40];const auto fresh=[&]() {Display *d=make();const size_t k=all.size()-1;d->handle=static_cast<uint32_t>(k%16);handles[k%40]=d->handle;*reinterpret_cast<uint32_t **>(d->b+0x828)=&handles[k%40];counted[d->handle]=0;return d;};
    Display &d=*fresh();const auto settle=[&](Display &x) {for(unsigned k=0;k<120;++k) {frame(x);clock_now+=33;}};
    o_look(d.b);CHECK(dword(d.b,0x740)==0);edit({OpKind::FormBase,21,0,1});settle(d);CHECK(dword(d.b,0x740)==0);   // no shape: the original's soldiers
    edit({OpKind::FormBase,21,1,3});settle(d);CHECK(dword(d.b,0x740)==1 && dword(d.b,0x834)==troop_model(3) && d.held.size()==1 && piece_model(dword(d.held[0],0xC))==troop_model(3));   // chosen while it stands there
    edit({OpKind::FormBase,21,1,32});settle(d);CHECK(d.held.size()==1 && piece_model(dword(d.held[0],0xC))==troop_model(32));
    edit({OpKind::FormBase,21,1,7});settle(d);CHECK(dword(d.b,0x740)==0 && d.held.empty());   // its set did not load
    edit({OpKind::FormBase,21,1,3});settle(d);CHECK(dword(d.b,0x740)==1);
    on_water=true;o_look(d.b);frame(d);CHECK(dword(d.b,0x834)==8 && d.held.empty());   // to the water: the piece goes back, the ship is asked for (8 is not one of the pool here)
    on_water=false;o_look(d.b);frame(d);CHECK(dword(d.b,0x834)==troop_model(3) && d.held.size()==1);
    land_state=3;o_look(d.b);settle(d);CHECK(dword(d.b,0x740)==3 && d.held.empty());land_state=2;o_look(d.b);CHECK(dword(d.b,0x740)==1);land_state=0;   // 전상돌격 as it was; an engine takes the shape too
    frame(d);ships::ground_now=0;ships::hook_ground(nullptr,1,2);field<float>(d.b,0x14)=445.0f;ships::hook_height(army,0,d.b);CHECK(field<float>(d.b,0x14)==431.0f);ships::ground_now=400.0f;ships::hook_height(army,0,d.b);CHECK(field<float>(d.b,0x14)==420.0f);
    CHECK(ships::hook_arrows(army,0,d.b)==8);ships::hook_sink(nullptr,0x57,nullptr,1,d.b,0);CHECK(!sunk);
    dword(d.b,0x748)=1;edit({OpKind::FormBase,21,1,1});settle(d);CHECK(dword(d.b,0x834)==troop_model(3));dword(d.b,0x748)=0;settle(d);CHECK(dword(d.b,0x834)==troop_model(1) && ships::hook_arrows(army,0,d.b)==1);   // falling: to the end as it is
    army[ArmyKindAt]=ArmyKindSupply;settle(d);CHECK(dword(d.b,0x740)==0);army[ArmyKindAt]=0;settle(d);
    // the relay
    Obj code=static_cast<Obj>(VirtualAlloc(nullptr,4096,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE));CHECK(ships::write_action(code)==code && !code[64]);
    for(unsigned act:{0u,1u,2u}) {dword(d.b,0x60)=act;CHECK(run_relay(code,d.b,0)==act && run_relay(code,d.b,3)==3);}
    dword(d.b,0x60)=7;CHECK(run_relay(code,d.b,0)==0);dword(d.b,0x60)=2;dword(d.b,0x834)=0x64;CHECK(run_relay(code,d.b,0)==0);dword(d.b,0x834)=troop_model(1);dword(d.b,0x740)=0;CHECK(run_relay(code,d.b,0)==0);dword(d.b,0x740)=1;
    // more troops than pieces: the others are the original's soldiers, and take the shape when there is one again
    std::vector<Display *> many;for(unsigned k=0;k<14;++k)many.push_back(fresh());
    for(auto &q:ship_models::waits)q=0;memset(ship_models::waits_here,0,sizeof(ship_models::waits_here));ready_line={250,251,252,253,254};
    for(Display *x:many) {o_look(x->b);frame(*x);}for(Display *x:many)frame(*x);
    unsigned ours=0,plain=0;for(Display *x:many) {ours+=dword(x->b,0x740)==1 && x->held.size()==1;plain+=dword(x->b,0x740)==0 && x->held.empty();}CHECK(ours==5 && plain==9);
    clock_now+=11000;CHECK(!ship_models::shape_dry(1));for(unsigned p=255;p<270;++p)ready_line.push_back(p);for(Display *x:many)settle(*x);ours=0;for(Display *x:many)ours+=dword(x->b,0x740)==1 && x->held.size()==1;CHECK(ours==14);
    // off: the original's again, at once
    ships::hooks=false;Display &e=*fresh();o_look(e.b);CHECK(dword(e.b,0x740)==0);ships::hooks=true;ships::rules=false;settle(d);CHECK(dword(d.b,0x740)==0 && d.held.empty());
    printf("troop_look_fixture %d checks, %d failures\n",checks,failures);return failures?1:0;
}
