// [officer_ui] group_board, board_routes (groupmove1224, user 2026-12-24 「원작의 부대를 일일히 컨트롤한다는 느낌을 살리되 편의성을 살리고싶은거야」): 여러 부대 이동 클릭 줄이기.
// Two or more armies picked in the field (the original's Shift + drag, Ctrl + click): their list grows on the left and their round portraits stand at 12
// o'clock. A portrait dragged onto a cell opens the original's command menu there; 중계 keeps the officer open for the next drag, any other word is the
// officer's order. An order an army already has shows the same way: its portrait on the last cell. Nothing reaches the armies before the screen is left. Player's own armies only (the screen offers no others).
// Original (1a4a447d), CStrategyUnitTargetState (vtable 145A298), +0x538 == 3 = armies in the field: records +0x540..548 (+0x6C = picked), real armies
//   *(+0x590) in the same order, lines being made +0x578..580, finished lines +0x560..568, +0x628 the cell under the mouse, +0x4D0 the command menu.
//   7E9900 writes a command into the picked records and then decides at once (7EA109 -> 7EE690); 7CD470 = 7DB0C0 (lines -> records), 7F7380 (picked
//   records -> armies), 7F71E0, close; 7C76F0 = close and drop everything.
// Mod: until a portrait is taken (hands == false) the screen is wholly the original's and the list only mirrors what is picked. From then on one
//   officer at a time is the original's selection, so its menu, relay numbers, line and 「N일」 are the original's, and seven calls are ours because
//   each would decide, drop or replace the whole selection: 7E5B22, 7EA109, 7E577B, 7E1D64, 7E1D06, 7EE991, 7EEB13. Every way out keeps the
//   orders already given (leave()). docs/GROUP_BOARD.md.
// Threads: hooks and the map tick on the UI thread, painting on a pool thread, drawing on the Present thread, clicks on the window's thread.
#include "host_links.h"   // editor.forms (ships1226-24)
#include <d3d11.h>
#include <cmath>
#include <memory>
#include "encircle_outline.h"
#include "encircle_ps.h"
#include "group_board_panel.h"
#include "group_board_route.h"
static std::wstring game_folder() {
    wchar_t path[MAX_PATH]{};if(!GetModuleFileNameW(self_module,path,MAX_PATH))return L"";
    wchar_t *slash=wcsrchr(path,L'\\');if(slash)*slash=0;
    return path;
}
#include "face_reader.inl"
namespace group_board {
namespace panel=group_board_panel;
static constexpr int kCells=48400,kNoCell=0xBD10;
struct Order {int action=0,goal=-1,relays=0,days=-1;unsigned facility=0;};
// stop: the order it had is taken away, it stays where it is. mine: given here (when `set`), had: what the army was doing before. at: the cell its portrait was put on, until a word of the menu is chosen. want: the cell a drag of all gave it
struct Man {unsigned id=0,face=0;std::wstring name;bool set=false,stop=false;Order mine,had;int mark=1,want=-1,at=-1;std::vector<int> draft;bool ranks=false;};   // ranks: its order is the one of 「대열 그대로 진군」
struct Head {float pos[3];int row,stack;};
struct Spot {int row;float x,y,size;};                               // pixels: a portrait drawn on the map
struct Done {int kind;unsigned id;std::wstring key;panel::Picture picture;};
struct Command {int action,kind,id,pad;Obj cell;int facility,second;unsigned long long rest;};
static_assert(sizeof(Command)==0x28,"the original copies 0x28 bytes");
enum Ask {Take=1,Drop,DropAll,Pick,Back,Form,Undo};static int form_cell=-1,lead,form_from=-1,form_to=-1;
// ---- UI thread
static Obj board;static std::vector<Man> men;static int now=-1,calm;static unsigned long long lines_seen;static unsigned line_ticks,line_makes;   // calm: ticks without a menu
static bool hands,written,resting,want_exit,boxing,veiled;
// ---- under state_lock
static SRWLOCK state_lock=SRWLOCK_INIT;
static panel::Model model;static panel::Faces faces;static std::vector<Head> marks;static std::vector<Spot> spots;
static std::vector<std::pair<int,int>> asked;     // Ask, row
static unsigned paint_version=1,session=1;static int screen_w,screen_h,held,hold_mode,mouse_x,mouse_y,press_x,press_y;static bool drag,drag_all;static int clicked;static unsigned long long clicked_at;static HWND window;static unsigned long long let_go,settle_ms=50;
static bool locked,menu_up;                       // the original's facility list is open: ours is neither drawn nor pressed; its command menu is up: the map's portraits step back
static std::vector<Done> ready;
// ----
static volatile LONG painting,broken,active;static volatile LONG64 tick_seen;
static BuildRetry draw_retry{"group_board.device"};
struct Guard {Guard() {AcquireSRWLockExclusive(&state_lock);}~Guard() {ReleaseSRWLockExclusive(&state_lock);}
              Guard(const Guard &)=delete;Guard &operator=(const Guard &)=delete;};
static bool usable() {return !InterlockedCompareExchange(&broken,0,0) && !draw_retry.waiting();}
static bool on() {return mod_features.group_board && usable();}
static bool showing() {
    return InterlockedCompareExchange(&active,0,0) && on() && GetTickCount64()-static_cast<ULONGLONG>(InterlockedCompareExchange64(&tick_seen,0,0))<=250;
}
static void fail(unsigned where) {if(!InterlockedExchange(&broken,1)) {fail_note::add("group_board.off","where=%u",where);log_event("group_board_broken",where,0,0);}}
// ---------------------------------------------------------------- the original's screen
static unsigned count(Obj s,unsigned at) {Obj a=pointer(s,at),b=pointer(s,at+8);return a && b>a?static_cast<unsigned>((b-a)>>3):0u;}
static Obj item(Obj s,unsigned at,unsigned i) {return pointer(pointer(s,at),i*8);}
static Obj cell_of(int n) {return n>=0 && n<kCells?table(0xE270,static_cast<unsigned>(n),48399):nullptr;}
static int number(Obj cell) {return cell?fn<int(__fastcall *)(Obj)>(GA(GA_22F830))(cell):-1;}
static void call(unsigned rva,Obj s) {fn<void(__fastcall *)(Obj)>(rva)(s);}
static int *flag(Obj record) {return reinterpret_cast<int *>(record+0x6C);}
static int find(Obj s,unsigned officer) {
    for(unsigned i=0,n=count(s,0x540);i<n;++i) {Obj r=item(s,0x540,i);if(!dword(r,0) && dword(r,4)==officer)return static_cast<int>(i);}
    return -1;
}
static Obj record(const Man &m) {const int i=find(board,m.id);return i<0?nullptr:item(board,0x540,static_cast<unsigned>(i));}
static bool carries(Obj line,Obj r) {for(unsigned i=0,n=count(line,0x30);i<n;++i)if(item(line,0x30,i)==r)return true;return false;}
static Obj finished(Obj r) {for(unsigned i=0,n=count(board,0x560);i<n;++i) {Obj l=item(board,0x560,i);if(carries(l,r))return l;}return nullptr;}
static Obj open_line() {return count(board,0x578)?item(board,0x578,0):nullptr;}
static Obj top_state(Obj want,bool &inside) {
    inside=false;Obj m=fn<Obj(__fastcall *)()>(GA(GA_11040))();if(!m)return nullptr;
    const auto n=*reinterpret_cast<const unsigned long long *>(m+0x10);Obj list=pointer(m,0x20);if(!list || !n || n>256)return nullptr;
    for(unsigned i=0;i<n;++i)if(pointer(list,i*8)==want)inside=true;
    return pointer(list,static_cast<unsigned>((n-1)*8));
}
// The original's facility list (7E25C0: 건설 at the lower left, or in the command menu) is open: 7E1990 and 7E4190 leave the map alone by the same two reads.
static bool list_open() {Obj list=pointer(board,0x4D8);return list && fn<int(__fastcall *)(Obj)>(GA(GA_870ED0))(list);}
static bool ordered(Obj r) {return number(item(finished(r),0,count(finished(r),0)-1))>=0;}
static const Order *order(const Man &m) {return m.set?&m.mine:m.draft.empty() && m.had.action?&m.had:nullptr;}
static int place(const Man &m) {const Order *o=order(m);return m.at>=0?m.at:o?o->goal:m.draft.empty()?-1:m.draft.back();}   // where the portrait stands; -1 = at 12
// Only the chosen officer's way is seen (「다른부대 이동경로는 띄우지마」, 「그부대만 보이게」), and none before one is chosen. The rings at the relays and goals are
// not part of a line: 12CA0 draws one list for the whole screen, and a line that is only hidden (7E7EE0, or 7FE480 at another selection) leaves its
// rings there. 7E5B60 empties that list and makes the lines that are seen again, so it follows every change of what is seen.
static bool show_line(Obj l,bool want) {if((dword(l,0xB0)!=0)==want)return false;fn<void(__fastcall *)(Obj,int)>(GA(GA_7E7EE0))(l,want?1:0);return true;}
static bool dragging() {const Guard g;return held>=panel::RowAt && drag;}
static void veil(bool again) {
    const Man *m=hands && now>=0 && now<static_cast<int>(men.size())?&men[static_cast<size_t>(now)]:nullptr;Obj r=m?record(*m):nullptr;const bool way=r && order(*m) && m->at<0;   // at: put on another cell, the new way is the one to see
    unsigned long long sum=1469598103934665603ull;const auto add=[&](unsigned long long v) {sum=(sum^v)*1099511628211ull;};
    for(unsigned i=0,n=count(board,0x560);i<n;++i) {Obj l=item(board,0x560,i);const bool want=way && carries(l,r);again|=show_line(l,want);if(want)add(reinterpret_cast<unsigned long long>(l));}
    if(hands)if(Obj l=open_line()) {const bool want=!way || dword(l,0x50) || dragging();again|=show_line(l,want);add(want?2:1);}
    ++line_ticks;if(again || !veiled || sum!=lines_seen) {++line_makes;call(GA(GA_7E5B60),board);}
    veiled=true;lines_seen=sum;
}
static void unveil() {if(veiled) {veiled=false;call(GA(GA_7FE480),board);call(GA(GA_7E5B60),board);}}   // the lines of what is picked, as the original shows them
static void refresh_selection() {for(const unsigned f:{GA(GA_7F6570),GA(GA_7FC0A0),GA(GA_7CB280),GA(GA_7E5010),GA(GA_7FD340),GA(GA_7FE480),GA(GA_7FC510)})call(f,board);}
static void relay(Obj line,Obj cell) {   // as 7E5971..: the line, the number on the cell, a fresh number for the next
    fn<void(__fastcall *)(Obj,Obj,int)>(GA(GA_7E8670))(line,cell,0);   // the way to this cell first, as 7CE290 does before 7C6910
    const int have=static_cast<int>(dword(line,0x50));if(have>=5)return;
    fn<int(__fastcall *)(Obj,Obj,int)>(GA(GA_7C6910))(line,cell,have);
    if(const unsigned n=count(board,0x500))fn<void(__fastcall *)(Obj,Obj)>(GA(GA_18CE00))(item(board,0x500,n-1),cell);
    *reinterpret_cast<int *>(board+0x640)=-1;
    fn<void(__fastcall *)(Obj,Obj)>(GA(GA_7C6AA0))(board+0x500,cell);
}
static std::vector<int> relays_of(Obj line) {
    std::vector<int> v;for(int i=0,n=line?static_cast<int>(dword(line,0x50)):0;i<n && i<5;++i)v.push_back(number(pointer(pointer(line,0),8+static_cast<unsigned>(i)*8)));
    return v;
}
static void select(int i) {
    if(i<0 || i>=static_cast<int>(men.size()))return;
    Man &m=men[static_cast<size_t>(i)];Obj r=record(m);if(!r)return;
    now=i;
    for(unsigned k=0,n=count(board,0x540);k<n;++k) {Obj q=item(board,0x540,k);*flag(q)=q==r?1:0;}
    refresh_selection();
    if(Obj line=open_line())for(const int c:m.draft)if(Obj cell=cell_of(c))relay(line,cell);
    veil(true);
    const Guard g;model.current=i;
    if(i<model.scroll)model.scroll=i;else if(i>=model.scroll+panel::kRows)model.scroll=i-panel::kRows+1;
    ++paint_version;
}
static bool alone() {   // the selection is the chosen officer and nothing else
    if(now<0 || now>=static_cast<int>(men.size()))return false;
    Obj r=record(men[static_cast<size_t>(now)]);if(!r)return false;
    for(unsigned k=0,n=count(board,0x540);k<n;++k) {Obj q=item(board,0x540,k);if((*flag(q)!=0)!=(q==r))return false;}
    return count(board,0x578)==1;
}
static void say(const wchar_t *s) {const Guard g;if(model.note!=s) {model.note=s;++paint_version;}}
static Obj army_of(const Man &m) {
    const int i=find(board,m.id);Obj armies=pointer(pointer(board,0x590),0);if(i<0 || !armies)return nullptr;
    Obj a=pointer(armies,static_cast<unsigned>(i)*8);return valid(a)?a:nullptr;
}
static void publish() {   // the rows and the portraits on the map, as of now
    std::vector<panel::Row> v;std::vector<Head> on;std::vector<std::pair<int,int>> used;
    for(size_t i=0;i<men.size();++i) {
        Man &m=men[i];const Order *o=order(m);const int c=place(m);
        if(Obj a=army_of(m))m.mark=panel::mark_picture(static_cast<int>(host_links::form_look(a,fn<unsigned(__fastcall *)(Obj)>(GA(GA_22CB80))(a))));   // what the army's flag shows (1AC320)
        std::wstring f;if(o && o->action==8 && o->facility && o->facility<31)if(Obj d=table(0x73958,o->facility,30)) {wchar_t t[6]={};memcpy(t,d+0x10,10);f=t;}
        panel::Row r;r.id=m.id;r.name=m.name;r.command=panel::row_word(o!=nullptr,o?o->action:0,f,o?o->relays:static_cast<int>(m.draft.size()));r.face=m.face;r.mark=m.mark;r.days=o?o->days:-1;r.set=o!=nullptr;
        Head h{{},static_cast<int>(i),0};
        if(c>=0 && route_display::cell_world(static_cast<unsigned>(c),h.pos)) {
            for(auto &u:used)if(u.first==c)h.stack=++u.second;
            if(!h.stack)used.push_back({c,0});
            on.push_back(h);r.away=true;
        }
        v.push_back(std::move(r));
    }
    const Guard g;marks=std::move(on);bool same=v.size()==model.rows.size();
    for(size_t i=0;same && i<v.size();++i) {const panel::Row &a=v[i],&b=model.rows[i];same=a.id==b.id && a.command==b.command && a.name==b.name && a.set==b.set && a.days==b.days && a.mark==b.mark && a.away==b.away;}
    const int current=hands?now:-1;if(same && model.current==current)return;
    model.rows=std::move(v);model.current=current;model.scroll=(std::min)(model.scroll,panel::max_scroll(model));++paint_version;
}
struct Grid {float x0=0,dx=0,z0=0,dz=0;bool even_down=true,ok=false;};
static const Grid &grid() {   // as encircle::grid
    static Grid g;if(g.ok)return g;
    float a[3],b[3],d[3];if(!route_display::cell_world(0,a) || !route_display::cell_world(1,b) || !route_display::cell_world(encircle_outline::kSide,d))return g;
    g.x0=a[0];g.dx=b[0]-a[0];g.dz=d[2]-a[2];const float half=g.dz!=0?(a[2]-b[2])/g.dz:0;
    g.even_down=half>0;g.z0=g.even_down?b[2]:a[2];g.ok=g.dx!=0 && std::fabs(std::fabs(half)-0.5f)<0.01f;return g;
}
static void close_board() {
    size_t set=0;for(const Man &m:men)set+=hands && m.set?1u:0u;
    if(hands)log_event("group_board_close",static_cast<unsigned>(men.size()),static_cast<unsigned>(set),0);
    if(set)log_event("group_board_lost",static_cast<unsigned>(set),0,0);   // orders were given and the screen went another way: leave() empties `men` first
    if(line_ticks)log_event("group_board_lines",line_makes,line_ticks,0);   // made again only when what is seen changes
    line_ticks=line_makes=0;board=nullptr;men.clear();now=-1;hands=written=resting=want_exit=boxing=veiled=false;calm=0;InterlockedExchange(&active,0);route_display::quiet=false;
    const Guard g;for(auto f=faces.begin();f!=faces.end();)if(!f->second || faces_read::own_face(f->first))f=faces.erase(f);else ++f;   // another scenario may give the number another picture
    model=panel::Model{};marks.clear();spots.clear();ready.clear();asked.clear();held=0;drag=false;locked=menu_up=false;++session;++paint_version;
}
static void want_faces() {
    faces_read::extra=[](const std::vector<std::uint8_t> &g,unsigned page,std::vector<std::uint8_t> &px) {
        std::vector<std::uint8_t> s;if(panel::strip_from_g1t(g.data(),g.size(),page,s))px.insert(px.end(),s.begin(),s.end());
    };
    faces_read::shared_path=&host_links::shared_face;faces_read::stand_in=faces_read::OwnMissing;   // audit1226-1: the faces a scenario brought lie in files only the editor knows
    faces_read::start();
    {
        const Guard g;AcquireSRWLockExclusive(&faces_read::guard);
        for(const Man &m:men)if(m.face && !faces.count(m.face)) {faces[m.face]=nullptr;faces_read::wanted.push_back(m.face);}
        ReleaseSRWLockExclusive(&faces_read::guard);
    }
    if(faces_read::wake)SetEvent(faces_read::wake);
}
static int days_of(const Man &m,Obj line) {   // the walk of 「N일」 (move_days_core.inl) along the finished line
    Obj army=army_of(m);std::vector<unsigned> cells;if(!army)return -1;
    Obj p=pointer(line,0x18),end=pointer(line,0x20);
    for(;p && end && p<end && cells.size()<2048;p+=16) {
        const int n=static_cast<int>(dword(p,8));Obj q=pointer(p,0);if(!q || n<1 || n>2048)return -1;
        for(int i=cells.empty()?0:1;i<n;++i)cells.push_back(dword(q,static_cast<unsigned>(i)*4));
    }
    if(cells.size()<2)return -1;
    alignas(16) unsigned char copy[0x400];move_days::State st;move_days::Fail f;move_days::begin(copy,army,cells.back(),st);
    const bool ok=move_days::walk(copy,cells.data(),cells.size(),st,nullptr,f);move_days::end(copy);return ok?move_days::days_of(st.ticks):-1;
}
static Order read_order(const Man &m,Obj r,Obj line) {   // a record and its finished line: 7E9900 has written them, or 7DB3E0 and 7D3680 out of the army's own order
    Order o;o.action=static_cast<int>(dword(r,0x38));o.facility=dword(r,0x60);o.relays=static_cast<int>(dword(line,0x50));o.goal=number(item(line,0,count(line,0)-1));o.days=days_of(m,line);return o;
}
static Order order_before(const Man &m) {   // none when it stands where it is going
    Obj r=record(m),line=r?finished(r):nullptr,a=army_of(m);if(!line || !a || !dword(r,0x38) || count(line,0)<2 || !ordered(r))return {};
    const Order o=read_order(m,r,line);return o.goal<kCells && o.goal!=static_cast<int>(word(a,0x2A))?o:Order{};
}
// The armies picked on the original's screen become the list: those already in it keep their place and orders, the new ones go to the end.
static void regroup(const std::vector<unsigned> &ids) {
    std::vector<Man> v;const unsigned was=now>=0 && now<static_cast<int>(men.size())?men[static_cast<size_t>(now)].id:0u;
    for(Man &m:men)if(std::find(ids.begin(),ids.end(),m.id)!=ids.end())v.push_back(std::move(m));
    for(const unsigned id:ids) {
        if(v.size()>=panel::kMaxMen || std::any_of(v.begin(),v.end(),[&](const Man &m) {return m.id==id;}))continue;
        Man m;m.id=id;Obj p=id<6000?table(0x158,id,6000):nullptr;if(!valid(p))continue;
        m.face=word(p,0xA6);if(const wchar_t *t=fn<const wchar_t *(__fastcall *)(Obj)>(GA(GA_230950))(p))m.name=t;
        m.had=order_before(m);v.push_back(std::move(m));
    }
    men=std::move(v);now=-1;for(size_t i=0;i<men.size();++i)if(men[i].id==was)now=static_cast<int>(i);
    {const Guard g;held=0;drag=false;asked.clear();}   // the old list stays on the screen until publish() has the new one
    want_faces();publish();
}
static bool picked(Obj state,std::vector<unsigned> &ids) {   // false: a unit without its own officer is among them, the original way
    for(unsigned i=0,n=count(state,0x540);i<n;++i) {Obj r=item(state,0x540,i);if(!*flag(r))continue;if(dword(r,0))return false;ids.push_back(dword(r,4));}
    return true;
}
static void take_faces() {
    std::vector<std::pair<unsigned,std::vector<std::uint8_t>>> got;
    AcquireSRWLockExclusive(&faces_read::guard);got.swap(faces_read::done);ReleaseSRWLockExclusive(&faces_read::guard);
    if(got.empty())return;
    const Guard g;
    for(auto &p:got) {
        if(p.second.size()<face_files::kPixelBytes)continue;
        const auto f=std::make_shared<panel::Face>();const auto cut=p.second.begin()+static_cast<std::ptrdiff_t>(face_files::kPixelBytes);
        f->head.assign(p.second.begin(),cut);
        if(p.second.size()==face_files::kPixelBytes+static_cast<size_t>(panel::kStripW)*panel::kStripH*4)f->strip.assign(cut,p.second.end());
        faces[p.first]=f;
    }
    ++paint_version;
}
// ---------------------------------------------------------------- the command decision
static unsigned army_on(Obj cell) {const int a=fn<int(__fastcall *)(Obj)>(GA(GA_232F60))(cell);return a>0 && a<=500?static_cast<unsigned>(a):0u;}
#ifndef GROUP_BOARD_PLAN_MS
#define GROUP_BOARD_PLAN_MS 150   // the check gives it a minute: on a busy computer it found no way in time
#endif
static void plan_routes() {   // the records hold 7DB0C0's relays; free places get the plan's
    std::vector<group_board_route::Man> v,w;std::vector<Obj> own,rank;std::vector<bool> mine(501,false),stands(static_cast<size_t>(kCells),false);   // v: a way for each; w: those that go in ranks
    Obj armies=pointer(pointer(board,0x590),0);if(!armies || !grid().ok)return;
    for(const Man &m:men)if(m.set && m.mine.action!=11 && m.mine.action!=12) {   // 퇴각 goes the original's way
        const int i=find(board,m.id);if(i<0 || m.mine.goal<0)continue;
        Obj r=item(board,0x540,static_cast<unsigned>(i)),army=pointer(armies,static_cast<unsigned>(i)*8);if(!valid(army))continue;
        group_board_route::Man o;o.start=word(army,0x2A);o.goal=m.mine.goal;o.have=word(army,0x14);o.before=m.mine.action>3;if(o.start>=kCells)continue;
        for(int k=0;k<5;++k) {const int c=static_cast<int>(dword(r,0x24+static_cast<unsigned>(k)*4));if(c>=0 && c<kCells)o.hand.push_back(c);}
        alignas(16) unsigned char copy[0x400];move_days::State st;move_days::begin(copy,army,static_cast<unsigned>(m.mine.goal),st);
        o.points=fn<int(__fastcall *)(Obj)>(GA(GA_26AB00))(copy);move_days::end(copy);
        if(Obj c=cell_of(o.start))mine[army_on(c)]=true;
        if(m.ranks) {w.push_back(std::move(o));rank.push_back(r);continue;}
        stands[static_cast<size_t>(o.goal)]=true;   // one that has arrived stands there
        if(mod_features.board_routes) {v.push_back(std::move(o));own.push_back(r);}
    }
    if(v.size()<2 && w.size()<2)return;
    const bool even=grid().even_down;std::vector<int> cost(static_cast<size_t>(kCells),-1);const unsigned player=player_force();
    for(unsigned a=1;a<=500;++a) {   // a way never goes over or beside another army that could hold it up
        if(mine[a])continue;
        Obj army=table(0x7E838,a,500);if(!valid(army))continue;
        const int c=word(army,0x2A);if(c>=kCells)continue;
        cost[static_cast<size_t>(c)]=0;
        if(army_force(army)!=player)for(int k=0;k<6;++k) {const int q=encircle_outline::across(c,k,even);if(q>=0)cost[static_cast<size_t>(q)]=0;}
    }
    group_board_route::Map map;map.cells=kCells;map.next=[even](int c,int k) {return encircle_outline::across(c,k,even);};
    map.cost=[&cost](int c) {
        int &w=cost[static_cast<size_t>(c)];
        if(w<0) {
            Obj o=cell_of(c);w=0;
            if(o && fn<int(__fastcall *)(Obj)>(GA(GA_2C61A0))(o)) {const int q=fn<int(__fastcall *)(Obj)>(GA(GA_BF1B0))(fn<Obj(__fastcall *)(Obj)>(GA(GA_233310))(o));w=q>0 && q<=1000?q:0;}
        }
        return w;
    };
    const auto put=[](Obj r,const std::vector<int> &c) {for(size_t k=0;k<5;++k)*reinterpret_cast<int *>(r+0x24+k*4)=k<c.size()?c[k]:kNoCell;};
    if(w.size()>1) {
        const auto ways=group_board_route::march(w,map,form_from,form_to,even,stands);unsigned done=0,cells=0;
        for(size_t i=0;i<w.size();++i)if(!ways[i].empty()) {put(rank[i],ways[i]);++done;cells+=static_cast<unsigned>(ways[i].size());}
        log_event("group_board_ranks",static_cast<unsigned>(w.size()),done,cells);(void)done;(void)cells;
    }
    if(v.size()<2)return;
    LARGE_INTEGER f,t0;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&t0);
    const auto spent=[&] {LARGE_INTEGER t;QueryPerformanceCounter(&t);return (t.QuadPart-t0.QuadPart)*1000/f.QuadPart;};
    const group_board_route::Plan p=group_board_route::plan(v,map,[&] {return spent()>GROUP_BOARD_PLAN_MS;});
    for(size_t i=0;i<v.size();++i)if(v[i].hand.empty() && !p.relays[i].empty())put(own[i],p.relays[i]);
    log_event("group_board_routes",static_cast<unsigned>(p.ways)|static_cast<unsigned>(p.swaps)<<16,static_cast<unsigned>(p.sum_before),static_cast<unsigned>(p.sum_after));
    const unsigned ms=static_cast<unsigned>(spent());log_event("group_board_routes_last",static_cast<unsigned>(p.last_before),static_cast<unsigned>(p.last_after),ms);(void)ms;
}
// An order taken away: what 306AF0 (제자리 주둔) writes into an army - action 0xD, goal = its own cell, no relays - goes into the record, as 7C5670 does for 퇴각;
// 7F7380 then writes it and clears the way.
static void halt(const Man &m) {
    Obj r=record(m),a=army_of(m);if(!r || !a || dword(r,0))return;
    const auto put=[r](unsigned at,int v) {*reinterpret_cast<int *>(r+at)=v;};
    for(unsigned k=0;k<5;++k)put(0x24+k*4,kNoCell);
    put(0x38,0xD);put(0x3C,9);put(0x40,word(a,0x2A));put(0x58,kNoCell);put(0x60,0);
}
// The one way out once an order is given: the officers with an order go through the original's own steps (7CD470), the others keep what they were doing.
static void leave() {
    size_t set=0,stops=0;for(const Man &m:men) {set+=m.set?1u:0u;stops+=m.stop && !m.set?1u:0u;}
    if(pointer(board,0x4D0))call(GA(GA_7CB280),board);
    for(unsigned k=0,n=count(board,0x540);k<n;++k)*flag(item(board,0x540,k))=0;
    for(const Man &m:men)if(m.set || m.stop)if(Obj r=record(m))*flag(r)=1;
    call(GA(GA_7DB0C0),board);
    for(const Man &m:men)if(m.stop && !m.set)halt(m);
    plan_routes();
    call(GA(GA_7F7380),board);call(GA(GA_7F71E0),board);
    if(stops)log_event("group_board_stops",static_cast<unsigned>(stops),0,0);
    log_event("group_board_decide",static_cast<unsigned>(set),static_cast<unsigned>(men.size()),mod_features.board_routes?1u:0u);
    *reinterpret_cast<int *>(board+8)=0x7ffffffd;call(GA(GA_7CD820),board);   // the rest of 7CD470
    men.clear();close_board();
}
static int free_cell(int from) {   // the nearest cell that no one stands on or goes to
    std::vector<int> ring(1,from);std::vector<bool> seen(static_cast<size_t>(kCells),false);if(from<0 || from>=kCells || !grid().ok)return -1;
    seen[static_cast<size_t>(from)]=true;
    for(size_t i=0;i<ring.size() && i<600;++i) {
        const int c=ring[i];Obj o=cell_of(c);const bool stand=o && fn<int(__fastcall *)(Obj)>(GA(GA_2C61A0))(o);
        const unsigned on_it=o?army_on(o):0u;bool taken=on_it!=0;
        for(const Man &m:men) {if(on_it)if(Obj a=army_of(m))if(a==table(0x7E838,on_it,500))taken=false;}   // one of ours leaves it
        for(const Man &m:men)taken|=m.want<0?order(m) && order(m)->goal==c:c!=from && m.want==c;   // nor one that another of the group is to have
        if(stand && !taken)return c;
        for(int k=0;k<6;++k) {const int q=encircle_outline::across(c,k,grid().even_down);if(q>=0 && !seen[static_cast<size_t>(q)]) {seen[static_cast<size_t>(q)]=true;ring.push_back(q);}}
    }
    return -1;
}
static Obj goal_cell(Obj cell) {   // 7E5620's first steps: a building stands for its own cell; a cell without ground is no goal
    if(!cell || !fn<int(__fastcall *)(Obj)>(GA(GA_331780))(cell))return nullptr;
    Obj b=fn<Obj(__fastcall *)(Obj)>(GA(GA_2315A0))(cell);
    if(b && fn<int(__fastcall *)(Obj)>(GA(GA_331780))(b))cell=cell_of(word(b,0x10)<kNoCell?word(b,0x10):0);
    Obj g=cell?fn<Obj(__fastcall *)(Obj)>(GA(GA_233310))(cell):nullptr;return g && word(g,0x2A)?cell:nullptr;
}
static Obj mouse_cell() {   // null over the original's own buttons and windows
    if(fn<Obj(__fastcall *)(Obj)>(GA(GA_86D760))(fn<Obj(__fastcall *)()>(GA(GA_10F20))()) || dword(board,0x5D8))return nullptr;
    return goal_cell(pointer(board,0x628));
}
static void aim(Obj line,Obj cell) {fn<void(__fastcall *)(Obj,Obj,int)>(GA(GA_7E8670))(line,cell,0);}   // the way to this cell, as 7E1990 and 7CE290 make it for the cell under the mouse; the one it has may be the last cell's
static bool open_way(Obj line) {for(Obj p=pointer(line,0x18),end=pointer(line,0x20);p && p<end;p+=16)if(static_cast<int>(dword(p,8))<1)return false;return true;}   // none of its parts is without a way
static bool plain(Obj cell) {   // nothing on the cell but ground or an army of ours, where 7C8050 offers 진군: no question is needed
    const int kind=fn<int(__fastcall *)(Obj,Obj)>(GA(GA_7CEBF0))(board,cell);if(kind!=0x1B)return kind==0xFF;
    Obj a=table(0x7E838,army_on(cell),500);return a && fn<Obj(__fastcall *)(Obj)>(GA(GA_22E2A0))(a)==pointer(board,0x5E0);
}
static void march(Obj cell) {   // 7EBE90's word 1: what 진군 of the menu writes
    Command c={1,9,number(cell),0,cell,0,kNoCell,0};fn<void(__fastcall *)(Obj,Command *)>(GA(GA_7E9900))(board,&c);
}
static bool nobody() {return now<0 || now>=static_cast<int>(men.size());}   // audit1226-7: the chosen officer's record was gone, nobody is in hand
static void drop() {   // a portrait let go on the map marches there at once (「바로 진군 명령을 드래그한 헥스로」); on an enemy or a building the original's menu asks
    if(nobody())return;
    Obj cell=mouse_cell(),line=alone()?open_line():nullptr;if(!cell || !line) {
        say(L"지도의 칸에 놓으세요");
#ifndef NO_RUNTIME_LOG
        Obj c=pointer(board,0x628);const unsigned at=c?static_cast<unsigned>(number(c)):0u,why=(cell?0u:1u)|(alone()?0u:2u)|(open_line()?0u:4u)|(dword(board,0x5D8)?8u:0u);
        log_event("group_board_drop_lost",men[static_cast<size_t>(now)].id,at,why);
#endif
        return;
    }
    if(pointer(board,0x4D0))call(GA(GA_7CB280),board);
    aim(line,cell);Man &m=men[static_cast<size_t>(now)];int did=0;
    Obj army=army_of(m);
    if(army && word(army,0x2A)!=number(cell) && plain(cell) && open_way(line)) {   // its own cell has no 진군 (7C8050), a cell without a way is asked about
        m.at=number(cell);calm=0;did=2;march(cell);
    } else {
        fn<void(__fastcall *)(Obj,Obj)>(GA(GA_7C8050))(board,cell);
        if(pointer(board,0x4D0)) {fn<void(__fastcall *)(Obj,Obj)>(GA(GA_7CE430))(board,cell);m.at=number(cell);calm=0;did=1;}
    }
    log_event("group_board_drop",m.id,static_cast<unsigned>(number(cell)),static_cast<unsigned>(did));(void)did;
}
static void form(Obj cell) {   // 「지금 대열 그대로 진군」: the chosen officer goes to this cell, every other one as far and the same way from where it stands
    if(nobody())return;
    Obj army=army_of(men[static_cast<size_t>(now)]);if(!cell || !army || !grid().ok) {say(L"지도의 칸에 놓으세요");return;}
    const int from=word(army,0x2A),to=number(cell);unsigned n=0;
    form_from=from;form_to=to;for(Man &m:men)m.ranks=false;
    for(Man &m:men)if(Obj a=army_of(m)) {m.want=group_board_route::carried(word(a,0x2A),from,to,grid().even_down);if(m.want<0)m.want=to;m.at=m.want;++n;}
    calm=0;lead=now;resting=n!=0;{const Guard g;model.keep=false;++paint_version;}log_event("group_board_drop_all",n,static_cast<unsigned>(from),static_cast<unsigned>(to));
}
static const wchar_t *const kWait=L"우클릭하면 명령을 내리고 나갑니다";
static void rest_step() {   // one officer a tick
    int next=-1;for(size_t i=0;i<men.size() && next<0;++i)if(men[i].want>=0)next=static_cast<int>(i);
    calm=0;if(next<0) {resting=false;select(lead);say(kWait);return;}
    if(next!=now) {select(next);return;}
    Man &m=men[static_cast<size_t>(now)];const int c=free_cell(m.want);Obj cell=cell_of(c),line=open_line();m.want=-1;
    if(!cell || !line)return;
    aim(line,cell);m.ranks=true;march(cell);
}
static void take_command() {   // 7E9900 has filled the record and finished the line
    written=false;if(now<0)return;
    Man &m=men[static_cast<size_t>(now)];Obj r=record(m),line=r?finished(r):nullptr;if(!line || !ordered(r))return;
    m.set=true;m.draft.clear();m.at=-1;m.mine=read_order(m,r,line);
    log_event("group_board_command",m.id,static_cast<unsigned>(m.mine.action)|static_cast<unsigned>(m.mine.relays)<<8|m.mine.facility<<16,static_cast<unsigned>(m.mine.goal));
    if(!resting)m.ranks=false;
    if(resting) {select(now);return;}                                     // a fresh line: the old one still has the relays, drive() would take them for new ones
    std::vector<bool> set;for(const Man &q:men)set.push_back(order(q)!=nullptr);
    const int next=panel::next_open(set,now);if(next<0) {select(now);say(kWait);return;}   // the last one: wait, orders can still be changed (「그상태로 대기하고 우클릭으로 나갔으면」)
    select(next);
}
static void take_in_hand(int row) {   // the first portrait is taken: from here one officer at a time
    hands=true;
    for(Man &m:men)if(Obj r=record(m))for(unsigned i=0,n=count(board,0x578);i<n;++i) {Obj l=item(board,0x578,i);if(carries(l,r))m.draft=relays_of(l);}   // relays given to all of them so far
    log_event("group_board_open",static_cast<unsigned>(men.size()),static_cast<unsigned>(row),0);say(L"끌면 진군, 누르면 그 무장만 다시 명령");
}
static bool stuck(const Man &m) {Obj a=army_of(m);return !a || a[0x23] || a[0x24] || a[0x25];}   // 7C5670 leaves such an army alone
static bool undo(Man &m) {   // its order goes, the portrait is back at 12
    if(!m.set && !m.had.action && m.draft.empty())return true;
    if(m.had.action) {if(stuck(m))return false;m.stop=true;m.had=Order{};}
    m.set=m.ranks=false;m.mine=Order{};m.draft.clear();m.at=m.want=-1;return true;
}
static void undo_all() {
    if(pointer(board,0x4D0))call(GA(GA_7CB280),board);
    resting=false;unsigned left=0;for(Man &m:men)left+=undo(m)?0u:1u;
    select(now);say(left?L"명령을 바꿀 수 없는 부대가 있습니다":L"명령을 취소했습니다");
    log_event("group_board_undo",static_cast<unsigned>(men.size()),left,0);
}
static bool settled() {return GetTickCount64()-let_go>=settle_ms;}   // after a portrait is let go: the game takes the cell under the mouse in its next frame (7E4190)
static void answer(int what,int row) {
    if(row<0 || row>=static_cast<int>(men.size()))return;
    if(!hands)take_in_hand(row);
    if(what==Take || what==Pick) {resting=false;for(Man &m:men)m.want=-1;select(row);return;}
    if(row!=now)select(row);
    if(what==Drop)drop();else if(what==DropAll)form(mouse_cell());else if(what==Form)form(cell_of(form_cell));else if(what==Undo)undo_all();
}
static void drive() {
    Obj box=pointer(board,0x5C8);const int at=box?fn<int(__fastcall *)(Obj)>(GA(GA_375D40))(box):0;
    if(at>=2 && at<=4) {boxing=true;return;}                              // Shift + drag again: the original picks, then the list follows
    if(boxing) {
        boxing=false;std::vector<unsigned> ids;
        if(picked(board,ids) && !ids.empty()) {for(const Man &m:men)if(m.set && std::find(ids.begin(),ids.end(),m.id)==ids.end())ids.push_back(m.id);regroup(ids);}
        select(now<0?0:now);
    }
    if(now<0)select(0);
    const bool shut=list_open();
    std::vector<std::pair<int,int>> ask;{const Guard g;locked=shut;menu_up=pointer(board,0x4D0)!=nullptr;if(!shut && settled())ask.swap(asked);}
    if(shut || now<0)return;
    if(pointer(board,0x4D0))calm=0;else if(++calm>2)for(Man &m:men)m.at=-1;      // the menu closed without a word: back where it was
    if(alone()) {   // relays being set: kept by officer, since changing the selection drops the line
        Man &m=men[static_cast<size_t>(now)];std::vector<int> v=relays_of(open_line());
        if(!v.empty())m.set=false;
        m.draft=std::move(v);
    } else if(!pointer(board,0x4D0))select(now);
    for(const auto &a:ask)answer(a.first,a.second);
    if(resting && !pointer(board,0x4D0))rest_step();
}
static void tick_raw() {
    InterlockedExchange64(&tick_seen,static_cast<LONG64>(GetTickCount64()));
    bool inside=false;Obj top=top_state(board,inside);
    const auto ours=[](Obj s) {return s && pointer(s,0)==image+GA(GA_145A298) && dword(s,0x538)==3 && dword(s,8)!=0x7ffffffdu && dword(s,8)!=0x7ffffffeu;};
    if(board && (!inside || !ours(board)))close_board();
    if(!on()) {
        if(board && hands) {for(const Man &m:men)if(Obj r=record(m))*flag(r)=1;refresh_selection();}   // back to the original's group
        if(board) {unveil();men.clear();close_board();}
        return;
    }
    if(!board) {if(!ours(top))return;board=top;}
    if(top!=board) {InterlockedExchange(&active,0);return;}
    take_faces();
    if(hands) {
        if(written)take_command();
        bool any=false;for(const Man &m:men)any|=m.set || m.stop;
        if(want_exit) {want_exit=false;if(any)leave();else call(GA(GA_7CC530),board);return;}
        drive();
    } else {
        std::vector<unsigned> ids;if(!picked(board,ids) || ids.size()<2)ids.clear();
        Obj box=pointer(board,0x5C8);const int at=box?fn<int(__fastcall *)(Obj)>(GA(GA_375D40))(box):0;
        if(at>=2 && at<=4 && ids.size()<men.size()) {ids.clear();for(const Man &m:men)ids.push_back(m.id);}   // the drag is not over: the list only grows
        bool same=ids.size()==men.size();for(const Man &m:men)same=same && std::find(ids.begin(),ids.end(),m.id)!=ids.end();
        if(!same) {regroup(ids);say(panel::kListNote);if(!ids.empty())log_event("group_board_list",static_cast<unsigned>(ids.size()),0,0);}
        const bool shut=list_open();std::vector<std::pair<int,int>> ask;{const Guard g;if(!shut && settled())ask.swap(asked);locked=shut;menu_up=pointer(board,0x4D0)!=nullptr;}
        if(men.empty()) {unveil();route_display::quiet=false;InterlockedExchange(&active,0);return;}
        for(const auto &a:ask)answer(a.first,a.second);
    }
    publish();veil(false);
    route_display::quiet=true;InterlockedExchange(&active,1);
}
static void tick_cpp() { COST_SCOPE("group_board::map_tick");try {tick_raw();} catch(...) {fail(1);}}
static void map_tick() {
    if(InterlockedCompareExchange(&broken,0,0)) {if(board) {board=nullptr;hands=false;route_display::quiet=false;InterlockedExchange(&active,0);}return;}
    __try {tick_cpp();} __except(fail_note::fault("group_board.map",GetExceptionInformation())) {fail(2);}
}
// ---------------------------------------------------------------- the calls that are ours while a portrait is in hand
static bool holds(Obj state) {return hands && board && board==state && on();}
static void menu_raw(Obj state,Obj cell) {
    if(on() && dword(state,0x538)==3) {
        bool keep;{const Guard g;keep=model.keep;}
        if(keep && board==state && men.size()>1) {   // no menu: all of them march. On an enemy or a building the original asks as ever
            if(resting)return;
            if(Obj c=goal_cell(cell))if(plain(c)) {form_cell=number(c);const Guard g;asked.push_back({Form,now<0?0:now});return;}
        }
        if(holds(state)) {
            if(!count(state,0x578) || resting)return;
            if(const unsigned a=army_on(cell)) {   // the army of another officer of the list: that officer
                Obj p=table(0x7E838,a,500);for(size_t i=0;i<men.size();++i)if(static_cast<int>(i)!=now && army_of(men[i])==p) {const Guard g;asked.push_back({Pick,static_cast<int>(i)});return;}
            }
        }
    }
    fn<void(__fastcall *)(Obj,Obj)>(GA(GA_7C8050))(state,cell);
    if(holds(state) && now>=0 && pointer(state,0x4D0)) {men[static_cast<size_t>(now)].at=number(cell);calm=0;}
}
static void pick_raw(Obj state,Obj unit) {   // Ctrl + click: the original adds or takes away one of all of them
    if(!holds(state)) {fn<void(__fastcall *)(Obj,Obj)>(GA(GA_7E0E80))(state,unit);return;}
    for(const Man &m:men)if(Obj r=record(m))*flag(r)=1;
    fn<void(__fastcall *)(Obj,Obj)>(GA(GA_7E0E80))(state,unit);
    std::vector<unsigned> ids;if(picked(state,ids) && !ids.empty())regroup(ids);
    select(now<0?0:now);
}
static void __fastcall menu_site(Obj state,Obj cell) { COST_SCOPE("group_board::menu");try {menu_raw(state,cell);} catch(...) {fail(8);}}   // 7E5B22
static void __fastcall pick_site(Obj state,Obj unit) {try {pick_raw(state,unit);} catch(...) {fail(9);}}   // 7E577B
static void __fastcall written_site(Obj state,Obj bar) {if(holds(state)) {written=true;return;}fn<void(__fastcall *)(Obj,Obj)>(GA(GA_7EE690))(state,bar);}   // 7EA109
static void __fastcall back_site(Obj state) {   // 7E1D64, a right click with no menu up: the last relay, else out
    if(!holds(state)) {call(GA(GA_7CC260),state);return;}
    {const Guard g;if(held) {held=0;drag=false;return;}}
    Obj line=alone()?open_line():nullptr;if(line && dword(line,0x50)) {call(GA(GA_7CC260),state);return;}
    want_exit=true;
}
static void __fastcall empty_site(Obj state) {if(!holds(state))call(GA(GA_7CC530),state);}   // 7E1D06: a drag that caught no one
static bool any_set() {for(const Man &m:men)if(m.set || m.stop)return true;return false;}
static void __fastcall decide_site(Obj state) {   // 7EE991: the original's 퇴각 has written its order and decides (7C5670)
    if(!holds(state)) {call(GA(GA_7CD470),state);return;}
    Obj r=now>=0?record(men[static_cast<size_t>(now)]):nullptr;const unsigned a=r?dword(r,0x38):0u;const Order *o=r?order(men[static_cast<size_t>(now)]):nullptr;
    if((a==11 || a==12) && !(o && o->action==static_cast<int>(a)))written=true;else want_exit=true;   // it was retreating already: this is the decision
}
static void __fastcall cancel_site(Obj state) {if(holds(state) && any_set())want_exit=true;else call(GA(GA_7C76F0),state);}   // 7EEB13: the original's 뒤로
struct Site {unsigned at,target;void *to;};
static const Site sites[]={{GA(GA_7E5B22),GA(GA_7C8050),reinterpret_cast<void *>(&menu_site)},{GA(GA_7EA109),GA(GA_7EE690),reinterpret_cast<void *>(&written_site)},
                           {GA(GA_7E577B),GA(GA_7E0E80),reinterpret_cast<void *>(&pick_site)},{GA(GA_7E1D64),GA(GA_7CC260),reinterpret_cast<void *>(&back_site)},
                           {GA(GA_7E1D06),GA(GA_7CC530),reinterpret_cast<void *>(&empty_site)},{GA(GA_7EE991),GA(GA_7CD470),reinterpret_cast<void *>(&decide_site)},
                           {GA(GA_7EEB13),GA(GA_7C76F0),reinterpret_cast<void *>(&cancel_site)}};
