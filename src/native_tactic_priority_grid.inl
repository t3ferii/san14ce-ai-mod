// Tactic priority grid popup + per-officer 「출진 기억」 toggle: BEHAVIOUR ONLY (docs/TACTIC_PRIORITY_V2_PLAN.md 2, 3, 8, 9, 12).
// Included by native_tactic_priority.inl inside namespace tactic_priority, after publish/catalog and the state helpers (record_list, current_record).
// UI ownership (user 2026-11-07, docs/UI_RESOURCE_LIFECYCLE.md 10): SAN14_Layout.dll creates, positions, shows and destroys every UI object
// (popup frame/tabs/tiles/buttons, toggle, bottom-right button) through layout_client::ui_*; this file only supplies the descriptors (data),
// the labels, and what a click does. It never allocates, registers or destructs a game UI object. All calls run on the update-slot
// thread (grid::tick) or the leave hook; the original click callbacks only queue a node number.
//  Tiles are grouped (tp::build_tiles: unique / 아수라진.. / 분전.. / 매성.. / 철벽.. / 대갈.. / other, siege and naval tactics hidden), each group
//  starts a new row (tp::layout_groups). Mouse-over: the tactic description text is built here from the trait_hover column formatters
//  (docs/TRAIT_HOVER_TACTIC_TEXT.md, trait_hover_profile.h tables; feature depends on trait-hover, needs mod_features.tooltip_collab) and shown by
//  Layout (ui_tooltip, the balloon trait_hover builds). Live apply: every tile click publishes (units without 출진 기억 are recomputed).
//  Popup = Layout descriptor window (870410: type 8 frame, type 2 nodes turned into buttons by 92E430), activated with vt+0x38.
//  G2 (0086.c 868E00/8678B0/867C20/87A6D0): vt+0xD8 registers the child in the parent's pool, the parent destructor only orphans children;
//     our panes are therefore released by Layout BEFORE the original leave (ui_release: vt+0x40, vt+0x28(obj,next), vt[0](obj,1)).
//  Root cause of the local15 invisible toggle: the pane was never activated (vt+0x38 = 869210 registers it with the UI manager's lists).
namespace grid {
namespace {
const int kTabMartial=1,kTabIntellect=2,kHint=3,kTile0=4;
const int kGridTop=tp::kGridTopY,kButtonW=164,kButtonH=tp::kButtonRowH,kTabW=160,kTabH=64,kToggleW=200,kToggleH=64,kHintH=tp::kLineH,kButtonBottom=tp::kButtonBottomGap;
const int kImageId=0x2BA;   // plain panel image id the original descriptors use for size-only type 2 nodes (855EE0, 86E510)
const unsigned kTabNodeA=0x29,kTabNodeB=0x2B;   // original mode tabs of the sortie page (7D67E0)
const char *const kOwner="tactic_priority";
struct Desc {int type,x,y,w,h,r14,id,r1c;const wchar_t *text;int minus1,r2c;};
static_assert(sizeof(Desc)==0x30,"descriptor entry is 0x30 bytes");
Desc make_desc(int type,int x,int y,int w,int h,int id=0,const wchar_t *text=nullptr) {
    Desc d{};d.type=type;d.x=x;d.y=y;d.w=w;d.h=h;d.id=id;d.text=text;d.minus1=-1;return d;
}
struct Popup {
    Obj pane=nullptr,main=nullptr,tab_martial=nullptr,tab_intellect=nullptr;
    std::vector<Obj> tile;std::vector<int> ids;std::vector<unsigned> shown;
    int x=0,y=0,w=0,h=0;unsigned count=0,tiles=0;int officer=-1;   // officer: type of the current record's officer, 0 martial, 1 intellect, -1 none
    bool built=false,broken=false,open=false,dirty=false;
    int mode=0;tp::Settings draft;std::wstring before;Obj record=nullptr;
    unsigned page_visible[2]={0,0};
};
struct Toggle {Obj pane=nullptr,control=nullptr,tab=nullptr;bool built=false,flag=false;unsigned tries=0;unsigned person=0;int shown=-1;int enabled=-1;};
static Popup pop;
static Toggle tog;
static Obj grid_state;
static volatile bool open_requested;
static int pending[16];static unsigned pending_count;
static volatile LONG toggle_pending;
static unsigned cancel_guard,cancel_tail,page_check;
static bool fields_logged;
static wchar_t hint_text[96];
static std::wstring hover_text;static int hover_tile=-1;static bool hover_shown;static unsigned hover_logged;
enum Reason:unsigned {ByButton=1,ByCancel,ByRecord=4,ByLeave,ByFailure};
enum Skip:unsigned {SkipNoMain=1,SkipNoTabs,SkipNoUi,SkipNoRecord,SkipBuild};
void set_node_text(Obj layout,int node,const wchar_t *text) {layout_client::ui_node_text(layout,node,text);}
void set_button_text(Obj button,const wchar_t *text) {layout_client::ui_text(button,text);}
void set_visible(Obj layout,unsigned node,int on) {layout_client::ui_node_visible(layout,static_cast<int>(node),on);}
void show_object(Obj object,int on) {layout_client::ui_show(object,on);}
void select_radio(Obj radio,bool on) {layout_client::ui_select(radio,on?1:0);}
Obj node_control(Obj layout,unsigned node) {return static_cast<Obj>(layout_client::ui_node(layout,static_cast<int>(node)));}
// Original click callbacks (game thread): only remember which node was pressed (ctx = node number).
void __cdecl popup_clicked(void *,void *ctx) {
    if(pending_count<sizeof(pending)/sizeof(pending[0]))pending[pending_count++]=static_cast<int>(reinterpret_cast<intptr_t>(ctx));
}
void __cdecl toggle_clicked(void *,void *) {InterlockedExchange(&toggle_pending,1);}
Obj make_control(Obj pane,int node,int style,int kind,void (__cdecl *click)(void *,void *),void *ctx) {
    Obj control=static_cast<Obj>(layout_client::ui_button(pane,node,style,kind));
    if(control && click)layout_client::ui_click(control,click,ctx);
    return control;
}
// Visibility/alpha follow another object (Layout does the flag arithmetic); only asked when something differs.
void follow(Obj own,Obj source) {
    if(!own || !source)return;
    if(((dword(own,0x40)^dword(source,0x40))&0xBu)==0 && dword(own,0x30)==dword(source,0x30))return;
    layout_client::ui_follow(own,source);
}
std::vector<int> &ranked() {return pop.mode?pop.draft.intellect:pop.draft.martial;}
std::wstring tile_text(unsigned index) {
    const unsigned rank=tp::rank_of(ranked(),pop.ids[index]);
    std::wstring text=rank?std::to_wstring(rank)+L". ":std::wstring();
    return text+tactic_name(pop.ids[index]);
}
// Top hint node (type 1 at (377,18,w-416,28)): only "<type> N개 지정"; the rule text lives once, under the grid (user 2026-11-07).
void update_hint() {
    const wchar_t *type=pop.mode?L"지력형":L"무력형";
    wchar_t head[48];swprintf_s(head,L"%ls %u개 지정",type,static_cast<unsigned>(ranked().size()));
    wcsncpy_s(hint_text,head,_TRUNCATE);
    set_node_text(pop.pane,kHint,hint_text);
}
// Rewrites only the tiles whose rank changed (all of them after a mode change).
void refresh_tiles(bool force) {
    unsigned changed=0;
    for(unsigned i=0;i<pop.tiles;++i) {
        const unsigned rank=tp::rank_of(ranked(),pop.ids[i]);
        if(!force && rank==pop.shown[i])continue;
        pop.shown[i]=rank;set_button_text(pop.tile[i],tile_text(i).c_str());++changed;
    }
    update_hint();
    log_event("tactic_priority_tiles",changed,pop.mode,static_cast<unsigned>(ranked().size()));
}
void apply_mode_ids() {
    pop.ids=tp::tile_ids(tiles_for(pop.mode==0,catalog()));
}
void set_mode(int mode) {
    pop.mode=mode?1:0;apply_mode_ids();
    select_radio(pop.tab_martial,pop.mode==0);select_radio(pop.tab_intellect,pop.mode==1);
    refresh_tiles(true);
    log_event("tactic_priority_mode",pop.mode,static_cast<unsigned>(ranked().size()));
}
#ifndef NO_RUNTIME_LOG
// ---- diagnostics build only (user 2026-11-07: where static evidence is uncertain, the next in-game test settles it) ----
// Raw dword dumps. log_event prints unsigned decimals: army = (region<<16)|byte offset, value = dword at offset, hex = dword at offset+4.
// Regions: 1 state+0x470..0x4F0, 2 selected +0x4C0 row (0x94), 3 page(+0x490)+0x178..+0x20C, 4 *(state+0x488)+0x140..+0x150.
// Bounded: at most kProbeDumps dumps (about 58 lines each) per screen entry, one at entry and one per selection change (index or record pointer).
const unsigned kProbeDumps=10;
static unsigned probe_dumps;static int probe_index=-2;static Obj probe_record;
static bool probe_read(const void *from,unsigned *out,unsigned count) {
    __try {for(unsigned i=0;i<count;++i)out[i]=static_cast<const unsigned *>(from)[i];return true;}
    __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
static void dump_region(unsigned region,const void *base,unsigned bytes) {
    if(!base)return;
    unsigned words[40];unsigned count=bytes/4;if(count>40)count=40;
    if(!probe_read(base,words,count)) {log_event("tactic_priority_dump_fault",region);return;}
    for(unsigned i=0;i<count;i+=2)log_event("tactic_priority_dump",(region<<16)|(i*4),words[i],i+1<count?words[i+1]:0);
}
static void probe_state(Obj state) {
    if(!diagnostic_logging)return;
    const int index=static_cast<int>(dword(state,0x4E4));
    Obj record=current_record(state);
    if(index==probe_index && record==probe_record)return;   // two integer compares per frame
    probe_index=index;probe_record=record;
    if(probe_dumps>=kProbeDumps)return;
    ++probe_dumps;
    log_event("tactic_priority_dump_begin",probe_dumps,static_cast<unsigned>(index),static_cast<unsigned>(reinterpret_cast<uintptr_t>(record)));
    dump_region(1,state+0x470,0x80);
    dump_region(2,record,0x94);
    if(Obj page=pointer(state,0x490))dump_region(3,page+0x178,0x94);
    if(Obj tabs=pointer(state,0x488))dump_region(4,tabs+0x140,0x10);
}
// Button click (click thread, read only): everything open_popup looks at. bits: 1 main, 2 tabs, 4 +0x4B0, 8 current record, 16 broken, 32 open, 64 built, 128 state known.
static void probe_click() {
    if(!diagnostic_logging)return;
    Obj state=grid_state;
    unsigned bits=0;int index=-1;Obj record=nullptr;
    if(state) {
        bits=128|(pointer(state,0x470)?1u:0u)|(pointer(state,0x488)?2u:0u)|(pointer(state,0x4B0)?4u:0u);
        index=static_cast<int>(dword(state,0x4E4));record=current_record(state);
    }
    if(record)bits|=8;
    if(pop.broken)bits|=16;
    if(pop.open)bits|=32;
    if(pop.built)bits|=64;
    log_event("tactic_priority_click_probe",bits,static_cast<unsigned>(index),static_cast<unsigned>(reinterpret_cast<uintptr_t>(record)));
}
static void probe_toggle(Obj pane,Obj control,Obj parent) {
    if(!diagnostic_logging)return;
    log_event("tactic_priority_toggle_probe",1,dword(pane,0x30),dword(pane,0x40));                       // pane alpha, flags
    log_event("tactic_priority_toggle_probe",2,dword(pane,0x20),dword(pane,0x24));                       // pane position
    log_event("tactic_priority_toggle_probe",3,static_cast<unsigned>(reinterpret_cast<uintptr_t>(pointer(pane,8))),
              static_cast<unsigned>(reinterpret_cast<uintptr_t>(parent)));                                // pane parent field (+8) vs the main layout
    log_event("tactic_priority_toggle_probe",4,parent?dword(parent,0x30):0,parent?dword(parent,0x40):0);   // parent alpha, flags
    log_event("tactic_priority_toggle_probe",5,dword(control,0x20),dword(control,0x24));                 // control position
    log_event("tactic_priority_toggle_probe",6,dword(control,0x30),dword(control,0x40));                 // control alpha, flags
}
#else
static void probe_state(Obj) {}
static void probe_click() {}
static void probe_toggle(Obj,Obj,Obj) {}
#endif
// ---- mouse-over description (problem 6): text from the game's own tactic list columns, shown by Layout ----
bool tip_fields(Obj entry,const wchar_t *caption[thp::kTacticFields],const wchar_t *value[thp::kTacticFields]) {
    __try {
        for(unsigned k=0;k<thp::kTacticFields;++k) {
            caption[k]=fn<const wchar_t *(__fastcall *)(unsigned)>(GA(GA_30F010))(thp::tactic_caption_id(k));
            value[k]=fn<const wchar_t *(__fastcall *)(Obj)>(thp::tactic_func_rva(k))(entry);
        }
        return true;
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
std::wstring tile_tip(int id) {
    if(id==tp::kUnique || id<1 || id>200)return std::wstring();
    Obj entry=table(0x774D0,static_cast<unsigned>(id),200);
    if(!valid(entry))return std::wstring();
    const wchar_t *caption[thp::kTacticFields]={},*value[thp::kTacticFields]={};
    if(!tip_fields(entry,caption,value))return std::wstring();
    return thp::with_written(host_links::written_tactic(static_cast<unsigned>(id)),thp::compose_tactic_text(caption,value));   // te1223
}
bool mouse_position(int &px,int &py) {
    __try {
        Obj input=fn<Obj(__fastcall *)()>(GA(GA_111F0))();
        if(!input)return false;
        px=*reinterpret_cast<int *>(input+0x34);py=*reinterpret_cast<int *>(input+0x38);
        return true;
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
thp::WidgetView view_of(const void *w) {
    const unsigned char *p=static_cast<const unsigned char *>(w);
    thp::WidgetView v;
    v.width=*reinterpret_cast<const int *>(p+0x28);v.height=*reinterpret_cast<const int *>(p+0x2C);
    v.flags=*reinterpret_cast<const unsigned *>(p+0x40);
    v.ox=*reinterpret_cast<const int *>(p+0x20);v.oy=*reinterpret_cast<const int *>(p+0x24);
    v.parent=*reinterpret_cast<void *const *>(p+8);
    return v;
}
int tile_under(int px,int py) {
    for(unsigned i=0;i<pop.tiles;++i)
        if(pop.tile[i] && thp::contains(pop.tile[i],px,py,false,view_of))return static_cast<int>(i);
    return -1;
}
// Called every frame while the popup is open (inside the Layout scope). Hit tests only when the mouse moved.
void hover_tick() {
    if(!mod_features.tooltip_collab || !pop.built)return;   // trait-hover feature (tooltip_collab) off: no tooltip, nothing else changes
    static int last_x=-1,last_y=-1;
    int px=0,py=0;
    if(!mouse_position(px,py))return;
    if(px!=last_x || py!=last_y || (hover_tile<0 && hover_shown)) {
        last_x=px;last_y=py;
        const int tile=tile_under(px,py);
        if(tile!=hover_tile) {
            hover_tile=tile;
            hover_text.clear();
            if(tile>=0)hover_text=tile_tip(pop.ids[static_cast<unsigned>(tile)]);
            if(hover_logged<8 && tile>=0) {
                ++hover_logged;
                log_event("tactic_priority_tooltip",1,static_cast<unsigned>(pop.ids[static_cast<unsigned>(tile)]),static_cast<unsigned>(hover_text.size()));   // stage 1: text length (0 = none)
            }
        }
    }
    if(hover_tile>=0 && !hover_text.empty()) {
        const int r=layout_client::ui_tooltip(hover_text.c_str());
        if(r<0 && hover_logged<16) {++hover_logged;log_event("tactic_priority_tooltip",2,0,0);}
        hover_shown=r>=0;
    }
    else if(hover_shown) {layout_client::ui_tooltip(nullptr);hover_shown=false;}
}
bool build_popup(Obj state) {
    COST_SCOPE("tactic_priority_popup_build");
    LARGE_INTEGER begin,end,freq;QueryPerformanceCounter(&begin);
    Obj main=pointer(state,0x470);
    if(!main)return false;
    // Anchor: the right window rectangle. 1) page 0x490 position 2) left tab minus its frame margin 3) screen centre.
    int x=0,y=0,source=3;
    Obj page=pointer(state,0x490),tab=node_control(main,kTabNodeA);
    auto sane=[](int a,int b) {return a>=0 && a<=1920 && b>=0 && b<=1080;};
    if(page && sane(static_cast<int>(dword(page,0x20)),static_cast<int>(dword(page,0x24)))) {x=static_cast<int>(dword(page,0x20));y=static_cast<int>(dword(page,0x24));source=1;}
    else if(tab && sane(static_cast<int>(dword(tab,0x20))-tp::kMargin,static_cast<int>(dword(tab,0x24)))) {x=static_cast<int>(dword(tab,0x20))-tp::kMargin;y=static_cast<int>(dword(tab,0x24));source=2;}
    log_event("tactic_priority_popup_anchor",source,static_cast<unsigned>(x),static_cast<unsigned>(y));
    // Original right window width: ~1094 when it starts near x=786, ~954 near x=835.
    const int base_w=(source==3 || x<810)?1094:954;
    pop.mode=0;
    const std::vector<tp::Tile> tile_list=tiles_for(true,catalog());
    pop.ids=tp::tile_ids(tile_list);
    std::vector<unsigned> groups;for(const auto &t:tile_list)groups.push_back(t.group);
    const unsigned tiles=static_cast<unsigned>(pop.ids.size());
    const tp::Grid layout=tp::layout_groups(groups,base_w);
    const int w=layout.w;
    const int frame_h=tp::frame_height(layout.h);   // grows with the grid; the original window height is the minimum
    if(frame_h>tp::kFrameMinH)log_event("tactic_priority_grid_overflow",static_cast<unsigned>(layout.h),tiles,static_cast<unsigned>(frame_h));
    if(source==3){x=(1920-w)/2;y=(1080-frame_h)/2;}
    if(x<0)x=0;
    if(y+frame_h>1080)y=(std::max)(0,1080-frame_h);
    log_event("tactic_priority_popup_rect",static_cast<unsigned>(x),static_cast<unsigned>(y),(static_cast<unsigned>(w)<<16)|static_cast<unsigned>(frame_h));
    std::vector<Desc> desc;
    desc.push_back(make_desc(8,0,0,w,frame_h));
    desc.push_back(make_desc(2,tp::kMargin,0,kTabW,kTabH,kImageId));
    desc.push_back(make_desc(2,tp::kMargin+154,0,kTabW,kTabH,kImageId));
    desc.push_back(make_desc(1,377,18,w-416,28,0,L" "));
    for(const auto &cell:layout.cells)desc.push_back(make_desc(2,cell.x,kGridTop+cell.y,layout.tile_w,layout.tile_h,kImageId));
    const int button_y=frame_h-kButtonH-kButtonBottom,close_x=w-tp::kMargin-kButtonW;
    desc.push_back(make_desc(2,close_x-2*(kButtonW+12),button_y,kButtonW,kButtonH,kImageId));
    desc.push_back(make_desc(2,close_x-(kButtonW+12),button_y,kButtonW,kButtonH,kImageId));
    desc.push_back(make_desc(2,close_x,button_y,kButtonW,kButtonH,kImageId));
    const int kReset=kTile0+static_cast<int>(tiles),kDefaults=kReset+1,kClose=kReset+2,kRule=kReset+3,kPolicy=kReset+4;
    const int hint_y=kGridTop+layout.h+tp::kBlockGap;   // two full-width lines under the grid, above the button row (everything fits at once, no paging)
    desc.push_back(make_desc(1,tp::kMargin,hint_y,w-2*tp::kMargin,kHintH,0,L" "));
    desc.push_back(make_desc(1,tp::kMargin,hint_y+kHintH+tp::kLineGap,w-2*tp::kMargin,kHintH,0,L" "));
    if(hint_y+2*kHintH+tp::kLineGap>button_y)log_event("tactic_priority_hint_overlap",static_cast<unsigned>(hint_y),static_cast<unsigned>(button_y),0);
    pop.count=static_cast<unsigned>(desc.size());pop.tiles=tiles;
    log_event("tactic_priority_popup_build",1,pop.count,tiles?1u:0u);
    Obj pane=static_cast<Obj>(layout_client::ui_window(main,x,y,w,frame_h,desc.data(),static_cast<int>(desc.size())));
    log_event("tactic_priority_popup_build",2,pop.count,pane?1u:0u);
    if(!pane)return false;
    pop.pane=pane;   // owned and released by Layout (ui_release)
    pop.tab_martial=make_control(pane,kTabMartial,9,1,&popup_clicked,reinterpret_cast<void *>(static_cast<intptr_t>(kTabMartial)));
    pop.tab_intellect=make_control(pane,kTabIntellect,10,1,&popup_clicked,reinterpret_cast<void *>(static_cast<intptr_t>(kTabIntellect)));
    log_event("tactic_priority_popup_build",3,pop.count,pop.tab_martial && pop.tab_intellect?1u:0u);
    if(!pop.tab_martial || !pop.tab_intellect)return false;
    set_node_text(pane,kTabMartial,L"무력형");set_node_text(pane,kTabIntellect,L"지력형");
    const int line_w=w-2*tp::kMargin;
    set_node_text(pane,kRule,tp::fit_hint({L"무력≥지력→무력형 / 지력>무력→지력형 · 누른 순서가 우선순위, 다시 누르면 해제",L"무력≥지력→무력형 / 지력>무력→지력형 · 누른 순서가 우선순위",L"누른 순서가 우선순위"},line_w).c_str());
    set_node_text(pane,kPolicy,tp::fit_hint({L"지정한 전법만 순서대로 최대 3개, 지정 없으면 원작대로 · 출진 기억 켠 무장은 기억한 진형·전법 그대로",L"지정한 전법만 순서대로 최대 3개, 지정 없으면 원작대로"},line_w).c_str());
    pop.tile.assign(tiles,nullptr);pop.shown.assign(tiles,~0u);
    bool tiles_ok=true;
    for(unsigned i=0;i<tiles;++i) {
        const int node=kTile0+static_cast<int>(i);
        Obj button=make_control(pane,node,3,0,&popup_clicked,reinterpret_cast<void *>(static_cast<intptr_t>(node)));
        if(!button){tiles_ok=false;break;}
        pop.tile[i]=button;
    }
    log_event("tactic_priority_popup_build",4,tiles,tiles_ok?1u:0u);
    if(!tiles_ok)return false;
    const struct {int node;const wchar_t *text;} buttons[]={{kReset,L"초기화"},{kDefaults,L"기본값"},{kClose,L"닫기"}};
    bool buttons_ok=true;
    for(const auto &b:buttons) {
        Obj button=make_control(pane,b.node,3,0,&popup_clicked,reinterpret_cast<void *>(static_cast<intptr_t>(b.node)));
        if(!button){buttons_ok=false;break;}
        set_button_text(button,b.text);
    }
    log_event("tactic_priority_popup_build",5,3,buttons_ok?1u:0u);
    if(!buttons_ok)return false;
    // vt+0x38: register with the UI manager (every native layout does this once its controls exist); then visible like the main layout.
    // b0f820e (local16): activate outside log_event; release builds drop log arguments, so the call never ran.
    const int activated=layout_client::ui_activate(pane);
    log_event("tactic_priority_popup_build",7,static_cast<unsigned>(activated),dword(pane,0x40));
    follow(pane,main);
    pop.main=main;pop.x=x;pop.y=y;pop.w=w;pop.h=frame_h;pop.built=true;
    QueryPerformanceCounter(&end);QueryPerformanceFrequency(&freq);
    log_event("tactic_priority_popup_build",6,pop.count,static_cast<unsigned>((end.QuadPart-begin.QuadPart)*1000000/freq.QuadPart));   // microseconds
    log_event("tactic_priority_popup_vis",0,dword(pane,0x30),dword(pane,0x40));
    return true;
}
bool save_draft() {
    wchar_t path[MAX_PATH];
    if(!mod_ini_path(path,L"기능설정.ini"))return false;
    return tactic_priority_io::save_profile(path,pop.before,tactic_priority_io::to_wide(tp::encode(pop.draft)));
}
void hide_originals(Obj state) {
    Obj main=pointer(state,0x470);
    set_visible(main,kTabNodeA,0);set_visible(main,kTabNodeB,0);
    if(tog.built)show_object(tog.pane,0);
    for(unsigned i=0;i<2;++i)if(Obj page=pointer(state,i?0x498:0x490)) {
        pop.page_visible[i]=dword(page,0x40)&1;
        show_object(page,0);   // vt+0xC8 and 8741D0 are the same function (876580)
    }
}
void skipped(unsigned reason,unsigned a=0,unsigned b=0) {log_event("tactic_priority_open_skipped",reason,a,b);}
bool learn_open();   // sortie 「전법 추가」 popup (below)
void open_popup(Obj state) {
    if(pop.broken || pop.open || learn_open())return;
    // +0x4B0 is NOT a modal flag (CStrategyUnitMakeState+0x4B0 is a persistent confirm dialog the leave destroys, 7DC200; the original update
    // only returns while it is the active layout, 7E18E0 -> 870ED0). It is logged but never gates the popup.
    Obj main=pointer(state,0x470),tabs=pointer(state,0x488);
    if(!main) {skipped(SkipNoMain);return;}
    if(!tabs) {skipped(SkipNoTabs);return;}
    Obj record=current_record(state);
    if(!record) {skipped(SkipNoRecord,dword(state,0x4E4));return;}
    layout_client::UiScope scope(kOwner);
    if(!scope.ok) {skipped(SkipNoUi);return;}
    if(!pop.built) {
        if(!build_popup(state)) {pop.broken=true;skipped(SkipBuild,pop.count);log_event("tactic_priority_popup_broken",pop.count,0,0);return;}
    }
    AcquireSRWLockShared(&settings_lock);pop.draft=settings;ReleaseSRWLockShared(&settings_lock);
    {   // siege and naval ids are not ranked any more: strip them from an older profile (saved with the next change)
        const auto ids=catalog();
        const size_t before_m=pop.draft.martial.size(),before_i=pop.draft.intellect.size();
        pop.draft.martial=visible_ranked(pop.draft.martial,true,ids);pop.draft.intellect=visible_ranked(pop.draft.intellect,false,ids);
        pop.dirty=before_m!=pop.draft.martial.size() || before_i!=pop.draft.intellect.size();
    }
    wchar_t path[MAX_PATH];pop.before=mod_ini_path(path,L"기능설정.ini")?tactic_priority_io::read_profile(path):std::wstring();
    pop.record=record;
    int mode=0;
    Obj person=table(0x158,record_person(record),6000);
    pop.officer=-1;
    if(valid(person)) {mode=tp::martial(fn<int(__fastcall *)(Obj,unsigned,unsigned)>(GA(GA_231770))(person,1,0xFFF),
                                        fn<int(__fastcall *)(Obj,unsigned,unsigned)>(GA(GA_231770))(person,2,0xFFF))?0:1;pop.officer=mode;}
    hide_originals(state);
    show_object(pop.pane,1);follow(pop.pane,main);
    log_event("tactic_priority_popup_vis",1,dword(pop.pane,0x30),dword(pop.pane,0x40));
    log_event("tactic_priority_popup_vis",2,dword(main,0x30),dword(main,0x40));
    set_mode(mode);
    pop.open=true;
    log_event("tactic_priority_popup_open",static_cast<unsigned>(mode),static_cast<unsigned>(ranked().size()));
}
void close_popup(Obj state,unsigned reason) {
    if(!pop.open)return;
    pop.open=false;
    if(pop.dirty) {
        if(save_draft())log_event("tactic_priority_saved",generation);
        else log_event("tactic_priority_save_failed",reason);
        pop.dirty=false;
    }
    log_event("tactic_priority_popup_close",reason);
    if(hover_shown) {layout_client::ui_tooltip(nullptr);hover_shown=false;hover_tile=-1;}
    if(pop.pane)show_object(pop.pane,0);
    Obj main=pointer(state,0x470);
    if(main && reason!=ByLeave) {
        set_visible(main,kTabNodeA,1);set_visible(main,kTabNodeB,1);
        if(tog.built)show_object(tog.pane,1);
        refresh_tabs(state,2);
        page_check=2;
    }
    if(reason==ByCancel)cancel_guard=1;
}
void handle_click(Obj state,int node) {
    COST_SCOPE("tactic_priority_click");
    if(!pop.open) {log_event("tactic_priority_leak",1,static_cast<unsigned>(node),0);return;}
    const int reset_node=kTile0+static_cast<int>(pop.tiles),defaults_node=reset_node+1,close_node=reset_node+2;
    if(node==kTabMartial || node==kTabIntellect) {set_mode(node==kTabIntellect);return;}
    if(node>=kTile0 && node<reset_node) {
        const unsigned index=static_cast<unsigned>(node-kTile0);
        if(!tp::toggle_rank(ranked(),pop.ids[index],pop.ids))return;
        log_event("tactic_priority_tile",static_cast<unsigned>(pop.ids[index]),tp::rank_of(ranked(),pop.ids[index]),pop.mode);
    }
    else if(node==reset_node)tp::clear(ranked());
    else if(node==defaults_node)ranked()=visible_ranked(tp::preset(pop.mode==0,catalog()),pop.mode==0,catalog());
    else if(node==close_node) {close_popup(state,ByButton);return;}
    else return;
    pop.dirty=true;refresh_tiles(false);publish(pop.draft);   // live: the apply loop recomputes units without the remember flag (tactic_priority_live_apply)
}
// 「전법 우선순위」 button, bottom-right (user 2026-11-22): moved out of the footer where it overlapped another mod's footer buttons,
// first next to the 「출진부대설정」 title (440,23, "어색하다"), then right under the ambush 「군사제안수행」 toggle (native_ambush.inl:
// 1560..1880 x 954..1018, shown only with ready tickets) with the same left edge and width; fixed even when that toggle is absent.
// 1024..1072 leaves 8 px to the 1080 bottom. Identifiers/logs keep the "head" name of the first placement.
// One-node Layout pane like the toggle, the popup's own text button style (style 3, kind 0); it follows the main layout's visibility.
const int kHeadX=1920-320-40,kHeadY=1080-62+6,kHeadW=320,kHeadH=48;   // = ambush x, ambush bottom (1018) + 6
struct HeadButton {Obj pane=nullptr,control=nullptr,main=nullptr;bool built=false;unsigned tries=0;};
static HeadButton head;
void __cdecl head_clicked(void *,void *) {open_requested=true;log_event("tactic_priority_click");probe_click();}
void build_head(Obj state) {
    Obj main=pointer(state,0x470);
    if(!main || ++head.tries>600)return;
    layout_client::UiScope scope("tactic_priority");   // = kOwner, written out so gen_module_manifests lists the module's UI owner (the footer button did)
    if(!scope.ok) {head.tries=601;log_event("tactic_priority_head_built",0,3,0);return;}
    Desc desc=make_desc(2,0,0,kHeadW,kHeadH,kImageId);
    Obj pane=static_cast<Obj>(layout_client::ui_window(main,kHeadX,kHeadY,kHeadW,kHeadH,&desc,1));
    if(!pane) {head.tries=601;log_event("tactic_priority_head_built",0,1,0);return;}
    Obj control=make_control(pane,0,3,0,&head_clicked,nullptr);
    if(!control) {head.pane=pane;head.tries=601;log_event("tactic_priority_head_built",0,2,0);return;}   // Layout releases the pane at leave
    set_button_text(control,L"전법 우선순위");
    const int activated=layout_client::ui_activate(pane);
    follow(pane,main);
    head.pane=pane;head.control=control;head.main=main;head.built=true;
    // Placement check for the next in-game test (user: move it if it overlaps): wanted rect, pane and control positions, main position.
    log_event("tactic_priority_head_built",1,(static_cast<unsigned>(kHeadX)<<16)|static_cast<unsigned>(kHeadY),(static_cast<unsigned>(kHeadW)<<16)|static_cast<unsigned>(kHeadH));
    log_event("tactic_priority_head_rect",1,dword(pane,0x20),dword(pane,0x24));         // 1 pane, 2 control, 3 main layout: x, y
    log_event("tactic_priority_head_rect",2,dword(control,0x20),dword(control,0x24));
    log_event("tactic_priority_head_rect",3,dword(main,0x20),dword(main,0x24));
    log_event("tactic_priority_head_vis",dword(pane,0x40),dword(control,0x40),static_cast<unsigned>(activated&0xFF));
}
// Remember toggle: one-node Layout pane right of the second tab, a radio (style 10) following the tab visibility.
void build_toggle(Obj state) {
    COST_SCOPE("tactic_priority_toggle_sync");
    Obj main=pointer(state,0x470);
    if(!main || ++tog.tries>600)return;
    Obj tab=node_control(main,kTabNodeB);
    if(!tab)return;
    const int x=static_cast<int>(dword(tab,0x20))+154,y=static_cast<int>(dword(tab,0x24));
    if(x<0 || x>1920 || y<0 || y>1080) {tog.tries=601;log_event("tactic_priority_toggle_built",0,static_cast<unsigned>(x),static_cast<unsigned>(y));return;}
    layout_client::UiScope scope(kOwner);
    if(!scope.ok) {tog.tries=601;log_event("tactic_priority_toggle_built",0,3,0);return;}
    std::vector<Desc> desc{make_desc(2,0,0,kToggleW,kToggleH,kImageId)};
    Obj pane=static_cast<Obj>(layout_client::ui_window(main,x,y,kToggleW,kToggleH,desc.data(),1));
    if(!pane) {tog.tries=601;log_event("tactic_priority_toggle_built",0,1,0);return;}
    Obj control=make_control(pane,0,10,1,&toggle_clicked,nullptr);
    if(!control) {   // never leave a half-built pane: Layout removes it with the original sequence at leave
        tog.pane=pane;tog.tries=601;log_event("tactic_priority_toggle_built",0,2,0);return;
    }
    const int activated=layout_client::ui_activate(pane);
    follow(pane,tab);
    tog.pane=pane;tog.control=control;tog.tab=tab;tog.built=true;tog.shown=-1;
    log_event("tactic_priority_toggle_built",1,static_cast<unsigned>(x),static_cast<unsigned>(y));
    log_event("tactic_priority_toggle_vis",dword(pane,0x40),dword(control,0x40),dword(tab,0x40));   // pane/control/tab visibility bits after build
    log_event("tactic_priority_toggle_vis",0x100u|static_cast<unsigned>(activated&0xFF),dword(pane,0x30),GetCurrentThreadId());
    probe_toggle(pane,control,main);
}
// Wanted label state from the current record (pure reads): 2 = no officer, 1 = flag on, 0 = flag off.
void sync_toggle(Obj state,bool &work) {
    if(!tog.built)return;
    Obj tab=tog.tab;
    if(tab && (((dword(tog.pane,0x40)^dword(tab,0x40))&0xBu) || dword(tog.pane,0x30)!=dword(tab,0x30)))work=true;
    Obj record=current_record(state);
    const unsigned person=record?record_person(record):0;
    const bool flag=person && person<tactic_memory::MaxPeople && tactic_memory_flag(person);
    const int want=person?(flag?1:0):2;
    if(want!=tog.shown)work=true;
    else if(person && ((dword(tog.control,0x198)!=0)!=flag))work=true;
}
void apply_toggle(Obj state) {
    follow(tog.pane,tog.tab);
    Obj record=current_record(state);
    const unsigned person=record?record_person(record):0;
    const bool flag=person && person<tactic_memory::MaxPeople && tactic_memory_flag(person);
    const int want=person?(flag?1:0):2;   // 2 = no officer
    if(want!=tog.shown) {
        tog.shown=want;tog.person=person;tog.flag=flag;
        set_node_text(tog.pane,0,L"출진 기억");   // local492 (user 「[켬 끔] 이거 글자 지워주고 어차피 누르면 토글로 알아볼 수 있으니까」): the radio shows on/off
        select_radio(tog.control,flag);
        log_event("tactic_priority_toggle_sync",person,static_cast<unsigned>(want),0);
    }
    const int usable=person?1:0;   // no officer in the record (empty unit, add slot, no units): dimmed and not clickable
    if(usable!=tog.enabled) {
        tog.enabled=usable;
        const int r=layout_client::ui_enable(tog.control,usable);
        log_event("tactic_priority_toggle_enable",static_cast<unsigned>(usable),r<0?0u:1u,dword(tog.control,0x40));
    }
    else if(person && ((dword(tog.control,0x198)!=0)!=flag))select_radio(tog.control,flag);   // the radio may flip itself on a click
}
void run_toggle(Obj state) {
    Obj record=current_record(state);
    const unsigned person=record?record_person(record):0;
    if(!person || person>=tactic_memory::MaxPeople)return;
    const bool on=!tactic_memory_flag(person);
    tactic_memory_set_flag(person,on);
    log_event("tactic_priority_toggle",person,on?1u:0u,0);
    if(on)forget(record);   // next apply: restore the remembered formation and tactics at once
    tog.shown=-1;
}
// ---- 「전법 추가」: learn tactics in the sortie screen (user ui1209-99 「출진하기 전에 전법을 배울 수 있었으면 … 명령서가 물론 원작처럼 차감되고
// 우리 모드처럼 여러 전법도 배울 수 있어야 해」, ui1209-100 「명령서 여유가 있는만큼만」, ui1209-104 「빈전법 슬롯에 원작 전법습득 자리처럼」,
// ui1209-102 「전법편의성모드키에 합쳐줘」 = drag_learn; docs/SORTIE_LEARN.md) ----
// Page +0x490 (7D4FE0) holds the officer's ten tactic cells at +0x290 (84D9D0, positions from layout nodes 0x5B.., five per row); 7F9170 fills
// them with 22BD60(officer, i) in slot order, so the first empty cell is cell slots_used(officer). The button is a one-node pane over that cell,
// a child of the page: the page activation (868F90) activates its children after itself, so a tab change never draws the page over it
// (local496 lesson: whatever is activated last is drawn on top). It opens a book picker (Layout descriptor window like the grid popup); the
// chosen books are learned with the original learning function 1F18E0{officer, book, 0, 22E450(officer)} only, which takes the book and
// [1A4B5CC] orders itself. Orders left = 230270(source)+0x14 minus what this sortie spends from the same pool at departure (1EDC30: one per
// unit of that corps, world+0xE0D0[person+0xE0]; 201C20: [1A4B4E8] once when state+0x538 == 2). Learned tactics go into empty unit tactic slots
// of the page buffer when the formation can use them, then the page is refreshed the way its own callbacks do (800B00: 7F9170 + event 0).
// Node numbers count the type-8 frame entry as node 0 (grid popup: kTabMartial=1). local497 used 0-based numbers: the title went to the
// frame, every control one entry early (user 2026-12-09: 습득 in the tile area, a blank button right of 닫기, text over the books).
// local501 (user 2026-12-09 「제외무장 제외도시 그리고 무장검색기 잘만들었잖아 또 왜 바보가 됐어」): the window is a list_re copy in the
// ScreenLayout bank (tools/build_native_panels.py LEARN_PRESETS, UI_ADD_GUIDE §7) like the 제외 무장 pick window: opaque original frame,
// caption / text records, six runs of five original radio segments (0x12 / 0x13 / 0x14 kind 1, ui_select = orange), standard buttons.
// The descriptor window of local497~500 drew a see-through panel and tab-skin tiles with faint text.
static const char kLearnName[]="11_01_05_00_info_area0_en";
const int kLearnTiles=30,kLearnCols=5,kLearnX=360,kLearnY=233;
const int kLearnTitle=37,kLearnNote=38,kLearnTile0=39,kLearnHint=69,kLearnGo=70,kLearnClose=71,kLearnNodes=72;
static_assert(kLearnTile0+kLearnTiles==kLearnHint,"tiles 39..68");
struct LearnBudget {unsigned orders=0,sortie=0,cost=1,left=0;bool mismatch=false;};
struct LearnPopup {
    Obj pane=nullptr,main=nullptr,go=nullptr,close=nullptr;Obj tile[kLearnTiles]={};
    bool built=false,broken=false,open=false;
    unsigned person=0,count=0,limit=0;Obj record=nullptr;
    Obj books[kLearnTiles]={};int tactic[kLearnTiles]={};unsigned stock[kLearnTiles]={};
    std::vector<unsigned> picked;   // tile indices in click order
};
struct AddButton {Obj pane=nullptr,control=nullptr,page=nullptr,main=nullptr,record=nullptr;bool raise=false,mouse_down=false;unsigned raise_wait=0,raise_why=0,units=~0u;bool built=false;unsigned tries=0;int slot=-2;int enabled=-1;unsigned key=~0u;unsigned person=0;};
static LearnPopup lp;
bool learn_open() {return lp.open;}
static AddButton add;
static volatile LONG add_pending;
static int learn_pending[16];static unsigned learn_pending_count;
static wchar_t learn_title[64],learn_hint[128];
void __cdecl add_clicked(void *,void *) {InterlockedExchange(&add_pending,1);}
void __cdecl learn_clicked(void *,void *ctx) {
    if(learn_pending_count<sizeof(learn_pending)/sizeof(learn_pending[0]))learn_pending[learn_pending_count++]=static_cast<int>(reinterpret_cast<intptr_t>(ctx));
}
Obj learn_source(Obj person) {return valid(person)?fn<Obj(__fastcall *)(Obj)>(GA(GA_22E450))(person):nullptr;}
// The sortie screen's order pool: (state+0x4B8)->vt+0x80, the object the header preview (7F3AB0 -> 7F3980(orders - records)) and the
// officer pick limit (7CA2B0: orders - state+0x4F8, at most 9) read when they run. user 2026-12-09 「무장추가 했더니 명령서가 -1로」: local497
// counted only the records of the pool's corps (5 of 9); the spare count is now the original's: orders - every record.
Obj sortie_pool(Obj state) {
    Obj base=pointer(state,0x4B8);if(!base)return nullptr;
    __try {return reinterpret_cast<Obj(__fastcall *)(Obj)>(pointer(pointer(base,0),0x80))(base);}
    __except(EXCEPTION_EXECUTE_HANDLER){return nullptr;}
}
LearnBudget learn_budget(Obj state,Obj person) {
    LearnBudget b;
    Obj source=learn_source(person),pool=valid(source)?fn<Obj(__fastcall *)(Obj)>(GA(GA_230270))(source):nullptr;   // the pool 1F18E0 spends
    Obj shown=sortie_pool(state);
    if(!valid(pool))return b;
    b.cost=(std::max)(1u,dword(image,GA(GA_1A4B5CC)));
    b.orders=pool[0x14];
    uintptr_t first=0,last=0;unsigned records=0;
    if(record_list(state,first,last))for(uintptr_t at=first;at<last;at+=8)if(*reinterpret_cast<Obj *>(at))++records;
    if(dword(state,0x538)==2)b.sortie=records?dword(image,GA(GA_1A4B4E8)):0u;   // 201C20 takes it once for the whole departure
    else b.sortie=records;
    // Learning spends `pool`; the screen counts `shown`. If they are different objects the learn would not show in the screen's
    // numbers, so nothing is learned (logged once per key).
    if(valid(shown) && shown!=pool) {b.left=0;b.mismatch=true;return b;}
    b.left=b.orders>b.sortie?(b.orders-b.sortie)/b.cost:0;
    return b;
}
// Officers the 「+」 pick list may still add: orders of the screen's pool minus the units already listed (each costs one order; the
// combined departure, +0x538 == 2, costs once: no clamp, -1). user 2026-12-09 「추가무장 고를때도 현재 선택된 무장합계랑해서 재계산해서
// 명령서가 -로 못내려가게」: the original list limit 7CA2B0 is pool[0x14] - state+0x4F8, and +0x4F8 stayed 0 with 5 units listed
// (local500 log), so after a learn it let 5 more join 3 units with 5 orders (photo 11 -> -3).
int pick_spare(Obj state) {
    if(!state || dword(state,0x538)==2)return -1;
    Obj pool=sortie_pool(state);if(!valid(pool))return -1;
    uintptr_t first=0,last=0;int records=0;
    if(record_list(state,first,last))for(uintptr_t at=first;at<last;at+=8)if(*reinterpret_cast<Obj *>(at))++records;
    return (std::max)(0,int(pool[0x14])-records);
}
// ui1210-20 (local510): the maximum the original would give the pick dialog if it built it now: 7CA2B0 (CALL 7CA732) uses the pool
// orders [0x14] minus state+0x4F8, capped at 9. The original keeps the value from the first opening of the screen (user 「처음에 가지고
// 들어갔던 명령서 이상으로는 못골라」); the mod's learn lowers the pool orders after that, so the live value follows them.
int pick_limit_live(Obj state) {
    if(!state || dword(state,0x538)==2)return -1;
    Obj pool=sortie_pool(state);if(!valid(pool))return -1;
    return (std::max)(0,int(pool[0x14])-int(dword(state,0x4F8)));
}
Obj active_grid_state() {return grid_state;}
unsigned pick_units(Obj state) {uintptr_t first=0,last=0;unsigned n=0;if(record_list(state,first,last))for(uintptr_t at=first;at<last;at+=8)if(*reinterpret_cast<Obj *>(at))++n;return n;}
unsigned learn_free(Obj person) {const unsigned used=drag_learn::slots_used(person);return used<10?10-used:0;}
// Books of the officer's source with stock whose tactic he can learn (original grey-out rule, drag_learn::can_learn), table order.
unsigned learnable_books(Obj person,Obj *books,int *tactics,unsigned *stocks,unsigned max) {
    Obj source=learn_source(person);if(!valid(source))return 0;
    unsigned n=0;
    for(unsigned i=0;i<31 && n<max;++i) {
        Obj book=pointer(world(),0x79118+i*8);if(!valid(book))continue;
        const unsigned index=fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F800))(book);
        if(index<1 || index>30)continue;
        const unsigned stock=word(source,0x120+index*2);
        if(!stock || !drag_learn::can_learn(person,book))continue;
        if(books)books[n]=book;
        if(tactics)tactics[n]=book[0x52];
        if(stocks)stocks[n]=stock;
        ++n;
    }
    return n;
}
// Screen position of a widget: the +0x20/+0x24 offsets summed up the +8 parent chain (the hit test does the same, thp::contains).
bool widget_origin(Obj w,int &x,int &y) {
    x=y=0;unsigned n=0;
    __try {
        for(Obj cur=w;cur;cur=pointer(cur,8)) {if(++n>30)return false;x+=static_cast<int>(dword(cur,0x20));y+=static_cast<int>(dword(cur,0x24));}
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    return true;
}
bool learn_call(Obj person,Obj book,Obj source) {
    Obj args[4]={person,book,nullptr,source};
    __try {return fn<int(__fastcall *)(Obj *)>(GA(GA_1F18E0))(args)!=0;}
    __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
bool refresh_page(Obj page) {   // 800B00: the page's own refresh callback (cells, selection) and its change event (the state copies the buffer, 7EA2D0)
    __try {
        fn<void(__fastcall *)(Obj)>(GA(GA_7F9170))(page);
        fn<void(__fastcall *)(Obj,int,Obj)>(GA(GA_86CCF0))(page+0x70,0,page);
    }__except(EXCEPTION_EXECUTE_HANDLER){return false;}
    return true;
}
int add_reactivate(Obj pane) {   // vt+0x40 deactivate then vt+0x38 activate: the pane goes to the end of the draw list
    __try {
        reinterpret_cast<void(__fastcall *)(Obj)>(pointer(pointer(pane,0),0x40))(pane);
        reinterpret_cast<void(__fastcall *)(Obj)>(pointer(pointer(pane,0),0x38))(pane);
    }__except(EXCEPTION_EXECUTE_HANDLER){return 3;}
    return 1;
}
static pick_window::TipOver add_tips;
// The info page's own balloons (7D4FE0): +0x318 tactic, +0x320 formation, +0x328 trait. All three keep the base 86BBD0 in vt+0x40; an
// object without it is left alone.
void tips_over_button() {
    if(!add.built || !add.page || add.slot<0)return;
    for(unsigned i=0;i<3;++i) {
        Obj tip=pointer(add.page,0x318+i*8);
        if(!tip || pointer(pointer(tip,0),0x40)!=image+GA(GA_86BBD0))continue;
        if(!add_tips.raise(i,(dword(tip,0x40)&1)!=0))continue;
        const int raised=add_reactivate(tip);(void)raised;   // logged in diagnostic builds only
#ifndef NO_RUNTIME_LOG
        static volatile LONG lines;
        if(InterlockedIncrement(&lines)<=60)log_event("sortie_tip_raised",i,static_cast<unsigned>(raised),dword(tip,0x40)&0xFF);
#endif
    }
}
void build_add(Obj state) {
    Obj page=pointer(state,0x490);
    if(!page || ++add.tries>600)return;
    Obj cell=pointer(page,0x290);if(!cell)return;
    const int w=static_cast<int>(dword(cell,0x28)),h=static_cast<int>(dword(cell,0x2C));
    if(w<=0 || h<=0 || w>600 || h>200) {add.tries=601;log_event("sortie_learn_add_built",0,static_cast<unsigned>(w),static_cast<unsigned>(h));return;}
    layout_client::UiScope scope(kOwner);
    if(!scope.ok) {add.tries=601;log_event("sortie_learn_add_built",0,3,0);return;}
    Desc desc=make_desc(2,0,0,w,h,kImageId);
    int cx=0,cy=0,px=0,py=0;
    if(!widget_origin(cell,cx,cy) || !widget_origin(page,px,py)) {add.tries=601;log_event("sortie_learn_add_built",0,4,0);return;}
    // user 2026-12-09 「왜이렇게 회식으로 보여.. 뒤에그려져서그런가?」: a pane under the page is drawn greyed with the page's own
    // controls (the 1000 button); under the main layout (as the popup and the 출진 기억 toggle) it has the normal skin. It follows the
    // page's shown bits and is raised again after the page is activated (tab change), like the hover face of the officer list.
    Obj main=pointer(state,0x470);int mx=0,my=0;
    if(!main || !widget_origin(main,mx,my)) {add.tries=601;log_event("sortie_learn_add_built",0,5,0);return;}
    Obj pane=static_cast<Obj>(layout_client::ui_window(main,cx-mx,cy-my,w,h,&desc,1));
    if(!pane) {add.tries=601;log_event("sortie_learn_add_built",0,1,0);return;}
    Obj control=make_control(pane,0,3,0,&add_clicked,nullptr);
    if(!control) {add.pane=pane;add.tries=601;log_event("sortie_learn_add_built",0,2,0);return;}
    set_button_text(control,L"습득");   // user 2026-12-09 「전법 추가말고 습득 두글자로」
    layout_client::ui_activate(pane);
    show_object(pane,0);
    add.pane=pane;add.control=control;add.page=page;add.main=main;add.built=true;add.slot=-2;add.enabled=-1;add.key=~0u;add.raise=false;
    log_event("sortie_learn_add_built",1,static_cast<unsigned>(cx-px)|(static_cast<unsigned>(cy-py)<<16),static_cast<unsigned>(w)|(static_cast<unsigned>(h)<<16));
}
// Wanted slot of the button for the current unit: first empty cell, -1 = no button (no officer, ten tactics, feature off).
int add_slot(Obj state,Obj &person) {
    person=nullptr;
    if(!mod_features.drag_learn)return -1;
    Obj record=current_record(state);
    const unsigned id=record?record_person(record):0;
    person=id?table(0x158,id,6000):nullptr;
    if(!valid(person)){person=nullptr;return -1;}
    const unsigned used=drag_learn::slots_used(person);
    return used<10?static_cast<int>(used):-1;
}
// ui1210-8 (local506, user 2026-12-10 「배운전법수가 같은 무장끼리 서로 전환하면 습득창이 비활성화 된것처럼 보임. 전법수가 다른 무장으로
// 넘어가면 이문제가 안생김. 같은무장을 두번클릭해도 같은현상임」): a click on the officer list makes the original activate the info page
// again (vt+0x38 puts it at the end of the UI manager's list), so the page is drawn over the button and greys it. The button was raised
// only when its cell moved (another tactic count); local506 raised it after every press and release (NATIVE_PANELS 3-18).
// ui1210-14/16 (local508, user 2026-12-10 「습득 버튼눌러도 전법습득창이 안뜨는 문제가 있어.. 전법습득이 언제 뜨는지 전혀 예측할수없네」,
// 「추가무장 출진시키려고 +버튼 누르면 습득칸이 무장선택위에도 보여」): the press edge re-activated the button one frame into its own
// click, so most clicks on 습득 were lost (local507 log 03:49:22~33: 60 raises, no sortie_learn_open), and the 「+」 release raised it over
// the pick dialog opened in the same frame. Now only a release (or a unit change) arms the raise, it waits two frames (the dialog or the
// popup the click opened exists by then), and it is dropped while a popup is open or pending and deferred while the pick dialog is open.
static ULONGLONG pick_seen_at;   // GetTickCount64 of the last pick dialog frame (pick_frame)
void pick_seen() {pick_seen_at=GetTickCount64();}
bool pick_open(Obj state) {
    if(pick_seen_at && GetTickCount64()-pick_seen_at<300)return true;
    Obj dialog=pointer(state,0x4B0);   // 7CA2B0's list dialog; 8637F0 clears +0x40 bit 0x20 first when it closes (MOD_DEV_LESSONS AZ)
    return dialog && (dword(dialog,0x40)&0x20)!=0;
}
// s65 (refactor1214-33, user 「숫자입력칸 위에 전법버튼이 보임」): the click on a troop count armed the raise and two frames later the button
// was drawn over the number pad that click opened. Like the pick dialog, a state of the game over this screen defers the raise.
static pick_window::Cover add_cover;
bool add_covered(Obj state) {return pick_open(state) || add_cover.over(state,fn<bool(__fastcall *)(Obj)>(GA(GA_572670))(state));}
bool add_click_edge(Obj state) {
    bool edge=false;
    const bool down=(GetAsyncKeyState(VK_LBUTTON)&0x8000)!=0;
    if(down!=add.mouse_down){add.mouse_down=down;if(!down)edge=true;}   // release only: never between press and release
    Obj record=current_record(state);
    if(record!=add.record){add.record=record;edge=true;}
    return edge;
}
// ui1210-15 (local508, user 2026-12-10 「여전히 무장 3명 고르고 -> 한명 취소하고 -> 전법배우고 -> 무장 또 골라서 명령서가 -까지 떨어져」):
// local507 log: a unit joined at 03:51:11 with 2 orders and 2 units while the list maximum was lowered to 0 (2FD830 refuses a new check
// when the checked count is not below it). Every change of the unit count is logged with the orders and whether the pick dialog ran:
// sortie_units_changed army = old | new << 8, value = pool orders, hex = 1 pick dialog open | 2 combined departure | 4 over the orders.
void units_check(Obj state) {
    uintptr_t first=0,last=0;unsigned n=0;
    if(record_list(state,first,last))for(uintptr_t at=first;at<last;at+=8)if(*reinterpret_cast<Obj *>(at))++n;
    if(n==add.units)return;
    const unsigned old=add.units;add.units=n;
    if(old==~0u)return;
    Obj pool=sortie_pool(state);const unsigned orders=valid(pool)?pool[0x14]:0u;
    const bool combined=dword(state,0x538)==2;
    static volatile LONG lines;
    if(InterlockedIncrement(&lines)<=300)log_event("sortie_units_changed",old|(n<<8),orders,(pick_open(state)?1u:0u)|(combined?2u:0u)|(!combined && n>orders?4u:0u));
}
// ui1210-25 (local512, user 「우측상단 명령서 3 -> -1 (-3)으로 바뀜.. 전법서로 줄인 명령서 자체를 인식 못하는듯」): the header's order count
// (node 0xE of the header pane state+0x478) is written once when the screen opens (7D6490: 9332B0(pane+0x130, 0xE, number)); the
// preview 7F3AB0 refreshes only node 0xF (orders - units). After a learn the left number kept the entry count. It is written again with
// the same call when the pool orders change.
static Obj header_state;static unsigned header_orders=~0u;
void header_orders_check(Obj state) {
    Obj pool=sortie_pool(state);if(!valid(pool))return;
    const unsigned orders=pool[0x14];
    if(state==header_state && orders==header_orders)return;
    const bool first=state!=header_state;
    header_state=state;header_orders=orders;
    if(first)return;   // the original just wrote it
    Obj pane=pointer(state,0x478);if(!pane)return;
    wchar_t text[16];_snwprintf_s(text,16,_TRUNCATE,L"%u",orders);
    __try {fn<void(__fastcall *)(Obj,unsigned,const wchar_t *,int)>(GA(GA_9332B0))(pane+0x130,0xE,text,1);}
    __except(EXCEPTION_EXECUTE_HANDLER){log_event("sortie_header_orders_rejected",orders);return;}
    log_event("sortie_header_orders",orders);
}
bool add_needs_work(Obj state) {
    if(!add.built)return false;
    units_check(state);
    header_orders_check(state);
    if(add.raise_wait && !add.mouse_down && --add.raise_wait==0) {
        if(lp.open || pop.open || add_pending)add.raise_why=0;      // the popup was activated after the button: leave it on top
        else if(add_covered(state))add.raise_wait=1;                // the pick dialog / number pad stays on top; raise once it is gone
        else {add.raise=true;add.raise_why=2;}
    }
    if(add_click_edge(state))add.raise_wait=2;
    Obj person=nullptr;const int slot=add_slot(state,person);
    if(slot!=add.slot)return true;
    if(slot<0)return false;
    if(add.raise)return true;
    // user 2026-12-09 「전법추가 버튼이 왜 저렇게 희미하게보이지?」: the pane keeps the alpha it had when shown while the page fades in;
    // it follows the page's alpha and shown bits like the 출진 기억 toggle follows its tab.
    if(add.page && (((dword(add.pane,0x40)^dword(add.page,0x40))&0xBu) || dword(add.pane,0x30)!=dword(add.page,0x30)))return true;
    const LearnBudget b=learn_budget(state,person);
    const unsigned key=b.left|(static_cast<unsigned>(word(person,0x10))<<8)|(static_cast<unsigned>(slot)<<24);
    return key!=add.key;
}
void sync_add(Obj state) {
    Obj person=nullptr;const int slot=add_slot(state,person);
    if(slot!=add.slot) {
        add.slot=slot;
        if(slot<0)show_object(add.pane,0);
        else if(Obj cell=pointer(add.page,0x290+static_cast<unsigned>(slot)*8)) {
            int cx=0,cy=0,mx=0,my=0;
            if(widget_origin(cell,cx,cy) && widget_origin(add.main,mx,my))layout_client::ui_move(add.pane,cx-mx,cy-my);
            show_object(add.pane,1);add.raise=true;add.raise_why=1;
        }
        log_event("sortie_learn_add_slot",static_cast<unsigned>(slot+1),person?word(person,0x10):0u,0);
#ifndef NO_RUNTIME_LOG
        Obj cell0=pointer(add.page,0x290);
        log_event("sortie_learn_add_alpha",dword(add.pane,0x30)|(dword(add.control,0x30)<<16),dword(add.page,0x30)|((cell0?dword(cell0,0x30):0u)<<16),
                  (dword(add.pane,0x40)&0xFF)|((dword(add.page,0x40)&0xFF)<<8));
#endif
    }
    if(slot<0)return;
    if(add.raise && !add_covered(state)) {   // one frame after the page changed: draw the button after the page again (never over a dialog)
        add.raise=false;
        const int raised=add_reactivate(add.pane);(void)raised;add_tips.button_raised();   // logged in diagnostic builds only
#ifndef NO_RUNTIME_LOG
        static volatile LONG lines;   // hex = why: 1 cell moved, 2 click / unit change, 3 page shown or hidden
        if(InterlockedIncrement(&lines)<=400)log_event("sortie_learn_add_raised",static_cast<unsigned>(raised),dword(add.page,0x40)&0xFF,add.raise_why);
#endif
        add.raise_why=0;
    }
    const bool bits=((dword(add.pane,0x40)^dword(add.page,0x40))&0xBu)!=0;
    if(bits || dword(add.pane,0x30)!=dword(add.page,0x30)) {
        follow(add.pane,add.page);
        if(bits){add.raise=true;add.raise_why=3;}   // the page was shown or hidden (tab change): raise on the next frame
    }
    const LearnBudget b=learn_budget(state,person);
    const unsigned key=b.left|(static_cast<unsigned>(word(person,0x10))<<8)|(static_cast<unsigned>(slot)<<24);
    if(key==add.key)return;
    add.key=key;
    // ui1210-2 (local504, user 2026-12-10 「전법습득칸이 이상함 어쩔땐 회색으로뜨고 어쩔땐 제대로뜸 짜치는부분 수정해줘」): the button is
    // always enabled; when nothing can be learned the popup opens anyway and says why (learn_texts). `usable` is only logged.
    const int usable=b.left && learnable_books(person,nullptr,nullptr,nullptr,kLearnTiles)?1:0;
    if(add.enabled!=1){add.enabled=1;layout_client::ui_enable(add.control,1);}
    log_event("sortie_learn_budget",b.orders|(b.sortie<<8)|(b.cost<<16),b.left,static_cast<unsigned>(usable)|(b.mismatch?2u:0u)|(dword(state,0x4F8)<<8));
}
// user 2026-12-09 「돌격 4 이렇게」「선택하면 하이라이트 되게 주황색 (토글처럼) … 왜 1.2.3.4 한거야」: name + stock, picked = orange toggle
// (style 10 kind 1, the 출진 기억 toggle's skin), learned in the order picked without showing numbers.
std::wstring learn_tile_text(unsigned i) {
    return tactic_name(lp.tactic[i])+L" "+std::to_wstring(lp.stock[i]);
}
void learn_texts(Obj state) {
    for(unsigned i=0;i<lp.count;++i) {
        set_button_text(lp.tile[i],learn_tile_text(i).c_str());
        select_radio(lp.tile[i],std::find(lp.picked.begin(),lp.picked.end(),i)!=lp.picked.end());
    }
    Obj person=table(0x158,lp.person,6000);
    const LearnBudget b=learn_budget(state,person);
    // ui1210-2: the reason first when nothing can be learned (the 습득 button no longer greys out), in this order: no book, the screen's
    // orders unreadable, no order to spare, no free tactic slot.
    const unsigned free_slots=learn_free(person);
    const wchar_t *hint=L"고른 전법서는 주황색으로 켜집니다. 누른 순서대로 배웁니다.";
    if(!lp.count){wcsncpy_s(learn_hint,L"배울 수 있는 전법서가 없습니다",_TRUNCATE);hint=L"전법서를 사거나 얻으면 여기서 배울 수 있습니다.";}
    else if(b.mismatch){wcsncpy_s(learn_hint,L"명령서 수를 읽지 못해 지금은 배울 수 없습니다",_TRUNCATE);hint=L" ";}
    else if(!b.left){swprintf_s(learn_hint,L"남은 명령서가 없습니다 (보유 %u - 출진 %u부대, 습득 1회 %u장)",b.orders,b.sortie,b.cost);hint=L"출진 부대를 줄이면 그만큼 배울 수 있습니다.";}
    else if(!free_slots){wcsncpy_s(learn_hint,L"전법 칸이 가득 찼습니다 (10칸)",_TRUNCATE);hint=L"익힌 전법을 지워야 더 배울 수 있습니다.";}
    else swprintf_s(learn_hint,L"명령서 여유 %u장 (보유 %u - 출진 %u부대) · 빈 칸 %u · 선택 %u/%u",b.left,b.orders,b.sortie,free_slots,
        static_cast<unsigned>(lp.picked.size()),lp.limit);
    set_node_text(lp.pane,kLearnNote,learn_hint);
    set_node_text(lp.pane,kLearnHint,hint);
    for(unsigned i=lp.count;i<static_cast<unsigned>(kLearnTiles);++i)select_radio(lp.tile[i],false);   // a disabled bar never stays lit
    layout_client::ui_enable(lp.go,lp.picked.empty()?0:1);
}
bool build_learn(Obj state) {
    Obj main=pointer(state,0x470);
    if(!main)return false;
    unsigned why=0,made=0;
    Obj pane=static_cast<Obj>(layout_client::ui_sublayout(nullptr,kLearnName,static_cast<float>(kLearnX),static_cast<float>(kLearnY)));
    if(!pane)why=3;
    else if(dword(pane+0x130,0x10)!=static_cast<unsigned>(kLearnNodes)){why=4;show_object(pane,0);}   // the bank lacks our body
    else {
        for(int i=0;i<kLearnTiles;++i) {
            const int c=i%kLearnCols,style=c==0?0x12:c==kLearnCols-1?0x14:0x13;
            lp.tile[i]=make_control(pane,kLearnTile0+i,style,1,&learn_clicked,reinterpret_cast<void *>(static_cast<intptr_t>(kLearnTile0+i)));
            if(lp.tile[i])++made;
        }
        lp.go=make_control(pane,kLearnGo,3,0,&learn_clicked,reinterpret_cast<void *>(static_cast<intptr_t>(kLearnGo)));
        Obj close=make_control(pane,kLearnClose,3,0,&learn_clicked,reinterpret_cast<void *>(static_cast<intptr_t>(kLearnClose)));
        if(lp.go)++made;
        if(close){++made;set_button_text(close,L"닫기");lp.close=close;}
        if(lp.go)set_button_text(lp.go,L"습득");
        if(layout_client::ui_activate(pane)<0)why=5;
        else if(made!=static_cast<unsigned>(kLearnTiles+2))why=6;
    }
    log_event("sortie_learn_popup_build",why,made,pane?dword(pane,0x40):0u);
    if(!pane || why)return false;
    lp.pane=pane;lp.main=main;lp.built=true;
    show_object(pane,0);
    return true;
}
void open_learn(Obj state) {
    if(lp.broken || lp.open || pop.open)return;
    Obj record=current_record(state);
    const unsigned id=record?record_person(record):0;
    Obj person=id?table(0x158,id,6000):nullptr;
    if(!valid(person)){log_event("sortie_learn_open_skipped",1,0,0);return;}
    if(!lp.built && !build_learn(state)){lp.broken=true;log_event("sortie_learn_open_skipped",2,0,0);return;}
    lp.person=id;lp.record=record;lp.picked.clear();
    lp.count=learnable_books(person,lp.books,lp.tactic,lp.stock,kLearnTiles);
    const LearnBudget b=learn_budget(state,person);
    lp.limit=(std::min)(b.left,learn_free(person));
    for(unsigned i=0;i<static_cast<unsigned>(kLearnTiles);++i) {   // empty tiles stay as disabled bars (UI_ADD_GUIDE 6: no hide/show)
        layout_client::ui_enable(lp.tile[i],i<lp.count && lp.limit>0?1:0);   // nothing learnable: the books show, greyed, the note says why
        if(i>=lp.count){set_button_text(lp.tile[i],L" ");select_radio(lp.tile[i],false);}
    }
    const wchar_t *name=fn<const wchar_t *(__fastcall *)(Obj)>(GA(GA_230950))(person);
    swprintf_s(learn_title,L"%ls 전법 습득 · 배울 전법서를 고르세요",name?name:L"");
    set_node_text(lp.pane,kLearnTitle,learn_title);
    hide_originals(state);
    show_object(lp.pane,1);follow(lp.pane,lp.main);
    learn_texts(state);
    lp.open=true;
    log_event("sortie_learn_open",id,lp.count,b.left|(learn_free(person)<<8));
}
void close_learn(Obj state,unsigned reason) {
    if(!lp.open)return;
    lp.open=false;lp.picked.clear();
    if(lp.pane)show_object(lp.pane,0);
    Obj main=pointer(state,0x470);
    if(main && reason!=ByLeave) {
        set_visible(main,kTabNodeA,1);set_visible(main,kTabNodeB,1);
        if(tog.built)show_object(tog.pane,1);
        refresh_tabs(state,2);
        page_check=2;
    }
    if(reason==ByCancel)cancel_guard=1;
    log_event("sortie_learn_close",reason);
}
// 「습득」: the picked books in click order, each re-checked against the same rules right before its call.
void learn_picked(Obj state) {
    Obj person=table(0x158,lp.person,6000),source=learn_source(person);
    if(!valid(person) || !valid(source))return;
    std::vector<unsigned> learned;
    for(unsigned i:lp.picked) {
        Obj book=lp.books[i];
        if(!learn_budget(state,person).left || !learn_free(person))break;
        if(!drag_learn::can_learn(person,book))continue;
        const unsigned index=fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F800))(book);
        if(index<1 || index>30 || !word(source,0x120+index*2))continue;
        if(learn_call(person,book,source))learned.push_back(static_cast<unsigned>(lp.tactic[i]));
        else log_event("sortie_learn_failed",lp.person,static_cast<unsigned>(lp.tactic[i]),0);
    }
    log_event("sortie_learn_done",lp.person,static_cast<unsigned>(learned.size()),static_cast<unsigned>(lp.picked.size()));
    if(learned.empty())return;
    unsigned equipped=0;
    if(unsigned *buffer=edit_buffer(state,lp.person)) {
        const unsigned formation=buffer[3];
        for(unsigned t:learned) {
            Obj entry=table(0x774D0,t,200);
            if(formation==7 || formation>tp::kMaxFormation || !valid(entry) || !(dword(entry,0x6C)>>formation&1))continue;
            if(buffer[5]==t || buffer[6]==t || buffer[7]==t)continue;
            for(unsigned k=0;k<3;++k)if(!buffer[5+k]){buffer[5+k]=t;++equipped;break;}
        }
    }
    Obj page=pointer(state,0x490);
    const bool refreshed=page && refresh_page(page);
    log_event("sortie_learn_equipped",lp.person,equipped,refreshed?1u:0u);
    add.key=~0u;add.slot=-2;   // slots and orders changed: place and judge the button again
}
void handle_learn_click(Obj state,int node) {
    if(!lp.open)return;
    if(node==kLearnClose){close_learn(state,ByButton);return;}
    if(node==kLearnGo) {
        if(lp.picked.empty())return;
        learn_picked(state);
        close_learn(state,ByButton);
        return;
    }
    if(node<kLearnTile0 || node>=kLearnTile0+static_cast<int>(lp.count))return;
    const unsigned i=static_cast<unsigned>(node-kLearnTile0);
    auto at=std::find(lp.picked.begin(),lp.picked.end(),i);
    if(at!=lp.picked.end())lp.picked.erase(at);
    else if(lp.picked.size()<lp.limit)lp.picked.push_back(i);
    else log_event("sortie_learn_limit",lp.limit,i,0);
    // user 2026-12-09 「전법서도 남은명령서 상관없이 계속 클릭되고」: a kind-1 radio flips its own select bit on the click, so a refused
    // pick stayed orange (photo: 선택 2/2 with eleven lit). Every click, refused or not, writes every tile's state again.
    learn_texts(state);
}
void reset_all() {
    pop=Popup();tog=Toggle();head=HeadButton();lp=LearnPopup();add=AddButton();add_tips=pick_window::TipOver();add_pending=0;learn_pending_count=0;hover_text.clear();hover_tile=-1;hover_shown=false;hover_logged=0;open_requested=false;pending_count=0;toggle_pending=0;cancel_guard=0;cancel_tail=0;page_check=0;fields_logged=false;
#ifndef NO_RUNTIME_LOG
    probe_dumps=0;probe_index=-2;probe_record=nullptr;
#endif
}
// Once per screen entry: which original objects exist and the selection index (diagnostic for the next in-game test).
void log_fields(Obj state) {
    Obj main=pointer(state,0x470),tabs=pointer(state,0x488),modal=pointer(state,0x4B0),page=pointer(state,0x490);
    uintptr_t first=0,last=0;const bool listed=record_list(state,first,last);
    log_event("tactic_priority_state_fields",(main?1u:0u)|(tabs?2u:0u)|(modal?4u:0u)|(page?8u:0u)|(listed?16u:0u),dword(state,0x4E4),
              listed?static_cast<unsigned>((last-first)/8):0u);
    log_event("tactic_priority_state_flags",main?dword(main,0x40):0,modal?dword(modal,0x40):0,page?dword(page,0x40):0);
    fields_logged=true;
}
// Update slot of the sortie screen. Returns true when the original update must be skipped this frame (cancel already consumed).
bool tick(Obj state) {
    if(grid_state!=state) {reset_all();grid_state=state;}
    if(!fields_logged)log_fields(state);
    probe_state(state);
    bool work=false;
    if(!head.built && head.tries<=600)build_head(state);
    const bool head_work=head.built && (((dword(head.pane,0x40)^dword(head.main,0x40))&0xBu) || dword(head.pane,0x30)!=dword(head.main,0x30));
    if(!tog.built && tog.tries<=600)build_toggle(state);
    if(!add.built && add.tries<=600 && mod_features.drag_learn) {   // 「전법 추가」 (ui1209-99..104): drag_learn key
        layout_client::UiScope scope(kOwner);
        if(scope.ok)build_add(state);
    }
    sync_toggle(state,work);
    const bool add_work=add_needs_work(state);
    if(work || head_work || add_work || add_pending || learn_pending_count || lp.open || toggle_pending || open_requested || pending_count || pop.open || page_check) {
        layout_client::UiScope scope(kOwner);   // opened only when there is UI work: the closed idle frame touches nothing
        if(scope.ok) {
            if(head_work)follow(head.pane,head.main);
            if(tog.built && work)apply_toggle(state);
            if(toggle_pending) {InterlockedExchange(&toggle_pending,0);run_toggle(state);}
            if(add_work)sync_add(state);
            if(add_pending) {InterlockedExchange(&add_pending,0);open_learn(state);}
            if(learn_pending_count) {
                int nodes[16];const unsigned count=learn_pending_count;memcpy(nodes,learn_pending,sizeof(int)*count);learn_pending_count=0;
                for(unsigned i=0;i<count && lp.open;++i)handle_learn_click(state,nodes[i]);
            }
            if(lp.open) {
                follow(lp.pane,lp.main);
                // ui1210-3: bars clicked earlier kept the hover light after the mouse left (Layout ui_hover_reset, original leave 873230)
                Obj lit[kLearnTiles+2];int n=0;
                for(Obj t:lp.tile)if(t)lit[n++]=t;
                if(lp.go)lit[n++]=lp.go;
                if(lp.close)lit[n++]=lp.close;
                layout_client::ui_hover_reset(reinterpret_cast<void *const *>(lit),n);
                if(current_record(state)!=lp.record)close_learn(state,ByRecord);
                else if(fn<unsigned char(__fastcall *)()>(GA(GA_3F6150))()) {close_learn(state,ByCancel);return true;}
                else if(Obj tab=node_control(lp.main,kTabNodeA)) {
                    if(dword(tab,0x40)&1) {set_visible(lp.main,kTabNodeA,0);set_visible(lp.main,kTabNodeB,0);}
                }
            }
            if(open_requested) {open_requested=false;if(!lp.open)open_popup(state);}
            if(pending_count) {
                int nodes[16];const unsigned count=pending_count;memcpy(nodes,pending,sizeof(int)*count);pending_count=0;
                for(unsigned i=0;i<count && pop.open;++i)handle_click(state,nodes[i]);
            }
            if(pop.open) {
                follow(pop.pane,pop.main);
                hover_tick();
                if(current_record(state)!=pop.record) close_popup(state,ByRecord);
                else if(fn<unsigned char(__fastcall *)()>(GA(GA_3F6150))()) {close_popup(state,ByCancel);return true;}
                else if(Obj tab=node_control(pop.main,kTabNodeA)) {
                    if(dword(tab,0x40)&1) {log_event("tactic_priority_leak",2,0,0);set_visible(pop.main,kTabNodeA,0);set_visible(pop.main,kTabNodeB,0);}
                }
            }
            if(page_check && !pop.open && --page_check==0) {
                for(unsigned i=0;i<2;++i)if(Obj page=pointer(state,i?0x498:0x490)) {
                    if(pop.page_visible[i] && !(dword(page,0x40)&1)) {
                        show_object(page,1);
                        log_event("tactic_priority_page_restore",i,0,0);
                    }
                }
            }
        }
        else {open_requested=false;pending_count=0;toggle_pending=0;add_pending=0;learn_pending_count=0;}   // owner not published: the entry points do nothing
    }
    tips_over_button();
    if(!pop.open && !lp.open && cancel_guard) {
        // The original update would read the same cancel and leave the screen: keep skipping while it stays pressed (at most 30 frames).
        if(cancel_guard<=30 && fn<unsigned char(__fastcall *)()>(GA(GA_3F6150))()) {++cancel_guard;return true;}
        // One more skipped frame after the cancel is released: the original update may read the edge one frame later than the query does.
        if(!cancel_tail) {cancel_tail=1;return true;}
        log_event("tactic_priority_cancel_frames",cancel_guard,cancel_tail);cancel_guard=0;cancel_tail=0;
    }
    return false;
}
// Leave hook (before the original leave): save, then Layout releases popup, toggle and bottom-right button with the original destroy sequence while the parent
// (main layout) still exists, so nothing is orphaned or left in the UI manager's lists. `next` = leave's second argument (7DC200 param_2).
bool leave(Obj state,Obj next) {   // true = this owner's panes (bridge panes included) were released
    if(grid_state!=state)return false;
    if(pop.open) {layout_client::UiScope scope(kOwner);close_popup(state,ByLeave);}
    if(lp.open) {layout_client::UiScope scope(kOwner);close_learn(state,ByLeave);}
    {
        layout_client::UiScope scope(kOwner);
        const int released=scope.ok?layout_client::ui_release(kOwner,next):-1;
        log_event("tactic_priority_popup_destroyed",static_cast<unsigned>(released),pop.built?1u:0u,tog.built?1u:0u);
    }
    reset_all();grid_state=nullptr;
    return true;
}
}   // namespace
}   // namespace grid
