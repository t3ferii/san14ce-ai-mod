// Scenario editor, te1223: what the original does to new traits and new officers after the edits are in, the texts it shows, voice samples.
// Own Layout owners: a refused hook leaves the rest of the editor alone. Included by scenario_editor_dll.cpp after hook_save. Game UI thread.
namespace people {
constexpr const char *TraitOwner="scenario_editor_new_traits",*OfficerOwner="scenario_editor_new_officers",*TextOwner="scenario_editor_texts";
struct Site {unsigned site,target;void *fn;void **next;bool jump;};
static bool put(const char *owner,Site *s,unsigned n) {
    for(unsigned i=0;i<n;++i)if(!GA(s[i].site) || !GA(s[i].target))return false;
    unsigned ok=0;
    for(unsigned i=0;i<n;++i) {
        *s[i].next=image+GA(s[i].target);
        const int h=(s[i].jump?layout->hook_jump:layout->hook_call)(owner,GA(s[i].site),GA(s[i].target),s[i].fn,s[i].next,LAYOUT_CHAIN_OK|LAYOUT_ALL_OR_NONE);
        ok+=h>0;
    }
    editor_log("scenario_editor_people_hooks",ok|(n<<16),static_cast<unsigned>(owner[strlen(owner)-1]));
    return ok==n;
}
// ---- new traits (256..355). 206860 gives every one of them colour 5 and its own 자기 부대 포함, at the end of a new game's 2067E0 (which has just
// put the player's own new traits in) and in the rebuild after a load. What the edits say is written again behind it.
using SettleFn=void(__fastcall *)(Obj);
static SettleFn next_new,next_loaded;
static void write_traits(bool all) {
    const sedit::World w=game_world();unsigned n=0;
    for(const sedit::Op &o:edit::current.ops) {
        if(!sedit::new_trait_number(o.a) || sedit::extra_number(o.a))continue;   // traits1227: 206860 does not know ours
        if(o.kind==sedit::OpKind::TraitDef && (all || sedit::load_level(o)))n+=sedit::apply_trait_def(w,o);
        else if(o.kind==sedit::OpKind::TraitName && all)n+=sedit::apply_trait_name(w,o);
        else if(o.kind==sedit::OpKind::TraitShip || o.kind==sedit::OpKind::TraitForm)sedit::light_form_trait(w,o.a);   // ships1226
    }
    if(all)fixdefs::apply_descs(w,edit::current);
    if(n)editor_log("scenario_editor_new_traits",n,all?1u:0u);
}
static void __fastcall hook_settle_new(Obj world) {
    next_new(world);tactic_art::warm();EditGuard guard;
    // the edits may give a new trait what 206860 reads (효과, 조건): written first, settled again, then what 206860 took over
    bool any=false;for(const sedit::Op &o:edit::current.ops)any=any || ((o.kind==sedit::OpKind::TraitDef || o.kind==sedit::OpKind::TraitShip || o.kind==sedit::OpKind::TraitForm) && sedit::new_trait_number(o.a) && !sedit::extra_number(o.a));
    if(!any)return;
    write_traits(true);next_new(world);write_traits(false);
}
static void __fastcall hook_settle_loaded(Obj world) {next_loaded(world);tactic_art::warm();EditGuard guard;write_traits(false);}
// ---- new officers (3001..3150). The original treats this range as the ones the player made: it empties them at the start of a new game and
// moves them on the 무장 설정 screen. Every place that lists them asks 20EDE0, the emptying is 2063B0; both read the number table, so
// the entries of the officers the edits made are out of it while they run. An officer of ours stays what the scenario says, like any other.
struct Hidden {
    std::vector<std::pair<Obj *,Obj>> kept;
    Hidden() {
        EditGuard guard;Obj root=game_world().root;if(!root)return;
        for(const sedit::Op &o:edit::current.ops)if(o.kind==sedit::OpKind::PersonNew) {
            Obj *at=reinterpret_cast<Obj *>(root+sedit::off::PersonNumbers+static_cast<size_t>(o.a)*8);
            if(*at && sedit::person_number(*at)==o.a) {kept.push_back({at,*at});*at=nullptr;}
        }
    }
    ~Hidden() {for(const auto &k:kept)*k.first=k.second;}
    Hidden(const Hidden &)=delete;Hidden &operator=(const Hidden &)=delete;
};
using ListFn=void(__fastcall *)(Obj);using FillFn=void(__fastcall *)(Obj,Obj,unsigned);
static ListFn next_empty;static FillFn next_fill;static ListFn next_list[9];
static void __fastcall hook_empty(Obj manager) {const Hidden h;next_empty(manager);if(!h.kept.empty())editor_log("scenario_editor_new_officers_kept",static_cast<unsigned>(h.kept.size()),0);}
static void __fastcall hook_fill(Obj manager,Obj from,unsigned number) {   // in a game the numbers do not meet (place_numbers); in an edit session the scenario's officer stands
    {EditGuard guard;for(const sedit::Op &o:edit::current.ops)if(o.kind==sedit::OpKind::PersonNew && o.a==(number&0xFFFFu))return;}
    next_fill(manager,from,number);
}
template<unsigned N> static void __fastcall hook_list(Obj out) {const Hidden h;next_list[N](out);}
// The numbers the player's own new traits and officers hold in this new game (208DD0: officers +8 .. +0x4B8, traits +0xB4E18 .. +0xB5138).
static bool players_own(unsigned kind,uint32_t v) {
    if(!GA(GA_208DD0))return false;
    Obj m=fn<Obj(__fastcall *)()>(GA_208DD0)();if(!m)return false;
    const bool trait=kind==sedit::NumberTrait;
    const bool room=officer_room::on;   // new1224-1: the longer list
    for(unsigned at=trait?0xB4E18u:room?officer_room::kList:8u,end=trait?0xB5138u:room?officer_room::kManagerNew:0x4B8u;at<end;at+=8) {
        Obj e=pointer(m,at);if(!e || sedit::field<uint16_t>(e,trait?10u:8u)!=v)continue;
        if(reinterpret_cast<int(__fastcall *)(Obj)>(vslot(e,trait?0x10u:8u))(e))return true;
    }
    return false;
}
// map1224-42..47: who those are (scenario_share.h). Officer record: 성 +0xC, 명 +0x12, 자 +0x18, 성별 +0x4A, 생년 +0x4C; trait record: 이름 +0xC, 조건 +0x38..+0x44, 효과 +0x48..+0x4E.
template<class F> static void each_own(unsigned kind,F f) {   // f(number, tag)
    if(!GA(GA_208DD0) || (kind!=sedit::NumberTrait && kind!=sedit::NumberPerson))return;
    Obj m=fn<Obj(__fastcall *)()>(GA_208DD0)();if(!m)return;
    const bool trait=kind==sedit::NumberTrait,room=officer_room::on;
    for(unsigned at=trait?0xB4E18u:room?officer_room::kList:8u,end=trait?0xB5138u:room?officer_room::kManagerNew:0x4B8u;at<end;at+=8) {
        Obj e=pointer(m,at);if(!e || !reinterpret_cast<int(__fastcall *)(Obj)>(vslot(e,trait?0x10u:8u))(e))continue;
        if(trait) {
            const int32_t v[8]={sedit::field<uint8_t>(e,0x38),sedit::field<int32_t>(e,0x3C),sedit::field<uint8_t>(e,0x40),sedit::field<int32_t>(e,0x44),sedit::field<uint8_t>(e,0x48),sedit::field<int16_t>(e,0x4A),sedit::field<uint8_t>(e,0x4C),sedit::field<int16_t>(e,0x4E)};
            f(sedit::field<uint16_t>(e,10),sedit::trait_tag(sedit::wide_units(e+0xC,sedit::off::TraitNameChars+1),v));
        } else f(sedit::field<uint16_t>(e,8),sedit::officer_tag(sedit::wide_units(e+0xC,3),sedit::wide_units(e+0x12,3),sedit::wide_units(e+0x18,3),sedit::field<uint8_t>(e,0x4A),sedit::field<uint16_t>(e,0x4C)));
    }
}
#ifdef SEDIT_HARNESS
static std::vector<std::vector<uint8_t>> harness_records;
#endif
static void each_own_record(const std::function<void(const uint8_t *,size_t)> &f) {   // audit1226-31: the whole record of every officer he has registered, without its first 8 bytes; f(bytes, how many)
#ifdef SEDIT_HARNESS
    for(const auto &r:harness_records)f(r.data(),r.size());
#else
    if(!GA(GA_208DD0))return;
    Obj m=fn<Obj(__fastcall *)()>(GA_208DD0)();if(!m)return;
    for(unsigned at=officer_room::on?officer_room::kList:8u,end=officer_room::on?officer_room::kManagerNew:0x4B8u;at<end;at+=8)
        if(Obj e=pointer(m,at))if(reinterpret_cast<int(__fastcall *)(Obj)>(vslot(e,8u))(e))f(e+8,officer_room::kRecord-8);
#endif
}
static uint32_t own_tag(unsigned kind,uint32_t number) {uint32_t t=0;each_own(kind,[&](uint32_t n,uint32_t tag) {if(n==number)t=tag;});return t;}
static uint32_t own_number(unsigned kind,uint32_t tag) {uint32_t v=0;if(tag)each_own(kind,[&](uint32_t n,uint32_t t) {if(!v && t==tag)v=n;});return v;}
// The scenario's stand in every case (push): an officer of the player's list whose place one of them needs does not appear in this game, his list is not touched.
static unsigned place_numbers(std::vector<sedit::Op> &ops,sedit::Numbers &n) {
    unsigned lost=0;
    for(const unsigned kind:{static_cast<unsigned>(sedit::NumberTrait),static_cast<unsigned>(sedit::NumberPerson)}) {
        const sedit::Tags tags=sedit::tags_of(ops,kind);
        lost+=sedit::place_numbers_of(ops,n,kind,&players_own,[](unsigned,uint32_t) {return false;},[&](unsigned k,uint32_t v) {return own_number(k,sedit::tag_at(tags,v));},true);
    }
    sedit::renumber(ops,n);
    if(!n.empty() || lost)editor_log("scenario_editor_numbers_moved",static_cast<unsigned>(n.trait.size()|(n.person.size()<<16)),lost);
    return lost;
}
static uint32_t random_tag() {
    static uint64_t s;if(!s) {LARGE_INTEGER q{};QueryPerformanceCounter(&q);FILETIME t{};GetSystemTimeAsFileTime(&t);s=static_cast<uint64_t>(q.QuadPart)*1099511628211ull^(static_cast<uint64_t>(t.dwHighDateTime)<<32|t.dwLowDateTime)^(static_cast<uint64_t>(GetCurrentProcessId())<<40);}
    s+=0x9E3779B97F4A7C15ull;uint64_t z=s;z=(z^(z>>30))*0xBF58476D1CE4E5B9ull;z=(z^(z>>27))*0x94D049BB133111EBull;return static_cast<uint32_t>(z^(z>>31));
}
static std::wstring own_story(unsigned number) {const wchar_t *s=GA(GA_30E0B0)?fn<const wchar_t *(__fastcall *)(unsigned)>(GA_30E0B0)(number):nullptr;return s?std::wstring(s):std::wstring();}
// Before a scenario or a preset is written: everything it names is in it, everything it made has its tag. Returns how many things of the player's own lists went in.
static unsigned complete(sedit::Scenario &s,const std::vector<sedit::Op> *tags) {
    const sedit::World w=game_world();sedit::drop_maps(s.edits.ops);
    if(tags)for(const sedit::Op &o:*tags)if(o.kind==sedit::OpKind::NumberTag)s.edits.put(o);   // a part of the list: give_tags throws out what it does not have
    if(std::any_of(s.edits.ops.begin(),s.edits.ops.end(),[](const sedit::Op &o) {return o.kind==sedit::OpKind::FaceBreath;})) {
        std::set<uint32_t> worn;sedit::each_person(w,[&](unsigned,uint8_t *p) {worn.insert(sedit::field<uint16_t>(p,0xA6));});
        sedit::drop_breath(s.edits.ops,[&](uint32_t f) {return worn.count(f)!=0;});
    }
    const unsigned n=sedit::embed_own(w,s.edits.ops,&own_story,&own_tag),given=sedit::give_tags(s.edits.ops,&random_tag,&share::tag_of);
    for(unsigned i=0;i<sedit::HeaderFaces;++i)s.face_tags[i]=s.faces[i]>=0?share::tag_of(static_cast<uint32_t>(s.faces[i])):0u;
    if(n || given)editor_log("scenario_editor_embedded",n,given);
    return n;
}
static void seal(uint8_t *p) {fn<void(__fastcall *)(Obj)>(GA_22AE40)(p);fn<void(__fastcall *)(Obj)>(GA_22ADD0)(p);}
// ---- texts
static const wchar_t *written(uint32_t a,unsigned kind) {   // nullptr = nothing of ours; the pointer stays good (scenario_editor_text.h)
    EditGuard guard;const sedit::Op *o=edit::current.find_keyed(sedit::OpKind::Text,a,kind);
    if(!o)return nullptr;
    const std::wstring &s=sedit::text_of(o->c);return s.empty()?nullptr:s.c_str();
}
using BioFn=const wchar_t *(__fastcall *)(unsigned);
static BioFn next_bio[3];
template<unsigned N> static const wchar_t *__fastcall hook_bio(unsigned number) {const wchar_t *s=written(number&0xFFFFu,sedit::TextBio);return s?s:next_bio[N](number);}
static const wchar_t *__cdecl tactic_text(unsigned id) {return written(id,sedit::TextTacticDesc);}
static const wchar_t *__cdecl officer_text(unsigned number) {return written(number,sedit::TextBio);}
// A number the original left empty has no picture and no writing of its own: scenario_editor_tactic_art.inl says whether it comes big (169B60), and the list shows the
// icon of the tactic chosen for it (1BD410 -> 1B61E0 takes the tactic for its icon only). One of ours (traits1227-9) is to the original what it was made after.
using OwnFn=uint64_t(__fastcall *)(Obj);using IconFn=void(__fastcall *)(Obj,Obj,Obj);
static OwnFn next_own;static IconFn next_icon;
static uint64_t __fastcall hook_own(Obj tactic) {
    const unsigned id=tactic_art::id_of(tactic);const tactic_art::Scene s=tactic_art::scene_of(id);
    return s==tactic_art::SceneBig?1u:s==tactic_art::SceneShort || (id && sedit::spare_tactic(id))?0u:next_own(tactic);
}
static void __fastcall hook_icon(Obj row,Obj tactic,Obj list) {
    const unsigned id=tactic_art::id_of(tactic),look=id?sedit::tactic_looks()[id]:0u;Obj shown=look && !(tactic_art::on && tactic_art::letter_of(id,false))?sedit::tactic_at(game_world(),look):nullptr;
    tactic_art::row_tactic=id;next_icon(row,shown?shown:tactic,list);tactic_art::row_tactic=0;
}
// ---- 「들어 보기」: the sample of the original's own 신무장 screen (62FC00: 404F80(sound, voice, 0x21, 0)); an officer's own voice speaks its first
// line (406A80: 405080(sound, own voice, 0x20)). What is already speaking goes on, as there.
static bool hear(unsigned voice,unsigned own) {
    if(!image || !GA(GA_404F80) || !GA(GA_405080) || !GA(GA_27D5718))return false;
    Obj sound=*reinterpret_cast<Obj *>(image+GA(GA_27D5718));if(!sound)return false;
    if(own>=sedit::OwnVoiceMin)return fn<uint64_t(__fastcall *)(Obj,unsigned,unsigned)>(GA_405080)(sound+0x1290,own,0x20)!=0;
    return fn<uint64_t(__fastcall *)(Obj,int,int,int)>(GA_404F80)(sound+0x1290,static_cast<int>(voice),0x21,0)!=0;
}
#define SEDIT_FN(f) reinterpret_cast<void *>(f)
#define SEDIT_NEXT(p) reinterpret_cast<void **>(p)
static void install() {
    Site t[]={{GA_206855,GA_206860,SEDIT_FN(&hook_settle_new),SEDIT_NEXT(&next_new),true},{GA_332621,GA_206860,SEDIT_FN(&hook_settle_loaded),SEDIT_NEXT(&next_loaded),false}};
    traits_on=layout->size>=offsetof(San14LayoutApiV1,hook_jump)+sizeof(void *) && layout->hook_jump && put(TraitOwner,t,2);
    Site p[]={{GA_206772,GA_2063B0,SEDIT_FN(&hook_empty),SEDIT_NEXT(&next_empty),false},{GA_2067B5,GA_20BBC0,SEDIT_FN(&hook_fill),SEDIT_NEXT(&next_fill),false},
        {GA_206B44,GA_20EDE0,SEDIT_FN(&hook_list<0>),SEDIT_NEXT(&next_list[0]),false},{GA_20E834,GA_20EDE0,SEDIT_FN(&hook_list<1>),SEDIT_NEXT(&next_list[1]),false},
        {GA_20E9FA,GA_20EDE0,SEDIT_FN(&hook_list<2>),SEDIT_NEXT(&next_list[2]),false},{GA_2194B4,GA_20EDE0,SEDIT_FN(&hook_list<3>),SEDIT_NEXT(&next_list[3]),false},
        {GA_219755,GA_20EDE0,SEDIT_FN(&hook_list<4>),SEDIT_NEXT(&next_list[4]),false},{GA_494938,GA_20EDE0,SEDIT_FN(&hook_list<5>),SEDIT_NEXT(&next_list[5]),false},
        {GA_51749F,GA_20EDE0,SEDIT_FN(&hook_list<6>),SEDIT_NEXT(&next_list[6]),false},{GA_5D4310,GA_20EDE0,SEDIT_FN(&hook_list<7>),SEDIT_NEXT(&next_list[7]),false},
        {GA_616077,GA_20EDE0,SEDIT_FN(&hook_list<8>),SEDIT_NEXT(&next_list[8]),false}};
    officers_on=GA(GA_22AE40) && GA(GA_22ADD0) && GA(GA_208DD0) && put(OfficerOwner,p,static_cast<unsigned>(sizeof(p)/sizeof(p[0])));
    if(officers_on)sedit::seal_person=&seal;
    Site x[]={{GA_65545F,GA_30E0B0,SEDIT_FN(&hook_bio<0>),SEDIT_NEXT(&next_bio[0]),false},{GA_6708EF,GA_30E0B0,SEDIT_FN(&hook_bio<1>),SEDIT_NEXT(&next_bio[1]),false},
        {GA_90BADB,GA_30E0B0,SEDIT_FN(&hook_bio<2>),SEDIT_NEXT(&next_bio[2]),false},{GA_169BA5,GA_235090,SEDIT_FN(&hook_own),SEDIT_NEXT(&next_own),false},
        {GA_1BD45B,GA_1B61E0,SEDIT_FN(&hook_icon),SEDIT_NEXT(&next_icon),false}};
    texts_on=put(TextOwner,x,static_cast<unsigned>(sizeof(x)/sizeof(x[0])));
}
}
