// refactor1214-18: settings_live::apply (src/settings_live.h) with the real record switch of src/native_layout_residue.inl on a fake game
// index (the reader arrays and the manager's entry table of 13E3D0). ModFeatures is cut out of src/native_core.inl by
// settings_live_build.ps1. Mock checks only: what the game does with the index is not run here. refactor1214-19: the screens' prepare hooks
// (mask_screen) run on fake layouts through fake 931DA0 / 932940 / 8782B0.
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>
#include <string>
#include <initializer_list>
#include <utility>
#include "../src/layout_api.h"
#include "settings_live_features.inl"
using Obj=unsigned char *;
static unsigned dword(Obj p,unsigned o) {return *reinterpret_cast<unsigned *>(p+o);}
static Obj pointer(Obj p,unsigned o) {return *reinterpret_cast<Obj *>(p+o);}
static ModFeatures mod_features,file;   // file = what 기능설정.ini says
static bool group_pin_armed;
static void load_mod_features_into(ModFeatures &f) {f=file;}
static unsigned uses_logged;
static void log_event(const char *name,unsigned=0,unsigned=0,unsigned=0) {if(!strcmp(name,"layout_residue_use"))++uses_logged;}
#include "../src/settings_live.h"
// ---- the fake game ----
alignas(16) static unsigned char g_app[0x220],g_reader[0x60],g_manager[0x200],g_entries[3][0x400];
static unsigned long long offs[128],sizes[128];static unsigned short bps[128];
static Obj __fastcall get_app() {return g_app;}
#define GA(x) x
constexpr int GA_14DAE0=1,GA_931DA0=2,GA_932940=3,GA_8782B0=4,GA_1476F98=5,GA_14772C8=6,GA_13D9220=7,GA_8706D0=8;
static void __fastcall hide_node(Obj table,unsigned node,int on) {   // 931DA0
    Obj n=pointer(pointer(table,8),node*8);unsigned &f=*reinterpret_cast<unsigned *>(n+0x104);f=on?f&~0x40u:f|0x40u;
}
static void __fastcall size_node(Obj n,int w,int h) {*reinterpret_cast<unsigned *>(n+0xF0)=(static_cast<unsigned>(h)<<16)|(static_cast<unsigned>(w)&0xFFFFu);}   // 932940
static void __fastcall size_object(Obj o,int w) {*reinterpret_cast<int *>(o+0x28)=w;}   // 8782B0
template<class T> static T fn(int id) {
    return id==GA_931DA0?reinterpret_cast<T>(&hide_node):id==GA_932940?reinterpret_cast<T>(&size_node):
        id==GA_8782B0?reinterpret_cast<T>(&size_object):reinterpret_cast<T>(&get_app);
}
static bool mod_ini_path(wchar_t (&)[MAX_PATH],const wchar_t *) {return false;}
// The six Layout hooks of "auto_buttons" go in and come out together, whichever of the two keys is on (native_auto_commands.inl
// install_layout_hooks), so one owner state stands for both keys.
static int auto_state=LAYOUT_STATE_INSTALLED;
static int mask_state=LAYOUT_STATE_REFUSED;   // the owner of the three prepare hooks (refactor1214-19)
static int speed_state=LAYOUT_STATE_INSTALLED;
static int owner(const char *o) {
    return !strcmp(o,"auto_buttons")?auto_state:!strcmp(o,"speed_buttons")?speed_state:!strcmp(o,"layout_residue")?mask_state:LAYOUT_STATE_INSTALLED;
}
static void *hooks_at[9];static int refuse_code=1;   // <= 0: what layout_client::vt answers (below 0 = the reason)
static unsigned chained;static bool no_next;         // no_next: Layout hands no next function, the original is called
static unsigned long long __fastcall prepared(Obj,unsigned long long,unsigned long long,unsigned long long) {++chained;return 1;}   // 8706D0
static int wrong_original;
template<class T> static T next_or(void *next,int id) {wrong_original|=id!=GA_8706D0;return reinterpret_cast<T>(next?next:reinterpret_cast<void *>(&prepared));}
namespace layout_client {
struct Transaction {bool done=false;};
static int vt(int slot,void *replacement,void **next) {if(refuse_code<=0)return refuse_code;hooks_at[slot]=replacement;*next=no_next?nullptr:reinterpret_cast<void *>(&prepared);return slot;}
static const San14LayoutApiV1 *get() {static San14LayoutApiV1 api;static bool once;if(!once){once=true;api.hook_owner_state=&owner;}return &api;}}
#include "../src/native_layout_residue.inl"
static int failures,checks;
#define CHECK(c) do{++checks;if(!(c)){printf("FAIL %s:%d %s\n",__FILE__,__LINE__,#c);++failures;}}while(0)
namespace lr=layout_residue;
static void put64(Obj p,unsigned o,const void *v) {*reinterpret_cast<const void **>(p+o)=v;}
static void put32(Obj p,unsigned o,unsigned v) {*reinterpret_cast<unsigned *>(p+o)=v;}
static unsigned at(unsigned k) {return 7+9*k;}   // index of record k: spread over the three chunks of 50 g_entries
static Obj entry(unsigned i) {return g_entries[0]+0x400*(i/50)+16*(i%50);}
static lr::Record &rec(unsigned ktid) {for(unsigned k=0;k<lr::record_count;++k)if(lr::records[k].ktid==ktid)return lr::records[k];static lr::Record none;return none;}
static void use(unsigned ktid,unsigned count,bool data) {for(unsigned k=0;k<lr::record_count;++k)if(lr::records[k].ktid==ktid){put32(entry(at(k)),0,0x02000000u|count);put64(entry(at(k)),8,data?g_entries:nullptr);}}
// 1 = the index points at our record, 0 = at the original one, -1 = neither
static int side(unsigned ktid) {
    const lr::Record &r=rec(ktid);const unsigned i=at(static_cast<unsigned>(&r-lr::records));
    if(offs[i]==r.mod_off && sizes[i]==r.mod_size && (bps[i]&0xFFF)==30)return 1;
    return offs[i]==r.prev_off && sizes[i]==r.prev_size && bps[i]==r.prev_bp?0:-1;
}
static bool autos(int s) {return side(0x24E16FBEu)==s && side(0x036BB544u)==s && side(0x4478851Eu)==s && side(0x4ACE73EEu)==s;}
// A layout as 8706D0 leaves it: count nodes, every one shown, the speed nodes as wide as in our records.
struct FakeLayout {
    alignas(16) unsigned char obj[0x180],node[100][0x120],place[0x40];Obj table[100];
    FakeLayout(unsigned count,std::initializer_list<std::pair<unsigned,int>> wide={},int own=0) {
        memset(obj,0,sizeof(obj));memset(node,0,sizeof(node));memset(place,0,sizeof(place));
        for(unsigned i=0;i<100;++i){table[i]=node[i];put64(node[i],0xE8,place);put32(node[i],0xF0,(32u<<16)|99u);}
        for(const auto &w:wide)put32(node[w.first],0xF0,(32u<<16)|static_cast<unsigned>(w.second));
        put64(obj,0x138,table);put32(obj,0x140,count);put32(obj,0x28,static_cast<unsigned>(own));
    }
    unsigned hidden() const {unsigned n=0;for(const auto &x:node)if(x[0x104]&0x40)++n;return n;}
    unsigned hidden_from(unsigned a,unsigned b) const {unsigned n=0;for(unsigned i=a;i<b;++i)if(node[i][0x104]&0x40)++n;return n;}
    unsigned width(unsigned i) const {return dword(const_cast<Obj>(node[i]),0xF0);}
    int own() const {return static_cast<int>(dword(const_cast<Obj>(obj),0x28));}
    void build(int slot) {CHECK(hooks_at[slot] && reinterpret_cast<unsigned long long(__fastcall *)(Obj,unsigned long long,unsigned long long,unsigned long long)>(hooks_at[slot])(obj,0,0,0)==1);}
};
static const char *refuse_row;static unsigned recruit_syncs;   // one row that cannot go in
static bool ready=true,sync_ok=true;static unsigned syncs;
static bool row_ready(const char *,bool ModFeatures::*) {return ready;}
static bool hooks_in() {return mod_features.auto_search || mod_features.auto_reward;}
static bool row_sync(const char *row) {
    ++syncs;if(!sync_ok || (refuse_row && !strcmp(row,refuse_row)))return false;
    if(!strcmp(row,"recruit"))++recruit_syncs;
    if(!strcmp(row,"auto_commands") && auto_state!=LAYOUT_STATE_REFUSED)auto_state=hooks_in()?LAYOUT_STATE_INSTALLED:LAYOUT_STATE_REMOVED;
    return true;
}
// A fresh process: the features of the file are on, the installer put our records in (the atlas and its table are never applied).
// masks: the three prepare hooks go in (Layout installs them); false = refused, every record is exchanged as before refactor1214-19.
static void boot(bool adjacency_installed=true,bool masks=false,int refused=0) {
    memset(g_entries,0,sizeof(g_entries));memset(offs,0,sizeof(offs));memset(sizes,0,sizeof(sizes));memset(bps,0xFF,sizeof(bps));
    put64(g_app,0x30,g_reader);put64(g_app,0x210,g_manager);put64(g_reader,0x28,g_manager);put64(g_reader,0x38,offs);put64(g_reader,0x40,sizes);put64(g_reader,0x48,bps);
    put32(g_manager,0x130,128);put64(g_manager,0x128,g_entries);put32(g_manager,0x144,50);put32(g_manager,0x148,0x400);
    lr::record_count=0;lr::bank=30;lr::loaded=1;
    for(const lr::Owned &o:lr::kOwned) {
        const unsigned k=lr::record_count++;lr::Record r{};r.ktid=o.ktid;r.group=o.group;r.have_mod=r.have_prev=true;
        r.mod_off=0x1000+k;r.mod_size=0x20+k;r.prev_off=0x90000+k;r.prev_size=0x40+k;r.prev_bp=0xF002;lr::records[k]=r;
        const bool ours=o.ktid!=0x301526D7u && o.ktid!=0xFEA5F28Cu && (adjacency_installed || o.group!=lr::kAdjacency);
        offs[at(k)]=ours?r.mod_off:r.prev_off;sizes[at(k)]=ours?r.mod_size:r.prev_size;bps[at(k)]=ours?static_cast<unsigned short>(0xF01E):r.prev_bp;
    }
    mod_features=file;ready=sync_ok=true;auto_state=hooks_in()?LAYOUT_STATE_INSTALLED:LAYOUT_STATE_PENDING;
    settings_live::started=0;settings_live::title_visits=1;
    settings_live::row_ready=&row_ready;settings_live::row_sync=&row_sync;lr::connect_live();
    memset(hooks_at,0,sizeof(hooks_at));refuse_code=masks?1:refused;mask_state=masks?LAYOUT_STATE_INSTALLED:LAYOUT_STATE_REFUSED;
    lr::masks_in=lr::mask_tried=false;lr::mask_connect();CHECK(lr::masks_in==masks && lr::masks_ready()==masks);
    CHECK(lr::scan());
    settings_live::begin(false);
}
static void save(bool search,bool reward) {file.auto_search=search;file.auto_reward=reward;settings_live::apply(0);}
static bool now(const wchar_t *s,const wchar_t *k) {return settings_live::now(s,k);}
int main() {
    file.auto_search=file.auto_reward=file.speed_buttons=file.officer_filter=file.lord_change=file.battle_rules=true;
    // 1. first title visit: the last delegation key going off puts the original records back, the first one on brings ours
    boot();CHECK(autos(1));CHECK(side(0x301526D7u)==0);
    save(false,false);CHECK(autos(0) && !hooks_in() && auto_state==LAYOUT_STATE_REMOVED);
    save(true,true);CHECK(autos(1) && mod_features.auto_search && mod_features.auto_reward);
    CHECK(uses_logged!=0);
    // 2. later visits with no screen of the group alive: one key alone moves nothing, the last one does (the user's case, 2026-12-15 23:00)
    settings_live::title_visits=2;CHECK(now(L"game_flow",L"auto_search") && now(L"game_flow",L"speed_buttons"));
    save(false,true);CHECK(autos(1) && !mod_features.auto_search && mod_features.auto_reward);
    save(false,false);CHECK(autos(0) && !hooks_in());
    save(false,true);CHECK(autos(1) && mod_features.auto_reward && !mod_features.auto_search);
    save(true,true);CHECK(autos(1));
    // 3. the game still holds one record (a reference, or only its data until the loader drops it): both keys wait, one alone may go
    for(int c=0;c<2;++c) {
        use(0x036BB544u,c==0?1:0,true);
        CHECK(!now(L"game_flow",L"auto_search") && settings_live::later(L"game_flow",L"auto_search"));
        save(false,false);CHECK(autos(1) && mod_features.auto_search && mod_features.auto_reward);
        save(true,false);CHECK(autos(1) && mod_features.auto_search && !mod_features.auto_reward);
        save(true,true);CHECK(autos(1) && mod_features.auto_reward);
    }
    use(0x036BB544u,0,false);CHECK(now(L"game_flow",L"auto_search"));
    // an entry table that cannot be read never moves a record after the first visit
    put32(g_manager,0x144,0);CHECK(!now(L"game_flow",L"speed_buttons"));settings_live::title_visits=1;CHECK(now(L"game_flow",L"speed_buttons"));
    put32(g_manager,0x144,50);settings_live::title_visits=2;
    // 4. hooks that do not come out: the keys stay on and so do our records
    sync_ok=false;save(false,false);CHECK(autos(1) && mod_features.auto_search && mod_features.auto_reward);sync_ok=true;save(true,true);
    // 5. hooks that do not go in: no picture without its hooks
    save(false,false);CHECK(autos(0));auto_state=LAYOUT_STATE_REFUSED;
    save(true,true);CHECK(autos(0) && !mod_features.auto_search && !mod_features.auto_reward);
    auto_state=LAYOUT_STATE_REMOVED;save(true,true);CHECK(autos(1) && hooks_in());
    // 6. the list window's record stays ours, also while the game keeps it (8A9140); the panel records move
    use(0xA3B4A82Eu,1,true);CHECK(now(L"officer_ui",L"officer_filter"));
    file.officer_filter=false;settings_live::apply(0);CHECK(side(0xA3B4A82Eu)==1 && side(0xA8EDFDA8u)==0 && side(0x52337EC8u)==0 && !mod_features.officer_filter);
    file.officer_filter=true;settings_live::apply(0);CHECK(side(0xA3B4A82Eu)==1 && side(0xA8EDFDA8u)==1 && mod_features.officer_filter);
    // 7. single-key groups: speed (popup and HUD), lord, the preset rows of the rule settings window
    file.speed_buttons=file.lord_change=file.battle_rules=false;settings_live::apply(0);
    CHECK(side(0x40F993CEu)==0 && side(0x454A1BCCu)==0 && side(0xD8913AB2u)==1 && side(0xDA74DA9Fu)==0 && autos(1));   // the footer never moves (refactor1214-19)
    file.speed_buttons=file.lord_change=file.battle_rules=true;settings_live::apply(0);
    CHECK(side(0x40F993CEu)==1 && side(0x454A1BCCu)==1 && side(0xD8913AB2u)==1 && side(0xDA74DA9Fu)==1 && side(0x301526D7u)==0);
    // 8. off at the start: the start scan puts the original back, a later switch-on brings ours; the list record was never put back
    file.auto_search=file.auto_reward=file.officer_filter=false;boot();CHECK(autos(0) && side(0xA3B4A82Eu)==1 && side(0xA8EDFDA8u)==0);
    settings_live::title_visits=3;use(0xA3B4A82Eu,1,true);
    save(false,true);CHECK(autos(1) && mod_features.auto_reward && auto_state==LAYOUT_STATE_INSTALLED);
    file.officer_filter=true;settings_live::apply(0);CHECK(side(0xA8EDFDA8u)==1 && mod_features.officer_filter);
    // 9. records the installer never put in: the rules switch without them, a button group stays with the installer
    file.auto_search=true;boot(false);settings_live::title_visits=2;CHECK(now(L"battle_rules",L"battle_rules"));
    file.battle_rules=false;settings_live::apply(0);CHECK(!mod_features.battle_rules && side(0xDA74DA9Fu)==0);
    for(unsigned k=0;k<lr::record_count;++k)if(lr::records[k].group==lr::kAuto)lr::records[k].found=false;
    CHECK(!now(L"game_flow",L"auto_search") && !settings_live::later(L"game_flow",L"auto_search"));
    // 9b. hireadv1218-20: 등용 조언 (recruit) and its parent, the report (advisor_briefing); load_mod_features gives recruit = parent && key
    for(int round=0;round<2;++round) {
        file.advisor_briefing=file.recruit=round==0;boot();settings_live::title_visits=2;
        const auto set=[&](bool report,bool advice){file.advisor_briefing=report;file.recruit=report && advice;recruit_syncs=0;settings_live::apply(0);};
        set(true,true);CHECK(mod_features.advisor_briefing && mod_features.recruit && recruit_syncs==(round?1u:0u));
        set(true,false);CHECK(mod_features.advisor_briefing && !mod_features.recruit && recruit_syncs==1);   // the child alone
        set(true,true);CHECK(mod_features.recruit && recruit_syncs==1);
        set(false,true);CHECK(!mod_features.advisor_briefing && !mod_features.recruit && recruit_syncs==1);   // the parent takes it along
        refuse_row="advisor_briefing";set(true,true);CHECK(!mod_features.advisor_briefing && !mod_features.recruit && !recruit_syncs);   // refused parent: no child
        refuse_row=nullptr;set(true,true);CHECK(mod_features.advisor_briefing && mod_features.recruit);
    }
    file.advisor_briefing=file.recruit=false;
    // 10. the combat module has the same table and no screens: its copies follow the file, held by nothing
    boot();settings_live::record_allowed=nullptr;settings_live::record_set=nullptr;settings_live::record_known=nullptr;settings_live::title_visits=2;
    save(false,false);CHECK(!mod_features.auto_search && !mod_features.auto_reward && !settings_live::later(L"game_flow",L"auto_search"));
    file.speed_buttons=false;file.battle_rules=true;settings_live::apply(0);CHECK(!mod_features.speed_buttons && mod_features.battle_rules && autos(1));
    // 11. refactor1214-19 (user 2026-12-16 「매번 재시작했어」): the prepare hooks are in and the game keeps the records after a game was
    // played. Every key of the three groups still switches at the title, both ways, and the next screen built follows it.
    settings_live::record_allowed=nullptr;file.auto_search=file.auto_reward=file.speed_buttons=file.officer_filter=file.lord_change=file.battle_rules=true;
    boot(true,true);settings_live::title_visits=2;
    for(unsigned k:{0x40F993CEu,0x454A1BCCu,0x24E16FBEu,0x036BB544u,0xD8913AB2u,0x4478851Eu,0x4ACE73EEu,0xA8EDFDA8u,0x52337EC8u})use(k,1,true);
    CHECK(now(L"game_flow",L"speed_buttons") && now(L"game_flow",L"auto_search") && now(L"game_flow",L"auto_reward") &&
          now(L"officer_ui",L"lord_change") && now(L"officer_ui",L"officer_filter"));
    auto popup=[] {return FakeLayout(12,{{0,284},{1,364}},284);};
    auto hud=[] {return FakeLayout(32,{{18,284},{19,364}},560);};
    const unsigned w160=(32u<<16)|160u,w240=(32u<<16)|240u,w284=(32u<<16)|284u,w364=(32u<<16)|364u;
    for(int round=0;round<2;++round) {
        {   // on: nothing is touched
            FakeLayout p=popup(),h=hud(),m(93),o(89);p.build(GA_1476F98);h.build(GA_14772C8);m.build(GA_13D9220);o.build(GA_13D9220);
            CHECK(!p.hidden() && p.width(0)==w284 && p.width(1)==w364 && p.own()==284 && !h.hidden() && h.width(18)==w284 && h.width(19)==w364 && h.own()==560);
            CHECK(!m.hidden() && !o.hidden());
        }
        save(false,true);{FakeLayout m(93);m.build(GA_13D9220);CHECK(!m.hidden() && !mod_features.auto_search && mod_features.auto_reward);}   // one delegation key is enough for the button
        save(false,false);file.speed_buttons=file.lord_change=file.officer_filter=false;settings_live::apply(0);
        CHECK(!mod_features.auto_search && !mod_features.auto_reward && !mod_features.speed_buttons && !mod_features.lord_change && !mod_features.officer_filter);
        CHECK(side(0x40F993CEu)==1 && side(0x454A1BCCu)==1 && side(0x24E16FBEu)==1 && side(0x036BB544u)==1 && side(0xD8913AB2u)==1 && side(0x4478851Eu)==0 && side(0x52337EC8u)==0);
        {   // off: the added nodes are hidden, the widened ones and the popup itself are as in the original
            FakeLayout p=popup(),h=hud(),m(93),o(89);p.build(GA_1476F98);h.build(GA_14772C8);m.build(GA_13D9220);o.build(GA_13D9220);
            CHECK(p.hidden()==4 && p.hidden_from(8,12)==4 && p.width(0)==w160 && p.width(1)==w240 && p.own()==160);
            CHECK(!h.hidden() && h.width(18)==w160 && h.width(19)==w240 && h.width(17)==((32u<<16)|99u) && h.own()==560);
            CHECK(m.hidden()==3 && m.hidden_from(90,93)==3 && o.hidden()==3 && o.hidden_from(86,89)==3);
            // the original's own layouts (another mod's record, an entry the installer put back) are left alone
            FakeLayout p8(8,{{0,160},{1,240}},160),h0(32,{{18,160},{19,240}},560),m90(90),o86(86);
            p8.build(GA_1476F98);h0.build(GA_14772C8);m90.build(GA_13D9220);o86.build(GA_13D9220);
            CHECK(!p8.hidden() && p8.own()==160 && h0.width(18)==w160 && !m90.hidden() && !o86.hidden());
        }
        file.speed_buttons=file.lord_change=file.officer_filter=true;save(true,true);
        CHECK(mod_features.speed_buttons && mod_features.lord_change && mod_features.officer_filter && mod_features.auto_search && side(0x4478851Eu)==1 && side(0x52337EC8u)==1);
    }
    // 12. off at the start: the records stay ours behind the hooks, so a switch-on after a game needs no restart; not ours = not masked
    file.auto_search=file.auto_reward=file.speed_buttons=file.lord_change=false;boot(true,true);
    CHECK(side(0x24E16FBEu)==1 && side(0x036BB544u)==1 && side(0x40F993CEu)==1 && side(0xD8913AB2u)==1 && side(0x4478851Eu)==0);
    settings_live::title_visits=2;use(0x036BB544u,1,true);use(0x40F993CEu,1,true);
    {FakeLayout m(93),p=popup();m.build(GA_13D9220);p.build(GA_1476F98);CHECK(m.hidden()==3 && p.hidden()==4);}
    file.speed_buttons=true;save(true,false);CHECK(mod_features.auto_search && mod_features.speed_buttons);
    {FakeLayout m(93),p=popup();m.build(GA_13D9220);p.build(GA_1476F98);CHECK(!m.hidden() && !p.hidden() && p.own()==284);}
    save(false,false);rec(0x036BB544u).found=false;{FakeLayout m(93);m.build(GA_13D9220);CHECK(!m.hidden());}rec(0x036BB544u).found=true;
    // 13. the hooks turn out refused at the late scan: the records go back to the original then, as before
    file.speed_buttons=false;boot(true,true);mask_state=LAYOUT_STATE_REFUSED;CHECK(lr::scan() && side(0x036BB544u)==0 && side(0x40F993CEu)==0 && side(0xD8913AB2u)==1);
    mask_state=LAYOUT_STATE_INSTALLED;settings_live::title_visits=2;use(0x036BB544u,1,true);CHECK(!now(L"game_flow",L"auto_search") && settings_live::later(L"game_flow",L"auto_search"));
    use(0x036BB544u,0,false);save(true,true);CHECK(autos(1));use(0x036BB544u,1,true);CHECK(now(L"game_flow",L"auto_search"));   // exchanged once, ours again: masked from now on
    // 14. the review's cases: a negative answer is a refusal too; a null next function = the original; a feature that gave way to another mod
    // gets its records put back at the start (never masked), the other group stays masked
    file.speed_buttons=true;boot(true,false,-3);CHECK(!lr::masks_in && side(0xD8913AB2u)==1 && side(0x40F993CEu)==1);
    file.speed_buttons=false;boot(true,false,-3);CHECK(side(0x40F993CEu)==0);
    file.speed_buttons=true;no_next=true;boot(true,true);{const unsigned was=chained;FakeLayout p=popup();p.build(GA_1476F98);CHECK(chained==was+1 && !wrong_original && !p.hidden());}no_next=false;
    for(int gone:{LAYOUT_STATE_YIELDED,LAYOUT_STATE_REFUSED}) {
        speed_state=gone;file.auto_search=file.auto_reward=false;boot(true,true);
        CHECK(side(0x40F993CEu)==0 && side(0x454A1BCCu)==0 && side(0x036BB544u)==1 && !lr::masks_ready(lr::kSpeed) && lr::masks_ready(lr::kAuto));
    }
    speed_state=LAYOUT_STATE_REMOVED;boot(true,true);CHECK(side(0x40F993CEu)==1);speed_state=LAYOUT_STATE_INSTALLED;   // the mod window's own off: masked
    // 15. refactor1214-59: the two rules folded into 컴퓨터 명품 자동 배분 (free gifts, horses first) ride with it, also when it was off at the
    // start; a key the row holds leaves them alone
    auto distribution=[](bool on) {file.awards_ai=file.awards_v16=file.awards_horse=on;};
    auto all=[](bool on) {return mod_features.awards_ai==on && mod_features.awards_v16==on && mod_features.awards_horse==on;};
    distribution(false);boot(true,true);CHECK(all(false));
    distribution(true);settings_live::apply(0);CHECK(all(true));
    distribution(false);settings_live::apply(0);CHECK(all(false));
    ready=false;distribution(true);settings_live::apply(0);CHECK(all(false));
    sync_ok=false;ready=true;settings_live::apply(0);CHECK(all(false));sync_ok=true;
    distribution(true);boot(true,true);CHECK(all(true));distribution(false);settings_live::apply(0);CHECK(all(false));
    distribution(true);settings_live::apply(0);CHECK(all(true));
    printf(failures?"settings live fixture: %d of %d checks failed\n":"settings live fixture: ok (%d failures, %d checks)\n",failures,checks);
    return failures?1:0;
}
