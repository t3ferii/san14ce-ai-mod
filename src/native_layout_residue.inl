#pragma once
// compat1211-13 (user 2026-12-11 「layout.dll 문제는 해결 못하는건가? 잔상남는것도? … 둘다 한빌드로 진행해봐」, docs/SETTINGS_LIVE.md 3,
// UI_RESOURCE_LIFECYCLE 8): the installer points some ScreenLayout records at our bank (buttons, rows, panels of a feature). When
// that feature does not install in this run (Layout refused or yielded its hooks, a guard or address gate switched it off), the
// installed pictures stayed on screen ("찌꺼기", local541 위임 버튼). This puts the record back to the entry the installer would
// restore, in memory only and only for this run: the files are never written.
//  Where the game keeps the parsed index (current Steam build, decomp 159A80/11A660/13BB50/13E3D0):
//   app = 14DAE0(); reader = app+0x30 (CPackageInfo, vtable 138AC00, made by 13E320 for the seven boot rdb files);
//   reader+0x28 = app+0x210 (the resource manager); manager+0x130 = entry count;
//   reader+0x38 u64[] offset, +0x40 u64[] size, +0x48 u16[] part<<12|bank (13BB50 parses "offset@size#bank&part"; no '#' = 0xFFF,
//   no '&' = 0xF). 13E3D0 opens an entry from exactly these three values (and the manager's entry state), so the three are the
//   whole locator; the bank file of the restored value is opened by the same open path as any original entry.
//  Our entries: bank = input_state.json layout.bank (24..31, only ours), offset/size = traits9_layout.json records. The previous
//  entry = input_state.json layout.previous_entries (what Reset-TraitLayout puts back first).
//  When: once after the module rows (split_activate) and again after the late rows, on the boot thread before any game screen of
//  these records is built (they belong to the main map, lists and pre-game screens, not the title). A worker retries while the
//  index is not there yet. Each record is decided once; only the mod window's switch (group_set) moves it again.
//  refactor1214-19 (user 2026-12-16 「다시시작해야 바뀌는것들 즉시 적용으로 바꿀 수 있나?」「제안대로 진행」, SETTINGS_LIVE 2-2-8): once a game
//  screen was shown the game keeps the main-screen, speed HUD / popup and footer records for the rest of the process, so they cannot be
//  exchanged at a later title. They stay ours, and a screen built while its feature is off hides what we added (Keep, mask_plan).
namespace layout_residue {
enum Group : unsigned char {kNone=0,kSpeed,kAuto,kOfficer,kLord,kAdjacency};
struct Owned {unsigned ktid;Group group;};
// The KTID sets of distribution/SplitManage.ps1 Get-TraitLayoutPlan (speed / auto / officer) and traits9_layout.json lord_change,
// expert_adjacency_presets. CCZ records (ccz DLL) and the title row (already built) are not handled here.
static const Owned kOwned[]={
    {0x301526D7u,kSpeed},{0xFEA5F28Cu,kSpeed},{0x40F993CEu,kSpeed},{0x454A1BCCu,kSpeed},
    {0x24E16FBEu,kAuto},{0x036BB544u,kAuto},{0x4478851Eu,kAuto},{0x4ACE73EEu,kAuto},
    {0xA3B4A82Eu,kOfficer},{0xA8EDFDA8u,kOfficer},{0x52337EC8u,kOfficer},
    {0xD8913AB2u,kLord},{0xDA74DA9Fu,kAdjacency},
};
struct Record {unsigned ktid;Group group;bool have_mod,have_prev,done,found;unsigned long long mod_off,mod_size,prev_off,prev_size;unsigned short prev_bp,mod_bp;unsigned index;
#ifndef NO_RUNTIME_LOG
    unsigned seen_use;   // the last use logged (layout_residue_use)
#endif
};
// refactor1214-18: A3B4A82E (00_03_00_list_re, the list window 37 functions share) differs from the original by one 88-byte Preset that
// draws nothing (tools/build_native_panels.py), and the game reads it once per process: 8A9140 (title phase 4) keeps 40 common layouts,
// this one among them, until the process ends. It therefore stays ours whether the officer search is on or off - put back, a later
// switch-on found 37 nodes instead of 38 and no panel until the next launch.
// refactor1214-19, how a record follows its feature:
//  kSwap   the index entry is exchanged (the game must not hold it, movable()).
//  kQuiet  stays ours always: it differs from the original only by an 88-byte Preset without children, which draws nothing
//          (A3B4A82E node 37; D8913AB2 cmn_footer_re_cn node 24, the 군주 변경 button place).
//  kSpare  an "_en" layout whose name the game's code never asks for (no such string in the EXE); only our windows open it, so the entry may
//          be exchanged at any time.
//  kMask   stays ours while the screen hooks below are in: a screen built with the feature off gets the original look back through the
//          original's own calls (931DA0 hide, 932940 node size, 8782B0 control width). 4452B0 and 886870 do the same right after their
//          layout load (node 46, the same 192x48 button shape as ours, is hidden by its parent 88-byte Preset).
enum Keep : unsigned char {kSwap=0,kQuiet,kSpare,kMask};
inline Keep keep_of(unsigned ktid) {
    switch(ktid) {
    case 0xA3B4A82Eu:case 0xD8913AB2u:return kQuiet;
    case 0x4478851Eu:case 0x4ACE73EEu:case 0xA8EDFDA8u:case 0x52337EC8u:return kSpare;
    case 0x40F993CEu:case 0x454A1BCCu:case 0x24E16FBEu:case 0x036BB544u:return kMask;
    default:return kSwap;
    }
}
inline bool quiet(unsigned ktid) {return keep_of(ktid)==kQuiet;}
// What a screen built with the feature off loses. Nodes [first,last) are ours and get hidden; size = nodes we widened for the two extra
// speed buttons, object = the control's own width (8704F0 copied it from the root node before our hook runs). Every from-value is checked
// on the live object first. The compared bytes: tools/build_native_panels.py parse_body, ours against the original record.
enum Screen : unsigned char {kPopup=0,kHud,kMain,kScreens};
struct Resize {unsigned char node;short from,to;};
struct MaskPlan {Group group;unsigned ktid;unsigned char first,last;Resize size[2];short object_from,object_to;};
inline MaskPlan mask_plan(unsigned screen,unsigned count) {
    if(screen==kPopup && count==12)return {kSpeed,0x40F993CEu,8,12,{{0,284,160},{1,364,240}},284,160};   // 00_02_00_mein_offset_14, original 8
    if(screen==kHud && count==32)return {kSpeed,0x454A1BCCu,0,0,{{18,284,160},{19,364,240}},0,0};         // 00_02_00_mein_offset_12, same count
    // 00_02_00_mein / _pk: 86 / 90 original nodes + one to three copies of three (native_auto_commands.inl copy_roots)
    if(screen==kMain && (count==89 || count==92 || count==95))return {kAuto,0x24E16FBEu,86,static_cast<unsigned char>(count),{},0,0};
    if(screen==kMain && (count==93 || count==96 || count==99))return {kAuto,0x036BB544u,90,static_cast<unsigned char>(count),{},0,0};
    return {};
}
constexpr unsigned kMaxRecords=sizeof(kOwned)/sizeof(kOwned[0]);
inline Record records[kMaxRecords];
inline unsigned record_count,bank;
inline volatile LONG loaded,scanning,worker;

// ---- pure helpers (tests/layout_residue_fixture.cpp) ----
inline int hex_digit(char c) {return c>='0'&&c<='9'?c-'0':c>='a'&&c<='f'?c-'a'+10:c>='A'&&c<='F'?c-'A'+10:-1;}
// "offset@size#bank&part" as 13BB50 reads it. false = not that shape.
inline bool parse_locator(const char *s,size_t n,unsigned long long &off,unsigned long long &size,unsigned short &bp) {
    unsigned long long v[2]={0,0};unsigned b=0xFFF,part=0xF;int field=0;bool digits=false;
    for(size_t i=0;i<n && s[i];++i) {
        const char c=s[i];
        if(c=='@'){if(field!=0||!digits)return false;field=1;digits=false;continue;}
        if(c=='#'){if(field!=1||!digits)return false;field=2;b=0;digits=false;continue;}
        if(c=='&'){if(field<1||!digits)return false;field=3;part=0;digits=false;continue;}
        const int d=hex_digit(c);if(d<0)return false;digits=true;
        if(field<2)v[field]=v[field]*16+static_cast<unsigned>(d);
        else if(field==2)b=(b*16+static_cast<unsigned>(d))&0xFFFFu;
        else part=static_cast<unsigned>(d);
    }
    if(field<1||!digits)return false;
    off=v[0];size=v[1];bp=static_cast<unsigned short>(((part&0xF)<<12)|(b&0xFFF));
    return true;
}
inline int b64_value(char c) {return c>='A'&&c<='Z'?c-'A':c>='a'&&c<='z'?c-'a'+26:c>='0'&&c<='9'?c-'0'+52:c=='+'?62:c=='/'?63:-1;}
inline size_t b64_decode(const char *s,size_t n,unsigned char *out,size_t cap) {
    unsigned acc=0;int bits=0;size_t k=0;
    for(size_t i=0;i<n;++i) {
        const int v=b64_value(s[i]);if(v<0)continue;
        acc=(acc<<6)|static_cast<unsigned>(v);bits+=6;
        if(bits>=8){bits-=8;if(k<cap)out[k]=static_cast<unsigned char>(acc>>bits);++k;}
    }
    return k<=cap?k:0;
}
// An IDRK index entry: u64 locator length at +16, the locator (with its 0) at the end.
inline bool entry_locator(const unsigned char *e,size_t n,unsigned long long &off,unsigned long long &size,unsigned short &bp) {
    if(n<40)return false;
    unsigned long long len=0;memcpy(&len,e+16,8);
    if(!len || len>n-40)return false;
    return parse_locator(reinterpret_cast<const char *>(e+n-len),static_cast<size_t>(len),off,size,bp);
}
inline const char *skip_ws(const char *p,const char *end) {while(p<end && (*p==' '||*p=='\t'||*p=='\r'||*p=='\n'||*p==':'))++p;return p;}
inline bool read_number(const char *p,const char *end,unsigned long long &v) {
    p=skip_ws(p,end);bool any=false;v=0;
    while(p<end && *p>='0' && *p<='9'){v=v*10+static_cast<unsigned>(*p-'0');++p;any=true;}
    return any;
}
// The end of the JSON value (array/object) that starts at p ('[' or '{'), strings skipped.
inline const char *value_end(const char *p,const char *end) {
    int depth=0;bool str=false;
    for(;p<end;++p) {
        const char c=*p;
        if(str){if(c=='\\')++p;else if(c=='"')str=false;continue;}
        if(c=='"')str=true;
        else if(c=='['||c=='{')++depth;
        else if((c==']'||c=='}') && --depth==0)return p+1;
    }
    return nullptr;
}
inline const char *find_text(const char *p,const char *end,const char *t) {
    const size_t n=strlen(t);
    for(;p+n<=end;++p)if(!memcmp(p,t,n))return p;
    return nullptr;
}
inline Group group_of(unsigned ktid) {for(const Owned &o:kOwned)if(o.ktid==ktid)return o.group;return kNone;}
// Fills records from the two JSON texts. Returns the number with both entries known.
inline unsigned load_texts(const char *state,size_t state_n,const char *patch,size_t patch_n) {
    record_count=0;bank=0;
    const char *se=state+state_n,*pe=patch+patch_n;
    const char *layout=find_text(state,se,"\"layout\"");if(!layout)return 0;
    const char *lb=find_text(layout,se,"{");const char *le=lb?value_end(lb,se):nullptr;if(!le)return 0;
    const char *bk=find_text(lb,le,"\"bank\"");unsigned long long b=0;
    if(!bk || !read_number(bk+6,le,b) || b<24 || b>31)return 0;
    bank=static_cast<unsigned>(b);
    const char *prev=find_text(lb,le,"\"previous_entries\"");
    const char *pb=prev?find_text(prev,le,"{"):nullptr;const char *pend=pb?value_end(pb,le):nullptr;
    const char *rec=find_text(patch,pe,"\"records\"");
    const char *rb=rec?find_text(rec,pe,"["):nullptr;const char *rend=rb?value_end(rb,pe):nullptr;
    unsigned complete=0;
    for(const Owned &o:kOwned) {
        Record r{};r.ktid=o.ktid;r.group=o.group;
        char key[24];sprintf_s(key,"\"%u\"",o.ktid);
        if(pend) if(const char *k=find_text(pb,pend,key)) {
            const char *q=find_text(k+strlen(key),pend,"\"");
            const char *qe=q?find_text(q+1,pend,"\""):nullptr;
            if(qe) {
                unsigned char entry[512];
                const size_t n=b64_decode(q+1,static_cast<size_t>(qe-q-1),entry,sizeof(entry));
                r.have_prev=n && entry_locator(entry,n,r.prev_off,r.prev_size,r.prev_bp) && static_cast<unsigned>(r.prev_bp&0xFFFu)!=bank;
            }
        }
        if(rend) {
            char kt[32];sprintf_s(kt,"\"ktid\": %u",o.ktid);
            const char *k=find_text(rb,rend,kt);
            if(!k){sprintf_s(kt,"\"ktid\":%u",o.ktid);k=find_text(rb,rend,kt);}
            if(k) {
                const char *ob=k;while(ob>rb && *ob!='{')--ob;
                const char *oe=value_end(ob,rend);
                const char *fo=oe?find_text(k,oe,"\"offset\""):nullptr,*fs=oe?find_text(k,oe,"\"size\""):nullptr;
                r.have_mod=fo && fs && read_number(fo+8,oe,r.mod_off) && read_number(fs+6,oe,r.mod_size);
            }
        }
        records[record_count++]=r;
        if(r.have_mod && r.have_prev)++complete;
    }
    return complete;
}
// The new locator of one runtime entry: true = write prev (the feature is out), false = leave it.
// masks: the screen hooks are in (kMask records stay ours).
inline bool stays(const Record &r,bool masks) {return quiet(r.ktid) || (masks && keep_of(r.ktid)==kMask && !r.done);}
inline bool should_restore(const Record &r,bool active,bool masks) {return !active && r.have_mod && r.have_prev && !r.done && !stays(r,masks);}
// refactor1214-18: may the mod window move this record now? use = how the game holds the entry: references (24 bits) | data loaded << 24,
// ~0u = unreadable. The first title visit stays allowed as before (no game screen of these records was built yet).
inline bool movable(const Record &r,bool first_visit,unsigned use,bool masks) {
    return stays(r,masks) || keep_of(r.ktid)==kSpare || first_visit || use==0;
}
// The groups that are no use without our pictures. battle_rules works without its preset rows (records left out by an older install).
inline bool needs_records(unsigned g) {return g!=kAdjacency;}
// The manager's 16-byte entry i in its chunked table (13E3D0): base + stride*(i/per) + 16*(i%per).
inline size_t entry_offset(unsigned i,unsigned per,unsigned stride) {
    return static_cast<size_t>(stride*(i/per))+static_cast<size_t>(i%per)*16;
}

#if !defined(SPLIT_MODULE_FIXTURE) && !defined(LAYOUT_RESIDUE_FIXTURE)
inline bool read_file(const wchar_t *name,char **out,size_t *n) {
    wchar_t path[MAX_PATH];if(!mod_ini_path(path,name))return false;
    HANDLE h=CreateFileW(path,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,0,nullptr);
    if(h==INVALID_HANDLE_VALUE)return false;
    LARGE_INTEGER size{};bool ok=GetFileSizeEx(h,&size) && size.QuadPart>0 && size.QuadPart<(8<<20);
    char *buf=ok?static_cast<char *>(HeapAlloc(GetProcessHeap(),0,static_cast<size_t>(size.QuadPart))):nullptr;
    DWORD got=0;ok=buf && ReadFile(h,buf,static_cast<DWORD>(size.QuadPart),&got,nullptr) && got==size.QuadPart;
    CloseHandle(h);
    if(!ok){if(buf)HeapFree(GetProcessHeap(),0,buf);return false;}
    *out=buf;*n=got;return true;
}
inline bool load() {
    if(InterlockedCompareExchange(&loaded,0,0))return record_count!=0;
    char *state=nullptr,*patch=nullptr;size_t sn=0,pn=0;
    const bool a=read_file(L"backup\\input_state.json",&state,&sn),b=read_file(L"build\\input_package\\traits9_layout.json",&patch,&pn);
    const unsigned complete=a && b?load_texts(state,sn,patch,pn):0;
    if(state)HeapFree(GetProcessHeap(),0,state);
    if(patch)HeapFree(GetProcessHeap(),0,patch);
    InterlockedExchange(&loaded,1);
    log_event("layout_residue_load",complete,record_count|(bank<<16),(a?1u:0u)|(b?2u:0u));
    return complete!=0;
}
inline bool owner_ok(const char *owner) {
    const San14LayoutApiV1 *api=layout_client::get();
    if(!api || !api->hook_owner_state)return true;   // no manager: the switch alone decides
    const int s=api->hook_owner_state(owner);
    return s==LAYOUT_STATE_PENDING || s==LAYOUT_STATE_INSTALLED || s==LAYOUT_STATE_CHAINED;
}
inline bool active(Group g);
inline int owner_state(const char *owner) {
    const San14LayoutApiV1 *api=layout_client::get();
    return api && api->hook_owner_state?api->hook_owner_state(owner):-1;
}
// ---- kMask: the three screens built with our records ----
static const char kMaskOwner[]="layout_residue";
inline bool masks_in,mask_tried;
inline void *next_ready[kScreens];
// A refused or yielded hook = no masks: the records are exchanged as before. So are the records of a group whose own hooks gave way to
// another mod (its screens then belong to that mod, as before refactor1214-19); off or never registered (REMOVED / PENDING) = masked.
inline bool masks_ready(Group g=kNone) {
    if(!masks_in)return false;
    const int s=owner_state(kMaskOwner);
    if(s!=LAYOUT_STATE_PENDING && s!=LAYOUT_STATE_INSTALLED && s!=LAYOUT_STATE_CHAINED)return false;
    const char *feature=g==kSpeed?"speed_buttons":g==kAuto?"auto_buttons":nullptr;
    const int f=feature?owner_state(feature):LAYOUT_STATE_PENDING;
    return f!=LAYOUT_STATE_YIELDED && f!=LAYOUT_STATE_REFUSED;
}
// Is the record of this screen ours in the game's index (found by scan, not put back)?
inline bool ours(unsigned ktid) {
    for(unsigned k=0;k<record_count;++k)if(records[k].ktid==ktid)return records[k].found && records[k].have_prev && !records[k].done;
    return false;
}
// On the thread that builds the screen, right after the original prepared its nodes (8704F0, 92D550) and before any control is made.
// Returns hidden nodes | resized nodes << 8 | own width << 16.
static unsigned mask_nodes(Obj layout,const MaskPlan &p,unsigned screen) {
    unsigned hidden=0,resized=0,own=0;
    __try {
        Obj table=layout+0x130,nodes=pointer(table,8);
        if(!nodes)return 0;
        for(unsigned n=p.first;n<p.last;++n) {
            fn<void(__fastcall *)(Obj,unsigned,int)>(GA(GA_931DA0))(table,n,0);
            if(Obj node=pointer(nodes,n*8))if(dword(node,0x104)&0x40u)++hidden;
        }
        for(const Resize &s:p.size) {
            Obj node=s.to?pointer(nodes,s.node*8u):nullptr;
            const unsigned wh=node?dword(node,0xF0):0;   // i16 width, i16 height
            if(!node || static_cast<short>(wh&0xFFFFu)!=s.from)continue;
#ifndef NO_RUNTIME_LOG
            Obj place=pointer(node,0xE8);const unsigned x=place?dword(place,0x30):0,y=place?dword(place,0x34):0;
#endif
            fn<void(__fastcall *)(Obj,int,int)>(GA(GA_932940))(node,s.to,static_cast<short>(wh>>16));
            if(static_cast<short>(dword(node,0xF0)&0xFFFFu)==s.to)++resized;
#ifndef NO_RUNTIME_LOG
            // value = size after, hex = anchor byte (0 = left/top) | 0x100 when the place changed
            log_event("layout_residue_size",(screen<<8)|s.node,dword(node,0xF0),
                (dword(node,0x10C)&0xFFu)|(place && (dword(place,0x30)!=x || dword(place,0x34)!=y)?0x100u:0u));
#else
            (void)screen;
#endif
        }
        if(p.object_to && static_cast<int>(dword(layout,0x28))==p.object_from) {
            fn<void(__fastcall *)(Obj,int)>(GA(GA_8782B0))(layout,p.object_to);own=1;
        }
    } __except(EXCEPTION_EXECUTE_HANDLER) {log_event("layout_residue_mask_fault",screen,hidden,resized);}
    return hidden|(resized<<8)|(own<<16);
}
static void mask_screen(unsigned screen,Obj layout) {
    if(!layout)return;
    const unsigned count=dword(layout+0x130,0x10);
    const MaskPlan p=mask_plan(screen,count);
    if(p.group==kNone || !ours(p.ktid))return;
    const bool on=active(p.group);
    const unsigned done=on?0u:mask_nodes(layout,p,screen);
    log_event("layout_residue_mask",screen|(count<<8),done,on?1u:0u);   // one line per built screen: the game makes all three anew on each entry
}
template<unsigned S> static unsigned long long __fastcall screen_ready(Obj layout,unsigned long long a,unsigned long long b,unsigned long long c) {
    const unsigned long long result=next_or<unsigned long long(__fastcall *)(Obj,unsigned long long,unsigned long long,unsigned long long)>(next_ready[S],GA(GA_8706D0))(layout,a,b,c);
    mask_screen(S,layout);
    return result;
}
// Once, before the first scan; only when the installer put a kMask record in. vt+0x140 (slot 40) of the three screen classes = 8706D0.
inline void mask_connect() {
    if(mask_tried || !load())return;
    mask_tried=true;
    bool any=false;
    for(unsigned k=0;k<record_count;++k)any|=keep_of(records[k].ktid)==kMask && records[k].have_mod && records[k].have_prev;
    if(!any || !GA(GA_931DA0) || !GA(GA_932940) || !GA(GA_8782B0))return;
    layout_client::Transaction tx;
    if(layout_client::vt(GA(GA_1476F98),reinterpret_cast<void *>(&screen_ready<kPopup>),&next_ready[kPopup])<=0 ||   // below 0 = why Layout refused it
       layout_client::vt(GA(GA_14772C8),reinterpret_cast<void *>(&screen_ready<kHud>),&next_ready[kHud])<=0 ||
       layout_client::vt(GA(GA_13D9220),reinterpret_cast<void *>(&screen_ready<kMain>),&next_ready[kMain])<=0) {
        log_event("layout_residue_mask_rejected",0,0,0);return;
    }
    tx.done=true;masks_in=true;
}
// One line per group each scan: flag, raw owner state (-1 no manager, 0 pending or no hooks) and the decision.
inline void log_groups() {
    const auto &f=mod_features;
    log_event("layout_residue_group",kSpeed,(f.speed_buttons?1u:0u)|(active(kSpeed)?2u:0u),static_cast<unsigned>(owner_state("speed_buttons")));
    log_event("layout_residue_group",kAuto,(f.auto_search||f.auto_reward?1u:0u)|(active(kAuto)?2u:0u),static_cast<unsigned>(owner_state("auto_buttons")));
    log_event("layout_residue_group",kOfficer,(f.officer_filter?1u:0u)|(active(kOfficer)?2u:0u),static_cast<unsigned>(owner_state("officer_filter")));
    log_event("layout_residue_group",kLord,(f.lord_change?1u:0u)|(active(kLord)?2u:0u),static_cast<unsigned>(owner_state("lord_change")));
    log_event("layout_residue_masks",masks_in?1u:0u,masks_ready()?1u:0u,static_cast<unsigned>(owner_state(kMaskOwner)));
    log_event("layout_residue_group",kAdjacency,(f.battle_rules?1u:0u)|(active(kAdjacency)?2u:0u),0xFFFFFFFFu);
}
inline bool active(Group g) {
    const auto &f=mod_features;
    switch(g) {
    case kSpeed:return f.speed_buttons && owner_ok("speed_buttons");
    case kAuto:return (f.auto_search || f.auto_reward) && owner_ok("auto_buttons");
    case kOfficer:return f.officer_filter && owner_ok("officer_filter");
    case kLord:return f.lord_change && owner_ok("lord_change");
    case kAdjacency:return f.battle_rules;
    default:return true;
    }
}
struct Index {Obj offs,sizes,bps;unsigned count;};
static bool find_index(Index &x) {   // SEH: memory reads of the game's objects only
    __try {
        Obj app=fn<Obj(__fastcall *)()>(GA(GA_14DAE0))();
        if(!app)return false;
        Obj reader=pointer(app,0x30),manager=pointer(app,0x210);
        if(!reader || !manager || pointer(reader,0x28)!=manager)return false;
        x.count=dword(manager,0x130);x.offs=pointer(reader,0x38);x.sizes=pointer(reader,0x40);x.bps=pointer(reader,0x48);
        return x.offs && x.sizes && x.bps && x.count && x.count<4000000u;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
static bool read_entry(const Index &x,unsigned i,unsigned long long &off,unsigned long long &size,unsigned short &bp) {
    __try {
        bp=reinterpret_cast<const unsigned short *>(x.bps)[i];
        off=reinterpret_cast<const unsigned long long *>(x.offs)[i];size=reinterpret_cast<const unsigned long long *>(x.sizes)[i];
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
static bool write_entry(const Index &x,unsigned i,unsigned long long off,unsigned long long size,unsigned short bp) {
    __try {
        reinterpret_cast<volatile unsigned short *>(x.bps)[i]=bp;
        reinterpret_cast<volatile unsigned long long *>(x.offs)[i]=off;reinterpret_cast<volatile unsigned long long *>(x.sizes)[i]=size;
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
// One pass over the index. Returns false when the index is not there yet (retry).
inline bool scan() {
    if(!load())return true;   // nothing of ours installed (or unreadable): nothing to do
    Index x{};
    if(!find_index(x))return false;
    unsigned matched=0,restored=0,kept=0,faults=0;
    for(unsigned i=0;i<x.count;++i) {
        unsigned long long off=0,size=0;unsigned short bp=0;
        if(!read_entry(x,i,off,size,bp)){++faults;break;}
        if(static_cast<unsigned>(bp&0xFFFu)!=bank)continue;
        for(unsigned k=0;k<record_count;++k) {
            Record &r=records[k];
            if(!r.have_mod || r.mod_off!=off || r.mod_size!=size)continue;
            ++matched;
            r.found=true;r.index=i;r.mod_bp=bp;   // compat1211-20: kept for the mod window's switch back
            const bool on=active(r.group),masks=masks_ready(r.group);
            if(!should_restore(r,on,masks)){if(on || stays(r,masks))++kept;break;}
            if(write_entry(x,i,r.prev_off,r.prev_size,r.prev_bp)) {
                r.done=true;++restored;
                log_event("layout_residue_restore",r.ktid,i,static_cast<unsigned>(r.group)|(static_cast<unsigned>(r.prev_bp)<<8));
            } else ++faults;
            break;
        }
    }
    log_groups();
    log_event("layout_residue_scan",matched|(restored<<16),kept|(faults<<16),x.count);
    return true;
}
inline void connect_live();
inline DWORD WINAPI retry(LPVOID) {
    for(int i=0;i<240;++i) {   // up to 2 minutes
        Sleep(500);
        InterlockedExchange(&scanning,1);const bool done=scan();InterlockedExchange(&scanning,0);
        if(done){InterlockedExchange(&worker,0);return 0;}
    }
    log_event("layout_residue_no_index",0,0,0);
    InterlockedExchange(&worker,0);
    return 0;
}
inline void start() {
    connect_live();
    if(InterlockedExchange(&scanning,1))return;
    mask_connect();
    const bool done=scan();
    InterlockedExchange(&scanning,0);
    if(done || InterlockedExchange(&worker,1))return;
    HANDLE t=CreateThread(nullptr,0,&retry,nullptr,0,nullptr);
    if(t)CloseHandle(t);else InterlockedExchange(&worker,0);
}
// compat1211-20: the mod window switches a live key with screen records, once the index was found. mod = true points the group's records
// at our bank, false at the previous entry.
// refactor1214-18 (user 2026-12-15 「찌꺼기가 아직 남아있네?」「제안대로 고쳐」): not only during the first title visit. Every layout the game
// builds holds its record: the wrapper object takes one reference on the entry of its KSCLResourceHash (E0A450: 157340, +1, B44160) and
// gives it back when the layout goes (E0B590 -> B42B60: -1, at 0 B44240). At 0 the loader thread drops the data (B46010 -> B44090 ->
// B43F20 clears entry+8) and the next build reads the index again (13E3D0). So an entry with no reference and no data is not used by any
// screen, and the next screen built takes the locator written here.
// compat1211-25: our entries of the group must be in ScreenLayout.rdb.bin (the installer put them there). A key the installer left
// unchecked has none: its hooks would go in without their pictures, so it stays with the installer (「설치기에서 변경」).
inline bool group_found(unsigned g) {
    for(unsigned k=0;k<record_count;++k)if(records[k].group==g && records[k].found && records[k].have_prev)return true;
    return false;
}
static unsigned entry_use(unsigned i) {   // SEH: memory reads of the game's objects only
    __try {
        Obj app=fn<Obj(__fastcall *)()>(GA(GA_14DAE0))();
        Obj manager=app?pointer(app,0x210):nullptr;
        if(!manager || i>=dword(manager,0x130))return ~0u;
        Obj base=pointer(manager,0x128);const unsigned per=dword(manager,0x144);
        if(!base || !per)return ~0u;
        Obj entry=base+entry_offset(i,per,dword(manager,0x148));
        return (dword(entry,0)&0xFFFFFFu)|(pointer(entry,8)?1u<<24:0u);
    } __except(EXCEPTION_EXECUTE_HANDLER) {return ~0u;}
}
inline bool group_known(unsigned g) {return g && InterlockedCompareExchange(&loaded,0,0) && group_found(g);}
inline bool group_allowed(unsigned g) {
    if(!g)return false;
    if(!group_known(g))return !needs_records(g);
    const LONG visits=InterlockedCompareExchange(&settings_live::title_visits,0,0);
    const bool masks=masks_ready(static_cast<Group>(g));
    bool ok=true;
    for(unsigned k=0;k<record_count;++k) {
        Record &r=records[k];
        if(r.group!=g || !r.found || !r.have_prev)continue;
        const unsigned use=entry_use(r.index);
        const bool may=movable(r,visits<=1,use,masks);
        if(!may)ok=false;
#ifndef NO_RUNTIME_LOG
        const unsigned seen=use^0x80000000u;   // logged when it changes (0 = never looked)
        if(seen==r.seen_use)continue;
        r.seen_use=seen;
        log_event("layout_residue_use",r.ktid,use,(static_cast<unsigned>(visits)<<8)|(may?1u:0u)|(stays(r,masks)?2u:0u)|(r.done?4u:0u));
#endif
    }
    return ok;
}
inline bool group_set(unsigned g,bool mod) {
    if(!group_allowed(g))return false;
    if(mod && g==kSpeed && !owner_ok("speed_buttons"))return false;      // never show our pictures without our hooks
    if(mod && g==kAuto && !owner_ok("auto_buttons"))return false;
    if(mod && g==kOfficer && !owner_ok("officer_filter"))return false;
    if(mod && g==kLord && !owner_ok("lord_change"))return false;
    Index x{};
    const bool masks=masks_ready(static_cast<Group>(g));
    bool any=false,ok=true;
    for(unsigned k=0;k<record_count;++k) {
        Record &r=records[k];
        if(r.group!=g || !r.found || !r.have_prev || stays(r,masks))continue;
        if(!any){any=true;if(!find_index(x) || r.index>=x.count)return false;}
        const bool w=mod?write_entry(x,r.index,r.mod_off,r.mod_size,r.mod_bp):write_entry(x,r.index,r.prev_off,r.prev_size,r.prev_bp);
        if(w)r.done=!mod;else ok=false;
        log_event("layout_residue_switch",r.ktid,r.index,(mod?1u:0u)|(w?2u:0u));
    }
    return ok;
}
inline void connect_live() {settings_live::record_allowed=&group_allowed;settings_live::record_set=&group_set;settings_live::record_known=&group_known;}
#endif
}   // namespace layout_residue
