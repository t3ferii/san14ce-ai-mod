// [game_flow] hire_editor (hire1217): 「개성 고르기」, the original trait list window (the one 신무장 편집 opens on the title screen, 4A8E30:
// CDataSelectDlgBase<CPersonalityData>) with one tab 특징 (개성 / 확률 / 원작확률 / 설명, hire1217-16), any number of ticks, and beside it the 무장 찾기
// panel's layout (116 nodes, native_officer_filter.inl) as a search field and the die of the chosen trait. Original calls in the shapes
// of 4A8E30: 4799D0 config, 45D960 builds into slot 27D6CF0[0], 47F8F0 frees the config, 4610E0 pushes the state. A ticked row = the
// trait is in the pool. Everything runs in the title frame (native_hire_window.inl), which goes on under a list window.
#include "pick_window.h"
#include "scenario_editor_search.h"
namespace hire_picker {
namespace model=hire_model;
static const char kOwner[]="ccz_title";   // UI owner = the title hooks, as the mod window
static const char kPanelName[]="12_01_01_help_offset_04_en";
enum : int {kAnchor=37,kListNodes=38,kPanelNodes=116,kPanelW=360,nName=56,nValue=57,nGe=58,nLess=59,nMore=60,nOnlyOn=61,nOneDefault=62,nShownOn=63,nShownOff=64,
    nSummary0=65,nAllDefault=67,nCount=68,nItems=69,nLastPick=90,nField=92,nRelBox=95,nDescBox=96,nSearchCap=97,nFieldLight=98,nFieldTxt=100,nFieldHint=101,
    nCondCap=102,nRelCap=103,nRelLine0=104,nEveryType=112};
enum : unsigned {kOrigCols=9,kCols=12,kRec=0x60};
struct Tab {const int *ids;const wchar_t *name;int msg;int pad;};
static_assert(sizeof(Tab)==0x18,"native tab record ABI");
static unsigned char cols[(kCols+1)*kRec];static Tab tabs[2];
static const int kIds[]={0,9,10,11,-1};   // 개성, 확률, 원작확률, 설명
enum : int {kNameLeft=69,kNameW=76,kDiceW=110,kOrigW=130,kNoteW=1100};   // the name column starts 69 right of the window (user photo 2026-12-17)
static model::Config cfg;   // the window takes it over on 결정
static int kind;            // the type (0..3) whose traits and dice the list shows (hire1217-23)
static unsigned char &on(int id) {return cfg.on[kind][id];}
static unsigned char &prob(int id) {return cfg.prob[kind][id];}
static wchar_t dice[model::kTraits][32],orig[model::kTraits][8];
static Obj dialog,pane,last_page;static GameList rows_list,picked_list,initial_list;
static bool lists,up,finished,accepted,only_on,dirty,relabel,every;   // every: the list was just given to all four types
static std::vector<int> all,shown,ticked;static int focus;static bool ask_pad;static LONG revision=-1;static std::wstring word_now;
static volatile LONG pending;static Obj button[kPanelNodes];
static void new_list(GameList &l) {list_init(l,GA(GA_1346938));}   // the game's list of traits (4A8E30); list_init's default is the officers' one
static Obj trait(int id) {return table(0x7DD18,static_cast<unsigned>(id),model::kTraits-1);}
static int id_of(Obj t) {return t?static_cast<int>(fn<unsigned(__fastcall *)(Obj)>(GA(GA_22F980))(t)):0;}
static std::wstring name_of(int id) {
    Obj t=trait(id);if(!t || !valid(t))return std::wstring();
    const wchar_t *s=reinterpret_cast<const wchar_t *>(t+0x10);size_t n=0;while(n<16 && s[n])++n;
    return std::wstring(s,n);
}
// ---- the 확률 / 원작확률 columns: the text of a row, the order of two rows (true = first one first; false on a tie) ----
static const wchar_t *kind_text(int id) {
    static const std::wstring kinds[model::kTypes]={model::kTypeNames[0],model::kTypeNames[1],model::kTypeNames[2],model::kTypeNames[3]};
    const int c=model::original_class(id);
    return c>=1 && c<=model::kTypes?kinds[c-1].c_str():c==5?L"여성만(맹장형 빼고)":c==6?L"여성만":c==9?L"모든 유형":L"원작엔 안 나옴";
}
static int clamp_id(void *row) {const int id=id_of(static_cast<Obj>(row));return model::usable(id)?id:0;}
// hire1217-21: a value to press, not a bare text: ▼ and the game's own blue, light on a ticked (dark) row, dark on a pale one (UI_ADD_GUIDE 7.6a).
static void *__fastcall text_dice(void *row) {
    const int id=clamp_id(row);
    swprintf_s(dice[id],on(id)?L"^02%d%% ▼^00":L"^07~66~%d%% ▼^00",prob(id));
    return dice[id];
}
static void *__fastcall text_orig(void *row) {
    const int id=clamp_id(row);
    if(model::original_for(id,kind))swprintf_s(orig[id],L"%d%%",model::original_prob(id));else wcscpy_s(orig[id],L"-");
    return orig[id];
}
static int key_dice(int id) {return prob(id);}
static int key_orig(int id) {return model::original_for(id,kind)?model::original_prob(id):-1;}
template<int (*Key)(int),int Up> static intptr_t __fastcall order(void *a,void *b) {const int x=Key(clamp_id(a)),y=Key(clamp_id(b));return Up?x<y:y<x;}
static void column(unsigned at,unsigned from,const wchar_t *head,unsigned width,void *text,void *up_fn,void *down_fn) {
    unsigned char *r=cols+at*kRec;
    memcpy(r,image+GA(GA_1A365A0)+from*kRec,kRec);
    memcpy(r,&at,4);*reinterpret_cast<unsigned *>(r+0x10)=width;
    if(!text)return;
    const int none=-1;void *const zero=nullptr;   // as the 조조전 lists and 무장 찾기's 연계 columns: header by +8, no key function
    memcpy(r+8,&head,8);memcpy(r+0x18,&text,8);memcpy(r+0x20,&zero,8);memcpy(r+0x28,&zero,8);memcpy(r+0x30,&up_fn,8);memcpy(r+0x38,&down_fn,8);memcpy(r+0x48,&none,4);
}
static bool tables() {   // writable copies: the list writes +0x5C of the columns it uses
    const unsigned char *base=image+GA(GA_1A365A0);
    for(unsigned i=0;i<=kOrigCols;++i)if(*reinterpret_cast<const unsigned *>(base+i*kRec)!=i)return false;
    memcpy(cols,base,kOrigCols*kRec);
    column(9,2,L"확률",kDiceW,reinterpret_cast<void *>(&text_dice),reinterpret_cast<void *>(&order<&key_dice,1>),reinterpret_cast<void *>(&order<&key_dice,0>));
    column(10,2,L"원작확률",kOrigW,reinterpret_cast<void *>(&text_orig),reinterpret_cast<void *>(&order<&key_orig,1>),reinterpret_cast<void *>(&order<&key_orig,0>));
    column(11,1,nullptr,kNoteW,nullptr,nullptr,nullptr);   // the original 설명, narrowed so that the row keeps its length
    memcpy(cols+kCols*kRec,base+kOrigCols*kRec,kRec);const unsigned end=kCols;memcpy(cols+kCols*kRec,&end,4);
    const Tab *t=reinterpret_cast<const Tab *>(image+GA(GA_1A369E0));   // the original's first tab with our columns; one tab as many original lists
    if(!t[0].ids || *reinterpret_cast<const unsigned *>(cols+0x10)!=kNameW)return false;
    tabs[0]=Tab{kIds,model::kTypeNames[kind],-1,0};tabs[1]=Tab{nullptr,nullptr,-1,0};   // the one tab says whose traits these are
    return true;
}
// ---- the trait records: the title screen has none until a scenario was read once ----
static void collect() {
    all.clear();const bool tell=hire::can_tell();
    for(int id=1;id<model::kTraits;++id)if(!name_of(id).empty() && !(tell && hire::hidden(id)))all.push_back(id);
}
static bool load_traits() {
    collect();
    if(all.size()>=100)return true;
    Obj w=world();if(!w)return false;
    const ULONGLONG from=GetTickCount64();
    const bool ok=fn<bool(__fastcall *)(Obj,int)>(GA(GA_338630))(w,8);   // the title's own call (5FF060, 60B340): scenario 8
    collect();
    log_event("hire_traits_read",ok?1u:0u,static_cast<unsigned>(all.size()),static_cast<unsigned>(GetTickCount64()-from));
    return all.size()>=100;
}
// ---- the list's rows and ticks ----
static Obj page_now(Obj *pages=nullptr,int *count=nullptr) {
    Obj list=dialog?pointer(dialog,0x180):nullptr;if(!list)return nullptr;
    Obj array=pointer(list,0x130);const int n=static_cast<int>(dword(list,0x20C)),cur=static_cast<int>(dword(list,0x208));
    if(pages)*pages=array;
    if(count)*count=n;
    return array && cur>=0 && cur<n?pointer(array,static_cast<unsigned>(cur)*8):nullptr;
}
static std::vector<int> page_rows(Obj page) {
    std::vector<int> out;Obj rows=pointer(page,0x198);const int n=static_cast<int>(dword(page,0x1A0));
    for(int i=0;rows && i<n && i<model::kTraits;++i)out.push_back(id_of(pointer(rows,static_cast<unsigned>(i)*8)));
    return out;
}
static std::vector<int> page_ticks(Obj page) {   // +0x158 = handle of the ticked row numbers (officer_filter selected_objects)
    std::vector<int> out;
    const unsigned *handle=*reinterpret_cast<unsigned **>(page+0x158);Obj heads=pointer(image,GA(GA_1B5F9F0));
    if(!handle || !heads || *handle>=dword(image,GA(GA_1B5FA20)))return out;
    const std::vector<int> rows=page_rows(page);unsigned guard=0;
    for(Obj node=pointer(heads,*handle*8);node && guard<1000;node=pointer(node,8),++guard) {
        const int i=*reinterpret_cast<int *>(node);
        if(i>=0 && i<static_cast<int>(rows.size()))out.push_back(rows[static_cast<size_t>(i)]);
    }
    std::sort(out.begin(),out.end());
    return out;
}
static std::vector<int> on_rows() {std::vector<int> v;for(int id:shown)if(on(id))v.push_back(id);std::sort(v.begin(),v.end());return v;}
static void refill() {   // every tab gets the rows that match, ticked by cfg.on
    Obj pages=nullptr;int count=0;Obj page=page_now(&pages,&count);if(!page)return;
    std::vector<int> next;
    const ksearch::Query q=ksearch::prepare(word_now);
    for(int id:all)if((!only_on || on(id)) && (word_now.empty() || ksearch::plain_hit(q,name_of(id))))next.push_back(id);
    {   // the same rows (only a value changed): the order on screen stays
        std::vector<int> seen=page_rows(page),a=seen,b=next;std::sort(a.begin(),a.end());std::sort(b.begin(),b.end());
        if(a==b)next=seen;
    }
    shown=next;
    GameList rows;new_list(rows);for(int id:shown)list_add(rows,trait(id));
    for(int i=0;i<count;++i)if(Obj pg=pointer(pages,static_cast<unsigned>(i)*8))fn<void(__fastcall *)(Obj,GameList *)>(GA(GA_7E61A0))(pg,&rows);
    list_free(rows);
    GameList ticks;new_list(ticks);ticked=on_rows();for(int id:ticked)list_add(ticks,trait(id));
    reinterpret_cast<void(__fastcall *)(Obj,GameList *)>(pointer(pointer(dialog,0),0x200))(dialog,&ticks);   // 526950, as the window's own 뒤로 does
    list_free(ticks);
    last_page=page;dirty=false;relabel=true;
    if(!word_now.empty() && shown.size()==1)focus=shown[0];
}
static void read_ticks() {   // rows clicked since the last frame
    Obj page=page_now();if(!page)return;
    if(page!=last_page) {last_page=page;if(page_ticks(page)!=on_rows())dirty=true;return;}   // another tab follows cfg.on
    const std::vector<int> now=page_ticks(page);if(now==ticked)return;
    std::vector<int> diff;std::set_symmetric_difference(now.begin(),now.end(),ticked.begin(),ticked.end(),std::back_inserter(diff));
    const LONG64 at=InterlockedExchange64(&hire_search::col_click,0);
    if(diff.size()==1 && at && GetTickCount64()-static_cast<ULONGLONG>(at)<1000) {   // the 확률 of that row was pressed: its tick comes back
        focus=diff[0];dirty=relabel=ask_pad=true;return;
    }
    model::merge(cfg.on[kind],shown,now);ticked=now;
    if(diff.size()==1)focus=diff[0];
    every=false;dirty=relabel=true;   // the 확률 colour follows the tick
}
// ---- the panel ----
static void text(int node,const std::wstring &t) {layout_client::ui_node_text(pane,node,t.empty()?L" ":t.c_str());}
static void hide(int node) {layout_client::ui_node_visible(pane,node,0);}
static void label(int node,const std::wstring &t) {if(button[node])layout_client::ui_text(button[node],t.c_str());}
enum : LONG {PLess=1,PMore=2,PValue=4,POnlyOn=8,POneDefault=16,PShownOn=32,PShownOff=64,PAllDefault=128,PEveryType=256};
static void __cdecl clicked(void *,void *ctx) {InterlockedOr(&pending,static_cast<LONG>(reinterpret_cast<intptr_t>(ctx)));}
static void build_panel() {   // right after 45D960, before the window becomes active: the panel starts with it (as in 무장 찾기)
    unsigned why=0,made=0;pane=nullptr;memset(button,0,sizeof(button));
    layout_client::UiScope scope(kOwner);
    if(!scope.ok)why=1;
    else if(dword(dialog+0x130,0x10)!=kListNodes || fn<Obj(__fastcall *)(Obj,int)>(GA(GA_92F390))(dialog+0x130,kAnchor))why=2;
    else {
        Obj p=static_cast<Obj>(layout_client::ui_sublayout(dialog,kPanelName,0,0));
        if(!p)why=3;
        else if(dword(p+0x130,0x10)!=kPanelNodes)why=4;
        else if(layout_client::ui_attach(dialog,kAnchor,p)<0)why=5;
        if(p && why)layout_client::ui_show(p,0);   // it stays a hidden child of the window and goes with it
        if(p && !why) {
            pane=p;
            const struct {int node;LONG bit;} b[]={{nName,0},{nValue,PValue},{nLess,PLess},{nMore,PMore},{nOnlyOn,POnlyOn},{nOneDefault,POneDefault},
                {nShownOn,PShownOn},{nShownOff,PShownOff},{nAllDefault,PAllDefault},{nEveryType,PEveryType}};
            for(const auto &d:b)if(Obj o=static_cast<Obj>(layout_client::ui_button(p,d.node,3,0))) {
                button[d.node]=o;++made;
                if(d.bit)layout_client::ui_click(o,&clicked,reinterpret_cast<void *>(static_cast<intptr_t>(d.bit)));
            }
            for(int n=nItems;n<=nLastPick;++n)hide(n);
            hide(nGe);hide(nRelBox);hide(nDescBox);hide(nFieldLight+1);hide(nFieldTxt);
            for(int n=nRelLine0;n<kPanelNodes;++n)if(n!=nEveryType)hide(n);
            text(nSearchCap,L"검색창");text(nCondCap,L"고른 개성의 확률");text(nRelCap,std::wstring(model::kTypeNames[kind])+L" 목록");text(nFieldHint,L"개성 이름");
            label(nLess,L"- 5%");label(nMore,L"+ 5%");label(nOneDefault,L"이 개성 원작값");
            label(nShownOn,L"보이는 것 켜기");label(nShownOff,L"보이는 것 끄기");label(nAllDefault,L"원작 목록으로");label(nEveryType,L"네 유형 똑같이");
            if(made!=sizeof(b)/sizeof(b[0]))why=6;
        }
    }
    log_event("hire_pick_panel",why,made,dialog?dword(dialog+0x130,0x10):0u);
}
static void make_room() {
    int x=0,y=0;if(layout_client::ui_position(dialog,&x,&y)!=0)return;
    const int over=x+1546+kPanelW+8-1920;
    if(over>0)layout_client::ui_move(dialog,x-over,y);
}
static void labels() {
    relabel=false;
    label(nName,focus?name_of(focus)+(on(focus)?L" (켜짐)":L" (꺼짐)"):std::wstring(L"개성 미선택"));
    label(nValue,focus?std::to_wstring(prob(focus))+L"%":std::wstring(L"-"));
    for(int k:{static_cast<int>(nValue),static_cast<int>(nLess),static_cast<int>(nMore),static_cast<int>(nOneDefault)})if(button[k])layout_client::ui_enable(button[k],focus?1:0);
    label(nOnlyOn,only_on?L"모두 보기":L"켜진 것만");
    text(nSummary0,!focus?std::wstring(L"줄 = 켜고 끄기 · 확률 = 숫자 입력"):model::original_class(focus)?L"원작: "+std::wstring(kind_text(focus))+L" · "+std::to_wstring(model::original_prob(focus))+L"%":
        std::wstring(L"원작엔 안 나옴"));
    text(nSummary0+1,every?L"네 유형에 이 목록을 넣음 · 「결정」":L"「결정」을 눌러야 반영됩니다");
    text(nCount,L"켜짐 "+std::to_wstring(std::count_if(all.begin(),all.end(),[](int id) {return on(id)!=0;}))+L" · 표시 "+std::to_wstring(shown.size()));
}
static void field_frame() {
    std::wstring key,comp;
    const LONG rev=InterlockedCompareExchange(&hire_search::revision,0,0);const bool typing=InterlockedCompareExchange(&hire_search::focused,0,0)!=0;
    AcquireSRWLockShared(&hire_search::lock);key=hire_search::word_;comp=hire_search::comp;ReleaseSRWLockShared(&hire_search::lock);
    bool letters=!key.empty();for(wchar_t c:key)if(!((c>=L'a' && c<=L'z') || (c>=L'A' && c<=L'Z')))letters=false;
    const std::wstring read=letters?ksearch::keys_to_hangul(key):key,seen=read+comp;
    if(rev!=revision) {
        revision=rev;
        if(read!=word_now) {word_now=read;dirty=true;}
        text(nFieldLight,seen);layout_client::ui_node_visible(pane,nFieldLight,seen.empty()?0:1);layout_client::ui_node_visible(pane,nFieldHint,seen.empty()?1:0);
    }
    static int r[kPanelNodes*5];int at[4]={};
    if(layout_client::ui_node_rects(pane,r,kPanelNodes)>=kPanelNodes) {
        const int *f=r+nField*5;
        if(f[2]>20 && f[3]>20 && f[0]>=0 && f[1]>=0 && f[0]+f[2]<=1920 && f[1]+f[3]<=1080)memcpy(at,f,sizeof(at));
    }
    AcquireSRWLockExclusive(&hire_search::lock);memcpy(hire_search::rect,at,sizeof(at));ReleaseSRWLockExclusive(&hire_search::lock);
    if(at[2])drawn_field::publish(drawn_field::SPick,at,seen,L"개성 이름",typing,pane,dialog);else drawn_field::clear(drawn_field::SPick);
}
static void set_prob(int id,int v) {if(model::usable(id)) {prob(id)=static_cast<unsigned char>(v<0?0:v>100?100:v);every=false;dirty=true;}}
static void pad() {   // the original number pad under the value
    static int r[kPanelNodes*5];int x=1200,y=350;
    if(layout_client::ui_node_rects(pane,r,kPanelNodes)>=kPanelNodes && r[nValue*5+2]>0) {
        const int *v=r+nValue*5;x=(std::max)(8,(std::min)(v[0]+v[2]-302,1920-310));y=v[1]+v[3]+4;
        if(y+372>1072)y=(std::max)(8,v[1]-376);
    }
    const int id=focus;
    const bool ok=unified_dialogs::number_pad_at(x,y,prob(id),0,100,[id](bool yes,int v) {if(yes && up && !finished) {if(v>0 && v!=prob(id) && model::usable(id))on(id)=1;set_prob(id,v);}});
    log_event("hire_pick_pad",static_cast<unsigned>(id),ok?1u:0u);
}
static void press(LONG bits) {
    const model::Config d;
    every=false;
    if(focus && bits&PLess)set_prob(focus,prob(focus)-model::kStep);
    if(focus && bits&PMore)set_prob(focus,prob(focus)+model::kStep);
    if(focus && bits&POneDefault) {on(focus)=d.on[kind][focus];set_prob(focus,d.prob[kind][focus]);}
    if(focus && bits&PValue)pad();
    if(bits&POnlyOn)only_on=!only_on;
    if(bits&(PShownOn|PShownOff))for(int id:shown)on(id)=bits&PShownOn?1:0;
    if(bits&PAllDefault) {memcpy(cfg.on[kind],d.on[kind],sizeof(cfg.on[kind]));memcpy(cfg.prob[kind],d.prob[kind],sizeof(cfg.prob[kind]));only_on=false;hire_search::clear();}
    if(bits&PEveryType) {model::copy_traits(cfg,kind);every=true;log_event("hire_pick_every_type",static_cast<unsigned>(kind+1),static_cast<unsigned>(model::enabled(cfg,kind)));}
    dirty=true;
}
static void tick() {   // title frame while the list is open
    if(!up || finished)return;
    read_ticks();
    layout_client::UiScope scope(kOwner);
    if(!scope.ok || !pane) {if(dirty)refill();return;}
    layout_client::ui_follow(pane,dialog);
    if(dword(dialog,0x40)&1)make_room();
    field_frame();
    if(const LONG bits=InterlockedExchange(&pending,0))press(bits);
    if(dirty)refill();
    if(relabel)labels();
    if(ask_pad) {ask_pad=false;pad();}
    int x=0,y=0;const bool placed=layout_client::ui_position(dialog,&x,&y)==0;
    InterlockedExchange(&hire_search::col0,placed?x+kNameLeft+kNameW+2:0);InterlockedExchange(&hire_search::col1,placed?x+kNameLeft+kNameW+kDiceW-2:0);
    Obj lit[16];int n=0;for(Obj o:button)if(o && n<16)lit[n++]=o;
    layout_client::ui_hover_reset(reinterpret_cast<void *const *>(lit),n);
}
static void done(Obj) {   // the window closed (결정, 뒤로, right click, Esc), game UI thread
    if(!up || finished)return;
    const unsigned how=dword(dialog,0x178);
    accepted=how==0x7FFFFFFD;
    if(accepted) {std::vector<int> v;for(Link *l=list_first(picked_list);l && v.size()<400;l=l->next)v.push_back(id_of(l->value));model::merge(cfg.on[kind],shown,v);}
    finished=true;hire_search::stop();
    log_event("hire_pick_done",accepted?1u:0u,static_cast<unsigned>(model::enabled(cfg,kind))|static_cast<unsigned>(kind+1)<<16,how);
}
static void forget_panel() {   // the panel goes with its window: the Layout ledger drops it first
    if(pane) {layout_client::UiScope scope(kOwner);if(scope.ok)layout_client::ui_forget(pane);}
    pane=nullptr;memset(button,0,sizeof(button));
}
static void free_lists() {if(lists) {list_free(rows_list);list_free(picked_list);list_free(initial_list);lists=false;}}
static bool release() {   // the title is on top again: the window leaves the shared slot (pick_window.h). False = ask again
    if(!up || !finished)return false;
    Obj app=fn<Obj(__fastcall *)()>(GA(GA_14DAE0))(),context=app?pointer(app,0x210):nullptr;
    if(!context)return false;
    forget_panel();
    const pick_window::Released r=pick_window::release(reinterpret_cast<Obj *>(image+GA(GA_27D6CF0)),dialog,&picked_list,context);
    log_event("hire_pick_released",static_cast<unsigned>(r));
    free_lists();up=false;dialog=nullptr;
    return true;
}
static void drop() {hire_search::stop();forget_panel();up=finished=false;dialog=nullptr;}   // the title itself goes
static bool open(const model::Config &from,int type) {
    if(up || type<0 || type>=model::kTypes)return false;
    kind=type;every=false;
    if(!tables()) {log_event("hire_pick_tables");return false;}
    if(!load_traits())return false;
    cfg=from;ask_pad=false;
    only_on=false;word_now.clear();focus=0;shown=all;dirty=false;relabel=true;last_page=nullptr;
    free_lists();new_list(rows_list);new_list(picked_list);new_list(initial_list);lists=true;
    for(int id:all) {list_add(rows_list,trait(id));if(on(id))list_add(initial_list,trait(id));}
    alignas(16) unsigned char config[0x400]={};
    fn<Obj(__fastcall *)(Obj)>(GA(GA_4799D0))(config);
    *reinterpret_cast<GameList **>(config)=&rows_list;
    *reinterpret_cast<const Tab **>(config+8)=tabs;*reinterpret_cast<unsigned char **>(config+0x10)=cols;
    *reinterpret_cast<unsigned *>(config+0x18)=2;*reinterpret_cast<unsigned *>(config+0x1C)=static_cast<unsigned>(all.size());*reinterpret_cast<unsigned *>(config+0x20)=0;
    static std::wstring ask[model::kTypes];ask[kind]=std::wstring(model::kTypeNames[kind])+L"에게 나올 개성을 고르세요";   // lives on: the window keeps the pointer
    *reinterpret_cast<const wchar_t **>(config+0x28)=ask[kind].c_str();
    *reinterpret_cast<GameList **>(config+0x30)=&initial_list;
    *reinterpret_cast<GameList **>(config+0x80)=&picked_list;*reinterpret_cast<unsigned *>(config+0x88)=1;
    fn<void(__fastcall *)(Obj,int)>(GA(GA_45D960))(config,0);
    fn<void(__fastcall *)(Obj)>(GA(GA_47F8F0))(config);
    dialog=pointer(image,GA(GA_27D6CF0));
    if(!dialog) {log_event("hire_pick_no_window");free_lists();return false;}
    InterlockedExchange(&pending,0);finished=accepted=false;revision=-1;
    build_panel();
    ticked=on_rows();last_page=page_now();up=true;
    if(pane)hire_search::start();
    alignas(16) unsigned char local[0x40]={};
    *reinterpret_cast<void ***>(local)=ui_callable::vtable;*reinterpret_cast<void (**)(Obj)>(local+8)=&done;*reinterpret_cast<void **>(local+0x38)=local;
    Obj holder=dialog;
    fn<void(__fastcall *)(Obj,const char *,Obj *,void *)>(GA(GA_4610E0))(fn<Obj(__fastcall *)()>(GA(GA_11040))(),"CDialogOpenStateBase<CDataSelectDlgBase<Data>>",&holder,local);
    log_event("hire_pick_open",static_cast<unsigned>(all.size()),static_cast<unsigned>(ticked.size()),(pane?1u:0u)|static_cast<unsigned>(kind+1)<<8);
    return true;
}
}