static constexpr unsigned kSites=7;
static CallLink links[kSites];
bool guards_match() {
    for(const Site &s:sites)if(!s.at || !s.target || image[s.at]!=0xE8 || s.at+5+static_cast<unsigned>(*reinterpret_cast<int *>(image+s.at+1))!=s.target)return false;
    return true;
}
bool install() {
    if(!guards_match()) {log_event("group_board_guard_rejected");return false;}
    Obj relay_page=allocate_near(image+sites[0].at);if(!relay_page)return false;
    for(unsigned i=0;i<kSites;++i)absolute_jump(relay_page+i*16,sites[i].to);
    DWORD old;bool ok=VirtualProtect(relay_page,4096,PAGE_EXECUTE_READ,&old) && FlushInstructionCache(GetCurrentProcess(),relay_page,kSites*16);
    for(unsigned i=0;ok && i<kSites;++i)ok=call_prepare(links[i],sites[i].at,relay_page+i*16);
    if(!ok) {VirtualFree(relay_page,0,MEM_RELEASE);log_event("group_board_prepare_rejected");return false;}
    for(unsigned i=0;i<kSites;++i)if(!call_publish(links[i])) {   // all or none: a half-held screen would drop commands
        while(i--)call_restore(links[i]);
        log_event("group_board_publish_rejected");return false;
    }
    log_event("group_board_installed");return true;
}
// ---------------------------------------------------------------- window procedure and the input hold
static bool to_screen(HWND w,POINT p,int &x,int &y) {
    RECT r={};if(!screen_w || !screen_h || !GetClientRect(w,&r) || r.right<=0 || r.bottom<=0)return false;
    x=MulDiv(p.x,screen_w,r.right);y=MulDiv(p.y,screen_h,r.bottom);return true;
}
static std::vector<std::array<float,2>> bubble_spots(const panel::Model &m,float middle) {std::vector<int> v;for(const panel::Row &r:m.rows)if(!r.away)v.push_back(r.mark);return panel::bubble_places(v,middle);}
static int hit_at(int x,int y) {
    const float k=panel::scale(screen_h),u=x/k,v=y/k;if(locked)return panel::None;
    if(const int h=panel::hit(model,u-panel::kX,v-panel::kY))return h;
    const auto spot=bubble_spots(model,screen_w/k/2);size_t i=0;
    for(size_t row=0;row<model.rows.size();++row)if(!model.rows[row].away) {const auto &b=spot[i++];if(panel::on_bubble(u,v,b[0],b[1],panel::kBubble))return panel::BubbleAt+static_cast<int>(row);}
    if(!menu_up)for(size_t s=spots.size();s--;)if(panel::on_bubble(static_cast<float>(x),static_cast<float>(y),spots[s].x,spots[s].y,spots[s].size))return panel::MarkAt+spots[s].row;
    return panel::None;
}
static int row_of(int h) {return h>=panel::MarkAt?h-panel::MarkAt:h>=panel::BubbleAt?h-panel::BubbleAt:h>=panel::RowAt?h-panel::RowAt:-1;}
static void hover(int h) {model.hover=h;}
static void moved(int x,int y) {   // a few pixels of play before a press becomes a drag
    mouse_x=x;mouse_y=y;
    if(held>=panel::RowAt && !drag && std::abs(x-press_x)+std::abs(y-press_y)>8) {drag=true;asked.push_back({Take,row_of(held)});}
}
static void settle() {   // DirectInput: the left button stays ours over the portraits, the wheel too over the list. Never taken in the middle of the game's own drag
    const bool live=showing();int want=0;bool change=false;
    {
        const Guard g;POINT p;int x=0,y=0;
        if(live && window && GetForegroundWindow()==window && GetCursorPos(&p) && ScreenToClient(window,&p) && to_screen(window,p,x,y)) {
            const int h=hit_at(x,y);moved(x,y);
            if(held) {want=held>=panel::RowAt?3:1;if(held==panel::KeepAt || held==panel::UndoAt)hover(h);}   // off the button: it comes up again
            else {want=!h?0:h<panel::BubbleAt?1:3;if(want && !hold_mode && GetAsyncKeyState(GetSystemMetrics(SM_SWAPBUTTON)?VK_RBUTTON:VK_LBUTTON)<0)want=0;hover(h);}
        } else {held=0;drag=false;}
        change=want!=hold_mode;hold_mode=want;
    }
    if(change)briefing_overlay::hold_input_mode(want);
}
static bool input_raw(HWND w,UINT message,WPARAM wparam,LPARAM lparam) {
    const Guard g;window=w;
    if(message==WM_KILLFOCUS) {held=0;drag=false;return false;}
    POINT p={static_cast<short>(LOWORD(lparam)),static_cast<short>(HIWORD(lparam))};if(message==WM_MOUSEWHEEL)ScreenToClient(w,&p);
    int x=0,y=0;if(!to_screen(w,p,x,y))return false;
    const int h=hit_at(x,y);const float line=y/panel::scale(screen_h)-panel::kY;const bool list=h && h<panel::BubbleAt;
    const auto scroll=[&](int to) {to=(std::max)(0,(std::min)(panel::max_scroll(model),to));if(to!=model.scroll) {model.scroll=to;++paint_version;}};
    if(message==WM_MOUSEMOVE) {moved(x,y);if(held==panel::Bar)scroll(panel::scroll_at(model,line));return held==panel::Bar;}   // the game knows the mouse only by this message (3F7290): kept from it, its cell stays where the portrait was taken
    if(message==WM_MOUSEWHEEL) {if(list)scroll(model.scroll+(GET_WHEEL_DELTA_WPARAM(wparam)>0?-1:1));return list;}
    if(message==WM_RBUTTONDOWN || message==WM_RBUTTONUP)return held!=0;   // the game reads the right button itself: back_site
    if(message==WM_LBUTTONUP) {
        if(!held)return false;
        const int row=row_of(held);
        if(row>=0) {if(!drag)asked.push_back({Pick,row});else if(!h || h>=panel::MarkAt)asked.push_back({drag_all?DropAll:Drop,row});}   // back on the list or the row of portraits = nothing
        if(held==panel::KeepAt && h==panel::KeepAt) {model.keep=!model.keep;model.note=model.keep?panel::kKeepNote:panel::kListNote;++paint_version;}
        if(held==h && (h==panel::KeepAt || h==panel::UndoAt)) {clicked=h;clicked_at=GetTickCount64();}   // it lights up for a moment
        if(held==h && h==panel::UndoAt)asked.push_back({Undo,(std::max)(0,model.current)});
        held=0;drag=false;let_go=GetTickCount64();return true;
    }
    if(!h || (!held && !hold_mode))return false;                          // the press the game has already seen stays the game's
    held=h;drag=false;drag_all=model.keep;press_x=x;press_y=y;if(h==panel::Bar)scroll(panel::scroll_at(model,line));
    return true;
}
static bool input(HWND w,UINT message,WPARAM wparam,LPARAM lparam) {
    if(message!=WM_MOUSEMOVE && message!=WM_LBUTTONDOWN && message!=WM_LBUTTONUP && message!=WM_LBUTTONDBLCLK && message!=WM_RBUTTONDOWN &&
       message!=WM_RBUTTONUP && message!=WM_MOUSEWHEEL && message!=WM_KILLFOCUS)return false;
    if(!showing())return false;
    bool used=false;try {used=input_raw(w,message,wparam,lparam);settle();} catch(...) {fail(3);}
    return used;
}
// ---------------------------------------------------------------- Present thread
static bool busy() {return InterlockedCompareExchange(&active,0,0) || hold_mode;}
static bool gate() {settle();if(!showing())return false;const Guard g;if(locked)spots.clear();return !locked;}   // audit1226-27: nothing of ours is drawn over the original's facility list
template<class T> static void drop(T *&p) {if(p) {p->Release();p=nullptr;}}
struct V {float x,y,z,w,r,g,b,a,u,v;};
static constexpr unsigned kMaxVerts=(panel::kMaxMen*3+16)*6;
static ID3D11Device *device;static ID3D11VertexShader *vs;static ID3D11PixelShader *ps;static ID3D11InputLayout *layout;static ID3D11Buffer *vb;
static ID3D11SamplerState *sampler;static ID3D11BlendState *blend;static ID3D11RasterizerState *raster;static ID3D11DepthStencilState *depth;
struct Tile {std::wstring key;ID3D11ShaderResourceView *view=nullptr;float w=0,h=0;};
static std::map<std::pair<int,unsigned>,Tile> shown;static std::map<unsigned,panel::Glide> bubbles,lines;static panel::Glide foot;   // what is on the screen, and where it is on its way
static std::vector<panel::Tile> wants;static unsigned wants_version,wants_session;static int wants_screen;static bool pic_srgb;static LARGE_INTEGER drawn;
static void release_all() {
    for(auto &s:shown)drop(s.second.view);
    shown.clear();drop(vb);drop(layout);drop(vs);drop(ps);drop(sampler);drop(blend);drop(raster);drop(depth);device=nullptr;
}
static bool build_device(ID3D11Device *d) {
    draw_retry.begin();const auto ok=[](HRESULT h) {return SUCCEEDED(draw_retry.keep(h));};
    const D3D11_INPUT_ELEMENT_DESC el[3]={{"POSITION",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,0,D3D11_INPUT_PER_VERTEX_DATA,0},
                                          {"COLOR",0,DXGI_FORMAT_R32G32B32A32_FLOAT,0,16,D3D11_INPUT_PER_VERTEX_DATA,0},
                                          {"TEXCOORD",0,DXGI_FORMAT_R32G32_FLOAT,0,32,D3D11_INPUT_PER_VERTEX_DATA,0}};
    D3D11_BUFFER_DESC bd{};bd.ByteWidth=kMaxVerts*sizeof(V);bd.Usage=D3D11_USAGE_DYNAMIC;bd.BindFlags=D3D11_BIND_VERTEX_BUFFER;bd.CPUAccessFlags=D3D11_CPU_ACCESS_WRITE;
    D3D11_SAMPLER_DESC sd{};sd.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;sd.MaxLOD=D3D11_FLOAT32_MAX;
    D3D11_BLEND_DESC bl{};D3D11_RENDER_TARGET_BLEND_DESC &rt=bl.RenderTarget[0];rt.BlendEnable=TRUE;rt.SrcBlend=rt.SrcBlendAlpha=D3D11_BLEND_ONE;
    rt.DestBlend=rt.DestBlendAlpha=D3D11_BLEND_INV_SRC_ALPHA;rt.BlendOp=rt.BlendOpAlpha=D3D11_BLEND_OP_ADD;rt.RenderTargetWriteMask=D3D11_COLOR_WRITE_ENABLE_ALL;
    D3D11_RASTERIZER_DESC rd{};rd.FillMode=D3D11_FILL_SOLID;rd.CullMode=D3D11_CULL_NONE;rd.DepthClipEnable=TRUE;
    D3D11_DEPTH_STENCIL_DESC dd{};dd.DepthFunc=D3D11_COMPARISON_ALWAYS;dd.FrontFace={D3D11_STENCIL_OP_KEEP,D3D11_STENCIL_OP_KEEP,D3D11_STENCIL_OP_KEEP,D3D11_COMPARISON_ALWAYS};dd.BackFace=dd.FrontFace;
    if(!ok(d->CreateVertexShader(route_display_vs,sizeof(route_display_vs),nullptr,&vs)) || !ok(d->CreatePixelShader(encircle_ps,sizeof(encircle_ps),nullptr,&ps)) ||
       !ok(d->CreateInputLayout(el,3,route_display_vs,sizeof(route_display_vs),&layout)) || !ok(d->CreateBuffer(&bd,nullptr,&vb)) || !ok(d->CreateSamplerState(&sd,&sampler)) ||
       !ok(d->CreateBlendState(&bl,&blend)) || !ok(d->CreateRasterizerState(&rd,&raster)) || !ok(d->CreateDepthStencilState(&dd,&depth)))return false;
    device=d;return true;
}
static ID3D11ShaderResourceView *upload(ID3D11Device *d,const panel::Picture &p) {
    D3D11_TEXTURE2D_DESC td{};td.Width=static_cast<UINT>(p.w);td.Height=static_cast<UINT>(p.h);td.MipLevels=td.ArraySize=1;td.SampleDesc.Count=1;
    td.Format=pic_srgb?DXGI_FORMAT_B8G8R8A8_UNORM_SRGB:DXGI_FORMAT_B8G8R8A8_UNORM;td.Usage=D3D11_USAGE_IMMUTABLE;td.BindFlags=D3D11_BIND_SHADER_RESOURCE;
    const D3D11_SUBRESOURCE_DATA init{p.px.data(),td.Width*4,0};ID3D11Texture2D *t=nullptr;ID3D11ShaderResourceView *v=nullptr;
    if(p.px.empty() || FAILED(d->CreateTexture2D(&td,&init,&t)))return nullptr;
    if(FAILED(d->CreateShaderResourceView(t,nullptr,&v)))v=nullptr;
    t->Release();return v;
}
struct Job {std::vector<panel::Tile> tiles;panel::Faces faces;unsigned version;int screen;};
static void read_assets(panel::Assets &a) {   // the pool thread, once: the game's own marks and letters
    panel::load_art(a);const std::wstring folder=game_folder()+L"\\0002\\";
    for(int k=0;k<2;++k) {
        const std::wstring name=k?L"RRPreview":L"ScreenLayout";std::vector<std::uint8_t> bytes;std::vector<face_files::Entry> entries;
        HANDLE h=faces_read::open(folder+name+L".rdb");LARGE_INTEGER size{};
        const bool ok=h && GetFileSizeEx(h,&size) && size.QuadPart>0 && size.QuadPart<(64ll<<20) && faces_read::read(h,0,static_cast<std::uint64_t>(size.QuadPart),bytes) && face_files::parse_index(bytes.data(),bytes.size(),entries);
        if(h)CloseHandle(h);
        if(!ok)continue;
        const auto read=[&](const face_files::Entry &e,std::vector<std::uint8_t> &raw) {
            HANDLE f=faces_read::open(folder+face_files::bank_file(name,e.bank,e.sub));const bool good=faces_read::read(f,e.offset,e.size,raw);if(f)CloseHandle(f);
            return good;
        };
        if(k)panel::load_font(a,entries,read);else panel::load_marks(a,entries,read);
    }
    log_event("group_board_assets",a.got,0,0);   // 31 = everything
}
static DWORD WINAPI paint(void *p) {   // one picture after the other, each on the screen as soon as it is ready; a newer change ends the job
    const std::unique_ptr<Job> j(static_cast<Job *>(p));SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
    try {
        static panel::Assets *assets;if(!assets) {assets=new panel::Assets();read_assets(*assets);}   // one painter at a time (`painting`)
        LARGE_INTEGER f,a,b;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&a);unsigned n=0;
        for(const panel::Tile &t:j->tiles) {
            Done d{t.kind,t.id,t.key,{}};if(!panel::paint(t,j->faces,*assets,panel::scale(j->screen),d.picture)) {if(assets->art.empty())fail(7);break;}
            const Guard g;ready.push_back(std::move(d));++n;if(paint_version!=j->version)break;
        }
        QueryPerformanceCounter(&b);const unsigned us=static_cast<unsigned>((b.QuadPart-a.QuadPart)*1000000/f.QuadPart);
        log_event("group_board_paint",n,static_cast<unsigned>(j->tiles.size()),us);(void)us;
    } catch(...) {fail(4);}
    SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_NORMAL);InterlockedExchange(&painting,0);return 0;
}
static void draw_raw(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC &desc) {
    if(device!=d) {
        release_all();
        if(!build_device(d)) {release_all();const unsigned n=draw_retry.failed_on(d);log_event("group_board_retry",n,0,0);(void)n;return;}
        draw_retry.made();
    }
    const bool srgb=desc.Format==DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || desc.Format==DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
    if(srgb!=pic_srgb) {pic_srgb=srgb;for(auto &s:shown)drop(s.second.view);shown.clear();}
    const float W=static_cast<float>(desc.Width),H=static_cast<float>(desc.Height),k=panel::scale(static_cast<int>(desc.Height));const int tall=static_cast<int>(desc.Height);
    std::vector<Done> got;std::vector<Head> at;panel::Faces pictures;unsigned version=0,visit=0;int lift=-1,mx=0,my=0,down=0,lit=0;float flash=0;bool all=false,menu=false,change=false,pull=false;
    static panel::Model m;   // Present thread only, taken again when it changes
    {
        const Guard g;screen_w=static_cast<int>(desc.Width);screen_h=tall;at=marks;menu=menu_up;version=paint_version;visit=session;
        if(drag && held>=panel::RowAt) {lift=row_of(held);all=drag_all;mx=mouse_x;my=mouse_y;}
        if(held && held==model.hover)down=held;
        pull=held==panel::Bar;
        if(clicked) {const float ms=static_cast<float>(GetTickCount64()-clicked_at);if(ms<350) {lit=clicked;flash=0.35f*(1-ms/350);}else clicked=0;}
        got.swap(ready);change=version!=wants_version || tall!=wants_screen;
        if(change) {m=model;pictures=faces;}else m.hover=model.hover;
    }
    if(visit!=wants_session) {   // another visit: nothing of the last one's list and places
        wants_session=visit;bubbles.clear();lines.clear();foot={};
        for(auto i=shown.begin();i!=shown.end();)if(i->first.first!=panel::Head) {drop(i->second.view);i=shown.erase(i);}else ++i;
    }
    if(change) {
        wants=panel::tiles(m,pictures,std::to_wstring(tall)+L"|");wants_version=version;wants_screen=tall;
        for(auto i=shown.begin();i!=shown.end();)if(std::none_of(wants.begin(),wants.end(),[&](const panel::Tile &t) {return t.kind==i->first.first && t.id==i->first.second;})) {drop(i->second.view);i=shown.erase(i);}else ++i;
    }
    for(const Done &q:got) {
        if(std::none_of(wants.begin(),wants.end(),[&](const panel::Tile &t) {return t.kind==q.kind && t.id==q.id;}))continue;
        ID3D11ShaderResourceView *v=upload(d,q.picture);
        Tile &t=shown[{q.kind,q.id}];drop(t.view);t.view=v;t.key=q.key;t.w=static_cast<float>(q.picture.w);t.h=static_cast<float>(q.picture.h);
    }
    if(!InterlockedCompareExchange(&painting,0,0)) {   // what the screen does not show yet; the old picture stays until the new one is there
        auto job=std::make_unique<Job>();for(const panel::Tile &t:wants) {const auto i=shown.find({t.kind,t.id});if(i==shown.end() || i->second.key!=t.key)job->tiles.push_back(t);}
        if(!job->tiles.empty() && !InterlockedCompareExchange(&painting,1,0)) {
            {const Guard g;job->faces=faces;}job->version=version;job->screen=tall;Job *raw=job.release();
            if(!QueueUserWorkItem(&paint,raw,WT_EXECUTEDEFAULT)) {delete raw;InterlockedExchange(&painting,0);}
        }
    }
    LARGE_INTEGER f,tick;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&tick);const float part=panel::glide_part(static_cast<float>(tick.QuadPart-drawn.QuadPart)*1000/static_cast<float>(f.QuadPart));drawn=tick;
    std::vector<V> v;std::vector<Spot> placed;std::vector<ID3D11ShaderResourceView *> views;
    const auto tile=[&](int kind,unsigned id) -> const Tile * {const auto i=shown.find({kind,id});return i==shown.end() || !i->second.view?nullptr:&i->second;};
    const auto quad=[&](const Tile &t,float x,float y,float w,float h,float v1,float a,float light) {
        const auto p=[&](float s,float q) {v.push_back({(x+s*w)/W*2-1,1-(y+q*h)/H*2,0,1,light,light,light,a,s,q*v1});};
        if(v.size()+6<=kMaxVerts) {p(0,0);p(1,0);p(1,1);p(0,0);p(1,1);p(0,1);views.push_back(t.view);}
    };
    // One officer's round portrait, `size` wide at x, y; with the name under it when `name`.
    const auto round=[&](const panel::Row &r,float x,float y,float size,bool name,float a) {
        const Tile *t=tile(panel::Head,r.id);if(!t)return false;
        const float cut=name?1.0f:static_cast<float>(panel::kBubble)/panel::kCellH;quad(*t,x,y,size,size*(name?static_cast<float>(panel::kCellH)/panel::kBubble:1.0f),cut,a,1);return true;
    };
    float cam[80];const bool map=!at.empty() && route_display::read_camera(cam);const int over=m.hover,rows=static_cast<int>(m.rows.size());
    if(map)for(int pass=0;pass<2;++pass)for(const Head &h:at) {   // the chosen officer on top
        if((h.row==m.current)!=(pass==1) || h.row>=rows)continue;
        const float *q=cam+60,cx=h.pos[0]*q[0]+h.pos[1]*q[4]+h.pos[2]*q[8]+q[12],cy=h.pos[0]*q[1]+h.pos[1]*q[5]+h.pos[2]*q[9]+q[13],cw=h.pos[0]*q[3]+h.pos[1]*q[7]+h.pos[2]*q[11]+q[15];
        if(cw<=1e-3f)continue;
        const float s=(pass || over==panel::MarkAt+h.row?1.15f:1.0f)*panel::kMark*k,x=std::floor((cx/cw*0.5f+0.5f)*W-s*0.5f+h.stack*s*0.7f),y=std::floor((0.5f-cy/cw*0.5f)*H-s*0.6f);
        if(round(m.rows[static_cast<size_t>(h.row)],x,y,s,false,h.row==lift?0.4f:menu?pass?0.8f:0.4f:1.0f))placed.push_back({h.row,x,y,s});
    }
    // The list: a new row comes in at its place, the buttons and the lower edge glide down under it.
    const float X=std::floor(panel::kX*k+0.5f),Y=panel::kY*k;const float end=static_cast<float>(panel::kHeadH+panel::seen(m)*panel::kRow);
    if(!foot.a)foot={0,end,1};
    panel::glide(foot,0,end,part);
    if(rows) {   // the frame first, everything else lies on it; it grows with the list
        const float left=std::floor((panel::kX-panel::kPad)*k+0.5f),top=std::floor(Y+0.5f),low=std::floor(Y+(foot.y+panel::kKeep)*k+0.5f);
        if(const Tile *t=tile(panel::Title,0)) {
            if(const Tile *b=tile(panel::Body,0))quad(*b,left,top+t->h,b->w,low-top-t->h,1,1,1);
            quad(*t,left,top,t->w,t->h,1,1,1);
        }
        if(const Tile *t=tile(panel::Base,0))quad(*t,left,low,t->w,t->h,1,1,1);
        if(const Tile *t=tile(panel::Foot,0))quad(*t,X,std::floor(Y+panel::kTitleH*k+0.5f),t->w,t->h,1,1,1);
    }
    for(int i=0;i<rows;++i) {
        const panel::Row &r=m.rows[static_cast<size_t>(i)];const Tile *t=tile(panel::Line,r.id);if(!t)continue;
        const float y=static_cast<float>(i*panel::kRow);auto g=lines.find(r.id);if(g==lines.end())g=lines.emplace(r.id,panel::Glide{0,y,0}).first;
        panel::glide(g->second,0,y,part);if(i<m.scroll || i>=m.scroll+panel::kRows)continue;
        quad(*t,X,std::floor(Y+(panel::kHeadH+g->second.y-static_cast<float>(m.scroll*panel::kRow))*k+0.5f),t->w,t->h,1,g->second.a,over==panel::RowAt+i?1.14f:1.0f);
    }
    if(rows) {
        const float x=std::floor((panel::kX+panel::kBarX)*k+0.5f);
        if(const Tile *t=tile(panel::Track,0))quad(*t,x,std::floor(Y+panel::kHeadH*k+0.5f),t->w,t->h,1,1,1);
        if(panel::max_scroll(m))if(const Tile *t=tile(pull?panel::GripDown:panel::Grip,0))quad(*t,x,std::floor(Y+(panel::kHeadH+panel::grip_top(m))*k+0.5f),t->w,t->h,1,1,over==panel::Bar && !pull?1.1f:1.0f);
        const auto button=[&](int kind,int over_,int pressed,int hit,float left) {
            const Tile *t=down==hit?tile(pressed,0):over==hit?tile(over_,0):nullptr;if(!t)t=tile(kind,0);
            if(t)quad(*t,X+std::floor(left*k+0.5f),std::floor(Y+(foot.y+4)*k+0.5f),t->w,t->h,1,1,1.0f+(lit==hit?flash:0));
        };
        button(panel::Keep,panel::KeepLit,panel::KeepDown,panel::KeepAt,0);button(panel::Undo,panel::UndoLit,panel::UndoDown,panel::UndoAt,static_cast<float>(panel::kAll-panel::kBtnW));
    }
    // 12 o'clock: a new portrait comes in at its place while the others make room; one put on the map leaves its place to the others.
    const auto spot=bubble_spots(m,W/k/2);size_t next=0;
    for(int row=0;row<rows;++row) {
        const panel::Row &r=m.rows[static_cast<size_t>(row)];if(r.away) {bubbles.erase(r.id);continue;}
        const float x=spot[next][0],y=spot[next][1];++next;if(!tile(panel::Head,r.id))continue;
        auto g=bubbles.find(r.id);if(g==bubbles.end())g=bubbles.emplace(r.id,panel::Glide{x,y-14,0}).first;
        panel::glide(g->second,x,y,part);const bool up=over==panel::BubbleAt+row;
        round(r,std::floor(g->second.x*k+0.5f),std::floor(g->second.y*k+(up?2*k:0)+0.5f),panel::kBubble*k,true,g->second.a*(lift==row || (all && lift>=0)?0.4f:1.0f));
    }
    for(auto &o:{&bubbles,&lines})for(auto g=o->begin();g!=o->end();)if(std::none_of(m.rows.begin(),m.rows.end(),[&](const panel::Row &r) {return r.id==g->first;}))g=o->erase(g);else ++g;
    if(lift>=0 && lift<rows) {
        const float s=panel::kBubble*k;int q=0;
        if(all)for(int row=0;row<rows;++row)if(row!=lift && q<5) {++q;round(m.rows[static_cast<size_t>(row)],mx-s*0.489f+q*s*0.28f,my-s*0.489f+q*s*0.1f,s*0.8f,false,0.7f);}
        round(m.rows[static_cast<size_t>(lift)],mx-s*0.489f,my-s*0.489f,s,false,1);
    }
    {const Guard g;spots.swap(placed);}
    if(v.empty())return;
    D3D11_MAPPED_SUBRESOURCE to{};if(FAILED(c->Map(vb,0,D3D11_MAP_WRITE_DISCARD,0,&to)))return;
    memcpy(to.pData,v.data(),v.size()*sizeof(V));c->Unmap(vb,0);
    ID3D11RenderTargetView *target=nullptr;if(FAILED(d->CreateRenderTargetView(back,nullptr,&target)))return;
    route_display::Saved saved(c);const D3D11_VIEWPORT vp{0,0,W,H,0,1};const UINT stride=sizeof(V),offset=0;
    c->OMSetRenderTargets(1,&target,nullptr);c->OMSetBlendState(blend,nullptr,~0u);c->OMSetDepthStencilState(depth,0);c->RSSetState(raster);c->RSSetViewports(1,&vp);
    c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);c->IASetInputLayout(layout);c->IASetVertexBuffers(0,1,&vb,&stride,&offset);
    c->GSSetShader(nullptr,nullptr,0);c->HSSetShader(nullptr,nullptr,0);c->DSSetShader(nullptr,nullptr,0);c->VSSetShader(vs,nullptr,0);c->PSSetShader(ps,nullptr,0);c->PSSetSamplers(0,1,&sampler);
    for(size_t q=0;q<views.size();++q) {c->PSSetShaderResources(0,1,&views[q]);c->Draw(6,static_cast<UINT>(q*6));}
    saved.put(c);target->Release();
}
static void draw_cpp(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC &desc) { COST_SCOPE("group_board::draw");
    try {draw_raw(d,c,back,desc);} catch(...) {fail(5);}
}
static void draw(ID3D11Device *d,ID3D11DeviceContext *c,ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC &desc) {
    if(!showing())return;
    __try {draw_cpp(d,c,back,desc);} __except(fail_note::fault("group_board.draw",GetExceptionInformation())) {fail(6);}
}
}   // namespace group_board
