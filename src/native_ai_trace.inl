// Observation-only native AI trace (AI_TRACE_ONLY analysis build; no mod feature is published).
// Every native behaviour-tree node's Execute slot (vtable index 16, RTTI-verified list in
// ai_trace_nodes.h) is wrapped: the original runs unchanged with the same arguments and its
// result is returned unchanged. Around each top-level node call the wrapper compares a raw
// snapshot of the army (world+7E838) and troops (world+7F8D8) tables, so every change of
// action/target/relay/purpose is attributed either to that node ("node") or to code that ran
// between two node calls ("between": daily processing, combat, player commands). No game data
// is written, no thread is created (except the capture writer, ai_trace_capture=1, fn::cap), and the only native calls are the date getter 32BA50 and
// the army force getter 22CC40, both on the calling AI thread. The original call holds no lock;
// overlapping calls from other threads are marked conc=1 so analysis can discard them.
#include "host_links.h"   // combat.links (refactor stage 4.7)
#include "game_addresses.h"
#include "ai_trace_nodes.h"
#include <tlhelp32.h>
#include "package_names.h"   // 리팩토링 1.5단계: feature packages count as the mod's own DLLs
#if !defined(NO_RUNTIME_LOG) && !defined(AI_TRACE_FIXTURE)
#include "ai_trace_turn_hooks.h"   // entry-hook rows (fn::install -> turn::install, local339)
#include "ai_capture.h"            // first-run capture core (fn::cap, local343)
#endif
#include <string>
#include <utility>
#include <vector>
namespace ai_trace {
constexpr unsigned kNodes=sizeof(trace_nodes)/sizeof(trace_nodes[0]);
constexpr unsigned kArmyTable=0x7E838,kTroopsTable=0x7F8D8,kMax=500;
constexpr unsigned kArmyLo=0x10,kArmyHi=0x70,kTroopsLo=0x10,kTroopsHi=0x90;
struct Snapshot {
    Obj army_ptr[kMax+1],troops_ptr[kMax+1];
    unsigned char army[kMax+1][kArmyHi-kArmyLo];
    unsigned char troops[kMax+1][kTroopsHi-kTroopsLo];
    unsigned char army_ai[kMax+1][8];   // +1F0 행동 비트(u32), +1F4 병참 단절 목표 부대(u32) (2026-11-10)
    unsigned char army_hold[kMax+1][6]; // +13E 위보 유인 칸(u16), +140..+142 보류 명령 행동·종류·목표 (2026-11-25)
};
constexpr unsigned kArmyAi=0x1F0,kArmyHold=0x13E,kHoldBytes=6;
static Snapshot *last_state,*scratch;
static bool have_last;
static SRWLOCK lock=SRWLOCK_INIT;
static volatile LONG installed,active;
static thread_local unsigned depth;
static thread_local unsigned cur_node=~0u;   // innermost traced node on this thread (fn rows)
static unsigned last_node=~0u;
static unsigned long long sequence,written;
static int current_day=-1;
static volatile LONG calls[kNodes],changes[kNodes]; // calls also counted for unwatched nodes
static HANDLE file=INVALID_HANDLE_VALUE;
static std::string *buffer;
static wchar_t output_path[MAX_PATH];
// No size cap (user 2026-11-10 "로그 용량제한은 걱정하지말고 일단 다 수집"); writing stops only when the
// drive holding the log has under 5 GiB free, so saves and the game itself never run out of disk.
static const unsigned long long kMinFree=5ull<<30;
static bool disk_full;
using Exec=uint64_t(__fastcall *)(Obj,Obj,Obj);
static Exec originals[kNodes];
// Optional SAN14_CombatAI.dll export: the mod decision steps taken during the traced node call on this
// thread (e.g. "army_node:mod;ap:build"). Written in the `next` column of node/call rows.
using StepFn=unsigned(__cdecl *)(char *,unsigned);
static StepFn mod_steps;
static char step_label[160];

// Known army fields (research/sortie, NATIVE_FUNCTIONS). Volatile fields are context only.
struct Field {unsigned offset,size;const char *name;bool volatile_field;};
static const Field army_fields[]={
    {0x12,2,"commander",false},{0x14,2,"move_points",true},{0x16,2,"soldiers",true},{0x1A,1,"morale",true},
    {0x26,2,"flags",false},{0x2A,2,"hex",true},{0x2C,2,"relay1",false},{0x2E,2,"relay2",false},{0x30,2,"relay3",false},
    {0x32,2,"relay4",false},{0x34,2,"relay5",false},{0x37,1,"action",false},{0x38,1,"target_kind",false},
    {0x3A,2,"target_id",false},{0x3C,1,"sub_target_kind",false},{0x3E,2,"sub_target_id",false},
    {0x40,1,"on_enemy_approach",false},{0x41,1,"after_order",false},{0x42,2,"target_hex",false},{0x46,1,"facility",false},
    {0x48,2,"step_hex",true},{0x58,2,"troops",false}};
// v12.13 (live read-only check 2026-10-20, 장비 부대): +3C/+3E = 잠정목표 종류/번호 (0xFF = 없음);
// Unit-detail options, confirmed one by one on the user's own army (동도나, read-only snapshots
// 2026-10-20, tools/army_option_probe.py): +40 적 접근 시 1 무시 / 2 공격 (stored when the dialog
// closes); +26 bit 0x04 자주퇴각, bit 0x08 추격; +41 사후명령 1 퇴각 / 2 대기 (choosing 퇴각 also
// clears 자주퇴각).
static const Field troops_fields[]={{0x14,2,"mode",false},{0x16,2,"goal",false}};
// Written outside the decision fields (2026-11-25, structs 3.11): +13E lure hex of action 0x11 (2EF910, 0xBD10 = none),
// +140/+141/+142 the held order that 2E3BC0 commits or 2E56C0 parks on a lured army (273AC0 keeps 0x11 only while it is 0).
static const Field hold_fields[]={{0x13E,2,"lure_hex",false},{0x140,1,"pending_action",false},{0x141,1,"pending_kind",false},{0x142,2,"pending_target",false}};

static int trace_day() {
    Obj root=world();Obj context=root?pointer(root,0x871E8):nullptr;
    return context?fn<int(__fastcall *)(Obj)>(GA(GA_32DD00))(context+0x34):-1;
}
static void flush() {
    if(!buffer || buffer->empty())return;
    if(file!=INVALID_HANDLE_VALUE && !disk_full) {
        ULARGE_INTEGER free_bytes{};
        if(GetDiskFreeSpaceExW(output_path,&free_bytes,nullptr,nullptr) && free_bytes.QuadPart<kMinFree) {
            disk_full=true;const char stop[]="0,-1,0,meta,start,,,0,meta,0,0,0,0,0,disk_low_stop,0,0,\n";
            DWORD done=0;WriteFile(file,stop,sizeof(stop)-1,&done,nullptr);buffer->clear();return;
        }
        DWORD done=0;WriteFile(file,buffer->data(),static_cast<DWORD>(buffer->size()),&done,nullptr);written+=done;
    }
    buffer->clear();
}
static void text(const char *s){buffer->append(s);}
static void number(unsigned long long v){char b[24];int n=0;do{b[n++]=static_cast<char>('0'+v%10);v/=10;}while(v);while(n)buffer->push_back(b[--n]);}
static void signed_number(int v){if(v<0){buffer->push_back('-');number(static_cast<unsigned long long>(-static_cast<long long>(v)));}else number(static_cast<unsigned>(v));}
static void hex(unsigned v){char b[12];int n=0;do{b[n++]="0123456789ABCDEF"[v&15];v>>=4;}while(v);text("0x");while(n)buffer->push_back(b[--n]);}
static unsigned read_field(const unsigned char *bytes,unsigned lo,unsigned offset,unsigned size) {
    unsigned v=0;memcpy(&v,bytes+offset-lo,size);return v;
}
// ---- Game terms (v12.13). Plain memory reads of tables the game already keeps; no native call.
// Verified read-only on the running game 2026-10-20: person +34 "성명+자" with 자 at +2E,
// force +10 = ruler person, area +10 name, tile(world+E270) +12 area / +14 owner,
// building(world+6DA98, id = city 1..51 / gate 52..61) +10 centre hex, +13 owner.
static void utf8(const wchar_t *w,unsigned n) {
    char out[96];int k=WideCharToMultiByte(CP_UTF8,0,w,static_cast<int>(n),out,sizeof(out),nullptr,nullptr);
    for(int i=0;i<k;++i)if(out[i]!=',' && out[i]!='\n' && out[i]!='\r')buffer->push_back(out[i]);
}
static unsigned wide_length(const wchar_t *w,unsigned max){unsigned n=0;while(n<max && w[n])++n;return n;}
static void person_name(unsigned id) {
    Obj p=table(0x158,id,6000);
    if(!id || !p){text("-");return;}
    const wchar_t *full=reinterpret_cast<const wchar_t *>(p+0x34),*style=reinterpret_cast<const wchar_t *>(p+0x2E);
    unsigned n=wide_length(full,20),s=wide_length(style,3);
    if(s && s<n && !memcmp(full+n-s,style,s*2))n-=s;   // drop the courtesy name
    if(n)utf8(full,n);else number(id);
}
static void force_name(unsigned id) {
    Obj f=table(0xDF30,id,51);
    if(!id || !f){text("세력없음");return;}
    person_name(*reinterpret_cast<unsigned short *>(f+0x10));text("군");
}
static unsigned hex_area(unsigned hex) {
    Obj tile=hex<48400?table(0xE270,hex,48399):nullptr;
    return tile?*reinterpret_cast<unsigned short *>(tile+0x12):0;
}
static void area_name(unsigned area) {
    Obj a=table(0x6CAF0,area,500);
    if(!a){text("?");return;}
    const wchar_t *w=reinterpret_cast<const wchar_t *>(a+0x10);utf8(w,wide_length(w,10));
}
static void base_name(unsigned id) {   // city 1..51, gate 52..61
    Obj b=table(0x6DA98,id,3000);
    if(!b){text("거점");number(id);return;}
    area_name(hex_area(*reinterpret_cast<unsigned short *>(b+0x10)));
}
static const char *action_name(unsigned a) {
    switch(a){case 0:return "없음";case 1:return "진군";case 2:return "아군도시이동";case 3:return "아군관문이동";
    case 4:return "도시공격";case 5:return "관문공격";case 6:return "시설공격";case 7:return "부대공격";case 8:case 9:return "건설";
    case 11:case 12:return "귀환";case 13:return "대기";case 14:return "이동";default:return nullptr;}
}
static void target_text(unsigned kind,unsigned id) {
    switch(kind) {
    case 5:text("도시 ");base_name(id);break;
    case 6:text("관문 ");base_name(id+51);break;
    case 9:area_name(hex_area(id));text("(칸");number(id);text(")");break;
    case 27:{Obj e=table(0x7E838,id,500);text("부대");number(id);
             if(e){text("(");person_name(*reinterpret_cast<unsigned short *>(e+0x12));text(")");}break;}
    case 0:case 255:text("-");break;
    default:text("종류");number(kind);text(" ");number(id);
    }
}
static const char *mission_name(unsigned mode) {
    switch(mode){case 0:return "임무없음(귀환)";case 1:return "요격";case 5:return "건설";case 7:return "부대행동";
    case 8:case 9:case 10:case 22:return "성공략";case 11:return "성공략(직접)";case 12:return "아군거점이동";
    case 13:case 14:case 15:case 3:return "지역점령";case 17:case 18:return "목표유지";default:return nullptr;}
}
// ",context" for an army line: 무장|세력|병력|사기|위치|명령 목표|잠정목표.
static void army_context(const unsigned char *b,unsigned force) {
    unsigned action=b[0x37-kArmyLo];
    text(",");person_name(read_field(b,kArmyLo,0x12,2));text("|");force_name(force);
    text("|병");number(read_field(b,kArmyLo,0x16,2));text("|사기");number(b[0x1A-kArmyLo]);
    text("|위치 ");area_name(hex_area(read_field(b,kArmyLo,0x2A,2)));text("|");
    if(const char *a=action_name(action))text(a);else{text("행동");number(action);}
    text(" ");target_text(b[0x38-kArmyLo],read_field(b,kArmyLo,0x3A,2));
    if(b[0x3C-kArmyLo]!=0xFF){text("|잠정 ");target_text(b[0x3C-kArmyLo],read_field(b,kArmyLo,0x3E,2));}
    unsigned approach=b[0x40-kArmyLo];
    text("|적접근시 ");if(approach==1)text("무시");else if(approach==2)text("공격");else number(approach);
    unsigned flags=b[0x26-kArmyLo],after=b[0x41-kArmyLo];
    text("|자주퇴각");text(flags&0x04?"○":"×");text("|추격");text(flags&0x08?"○":"×");
    text("|사후명령 ");if(after==1)text("퇴각");else if(after==2)text("대기");else number(after);
}
static void troops_context(const unsigned char *b) {
    unsigned mode=read_field(b,kTroopsLo,0x14,2),goal=read_field(b,kTroopsLo,0x16,2);
    text(",");if(const char *m=mission_name(mode))text(m);else{text("임무");number(mode);}
    text(" 목표");number(goal);
    if(goal && goal<=61){text("(");base_name(goal);text(")");}
    else if(goal && goal<48400){text("(");area_name(hex_area(goal));text(")");}
}
static void capture(Snapshot &s) {
    for(unsigned id=1;id<=kMax;++id) {
        Obj a=table(kArmyTable,id,kMax),t=table(kTroopsTable,id,kMax);
        s.army_ptr[id]=a;s.troops_ptr[id]=t;
        if(a)memcpy(s.army[id],a+kArmyLo,sizeof(s.army[id]));else memset(s.army[id],0,sizeof(s.army[id]));
        if(a)memcpy(s.army_ai[id],a+kArmyAi,sizeof(s.army_ai[id]));else memset(s.army_ai[id],0,sizeof(s.army_ai[id]));
        if(a)memcpy(s.army_hold[id],a+kArmyHold,sizeof(s.army_hold[id]));else memset(s.army_hold[id],0,sizeof(s.army_hold[id]));
        if(t)memcpy(s.troops[id],t+kTroopsLo,sizeof(s.troops[id]));else memset(s.troops[id],0,sizeof(s.troops[id]));
    }
}
// seq,day,thread,cause,node,next,result,conc,kind,id,commander,force,hex,troops,field,old,new
static void header(const char *cause,unsigned node,unsigned next,long long result,const char *kind,unsigned id,
                   unsigned commander,unsigned force,unsigned position,unsigned troops) {
    number(++sequence);text(",");signed_number(current_day);text(",");number(GetCurrentThreadId());text(",");
    text(cause);text(",");text(node<kNodes?trace_nodes[node].name:"start");text(",");
    text(next<kNodes?trace_nodes[next].name:(step_label[0]?step_label:""));text(",");
    if(result<0)text("");else number(static_cast<unsigned long long>(result));text(",");
    text(active>1?"1":"0");text(",");text(kind);text(",");number(id);text(",");number(commander);text(",");
    number(force);text(",");number(position);text(",");number(troops);text(",");
}
static bool named_byte(unsigned off) {
    for(const auto &f:army_fields)if(off>=f.offset && off<f.offset+f.size)return true;
    return false;
}
static unsigned army_owner(Obj army) {return army?fn<unsigned(__fastcall *)(Obj)>(GA(GA_22E690))(army):0;}
static unsigned emit_army(const char *cause,unsigned node,unsigned next,long long result,unsigned id,
                          const Snapshot &old_state,const Snapshot &now) {
    const unsigned char *o=old_state.army[id],*n=now.army[id];
    bool appeared=!old_state.army_ptr[id] && now.army_ptr[id],gone=old_state.army_ptr[id] && !now.army_ptr[id];
    bool replaced=old_state.army_ptr[id]!=now.army_ptr[id] ||
        read_field(o,kArmyLo,0x12,2)!=read_field(n,kArmyLo,0x12,2);
    bool any=false;
    for(const auto &f:army_fields)if(!f.volatile_field && read_field(o,kArmyLo,f.offset,f.size)!=read_field(n,kArmyLo,f.offset,f.size))any=true;
    // Unknown (unnamed) bytes are compared one by one and reported raw.
    unsigned raw_changed=0;
    for(unsigned off=kArmyLo;off<kArmyHi;++off)if(!named_byte(off) && o[off-kArmyLo]!=n[off-kArmyLo])++raw_changed;
    const unsigned ai_old=read_field(old_state.army_ai[id],0,0,4),ai_new=read_field(now.army_ai[id],0,0,4);
    const unsigned ai_target_old=read_field(old_state.army_ai[id],0,4,4),ai_target_new=read_field(now.army_ai[id],0,4,4);
    const bool ai_changed=ai_old!=ai_new || ai_target_old!=ai_target_new;
    const bool hold_changed=memcmp(old_state.army_hold[id],now.army_hold[id],kHoldBytes)!=0;
    if(!any && !raw_changed && !replaced && !ai_changed && !hold_changed)return 0;
    // A removed army (pointer gone, or its slot cleared to commander 0) keeps its last state in the log.
    Obj army=now.army_ptr[id];const unsigned char *ctx=(gone || !read_field(n,kArmyLo,0x12,2))?o:n;
    unsigned commander=read_field(ctx,kArmyLo,0x12,2),position=read_field(ctx,kArmyLo,0x2A,2),troops=read_field(ctx,kArmyLo,0x58,2);
    unsigned force=army && !gone?army_owner(army):0,lines=0;
    auto line=[&](const char *field,unsigned a,unsigned b){
        header(cause,node,next,result,"army",id,commander,force,position,troops);text(field);text(",");number(a);text(",");number(b);army_context(ctx,force);text("\n");++lines;
    };
    if(appeared || (replaced && !gone)) {
        // A new or reused army: record its whole decision state once.
        line(appeared?"spawn":"reuse",0,0);
        for(const auto &f:army_fields) {
            header(cause,node,next,result,"army",id,commander,force,position,troops);
            text("init.");text(f.name);text(",");number(read_field(o,kArmyLo,f.offset,f.size));text(",");
            number(read_field(n,kArmyLo,f.offset,f.size));text(",\n");++lines;
        }
        return lines;
    }
    if(gone){line("gone",0,0);return lines;}
    for(const auto &f:army_fields) {
        unsigned a=read_field(o,kArmyLo,f.offset,f.size),b=read_field(n,kArmyLo,f.offset,f.size);
        if(a!=b && !f.volatile_field)line(f.name,a,b);
    }
    // 부대 판단표 행동 비트(1 독회피 2 인접거점 4 병참회복 8 병참단절 10 유리위치 80 인접명소) / 병참 단절 목표 부대.
    if(ai_old!=ai_new)line("ai_bits",ai_old,ai_new);
    if(ai_target_old!=ai_target_new)line("ai_target_army",ai_target_old,ai_target_new);
    for(const auto &f:hold_fields) {
        unsigned a=read_field(old_state.army_hold[id],kArmyHold,f.offset,f.size),b=read_field(now.army_hold[id],kArmyHold,f.offset,f.size);
        if(a!=b)line(f.name,a,b);
    }
    for(unsigned off=kArmyLo;off<kArmyHi;++off) {
        unsigned a=o[off-kArmyLo],b=n[off-kArmyLo];
        if(named_byte(off) || a==b)continue;
        header(cause,node,next,result,"army",id,commander,force,position,troops);
        text("u8@");hex(off);text(",");number(a);text(",");number(b);text(",\n");++lines;
    }
    return lines;
}
static unsigned emit_troops(const char *cause,unsigned node,unsigned next,long long result,unsigned id,
                            const Snapshot &old_state,const Snapshot &now) {
    const unsigned char *o=old_state.troops[id],*n=now.troops[id];
    if(old_state.troops_ptr[id]==now.troops_ptr[id] && !memcmp(o,n,sizeof(now.troops[id])))return 0;
    unsigned lines=0;
    auto line=[&](const char *field,unsigned a,unsigned b){
        header(cause,node,next,result,"troops",id,0,0,0,id);text(field);text(",");number(a);text(",");number(b);
        troops_context(now.troops_ptr[id]?n:o);text("\n");++lines;
    };
    if(old_state.troops_ptr[id]!=now.troops_ptr[id])line(now.troops_ptr[id]?"spawn":"gone",0,0);
    for(const auto &f:troops_fields) {
        unsigned a=read_field(o,kTroopsLo,f.offset,f.size),b=read_field(n,kTroopsLo,f.offset,f.size);
        if(a!=b)line(f.name,a,b);
    }
    for(unsigned off=kTroopsLo;off<kTroopsHi;off+=2) {
        if(off==0x14 || off==0x16)continue;
        unsigned a=read_field(o,kTroopsLo,off,2),b=read_field(n,kTroopsLo,off,2);
        if(a==b)continue;
        header(cause,node,next,result,"troops",id,0,0,0,id);
        text("u16@");hex(off);text(",");number(a);text(",");number(b);text(",\n");++lines;
    }
    // 작업 목록 +18 u16[10] (경유 지역 중심 칸, 0xBD10 빈칸) as one readable line: filled counts, old → new.
    if(old_state.troops_ptr[id]==now.troops_ptr[id] && memcmp(o+0x18-kTroopsLo,n+0x18-kTroopsLo,20)) {
        auto filled=[](const unsigned char *b){unsigned c=0;for(unsigned i=0;i<10;++i)if(read_field(b,kTroopsLo,0x18+i*2,2)<48400)++c;return c;};
        auto list=[](const unsigned char *b){bool first=true;
            for(unsigned i=0;i<10;++i){unsigned h=read_field(b,kTroopsLo,0x18+i*2,2);if(h>=48400)continue;
                if(!first)text(">");first=false;area_name(hex_area(h));text("(");number(h);text(")");}
            if(first)text("-");};
        header(cause,node,next,result,"troops",id,0,0,0,id);text("work_list,");number(filled(o));text(",");number(filled(n));
        text(",목록 ");list(o);text(" → ");list(n);text("\n");++lines;
    }
    return lines;
}
static unsigned compare(const char *cause,unsigned node,unsigned next,long long result,const Snapshot &old_state,const Snapshot &now) {
    unsigned lines=0;
    for(unsigned id=1;id<=kMax;++id) {
        if(old_state.army_ptr[id]!=now.army_ptr[id] || memcmp(old_state.army[id],now.army[id],sizeof(now.army[id])) ||
           memcmp(old_state.army_ai[id],now.army_ai[id],sizeof(now.army_ai[id])) ||
           memcmp(old_state.army_hold[id],now.army_hold[id],sizeof(now.army_hold[id])))
            lines+=emit_army(cause,node,next,result,id,old_state,now);
        lines+=emit_troops(cause,node,next,result,id,old_state,now);
    }
    return lines;
}
// Once per game day: cities/gates whose owner changed or whose garrison moved by >=1000 or >=10%.
// Owner = building +13; garrison = City +3C via the game's own city lookup 32C130 (AI thread).
static unsigned city_owner[62],city_garrison[62];
static bool cities_seen;
static void cities() {
    Obj root=world();if(!root)return;
    for(unsigned id=1;id<=61;++id) {
        Obj b=table(0x6DA98,id,3000);if(!b)continue;
        unsigned owner=b[0x13],garrison=0;
        Obj city=fn<Obj(__fastcall *)(Obj,unsigned)>(GA(GA_32E3B0))(root,id);
        if(city && *reinterpret_cast<unsigned short *>(city+0x4E)==id)garrison=*reinterpret_cast<unsigned *>(city+0x3C);
        unsigned old_owner=city_owner[id],old_garrison=city_garrison[id];
        unsigned delta=garrison>old_garrison?garrison-old_garrison:old_garrison-garrison;
        bool report=!cities_seen || owner!=old_owner || delta>=1000 || (old_garrison && delta*10>=old_garrison);
        city_owner[id]=owner;city_garrison[id]=garrison;
        if(!report)continue;
        header("city",~0u,~0u,-1,"city",id,0,owner,*reinterpret_cast<unsigned short *>(b+0x10),0);
        text(owner!=old_owner && cities_seen?"owner":"garrison");text(",");
        number(owner!=old_owner && cities_seen?old_owner:old_garrison);text(",");number(owner!=old_owner && cities_seen?owner:garrison);
        text(",");base_name(id);text("|소유 ");force_name(owner);text("|수비병");number(garrison);text("\n");
    }
    cities_seen=true;
}
#if !defined(NO_RUNTIME_LOG) && !defined(AI_TRACE_FIXTURE)
// Around B2D30 (2026-11-25, January corps reshuffle of a computer force): corps slot City +30 (structs 3.7) and owner of every
// city/gate through the same lookups as cities(), on the thread that runs B2D30. corps_rows: one `city` row per changed slot.
static void base_corps(unsigned char *corps,unsigned char *owner) {
    Obj root=world();
    for(unsigned id=1;id<=61;++id) {
        corps[id]=owner[id]=0xFF;
        if(!root)continue;
        if(Obj b=table(0x6DA98,id,3000))owner[id]=b[0x13];
        Obj city=fn<Obj(__fastcall *)(Obj,unsigned)>(GA(GA_32E3B0))(root,id);
        if(city && *reinterpret_cast<unsigned short *>(city+0x4E)==id)corps[id]=city[0x30];
    }
}
static void corps_rows(const unsigned char *before,const unsigned char *now,const unsigned char *owner) {
    if(!buffer || !InterlockedCompareExchange(&installed,0,0) || disk_full)return;
    AcquireSRWLockExclusive(&lock);
    for(unsigned id=1;id<=61;++id) {
        if(before[id]==now[id])continue;
        Obj b=table(0x6DA98,id,3000);
        header("fn",cur_node,~0u,-1,"city",id,0,owner[id],b?*reinterpret_cast<unsigned short *>(b+0x10):0,0);
        text("corps,");number(before[id]);text(",");number(now[id]);text(",");base_name(id);text("|소유 ");force_name(owner[id]);text("\n");
    }
    ReleaseSRWLockExclusive(&lock);
}
#endif
// Once per game day (user 2026-11-10 "야전에 출진중인 부대들 결과를 기록"): every army on the map, one row:
// field status, old = position yesterday, new = position now, context = 무장|세력|병|사기|위치|명령…
// |이동 N칸(어제→오늘 칸 거리) |병력변화 |경유 |목표칸 |행동비트 |군세 임무·목표 |목록. Taken before the day's
// first BT node, so it is the outcome of the previous day's orders and movement.
static unsigned field_pos[kMax+1],field_men[kMax+1],field_commander[kMax+1];
static unsigned hex_distance(unsigned a,unsigned b) {   // same formula as combat_v2/hex.h
    if(a>=48400 || b>=48400)return ~0u;
    const int ax=static_cast<int>(a%220),bx=static_cast<int>(b%220);
    const int ay=static_cast<int>(a/220)-(ax+(ax&1))/2,by=static_cast<int>(b/220)-(bx+(bx&1))/2;
    auto ab=[](int v){return v<0?-v:v;};
    return static_cast<unsigned>((ab(ax-bx)+ab(ay-by)+ab(ax-bx+ay-by))/2);
}
static void field_armies() {
    for(unsigned id=1;id<=kMax;++id) {
        Obj a=table(kArmyTable,id,kMax);
        unsigned commander=a?*reinterpret_cast<unsigned short *>(a+0x12):0;
        if(!a || !commander){field_pos[id]=field_men[id]=field_commander[id]=0;continue;}
        const bool same=field_commander[id]==commander;
        const unsigned pos=*reinterpret_cast<unsigned short *>(a+0x2A),men=*reinterpret_cast<unsigned short *>(a+0x16);
        const unsigned tid=*reinterpret_cast<unsigned short *>(a+0x58);const unsigned force=army_owner(a);
        header("field",~0u,~0u,-1,"army",id,commander,force,pos,tid);
        text("status,");number(same?field_pos[id]:0);text(",");number(pos);
        unsigned char b[kArmyHi-kArmyLo];memcpy(b,a+kArmyLo,sizeof(b));army_context(b,force);
        text("|이동 ");if(same){unsigned d=hex_distance(field_pos[id],pos);if(d==~0u)text("-");else number(d);}else text("신규");
        text("|병력변화 ");if(same)signed_number(static_cast<int>(men)-static_cast<int>(field_men[id]));else text("-");
        text("|경유");for(unsigned i=0;i<5;++i){unsigned h=*reinterpret_cast<unsigned short *>(a+0x2C+i*2);if(h>=48400)break;
            text(" ");area_name(hex_area(h));text("(");number(h);text(")");}
        text("|목표칸 ");number(*reinterpret_cast<unsigned short *>(a+0x42));
        text("|행동비트 ");hex(*reinterpret_cast<unsigned *>(a+kArmyAi));text(" 대상부대 ");number(*reinterpret_cast<unsigned *>(a+kArmyAi+4));
        Obj t=tid && tid<=kMax?table(kTroopsTable,tid,kMax):nullptr;
        if(t) {
            text("|군세");number(tid);troops_context(t+kTroopsLo);
            text("|목록");bool any=false;
            for(unsigned i=0;i<10;++i){unsigned h=*reinterpret_cast<unsigned short *>(t+0x18+i*2);if(h>=48400)continue;
                text(" ");area_name(hex_area(h));text("(");number(h);text(")");any=true;}
            if(!any)text(" -");
        }
        text("\n");
        field_pos[id]=pos;field_men[id]=men;field_commander[id]=commander;
    }
}
static void day_check() {
    int day=trace_day();
    if(day==current_day)return;
    if(current_day>=0) {
        // Per-day call/change counts for every node that ran.
        for(unsigned i=0;i<kNodes;++i)if(calls[i]) {
            header("count",i,~0u,InterlockedExchange(&calls[i],0),"node",0,0,0,0,0);
            text("changes,0,");number(static_cast<unsigned>(InterlockedExchange(&changes[i],0)));text(",\n");
        }
    }
    current_day=day;
    cities();
    field_armies();
    flush();
}
// Departure target of CCommandFootholdAttackDepatureNode: node+60 final city/gate (+4E id).
static unsigned departure_target(unsigned index,Obj node) {
    if(trace_nodes[index].execute!=GA(GA_2FE10) || !node)return 0;
    Obj target=pointer(node,0x60);return target?*reinterpret_cast<unsigned short *>(target+0x4E):0;
}
static void before(unsigned index) {
    if(mod_steps){char stale[4];mod_steps(stale,sizeof(stale));}
    AcquireSRWLockExclusive(&lock);
    day_check();
    capture(*scratch);
    if(have_last)compare("between",last_node,index,-1,*last_state,*scratch);
    std::swap(last_state,scratch);have_last=true;
    ReleaseSRWLockExclusive(&lock);
}
static void after(unsigned index,Obj node,uint64_t result) {
    char steps[sizeof(step_label)]={};if(mod_steps)mod_steps(steps,sizeof(steps));
    AcquireSRWLockExclusive(&lock);
    memcpy(step_label,steps,sizeof(step_label));
    capture(*scratch);
    unsigned lines=compare("node",index,~0u,static_cast<long long>(result),*last_state,*scratch);
    std::swap(last_state,scratch);last_node=index;
    InterlockedIncrement(&calls[index]);if(lines)InterlockedIncrement(&changes[index]);
    if(trace_nodes[index].key) {
        header("call",index,~0u,static_cast<long long>(result),"node",0,0,0,0,0);
        text("departure_target,0,");unsigned target=departure_target(index,node);number(target);
        text(",");if(target){text("목표 ");base_name(target);}text("\n");
    }
    step_label[0]=0;
    if(buffer->size()>(1u<<20))flush();
    ReleaseSRWLockExclusive(&lock);
}
#if !defined(NO_RUNTIME_LOG) || defined(AI_TRACE_FIXTURE)
// ---- decision record (local339, user 2026-11-25 "모르는 함수에 훅을 전체 다 걸어서 군단 장악 100%"; ai_trace_original=1 only):
// bt_<time>.bin next to the trace. Header "S14BTRC1", u32 version, u32 image TimeDateStamp, u64 image base, then 24-byte records
// (bt_fmt::Rec); a record with a payload (B K L V) is followed by `w` bytes padded to 8. Reader: tools/check_bt.py. Records:
//   T  thread / day switch: x thread id, y day (trace_day)
//   E  node enter: b depth, w node class (trace_nodes index), x u32 at node+0x10 (node number: hypothesis, the engine base
//      constructor B2BCC0 sets it to -1), y node, z context (second Execute argument)
//   X  node exit: b depth (|0x80 = left by an exception), w class, x result (low 32 bits), y node, z subject (third argument)
//   B  node object first seen: w 0x40, x class, y node; payload = node bytes +00..+3F (init vt+0x88 copies params to +38)
//   R  blackboard read: b 0 int (B28BB0) / 1 object (B28D20), |0x80 found; w occurrence; x key; y value after the call; z store
//   W  blackboard write: b 2 int (B29250) / 3 object (B29460), |0x80 ok; x key; y value; z store
//   K  key name first seen (B28C70 / B28DE0 / B293C0, which hash the name and call the four above): b 4/5/6, x hash, payload name
//   V  object class first seen: b 1 = list class, x vtable RVA, payload = RTTI name
//   L  list value (after an R/W of a list object): w payload bytes (first <= 32 items x 8), x list id, y list object, z item count
//   G / g  tree or decision entry / exit: b 0 force B6A40, 1 corps B6730, 2 troops B6B00, 3 army B65D0, 4 corps decision 4403E0,
//      5 corps decision 440B30; x function RVA, y / z first two arguments (exit: y result)
//   M  meta: x code (1 node-object set full; 2 fn targets hooked y / listed z; 3..7 entry hooks, see turn below), y, z
//   H / h / C / Z  entry-hook edges, monthly edge counts, monthly function counts, hot cuts (turn below)
namespace bt_fmt {
#pragma pack(push,1)
struct Rec {char tag;uint8_t b;uint16_t w;uint32_t x;uint64_t y,z;};
#pragma pack(pop)
static_assert(sizeof(Rec)==24,"24-byte decision records");
static void put(std::string &out,char tag,unsigned b,unsigned w,unsigned x,uint64_t y,uint64_t z) {
    const Rec r{tag,static_cast<uint8_t>(b),static_cast<uint16_t>(w),x,y,z};out.append(reinterpret_cast<const char *>(&r),sizeof(r));
}
static void put_payload(std::string &out,char tag,unsigned b,unsigned x,uint64_t y,uint64_t z,const void *payload,unsigned n) {
    put(out,tag,b,n,x,y,z);
    if(n){out.append(static_cast<const char *>(payload),n);out.append((8-n%8)%8,'\0');}
}
// The game's name hash (B28C70 / B28DE0 / B293C0): h += c * 31^(i+1) over the signed chars.
static uint32_t name_hash(const char *s,unsigned n){uint32_t h=0,m=1;for(unsigned i=0;i<n;++i){m*=31u;h+=static_cast<uint32_t>(static_cast<int>(static_cast<signed char>(s[i])))*m;}return h;}
}
// [diagnostics] ai_trace_original value (local341, user 2026-11-26 "진행": the local339 twin run diverged from local338 at the day-30
// new officers): 1 = everything (local339); 2 = without the entry hooks (turn below); 3 = the local338 record (no decision record,
// no blackboard / tree targets, no entry hooks). The replay record and the new-officer rows (kGen) run in all three.
static int trace_mode=1;
#ifndef AI_TRACE_FIXTURE
static int original_mode() {
    wchar_t config[MAX_PATH];
    if(!GetModuleFileNameW(self_module,config,MAX_PATH))return 1;
    wchar_t *slash=wcsrchr(config,L'\\');if(!slash)return 1;*slash=0;
    if(wcscat_s(config,L"\\AI_TacticsMod\\기능설정.ini"))return 1;
    const int v=static_cast<int>(GetPrivateProfileIntW(L"diagnostics",L"ai_trace_original",1,config));
    return v>=1 && v<=3?v:1;
}
#else
static int original_mode(){return trace_mode;}
#endif
namespace bt {
static SRWLOCK lock=SRWLOCK_INIT;
static HANDLE file=INVALID_HANDLE_VALUE;
static std::string *buf;
static wchar_t path[MAX_PATH];
static volatile LONG on;
static DWORD last_thread;
static uintptr_t image_end;
static thread_local unsigned depth;
constexpr unsigned kSeen=1u<<17,kVt=1024,kNames=4096,kListItems=32,kListWalk=65536;
static uint64_t *seen;static unsigned seen_n;static bool seen_full;
static uint64_t vt_key[kVt];static unsigned char vt_list[kVt];
static uint32_t name_key[kNames];static bool name_used[kNames];
static unsigned long long records;
static bool copy(void *dst,const void *src,size_t n){__try{memcpy(dst,src,n);return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
static unsigned copy_string(char *dst,const char *src,unsigned max) {   // up to max-1 bytes, stops at 0 or an unreadable byte
    unsigned n=0;__try{while(n+1<max && src[n]){dst[n]=src[n];++n;}}__except(EXCEPTION_EXECUTE_HANDLER){}
    dst[n]=0;return n;
}
static void write_out() {   // under lock; the trace's 5 GiB free-space stop applies here too
    if(!buf || buf->empty())return;
    if(file!=INVALID_HANDLE_VALUE && !disk_full) {
        ULARGE_INTEGER free_bytes{};
        if(GetDiskFreeSpaceExW(path,&free_bytes,nullptr,nullptr) && free_bytes.QuadPart<kMinFree)disk_full=true;
        else {DWORD done=0;WriteFile(file,buf->data(),static_cast<DWORD>(buf->size()),&done,nullptr);}
    }
    buf->clear();
}
static void thread_mark(bool force) {   // under lock
    const DWORD t=GetCurrentThreadId();
    if(!force && t==last_thread)return;
    last_thread=t;bt_fmt::put(*buf,'T',0,0,t,static_cast<uint64_t>(static_cast<int64_t>(trace_day())),0);
}
static void done() {   // under lock, after each record
    ++records;if(buf->size()>(1u<<20))write_out();
}
static bool open() {   // install (original mode): bt_<time>.bin in the trace file's folder
    wchar_t dir[MAX_PATH];wcscpy_s(dir,output_path);
    wchar_t *slash=wcsrchr(dir,L'\\');if(!slash)slash=wcsrchr(dir,L'/');
    if(slash)slash[1]=0;else dir[0]=0;
    SYSTEMTIME st;GetLocalTime(&st);
    if(swprintf_s(path,L"%sbt_%04u%02u%02u_%02u%02u%02u.bin",dir,st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond)<0)return false;
    file=CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    const auto *dos=reinterpret_cast<const IMAGE_DOS_HEADER *>(image);
    const auto *nt=reinterpret_cast<const IMAGE_NT_HEADERS *>(image+dos->e_lfanew);
    const uint32_t stamp=nt->FileHeader.TimeDateStamp,version=1;const uint64_t base=reinterpret_cast<uintptr_t>(image);
    image_end=base+nt->OptionalHeader.SizeOfImage;
    unsigned char head[24];memcpy(head,"S14BTRC1",8);memcpy(head+8,&version,4);memcpy(head+12,&stamp,4);memcpy(head+16,&base,8);
    DWORD written_bytes=0;WriteFile(file,head,sizeof(head),&written_bytes,nullptr);
    seen=new uint64_t[kSeen]();buf=new std::string();buf->reserve(2u<<20);
    InterlockedExchange(&on,1);return true;
}
static void flush_now(){if(!on)return;AcquireSRWLockExclusive(&lock);write_out();ReleaseSRWLockExclusive(&lock);}
static void first_sight(unsigned index,Obj node) {   // under lock: one B record per node object (until the set is half full)
    if(!seen || seen_full)return;
    const uint64_t k=reinterpret_cast<uint64_t>(node);
    unsigned h=static_cast<unsigned>((k*0x9E3779B97F4A7C15ull)>>40)&(kSeen-1);
    for(unsigned probe=0;probe<64;++probe,h=(h+1)&(kSeen-1)) {
        if(seen[h]==k)return;
        if(seen[h])continue;
        seen[h]=k;unsigned char bytes[0x40]={};copy(bytes,node,sizeof(bytes));
        bt_fmt::put_payload(*buf,'B',0,index,k,0,bytes,sizeof(bytes));
        if(++seen_n>=kSeen/2){seen_full=true;bt_fmt::put(*buf,'M',0,0,1,seen_n,0);}
        return;
    }
    seen_full=true;bt_fmt::put(*buf,'M',0,0,1,seen_n,0);
}
static void enter(unsigned index,Obj node,Obj context) {
    uint32_t number=~0u;copy(&number,node+0x10,4);
    AcquireSRWLockExclusive(&lock);thread_mark(false);
    bt_fmt::put(*buf,'E',depth>255?255:depth,index,number,reinterpret_cast<uint64_t>(node),reinterpret_cast<uint64_t>(context));
    first_sight(index,node);done();
    ReleaseSRWLockExclusive(&lock);
}
static void leave(unsigned index,Obj node,Obj subject,uint64_t result,bool unwound) {
    AcquireSRWLockExclusive(&lock);thread_mark(false);
    bt_fmt::put(*buf,'X',(depth>127?127:depth)|(unwound?0x80u:0u),index,static_cast<uint32_t>(result),reinterpret_cast<uint64_t>(node),reinterpret_cast<uint64_t>(subject));
    done();ReleaseSRWLockExclusive(&lock);
}
static uint64_t call(unsigned index,Obj node,Obj context,Obj subject) {
    enter(index,node,context);++depth;
    uint64_t result=0;
    __try {result=originals[index](node,context,subject);}
    __finally {--depth;leave(index,node,subject,result,AbnormalTermination()!=0);}
    return result;
}
struct Item {uint64_t value;uint64_t next;};
static bool list_class(uint64_t vt) {   // under lock: RTTI name of the object's class, once per vtable (V record)
    const unsigned rva=static_cast<unsigned>(vt-reinterpret_cast<uintptr_t>(image));
    unsigned h=(rva*2654435761u>>16)&(kVt-1);
    for(unsigned probe=0;probe<kVt;++probe,h=(h+1)&(kVt-1)) {
        if(vt_key[h]==vt)return vt_list[h]!=0;
        if(vt_key[h])continue;
        char name[96]={};uint64_t col=0;uint32_t name_rva=0;
        if(copy(&col,reinterpret_cast<const void *>(vt-8),8) && col && copy(&name_rva,reinterpret_cast<const void *>(col+12),4) && name_rva)
            copy_string(name,reinterpret_cast<const char *>(image+name_rva+0x10),sizeof(name));
        bool list=false;for(unsigned i=0;name[i] && name[i+1] && name[i+2] && name[i+3];++i)
            if((name[i]|0x20)=='l' && (name[i+1]|0x20)=='i' && (name[i+2]|0x20)=='s' && (name[i+3]|0x20)=='t'){list=true;break;}
        vt_key[h]=vt;vt_list[h]=list?1:0;
        bt_fmt::put_payload(*buf,'V',list?1:0,rva,vt,0,name,static_cast<unsigned>(strlen(name)));
        return list;
    }
    return false;
}
static void object_value(uint64_t v) {   // under lock: a list object (tlib list: +08 -> u32 list id, pool DAT_27D4130) gets an L record
    uint64_t vt=0;
    if(!v || !copy(&vt,reinterpret_cast<const void *>(v),8))return;
    if(vt<reinterpret_cast<uintptr_t>(image) || vt>=image_end || !list_class(vt))return;
    uint64_t handle=0;uint32_t id=0x14000;copy(&handle,reinterpret_cast<const void *>(v+8),8);
    if(handle)copy(&id,reinterpret_cast<const void *>(handle),4);
    uint64_t items[kListItems];unsigned n=0,count=0;
    Obj heads=pointer(image,GA(GA_27D4140));
    if(pointer(image,GA(GA_27D4138)) && heads && id<*reinterpret_cast<const unsigned *>(image+GA(GA_27D4170))) {
        uint64_t k=0;copy(&k,heads+static_cast<size_t>(id)*8,8);
        while(k && count<kListWalk){Item it{};if(!copy(&it,reinterpret_cast<const void *>(k),sizeof(it)))break;if(n<kListItems)items[n++]=it.value;++count;k=it.next;}
    }
    bt_fmt::put_payload(*buf,'L',0,id,v,count,items,n*8);
}
static void board(unsigned op,uint64_t store,unsigned key,uint64_t value,bool ok,unsigned occurrence) {
    if(!on)return;
    AcquireSRWLockExclusive(&lock);thread_mark(false);
    bt_fmt::put(*buf,op<2?'R':'W',op|(ok?0x80u:0u),occurrence&0xFFFF,key,value,store);
    if(op==1 || op==3)object_value(value);
    done();ReleaseSRWLockExclusive(&lock);
}
static void key_name(unsigned op,const char *name) {
    if(!on || !name)return;
    char s[128];const unsigned n=copy_string(s,name,sizeof(s));const uint32_t h=bt_fmt::name_hash(s,n);
    AcquireSRWLockExclusive(&lock);
    unsigned slot=(h*2654435761u>>12)&(kNames-1);bool fresh=false;
    for(unsigned probe=0;probe<kNames;++probe,slot=(slot+1)&(kNames-1)) {
        if(name_used[slot] && name_key[slot]==h)break;
        if(!name_used[slot]){name_used[slot]=true;name_key[slot]=h;fresh=true;break;}
    }
    if(fresh){thread_mark(false);bt_fmt::put_payload(*buf,'K',op,h,0,0,s,n);done();}
    ReleaseSRWLockExclusive(&lock);
}
static void tree(char tag,unsigned which,unsigned rva,uint64_t y,uint64_t z) {
    if(!on)return;
    AcquireSRWLockExclusive(&lock);thread_mark(tag=='G');
    bt_fmt::put(*buf,tag,which,0,rva,y,z);done();
    ReleaseSRWLockExclusive(&lock);
}
static void meta(unsigned code,uint64_t y,uint64_t z) {
    if(!on)return;
    AcquireSRWLockExclusive(&lock);bt_fmt::put(*buf,'M',0,0,code,y,z);done();write_out();ReleaseSRWLockExclusive(&lock);
}
}
#endif
// Node Execute through the decision record when it is open (original mode), else the slot's previous function.
static uint64_t exec_node(unsigned index,Obj node,Obj context,Obj subject) {
#if !defined(NO_RUNTIME_LOG) || defined(AI_TRACE_FIXTURE)
    if(bt::on)return bt::call(index,node,context,subject);
#endif
    return originals[index](node,context,subject);
}
static uint64_t call_original(unsigned index,Obj node,Obj context,Obj subject) {
    uint64_t result=0;
    __try {result=exec_node(index,node,context,subject);}
    __finally {
        if(AbnormalTermination() && --depth==0)InterlockedDecrement(&active);
    }
    return result;
}
#ifdef RUNTIME_COST_PROFILE
// Timing build only (2026-10-23): per native node class, calls / inclusive / self / max time of its
// Execute, cumulative, rewritten every ~5 s to data/performance/node_cost_<pid>.csv. No snapshot,
// no trace CSV; the original runs unchanged with the same arguments.
static volatile LONG cost_mode;
static volatile LONG64 node_calls[kNodes],node_total[kNodes],node_self[kNodes],node_max[kNodes];
static thread_local LONGLONG cost_children[256];
static thread_local unsigned cost_depth;
static volatile LONG64 cost_written;
static LONGLONG cost_qpc_second;   // local357: QPC ticks per second, set on the first call
static void cost_write() {
    LONGLONG now=static_cast<LONGLONG>(GetTickCount64()),last=cost_written;
    if(now-last<5000 || InterlockedCompareExchange64(&cost_written,now,last)!=last)return;
    wchar_t path[MAX_PATH];if(!GetModuleFileNameW(self_module,path,MAX_PATH))return;
    wchar_t *slash=wcsrchr(path,L'\\');if(!slash)return;
    swprintf_s(slash+1,MAX_PATH-static_cast<size_t>(slash+1-path),L"AI_TacticsMod\\data\\performance\\node_cost_%lu.csv",GetCurrentProcessId());
    LARGE_INTEGER f;QueryPerformanceFrequency(&f);double ms=1000.0/static_cast<double>(f.QuadPart);
    std::string out="index,node,calls,total_ms,self_ms,max_ms\n";char line[256];
    for(unsigned i=0;i<kNodes;++i) {if(!node_calls[i])continue;
        _snprintf_s(line,sizeof(line),_TRUNCATE,"%u,%s,%lld,%.3f,%.3f,%.3f\n",i,trace_nodes[i].name,
            node_calls[i],node_total[i]*ms,node_self[i]*ms,node_max[i]*ms);out+=line;}
    HANDLE h=CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h==INVALID_HANDLE_VALUE)return;DWORD done=0;WriteFile(h,out.data(),static_cast<DWORD>(out.size()),&done,nullptr);CloseHandle(h);
}
static uint64_t cost_run(unsigned index,Obj node,Obj context,Obj subject) {
    unsigned level=cost_depth;if(level>=256)return originals[index](node,context,subject);
    cost_children[level]=0;++cost_depth;
    if(!cost_qpc_second){LARGE_INTEGER f;QueryPerformanceFrequency(&f);cost_qpc_second=f.QuadPart;}
    LARGE_INTEGER a,b;QueryPerformanceCounter(&a);
    uint64_t result=0;
    __try {result=originals[index](node,context,subject);}
    __finally {
        QueryPerformanceCounter(&b);LONGLONG spent=b.QuadPart-a.QuadPart;--cost_depth;
        InterlockedIncrement64(&node_calls[index]);InterlockedAdd64(&node_total[index],spent);
        InterlockedAdd64(&node_self[index],spent>cost_children[level]?spent-cost_children[level]:0);
        if(spent>node_max[index])node_max[index]=spent;
        if(level)cost_children[level-1]+=spent;
#ifndef NO_RUNTIME_LOG
        // local357 (local356 log: one CGetFootholdFightingStrengthNode Execute of 9.6 s): one Execute of a second or more. army = node
        // index (node_cost CSV index column), value = ms, hex = nesting depth on this thread (0 = outermost traced node).
        if(cost_qpc_second && spent>=cost_qpc_second)log_event("node_slow",index,static_cast<unsigned>(spent*1000/cost_qpc_second),level);
#endif
    }
    if(!level)cost_write();
    return result;
}
#endif
static uint64_t run(unsigned index,Obj node,Obj context,Obj subject) {
#ifdef RUNTIME_COST_PROFILE
    if(cost_mode)return cost_run(index,node,context,subject);
#endif
    if(!InterlockedCompareExchange(&installed,0,0))return originals[index](node,context,subject);
    if(!trace_nodes[index].watch) {   // domestic/diplomacy etc.: count only, no state comparison
        InterlockedIncrement(&calls[index]);return exec_node(index,node,context,subject);
    }
    bool top=depth++==0;
    if(top){InterlockedIncrement(&active);before(index);}
    const unsigned saved_node=cur_node;cur_node=index;   // fn rows name the innermost running node
    uint64_t result=call_original(index,node,context,subject);
    cur_node=saved_node;
    if(--depth==0){after(index,node,result);InterlockedDecrement(&active);}
    return result;
}
static bool chained[kNodes];   // slot held one of the mod's own hooks at install (declared here for wrap below)
#ifdef RUNTIME_COST_PROFILE
// Ledger kind (local322): a slot holding the original Execute is original work the trace only observes (Probe: orig_alone + wait);
// a slot that held one of the mod's own hooks (chained, set at install before any call) mixes that hook with the original (Mod).
template<unsigned I> static uint64_t __fastcall wrap(Obj node,Obj context,Obj subject){
    static const costprofile::Key key(trace_nodes[I].name,chained[I]?costprofile::ledger::Mod:costprofile::ledger::Probe);
    costprofile::Scope scope(key);return run(I,node,context,subject);}
#else
template<unsigned I> static uint64_t __fastcall wrap(Obj node,Obj context,Obj subject){ COST_SCOPE(trace_nodes[I].name);return run(I,node,context,subject);}
#endif
template<unsigned... I> static constexpr std::array<Exec,sizeof...(I)> wrappers(std::integer_sequence<unsigned,I...>) {return {&wrap<I>...};}
static const auto replacement=wrappers(std::make_integer_sequence<unsigned,kNodes>{});
// A slot may hold the original Execute or a hook published earlier by one of the mod's own
// DLLs (SAN14_CombatAI.dll / SAN14_Convenience.dll, and since 리팩토링 1.5단계 a feature package SAN14F_*.dll beside this DLL); the
// trace then wraps that hook, so mod effects are observed too. Anything else (another program's hook) rejects the trace.
static bool mod_module(const void *p) {
    HMODULE module=nullptr;wchar_t path[MAX_PATH];
    if(!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS|GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT,
                           static_cast<LPCWSTR>(p),&module) || !module)return false;
    if(module==self_module)return true;
    if(!GetModuleFileNameW(module,path,MAX_PATH))return false;
    const wchar_t *name=wcsrchr(path,L'\\');name=name?name+1:path;
    return !_wcsicmp(name,L"SAN14_CombatAI.dll") || !_wcsicmp(name,L"SAN14_Convenience.dll") ||
           (package_names::is_package(name) && package_names::beside(path,self_module));
}
static bool (*accept_hook)(const void *)=&mod_module;
static Obj current[kNodes];
static bool guards_match() {
    for(unsigned i=0;i<kNodes;++i) {
        Obj now=pointer(image,trace_nodes[i].slot);
        if(now!=image+trace_nodes[i].execute && !accept_hook(now))return false;
    }
    return true;
}
static bool swap_slot(unsigned rva,Obj expected,Obj replacement_ptr) {
    auto slot=reinterpret_cast<void **>(image+rva);DWORD old=0,restored=0;
    if(!VirtualProtect(slot,8,PAGE_READWRITE,&old))return false;
    void *previous=InterlockedCompareExchangePointer(slot,replacement_ptr,expected);
    VirtualProtect(slot,8,old,&restored);
    return previous==expected;
}
// compat1211-27 (local551 in-game, 「훅 점검 이상」 at 134C1D0 / 134CC78 / 1354D80): a node slot that holds this trace's wrapper leads
// to originals[i], which the wrapper reads on every call. patch_journal::cell reads and writes our hooks there (nullptr = not ours).
unsigned char *chain_cell(unsigned char *slot) {
    for(unsigned i=0;i<kNodes;++i)
        if(image+trace_nodes[i].slot==slot)
            return pointer(image,trace_nodes[i].slot)==reinterpret_cast<Obj>(replacement[i])?reinterpret_cast<unsigned char *>(&originals[i]):nullptr;
    return nullptr;
}
// compat1212-01 (local552 in-game: Layout's unhook of the wrapped domestic node slots came back STUCK, their hooks stayed below the
// wrapper): the mod window's live apply (title screen, no AI tree running) takes this trace's wrappers out of the node slots first
// (each slot back to the function below it), so Layout, the journal and the late-install guards find their own values, and wraps them
// again after, over whatever the apply left there.
static bool held_out[kNodes];
void hold(bool out) {
    unsigned moved=0;
    for(unsigned i=0;i<kNodes;++i) {
        if(out) {
            held_out[i]=swap_slot(trace_nodes[i].slot,reinterpret_cast<Obj>(replacement[i]),reinterpret_cast<Obj>(originals[i]));
            if(held_out[i])++moved;
            continue;
        }
        if(!held_out[i])continue;
        held_out[i]=false;
        const Obj now=pointer(image,trace_nodes[i].slot);
        current[i]=now;chained[i]=now!=image+trace_nodes[i].execute;originals[i]=reinterpret_cast<Exec>(now);
        if(swap_slot(trace_nodes[i].slot,now,reinterpret_cast<Obj>(replacement[i])))++moved;
    }
#ifndef AI_TRACE_FIXTURE
    if(moved)log_event("ai_trace_hold",out?1u:0u,moved,0);   // army 1 = wrappers out, 0 = back in; value = slots
#else
    (void)moved;
#endif
}
#ifdef AI_TRACE_FIXTURE
static unsigned fail_after;
#endif
static bool open_output(const wchar_t *mode) {
    if(!output_path[0]) {
        wchar_t dir[MAX_PATH];
        if(!GetModuleFileNameW(self_module,dir,MAX_PATH))return false;
        wchar_t *slash=wcsrchr(dir,L'\\');if(!slash)return false;*slash=0;
        if(wcscat_s(dir,L"\\AI_TacticsMod\\data\\ai_trace"))return false;
        CreateDirectoryW(dir,nullptr);
        SYSTEMTIME t;GetLocalTime(&t);
        if(swprintf_s(output_path,L"%s\\trace_%s_%04u%02u%02u_%02u%02u%02u.csv",dir,mode,t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond)<0)return false;
    }
    file=CreateFileW(output_path,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(file==INVALID_HANDLE_VALUE)return false;
    const char head[]="seq,day,thread,cause,node,next,result,conc,kind,id,commander,force,hex,troops,field,old,new,context\n";
    DWORD done=0;return WriteFile(file,head,sizeof(head)-1,&done,nullptr)!=0;
}
#if !defined(NO_RUNTIME_LOG) || defined(AI_TRACE_FIXTURE)
// ---- replay record (user 2026-11-25 "한 판 데모 기록", development/REPLAY_TRACE_PROPOSAL.md). The two pieces below are pure and
// checked by tests/ai_trace_fixture.cpp; the game side is in fn (diagnostic builds, ai_trace_original=1 only).
// reloc: a hooked prologue may hold one position-dependent field, named per target. rel = offset of a rel32/disp32 that ends its
// instruction (call/jcc rel32, RIP-relative operand without an immediate); jcc8 = offset of a short jcc, widened to jcc rel32.
// Returns the trampoline length before the jump back; 0 rejects the target (bad shape, field out of reach of the trampoline).
namespace reloc {
static unsigned relocate(const unsigned char *src,uintptr_t from,unsigned len,int rel,int jcc8,unsigned char *dst,uintptr_t to) {
    if(len<5 || len>16)return 0;
    auto put=[&](unsigned at,intptr_t target,unsigned end)->bool {   // rel32 at dst+at, measured from dst+end
        const intptr_t d=target-(static_cast<intptr_t>(to)+static_cast<intptr_t>(end));
        if(d<INT32_MIN || d>INT32_MAX)return false;
        const int32_t v=static_cast<int32_t>(d);memcpy(dst+at,&v,4);return true;
    };
    if(jcc8>=0) {
        const unsigned j=static_cast<unsigned>(jcc8);
        if(rel>=0 || j+2>len || src[j]<0x70 || src[j]>0x7F)return 0;
        memcpy(dst,src,j);dst[j]=0x0F;dst[j+1]=static_cast<unsigned char>(0x80|(src[j]&0x0F));
        if(!put(j+2,static_cast<intptr_t>(from)+static_cast<intptr_t>(j)+2+static_cast<signed char>(src[j+1]),j+6))return 0;
        memcpy(dst+j+6,src+j+2,len-j-2);
        return len+4;
    }
    memcpy(dst,src,len);
    if(rel>=0) {
        const unsigned r=static_cast<unsigned>(rel);
        if(r+4>len)return 0;
        int32_t old;memcpy(&old,src+r,4);
        if(!put(r,static_cast<intptr_t>(from)+static_cast<intptr_t>(r)+4+old,r+4))return 0;
    }
    return len;
}
}
// replay_fmt: the dump stream (replay_<time>.bin). Record = Rec + `length` bytes. BEGN (slot = point, offset 1 = keyframe),
// NAME (slot name; offset = block size; written when a slot is first seen, after a reset, or when it moved), BLK (one changed
// 4 KiB chunk; crc = CRC32 of the whole block after this dump, so a reader checks its reconstruction), LIST (u64 item pointers
// of one world list, slot = world offset), END. A keyframe writes every chunk of every visited block.
namespace replay_fmt {
#pragma pack(push,1)
struct Rec {char tag[4];uint32_t slot;uint64_t address;uint32_t offset,length,crc,day;};
#pragma pack(pop)
constexpr uint32_t kChunk=4096;
static uint32_t crc32(const unsigned char *p,size_t n,uint32_t c=0) {
    static uint32_t table[256];static bool ready;
    if(!ready){for(uint32_t i=0;i<256;++i){uint32_t v=i;for(int k=0;k<8;++k)v=(v&1)?0xEDB88320u^(v>>1):v>>1;table[i]=v;}ready=true;}
    c=~c;while(n--)c=table[(c^*p++)&0xFF]^(c>>8);return ~c;
}
struct Writer {
    struct Shadow {uint64_t address=0;uint32_t size=0;std::string bytes;};
    std::string out;std::vector<Shadow> shadow;uint32_t day=0;bool full=false;unsigned chunks=0;
    void rec(const char *tag,uint32_t slot,uint64_t address,uint32_t offset,const void *bytes,uint32_t length,uint32_t crc) {
        Rec r{};memcpy(r.tag,tag,4);r.slot=slot;r.address=address;r.offset=offset;r.length=length;r.crc=crc;r.day=day;
        out.append(reinterpret_cast<const char *>(&r),sizeof(r));if(length)out.append(static_cast<const char *>(bytes),length);
    }
    void begin(uint32_t point,uint32_t d,bool keyframe){day=d;full=keyframe;chunks=0;rec("BEGN",point,0,keyframe?1:0,nullptr,0,0);}
    void block(uint32_t slot,const char *name,uint64_t address,const unsigned char *bytes,uint32_t size) {
        if(slot>=shadow.size())shadow.resize(slot+1);
        Shadow &s=shadow[slot];const bool moved=s.address!=address || s.size!=size,fresh=full || moved;
        if(moved)rec("NAME",slot,address,size,name,static_cast<uint32_t>(strlen(name)),0);
        if(fresh){s.address=address;s.size=size;s.bytes.assign(reinterpret_cast<const char *>(bytes),size);}
        uint32_t crc=0;bool have=false;
        for(uint32_t off=0;off<size;off+=kChunk) {
            const uint32_t len=size-off<kChunk?size-off:kChunk;
            if(!fresh && !memcmp(s.bytes.data()+off,bytes+off,len))continue;
            if(!have){crc=crc32(bytes,size);have=true;}
            if(!fresh)memcpy(&s.bytes[off],bytes+off,len);
            rec("BLK ",slot,address,off,bytes+off,len,crc);++chunks;
        }
    }
    void list(uint32_t id,const uint64_t *items,uint32_t count){rec("LIST",id,0,0,items,count*8u,0);}
    void end(){rec("END ",0,0,0,nullptr,0,0);}
    void reset(){shadow.clear();}
};
}
// ---- entry hooks (local339 part 3, user 2026-11-25 "모르는 함수에 훅을 전체 다 걸어서 군단 장악 100%"; ai_trace_original=1 only).
// Every function of San14Library/materials/turn_functions.tsv the generator could hook (src/ai_trace_turn_hooks.h) gets a 5-byte JMP at
// its entry to a 32-byte stub: CALL common at an 8-aligned address, the displaced prologue (reloc::relocate), JMP back. common keeps the
// flags, the volatile integer registers and xmm0-5 and calls note(stub return, caller return), which counts the call and its edge
// (function, caller RVA, phase) lock-free and calls nothing (no lock, no allocation, no game call); RtlAddFunctionTable describes common
// so a stack walk taken inside it unwinds. A function counted cut_after times has its CALL swapped for a 5-byte NOP (one aligned 8-byte
// store; the stub then only replays the prologue and jumps back) and is re-armed for rearm_after more calls at each month end. The day end
// writes the new edges, the month end every edge's and function's count since the last month (decision record, bt_fmt):
//   H  new edge: b phase (1 inside the turn window 33E640 .. progress 4404D2, 2 inside a tree / corps decision entry, fn::Target::tree),
//      x caller RVA (return address; 0 = outside the image, e.g. a mod hook), y function RVA, z calls so far
//   h  edge calls since the last month end (same fields)
//   C  function calls since the last month end: b 1 = cut at the month end, x function RVA, y calls, z total counted calls
//   Z  hot cut (b 0) / re-arm (b 1): x function RVA, y total counted calls
//   M  meta 3 hooked / listed, 4 entry bytes differ / a thread inside the patch, 5 unresolved / bad shape or out of reach,
//      6 edges used / edges lost (table full), 7 threads suspended / not suspended
// A tail jump into a hooked function keeps the return address of the function that jumped (its caller's site). The stubs stay for the
// life of the process; nothing in the game is written except the entry bytes.
namespace turn {
constexpr unsigned kCommon=256;   // common (127 bytes) at +0, its unwind info at +128, RUNTIME_FUNCTION at +192; stubs from +256
constexpr unsigned kStride=32;    // CALL (5) + relocated prologue (<= 20) + JMP back (5)
constexpr unsigned kEdgeBits=18,kEdges=1u<<kEdgeBits,kProbe=64;
struct Edge {volatile LONG64 key;volatile LONG count;LONG month_base;unsigned char reported;};
struct Site {unsigned char *entry;unsigned rva;unsigned char len;signed char rel,jcc8;const unsigned char *bytes;};
struct Report {unsigned listed,hooked,unresolved,differ,busy,shape,suspended,unsuspended;};
static LONG cut_after=1<<20,rearm_after=1<<17;
static volatile LONG window;              // turn window (fn kTurn .. kProgress)
static thread_local unsigned in_ai;       // inside a tree / corps decision entry on this thread (fn wrappers)
static unsigned char *region;
static uintptr_t stubs_lo,img_lo,img_span;
static unsigned count;
static unsigned *rvas;
static volatile LONG *calls,*cut;
static LONG *limit,*call_base;
static LONG64 *armed;
static unsigned char *cut_seen;
static Edge *edges;
static volatile LONG edges_used,edges_lost;
static volatile LONG on;
// common: 9C 50 51 52 41 50..41 53 (pushfq, rax rcx rdx r8-r11), sub rsp 80h, movups xmm0-5 to [rsp+20h..], rcx = [rsp+C0h] (the stub's
// return address), rdx = [rsp+C8h] (the hooked function's return address), call callee, restore in reverse, ret. The function was
// entered with rsp = 8 mod 16, so callee gets an aligned stack with 20h bytes of home space.
static unsigned emit_common(unsigned char *at,const void *callee) {
    static const unsigned char head[]={0x9C,0x50,0x51,0x52,0x41,0x50,0x41,0x51,0x41,0x52,0x41,0x53,0x48,0x81,0xEC,0x80,0x00,0x00,0x00,
        0x0F,0x11,0x44,0x24,0x20,0x0F,0x11,0x4C,0x24,0x30,0x0F,0x11,0x54,0x24,0x40,0x0F,0x11,0x5C,0x24,0x50,0x0F,0x11,0x64,0x24,0x60,
        0x0F,0x11,0x6C,0x24,0x70,0x48,0x8B,0x8C,0x24,0xC0,0x00,0x00,0x00,0x48,0x8B,0x94,0x24,0xC8,0x00,0x00,0x00,0x48,0xB8};
    static const unsigned char tail[]={0xFF,0xD0,0x0F,0x10,0x44,0x24,0x20,0x0F,0x10,0x4C,0x24,0x30,0x0F,0x10,0x54,0x24,0x40,0x0F,0x10,0x5C,
        0x24,0x50,0x0F,0x10,0x64,0x24,0x60,0x0F,0x10,0x6C,0x24,0x70,0x48,0x81,0xC4,0x80,0x00,0x00,0x00,0x41,0x5B,0x41,0x5A,0x41,0x59,0x41,
        0x58,0x5A,0x59,0x58,0x9D,0xC3};
    memcpy(at,head,sizeof(head));memcpy(at+sizeof(head),&callee,8);memcpy(at+sizeof(head)+8,tail,sizeof(tail));
    return static_cast<unsigned>(sizeof(head)+8+sizeof(tail));
}
// UNWIND_INFO v1, prolog 19 bytes, 9 codes: sub rsp 80h (ALLOC_SMALL 15) at 19, push r11..r8 / rdx rcx rax (PUSH_NONVOL) at 12..2,
// pushfq (ALLOC_SMALL 0) at 1; one padding slot.
static void emit_unwind(unsigned char *base,unsigned length) {
    static const unsigned char info[]={1,19,9,0,19,0xF2,12,0xB0,10,0xA0,8,0x90,6,0x80,4,0x20,3,0x10,2,0x00,1,0x02,0,0};
    memcpy(base+128,info,sizeof(info));
    auto *rf=reinterpret_cast<RUNTIME_FUNCTION *>(base+192);rf->BeginAddress=0;rf->EndAddress=length;rf->UnwindData=128;
}
// One stub at s (address stub_at): CALL common, the prologue of entry (len bytes, field rel / jcc8) re-aimed for s+5, JMP entry+len.
// Returns its length (<= kStride) or 0 when the prologue cannot move or something is out of rel32 reach.
static unsigned emit_stub(unsigned char *s,uintptr_t stub_at,uintptr_t common_addr,const unsigned char *entry,unsigned len,int rel,int jcc8) {
    auto rel32=[](unsigned char *at,uintptr_t from_end,uintptr_t to)->bool {
        const intptr_t d=static_cast<intptr_t>(to)-static_cast<intptr_t>(from_end);
        if(d<INT32_MIN || d>INT32_MAX)return false;
        const int32_t v=static_cast<int32_t>(d);memcpy(at,&v,4);return true;
    };
    memset(s,0xCC,kStride);
    s[0]=0xE8;if(!rel32(s+1,stub_at+5,common_addr))return 0;
    const unsigned tl=reloc::relocate(entry,reinterpret_cast<uintptr_t>(entry),len,rel,jcc8,s+5,stub_at+5);
    if(!tl || 10+tl>kStride)return 0;
    s[5+tl]=0xE9;if(!rel32(s+6+tl,stub_at+10+tl,reinterpret_cast<uintptr_t>(entry)+len))return 0;
    return 10+tl;
}
static void cut_stub(unsigned id) {   // CALL common -> 0F 1F 44 00 00 (5-byte NOP); the 3 prologue bytes after it stay
    InterlockedExchange64(reinterpret_cast<volatile LONG64 *>(stubs_lo+static_cast<uintptr_t>(id)*kStride),(armed[id]&~0xFFFFFFFFFFll)|0x0Fll|(0x1Fll<<8)|(0x44ll<<16));
}
// Runs inside every hooked call (through common): counts only. No call, no lock, no allocation.
static void note(uint64_t stub_return,uint64_t caller) {
    const uint64_t off=stub_return-5-stubs_lo;
    if(off>=static_cast<uint64_t>(count)*kStride)return;
    const unsigned id=static_cast<unsigned>(off/kStride);
    if(InterlockedIncrement(&calls[id])==limit[id]){cut_stub(id);InterlockedExchange(&cut[id],1);}
    const uint64_t rva=caller-img_lo<img_span?(caller-img_lo)&0x3FFFFFFFull:0;
    const uint64_t phase=(window?1u:0u)|(in_ai?2u:0u);
    const uint64_t key=(static_cast<uint64_t>(id)+1)<<32|phase<<30|rva;
    unsigned h=static_cast<unsigned>((key*0x9E3779B97F4A7C15ull)>>(64-kEdgeBits));
    for(unsigned p=0;p<kProbe;++p,h=(h+1)&(kEdges-1)) {
        Edge &e=edges[h];
        LONG64 k=e.key;
        if(!k){k=InterlockedCompareExchange64(&e.key,static_cast<LONG64>(key),0);if(!k){InterlockedIncrement(&edges_used);k=static_cast<LONG64>(key);}}
        if(static_cast<uint64_t>(k)==key){InterlockedIncrement(&e.count);return;}
    }
    InterlockedIncrement(&edges_lost);
}
// Hooks sites[0..n) (sorted by address). region: kCommon + n * kStride bytes, read/write/execute, within rel32 reach of every entry;
// [lo, lo+span) is the image the caller RVAs are taken from. Everything is allocated before the other threads are suspended; while they
// are suspended only VirtualProtect, the entry writes and the context reads run. An entry a suspended thread is inside is left alone.
static Report install(const Site *sites,unsigned n,unsigned char *region_at,uintptr_t lo,uintptr_t span) {
    Report r{};r.listed=n;
    region=region_at;stubs_lo=reinterpret_cast<uintptr_t>(region)+kCommon;img_lo=lo;img_span=span;count=n;
    rvas=new unsigned[n]();calls=new LONG[n]();cut=new LONG[n]();limit=new LONG[n]();call_base=new LONG[n]();armed=new LONG64[n]();
    cut_seen=new unsigned char[n]();edges=new Edge[kEdges]();
    std::vector<unsigned char> ready(n);
    const unsigned common_length=emit_common(region,reinterpret_cast<const void *>(&note));
    emit_unwind(region,common_length);
    RtlAddFunctionTable(reinterpret_cast<RUNTIME_FUNCTION *>(region+192),1,reinterpret_cast<DWORD64>(region));
    for(unsigned i=0;i<n;++i) {
        const Site &s=sites[i];rvas[i]=s.rva;limit[i]=cut_after;
        unsigned char *stub=region+kCommon+static_cast<size_t>(i)*kStride;memset(stub,0xCC,kStride);
        if(!s.entry){++r.unresolved;continue;}
        if(memcmp(s.entry,s.bytes,s.len)){++r.differ;continue;}
        const intptr_t to_stub=reinterpret_cast<intptr_t>(stub)-reinterpret_cast<intptr_t>(s.entry+5);
        if(to_stub<INT32_MIN || to_stub>INT32_MAX ||
           !emit_stub(stub,reinterpret_cast<uintptr_t>(stub),reinterpret_cast<uintptr_t>(region),s.entry,s.len,s.rel,s.jcc8)){++r.shape;continue;}
        memcpy(&armed[i],stub,8);ready[i]=1;
    }
    FlushInstructionCache(GetCurrentProcess(),region,kCommon+static_cast<size_t>(n)*kStride);
    // the other threads of the process: listed, then opened and suspended (no allocation from here until they resume)
    std::vector<DWORD> tids;tids.reserve(1024);
    const DWORD self=GetCurrentThreadId(),pid=GetCurrentProcessId();
    HANDLE snap=CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD,0);
    if(snap!=INVALID_HANDLE_VALUE) {
        THREADENTRY32 te{};te.dwSize=sizeof(te);
        for(BOOL ok=Thread32First(snap,&te);ok;ok=Thread32Next(snap,&te))
            if(te.th32OwnerProcessID==pid && te.th32ThreadID!=self)tids.push_back(te.th32ThreadID);
        CloseHandle(snap);
    }
    std::vector<HANDLE> held(tids.size(),nullptr);std::vector<uintptr_t> rips(tids.size(),0);
    for(size_t k=0;k<tids.size();++k) {
        HANDLE t=OpenThread(THREAD_SUSPEND_RESUME|THREAD_GET_CONTEXT,FALSE,tids[k]);
        if(!t){++r.unsuspended;continue;}
        if(SuspendThread(t)==static_cast<DWORD>(-1)){CloseHandle(t);++r.unsuspended;continue;}
        alignas(16) CONTEXT c{};c.ContextFlags=CONTEXT_CONTROL;
        if(GetThreadContext(t,&c))rips[k]=static_cast<uintptr_t>(c.Rip);
        held[k]=t;++r.suspended;
    }
    InterlockedExchange(&on,1);
    for(unsigned i=0;i<n;++i) {
        if(!ready[i])continue;
        unsigned char *entry=sites[i].entry;const uintptr_t e=reinterpret_cast<uintptr_t>(entry);
        bool busy=false;for(uintptr_t rip:rips)if(rip>e && rip<e+5)busy=true;
        if(busy){++r.busy;continue;}
        unsigned char patch[5];patch[0]=0xE9;
        const int32_t d=static_cast<int32_t>(reinterpret_cast<intptr_t>(region+kCommon+static_cast<size_t>(i)*kStride)-static_cast<intptr_t>(e+5));
        memcpy(patch+1,&d,4);
        DWORD old=0,restored=0;
        if(!VirtualProtect(entry,5,PAGE_EXECUTE_READWRITE,&old)){++r.shape;continue;}
        if((e&7)<=3) {   // inside one aligned 8-byte word (functions start 16-aligned): one store, so a thread the list missed sees old or new
            auto *word=reinterpret_cast<volatile LONG64 *>(e&~uintptr_t(7));const unsigned at=static_cast<unsigned>(e&7);
            LONG64 v=*word;unsigned char b[8];memcpy(b,&v,8);memcpy(b+at,patch,5);LONG64 nv;memcpy(&nv,b,8);
            InterlockedExchange64(word,nv);
        } else memcpy(entry,patch,5);
        VirtualProtect(entry,5,old,&restored);++r.hooked;
    }
    FlushInstructionCache(GetCurrentProcess(),nullptr,0);
    for(HANDLE t:held)if(t){ResumeThread(t);CloseHandle(t);}
    return r;
}
// Day end (fn kDayEnd, the thread that ended the day): new edges; at a month change also every count since the last month, then re-arm.
static void day(uint32_t old_day,uint32_t new_day) {
    if(!on || !bt::on)return;
    const bool monthly=old_day/30!=new_day/30;
    AcquireSRWLockExclusive(&bt::lock);bt::thread_mark(false);
    for(unsigned i=0;i<kEdges;++i) {
        Edge &e=edges[i];const uint64_t k=static_cast<uint64_t>(e.key);if(!k)continue;
        const LONG c=e.count;if(!c)continue;
        const unsigned id=static_cast<unsigned>(k>>32)-1,phase=static_cast<unsigned>(k>>30)&3,caller=static_cast<unsigned>(k&0x3FFFFFFFull);
        if(id>=count)continue;
        if(!e.reported){e.reported=1;bt_fmt::put(*bt::buf,'H',phase,0,caller,rvas[id],static_cast<uint64_t>(c));bt::done();}
        if(monthly && c!=e.month_base){bt_fmt::put(*bt::buf,'h',phase,0,caller,rvas[id],static_cast<uint64_t>(c-e.month_base));e.month_base=c;bt::done();}
    }
    for(unsigned id=0;id<count;++id) {
        const LONG c=calls[id];
        if(cut[id] && !cut_seen[id]){cut_seen[id]=1;bt_fmt::put(*bt::buf,'Z',0,0,rvas[id],static_cast<uint64_t>(c),0);bt::done();}
        if(!monthly)continue;
        if(c!=call_base[id]){bt_fmt::put(*bt::buf,'C',cut[id]?1:0,0,rvas[id],static_cast<uint64_t>(c-call_base[id]),static_cast<uint64_t>(c));call_base[id]=c;bt::done();}
        if(cut[id]) {
            limit[id]=c+rearm_after;InterlockedExchange(&cut[id],0);cut_seen[id]=0;
            InterlockedExchange64(reinterpret_cast<volatile LONG64 *>(stubs_lo+static_cast<uintptr_t>(id)*kStride),armed[id]);
            bt_fmt::put(*bt::buf,'Z',1,0,rvas[id],static_cast<uint64_t>(c),0);bt::done();
        }
    }
    if(monthly){bt_fmt::put(*bt::buf,'M',0,0,6,static_cast<uint64_t>(edges_used),static_cast<uint64_t>(edges_lost));bt::done();}
    bt::write_out();
    ReleaseSRWLockExclusive(&bt::lock);
}
}
#endif
#if !defined(NO_RUNTIME_LOG) && !defined(AI_TRACE_FIXTURE)
// ---- fn_trace (user 2026-11-10 "출진부터 야전지휘까지 관여하는 모든 원작함수에 호출기"): diagnostic builds,
// ai_trace_original=1 only (no mod hook anywhere). Each listed original function gets a 5-byte JMP at its
// entry to a wrapper that passes the same eight integer arguments to a trampoline (the displaced prologue
// instructions + JMP back) and returns its RAX unchanged; nothing in the game is written. The prologue bytes
// were decoded from the current plain EXE (tools/pelib.py): whole instructions, no RIP-relative or branch
// operand. A target whose entry bytes differ (another build or hook) is skipped and logged. Rows:
//   cause fn_in / fn, node = innermost traced BT node on the thread, next = function, field args,
//   old = caller RVA (return address), new = nesting depth, context = decoded arguments | after-state.
//   A return address outside the game image is a tail jump through a traced function (2A3470 ends in JMP 2EC570, so 2EC570's
//   wrapper returns into 2A3470's wrapper): old is then the RVA of that enclosing traced function.
namespace fn {
using Fn8=uint64_t(__fastcall *)(uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t,uint64_t);
// args: a army*, t troops*, A area* (+3A centre hex), h hex, i int, p raw pointer, o out army**, r int record (13 ints),
//       T tile object* (world+E270 entry), n node object (RTTI name), s 61F10 stage state, x army/troops/other
// mode (second observation build, user 2026-11-25 "한 빌드로 진행", development/CORPS_AI_RESEARCH_LIST.md X01~X08):
//   quiet      row only when the call changed the army's decision fields, held order or tree bits (273AC0 runs for every
//              army 12 times a day); context |바뀜 lists them
//   state_map  B27D70 observed from the action nodes only (the composite machinery calls it on every tick): row on a new or
//              changed state per (context, node) and on every resume path (context +38 pending / +30 list), with the state words.
//              The mod never calls B27D70: it pops context +38/+30.
//   bases      city corps slots before/after (B2D30), one `city` row per change
//   owner      row only when the hex owner changed (186E60 returns it), with the return-address chain (|사슬), because the
//              step painting reaches 186E60 through 187450 every time
//   state_dump the node's own state at exit (the last B27D70 result for this node on the thread)
//   board      blackboard store call (local339): one R / W / K record in the decision record (bt_<time>.bin), no CSV row; aux = op
//   tree       tree entry marker only (G / g records), no CSV row
//   kRng and after: replay record targets (replay_call below)
enum FnMode : unsigned char {kPlain,kQuiet,kStateMap,kBases,kOwner,kStateDump,kBoard,kTree,kRng,kRngSet,kHash,kCrt,kTurn,kProgress,kDayEnd,kLoad,kEvent,kCombat,kGen,kTimer,kSrand,kIsolate};
// rel / jcc8: the one position-dependent field of a longer prologue (reloc::relocate); -1 = none. aux: blackboard op (kBoard).
// tree: decision-record marker kind (bt::tree, G / g) written around the call in any mode; it also marks the thread as running a
// computer decision for the entry-hook edges (fn::in_ai).
struct Target {unsigned rva;unsigned char len;unsigned char bytes[16];const char *name;const char *args;bool enter;FnMode mode;signed char rel=-1,jcc8=-1,aux=-1,tree=-1;};
static const Target targets[]={
    {GA(GA_2ECEA0),5,{0x48,0x89,0x5C,0x24,0x08},"2ECEA0_set_action","ai",false},
    {GA(GA_2ECF00),5,{0x48,0x89,0x5C,0x24,0x08},"2ECF00_set_target","aii",false},
    {GA(GA_2F05A0),5,{0x48,0x89,0x5C,0x24,0x08},"2F05A0_set_relay","aih",false},
    {GA(GA_CF570),6,{0x40,0x57,0x41,0x56,0x41,0x57},"CF570_prepend_relay","ah",false},
    {GA(GA_A3370),5,{0x48,0x89,0x5C,0x24,0x08},"A3370_clear_relays","a",false},
    {GA(GA_2EC570),5,{0x48,0x89,0x5C,0x24,0x18},"2EC570_retreat","aiii",false},
    {GA(GA_A33B0),7,{0x33,0xC0,0xBA,0x10,0xBD,0x00,0x00},"A33B0_clear_work_list","t",false},
    {GA(GA_A33E0),9,{0x4C,0x8B,0xC1,0x41,0xB9,0x10,0xBD,0x00,0x00},"A33E0_remove_work_item","ti",false},
    {GA(GA_CC160),7,{0x48,0x8B,0xC4,0x4C,0x89,0x48,0x20},"CC160_route_members","tpAAp",true},
    {GA(GA_B7DC0),5,{0x4C,0x89,0x4C,0x24,0x20},"B7DC0_route_to_area","aAppi",true},
    {GA(GA_D1760),5,{0x4C,0x89,0x44,0x24,0x18},"D1760_plan_cut_logistics","apo",true},
    {GA(GA_C5AC0),6,{0x40,0x55,0x56,0x57,0x41,0x54},"C5AC0_plan_advantage_move","pa",true},
    {GA(GA_CD5F0),6,{0x48,0x8B,0xC4,0x57,0x41,0x54},"CD5F0_plan_occupy_neighbour","pappii",true},
    {GA(GA_CED10),6,{0x40,0x57,0x48,0x83,0xEC,0x20},"CED10_plan_recover_logistics","pa",true},
    {GA(GA_C0390),5,{0x48,0x89,0x5C,0x24,0x08},"C0390_path_to_list","pip",true},
    {GA(GA_27D490),7,{0x48,0x8B,0xC4,0x48,0x89,0x48,0x08},"27D490_facility_handoff","ta",true},
    {GA(GA_43A50),5,{0x48,0x89,0x5C,0x24,0x08},"43A50_make_sortie_order","pppri",true},
    {GA(GA_1EDC30),6,{0x40,0x55,0x56,0x57,0x41,0x54},"1EDC30_run_sortie_order","ri",true},
    // Purpose not settled by static analysis (user 2026-11-10 "원인을 모르던 함수들까지 추적해서 기능을 확정"):
    // 61F10 stage functions (node, troops, ctx, node state), two unnamed army-tree nodes (bits 0x20/0x40),
    // the 65A60 helpers and the daily 2E6E00 that reads the cut-logistics bit.
    {GA(GA_720E0),5,{0x4C,0x89,0x4C,0x24,0x20},"720E0_siege_stage","ptps",true},
    {GA(GA_73E60),7,{0x48,0x8B,0xC4,0x4C,0x89,0x48,0x20},"73E60_siege_stage","ptps",true},
    {GA(GA_738A0),7,{0x48,0x8B,0xC4,0x4C,0x89,0x48,0x20},"738A0_siege_stage","ptps",true},
    {GA(GA_72D30),7,{0x48,0x8B,0xC4,0x4C,0x89,0x48,0x20},"72D30_siege_stage","ptps",true},
    {GA(GA_704A0),6,{0x48,0x8B,0xC4,0x55,0x41,0x54},"704A0_siege_stage","ptps",true},
    {GA(GA_72960),6,{0x48,0x8B,0xC4,0x55,0x41,0x54},"72960_siege_stage","ptps",true},
    {GA(GA_1F760),6,{0x40,0x53,0x48,0x83,0xEC,0x20},"1F760_army_node_bit20","npp",true},
    {GA(GA_1FEE0),6,{0x40,0x53,0x48,0x83,0xEC,0x20},"1FEE0_army_node_bit40","npp",true},
    {GA(GA_CCDF0),7,{0x48,0x8B,0xC4,0x4C,0x89,0x40,0x18},"CCDF0_area_attack_helper","xxxx",true},
    {GA(GA_CAA60),7,{0x48,0x8B,0xC4,0x4C,0x89,0x40,0x18},"CAA60_area_attack_helper","xxxx",true},
    {GA(GA_2E6E00),6,{0x48,0x8B,0xC4,0x55,0x41,0x54},"2E6E00_daily_cut_report","xx",true},
    // Second build (2026-11-25; San14Sim/docs/orig/ai/roles.md 6-4a, 6-5, 6-6). Prologues decoded by hand from the current
    // plain EXE (tools/current_image.py), whole instructions, no RIP-relative or branch operand:
    //   273AC0 mov rax,rsp | push rbp | lea rbp,[rax-8E8]; 2A2C90 push r14 | sub rsp,890; 2FFB00/B27D70 push rbx | sub rsp,20;
    //   B6730 push rsi | sub rsp,50; 186E60 push rbp,rbx,rsi,rdi; 6AA10 mov rax,rsp | mov [rax+18],r8; B3EE0 mov [rsp+18],r8d;
    //   the rest mov rax,rsp | push rbp | push r12, or one mov [rsp+n],reg.
    // X02 writers outside the trees: daily order check, order end / after-order (tail JMP 2EC570), nearest base target,
    // the lone-army ambush after the troops tree and its supply-cut test, the area-attack reroute, the unit-entry relay rewrites.
    {GA(GA_273AC0),11,{0x48,0x8B,0xC4,0x55,0x48,0x8D,0xA8,0x18,0xF7,0xFF,0xFF},"273AC0_daily_order_check","a",false,kQuiet},
    {GA(GA_2A2C90),9,{0x41,0x56,0x48,0x81,0xEC,0x90,0x08,0x00,0x00},"2A2C90_order_end","ai",true,kPlain},
    {GA(GA_2A3470),5,{0x48,0x89,0x5C,0x24,0x08},"2A3470_after_order","a",true,kPlain},
    {GA(GA_2FFB00),6,{0x40,0x53,0x48,0x83,0xEC,0x20},"2FFB00_nearest_base_target","a",true,kPlain},
    {GA(GA_CE7E0),6,{0x48,0x8B,0xC4,0x55,0x41,0x54},"CE7E0_lone_army_ambush","t",true,kPlain},
    {GA(GA_9FAD0),5,{0x48,0x89,0x4C,0x24,0x08},"9FAD0_player_cuts_supply","xx",false,kPlain},
    {GA(GA_B0EA0),5,{0x48,0x89,0x54,0x24,0x10},"B0EA0_area_attack_reroute","pt",true,kPlain},
    {GA(GA_C7E50),6,{0x48,0x8B,0xC4,0x55,0x41,0x54},"C7E50_relay_other_area","pa",true,kPlain},
    {GA(GA_C70F0),6,{0x48,0x8B,0xC4,0x55,0x41,0x54},"C70F0_relay_same_area","pa",true,kPlain},
    // X01/X06 decision entries (thread, day, order): corps decision and its tree, troops and unit tree entries.
    {GA(GA_4403E0),6,{0x48,0x8B,0xC4,0x55,0x41,0x54},"4403E0_corps_decision","p",true,kPlain,-1,-1,-1,4},
    {GA(GA_440B30),6,{0x48,0x8B,0xC4,0x55,0x41,0x54},"440B30_corps_decision_2","p",true,kPlain,-1,-1,-1,5},
    {GA(GA_B6730),6,{0x40,0x56,0x48,0x83,0xEC,0x50},"B6730_corps_tree","px",true,kPlain,-1,-1,-1,1},
    {GA(GA_D4E20),5,{0x48,0x89,0x5C,0x24,0x08},"D4E20_troops_tree_entry","pt",true,kPlain},
    {GA(GA_D4D00),5,{0x48,0x89,0x5C,0x24,0x08},"D4D00_army_tree_entry","pa",true,kPlain},
    // X07 intercept (state at exit), X04 node state lifetime, X05 hex owner, January corps reshuffle (B2D30 → 294F60 / B3EE0).
    {GA(GA_6AA10),7,{0x48,0x8B,0xC4,0x4C,0x89,0x40,0x18},"6AA10_intercept","npt",true,kStateDump},
    {GA(GA_B27D70),6,{0x40,0x53,0x48,0x83,0xEC,0x20},"B27D70_node_state","pn",false,kStateMap},
    {GA(GA_186E60),5,{0x40,0x55,0x53,0x56,0x57},"186E60_hex_owner","pTiiiii",false,kOwner},
    {GA(GA_B2D30),5,{0x48,0x89,0x4C,0x24,0x08},"B2D30_corps_reshuffle","p",true,kBases},
    {GA(GA_294F60),6,{0x48,0x8B,0xC4,0x55,0x41,0x54},"294F60_corps_merge","ppi",true,kPlain},
    {GA(GA_B3EE0),5,{0x44,0x89,0x44,0x24,0x18},"B3EE0_corps_assign","ppi",true,kPlain},
    // local339 (2026-11-25, user "모르는 함수에 훅을 전체 다 걸어서 군단 장악 100%"): the behaviour-tree blackboard store API (every node
    // Execute calls only these seven of the engine's store functions, Ghidra calls.tsv; B28C70 / B28DE0 / B293C0 hash a name and call
    // B28BB0 / B28D20 / B29250) and the other three tree entries (docs/orig/ai/schedule.md), as decision-record rows only. Entry bytes
    // re-derived by tools/gen_ai_trace_turn_hooks.py --show (every row of this table passes --check-targets): mov [rsp+8],rbx, or
    // push rbx | sub rsp,20 (B6A40), mov rax,rsp | push rbp | push r12 (B6B00).
    {GA(GA_B28BB0),5,{0x48,0x89,0x5C,0x24,0x08},"B28BB0_bb_read_int","pipi",false,kBoard,-1,-1,0},
    {GA(GA_B28D20),5,{0x48,0x89,0x5C,0x24,0x08},"B28D20_bb_read_object","pipi",false,kBoard,-1,-1,1},
    {GA(GA_B29250),5,{0x48,0x89,0x5C,0x24,0x08},"B29250_bb_write_int","pii",false,kBoard,-1,-1,2},
    {GA(GA_B29460),5,{0x48,0x89,0x5C,0x24,0x08},"B29460_bb_write_object","pip",false,kBoard,-1,-1,3},
    {GA(GA_B28C70),5,{0x48,0x89,0x5C,0x24,0x08},"B28C70_bb_read_int_named","pppi",false,kBoard,-1,-1,4},
    {GA(GA_B28DE0),5,{0x48,0x89,0x5C,0x24,0x08},"B28DE0_bb_read_object_named","pppi",false,kBoard,-1,-1,5},
    {GA(GA_B293C0),5,{0x48,0x89,0x5C,0x24,0x08},"B293C0_bb_write_int_named","ppi",false,kBoard,-1,-1,6},
    {GA(GA_B6A40),6,{0x40,0x53,0x48,0x83,0xEC,0x20},"B6A40_force_tree","pp",false,kTree,-1,-1,-1,0},
    {GA(GA_B6B00),6,{0x48,0x8B,0xC4,0x55,0x41,0x54},"B6B00_troops_tree","pp",false,kTree,-1,-1,-1,2},
    {GA(GA_B65D0),5,{0x48,0x89,0x5C,0x24,0x08},"B65D0_army_tree","pp",false,kTree,-1,-1,-1,3},
    // Replay record (2026-11-25, development/REPLAY_TRACE_PROPOSAL.md). Entry bytes read from the current plain EXE
    // (tools/current_image.py); the last numbers are rel / jcc8 of the one position-dependent field (reloc::relocate):
    //   3FDFF0 cmp ecx,2 | jl; 3FDBD0/3FDC20/3FDBC0 mov eax,[rip]; 3FDC10 mov [rip],ecx; 3FDC90/33EB20 mov rax,[rip];
    //   1029110/33CE60 sub rsp,28 | call; 2C4D40 test rcx,rcx | jz rel32; 428A00 sub rsp,38 | mov qword [rsp+20],-2.
    // Not hooked: 235150 (called for every army many times a frame) and 17A850 (damage notification, not the damage).
    {GA(GA_3FDFF0),5,{0x83,0xF9,0x02,0x7C,0x50},"3FDFF0_rng_below","i",false,kRng,-1,3},
    {GA(GA_3FDBD0),6,{0x8B,0x05,0xAA,0xCF,0x64,0x01},"3FDBD0_rng_next","",false,kRng,2},
    {GA(GA_3FDC20),6,{0x8B,0x05,0x5A,0xCF,0x64,0x01},"3FDC20_rng_int","i",false,kRng,2},
    {GA(GA_3FDC90),7,{0x48,0x8B,0x05,0xC9,0x32,0x38,0x02},"3FDC90_rng_range","ii",false,kRng,3},
    {GA(GA_3FDBC0),6,{0x8B,0x05,0xBA,0xCF,0x64,0x01},"3FDBC0_rng_get","",false,kRng,2},
    {GA(GA_3FDC10),6,{0x89,0x0D,0x6A,0xCF,0x64,0x01},"3FDC10_rng_set","i",false,kRngSet,2},
    {GA(GA_3FDAF0),5,{0x48,0x89,0x74,0x24,0x10},"3FDAF0_hash_rng","iiiiii",false,kHash},
    // local341: monthly new-officer generation for one force (3359B0 -> 335C20(context, force)); push rbp,rsi,rdi,r12. Every RNG call
    // made inside it gets a full row (no per-site or hash-row cap), and one "gen" row carries the candidate counter context+0xC.
    {GA(GA_335C20),6,{0x40,0x55,0x56,0x57,0x41,0x54},"335C20_new_officers","pp",false,kGen},
    {GA(GA_1029110),9,{0x48,0x83,0xEC,0x28,0xE8,0x47,0x20,0x01,0x00},"1029110_crt_rand","",false,kCrt,5},
    {GA(GA_42D5B0),6,{0x40,0x53,0x48,0x83,0xEC,0x20},"42D5B0_turn_reseed","p",false,kRngSet},
    {GA(GA_428A00),13,{0x48,0x83,0xEC,0x38,0x48,0xC7,0x44,0x24,0x20,0xFE,0xFF,0xFF,0xFF},"428A00_rng_restore","p",false,kRngSet},
    {GA(GA_420380),5,{0x48,0x89,0x5C,0x24,0x08},"420380_rng_setter","ppi",false,kRngSet},
    {GA(GA_420C90),5,{0x48,0x89,0x6C,0x24,0x10},"420C90_rng_setter","ppi",false,kRngSet},
    {GA(GA_33EB20),7,{0x48,0x8B,0x05,0x39,0x24,0x44,0x02},"33EB20_day_tick","",false,kDayEnd,3},
    {GA(GA_33CE60),9,{0x48,0x83,0xEC,0x28,0xE8,0x07,0x95,0x5F,0x00},"33CE60_new_game_seed","",false,kLoad,5},
    {GA(GA_339CF0),5,{0x40,0x55,0x53,0x56,0x57},"339CF0_seed_serialize","pp",false,kLoad},
    // local371 fixed seeds (ai_trace_seed, see replay_call): timer 936370 (push rbx | sub rsp,20; answers the seed only inside 33CE60)
    // and CRT srand 102913C (push rbx | sub rsp,20; every call is a `rngset` row, seeded = seed + call number).
    {GA(GA_936370),6,{0x40,0x53,0x48,0x83,0xEC,0x20},"936370_timer_ms","",false,kTimer},
    {GA(GA_102913C),6,{0x40,0x53,0x48,0x83,0xEC,0x20},"102913C_crt_srand","i",false,kSrand},
    // local372: 424EC0 picks the player's proposal candidates at the strategy entry (about 900 state rolls, only the proposal table
    // is written). With a seed the RNG state is put back after it (sub rsp,38 | mov qword [rsp+20],-2).
    {GA(GA_424EC0),13,{0x48,0x83,0xEC,0x38,0x48,0xC7,0x44,0x24,0x20,0xFE,0xFF,0xFF,0xFF},"424EC0_proposals","",false,kIsolate},
    {GA(GA_44C2C0),6,{0x40,0x53,0x48,0x83,0xEC,0x30},"44C2C0_turn_state","p",false,kTurn},
    {GA(GA_44DEE0),6,{0x48,0x8B,0xC4,0x55,0x41,0x54},"44DEE0_day_progress","p",false,kProgress},
    {GA(GA_2C4D40),9,{0x48,0x85,0xC9,0x0F,0x84,0x7C,0x0D,0x00,0x00},"2C4D40_barbarian_turn","p",false,kEvent,5},
    {GA(GA_92870),5,{0x48,0x89,0x5C,0x24,0x10},"92870_bt_random","pp",false,kEvent},
    {GA(GA_1E0EB0),7,{0x48,0x8B,0xC4,0x44,0x89,0x48,0x20},"1E0EB0_scheme","ppppp",false,kEvent},
    {GA(GA_2D53F0),5,{0x40,0x55,0x53,0x56,0x57},"2D53F0_army_create","pipi",false,kEvent},
    {GA(GA_175950),5,{0x40,0x55,0x57,0x41,0x56},"175950_combat_damage","ppp",false,kCombat},
};
constexpr unsigned kTargets=sizeof(targets)/sizeof(targets[0]);
constexpr unsigned kPage=0x2000;
static_assert(kTargets*64<=kPage,"one 64-byte stub + trampoline per target in the near pages");
static Fn8 tramp[kTargets];
static bool hooked[kTargets];
static thread_local unsigned fdepth;
static volatile LONG rows;
static uintptr_t image_hi;                        // end of the game image (install)
static thread_local unsigned cur_fn=~0u;          // innermost traced function running on this thread
using turn::in_ai;                                // inside a tree / corps decision entry (Target::tree) on this thread
static thread_local Obj seen_state;               // last B27D70 result taken by an action node on this thread (state_dump)
static thread_local uint64_t seen_node;
// B27D70 call sites of the action nodes (return address within the first 0x80 bytes of these Execute functions; callers of
// B27D70 in the current build: 59CD0 5D5C0 61F10 65A60 66AE0 678D0 68600 69740 6AA10, the rest is the composite machinery).
constexpr unsigned kStateSites=9,kStateSiteSpan=0x80;
static uintptr_t state_site[kStateSites];
struct StateSlot {uint64_t ctx,node,state;};
constexpr unsigned kStateSlots=1u<<15;
static StateSlot *state_map;
static volatile LONG state_full;
struct Extra {const unsigned char *before,*after;const uintptr_t *chain;unsigned chain_n;Obj state;uint64_t old_state;int path,stack;bool fresh;};
constexpr unsigned kQuietBytes=(kArmyHi-kArmyLo)+kHoldBytes+8;
static void hex64(unsigned long long v){char b[20];int n=0;do{b[n++]="0123456789ABCDEF"[v&15];v>>=4;}while(v);text("0x");while(n)buffer->push_back(b[--n]);}
static bool read_words(Obj s,unsigned *w,unsigned n){__try{memcpy(w,s+8,n*4);return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
static void dump_state(Obj s) {   // 12 words from +08 (6AA10 state: +08..+34, structs 3.27)
    unsigned w[12];text("|상태 ");hex64(reinterpret_cast<uintptr_t>(s));
    if(!read_words(s,w,12)){text(" ?");return;}
    text(" [");for(unsigned k=0;k<12;++k){if(k)text(" ");text("+");hex(8+k*4);text("=");hex(w[k]);}text("]");
}
static unsigned army_slot(Obj p) {   // 22DA10: (army - Army[1]) / 512 + 1, checked against the table
    Obj first=table(kArmyTable,1,kMax);
    if(!p || !first || p<first)return 0;
    const uintptr_t d=static_cast<uintptr_t>(p-first);
    const unsigned id=(d%512)?0:static_cast<unsigned>(d/512)+1;
    return id && id<=kMax && table(kArmyTable,id,kMax)==p?id:0;
}
static unsigned troops_slot(Obj p) {
    if(!p)return 0;
    for(unsigned id=1;id<=kMax;++id)if(table(kTroopsTable,id,kMax)==p)return id;
    return 0;
}
static void relays(Obj a) {
    text("|경유");for(unsigned i=0;i<5;++i){unsigned h=*reinterpret_cast<unsigned short *>(a+0x2C+i*2);if(h>=48400)break;text(" ");number(h);}
    text("|목표칸 ");number(*reinterpret_cast<unsigned short *>(a+0x42));
    text("|행동비트 ");hex(*reinterpret_cast<unsigned *>(a+kArmyAi));
}
static void work_list(Obj t) {
    text("|목록");bool any=false;
    for(unsigned i=0;i<10;++i){unsigned h=*reinterpret_cast<unsigned short *>(t+0x18+i*2);if(h>=48400)continue;
        text(" ");area_name(hex_area(h));text("(");number(h);text(")");any=true;}
    if(!any)text(" -");
}
// quiet: decision fields (army_fields without the volatile ones), held order (+13E..), tree bits (+1F0..).
static bool quiet_take(Obj a,unsigned char *b) {
    if(!army_slot(a))return false;
    memcpy(b,a+kArmyLo,kArmyHi-kArmyLo);memcpy(b+(kArmyHi-kArmyLo),a+kArmyHold,kHoldBytes);memcpy(b+(kArmyHi-kArmyLo)+kHoldBytes,a+kArmyAi,8);
    return true;
}
static bool quiet_changed(const unsigned char *o,const unsigned char *n) {
    for(const auto &f:army_fields)if(!f.volatile_field && read_field(o,kArmyLo,f.offset,f.size)!=read_field(n,kArmyLo,f.offset,f.size))return true;
    return memcmp(o+(kArmyHi-kArmyLo),n+(kArmyHi-kArmyLo),kHoldBytes+8)!=0;
}
static void quiet_diff(const unsigned char *o,const unsigned char *n) {
    auto one=[](const char *name,unsigned a,unsigned b){if(a==b)return;text(" ");text(name);text(" ");number(a);text(">");number(b);};
    text("|바뀜");
    for(const auto &f:army_fields)if(!f.volatile_field)one(f.name,read_field(o,kArmyLo,f.offset,f.size),read_field(n,kArmyLo,f.offset,f.size));
    const unsigned char *ho=o+(kArmyHi-kArmyLo),*hn=n+(kArmyHi-kArmyLo);
    for(const auto &f:hold_fields)one(f.name,read_field(ho,kArmyHold,f.offset,f.size),read_field(hn,kArmyHold,f.offset,f.size));
    one("ai_bits",read_field(ho+kHoldBytes,0,0,4),read_field(hn+kHoldBytes,0,0,4));
    one("ai_target_army",read_field(ho+kHoldBytes,0,4,4),read_field(hn+kHoldBytes,0,4,4));
}
static void emit(unsigned i,const uint64_t *a,uint64_t caller,bool enter,uint64_t result,const Extra *x=nullptr) {
    if(!buffer || !InterlockedCompareExchange(&installed,0,0) || disk_full)return;
    const Target &t=targets[i];
    AcquireSRWLockExclusive(&lock);
    Obj army=nullptr,troops=nullptr;
    for(unsigned k=0;t.args[k] && k<8;++k) {
        if(t.args[k]=='a' && !army)army=reinterpret_cast<Obj>(a[k]);
        if(t.args[k]=='t' && !troops)troops=reinterpret_cast<Obj>(a[k]);
        if(t.args[k]=='x') {   // unknown argument: an army or troops pointer is recognised by its table slot
            Obj p=reinterpret_cast<Obj>(a[k]);
            if(!army && army_slot(p))army=p;else if(!troops && troops_slot(p))troops=p;
        }
    }
    const unsigned aid=army_slot(army),tid=troops?troops_slot(troops):(aid?*reinterpret_cast<unsigned short *>(army+0x58):0);
    number(++sequence);text(",");signed_number(current_day);text(",");number(GetCurrentThreadId());text(",");
    text(enter?"fn_in":"fn");text(",");text(cur_node<kNodes?trace_nodes[cur_node].name:"-");text(",");text(t.name);text(",");
    if(enter)text("");else number(result);text(",");text(active>1?"1":"0");text(",");
    if(aid) {
        text("army,");number(aid);text(",");number(*reinterpret_cast<unsigned short *>(army+0x12));text(",");
        number(army_owner(army));text(",");number(*reinterpret_cast<unsigned short *>(army+0x2A));text(",");number(tid);text(",");
    } else {text(troops?"troops,":"call,");number(tid);text(",0,0,0,");number(tid);text(",");}
    text("args,");number(caller);text(",");number(fdepth);text(",");
    for(unsigned k=0;t.args[k] && k<8;++k) {
        if(k)text(" ");
        const uint64_t v=a[k];
        switch(t.args[k]) {
        case 'a':{unsigned id=army_slot(reinterpret_cast<Obj>(v));text("부대");number(id);break;}
        case 't':text("군세");number(troops_slot(reinterpret_cast<Obj>(v)));break;
        case 'A':if(v){Obj ar=reinterpret_cast<Obj>(v);unsigned h=*reinterpret_cast<unsigned short *>(ar+0x3A);
                     text("지역 ");area_name(hex_area(h));text("(");number(h);text(")");}else text("지역 -");break;
        case 'h':{unsigned h=static_cast<unsigned>(v)&0xFFFF;text("칸");number(h);if(h<48400){text("(");area_name(hex_area(h));text(")");}break;}
        case 'T':{Obj first=table(0xE270,0,48399),p=reinterpret_cast<Obj>(v);   // tile object: hex = (tile - tile[0]) >> 5 (22F830), owner +14
                     if(first && p>=first && static_cast<uintptr_t>(p-first)<48400u*32u) {
                         const unsigned hh=static_cast<unsigned>((p-first)>>5);
                         text("칸");number(hh);text("(");area_name(hex_area(hh));text(") 소유");number(p[0x14]);
                     } else text("칸 ?");break;}
        case 'i':signed_number(static_cast<int>(v));break;
        case 'o':if(!enter && v){Obj target=*reinterpret_cast<Obj *>(v);text("결과부대");number(army_slot(target));}else text("out");break;
        case 'r':if(v){const int *r=reinterpret_cast<const int *>(v);text("rec[");
                     for(unsigned j=0;j<13;++j){if(j)text(" ");signed_number(r[j]);}text("]");}else text("rec -");break;
        case 's':if(v){Obj s=reinterpret_cast<Obj>(v);   // 61F10 node state (B27D70): +08 current / +10 next relay area, stage bytes, +30 hex
                     auto centre=[&](unsigned off){Obj ar=*reinterpret_cast<Obj *>(s+off);
                         if(ar){unsigned hh=*reinterpret_cast<unsigned short *>(ar+0x3A);area_name(hex_area(hh));text("(");number(hh);text(")");}else text("-");};
                     text("상태[현재 ");centre(0x08);text(" 다음 ");centre(0x10);
                     const unsigned offs[]={0x18,0x1C,0x1D,0x1E,0x1F,0x24,0x28,0x2C};
                     for(unsigned off:offs){text(" +");hex(off);text("=");number(s[off]);}
                     text(" +30=");number(*reinterpret_cast<unsigned *>(s+0x30));text("]");}else text("상태 -");break;
        case 'n':if(v){__try {   // node object: RTTI class name from the vtable's complete-object locator
                     Obj vt=*reinterpret_cast<Obj *>(v);Obj col=*reinterpret_cast<Obj *>(vt-8);
                     const char *name=reinterpret_cast<const char *>(image+*reinterpret_cast<unsigned *>(col+12)+0x10);
                     char buf[96];unsigned n=0;while(n<95 && name[n] && name[n]!=','){buf[n]=name[n];++n;}buf[n]=0;text(buf);
                 } __except(EXCEPTION_EXECUTE_HANDLER){text("node?");}}else text("node -");break;
        case 'x':{Obj p=reinterpret_cast<Obj>(v);unsigned id=army_slot(p);
                     if(id){text("부대");number(id);break;}
                     id=troops_slot(p);if(id){text("군세");number(id);break;}
                     hex(static_cast<unsigned>(v));break;}
        default:hex(static_cast<unsigned>(v));break;
        }
    }
    if(!enter && aid){unsigned char b[kArmyHi-kArmyLo];memcpy(b,army+kArmyLo,sizeof(b));army_context(b,army_owner(army));relays(army);}
    if(troops){troops_context(troops+kTroopsLo);work_list(troops);}
    if(x) {
        if(x->before && x->after)quiet_diff(x->before,x->after);
        if(x->chain_n) {   // return addresses from the game caller outward; outside the image = a mod wrapper
            const uintptr_t base=reinterpret_cast<uintptr_t>(image);text("|사슬");
            for(unsigned k=0;k<x->chain_n;++k){const uintptr_t r=x->chain[k];text(" ");
                if(r>=base && r<image_hi)hex(static_cast<unsigned>(r-base));else text("dll");}
        }
        if(x->path) {
            text("|경로 ");text(x->path==1?"대기(+38)":x->path==2?"재개목록(+30)":"노드표");text(" 목록칸 ");signed_number(x->stack);
            if(x->path==3){text(x->fresh?" 처음":" 바뀜");if(!x->fresh){text(" 이전 ");hex64(x->old_state);}}
        }
        if(x->state)dump_state(x->state);
    }
    text("\n");
    InterlockedIncrement(&rows);
    if(buffer->size()>(1u<<20))flush();
    ReleaseSRWLockExclusive(&lock);
}
// B27D70 seen from an action node. Path 3 (the node's own slot) is kept per (context, node): a row on first sight or when the
// slot holds another state. Paths 1/2 (resume) always give a row and leave the table alone.
static void state_note(unsigned i,const uint64_t *a,uint64_t caller,uint64_t result,int path,int stack) {
    if(!buffer || !state_map || !InterlockedCompareExchange(&installed,0,0) || disk_full)return;
    Extra x{};x.path=path;x.stack=stack;x.state=reinterpret_cast<Obj>(result);
    bool report=path!=3,full=false;
    AcquireSRWLockExclusive(&lock);
    if(path==3) {
        const uint64_t key=a[0]*0x9E3779B97F4A7C15ull^a[1]*0xC2B2AE3D27D4EB4Full;
        unsigned idx=static_cast<unsigned>(key>>32)&(kStateSlots-1),probe=0;
        for(;probe<64;++probe,idx=(idx+1)&(kStateSlots-1)) {
            StateSlot &s=state_map[idx];
            if(!s.ctx){s.ctx=a[0];s.node=a[1];s.state=result;x.fresh=report=true;break;}
            if(s.ctx==a[0] && s.node==a[1]){if(s.state!=result){x.old_state=s.state;s.state=result;report=true;}break;}
        }
        full=probe==64;
        if(full && !InterlockedExchange(&state_full,1)){header("meta",~0u,~0u,-1,"fn_trace",0,0,0,0,0);text("state_map_full,0,0,\n");}
    }
    ReleaseSRWLockExclusive(&lock);
    if(report && !full)emit(i,a,caller,false,result,&x);
}
// ---- replay record runtime (user 2026-11-25 "한 판 데모 기록", development/REPLAY_TRACE_PROPOSAL.md; same switch ai_trace_original=1).
// Two more files next to the trace: replay_<time>.csv (rows below) and replay_<time>.bin (replay_fmt dump stream after a 24-byte
// header "S14RPLY1", version, image TimeDateStamp, image base). Nothing in the game is written; no native call is made.
//   rng     global-state RNG 3FDFF0 3FDBD0 3FDC20 3FDC90, read 3FDBC0, hash 3FDAF0, CRT rand 1029110: one row per outermost call
//           (a nested RNG call is inside its before/after), up to kRowsPerSite rows per (function, return address) per day, then
//           only counted (`site` rows at day end). Hash: the first kHashRows rows and every call with k>1. before/after = state word.
//   rngset  3FDC10 write, 42D5B0 turn reseed, 428A00 restore, 420380/420C90 setters: always.
//   dump    point 1 = baseline (first turn after start/load, full), 2 = CTurnState entry 44C2C0 (once per game day), 3 = day
//           progress 44DEE0 (once after each point 2). Changed 4 KiB chunks only, every chunk on the monthly keyframe.
//           win = 1 between points 2 and 3.
//   day     33EB20 moved G+450: seed words, then `site` counts and one `crc` row per block group.
//   load    33CE60 new-game seed (timer 936370 -> G+45C and S), or 339CF0 save/load serializer when S or G+45C changed:
//           the next dump is a new baseline (a save leaves both unchanged).
//   ev_in / ev   2C4D40 barbarian turn, 92870 BT random node, 1E0EB0 scheme, 2D53F0 army creation; combat = 175950 damage
//           (attacker kind:id, target kind:id, +20/+22/+24 of the damage record before the call; result after).
static SRWLOCK rlock=SRWLOCK_INIT;
static HANDLE rfile=INVALID_HANDLE_VALUE,bfile=INVALID_HANDLE_VALUE;
static std::string *rbuf;
static replay_fmt::Writer *writer;
static unsigned char *scratch_bytes,*world_copy;
constexpr size_t kScratch=4u<<20,kWorldBytes=0x87200,kGameBytes=0x2230,kConstBytes=0x2580,kSettingsBytes=0xF00;
static uint64_t *list_buf;
// Row limits (user 2026-12-02 "녹화기 줄 한도 풀자"): the headless engine compares RNG rows line by line, so the first turns must be
// complete. kHashRows = hash rows (k<=1) per run, about 300 MB of CSV; kRowsPerSite = rows per (function, return address) per day.
// After a limit the calls are only counted (`site` rows), as before.
constexpr unsigned kListCap=65536,kRowsPerSite=200000,kSites=4096,kHashRows=3000000;
static const unsigned char *rng_state;
static thread_local bool rbusy;
static thread_local unsigned rng_depth,gen_depth,seed_depth,iso_depth;
static volatile LONG srand_calls;
static uint32_t ui_rng=0x2F6E2B1u;   // local372: own generator for the screen-only rolls (speech line, message text variant)
// ai_trace_seed (local371, user 2026-12-02): 0 = off, 1 = built-in seed, any other number = that seed. With a seed the new-game
// timer word (33CE60 -> G+45C and the RNG state), every CRT srand and the leftover stack word the new-officer stat roll passes to the
// hash RNG (inside 335C20) are fixed numbers, so the same game can be run again. The roll distributions stay the original ones.
static unsigned fixed_seed(){const unsigned v=mod_features.ai_trace_seed_value;return v==1?0x14140001u:v;}
static bool baseline,progress_armed,window;
static uint32_t key_month=~0u,turn_day=~0u;
static volatile LONG hash_rows,site_overflow;
static unsigned long long rseq;
struct SiteSlot {volatile LONG64 key;volatile LONG count;};
static SiteSlot site_table[kSites];
static bool safe_copy(void *dst,const void *src,size_t n){__try{memcpy(dst,src,n);return true;}__except(EXCEPTION_EXECUTE_HANDLER){return false;}}
static bool game_clock(uint32_t *day,uint32_t *tick,uint32_t *date) {
    __try {
        Obj w=world();Obj g=w?pointer(w,0x871E8):nullptr;if(!g)return false;
        *day=*reinterpret_cast<uint32_t *>(g+0x450);*tick=g[0x38];
        *date=*reinterpret_cast<uint16_t *>(g+0x34)*10000u+g[0x36]*100u+g[0x37];return true;
    } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static uint32_t rng_word(){uint32_t v=0;if(rng_state)safe_copy(&v,rng_state,4);return v;}
static uint32_t seed_word(){Obj w=world();Obj g=w?pointer(w,0x871E8):nullptr;uint32_t v=0;if(g)safe_copy(&v,g+0x45C,4);return v;}
// off = the word the decompiles test (`**(world+off)` is the list number), i.e. GameList::handle; the list object starts 8 earlier
// (21A350 receives world+0xF8 for the world+0x100 list).
static unsigned list_items(unsigned off,uint64_t *out,unsigned cap) {
    __try {
        Obj w=world();if(!w)return 0;
        unsigned n=0;for(Link *k=list_first(*reinterpret_cast<GameList *>(w+off-8));k && n<cap;k=k->next)out[n++]=reinterpret_cast<uint64_t>(k->value);
        return n;
    } __except(EXCEPTION_EXECUTE_HANDLER){return 0;}
}
static bool combat_view(uint64_t p2,uint64_t p3,unsigned *v) {   // 175950(_, pair, damage): attacker *pair (+4 kind, +0 id), target pair+C kind / +8 id
    __try {
        Obj pair=reinterpret_cast<Obj>(p2),dmg=reinterpret_cast<Obj>(p3);if(!pair || !dmg)return false;
        Obj att=*reinterpret_cast<Obj *>(pair);
        v[0]=att?*reinterpret_cast<unsigned *>(att+4):0;v[1]=att?*reinterpret_cast<unsigned short *>(att):0;
        v[2]=*reinterpret_cast<unsigned *>(pair+0xC);v[3]=*reinterpret_cast<unsigned short *>(pair+8);
        v[4]=*reinterpret_cast<unsigned short *>(dmg+0x20);v[5]=*reinterpret_cast<unsigned short *>(dmg+0x22);v[6]=*reinterpret_cast<unsigned *>(dmg+0x24);
        return true;
    } __except(EXCEPTION_EXECUTE_HANDLER){return false;}
}
static unsigned site_count(unsigned i,uint64_t site) {   // calls of target i from this return address today (lock-free)
    const LONG64 key=static_cast<LONG64>((static_cast<uint64_t>(i+1)<<32)|(site&0xFFFFFFFFull));
    unsigned h=static_cast<unsigned>((static_cast<uint64_t>(key)*0x9E3779B97F4A7C15ull)>>40)&(kSites-1);
    for(unsigned probe=0;probe<64;++probe,h=(h+1)&(kSites-1)) {
        SiteSlot &s=site_table[h];const LONG64 k=s.key;
        if(k==key)return static_cast<unsigned>(InterlockedIncrement(&s.count));
        if(!k){const LONG64 prev=InterlockedCompareExchange64(&s.key,key,0);if(!prev || prev==key)return static_cast<unsigned>(InterlockedIncrement(&s.count));}
    }
    InterlockedIncrement(&site_overflow);return 1;
}
static void rtext(const char *s){rbuf->append(s);}
static void rnum(unsigned long long v){char b[24];int n=0;do{b[n++]=static_cast<char>('0'+v%10);v/=10;}while(v);while(n)rbuf->push_back(b[--n]);}
static void rint(long long v){if(v<0){rbuf->push_back('-');rnum(static_cast<unsigned long long>(-v));}else rnum(static_cast<unsigned long long>(v));}
static void rhex(unsigned long long v){char b[20];int n=0;do{b[n++]="0123456789ABCDEF"[v&15];v>>=4;}while(v);rtext("0x");while(n)rbuf->push_back(b[--n]);}
static bool replay_stopped;
static bool low_disk() {   // same 5 GiB guard as the trace; the replay csv gets its own last row when it trips
    if(!disk_full) {
        ULARGE_INTEGER free_bytes{};
        if(GetDiskFreeSpaceExW(output_path,&free_bytes,nullptr,nullptr) && free_bytes.QuadPart<kMinFree)disk_full=true;
    }
    if(disk_full && !replay_stopped && rfile!=INVALID_HANDLE_VALUE) {
        replay_stopped=true;const char stop[]="0,0,0,0,meta,disk_low_stop,0x0,,,,,0x0,0x0,0x0,0,\n";
        DWORD done=0;WriteFile(rfile,stop,sizeof(stop)-1,&done,nullptr);
    }
    return disk_full;
}
static void rflush() {   // under rlock
    if(rbuf->empty())return;
    if(rfile!=INVALID_HANDLE_VALUE && !low_disk()){DWORD done=0;WriteFile(rfile,rbuf->data(),static_cast<DWORD>(rbuf->size()),&done,nullptr);}
    rbuf->clear();
}
// Row prefix seq,day,tick,thread,kind,name,site (under rlock; day/tick were read before taking it).
static void rhead(uint32_t day,uint32_t tick,const char *kind,const char *name,uint64_t site) {
    rnum(++rseq);rtext(",");rnum(day);rtext(",");rnum(tick);rtext(",");rnum(GetCurrentThreadId());rtext(",");
    rtext(kind);rtext(",");rtext(name);rtext(",");rhex(site);rtext(",");
}
static void rargs(const Target &t,const uint64_t *a) {   // a0..a3: i = signed int, the rest hex, missing = empty
    const size_t n=strlen(t.args);
    for(unsigned k=0;k<4;++k) {
        const char c=k<n?t.args[k]:0;
        if(c=='i')rint(static_cast<int>(a[k]));else if(c)rhex(a[k]);
        rtext(",");
    }
}
static void rtail(uint64_t result,bool signed_result,uint64_t before,uint64_t after,const char *extra) {
    if(signed_result)rint(static_cast<int>(result));else rhex(result);
    rtext(",");rhex(before);rtext(",");rhex(after);rtext(",");rtext(window?"1":"0");rtext(",");rtext(extra?extra:"");rtext("\n");
    if(rbuf->size()>(1u<<20))rflush();
}
static void call_row(unsigned i,const char *kind,uint64_t site,const uint64_t *a,uint64_t result,bool signed_result,uint64_t before,uint64_t after,const char *extra) {
    if(!rbuf || rbusy)return;
    uint32_t day=0,tick=0,date=0;game_clock(&day,&tick,&date);
    AcquireSRWLockExclusive(&rlock);rbusy=true;
    rhead(day,tick,kind,targets[i].name,site);rargs(targets[i],a);rtail(result,signed_result,before,after,extra);
    rbusy=false;ReleaseSRWLockExclusive(&rlock);
}
static void info_row(const char *kind,const char *name,unsigned long long a0,unsigned long long a1,const char *extra) {
    if(!rbuf || rbusy)return;
    uint32_t day=0,tick=0,date=0;game_clock(&day,&tick,&date);
    AcquireSRWLockExclusive(&rlock);rbusy=true;
    rhead(day,tick,kind,name,0);rnum(a0);rtext(",");rnum(a1);rtext(",,,");
    rtail(date,false,0,0,extra);rflush();
    rbusy=false;ReleaseSRWLockExclusive(&rlock);
}
// Record tables (world+offset pointer arrays, San14Sim/dump/dump.cpp + troops) and the definition tables (keyframes only).
// A table whose objects sit back to back is one block "name:first:stride"; otherwise one block per object "name:id:obj" with a
// stable slot (kSlotTables + table base + id). Troops stride is measured (declared 0x100 is only the per-object fallback).
struct DumpTable {const char *name;unsigned offset,count,stride;bool definition;};
static const DumpTable dump_tables[]={
    {"person_id",0x158,6001,496,false},{"city",0xDD38,52,360,false},{"gate",0xDED8,11,96,false},{"force",0xDF30,52,616,false},
    {"district",0xE0D0,52,48,false},{"hex",0xE270,48400,32,false},{"area",0x6CAF0,501,152,false},{"building",0x6DA98,3063,32,false},
    {"person_slot",0x73A50,1851,496,false},{"army",0x7E838,501,512,false},{"troops",0x7F8D8,501,0x100,false},
    {"terrain_def",0x73860,31,0x80,true},{"facility_def",0x73958,31,0x80,true},{"formation_def",0x77428,21,0x100,true},
    {"trait_def",0x7DD18,356,0xE8,true},{"policy_effect",0x80880,101,0x100,true},
    {"new_officer",0x861A0,520,496,false}};   // local341: the 520 monthly new-officer candidates (3359B0 resets, 335C20 fills)
constexpr unsigned kDumpTables=sizeof(dump_tables)/sizeof(dump_tables[0]),kSlotTables=8;
// armies 60, leaving armies 70 (234DE0), bases 80, cities 90, gates A0, B0, forces C0, corps D0, facilities E0, persons 100,
// bonds 110, army pairs 140 (234DE0); item order is what the turn handlers walk.
static const unsigned dump_lists[]={0x60,0x70,0x80,0x90,0xA0,0xB0,0xC0,0xD0,0xE0,0x100,0x110,0x140};
constexpr unsigned kDumpLists=sizeof(dump_lists)/sizeof(dump_lists[0]);
// Visits every block: f(slot, name, address, bytes, size, group) with the bytes already copied (SEH) into scratch.
template<class F> static void visit_blocks(bool definitions,F &&f) {
    Obj w=world();Obj g=w?pointer(w,0x871E8):nullptr;
    if(!w || !g || !safe_copy(world_copy,w,kWorldBytes))return;
    f(1u,"world",reinterpret_cast<uint64_t>(w),world_copy,static_cast<uint32_t>(kWorldBytes),0u);
    if(safe_copy(scratch_bytes,g,kGameBytes))f(2u,"game",reinterpret_cast<uint64_t>(g),scratch_bytes,static_cast<uint32_t>(kGameBytes),1u);
    if(rng_state && safe_copy(scratch_bytes,rng_state,kConstBytes))f(3u,"constants",reinterpret_cast<uint64_t>(rng_state),scratch_bytes,static_cast<uint32_t>(kConstBytes),2u);
    if(const unsigned rs=GA(GA_1A49C90))if(safe_copy(scratch_bytes,image+rs,kSettingsBytes))f(4u,"settings",reinterpret_cast<uint64_t>(image+rs),scratch_bytes,static_cast<uint32_t>(kSettingsBytes),3u);
    unsigned slot_base=kSlotTables;char name[64];
    for(unsigned ti=0;ti<kDumpTables;++ti) {
        const DumpTable &t=dump_tables[ti];const unsigned base=slot_base;slot_base+=t.count;
        if(t.definition && !definitions)continue;
        const uint64_t *ptr=reinterpret_cast<const uint64_t *>(world_copy+t.offset);
        unsigned first=~0u,last=0;for(unsigned i=0;i<t.count;++i)if(ptr[i]){if(first==~0u)first=i;last=i;}
        if(first==~0u)continue;
        auto contiguous=[&](uint64_t stride){for(unsigned i=first;i<=last;++i)if(ptr[i] && ptr[i]!=ptr[first]+(i-first)*stride)return false;return true;};
        uint64_t stride=t.stride;
        if(!contiguous(stride)) {
            stride=0;for(unsigned i=first+1;i<=last;++i)if(ptr[i]){if(ptr[i]>ptr[first] && (ptr[i]-ptr[first])%(i-first)==0)stride=(ptr[i]-ptr[first])/(i-first);break;}
            if(stride<16 || stride>0x1000 || !contiguous(stride))stride=0;
        }
        const uint64_t whole=stride*(last-first+1);
        if(stride && whole<=kScratch) {
            sprintf_s(name,"%s:%u:%u",t.name,first,static_cast<unsigned>(stride));
            if(safe_copy(scratch_bytes,reinterpret_cast<const void *>(ptr[first]),static_cast<size_t>(whole)))
                f(base,name,ptr[first],scratch_bytes,static_cast<uint32_t>(whole),4u+ti);
            continue;
        }
        for(unsigned i=first;i<=last;++i) {
            if(!ptr[i])continue;
            sprintf_s(name,"%s:%u:obj",t.name,i);
            if(safe_copy(scratch_bytes,reinterpret_cast<const void *>(ptr[i]),t.stride))f(base+i,name,ptr[i],scratch_bytes,t.stride,4u+ti);
        }
    }
}
static void bwrite(const std::string &s) {   // under rlock
    if(bfile==INVALID_HANDLE_VALUE || s.empty() || low_disk())return;
    DWORD done=0;WriteFile(bfile,s.data(),static_cast<DWORD>(s.size()),&done,nullptr);
}
static void dump_point(unsigned point) {
    if(!writer || rbusy)return;
    uint32_t day=0,tick=0,date=0;if(!game_clock(&day,&tick,&date))return;
    if(!baseline)point=1;
    const bool keyframe=!baseline || day/30!=key_month;
    unsigned counts[kDumpLists],used=0;
    for(unsigned k=0;k<kDumpLists;++k){counts[k]=list_items(dump_lists[k],list_buf+used,kListCap-used);used+=counts[k];}
    AcquireSRWLockExclusive(&rlock);rbusy=true;
    writer->out.clear();writer->begin(point,day,keyframe);
    unsigned blocks=0;
    visit_blocks(keyframe,[&](uint32_t slot,const char *name,uint64_t address,const unsigned char *bytes,uint32_t size,unsigned){writer->block(slot,name,address,bytes,size);++blocks;});
    used=0;for(unsigned k=0;k<kDumpLists;++k){writer->list(dump_lists[k],list_buf+used,counts[k]);used+=counts[k];}
    writer->end();bwrite(writer->out);
    rhead(day,tick,"dump",point==1?"baseline":point==2?"turn_state":"day_progress",0);
    rnum(point);rtext(",");rnum(keyframe?1:0);rtext(",");rnum(writer->chunks);rtext(",");rnum(writer->out.size());rtext(",");
    char extra[192];int at=sprintf_s(extra,"blocks %u rng %08X lists",blocks,rng_word());
    for(unsigned k=0;k<kDumpLists && at>0 && at<170;++k)at+=sprintf_s(extra+at,sizeof(extra)-at," %X:%u",dump_lists[k],counts[k]);
    rtail(date,false,0,0,extra);
    writer->out.clear();if(writer->out.capacity()>(64u<<20))writer->out.shrink_to_fit();
    if(!baseline) {   // run row: image base, G+454 turns, G+45C seed, G+3A spectator/turn words
        Obj w=world();Obj g=w?pointer(w,0x871E8):nullptr;unsigned char g3a[4]={};uint32_t s[4]={};
        if(g){safe_copy(g3a,g+0x3A,4);safe_copy(s,g+0x450,16);}
        rhead(day,tick,"run","baseline",0);rhex(reinterpret_cast<uintptr_t>(image));rtext(",");rnum(s[0]);rtext(",");rnum(s[1]);rtext(",");rnum(s[3]);rtext(",");
        sprintf_s(extra,"g3a %02X%02X%02X%02X",g3a[0],g3a[1],g3a[2],g3a[3]);rtail(date,false,0,0,extra);
        baseline=true;
    }
    rflush();
    key_month=day/30;
    rbusy=false;ReleaseSRWLockExclusive(&rlock);
}
// Full-memory snapshot, once per process, right after the first turn-start dump (kTurn, day changed) of a trace run:
// snap_<time>_d<day>.bin next to the replay files (older snap_*.bin deleted first). 48-byte header "S14SNAP1",
// u32 version, u32 EXE stamp, u64 image base, u32 day, u32 thread id, u64 TEB, 8 zero bytes; then replay-style
// records (u64 address, u32 length <= 1 MiB, bytes) for every committed
// readable private region and the game EXE image. No dbghelp (MiniDumpWriteDump suspends threads in-process);
// pages that fail to copy are skipped. snap_<time>_d<day>.csv lists every region (taken or not). ai_trace_snapshot
// value: 1 ok, 2 write failed, 0 disk low (n2 = MiB needed), 3 path error, 4 CreateFile failed (n2 = GetLastError).
// Input for the offline emulator check in San14Library/tools/materials/emu.
static bool snap_taken;
static unsigned char snap_buf[1u<<20];
static void full_snapshot(uint32_t day) {
    if(snap_taken || !writer || rbusy)return;
    snap_taken=true;
    wchar_t dir[MAX_PATH];wcscpy_s(dir,output_path);wchar_t *slash=wcsrchr(dir,L'\\');
    if(!slash){log_event("ai_trace_snapshot",3,static_cast<int>(day),0);return;}
    *slash=0;
    wchar_t path[MAX_PATH];
    if(swprintf_s(path,L"%s\\snap_*",dir)<0){log_event("ai_trace_snapshot",3,static_cast<int>(day),1);return;}
    WIN32_FIND_DATAW fd;HANDLE fh=FindFirstFileW(path,&fd);
    if(fh!=INVALID_HANDLE_VALUE) {
        do{wchar_t old[MAX_PATH];if(swprintf_s(old,L"%s\\%s",dir,fd.cFileName)>0)DeleteFileW(old);}while(FindNextFileW(fh,&fd));
        FindClose(fh);
    }
    const ULONGLONG t0=GetTickCount64();
    const uintptr_t img=reinterpret_cast<uintptr_t>(image);
    auto wanted=[img](const MEMORY_BASIC_INFORMATION &m) {
        if(m.State!=MEM_COMMIT || !m.Protect || (m.Protect&(PAGE_GUARD|PAGE_NOACCESS|PAGE_NOCACHE|PAGE_WRITECOMBINE)))return false;   // no GPU-mapped memory
        return m.Type==MEM_PRIVATE || (m.Type==MEM_IMAGE && reinterpret_cast<uintptr_t>(m.AllocationBase)==img);
    };
    auto walk_all=[&](auto &&visit) {
        for(uintptr_t p=0x10000;;) {
            MEMORY_BASIC_INFORMATION m;if(!VirtualQuery(reinterpret_cast<const void *>(p),&m,sizeof m))break;
            visit(m);
            const uintptr_t next=reinterpret_cast<uintptr_t>(m.BaseAddress)+m.RegionSize;if(next<=p)break;p=next;
        }
    };
    auto walk=[&](auto &&visit){walk_all([&](const MEMORY_BASIC_INFORMATION &m){if(wanted(m))visit(m);});};
    unsigned long long total=0;unsigned regions=0;
    walk([&](const MEMORY_BASIC_INFORMATION &m){total+=m.RegionSize;++regions;});
    ULARGE_INTEGER free_bytes{};
    if(!GetDiskFreeSpaceExW(dir,&free_bytes,nullptr,nullptr) || free_bytes.QuadPart<total+kMinFree) {
        log_event("ai_trace_snapshot",0,static_cast<int>(day),static_cast<int>(total>>20));return;
    }
    SYSTEMTIME st;GetLocalTime(&st);
    if(swprintf_s(path,L"%s\\snap_%04u%02u%02u_%02u%02u%02u_d%u.bin",dir,st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond,day)<0) {
        log_event("ai_trace_snapshot",3,static_cast<int>(day),2);return;
    }
    HANDLE h=CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL|FILE_FLAG_SEQUENTIAL_SCAN,nullptr);
    if(h==INVALID_HANDLE_VALUE){log_event("ai_trace_snapshot",4,static_cast<int>(day),static_cast<int>(GetLastError()));return;}
    const auto *dos=reinterpret_cast<const IMAGE_DOS_HEADER *>(image);
    const uint32_t stamp=reinterpret_cast<const IMAGE_NT_HEADERS *>(image+dos->e_lfanew)->FileHeader.TimeDateStamp,version=1;
    unsigned char head[48]={};const uint64_t base=img,teb=reinterpret_cast<uintptr_t>(NtCurrentTeb());const uint32_t thread=GetCurrentThreadId();
    memcpy(head,"S14SNAP1",8);memcpy(head+8,&version,4);memcpy(head+12,&stamp,4);memcpy(head+16,&base,8);memcpy(head+24,&day,4);
    memcpy(head+28,&thread,4);memcpy(head+32,&teb,8);   // game thread TEB = GS base, for TLS reads in the emulator
    DWORD done=0;bool ok=WriteFile(h,head,sizeof(head),&done,nullptr)!=0;
    unsigned long long snap_bytes=0;unsigned skipped=0;
    walk([&](const MEMORY_BASIC_INFORMATION &m) {
        const uintptr_t start=reinterpret_cast<uintptr_t>(m.BaseAddress);
        for(size_t off=0;ok && off<m.RegionSize;off+=sizeof(snap_buf)) {
            const uint32_t n=static_cast<uint32_t>(m.RegionSize-off<sizeof(snap_buf)?m.RegionSize-off:sizeof(snap_buf));
            if(!safe_copy(snap_buf,reinterpret_cast<const void *>(start+off),n)){++skipped;continue;}
            unsigned char rec[12];const uint64_t at=start+off;memcpy(rec,&at,8);memcpy(rec+8,&n,4);
            ok=WriteFile(h,rec,sizeof(rec),&done,nullptr) && WriteFile(h,snap_buf,n,&done,nullptr);
            snap_bytes+=n;
        }
    });
    CloseHandle(h);
    // every region of the address space, taken or not, for classifying a later emulator fault address offline
    wcscpy_s(path+wcslen(path)-3,4,L"csv");
    h=CreateFileW(path,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h!=INVALID_HANDLE_VALUE) {
        std::string table="base,size,state,protect,type,alloc_base,taken\n";char row[128];
        walk_all([&](const MEMORY_BASIC_INFORMATION &m) {
            sprintf_s(row,"%llX,%llX,%lX,%lX,%lX,%llX,%d\n",static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(m.BaseAddress)),
                static_cast<unsigned long long>(m.RegionSize),m.State,m.Protect,m.Type,
                static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(m.AllocationBase)),wanted(m)?1:0);
            table+=row;
        });
        WriteFile(h,table.data(),static_cast<DWORD>(table.size()),&done,nullptr);CloseHandle(h);
    }
    const unsigned ms=static_cast<unsigned>(GetTickCount64()-t0);
    log_event("ai_trace_snapshot",ok?1:2,static_cast<int>(day),static_cast<int>(snap_bytes>>20));
    char extra[128];   // a0 = regions, a1 = MiB written; extra = file, ms, chunks skipped, status
    sprintf_s(extra,"snap_%04u%02u%02u_%02u%02u%02u_d%u.bin ms=%u skipped=%u %s",st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond,day,ms,skipped,ok?"ok":"write_failed");
    info_row("snapshot","full",regions,snap_bytes>>20,extra);
}
static void day_end(uint32_t old_day) {
    if(!writer || rbusy)return;
    uint32_t day=0,tick=0,date=0;if(!game_clock(&day,&tick,&date))return;
    Obj w=world();Obj g=w?pointer(w,0x871E8):nullptr;uint32_t s[4]={};if(g)safe_copy(s,g+0x450,16);   // +450 days +454 turns +458 months +45C seed
    AcquireSRWLockExclusive(&rlock);rbusy=true;
    rhead(day,tick,"day","seed",0);rnum(old_day);rtext(",");rnum(s[0]);rtext(",");rnum(s[1]);rtext(",");rnum(s[3]);rtext(",");
    char extra[96];sprintf_s(extra,"rng %08X months %u hash_rows %ld overflow %ld",rng_word(),s[2],hash_rows,site_overflow);rtail(date,false,0,0,extra);
    for(unsigned h=0;h<kSites;++h) {
        SiteSlot &slot=site_table[h];if(!slot.key)continue;
        const LONG n=InterlockedExchange(&slot.count,0);if(!n)continue;
        const unsigned i=static_cast<unsigned>(static_cast<uint64_t>(slot.key)>>32)-1;
        rhead(day,tick,"site",i<kTargets?targets[i].name:"?",static_cast<uint64_t>(slot.key)&0xFFFFFFFFull);
        rnum(static_cast<unsigned long long>(n));rtext(",");rnum(static_cast<unsigned long long>(n>static_cast<LONG>(kRowsPerSite)?static_cast<LONG>(kRowsPerSite):n));
        rtext(",,,");rtail(date,false,0,0,nullptr);
    }
    uint32_t crc[4+kDumpTables]={};unsigned seen[4+kDumpTables]={};
    visit_blocks(false,[&](uint32_t,const char *,uint64_t,const unsigned char *bytes,uint32_t size,unsigned group){crc[group]=replay_fmt::crc32(bytes,size,crc[group]);++seen[group];});
    static const char *const groups[4]={"world","game","constants","settings"};
    for(unsigned k=0;k<4+kDumpTables;++k) {
        if(!seen[k])continue;
        rhead(day,tick,"crc",k<4?groups[k]:dump_tables[k-4].name,0);rhex(crc[k]);rtext(",");rnum(seen[k]);rtext(",,,");rtail(date,false,0,0,nullptr);
    }
    rflush();
    rbusy=false;ReleaseSRWLockExclusive(&rlock);
}
// ---- first-run capture (local343, user 2026-11-27 "INT3 승인", "원작만 조사하는데 미포착함수가 있으면 안돼지";
// [diagnostics] ai_trace_capture=1 with ai_trace_original=1). At the first turn start (kTurn) every original function gets
// a one-shot INT3 (ai_capture.h: .pdata primary entries + the leaves in arm() below; chained entries never, local345); at every turn start a
// copy-on-write clone of the address space is taken (right after dump point 2) and kept only when some INT3 fired after
// it: the writer thread starts on it at the first such hit. So every function's first run lies inside a stored turn that
// the lift (San14Library recon) can replay whole. A clone with no first run is freed at the next turn start. At most two
// clones wait for the writer; the turn start waits rather than skips (wait_ms). A failed clone (commit limit with a second
// clone alive) is taken once more after the writer has finished every clone (caps.csv err = the first error). Folder
// cap_<time> beside the trace:
//   store.bin, cap_<id>_d<day>.idx / .csv   ai_capture.h
//   capture.txt   key=value: EXE stamp, image base, site counts, armed, trace mode, [ccz] bands, setting 148 words
//   sites.csv     every INT3 site: rva,kind (0 .pdata, 2 extra leaf; 1 chained .pdata only in local343/344 runs)
//   hits.csv      one row per first run: rva,kind,day,cap,tid,caller,flags (1 turn window, 2 computer decision, 4 turn
//                 thread, 8 no caller: a return address outside the EXE)
//   caps.csv      one row per clone: id,day,status,clone_ms,wait_ms,write_ms,pages,zero,new,reused,unreadable,runs,store_mib,
//                 hits_total,err (status written / no_new_run / clone_failed / disk_low / store_error / no_memory / idx_error)
// cap 0 in hits.csv = no clone was open (between a load and the next turn start, while a clone was taken, or after a
// failed clone). tools/capture_ledger.py joins the files: seen / not seen / seen without a stored turn.
namespace cap {
struct Open {ai_capture::Clone c;ai_capture::CapHeader head{};LONG hits_at=0;unsigned clone_ms=0,wait_ms=0;unsigned long retry_err=0;int state=0;bool force=false;};   // state 0 open, 1 queued, 2 writing, 3 written while still cur
static bool tried,failed;
static ai_capture::Store *store;
static HANDLE thread,wake,hits_file=INVALID_HANDLE_VALUE,caps_file=INVALID_HANDLE_VALUE;
static SRWLOCK lock=SRWLOCK_INIT,flock=SRWLOCK_INIT;
static Open *cur;
static std::vector<Open *> *queue;
static unsigned writing;
static uint32_t next_id=1;
static DWORD turn_tid;
static LONG drained;
static std::vector<uint32_t> *patched;   // entry RVAs of the trace's own 5-byte JMPs (fn targets, entry hooks)
static uint8_t scope() {   // inside the INT3 handler, on the faulting thread
    uint8_t f=0;
    if(turn::window)f|=ai_capture::kScopeWindow;
    if(turn::in_ai)f|=ai_capture::kScopeAi;
    if(GetCurrentThreadId()==turn_tid)f|=ai_capture::kScopeTurnThread;
    return f;
}
static bool filter(uint32_t rva) {   // not strictly inside one of the trace's entry patches
    auto it=std::lower_bound(patched->begin(),patched->end(),rva);
    if(it==patched->begin())return true;
    const uint32_t e=*(it-1);
    return !(e<rva && rva<e+5);
}
static void put(HANDLE h,const char *s,size_t n) {
    if(h==INVALID_HANDLE_VALUE || !n)return;
    AcquireSRWLockExclusive(&flock);DWORD done=0;WriteFile(h,s,static_cast<DWORD>(n),&done,nullptr);ReleaseSRWLockExclusive(&flock);
}
static void cap_row(uint32_t id,uint32_t day,const char *status,unsigned clone_ms,unsigned wait_ms,const ai_capture::Stats &st,unsigned long err) {
    char row[256];
    const int n=sprintf_s(row,"%u,%u,%s,%u,%u,%u,%u,%u,%u,%u,%u,%u,%llu,%ld,%lu\n",id,day,status,clone_ms,wait_ms,st.ms,st.pages,st.zero_pages,
        st.new_pages,st.reused,st.unreadable,st.runs,store?(static_cast<unsigned long long>(store->pages)<<12)>>20:0ull,
        static_cast<long>(ai_capture::g_sites.hits),err);
    if(n>0)put(caps_file,row,static_cast<size_t>(n));
}
static SRWLOCK dlock=SRWLOCK_INIT;
static void drain_hits() {   // writer thread (every 250 ms) and day end (game thread: a writer busy with a big capture still leaves the rows on disk)
    const ai_capture::Sites &s=ai_capture::g_sites;
    std::string out;char row[96];
    AcquireSRWLockExclusive(&dlock);
    for(;drained<s.hits;++drained) {
        const LONG v=s.order[drained];if(!v)break;   // slot claimed, record not published yet
        const uint32_t i=static_cast<uint32_t>(v)-1;const ai_capture::Hit &h=s.hit[i];
        const int n=sprintf_s(row,"%X,%u,%u,%u,%u,%X,%u\n",s.rva[i],s.kind[i],h.day,h.cap,h.tid,h.caller,h.flags);
        if(n>0)out.append(row,static_cast<size_t>(n));
    }
    put(hits_file,out.data(),out.size());
    ReleaseSRWLockExclusive(&dlock);
}
static DWORD WINAPI writer_main(void *) {
    for(;;) {
        WaitForSingleObject(wake,250);
        drain_hits();
        Open *o=nullptr;
        AcquireSRWLockExclusive(&lock);
        if(!queue->empty()){o=queue->front();queue->erase(queue->begin());}
        else if(cur && cur->state==0 && (cur->force || ai_capture::g_sites.hits!=cur->hits_at))o=cur;   // a first run in the open turn: start now
        if(o){o->state=2;++writing;}
        ReleaseSRWLockExclusive(&lock);
        if(!o)continue;
        ai_capture::Stats st{};
        const int status=store->write(o->c.va,o->head,reinterpret_cast<uintptr_t>(image),&ai_capture::g_sites,st);
        ai_capture::free_clone(o->c);
        cap_row(o->head.cap,o->head.day,ai_capture::status_name(status),o->clone_ms,o->wait_ms,st,o->retry_err);
        log_event("ai_trace_capture",status,static_cast<int>(o->head.day),static_cast<int>(st.new_pages>>8));   // n2 = MiB stored
        AcquireSRWLockExclusive(&lock);
        --writing;
        if(o==cur)o->state=3;else delete o;   // still the open turn: the next turn start deletes it
        ReleaseSRWLockExclusive(&lock);
    }
}
static HANDLE create(const wchar_t *dir,const wchar_t *name,const char *head) {
    wchar_t p[MAX_PATH];if(swprintf_s(p,L"%s\\%s",dir,name)<0)return INVALID_HANDLE_VALUE;
    HANDLE h=CreateFileW(p,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(h!=INVALID_HANDLE_VALUE && head){DWORD done=0;WriteFile(h,head,static_cast<DWORD>(strlen(head)),&done,nullptr);}
    return h;
}
static bool arm() {   // first turn start, game thread; one attempt
    tried=true;failed=true;
    wchar_t dir[MAX_PATH];wcscpy_s(dir,output_path);wchar_t *slash=wcsrchr(dir,L'\\');
    if(!slash){log_event("ai_trace_capture_fail",1,0,0);return false;}
    SYSTEMTIME t;GetLocalTime(&t);
    if(swprintf_s(slash,MAX_PATH-static_cast<size_t>(slash-dir),L"\\cap_%04u%02u%02u_%02u%02u%02u",t.wYear,t.wMonth,t.wDay,t.wHour,t.wMinute,t.wSecond)<0){log_event("ai_trace_capture_fail",2,0,0);return false;}
    store=new ai_capture::Store();
    if(!store->open(dir)){log_event("ai_trace_capture_fail",3,0,0);return false;}
    store->min_free=kMinFree;
    patched=new std::vector<uint32_t>();
    for(unsigned i=0;i<kTargets;++i)if(hooked[i])patched->push_back(targets[i].rva);
    if(turn::rvas)for(unsigned k=0;k<turn::count;++k)if(turn::rvas[k])patched->push_back(turn::rvas[k]);
    std::sort(patched->begin(),patched->end());
    // leaves without .pdata in the computer-decision closure (San14Library cycle list; each one a direct call target in the
    // Ghidra cache); 8 more are left out (bytes not decodable in the plain EXE); their callers carry INT3s. An extra has no
    // .pdata proof of an instruction start, so one that is not 16-aligned (as every function of this EXE) is dropped.
    uint32_t extras[]={GA(GA_A33E0),GA(GA_BB500),GA(GA_BFF60),GA(GA_2327F0),GA(GA_4421F0),GA(GA_4541E0),GA(GA_2443C0),GA(GA_382E50),GA(GA_3F5AB0),
                       GA(GA_3FB900),GA(GA_3FDC90),GA(GA_189D90),GA(GA_18D200),GA(GA_37C990),GA(GA_1007330),GA(GA_1EF080),GA(GA_12F4B30)};
    unsigned unaligned=0;for(uint32_t &x:extras)if(x&0xF){x=0;++unaligned;}   // 0 = left out by build()
    if(!ai_capture::build(reinterpret_cast<uintptr_t>(image),extras,sizeof(extras)/sizeof(extras[0]),&filter)){log_event("ai_trace_capture_fail",4,0,0);return false;}
    const ai_capture::Sites &s=ai_capture::g_sites;
    {
        std::string site_rows="rva,kind\n";site_rows.reserve(s.n*10u);char row[32];
        for(uint32_t i=0;i<s.n;++i){const int n=sprintf_s(row,"%X,%u\n",s.rva[i],s.kind[i]);if(n>0)site_rows.append(row,static_cast<size_t>(n));}
        HANDLE h=create(dir,L"sites.csv",nullptr);put(h,site_rows.data(),site_rows.size());if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);
    }
    hits_file=create(dir,L"hits.csv","rva,kind,day,cap,tid,caller,flags\n");
    caps_file=create(dir,L"caps.csv","id,day,status,clone_ms,wait_ms,write_ms,pages,zero,new,reused,unreadable,runs,store_mib,hits_total,err\n");
    ai_capture::g_scope=&scope;turn_tid=GetCurrentThreadId();
    queue=new std::vector<Open *>();
    wake=CreateEventW(nullptr,FALSE,FALSE,nullptr);
    thread=wake?CreateThread(nullptr,0,&writer_main,nullptr,0,nullptr):nullptr;
    if(!thread){log_event("ai_trace_capture_fail",5,0,0);return false;}
    SetThreadPriority(thread,THREAD_PRIORITY_BELOW_NORMAL);
    uint32_t c148[3]={};   // setting 148 (San14Library ai/conditions.md): singleton 3EC1A0 +E58 selects +404 or +10C
    if(const unsigned r=GA(GA_3EC1A0))if(Obj g=::fn<Obj(__fastcall *)()>(r)()){safe_copy(&c148[0],g+0xE58,4);safe_copy(&c148[1],g+0x404,4);safe_copy(&c148[2],g+0x10C,4);}
    const unsigned armed=ai_capture::arm();
    const auto *nt=reinterpret_cast<const IMAGE_NT_HEADERS *>(image+reinterpret_cast<const IMAGE_DOS_HEADER *>(image)->e_lfanew);
    char meta[640];
    const int mn=sprintf_s(meta,"exe_stamp=%08lX\nimage_base=%llX\nsites=%u\npdata=%u\nskipped_chained=%u\nextra=%u\nskipped_cc=%u\nskipped_section=%u\nskipped_patch=%u\n"
        "armed=%u\ntrace_mode=%d\nccz_bands=%d\nsetting148_e58=%u\nsetting148_404=%u\nsetting148_10c=%u\nturn_thread=%lu\nextra_unaligned=%u\n",
        nt->FileHeader.TimeDateStamp,static_cast<unsigned long long>(reinterpret_cast<uintptr_t>(image)),s.n,s.primary,s.skipped_chained,s.extra,
        s.skipped_cc,s.skipped_section,s.skipped_filter,armed,trace_mode,mod_features.ccz_bands?1:0,c148[0],c148[1],c148[2],turn_tid,unaligned);
    {HANDLE h=create(dir,L"capture.txt",nullptr);if(mn>0)put(h,meta,static_cast<size_t>(mn));if(h!=INVALID_HANDLE_VALUE)CloseHandle(h);}
    char extra[112];sprintf_s(extra,"pdata %u skipped_chained %u extra %u bands %d s148 %u/%u/%u",s.primary,s.skipped_chained,s.extra,mod_features.ccz_bands?1:0,c148[0],c148[1],c148[2]);
    info_row("capture","armed",armed,s.n,extra);
    log_event("ai_trace_capture_armed",static_cast<int>(armed),static_cast<int>(s.n),mod_features.ccz_bands?1:0);
    failed=armed==0;
    return !failed;
}
// Settle the open turn (next turn start or a load): queued when a first run happened in it (or it is the first), else freed.
static void settle() {   // under lock
    if(!cur)return;
    if(cur->state==0) {
        if(cur->force || ai_capture::g_sites.hits!=cur->hits_at){cur->state=1;queue->push_back(cur);}
        else{ai_capture::free_clone(cur->c);cap_row(cur->head.cap,cur->head.day,"no_new_run",cur->clone_ms,cur->wait_ms,ai_capture::Stats{},0);delete cur;}
    } else if(cur->state==3)delete cur;   // state 2: the writer deletes it
    cur=nullptr;
}
static void turn_start(uint32_t day,uint32_t tick,uint32_t date) {   // kTurn, game thread, after dump point 2
    if(!tried)arm();
    if(failed)return;
    InterlockedExchange(&ai_capture::g_day,static_cast<LONG>(day));
    InterlockedExchange(&ai_capture::g_cap,0);   // until the new clone exists
    const ULONGLONG t0=GetTickCount64();
    AcquireSRWLockExclusive(&lock);
    settle();
    while(queue->size()+writing>=2){ReleaseSRWLockExclusive(&lock);SetEvent(wake);Sleep(20);AcquireSRWLockExclusive(&lock);}
    ReleaseSRWLockExclusive(&lock);
    Open *o=new Open();
    o->wait_ms=static_cast<unsigned>(GetTickCount64()-t0);
    const auto *nt=reinterpret_cast<const IMAGE_NT_HEADERS *>(image+reinterpret_cast<const IMAGE_DOS_HEADER *>(image)->e_lfanew);
    ai_capture::CapHeader &h=o->head;
    h.exe_stamp=nt->FileHeader.TimeDateStamp;h.image_base=reinterpret_cast<uintptr_t>(image);h.teb=reinterpret_cast<uintptr_t>(NtCurrentTeb());
    h.day=day;h.thread=GetCurrentThreadId();h.rng=rng_word();h.cap=next_id;h.tick=tick;h.date=date;h.flags=next_id==1?1u:0u;
    o->force=next_id==1;   // the first turn is always stored (full baseline)
    const ULONGLONG t1=GetTickCount64();DWORD err=0;
    bool ok=ai_capture::take_clone(o->c,&err);
    o->clone_ms=static_cast<unsigned>(GetTickCount64()-t1);
    if(!ok) {   // usually the commit limit (1455) while another clone is alive: wait until the writer holds none, then once more
        const ULONGLONG t2=GetTickCount64();
        AcquireSRWLockExclusive(&lock);
        while(queue->size()+writing>0){ReleaseSRWLockExclusive(&lock);SetEvent(wake);Sleep(20);AcquireSRWLockExclusive(&lock);}
        ReleaseSRWLockExclusive(&lock);
        o->wait_ms+=static_cast<unsigned>(GetTickCount64()-t2);
        o->retry_err=err;   // caps.csv err of a stored turn = the first clone's error (0 = no retry)
        const ULONGLONG t3=GetTickCount64();
        ok=ai_capture::take_clone(o->c,&err);
        o->clone_ms=static_cast<unsigned>(GetTickCount64()-t3);
    }
    if(!ok){cap_row(next_id,day,"clone_failed",o->clone_ms,o->wait_ms,ai_capture::Stats{},err);log_event("ai_trace_capture_fail",6,static_cast<int>(day),static_cast<int>(err));++next_id;delete o;return;}
    o->hits_at=ai_capture::g_sites.hits;
    AcquireSRWLockExclusive(&lock);cur=o;ReleaseSRWLockExclusive(&lock);
    InterlockedExchange(&ai_capture::g_cap,static_cast<LONG>(next_id));
    ++next_id;
    SetEvent(wake);
}
static void load() {   // kLoad new baseline: the open turn ends here; first runs until the next turn start get cap 0
    if(!tried || failed)return;
    InterlockedExchange(&ai_capture::g_cap,0);
    AcquireSRWLockExclusive(&lock);settle();ReleaseSRWLockExclusive(&lock);
    SetEvent(wake);
}
static void day_end(uint32_t new_day){if(tried && !failed){InterlockedExchange(&ai_capture::g_day,static_cast<LONG>(new_day));drain_hits();}}
}
static uint64_t replay_call(unsigned i,const uint64_t *a,uintptr_t caller) {
    const Target &t=targets[i];
    const uintptr_t base=reinterpret_cast<uintptr_t>(image);
    const uint64_t site=caller>=base && caller<image_hi?caller-base:0;
    const Fn8 f=tramp[i];
    if(t.mode==kTimer)return seed_depth && fixed_seed()?fixed_seed():f(a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
    if(!rbuf || rbusy)return f(a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
    uint64_t fixed[8];
    if(t.mode==kHash && gen_depth && fixed_seed() && site==GA(GA_335C20)+0xACFu) {   // stat roll: a4 is a leftover stack word -> 0
        for(int k=0;k<8;++k)fixed[k]=a[k];
        fixed[4]=0;a=fixed;
    }
    // local372 (two recordings with one seed differed: the speech-line roll ran 1 or 4 times and moved the game RNG state). With a seed,
    // screen-only rolls leave the game RNG alone: the speech line (inside 406830) and the message text variant (inside 3128A0) get
    // a number from the mod's own generator, and the player's proposal pick 424EC0 runs with the state put back afterwards
    // (original setter 3FDC10). None of them writes a row.
    if(fixed_seed()) {
        // local373: the voice clip pick inside 406A80 (reads the officer's voice kind, writes only the sound player) is the same kind.
        if(t.mode==kRng && t.rva==GA(GA_3FDFF0) && (site==GA(GA_406830)+0xABu || site==GA(GA_3128A0)+0x23u || site==GA(GA_406A80)+0xC9u)) {
            const int n=static_cast<int>(a[0]);
            if(n<2)return 0;
            ui_rng=ui_rng*1664525u+1013904223u;
            return (ui_rng>>8)%static_cast<unsigned>(n);
        }
        if(t.mode==kIsolate) {
            static int set_i=-1;
            if(set_i<0)for(unsigned k=0;k<sizeof(targets)/sizeof(targets[0]);++k)if(targets[k].rva==GA(GA_3FDC10)){set_i=static_cast<int>(k);break;}
            const uint32_t keep=rng_word();
            ++iso_depth;const uint64_t r=f(a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);--iso_depth;
            if(set_i>=0 && tramp[set_i])tramp[set_i](keep,0,0,0,0,0,0,0);
            return r;
        }
        if(iso_depth)return f(a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
    }
    switch(t.mode) {
    case kSrand: {
        const unsigned asked=static_cast<unsigned>(a[0]);
        if(fixed_seed()){for(int k=0;k<8;++k)fixed[k]=a[k];fixed[0]=fixed_seed()+static_cast<unsigned>(InterlockedIncrement(&srand_calls));a=fixed;}
        const uint64_t r=f(a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
        char extra[32];sprintf_s(extra,"asked %u",asked);
        call_row(i,"rngset",site,a,r,false,0,0,extra);return r;}
    case kRng:case kCrt:case kHash: {
        if(rng_depth){++rng_depth;const uint64_t r=f(a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);--rng_depth;return r;}
        bool log=site_count(i,site)<=kRowsPerSite;
        if(log && t.mode==kHash)log=static_cast<int>(a[1])>1 || InterlockedIncrement(&hash_rows)<=static_cast<LONG>(kHashRows);
        if(gen_depth)log=true;   // inside 335C20 (kGen): every row
        const uint32_t before=t.mode==kCrt?0:rng_word();
        ++rng_depth;const uint64_t r=f(a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);--rng_depth;
        if(log) {
            char extra[48]="";if(t.mode==kHash)sprintf_s(extra,"a4 %d a5 %d",static_cast<int>(a[4]),static_cast<int>(a[5]));
            call_row(i,"rng",site,a,r,true,before,t.mode==kCrt?0:rng_word(),extra);
        }
        return r;}
    case kRngSet: {
        const uint32_t before=rng_word();const uint64_t r=f(a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
        call_row(i,"rngset",site,a,r,false,before,rng_word(),nullptr);return r;}
    case kTurn: {
        uint32_t day=0,tick=0,date=0;
        if(game_clock(&day,&tick,&date) && day!=turn_day) {
            turn_day=day;dump_point(2);
            if(mod_features.ai_trace_capture)cap::turn_start(day,tick,date);else full_snapshot(day);   // capture mode: no snap_* (old ones kept)
            window=true;progress_armed=true;InterlockedExchange(&turn::window,1);
        }
        return f(a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);}
    case kProgress:
        if(progress_armed || !baseline){dump_point(3);progress_armed=false;window=false;InterlockedExchange(&turn::window,0);}
        return f(a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
    case kDayEnd: {
        uint32_t d0=0,d1=0,tick=0,date=0;const bool have=game_clock(&d0,&tick,&date);
        const uint64_t r=f(a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
        if(have && game_clock(&d1,&tick,&date) && d1!=d0){day_end(d0);turn::day(d0,d1);bt::flush_now();cap::day_end(d1);}
        return r;}
    case kLoad: {   // 33CE60 new-game seed (always a new run); 339CF0 serializes on save and load: a new run only when S or G+45C moved
        const uint32_t s0=seed_word(),r0=rng_word();
        const bool seeded=t.rva==GA(GA_33CE60) && fixed_seed();   // the timer hook answers the seed while this runs
        if(seeded){++seed_depth;InterlockedExchange(&srand_calls,0);}
        const uint64_t r=f(a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
        if(seeded)--seed_depth;
        const uint32_t s1=seed_word(),r1=rng_word();
        const bool fresh=t.rva==GA(GA_33CE60) || s0!=s1 || r0!=r1;
        if(fresh){AcquireSRWLockExclusive(&rlock);if(writer)writer->reset();baseline=false;window=false;progress_armed=false;turn_day=~0u;key_month=~0u;ReleaseSRWLockExclusive(&rlock);InterlockedExchange(&turn::window,0);cap::load();}
        char extra[64];sprintf_s(extra,"seed %u>%u %s",s0,s1,fresh?"new_baseline":"unchanged");
        call_row(i,"load",site,a,r,false,r0,r1,extra);return r;}
    case kEvent: {   // events and combat share the per-site row cap with the RNG (counted in `site` rows)
        const bool log=site_count(i,site)<=kRowsPerSite;
        if(!log)return f(a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
        call_row(i,"ev_in",site,a,0,false,rng_word(),0,nullptr);
        const uint64_t r=f(a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
        char extra[32]="";if(const unsigned id=army_slot(reinterpret_cast<Obj>(r)))sprintf_s(extra,"army %u",id);
        call_row(i,"ev",site,a,r,false,0,rng_word(),extra);return r;}
    case kCombat: {
        if(site_count(i,site)>kRowsPerSite)return f(a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
        unsigned v[7]={};const bool have=combat_view(a[1],a[2],v);
        const uint32_t before=rng_word();const uint64_t r=f(a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
        char extra[96]="?";if(have)sprintf_s(extra,"att %u:%u tgt %u:%u v20 %u v22 %u f24 %u",v[0],v[1],v[2],v[3],v[4],v[5],v[6]);
        call_row(i,"combat",site,a,r,false,before,rng_word(),extra);return r;}
    case kGen: {   // 335C20(context, force): candidate counter context+0xC before > after (3FDAF0(100,1,counter,...) rolls each one)
        uint32_t n0=0,n1=0;Obj ctx=reinterpret_cast<Obj>(a[0]);if(ctx)safe_copy(&n0,ctx+0xC,4);
        ++gen_depth;const uint64_t r=f(a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);--gen_depth;
        if(ctx)safe_copy(&n1,ctx+0xC,4);
        char extra[48];sprintf_s(extra,"count %u>%u",n0,n1);
        call_row(i,"gen",site,a,r,false,0,rng_word(),extra);return r;}
    default:return f(a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
    }
}
static void replay_open() {
    wchar_t dir[MAX_PATH];
    wcscpy_s(dir,output_path);wchar_t *slash=wcsrchr(dir,L'\\');if(!slash)return;*slash=0;
    SYSTEMTIME st;GetLocalTime(&st);
    wchar_t csv[MAX_PATH],bin[MAX_PATH];
    if(swprintf_s(csv,L"%s\\replay_%04u%02u%02u_%02u%02u%02u.csv",dir,st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond)<0)return;
    if(swprintf_s(bin,L"%s\\replay_%04u%02u%02u_%02u%02u%02u.bin",dir,st.wYear,st.wMonth,st.wDay,st.wHour,st.wMinute,st.wSecond)<0)return;
    rfile=CreateFileW(csv,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    bfile=CreateFileW(bin,GENERIC_WRITE,FILE_SHARE_READ,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
    if(rfile==INVALID_HANDLE_VALUE || bfile==INVALID_HANDLE_VALUE)return;
    const auto *dos=reinterpret_cast<const IMAGE_DOS_HEADER *>(image);
    const uint32_t stamp=reinterpret_cast<const IMAGE_NT_HEADERS *>(image+dos->e_lfanew)->FileHeader.TimeDateStamp,version=1;
    const uint64_t image_base=reinterpret_cast<uintptr_t>(image);
    unsigned char head[24];memcpy(head,"S14RPLY1",8);memcpy(head+8,&version,4);memcpy(head+12,&stamp,4);memcpy(head+16,&image_base,8);
    DWORD done=0;WriteFile(bfile,head,sizeof(head),&done,nullptr);
    const char csv_head[]="seq,day,tick,thread,kind,name,site,a0,a1,a2,a3,result,before,after,win,extra\n";
    WriteFile(rfile,csv_head,sizeof(csv_head)-1,&done,nullptr);
    if(const unsigned r=GA(GA_3FDBD0)) {   // 3FDBD0 mov eax,[rip+disp32]: the state word
        Obj at=image+r;
        if(at[0]==0x8B && at[1]==0x05){int32_t d;memcpy(&d,at+2,4);rng_state=at+6+d;}
    }
    scratch_bytes=new unsigned char[kScratch];world_copy=new unsigned char[kWorldBytes];list_buf=new uint64_t[kListCap];
    writer=new replay_fmt::Writer();rbuf=new std::string();rbuf->reserve(2u<<20);   // rbuf last: rows start once it exists
}
// Blackboard store call (kBoard): the original first (a read fills its out argument), then one decision-record row.
static uint64_t board_call(unsigned i,const uint64_t *a) {
    const Target &t=targets[i];
    const uint64_t r=tramp[i](a[0],a[1],a[2],a[3],a[4],a[5],a[6],a[7]);
    uint64_t value=0;
    switch(t.aux) {
    case 0:{uint32_t v=0;if(a[2])bt::copy(&v,reinterpret_cast<const void *>(a[2]),4);value=v;break;}   // B28BB0(store, key, int *out, occurrence)
    case 1:if(a[2])bt::copy(&value,reinterpret_cast<const void *>(a[2]),8);break;                     // B28D20(store, key, u64 *out, occurrence)
    case 2:value=static_cast<uint32_t>(a[2]);break;                                                   // B29250(store, key, int)
    case 3:value=a[2];break;                                                                          // B29460(store, key, object)
    default:bt::key_name(static_cast<unsigned>(t.aux),reinterpret_cast<const char *>(a[1]));return r;  // named: (store, char *name, ...)
    }
    bt::board(static_cast<unsigned>(t.aux),a[0],static_cast<uint32_t>(a[1]),value,(r&0xFF)!=0,t.aux<2?static_cast<unsigned>(a[3]):0);
    return r;
}
template<unsigned I> static uint64_t __fastcall wrap(uint64_t a,uint64_t b,uint64_t c,uint64_t d,uint64_t e,uint64_t f,uint64_t g,uint64_t h) {
    const uint64_t args[8]={a,b,c,d,e,f,g,h};
    const Target &t=targets[I];
    const uintptr_t caller=reinterpret_cast<uintptr_t>(_ReturnAddress()),base=reinterpret_cast<uintptr_t>(image);
    if(t.mode>=kRng)return replay_call(I,args,caller);
    if(t.mode==kBoard)return board_call(I,args);
    if(t.mode==kTree) {
        bt::tree('G',static_cast<unsigned>(t.tree),t.rva,a,b);++in_ai;
        const uint64_t r=tramp[I](a,b,c,d,e,f,g,h);
        --in_ai;bt::tree('g',static_cast<unsigned>(t.tree),t.rva,r,0);return r;
    }
    const unsigned outer=cur_fn;
    const uint64_t site=caller>=base && caller<image_hi?caller-base:(outer<kTargets?targets[outer].rva:0);
    if(t.mode==kStateMap) {
        bool node_site=false;for(uintptr_t s:state_site)if(s && caller-s<kStateSiteSpan)node_site=true;
        if(!node_site)return tramp[I](a,b,c,d,e,f,g,h);
        Obj ctx=reinterpret_cast<Obj>(a);const int stack=*reinterpret_cast<int *>(ctx+0x30);   // read before the pop
        const int path=*reinterpret_cast<Obj *>(ctx+0x38)?1:stack>=0?2:3;
        const uint64_t result=tramp[I](a,b,c,d,e,f,g,h);
        seen_state=reinterpret_cast<Obj>(result);seen_node=b;
        state_note(I,args,site,result,path,stack);
        return result;
    }
    unsigned char before[kQuietBytes],after[kQuietBytes],corps0[62],owner0[62];
    if(t.mode==kQuiet && !quiet_take(reinterpret_cast<Obj>(a),before))return tramp[I](a,b,c,d,e,f,g,h);
    if(t.mode==kBases)base_corps(corps0,owner0);
    if(t.mode==kStateDump){seen_state=nullptr;seen_node=0;}
    if(t.enter)emit(I,args,site,true,0);
    if(t.tree>=0){bt::tree('G',static_cast<unsigned>(t.tree),t.rva,a,b);++in_ai;}
    cur_fn=I;++fdepth;const uint64_t result=tramp[I](a,b,c,d,e,f,g,h);--fdepth;cur_fn=outer;
    if(t.tree>=0){--in_ai;bt::tree('g',static_cast<unsigned>(t.tree),t.rva,result,0);}
    Extra x{};uintptr_t chain[6];
    switch(t.mode) {
    case kQuiet:   // an army that left the table during the call keeps a row without the field list
        if(!quiet_take(reinterpret_cast<Obj>(a),after))break;
        if(!quiet_changed(before,after))return result;
        x.before=before;x.after=after;break;
    case kOwner: {
        if(!(result&0xFF))return result;   // 186E60: owner not changed
        void *frames[6]={};x.chain_n=RtlCaptureStackBackTrace(1,6,frames,nullptr);
        for(unsigned k=0;k<x.chain_n;++k)chain[k]=reinterpret_cast<uintptr_t>(frames[k]);
        x.chain=chain;break;}
    case kStateDump:if(seen_state && seen_node==a)x.state=seen_state;break;
    case kBases: {unsigned char corps1[62],owner1[62];base_corps(corps1,owner1);corps_rows(corps0,corps1,owner1);break;}
    default:break;
    }
    emit(I,args,site,false,result,&x);
    return result;
}
template<unsigned... I> static constexpr std::array<void *,sizeof...(I)> wrap_table(std::integer_sequence<unsigned,I...>) {
    return {reinterpret_cast<void *>(&wrap<I>)...};
}
static const auto wrappers=wrap_table(std::make_integer_sequence<unsigned,kTargets>{});
static void absolute(Obj at,const void *to) {   // FF 25 00000000 <abs64>
    at[0]=0xFF;at[1]=0x25;memset(at+2,0,4);memcpy(at+6,&to,8);
}
static Obj near_page(unsigned bytes) {
    const uintptr_t base=reinterpret_cast<uintptr_t>(image);
    for(uintptr_t step=0x10000;step<0x70000000;step+=0x10000) {
        for(int dir=-1;dir<=1;dir+=2) {
            const uintptr_t at=dir<0?((base>step)?base-step:0):base+step;
            if(!at)continue;
            if(void *m=VirtualAlloc(reinterpret_cast<void *>(at&~uintptr_t(0xFFFF)),bytes,MEM_COMMIT|MEM_RESERVE,PAGE_EXECUTE_READWRITE))return static_cast<Obj>(m);
        }
    }
    return nullptr;
}
static void install() {
    {
        const auto *dos=reinterpret_cast<const IMAGE_DOS_HEADER *>(image);
        image_hi=reinterpret_cast<uintptr_t>(image)+reinterpret_cast<const IMAGE_NT_HEADERS *>(image+dos->e_lfanew)->OptionalHeader.SizeOfImage;
        const unsigned sites[kStateSites]={GA(GA_59CD0),GA(GA_5D5C0),GA(GA_61F10),GA(GA_65A60),GA(GA_66AE0),GA(GA_678D0),GA(GA_68600),GA(GA_69740),GA(GA_6AA10)};
        for(unsigned k=0;k<kStateSites;++k)state_site[k]=sites[k]?reinterpret_cast<uintptr_t>(image)+sites[k]:0;
        state_map=new StateSlot[kStateSlots]();
    }
    replay_open();
    Obj page=near_page(kPage);
    if(!page){header("meta",~0u,~0u,-1,"fn_trace",0,0,0,0,0);text("no_page,0,0,\n");return;}
    for(unsigned i=0;i<kTargets;++i) {
        const Target &t=targets[i];Obj entry=t.rva?image+t.rva:nullptr;
        Obj stub=page+i*64,trampoline=stub+16;   // stub: JMP wrapper (14); trampoline: prologue + JMP back
        const bool match=entry && !memcmp(entry,t.bytes,t.len);
        header("meta",~0u,~0u,-1,"fn_trace",i,0,0,0,0);text(t.name);text(",");number(t.rva);text(",");text(match?"1":"0");text(",\n");
        if(!match)continue;
        if(trace_mode>=3 && (t.mode==kBoard || t.mode==kTree))continue;   // local341 mode 3: the local338 target set
        // The trampoline replays the displaced prologue (its rel32 / short jcc re-aimed from the trampoline) and jumps back.
        // Only the 5-byte JMP is written at the entry; the rest of the prologue stays, so a branch to one of its later
        // instruction boundaries still runs the original code.
        const unsigned tl=reloc::relocate(entry,reinterpret_cast<uintptr_t>(entry),t.len,t.rel,t.jcc8,trampoline,reinterpret_cast<uintptr_t>(trampoline));
        if(!tl || tl+14>48)continue;
        absolute(stub,wrappers[i]);absolute(trampoline+tl,entry+t.len);
        tramp[i]=reinterpret_cast<Fn8>(trampoline);
        const intptr_t rel=reinterpret_cast<intptr_t>(stub)-reinterpret_cast<intptr_t>(entry+5);
        if(rel<INT32_MIN || rel>INT32_MAX)continue;
        unsigned char patch[5];patch[0]=0xE9;const int32_t r32=static_cast<int32_t>(rel);memcpy(patch+1,&r32,4);
        DWORD old=0,restored=0;
        if(!VirtualProtect(entry,5,PAGE_EXECUTE_READWRITE,&old))continue;
        memcpy(entry,patch,5);
        VirtualProtect(entry,5,old,&restored);
        FlushInstructionCache(GetCurrentProcess(),entry,5);
        hooked[i]=true;
    }
    DWORD old=0;VirtualProtect(page,kPage,PAGE_EXECUTE_READ,&old);FlushInstructionCache(GetCurrentProcess(),page,kPage);
    unsigned n=0;for(unsigned i=0;i<kTargets;++i)if(hooked[i])++n;
    header("meta",~0u,~0u,-1,"fn_trace",n,0,0,0,0);text("hooked,");number(n);text(",");number(kTargets);text(",\n");
    flush();
    // Install report (proposal ①): replay targets hooked / listed and the names left out, in the replay file and the mod log.
    std::string missing;unsigned rn=0,rh=0;
    for(unsigned i=0;i<kTargets;++i)if(targets[i].mode>=kRng){++rn;if(hooked[i])++rh;else{if(!missing.empty())missing+=" ";missing+=targets[i].name;}}
    info_row("hooks",rh==rn?"all":"missing",rh,rn,missing.c_str());
    info_row("mode",trace_mode==1?"all":trace_mode==2?"no_entry_hooks":"local338",static_cast<unsigned>(trace_mode),0,nullptr);
    log_event("ai_trace_hooks",n,kTargets,rn-rh);
    log_event("ai_trace_mode",trace_mode,0,0);
    bt::meta(2,n,kTargets);   // decision record: fn targets hooked / listed
    // Entry hooks (local339 part 3): the reference build only (EXE stamp = kTurnHookStamp), rows whose id resolved and whose entry
    // bytes still match; the stubs live in their own near region, kept writable for the hot cuts.
    if(bt::on) {
        constexpr unsigned kRows=sizeof(turn_hooks)/sizeof(turn_hooks[0]);
        const auto *nt=reinterpret_cast<const IMAGE_NT_HEADERS *>(image+reinterpret_cast<const IMAGE_DOS_HEADER *>(image)->e_lfanew);
        turn::Report r{};r.listed=kRows;
        if(trace_mode==1 && nt->FileHeader.TimeDateStamp==kTurnHookStamp) {   // local341 mode 2: decision record without them
            std::vector<turn::Site> sites(kRows);
            for(unsigned i=0;i<kRows;++i) {
                const TurnHook &h=turn_hooks[i];const unsigned rva=GA(h.id);
                sites[i]=turn::Site{rva?image+rva:nullptr,rva,h.len,h.rel,h.jcc8,h.bytes};
            }
            if(Obj region=near_page(turn::kCommon+kRows*turn::kStride))
                r=turn::install(sites.data(),kRows,region,reinterpret_cast<uintptr_t>(image),image_hi-reinterpret_cast<uintptr_t>(image));
        }
        bt::meta(3,r.hooked,r.listed);bt::meta(4,r.differ,r.busy);bt::meta(5,r.unresolved,r.shape);bt::meta(7,r.suspended,r.unsuspended);
        log_event("ai_trace_turn_hooks",r.hooked,r.listed,r.differ+r.busy+r.shape);
    }
}
}
#endif
// original=true: no mod hook is published (ai_trace_original). Meta lines record the mode and
// every node whose slot already held a mod hook (chained).
bool install(bool original,bool cost=false) {
    if(InterlockedCompareExchange(&installed,0,0) || !guards_match())return false;
#ifdef RUNTIME_COST_PROFILE
    if(cost) {
        for(unsigned i=0;i<kNodes;++i) {current[i]=pointer(image,trace_nodes[i].slot);originals[i]=reinterpret_cast<Exec>(current[i]);}
        InterlockedExchange(&cost_mode,1);unsigned done=0;
        for(;done<kNodes;++done)if(!swap_slot(trace_nodes[done].slot,current[done],reinterpret_cast<Obj>(replacement[done])))break;
        if(done!=kNodes) {while(done){--done;swap_slot(trace_nodes[done].slot,reinterpret_cast<Obj>(replacement[done]),current[done]);}return false;}
        return true;
    }
#endif
    (void)cost;
    last_state=new Snapshot();scratch=new Snapshot();buffer=new std::string();buffer->reserve(2u<<20);
    if(!open_output(original?L"original":L"mod"))return false;
#if !defined(NO_RUNTIME_LOG) || defined(AI_TRACE_FIXTURE)
    if(original){trace_mode=original_mode();if(trace_mode<3)bt::open();}   // decision record (local339, modes 1-2); a failed open only leaves it off
#endif
    if(!original) {
        const auto combat_link=host_links::combat_fn(&San14CombatLinksV1::trace_step);   // combat.links (stage 4.7)
        if(combat_link.loaded) {mod_steps=combat_link.fn;if(mod_steps)mod_steps(nullptr,0);}
    }
    for(unsigned i=0;i<kNodes;++i) {
        current[i]=pointer(image,trace_nodes[i].slot);chained[i]=current[i]!=image+trace_nodes[i].execute;
        originals[i]=reinterpret_cast<Exec>(current[i]);
    }
    unsigned published=0;
    for(;published<kNodes;++published) {
#ifdef AI_TRACE_FIXTURE
        if(fail_after && published==fail_after)break;
#endif
        if(!swap_slot(trace_nodes[published].slot,current[published],reinterpret_cast<Obj>(replacement[published])))break;
    }
    if(published!=kNodes) {
        while(published){--published;swap_slot(trace_nodes[published].slot,reinterpret_cast<Obj>(replacement[published]),current[published]);}
        CloseHandle(file);file=INVALID_HANDLE_VALUE;
#if !defined(NO_RUNTIME_LOG) || defined(AI_TRACE_FIXTURE)
        if(bt::on){InterlockedExchange(&bt::on,0);CloseHandle(bt::file);bt::file=INVALID_HANDLE_VALUE;}
#endif
        return false;
    }
    header("meta",~0u,~0u,-1,"mode",0,0,0,0,0);text(original?"original":"mod");text(",0,0,\n");
    for(unsigned i=0;i<kNodes;++i)if(chained[i]){header("meta",i,~0u,-1,"node",0,0,0,0,0);text("chained_mod_hook,0,1,\n");}
    flush();
    InterlockedExchange(&installed,1);
#if !defined(NO_RUNTIME_LOG) && !defined(AI_TRACE_FIXTURE)
    if(original)fn::install();   // pure original AI only: function-level call rows
#endif
    return true;
}
}
