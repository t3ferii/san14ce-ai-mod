// groupmove1224, NEW_FEATURE_GUIDE 0-1 step 7: the seven calls of 부대 배치판 in the real EXE image (mapped, not run): on, off
// (the original bytes), on, off, then each call already taken by another mod = refused with nothing written. Mock check: no game runs here.
#define GROUP_BOARD_PLAN_MS 60000
#include "../src/package_info.cpp"
#include "map_exe.h"
static int checks,failures;static const char *last="";
static void expect(bool ok,const char *what) {++checks;last=what;if(!ok) {++failures;printf("FAIL %s\n",what);}}
template<class S,class L,unsigned N> static void calls(const char *name,const S (&sites)[N],L (&links)[N],bool(*install)()) {
    unsigned char keep[N][5];for(unsigned i=0;i<N;++i)memcpy(keep[i],image+sites[i].at,5);
    auto original=[&] {for(unsigned i=0;i<N;++i)if(memcmp(keep[i],image+sites[i].at,5))return false;return true;};
    for(int round=0;round<2;++round) {
        expect(install(),name);
        for(unsigned i=0;i<N;++i)expect(image[sites[i].at]==0xE8 && memcmp(keep[i],image+sites[i].at,5),"a call goes to the mod");
        for(unsigned i=N;i--;)call_restore(links[i]);
        expect(original(),"off = the original bytes");
    }
    for(unsigned i=0;i<N;++i) {
        image[sites[i].at+1]^=1;const bool taken=install();image[sites[i].at+1]^=1;
        expect(!taken && original(),"a call another mod took is refused, nothing written");
    }
}
// ---------------------------------------------------------------- the module's own steps on a made-up screen: the original functions it calls are replaced in the
// mapped image by small ones that keep the same fields. It shows that no way out loses an order; it does not show what the game itself does.
namespace mock {
static std::vector<unsigned char> world(0x90000),cells(48400*0x40),ground(0x100),state(0x800),manager(0x40),box(0x40);
struct Line {alignas(16) unsigned char b[0x100]={};std::vector<Obj> cells,recs;};
static std::vector<std::unique_ptr<Line>> keep;static std::vector<std::vector<unsigned char>> armies,records,people;
static std::vector<Obj> recs,open_,done,real,states;static Obj *holder[2];static std::vector<unsigned> sent;
static bool ctrl,closed,cancelled;static int box_state,menus;static unsigned char bar[0x100];
template<class T> static void set(Obj o,unsigned at,T v) {memcpy(o+at,&v,sizeof(v));}
template<class T> static void span(Obj o,unsigned at,std::vector<T> &v) {set(o,at,v.data());set(o,at+8,v.data()+v.size());}
static Obj cell(int n) {return &cells[static_cast<size_t>(n)*0x40];}
static Obj S() {return state.data();}
static void sync() {
    for(auto &l:keep) {span(l->b,0,l->cells);span(l->b,0x30,l->recs);}
    span(S(),0x540,recs);span(S(),0x560,done);span(S(),0x578,open_);holder[0]=real.data();holder[1]=real.data()+real.size();set(S(),0x590,&holder[0]);
}
static Line *line() {keep.push_back(std::make_unique<Line>());return keep.back().get();}
static Line *of(Obj l) {for(auto &k:keep)if(k->b==l)return k.get();return nullptr;}
static int picked(Obj r) {int v;memcpy(&v,r+0x6C,4);return v;}
static Obj __fastcall states_() {return manager.data();}
static int __fastcall yes(Obj o) {return o!=nullptr;}
static int __fastcall number_(Obj c) {return static_cast<int>((c-cells.data())/0x40);}
static Obj __fastcall ground_(Obj c) {return c;}
static bool closed_map;
static int __fastcall cost_(Obj c) {return closed_map?0:number_(c)%220==160?60:70;}   // a cheap road down column 160
static Obj __fastcall copy_(Obj to,Obj army) {memcpy(to,army,0x200);return to;}
static int __fastcall points_(Obj army) {return static_cast<int>(dword(army,0x100));}
static unsigned __fastcall last_(Obj) {return 48400;}
static Obj __fastcall none(Obj) {return nullptr;}
static void __fastcall nothing(Obj) {}
static int __fastcall army_at(Obj c) {const int n=number_(c);for(size_t i=0;i<armies.size();++i)if(word(armies[i].data(),0x2A)==n)return static_cast<int>(i)+1;return 0;}
static unsigned __fastcall two(Obj) {return 2;}
static const wchar_t *__fastcall name(Obj) {return L"무장";}
static void __fastcall relines(Obj) {Line *l=line();for(Obj r:recs)if(picked(r))l->recs.push_back(r);open_.clear();if(!l->recs.empty()) {l->cells={cell(1),cell(1)};set(l->b,0xB0,1);open_.push_back(l->b);}sync();}
static void __fastcall shut_menu(Obj) {set<Obj>(S(),0x4D0,nullptr);}
static void __fastcall pick(Obj,Obj unit) {Obj r=recs[static_cast<size_t>(unit-bar)];const int was=picked(r);if(!ctrl)for(Obj q:recs)set(q,0x6C,0);set(r,0x6C,ctrl && was?0:1);relines(S());}
static int __fastcall relay_(Obj l,Obj c,int have) {Line *k=of(l);k->cells.insert(k->cells.end()-1,c);set(l,0x50,have+1);sync();return 1;}
static void __fastcall show(Obj l,int on) {set(l,0xB0,on);}
static std::vector<Obj> rings;static int remade;   // the lines whose rings are on the screen: only 7E5B60 empties the list
static void __fastcall remake(Obj) {++remade;rings.clear();for(auto *v:{&done,&open_})for(Obj l:*v)if(dword(l,0xB0))rings.push_back(l);}
static void __fastcall light(Obj) {for(Obj l:done) {bool on=false;for(Obj q:of(l)->recs)on|=picked(q)!=0;set(l,0xB0,on?1:0);if(on)rings.push_back(l);}}   // 7FE480
static bool only(Obj record) {size_t n=0;bool ok=true;for(Obj l:rings)if(std::find(done.begin(),done.end(),l)!=done.end()) {++n;ok=ok && of(l)->recs[0]==record;}for(Obj l:done)ok=ok && (dword(l,0xB0)!=0)==(of(l)->recs[0]==record);return ok && n==(record?1u:0u);}
static void __fastcall pair(Obj,Obj) {}
static int on_cell=0xFF;static Obj owner=nullptr;static bool blocked=false;static int aimed=-1;
static int __fastcall kind_(Obj,Obj) {return on_cell;}
static Obj __fastcall owner_(Obj) {return owner;}
static void __fastcall aim_(Obj l,Obj c,int) {static unsigned char seg[16];aimed=number_(c);set(seg,8,blocked?0:5);set(l,0x18,static_cast<Obj>(seg));set(l,0x20,static_cast<Obj>(seg)+16);}
static void __fastcall menu(Obj,Obj) {++menus;set(S(),0x4D0,&bar[0]);}
static void __fastcall write(Obj,group_board::Command *c) {   // 7E9900: every picked record gets the order, its line is finished, then the decision
    for(Obj r:recs)if(picked(r)) {
        set(r,0x38,c->action);Line *l=line();l->recs={r};l->cells=of(open_[0])->cells;l->cells.back()=c->cell;set(l->b,0x50,dword(open_[0],0x50));
        for(size_t i=done.size();i--;)if(of(done[i])->recs[0]==r)done.erase(done.begin()+static_cast<std::ptrdiff_t>(i));
        set(l->b,0xB0,1);done.push_back(l->b);
    }
    sync();remake(S());shut_menu(S());group_board::written_site(S(),&bar[0]);
}
static void __fastcall one_back(Obj) {Line *l=of(open_[0]);const int n=static_cast<int>(dword(l->b,0x50));if(n) {l->cells.erase(l->cells.end()-2);set(l->b,0x50,n-1);sync();}else group_board::cancel_site(S());}
static void __fastcall back_button(Obj) {group_board::cancel_site(S());}
static void __fastcall drop_all_(Obj s) {cancelled=true;set(s,8,0x7ffffffe);}
static void __fastcall relays_(Obj) {   // 7DB0C0: the finished lines' relays into the picked records
    for(Obj l:done) {Obj q=of(l)->recs[0];if(!picked(q))continue;for(unsigned k=0;k<5;++k)set(q,0x24+k*4,k<dword(l,0x50)?number_(of(l)->cells[k+1]):48400);}
}
static void __fastcall hand_over(Obj) {for(Obj r:recs)if(picked(r))sent.push_back(dword(r,4));}
static void __fastcall place(Obj,unsigned c,float *p) {const int x=static_cast<int>(c%220),y=static_cast<int>(c/220);p[0]=x*3.0f;p[1]=0;p[2]=y*2.0f+encircle_outline::shift(x,true);}
static void __fastcall close_(Obj) {closed=true;}
static int __fastcall box_(Obj) {return box_state;}
static bool facilities;static int __fastcall window_up_(Obj) {return facilities;}   // 870ED0 of the state's +0x4D8, the facility list (7E25C0)
static void __fastcall decided(Obj,Obj) {hand_over(S());closed=true;set(S(),8,0x7ffffffd);}
template<class F> static void put(unsigned rva,F f) {
    DWORD old=0;if(!rva || !VirtualProtect(image+rva,16,PAGE_EXECUTE_READWRITE,&old)) {expect(false,"an original function can be replaced");printf("  rva %X error %lu\n",rva,GetLastError());return;}
    unsigned char j[12]={0x48,0xB8,0,0,0,0,0,0,0,0,0xFF,0xE0};void *to=reinterpret_cast<void *>(f);memcpy(j+2,&to,8);memcpy(image+rva,j,12);}
static void functions() {
    put(GA(GA_11040),&states_);put(GA(GA_331780),&yes);put(GA(GA_22F830),&number_);put(GA(GA_233310),&ground_);put(GA(GA_2315A0),&none);put(GA(GA_232F60),&army_at);
    put(GA(GA_22CB80),&two);put(GA(GA_230950),&name);put(GA(GA_7CB280),&shut_menu);put(GA(GA_7E5010),&relines);put(GA(GA_7E0E80),&pick);put(GA(GA_7C6910),&relay_);put(GA(GA_7E7EE0),&show);
    for(const unsigned f:{GA(GA_7F6570),GA(GA_7FC0A0),GA(GA_7FD340),GA(GA_7FC510),GA(GA_7F71E0),GA(GA_223560)})put(f,&nothing);
    put(GA(GA_7F77A0),&show);put(GA(GA_7E5B60),&remake);put(GA(GA_7FE480),&light);put(GA(GA_18CE00),&pair);put(GA(GA_7C6AA0),&pair);put(GA(GA_7CE430),&pair);put(GA(GA_7E8670),&aim_);put(GA(GA_7CEBF0),&kind_);put(GA(GA_22E2A0),&owner_);put(GA(GA_7C8050),&menu);put(GA(GA_7E9900),&write);
    put(GA(GA_7CC260),&one_back);put(GA(GA_7CC530),&back_button);put(GA(GA_7C76F0),&drop_all_);put(GA(GA_7F7380),&hand_over);put(GA(GA_7CD820),&close_);put(GA(GA_375D40),&box_);put(GA(GA_870ED0),&window_up_);
    put(GA(GA_7DB0C0),&relays_);put(GA(GA_BF1B0),&cost_);put(GA(GA_9580),&copy_);put(GA(GA_2B7450),&last_);put(GA(GA_26AB00),&points_);put(GA(GA_22E690),&last_);
    put(GA(GA_189A40),&place);set(image+GA(GA_1BB6D50),0,&bar[0]);put(GA(GA_10F20),&none);put(GA(GA_86D760),&none);put(GA(GA_7EE690),&decided);put(GA(GA_7CD470),&nothing);put(GA(GA_2C61A0),&yes);
}
static void screen(int n) {   // n armies in the field, every one of them picked
    if(group_board::board) {states.clear();span(manager.data(),0x18,states);set<unsigned long long>(manager.data(),0x10,0);group_board::map_tick();}
    keep.clear();armies.assign(static_cast<size_t>(n),std::vector<unsigned char>(0x200));records=people=armies;recs.clear();open_.clear();done.clear();real.clear();sent.clear();rings.clear();remade=0;
    std::fill(state.begin(),state.end(),static_cast<unsigned char>(0));ctrl=closed=cancelled=false;box_state=menus=0;
    Obj w=world.data();set(image+GA(GA_2780F60),0,w);
    for(int i=0;i<48400;++i){set(w,0xE270+static_cast<unsigned>(i)*8,cell(i));set<unsigned short>(cell(i),0x2A,1);}
    for(unsigned i=0;i<=500;++i) {set(w,0x7E838+i*8,static_cast<Obj>(nullptr));set(w,0x158+(100+i)*8,static_cast<Obj>(nullptr));}   // the armies of the screen before are gone: what stood there is freed memory
    for(int i=0;i<n;++i) {
        const size_t k=static_cast<size_t>(i);set<unsigned short>(armies[k].data(),0x2A,static_cast<unsigned short>(5000+i*440));set<unsigned short>(armies[k].data(),0x12,static_cast<unsigned short>(100+i));
        set(w,0x7E838+static_cast<unsigned>(i+1)*8,armies[k].data());set(w,0x158+static_cast<unsigned>(100+i)*8,people[k].data());real.push_back(armies[k].data());
        set(armies[k].data(),0x100,100);for(unsigned q=0;q<5;++q)set(records[k].data(),0x24+q*4,48400);
        set(records[k].data(),4,100+i);set(records[k].data(),0x6C,1);recs.push_back(records[k].data());
    }
    set(S(),0,image+GA(GA_145A298));set(S(),0x538,3);set(S(),0x5C8,box.data());set(S(),0x628,cell(9000));
    states={S()};set(manager.data(),0x20,states.data());set<unsigned long long>(manager.data(),0x10,1);relines(S());
}
static Line *before(int i,int to,int action) {   // the order army i already has when the screen opens
    Obj q=recs[static_cast<size_t>(i)];set(q,0x38,action);Line *l=line();l->recs={q};l->cells={cell(word(armies[static_cast<size_t>(i)].data(),0x2A)),cell(to)};set(l->b,0xB0,1);done.push_back(l->b);sync();rings.push_back(l->b);return l;
}
static void ask(int what,int row) {{const group_board::Guard g;group_board::asked.push_back({what,row});}group_board::map_tick();}
static void order(int row,int at,int action) {   // press the portrait, then a cell, choose the word in the menu
    ask(group_board::Pick,row);set(S(),0x628,cell(at));group_board::menu_site(S(),cell(at));group_board::Command c={action,9,at,0,cell(at),0,0xBD10,0};write(S(),&c);group_board::map_tick();
}
static void via(int row,int at) {ask(group_board::Pick,row);set(S(),0x628,cell(at));group_board::menu_site(S(),cell(at));relay_(open_[0],cell(at),static_cast<int>(dword(open_[0],0x50)));shut_menu(S());group_board::map_tick();}
static void step(int n=1) {while(n--)group_board::map_tick();}
static void clean(const char *what) {step();expect(!group_board::board && !group_board::hands && group_board::marks.empty() && group_board::model.rows.empty() && !route_display::quiet && !group_board::active && !group_board::held && !group_board::broken,what);}
static void run() {
    group_board::settle_ms=0;
    namespace g=group_board;using V=std::vector<unsigned>;functions();static ModFeatures features;package_features=&features;mod_features.group_board=true;mod_features.board_routes=false;
    screen(1);step();expect(!g::active && g::men.empty(),"one army: the original's screen alone");
    screen(3);step();expect(g::active && g::men.size()==3 && !g::hands && route_display::quiet,"three picked: the list, nothing held");
    set(recs[1],0x6C,0);step();expect(g::men.size()==2 && g::model.rows.size()==2,"one taken away on the map: one row less");
    set(recs[1],0x6C,1);step();expect(g::men.size()==3 && g::men[2].id==101,"one more: a row at the end");
    g::menu_site(S(),cell(7000));expect(menus==1,"a click without a portrait: the original's menu for all");shut_menu(S());
    g::back_site(S());expect(cancelled,"a right click before any portrait: the original's way out");clean("nothing of ours is left");
    screen(3);step();order(0,9000,1);expect(g::hands && g::men[0].set && g::men[0].mine.goal==9000 && g::now==1 && !closed,"the first order: the next officer, the screen stays");
    expect(picked(recs[0])==0 && picked(recs[1])==1 && picked(recs[2])==0,"one officer is the original's selection");expect(g::marks.size()==1,"the goal's portrait stands on the map");
    g::back_site(S());step();expect(closed && !cancelled && sent==V({100}),"a right click: out, the order given stays");clean("no portrait is left on the map (right click)");
    screen(3);step();order(0,9000,1);back_button(S());step();expect(closed && !cancelled && sent==V({100}),"the original's 뒤로: the order stays too");clean("no portrait is left (뒤로)");
    screen(3);step();order(1,9000,1);g::empty_site(S());step();expect(!closed && !cancelled && g::hands,"an empty drag on the map does not leave");g::decide_site(S());step();expect(closed && sent==V({101}),"the original's decision");clean("no portrait is left (decision)");
    screen(3);step();ask(g::Take,1);g::back_site(S());step();expect(cancelled && !closed && sent.empty(),"no order: a right click is the original's way out");clean("nothing is left (no order)");
    screen(3);step();via(0,8000);via(0,8100);expect(g::men[0].draft==std::vector<int>({8000,8100}) && !g::men[0].set,"two relays, no order yet");
    ask(g::Pick,1);ask(g::Pick,0);expect(dword(open_[0],0x50)==2,"the relays come back with the officer");
    g::back_site(S());step();expect(g::men[0].draft==std::vector<int>({8000}) && g::board,"a right click takes one relay back");
    order(0,9000,4);expect(g::men[0].set && g::men[0].mine.relays==1 && g::men[0].mine.action==4,"the order ends the way");
    order(1,9100,1);expect(!closed,"one is open");order(2,9200,16);step(5);expect(!closed && g::board && g::hands && g::now==2,"the last order: the screen waits");
    order(1,9150,1);step(5);expect(!closed && g::men[1].mine.goal==9150,"an order can still be changed");expect(only(recs[1]),"the one line seen is the changed one's");
    g::back_site(S());step();expect(closed && sent==V({100,101,102}),"a right click sends all three");clean("no portrait is left (last order)");
    screen(3);step();order(0,9000,1);set(recs[1],0x38,11);g::decide_site(S());
    {Line *l=line();l->recs={recs[1]};l->cells={cell(1),cell(3000)};done.push_back(l->b);sync();}step();expect(g::hands && g::men[1].set && g::men[1].mine.action==11 && !closed,"퇴각 is one officer's order");
    ctrl=true;g::pick_site(S(),&bar[2]);ctrl=false;step();expect(g::men.size()==2 && g::men[0].set && g::men[1].set && picked(recs[0])+picked(recs[1])==1,"Ctrl + click takes one away, orders stay");
    ctrl=true;g::pick_site(S(),&bar[2]);ctrl=false;step();expect(g::men.size()==3 && g::men[2].id==102 && !g::men[2].set,"and brings it back");
    box_state=2;for(Obj r:recs)set(r,0x6C,0);step();box_state=3;set(recs[2],0x6C,1);step();expect(picked(recs[2])==1,"a drag on the map is not disturbed");box_state=0;step();
    expect(g::men.size()==3 && g::men[0].set,"after it: those with an order and those picked");
    mod_features.group_board=false;step();expect(!g::board && picked(recs[0])==1 && picked(recs[2])==1 && !route_display::quiet,"switched off: the original's group again");mod_features.group_board=true;
    screen(3);step();ask(g::Take,1);set(S(),0x628,cell(20000));ask(g::DropAll,1);step(8);expect(!closed && g::men[0].mine.goal==19560 && g::men[1].mine.goal==20000 && g::men[2].mine.goal==20440,"지금 대열 그대로: a portrait let go takes all of them");expect(g::now==1,"the chosen one stays the measure");
    g::back_site(S());step();expect(closed && sent==V({100,101,102}),"and a right click sends them");clean("no portrait is left (all as they stand)");
    screen(3);step();order(0,9000,1);states.clear();set<unsigned long long>(manager.data(),0x10,0);clean("the screen went away: nothing is left");
    // audit1226-27 (user 2026-12-27 「부대 여러개 선택하고 건설 눌렀을때 ui가 원작 건설 목록을 가리는 버그」): 건설 at the lower left before any portrait is taken, and with one in hand
    for(int hand=0;hand<2;++hand) {
        screen(3);step();if(hand) {ask(g::Pick,1);step();}
        const int w=g::screen_w,h=g::screen_h;g::screen_w=1920;g::screen_h=1080;const auto over=[] {return g::hit_at(static_cast<int>((g::panel::kX+20)*g::panel::scale(1080)),static_cast<int>((g::panel::kY+g::panel::kHeadH+10)*g::panel::scale(1080)));};
        expect(g::gate() && over()==g::panel::RowAt,hand?"one in hand: the list is there":"picked on the map: the list is there");
        set(S(),0x4D8,&bar[24]);facilities=true;step();expect(!g::gate() && over()==g::panel::None && g::men.size()==3 && g::showing(),"the original's facility list is open: nothing of ours is drawn or pressed over it");
        ask(g::Pick,2);expect(g::now==(hand?1:-1),"and nothing is answered meanwhile");
        facilities=false;step();expect(g::gate() && over()==g::panel::RowAt && g::men.size()==3,"it is closed: the list is back as it was");set(S(),0x4D8,static_cast<Obj>(nullptr));{const g::Guard q;g::asked.clear();}
        g::screen_w=w;g::screen_h=h;g::back_site(S());step();clean("nothing is left (facility list)");
    }
    // 「지금 대열 그대로 진군」 on, a cell pressed: no menu, each goes as far and the same way as the first one
    screen(3);step();{const int n=menus;{const g::Guard q;g::model.keep=true;}g::menu_site(S(),cell(20000));step(12);
    expect(menus==n && !closed && g::now==0 && g::men[0].mine.goal==20000 && g::men[1].mine.goal==20440 && g::men[2].mine.goal==20880 && !g::model.keep,"a cell pressed: all as they stand, measured by the first, then the button is off");}
    g::back_site(S());step();expect(closed && sent==V({100,101,102}),"a right click sends them all");
    screen(3);step();ask(g::Pick,2);{const g::Guard q;g::model.keep=true;}g::menu_site(S(),cell(20000));step(12);expect(g::men[0].mine.goal==19120 && g::men[1].mine.goal==19560 && g::men[2].mine.goal==20000,"measured by the chosen one");
    // orders taken away: the portrait is back at 12, an order of an earlier turn becomes 제자리 주둔 (306AF0's values)
    ask(g::Undo,2);expect(!g::men[0].set && !g::men[1].set && !g::men[2].set && !g::men[2].stop && g::place(g::men[2])==-1 && !g::model.rows[0].away && !g::model.rows[2].away,"모두 명령 취소");g::cancel_site(S());step();expect(cancelled,"nothing left to send: the original's 뒤로");
    screen(2);before(0,7000,1);before(1,7100,1);step();expect(g::model.rows[0].away && !g::hands,"an order of an earlier turn stands on the map");ask(g::Undo,0);   // nobody chosen yet
    expect(g::men[0].stop && g::men[1].stop && g::place(g::men[0])==-1 && !g::model.rows[0].away && !g::model.rows[1].away,"taken away: back at 12");
    g::back_site(S());step();expect(closed && sent==V({100,101}) && dword(recs[1],0x38)==0xD && dword(recs[1],0x40)==5440 && dword(recs[0],0x38)==0xD && dword(recs[0],0x3C)==9 && dword(recs[0],0x40)==5000 && dword(recs[0],0x24)==48400,"it is sent: stay where you are");
    screen(2);before(0,7000,1);step();ask(g::Pick,0);ask(g::Undo,0);order(0,9000,1);step(3);g::back_site(S());step();expect(closed && sent==V({100}) && dword(recs[0],0x38)==1,"a new order after it counts");
    screen(2);before(0,7000,1);set(armies[0].data(),0x23,1);step();ask(g::Pick,0);ask(g::Undo,0);expect(!g::men[0].stop && g::model.rows[0].away,"an army that takes no orders keeps its own");
    // an order given before: its portrait on the goal, the way only of the officer that is chosen
    screen(4);before(0,7000,1);before(1,7100,4);before(2,static_cast<int>(word(armies[2].data(),0x2A)),1);step();
    expect(g::marks.size()==2 && g::model.rows[0].away && g::model.rows[1].away && !g::model.rows[2].away && !g::model.rows[3].away,"orders given before: portraits on their last cells");
    expect(g::model.rows[0].command==L"진군" && g::model.rows[1].command==L"공격" && g::model.rows[2].command==L"명령 없음","and their words in the list");
    expect(only(nullptr),"before one is chosen no way and no ring is seen");
    const int was=remade;step(20);expect(remade==was,"standing still nothing is made again");
    ask(g::Pick,1);step();expect(only(recs[1]),"the chosen officer's way alone");ask(g::Pick,0);step();expect(only(recs[0]),"the next one: the last one's rings are gone");
    ask(g::Pick,3);step();expect(only(nullptr),"an officer without an order: no way of another");
    ask(g::Take,0);set(S(),0x628,cell(7200));on_cell=5;ask(g::Drop,0);step(2);expect(only(nullptr),"the old way is not seen while a new cell is asked about");expect(g::men[0].at==7200 && g::model.rows[0].away,"put on a cell: the portrait stays there under the menu");
    shut_menu(S());step(5);expect(g::men[0].at<0 && g::place(g::men[0])==7000,"the menu closed without a word: back on the old goal");
    ask(g::Take,3);set(S(),0x628,cell(7300));ask(g::Drop,3);on_cell=0xFF;step(5);expect(g::model.rows[3].away && g::marks.size()==3,"no order yet: on the cell, not at 12 o'clock");
    shut_menu(S());step(5);expect(!g::model.rows[3].away,"no word: back at 12 o'clock");
    via(3,7300);step(5);expect(g::model.rows[3].away && g::place(g::men[3])==7300,"a relay: it stands on the relay");
    g::back_site(S());step(2);expect(!g::model.rows[3].away,"the relay taken back: 12 o'clock");
    order(3,7400,1);expect(!closed && g::now==2,"then the one officer without an order");
    g::back_site(S());step();expect(closed && sent==V({103}),"only the new order is sent, the old ones go on");clean("nothing is left (orders from before)");
    screen(3);before(0,7000,1);step();expect(only(nullptr),"hidden while the list is up");set(recs[1],0x6C,0);set(recs[2],0x6C,0);step();expect(g::men.empty() && only(recs[0]) && !route_display::quiet,"one army left: the original's own lines again");
    screen(3);step();{const g::Guard k;g::ready.push_back({});}set(recs[2],0x6C,0);step();expect(g::model.rows.size()==2 && g::ready.size()==1,"a change of the list drops no picture");
    // the last order has relays: nothing takes it back while the screen waits
    screen(2);step();order(0,9000,1);via(1,8000);order(1,9100,4);step(5);expect(g::men[1].set && g::men[1].mine.relays==1 && g::men[1].draft.empty() && !closed,"the last order keeps its relay");
    g::back_site(S());step();expect(closed && sent==V({100,101}),"and one right click sends it");clean("nothing is left (last with a relay)");
    screen(2);before(0,7000,1);before(1,7100,1);step();via(0,8000);order(0,9100,1);step(5);expect(g::men[0].set && g::men[0].mine.relays==1 && !g::men[1].set && g::now==0,"all had orders: the changed one stays chosen");
    g::back_site(S());step();expect(closed && sent==V({100}),"only the changed one is sent");
    screen(3);step();via(1,8000);ask(g::Take,1);set(S(),0x628,cell(20000));ask(g::DropAll,1);step(12);expect(g::men[0].set && g::men[1].set && g::men[2].set,"a relay before the drag of all");
    g::back_site(S());step();expect(closed && sent==V({100,101,102}),"all three are sent");
    screen(2);step();order(0,9000,1);set(recs[1],0x38,11);g::decide_site(S());{Line *l=line();l->recs={recs[1]};l->cells={cell(1),cell(3000)};set(l->b,0xB0,1);done.push_back(l->b);sync();}step(5);
    expect(g::men[1].set && !closed,"퇴각 is the last order: the screen waits");g::decide_site(S());step();expect(closed && sent==V({100,101}),"then the original's decision leaves");
    // a portrait let go on the map marches there, without the menu
    screen(3);step();{const int n=menus;ask(g::Take,1);set(S(),0x628,cell(9300));ask(g::Drop,1);expect(aimed==9300 && g::place(g::men[1])==9300 && g::model.rows[1].away,"the portrait stands on the cell at once");step(3);
    expect(menus==n && g::men[1].set && g::men[1].mine.action==1 && g::men[1].mine.goal==9300 && !g::men[1].mine.relays,"let go on ground: 진군 there, no question");expect(g::now==2 && !g::men[2].set,"the next officer, not touched");
    ask(g::Take,1);set(S(),0x628,cell(9400));ask(g::Drop,1);step(3);expect(g::men[1].mine.goal==9400 && menus==n,"dragged again: the new cell");
    order(1,9500,4);step(3);expect(g::men[1].mine.action==4 && g::men[1].mine.goal==9500 && menus==n+1,"pressed: the menu gives this officer another order");
    on_cell=0x1B;owner=&bar[8];set(S(),0x5E0,static_cast<Obj>(&bar[16]));ask(g::Take,0);set(S(),0x628,cell(9600));ask(g::Drop,0);step(2);expect(menus==n+2 && !g::men[0].set && dword(S(),0x4D0),"on an enemy: the menu asks");shut_menu(S());step(5);
    owner=&bar[16];ask(g::Take,0);set(S(),0x628,cell(5880));ask(g::Drop,0);step(3);expect(menus==n+2 && g::men[0].set && g::men[0].mine.goal==5880,"on an army of ours: 진군");
    on_cell=0xFF;blocked=true;ask(g::Take,2);set(S(),0x628,cell(9700));ask(g::Drop,2);step(3);expect(!g::men[2].set && g::model.rows[2].away && menus==n+3,"no way there: the menu asks");blocked=false;shut_menu(S());step(5);expect(!g::model.rows[2].away,"closed: back at 12 o'clock");
    ask(g::Take,2);set(S(),0x628,cell(5880));on_cell=0x1B;ask(g::Drop,2);step(3);expect(!g::men[2].set && menus==n+4,"on its own cell: the menu, no 진군");on_cell=0xFF;shut_menu(S());step(5);
    order(2,9750,1);step(3);expect(g::men[2].set && !g::men[2].mine.relays,"another cell: it goes");}
    {g::let_go=GetTickCount64();g::settle_ms=60000;set(S(),0x628,cell(9800));ask(g::Drop,0);expect(g::asked.size()==1 && g::men[0].mine.goal==5880,"just let go: it waits for the game's own cell");g::settle_ms=0;step(3);expect(g::men[0].mine.goal==9800,"then goes");}
    {const int w=g::screen_w,h=g::screen_h;g::screen_w=1920;g::screen_h=1080;g::held=g::panel::BubbleAt;g::drag=true;g::mouse_x=-1;const bool hidden=g::input_raw(GetDesktopWindow(),WM_MOUSEMOVE,0,MAKELPARAM(400,400));
    expect(g::mouse_x>=0 && !hidden,"a portrait in hand: the game still sees the mouse move");g::held=0;g::drag=false;g::screen_w=w;g::screen_h=h;}
    g::back_site(S());step();expect(closed && sent==V({100,101,102}),"all sent");clean("nothing is left (drag = march)");owner=nullptr;
    // 대열 그대로 진군 (march1227-2): every army has five cells of the one way as relays, also without 자동 길 나누기; an order given alone after it has none
    const auto five=[](int i) {V v;for(unsigned k=0;k<5;++k) {const unsigned c=dword(recs[static_cast<size_t>(i)],0x24+k*4);if(c<48400)v.push_back(c);}return v;};
    for(int again=0;again<3;++again) {
        screen(3);step();if(again==2)via(2,8000);ask(g::Take,1);set(S(),0x628,cell(20000));ask(g::DropAll,1);step(12);if(again==1)order(2,9000,1);
        g::back_site(S());step();const V a=five(0),b=five(1),c=five(2);expect(closed && a.size()==5 && b.size()==5,"in ranks: five relays each");
        bool one=true;for(size_t k=0;k<5 && one;++k)one=a.size()==5 && b.size()==5 && b[k]==a[k]+440;expect(one,"one way, moved to each place");
        if(!again)expect(c.size()==5 && c[0]==b[0]+440,"the third too");else if(again==1)expect(c.empty(),"ordered alone after it: none");else expect(c==V({8000}),"a relay set by hand stays");
    }
    // with 배치판 자동 길 나누기: ten armies one behind the other on one road
    mod_features.board_routes=true;
    const auto relays=[](int i) {V v;for(unsigned k=0;k<5;++k) {const unsigned c=dword(recs[static_cast<size_t>(i)],0x24+k*4);if(c<48400)v.push_back(c);}return v;};
    for(int turn=0;turn<2;++turn) {   // no way on the map at all, then a road with room beside it
        closed_map=turn==0;screen(10);step();for(int i=0;i<10;++i)set<unsigned short>(armies[static_cast<size_t>(i)].data(),0x2A,static_cast<unsigned short>(i==1 || i==9?30000+i*220:5000+i*220));for(int i=0;i<10;++i)set(armies[static_cast<size_t>(i)].data(),0x100,84-i*8);   // the slow ones lead, two stand elsewhere
        const auto goal=[](int i) {return 5000+(40+i)*220;};
        via(0,9001);order(0,goal(0),1);
        ask(g::Take,1);for(Obj q:recs)if(picked(q))set(q,0x38,12);g::decide_site(S());{Line *l=line();l->recs={recs[1]};l->cells={cell(1),cell(goal(1))};done.push_back(l->b);sync();}step();
        for(int i=2;i<9;++i)order(i,goal(i),1);
        via(9,9300);step(3);expect(!closed && g::men[9].draft.size()==1,"the last one has a relay and no order");
        g::back_site(S());step();g::back_site(S());step();
        expect(closed && sent==V({100,101,102,103,104,105,106,107,108}),"every order is sent, the one without an order stays");
        bool kept=true;int filled=0;for(int i=0;i<9;++i) {kept=kept && dword(recs[static_cast<size_t>(i)],0x38)==(i==1?12u:1u);if(i>1)filled+=relays(i).empty()?0:1;}
        expect(kept,"no action is changed");expect(relays(0)==V({9001}),"a relay set by hand stays alone");expect(relays(1).empty(),"퇴각 gets no relay");expect(relays(9).empty(),"no order, no relay");
        expect(turn?filled>0:filled==0,turn?"the free places get a way":"no way found: nothing is written");printf("  routes: %d of 7 got a relay\n",filled);
        clean("nothing is left with the ways too");
    }
}
}
// audit1226-1: an added face the way SAN14F_info.dll reads it: the player's own file, then the one the scenario editor names, then the game's stand-in.
namespace added {
static std::wstring dir;
static bool write(const std::wstring &path,unsigned char colour) {   // a zp1 of one stored part with a 512 x 512 BC1 page of one colour
    std::vector<unsigned char> g(0x24+4+8+12,0);const auto put=[](std::vector<unsigned char> &v,size_t at,unsigned n) {memcpy(&v[at],&n,4);};
    memcpy(g.data(),"GT1G",4);put(g,0xC,0x24);put(g,0x10,1);put(g,0x24,4);g[0x28]=0x10;g[0x29]=6;g[0x2A]=0x99;put(g,0x30,12);
    for(unsigned i=0;i<128*128;++i) {const unsigned char b[8]={0,colour,0,colour};g.insert(g.end(),b,b+8);}
    std::vector<unsigned char> s={0x78,1};unsigned x=1,y=0;for(const unsigned char c:g) {x=(x+c)%65521;y=(y+x)%65521;}
    for(size_t at=0;at<g.size();) {
        const size_t n=(std::min)(g.size()-at,static_cast<size_t>(65535));const unsigned char h[5]={static_cast<unsigned char>(at+n==g.size()),static_cast<unsigned char>(n),static_cast<unsigned char>(n>>8),static_cast<unsigned char>(~n),static_cast<unsigned char>(~n>>8)};
        s.insert(s.end(),h,h+5);s.insert(s.end(),g.begin()+static_cast<std::ptrdiff_t>(at),g.begin()+static_cast<std::ptrdiff_t>(at+n));at+=n;
    }
    for(const unsigned v:{y>>8,y,x>>8,x})s.push_back(static_cast<unsigned char>(v));
    std::vector<unsigned char> z(0x800,0);memcpy(z.data(),"zp1",4);put(z,4,static_cast<unsigned>(g.size()));put(z,12,1);put(z,16,static_cast<unsigned>(s.size()+4));
    z.resize(0x804);put(z,0x800,static_cast<unsigned>(s.size()));z.insert(z.end(),s.begin(),s.end());
    HANDLE f=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,0,nullptr);DWORD n=0;const bool ok=f!=INVALID_HANDLE_VALUE && WriteFile(f,z.data(),static_cast<DWORD>(z.size()),&n,nullptr) && n==z.size();if(f!=INVALID_HANDLE_VALUE)CloseHandle(f);return ok;
}
static void run() {
    using namespace faces_read;
    expect(shared_path==&host_links::shared_face && stand_in==OwnMissing && extra,"the board asks the editor's file and the stand-in");   // want_faces ran in the steps above
    wchar_t at[MAX_PATH];GetTempPathW(MAX_PATH,at);dir=std::wstring(at)+L"san14_own_"+std::to_wstring(GetCurrentProcessId())+L"_";
    const std::wstring was=own_folder;own_folder=dir;std::vector<unsigned char> px;const size_t whole=face_files::kPixelBytes+static_cast<size_t>(group_board::panel::kStripW)*group_board::panel::kStripH*4;
    shared_path=[](unsigned face) {return face==7012 || face==7013?dir+L"scenario":std::wstring();};
    expect(write(own_path(12),0x10) && write(dir+L"scenario",0x80),"the made up files");
    expect(decode(7012,px) && px.size()==whole && px[0]>0 && px[0]<100,"the player's own file first: a round and a long picture");
    expect(decode(7013,px) && px.size()==whole && px[0]>100,"a face that came with a scenario: a round and a long picture");
    const unsigned keep=stand_in;stand_in=0;expect(!decode(7014,px),"nowhere: none");stand_in=keep;
    DeleteFileW(own_path(12).c_str());DeleteFileW((dir+L"scenario").c_str());own_folder=was;shared_path=&host_links::shared_face;
}
}
int main(int argc,char **argv) {
    if(argc!=2)return 2;
    setvbuf(stdout,nullptr,_IONBF,0);
    AddVectoredExceptionHandler(1,[](EXCEPTION_POINTERS *e)->LONG {const auto a=reinterpret_cast<uintptr_t>(e->ExceptionRecord->ExceptionAddress),b=reinterpret_cast<uintptr_t>(image);if(e->ExceptionRecord->ExceptionCode==0xC0000005)printf("FAIL fault at image+%llX, step after check %d (%s)\n",static_cast<unsigned long long>(a-b),checks,last);printf("  touching image+%llX kind %llu, exe+%llX\n",static_cast<unsigned long long>(e->ExceptionRecord->ExceptionInformation[1]-b),static_cast<unsigned long long>(e->ExceptionRecord->ExceptionInformation[0]),static_cast<unsigned long long>(a-reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))));return EXCEPTION_CONTINUE_SEARCH;});
    image=map_exe(argv[1]);if(!image) {fprintf(stderr,"cannot map %s\n",argv[1]);return 2;}
    ga::load_build(ga::state(),0);
    calls("group_board installs",group_board::sites,group_board::links,&group_board::install);
    mock::run();
    added::run();
    printf("group board hooks: %d checks, %d failed\n",checks,failures);
    return failures?1:0;
}
