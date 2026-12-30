// map1224-62..64·69·72: the picture and the writing of a tactic in the battle and in the lists. The calls of the original that ask for them get another (kind, number): the picture
// of another tactic (0x14, tactic), a face (0xB, face), or a picture of the scenario or the player, which is a face number too (7000..7999, scenario_editor_share.inl). No picture
// of the original is replaced, so another scenario never shows ours. A tactic whose name was changed gets its writing made from the name, on this PC, by a worker.
// Cut-in 36BF30 (screen +0x178 = the tactic; five layouts, one place each), big writing 36C670, lists 1B61E0. docs/SCENARIO_SHARE_DESIGN.md 7. Included by
// scenario_editor_dll.cpp before scenario_editor_people_hooks.inl.
#include "scenario_editor_art.h"
#include "scenario_tactic_pictures.h"
namespace tactic_art {
constexpr const char *Owner="scenario_editor_tactic_art",*FaceOwner="scenario_editor_tactic_face";static bool on;
constexpr int KindCut=0x14,KindLetter=0x15,KindLarge=0xB,KindSmall=10;
static unsigned id_of(Obj t) {Obj first=pointer(game_world().root,sedit::off::TacticTable);const long long d=first && t?t-first:-1;if(d>0 && d%0x90==0 && d/0x90<=sedit::MaxTactic)return static_cast<unsigned>(d/0x90);
    const uintptr_t at=reinterpret_cast<uintptr_t>(t)-reinterpret_cast<uintptr_t>(sedit::tactic_room.objects);const size_t step=sedit::tactic_room.object_size;   // traits1227-9
    return t && sedit::tactic_room.last>=sedit::FirstExtraTactic && step && at%step==0 && at/step<=sedit::tactic_room.last-sedit::FirstExtraTactic?sedit::FirstExtraTactic+static_cast<unsigned>(at/step):0u;
}
// ---- writings of names
struct Job {uint32_t tag;std::wstring name;bool green;};
static std::vector<Job> jobs;static std::set<uint32_t> asked;static std::map<uint32_t,uint32_t> numbers;static bool working;   // share::lock
static void make(const Job &j) {
    const art::Parts p=art::name_parts(j.name,j.green);bool ok=p.good();
    if(ok) {
        const std::wstring dir=data_folder(L"faces");wchar_t name[24];swprintf_s(name,L"\\w%08x_S.zp",j.tag);ok=write_file(dir+name,p.small_);swprintf_s(name,L"\\w%08x_L.zp",j.tag);ok=ok && write_file(dir+name,p.large);
        const share::Guard hold;ok=ok && share::add_loose(dir,L"w",j.tag,false);
    }
    editor_log("scenario_editor_letter_made",j.tag,ok?static_cast<unsigned>(j.name.size()):0u);
}
static DWORD WINAPI work(void *) {
    SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
    for(;;) {
        Job j;{const share::Guard hold;if(jobs.empty()) {working=false;return 0;}j=jobs.front();jobs.erase(jobs.begin());}
        try {make(j);} catch(...) {}
    }
}
static uint32_t name_number(const sedit::World &w,unsigned id) {   // the picture number of the writing of its name, 0 = not made yet
    std::wstring name=sedit::tactic_name(w,id);uint8_t *t=sedit::tactic_at(w,id);if(!t || name.empty())return 0;
    const bool green=sedit::read_tactic_field(t,sedit::TacticFieldFamily)==6;   // 지원: green in the original, the others orange
    const uint32_t tag=sedit::tag_text(name,(green?0x47524E32u:0x4F524732u)+(name.size()==1?1u:0u));   // ..2: the writings of v19.1.1 and before have a head the game refuses (s14scn1225-8); a single letter stood between two places (artmix1226-6)
   const share::Guard hold;
    if(!share::loose.count(tag)) {
        if(asked.count(tag))return 0;
        asked.insert(tag);
        if(!share::add_loose(data_folder(L"faces"),L"w",tag,false)) {
            jobs.push_back({tag,name,green});
#ifdef SEDIT_HARNESS
            const Job j=jobs.back();jobs.pop_back();make(j);
#else
            if(!working) {HANDLE h=CreateThread(nullptr,0,&work,nullptr,0,nullptr);if(h) {working=true;CloseHandle(h);}}
            return 0;
#endif
        }
    }
    const auto was=numbers.find(tag);if(was!=numbers.end() && share::shown(was->second)==tag)return was->second;
    return numbers[tag]=share::number_for(tag,0);
}
// ---- what a tactic shows
struct Pick {int kind=0,number=0;explicit operator bool() const {return kind!=0;}};
static bool renamed(unsigned id) {EditGuard guard;return edit::current.find_keyed(sedit::OpKind::Text,id,sedit::TextTacticName)!=nullptr;}
static Pick cut_of(unsigned id) {   // nothing = as the original does it
    if(!id)return {};
    const sedit::TacticArt &a=sedit::tactic_arts()[id];
    if(a.face && share::there(a.face))return {KindLarge,a.face};
    if(a.cut && a.cut!=sedit::CutShort)return {KindCut,a.cut};
    return {};
}
// big = in the battle. Nothing = the original's own. For a list the numbers without a writing keep their icon (000_.. hanyo_senpo), or the one 「목록 그림」 borrows.
static Pick letter_of(unsigned id,bool big) {
    if(!id || (!big && !sedit::shaped_tactic(id)))return {};
    const sedit::World w=game_world();const uint32_t how=sedit::tactic_arts()[id].letter,look=sedit::tactic_looks()[id];const int kind=big?KindLarge:KindSmall;
    if(how>=sedit::PictureFirst) {if(share::there(how))return {kind,static_cast<int>(how)};}
    const bool borrow=how==sedit::LetterLook || (!how && look),has=sedit::drawn_as(borrow && look?look:id)!=0;
    if(borrow && (has || !big))return big && look?Pick{KindLetter,static_cast<int>(look)}:Pick{};
    if(how==sedit::LetterSelf && has && !renamed(id))return {};
    const uint32_t n=name_number(w,id);return n?Pick{kind,static_cast<int>(n)}:Pick{};
}
// audit1226-13 (user 2026-12-27, a report: a new tactic comes as short as a 일반 one). 36BF30 takes the picture of the tactic (layout 00_86_01_unique_0N) for an officer of the history and
// his own large face (.._otomo) for any other; 2C5FA0 is one of the questions it asks. A new tactic nobody chose a picture for has none, so for it that question is answered 「not of the
// history」: the original then shows the face of whoever leads the unit, on its own way.
static bool face_on;
enum Scene:unsigned {SceneOriginal,SceneBig,SceneShort};
static bool by_face(unsigned id) {return id && face_on && sedit::made_tactic(id) && !sedit::drawn_as(id) && sedit::tactic_in_use(game_world(),id) && !cut_of(id) && sedit::tactic_arts()[id].cut!=sedit::CutShort;}
static Scene scene_of(unsigned id) {   // 169B60: the big scene or the short one
    if(!id || !on)return SceneOriginal;
    if(sedit::tactic_arts()[id].cut==sedit::CutShort)return SceneShort;
    return cut_of(id) || (by_face(id) && letter_of(id,true))?SceneBig:SceneOriginal;   // its writing is not made yet: short this once, no grey boxes
}
using ScreenFn=uint64_t(__fastcall *)(Obj,int,int,uint64_t,int,Obj,Obj);using PersonFn=int(__fastcall *)(Obj);
static ScreenFn next_screen;static PersonFn next_person;static bool face_now;
static uint64_t __fastcall hook_screen(Obj screen,int a,int b,uint64_t c,int person,Obj tactic,Obj list) {
    face_now=by_face(id_of(tactic));const uint64_t r=next_screen(screen,a,b,c,person,tactic,list);
    if(face_now) {static unsigned told;if(told<12) {++told;editor_log("scenario_editor_cut_face",id_of(tactic),static_cast<unsigned>(person));}}
    face_now=false;return r;
}
static int __fastcall hook_person(Obj person) {return face_now?1:next_person(person);}
#ifndef NO_RUNTIME_LOG
static void tell_shown(const char *what,const Pick &p,bool sprite) {   // s14scn1225-10: did the game make a texture of the picture it was given? 8A8FA0 has loaded it by now (manager +0x178, by entry)
    static unsigned told;if(told>=40 || !p.number || p.kind<9 || p.kind>0xB)return;
    ++told;editor_log(what,static_cast<unsigned>(p.kind)<<16|static_cast<unsigned>(p.number),sprite?1u:0u);
}
#endif
static Obj pages;   // the manager of the pictures, once a call has brought it
// How many letters a writing has. The battle takes the layout of that many places, so the picture decides and not the name: 「재조지은」 on a tactic of three letters stays whole (artmix1226-6).
static std::map<uint32_t,unsigned> letters_read;   // share::lock
static unsigned letters_of(const Pick &p) {   // 0 = nobody knows
    if(p.kind==KindLetter) {   // the original's picture shows the name the tactic had before the scenario changed it
        const sedit::World w=game_world();const unsigned id=static_cast<unsigned>(p.number);uint8_t *t=sedit::tactic_at(w,id);
        for(const fixdefs::Saved &s:fixdefs::saved)if(t && s.at==t+sedit::off::TacticName) {unsigned n=0;while(n<sedit::off::TacticNameChars && (n+1)*2<=s.bytes.size() && (s.bytes[n*2] || s.bytes[n*2+1]))++n;return n;}
        return static_cast<unsigned>(sedit::tactic_name(w,id).size());
    }
    const share::Guard hold;const uint32_t number=static_cast<uint32_t>(p.number),tag=share::tag_of(number);const auto was=letters_read.find(tag);if(!tag || was!=letters_read.end())return tag?was->second:0u;
    std::string z;std::vector<uint8_t> g;art::Image page;
    if(!share::art_bytes(tag,0,z) && !read_file(share::own_file(number,0),z))return 0;
    return letters_read[tag]=face_files::unpack_zp1(reinterpret_cast<const uint8_t *>(z.data()),z.size(),g) && art::read_page(g.data(),g.size(),0,page)?art::places_in(page):0u;
}
static void warm() {   // after the edits are in: the writings are ready before anybody looks
    if(!on)return;
    const sedit::World w=game_world();unsigned n=0;
    for(unsigned id=1;id<=sedit::last_tactic();id=sedit::next_tactic(id)) {
        const sedit::TacticArt &a=sedit::tactic_arts()[id];if(!renamed(id) && !a.letter && !a.cut && !a.face)continue;
        if(sedit::shaped_tactic(id) || cut_of(id) || by_face(id)) {if(const Pick p=letter_of(id,true))letters_of(p);++n;}
    }
    if(n)editor_log("scenario_editor_tactic_art_warm",n,0);
}
// ---- the calls
using NodeFn=void(__fastcall *)(Obj,int,int,int,Obj,int,int,int);using EntryFn=int(__fastcall *)(Obj,int,int);using SpriteFn=void *(__fastcall *)(Obj,Obj,int,int,const char *,int,int);
using CountFn=int(__fastcall *)(Obj,int,char);
static NodeFn next_cut[5],next_row;static EntryFn next_entry;static SpriteFn next_sprite;static CountFn next_count;
template<unsigned N> static void __fastcall hook_cut(Obj nodes,int place,int kind,int number,Obj screen,int a,int b,int c) {
    const Pick p=cut_of(id_of(screen?pointer(screen,0x178):nullptr));
    if(p) {static unsigned told;if(told<12) {++told;editor_log("scenario_editor_cut_shown",static_cast<unsigned>(kind)<<16|static_cast<unsigned>(number),static_cast<unsigned>(p.kind)<<16|static_cast<unsigned>(p.number));}}
    next_cut[N](nodes,place,p?p.kind:kind,p?p.number:number,screen,a,b,c);
#ifndef NO_RUNTIME_LOG
    if(p && pages && next_entry) {const int e=next_entry(pages,p.kind,p.number);tell_shown("scenario_editor_cut_made",p,e>0 && pointer(pages,0x178) && pointer(pointer(pages,0x178),8u*static_cast<unsigned>(e)));}
#endif
}
static unsigned row_tactic;   // hook_icon (scenario_editor_people_hooks.inl): the tactic of the row that is being filled, game UI thread
static void __fastcall hook_row(Obj nodes,int place,int kind,int number,Obj screen,int a,int b,int c) {
    const Pick p=letter_of(row_tactic,false);next_row(nodes,place,p?p.kind:kind,p?p.number:number,screen,a,b,c);
}
static Pick big;static unsigned big_id;   // the writing on its way: the two calls of 36C670 have to say the same
static int __fastcall hook_count(Obj name,int most,char how) {   // letters of the name: 2, 3 or 4 have a layout, with any other the writing does not come
    const int n=next_count(name,most,how);big_id=name?id_of(name-0x10):0u;big=letter_of(big_id,true);
    if(!big_id || !big)return n;
    const int has=static_cast<int>(letters_of(big));
#ifndef NO_RUNTIME_LOG
    {static unsigned told;if(told<40) {++told;editor_log("scenario_editor_letter_places",static_cast<unsigned>(big.kind)<<16|static_cast<unsigned>(big.number),static_cast<unsigned>(has)<<8|static_cast<unsigned>(n&255));}}
#endif
    return std::max(2,std::min(4,has?has:n));
}
static bool asked_for(int number) {return static_cast<unsigned>(number)==big_id || (sedit::our_tactic(big_id) && static_cast<unsigned>(number)==sedit::stored_tactic(big_id));}   // the package answers 22FB30 there with the number of the original one of ours was made after
static int __fastcall hook_entry(Obj manager,int kind,int number) {pages=manager;return big && asked_for(number)?next_entry(manager,big.kind,big.number):next_entry(manager,kind,number);}
static void *__fastcall hook_sprite(Obj manager,Obj context,int kind,int number,const char *name,int a,int page) {
    if(!big || !asked_for(number))return next_sprite(manager,context,kind,number,name,a,page);
    const Pick p=big;big=Pick{};void *const made=next_sprite(manager,context,p.kind,p.number,name,a,p.kind==KindLetter?page:0);
#ifndef NO_RUNTIME_LOG
    tell_shown("scenario_editor_letter_shown",p,made!=nullptr);   // 0 = the grey box stays
#endif
    return made;
}
static void install() {
    struct Site {unsigned site,target;void *fn;void **next;};
    const Site s[]={{GA_36C138,GA_932D40,reinterpret_cast<void *>(&hook_cut<0>),reinterpret_cast<void **>(&next_cut[0])},
        {GA_36C2BA,GA_932D40,reinterpret_cast<void *>(&hook_cut<1>),reinterpret_cast<void **>(&next_cut[1])},
        {GA_36C3F8,GA_932D40,reinterpret_cast<void *>(&hook_cut<2>),reinterpret_cast<void **>(&next_cut[2])},
        {GA_36C4F2,GA_932D40,reinterpret_cast<void *>(&hook_cut<3>),reinterpret_cast<void **>(&next_cut[3])},
        {GA_36C5AC,GA_932D40,reinterpret_cast<void *>(&hook_cut<4>),reinterpret_cast<void **>(&next_cut[4])},
        {GA_1B62F8,GA_932D40,reinterpret_cast<void *>(&hook_row),reinterpret_cast<void **>(&next_row)},
        {GA_36C6B6,GA_AC4B30,reinterpret_cast<void *>(&hook_count),reinterpret_cast<void **>(&next_count)},{GA_36C7ED,GA_8AA550,reinterpret_cast<void *>(&hook_entry),reinterpret_cast<void **>(&next_entry)},
        {GA_36C839,GA_8AA920,reinterpret_cast<void *>(&hook_sprite),reinterpret_cast<void **>(&next_sprite)}};
    unsigned ok=0;const unsigned n=static_cast<unsigned>(sizeof(s)/sizeof(s[0]));for(const Site &x:s)if(!GA(x.site) || !GA(x.target)) {editor_log("scenario_editor_tactic_art_unresolved",x.site,0);return;}
    for(const Site &x:s) {*x.next=image+GA(x.target);ok+=layout->hook_call(Owner,GA(x.site),GA(x.target),x.fn,x.next,LAYOUT_CHAIN_OK|LAYOUT_ALL_OR_NONE)>0;}
    on=ok==n;editor_log("scenario_editor_tactic_art_init",ok,n);
    if(!on || !GA(GA_13B77F8) || !GA(GA_36BF30) || !GA(GA_36BF8C) || !GA(GA_2C5FA0))return;   // audit1226-13: two places of their own; without them a new tactic without a picture is short, as before
    next_screen=reinterpret_cast<ScreenFn>(image+GA(GA_36BF30));next_person=reinterpret_cast<PersonFn>(image+GA(GA_2C5FA0));
    const bool screen=layout->hook_vtable(FaceOwner,GA(GA_13B77F8)+0x188,GA(GA_36BF30),reinterpret_cast<void *>(&hook_screen),reinterpret_cast<void **>(&next_screen),LAYOUT_CHAIN_OK|LAYOUT_ALL_OR_NONE)>0;
    const bool person=layout->hook_call(FaceOwner,GA(GA_36BF8C),GA(GA_2C5FA0),reinterpret_cast<void *>(&hook_person),reinterpret_cast<void **>(&next_person),LAYOUT_CHAIN_OK|LAYOUT_ALL_OR_NONE)>0;
    face_on=screen && person;editor_log("scenario_editor_tactic_face_init",(screen?1u:0u)+(person?1u:0u),2);
}
// ---- for the editor: a picture file of the player's becomes a picture number (0 = `why` says what is wrong)
static std::wstring folder() {return data_folder(L"그림");}
static void open_folder() {   // in the Explorer, for the player to put pictures in
#ifndef SEDIT_HARNESS
    using Run=HINSTANCE(WINAPI *)(HWND,LPCWSTR,LPCWSTR,LPCWSTR,LPCWSTR,INT);
    HMODULE shell=LoadLibraryExW(L"shell32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);const auto run=shell?reinterpret_cast<Run>(reinterpret_cast<void *>(GetProcAddress(shell,"ShellExecuteW"))):nullptr;
    if(run)run(nullptr,L"open",folder().c_str(),nullptr,nullptr,SW_SHOWNORMAL);
#endif
}
static uint32_t from_file(const std::wstring &path,bool writing,size_t letters,std::wstring &why) {
    art::Image m;if(!art::load(path,m)) {why=L"그림 파일을 읽지 못했습니다. PNG나 JPG 파일인지 확인하세요.";return 0;}
    const art::Parts p=writing?art::writing_parts(m,letters):art::cut_parts(m);if(!p.good()) {why=L"그림이 비어 있거나 바꾸지 못했습니다.";return 0;}
    return share::keep_made(p.large,p.small_,std::string(),&why);
}
}
