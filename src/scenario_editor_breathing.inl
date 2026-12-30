// breath1229 (user 2026-12-29): the faces 7000..7999 breathe like the game's own when the scenario says so (OpKind::FaceBreath; scenario_editor_breath.h). Included by scenario_editor_dll.cpp
// after the hooks of the formations. docs/SCENARIO_EDITOR.md 「새 얼굴 숨쉬기」.
// Original: 842C50(window, face, play) puts the middle picture on the three nodes face_0001_w_633x900_a_99_a/b/c with 932DD0(node, 9, face, window, 1, 1, part 1/2/3, 1, 0) at 842D57, 842D92 and
// 842DCD, then plays "normal_roop"; for a face 7000..7999 (and nine others) it stops it. 932DD0 -> 8AA920 -> 8AAD30(item, window, name, node, part) at 8AAA9F: an item of format 2 or 3 gives the
// part of its page of 2048 x 1024 (loaded before that, there and then: 8744D0 -> 8A8FA0 -> 8ACF20 inside of 932DD0), one of format 1 (a face 7000..7999) its whole page three times. 8AECF0 gives an item back: 8ADFB0 at 8AED2D, then its 40h bytes.
// Mod: 842C50 is told 2000 for a face that breathes, so it plays; the three calls get the true number back, so the game loads, counts and gives back its own item as ever; at 8AAA9F that item
// is answered with ours, a second item of format 3 which 8AD530 made of a page of ours. 8AD530 writes the item into the list at +178h of what it is given: ours is a list of one. Nothing of the
// game's is written. Ours goes with the game's item at 8AED2D. No page can be made = the face stands still, as without the mod.
#include "scenario_editor_breath.h"
namespace breathing {
static_assert(breath::Cells==sedit::BreathCells && static_cast<uint32_t>(breath::Wide)==sedit::BreathWide && static_cast<uint32_t>(breath::Least)==sedit::BreathTop && static_cast<uint32_t>(breath::High-breath::Least)==sedit::BreathLow,"one form of the edits");
constexpr unsigned Faces=sedit::LastOwnFace-sedit::FirstOwnFace+1;
static uint32_t cells[Faces][breath::Cells];static SRWLOCK lock=SRWLOCK_INIT;   // written by the edits, read where the game shows a face
static bool curve_of(uint32_t face,breath::Curve &c) {   // false = the scenario says nothing (good) of it
    if(!sedit::own_face_number(face))return false;
    uint32_t v[breath::Cells];AcquireSRWLockShared(&lock);memcpy(v,cells[face-sedit::FirstOwnFace],sizeof(v));ReleaseSRWLockShared(&lock);return breath::from_cells(v,c);
}
static std::vector<sedit::Op> ops_for(uint32_t face,const breath::Curve &c) {
    std::vector<sedit::Op> o;uint32_t v[breath::Cells];breath::to_cells(c,v);for(uint32_t b=0;b<breath::Cells;++b)o.push_back({sedit::OpKind::FaceBreath,face,b,v[b]});return o;
}
static std::vector<sedit::Op> news(uint32_t face,const breath::Curve &c) {   // only what the scenario does not say yet
    std::vector<sedit::Op> o=ops_for(face,c);if(!sedit::own_face_number(face))return {};
    AcquireSRWLockShared(&lock);const uint32_t *const was=cells[face-sedit::FirstOwnFace];o.erase(std::remove_if(o.begin(),o.end(),[&](const sedit::Op &x) {return was[x.b]==x.c;}),o.end());ReleaseSRWLockShared(&lock);return o;
}
#ifdef SEDIT_HARNESS
static bool harness_free=true,asked;   // false: another mod holds a place
static bool works() {return harness_free;}
static bool install() {asked=true;return harness_free;}
#else
static const char *const BreathOwner="scenario_editor_breathing";
constexpr int Stand=2000;   // the face the game shows for one that is not there: a common one that breathes
struct Pair {Obj item;Obj game;uint32_t face;uint64_t key;};   // game: the item it stands for, nullptr = not shown yet
static std::vector<Pair> pairs;static SRWLOCK pairs_lock=SRWLOCK_INIT;
struct Now {uint32_t face;Obj item;};static __declspec(thread) Now now;   // inside of 842C50, of a face that breathes
using ShowFn=void(__fastcall *)(Obj,int,int);using PutFn=void(__fastcall *)(Obj,int,int,Obj,int,int,int,int,uint32_t);using PieceFn=Obj(__fastcall *)(Obj,Obj,const char *,const char *,int);using FreeFn=void(__fastcall *)(Obj);
using MakeFn=Obj(__fastcall *)(Obj,const void *,int,uint32_t);using DropFn=void(__fastcall *)(Obj,uint64_t);
static ShowFn next_show;static PutFn next_put[3];static PieceFn next_piece;static FreeFn next_free;
static int handles[6];static bool asked;
static bool standing(int h) {if(h<=0 || !layout)return false;const int s=layout->hook_state(h);return s==LAYOUT_STATE_INSTALLED || s==LAYOUT_STATE_CHAINED;}
static bool picture(uint32_t face,std::string &z,uint64_t &key) {   // z may stay empty: only the key was asked for before it was read
    uint32_t tag=0;{const share::Guard hold;tag=share::shown(face);}
    if(tag) {key=tag;return share::art_bytes(tag,1,z);}
    share::Stamp s;const std::wstring path=share::own_file(face,1);if(!share::stamp_of(path,s) || s.size>sedit::ArtPartMost)return false;
    key=s.size*1099511628211ull^s.time;return read_file(path,z);
}
static uint64_t mixed(uint64_t h,const breath::Curve &c) {uint32_t v[breath::Cells];breath::to_cells(c,v);for(const uint32_t x:v)h=(h^x)*1099511628211ull;return h;}
static uint64_t key_now(uint32_t face,const breath::Curve &c) {
    uint64_t k=0;{const share::Guard hold;k=share::shown(face);}
    if(!k) {share::Stamp s;if(!share::stamp_of(share::own_file(face,1),s))return 0;k=s.size*1099511628211ull^s.time;}
    return mixed(k,c);
}
static Obj item_for(uint32_t face,const breath::Curve &c) {   // before the original is asked: ours is whole, or the face stands still
    const uint64_t key=key_now(face,c);if(!key)return nullptr;
    AcquireSRWLockShared(&pairs_lock);Obj got=nullptr;for(const Pair &p:pairs)if(p.face==face && p.key==key)got=p.item;
    ReleaseSRWLockShared(&pairs_lock);if(got)return got;
    static uint32_t bad_face;static uint64_t bad_key;if(bad_face==face && bad_key==key)return nullptr;   // not read again at every look
    std::string z;uint64_t seen=0;art::Image m;std::string page;
    try {if(picture(face,z,seen) && breath::middle_of(z,m))page=breath::page_of_pieces(m,c);if(!page.empty())page=art::zp1_of(page,false);} catch(...) {page.clear();}
    if(!page.empty()) {
        Obj list[1]={nullptr};uint8_t manager[0x180]={};Obj at=reinterpret_cast<Obj>(list);memcpy(manager+0x178,&at,sizeof(at));   // 8AD530 takes nothing else of it
        fn<MakeFn>(GA_8AD530)(manager,page.data(),0,9);got=list[0];
    }
    editor_log("scenario_editor_breath_made",face,got?1u:0u);
    if(!got) {bad_face=face;bad_key=key;return nullptr;}
    const uint32_t pieces=3;memcpy(got+0x38,&pieces,4);   // our own item
    AcquireSRWLockExclusive(&pairs_lock);pairs.push_back({got,nullptr,face,key});ReleaseSRWLockExclusive(&pairs_lock);return got;
}
static void __fastcall hook_show(Obj window,int face,int play) {
    breath::Curve c;Obj item=nullptr;
    if(window && curve_of(static_cast<uint32_t>(face),c) && c.on)item=item_for(static_cast<uint32_t>(face),c);
    const Now was=now;now=item?Now{static_cast<uint32_t>(face),item}:Now{};
    next_show(window,item?Stand:face,play);now=was;
}
template<unsigned N> static void __fastcall hook_put(Obj node,int kind,int face,Obj window,int a,int b,int part,int c,uint32_t d) {next_put[N](node,kind,now.item && face==Stand?static_cast<int>(now.face):face,window,a,b,part,c,d);}
static Obj __fastcall hook_piece(Obj item,Obj window,const char *name,const char *node,int part) {
    if(!now.item || !item || dword(item,0)!=9 || dword(item,0x38)!=1 || part<1 || part>3)return next_piece(item,window,name,node,part);
    AcquireSRWLockExclusive(&pairs_lock);for(Pair &p:pairs)if(p.item==now.item)p.game=item;
    ReleaseSRWLockExclusive(&pairs_lock);
#ifndef NO_RUNTIME_LOG
    static uint32_t told;if(part==1 && told!=now.face) {told=now.face;editor_log("scenario_editor_breath_shown",now.face,0);}
#endif
    return next_piece(now.item,window,name,node,part);
}
static void __fastcall hook_free(Obj item) {
    next_free(item);std::vector<Pair> gone;
    AcquireSRWLockExclusive(&pairs_lock);
    for(size_t i=0;i<pairs.size();)if(pairs[i].game==item && item) {gone.push_back(pairs[i]);pairs.erase(pairs.begin()+static_cast<std::ptrdiff_t>(i));}else ++i;
    ReleaseSRWLockExclusive(&pairs_lock);
    for(const Pair &p:gone) {next_free(p.item);fn<DropFn>(GA_3F9170)(p.item,0x40);}
    if(!gone.empty())editor_log("scenario_editor_breath_gone",gone[0].face,static_cast<unsigned>(gone.size()));
}
static const uint8_t show_bytes[6]={0x40,0x55,0x41,0x56,0x41,0x57};
static bool works() {if(!asked)return true;for(const int h:handles)if(!standing(h))return false;return true;}
static bool install() {
    if(asked || !layout || !layout->hook_span)return asked && works();
    asked=true;bool all=true;for(const unsigned id:{GA_842C50,GA_842D57,GA_842D92,GA_842DCD,GA_932DD0,GA_8AAA9F,GA_8AAD30,GA_8AED2D,GA_8ADFB0,GA_8AD530,GA_3F9170})all=all && GA(id);
    Obj relay=all && !memcmp(image+GA(GA_842C50),show_bytes,sizeof(show_bytes))?posts::allocate_near():nullptr;
    if(relay) {
        next_show=reinterpret_cast<ShowFn>(relay+32);for(PutFn &f:next_put)f=fn<PutFn>(GA_932DD0);
        next_piece=fn<PieceFn>(GA_8AAD30);next_free=fn<FreeFn>(GA_8ADFB0);
        posts::absolute_jump(relay,reinterpret_cast<void *>(&hook_show));memcpy(relay+32,show_bytes,sizeof(show_bytes));posts::absolute_jump(relay+32+sizeof(show_bytes),image+GA(GA_842C50)+sizeof(show_bytes));
        DWORD old=0;VirtualProtect(relay,4096,PAGE_EXECUTE_READ,&old);FlushInstructionCache(GetCurrentProcess(),relay,4096);
        // each of these does nothing until the first one, which comes last, says that a face breathes
        handles[1]=layout->hook_call(BreathOwner,GA(GA_842D57),GA(GA_932DD0),reinterpret_cast<void *>(&hook_put<0>),reinterpret_cast<void **>(&next_put[0]),LAYOUT_CHAIN_OK);
        handles[2]=layout->hook_call(BreathOwner,GA(GA_842D92),GA(GA_932DD0),reinterpret_cast<void *>(&hook_put<1>),reinterpret_cast<void **>(&next_put[1]),LAYOUT_CHAIN_OK);
        handles[3]=layout->hook_call(BreathOwner,GA(GA_842DCD),GA(GA_932DD0),reinterpret_cast<void *>(&hook_put<2>),reinterpret_cast<void **>(&next_put[2]),LAYOUT_CHAIN_OK);
        handles[4]=layout->hook_call(BreathOwner,GA(GA_8AAA9F),GA(GA_8AAD30),reinterpret_cast<void *>(&hook_piece),reinterpret_cast<void **>(&next_piece),LAYOUT_CHAIN_OK);
        handles[5]=layout->hook_call(BreathOwner,GA(GA_8AED2D),GA(GA_8ADFB0),reinterpret_cast<void *>(&hook_free),reinterpret_cast<void **>(&next_free),LAYOUT_CHAIN_OK);
        bool ready=true;for(unsigned i=1;i<6;++i)ready=ready && standing(handles[i]);
        if(ready)handles[0]=layout->hook_span(BreathOwner,GA(GA_842C50),show_bytes,sizeof(show_bytes),relay,0);
    }
    unsigned got=0;for(unsigned i=0;i<6;++i)got|=standing(handles[i])?1u<<i:0u;
    if(!works())fail_note::add("editor.breath","hook %x",got);
    editor_log("scenario_editor_breath_install",got,works()?1u:0u);return works();
}
#endif
static bool write(const sedit::Op &o) {   // a place that is taken: the face stands still, the scenario is whole
    if(!sedit::op_valid(o) || o.kind!=sedit::OpKind::FaceBreath)return false;
    if(!o.b && o.c)install();
    AcquireSRWLockExclusive(&lock);cells[o.a-sedit::FirstOwnFace][o.b]=o.c;ReleaseSRWLockExclusive(&lock);return true;
}
static void reset() {AcquireSRWLockExclusive(&lock);memset(cells,0,sizeof(cells));ReleaseSRWLockExclusive(&lock);}
static void follow(const std::vector<sedit::Op> &ops) {reset();for(const sedit::Op &o:ops)if(o.kind==sedit::OpKind::FaceBreath)write(o);}   // 되돌리기
}
