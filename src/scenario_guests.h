#pragma once
#include <functional>
// edui1227-34 (user 2026-12-27 「다른 시나리오마다 그림을 다르게 쓰는 편집 무장들을 가져올 수 있게 (세력이나 명품 그런거 빼고 재야 상태로 능력치 얼굴 전법 개성? 무장 데이터 있잖아 )」):
// officers of another scenario come here as new officers. Whoever stands on their number here stays as he is: a guest gets a number of his own.
// Traits and tactics go by their names: one that is called the same here is taken as it is here, another one gets a free number. Nothing that stands here is written over.
// Included by scenario_editor_model.h; pure functions, the DLL shows the officers and runs the list (scenario_editor_guest_page.inl).
namespace sedit {
struct Guest {
    unsigned number=0;bool made=false,pictured=false;   // number, made: in the scenario he comes from; pictured: a picture of the player's, or another one than the original game gives him
    std::wstring name[3],bio;                           // 성, 이름, 자
    std::map<unsigned,uint32_t> value;                  // person_field -> value; of a made one only what was set
    uint32_t picture=0,tag=0;                           // the tag of his picture (0 = one the game has), who he is
    std::wstring called() const {return name[0]+name[1];}
    uint32_t get(unsigned f,uint32_t none=0) const {const auto i=value.find(f);return i==value.end()?none:i->second;}
};
inline uint32_t guest_tag(const Guest &g) {   // the same man of two files is one: his number, name, picture and what he can do
    std::string s=std::to_string(g.number);for(const std::wstring &n:g.name)for(const wchar_t c:n) {s+=' ';s+=std::to_string(static_cast<unsigned>(c));}
    s+=" p"+std::to_string(g.picture?g.picture:g.get(FieldFace));for(unsigned k=0;k<5;++k)s+=" "+std::to_string(g.get(FieldStat+k));
    const uint32_t t=tag_hash(s.data(),s.size());return t?t:1u;
}
inline bool guest_differs(const Guest &a,const Guest &b) {   // another man for the player: his name, his picture, what he can do. The order of his traits is not (edui1227-22 puts them in order)
    for(unsigned k=0;k<3;++k)if(a.name[k]!=b.name[k])return true;
    for(unsigned k=0;k<5;++k)if(a.get(FieldStat+k)!=b.get(FieldStat+k))return true;
    if(a.get(FieldFace)!=b.get(FieldFace))return true;
    const auto held=[](const Guest &g,unsigned from,unsigned slots) {std::set<uint32_t> s;for(unsigned k=0;k<slots;++k)if(const uint32_t v=g.get(from+k))s.insert(v);return s;};
    return held(a,FieldTrait,TraitSlots)!=held(b,FieldTrait,TraitSlots) || held(a,FieldTactic,TacticSlots)!=held(b,FieldTactic,TacticSlots);
}
inline std::map<unsigned,Guest> guest_rows(const std::string &body) {   // every officer of a scenario's body
    using namespace seat_body;static const struct {size_t from;unsigned most;} names[3]={{0,7},{0x0E,7},{0x1C,3}};
    std::map<unsigned,Guest> all;Place t;if(!places(body,t))return all;
    for(size_t k=0;k<PersonRows;++k) {
        const size_t at=PersonAt+k*PersonRow;Guest g;g.number=u16(body,at+0x96);if(!person_number_ok(g.number))continue;
        for(unsigned i=0;i<3;++i)g.name[i]=words(body,at+names[i].from,names[i].most);
        for(const Field &f:fields())if(copied_field(f.id))g.value[f.id]=value(body,at,f);
        all[g.number]=std::move(g);
    }
    return all;
}
// The officers a scenario made or changed. mine / original = the body of its file with and without what its maker changed there, unpacked.
inline std::vector<Guest> guests_of(const std::vector<Op> &ops,const std::string &mine,const std::string &original) {
    std::map<unsigned,Guest> all,was;if(mine.size()==original.size()) {all=guest_rows(mine);was=guest_rows(original);}
    for(const Op &o:ops)if(o.kind==OpKind::PersonNew) {Guest g;g.number=o.a;g.made=true;all[o.a]=std::move(g);}
    for(const Op &o:ops) {
        const auto i=all.find(o.a);if(i==all.end() || !op_valid(o))continue;
        if(o.kind==OpKind::PersonFieldSet && copied_field(o.b))i->second.value[o.b]=o.c;
        else if(o.kind==OpKind::Text && o.b==TextBio)i->second.bio=text_of(o.c);
        else if(o.kind==OpKind::Text && officer_text(o.b))i->second.name[o.b-TextSurname]=text_of(o.c);
    }
    const Tags pictures=tags_of(ops,NumberFace),people=tags_of(ops,NumberPerson);std::vector<Guest> out;
    for(auto &e:all) {
        Guest &g=e.second;const auto old=was.find(e.first);if(g.called().empty() || (!g.made && (old==was.end() || !guest_differs(g,old->second))))continue;
        const uint32_t f=g.get(FieldFace);g.picture=own_face_number(f)?tag_at(pictures,f):0u;g.pictured=f && f!=FaceNone && (own_face_number(f) || (!g.made && old->second.get(FieldFace)!=f));
        g.tag=g.made?tag_at(people,e.first):0u;if(!g.tag)g.tag=guest_tag(g);
        out.push_back(std::move(g));
    }
    std::stable_sort(out.begin(),out.end(),[](const Guest &a,const Guest &b) {const auto rank=[](const Guest &g) {return g.picture?(g.made?0u:1u):g.made?2u:g.pictured?3u:4u;};return rank(a)<rank(b);});
    return out;
}
// ---- what this scenario answers. The free numbers: the first one is given first.
struct GuestHost {
    std::function<std::wstring(unsigned)> trait_here,tactic_here,policy_here,trait_was,tactic_was,policy_was;   // the name here now ("" = nothing stands there), the name the game itself gives it
    std::function<uint32_t(unsigned,unsigned)> trait_value,tactic_value,policy_value;               // what the game itself has in a field of it
    std::function<uint32_t(unsigned)> color_here;                                        // the TraitFieldColor of a trait here
    std::vector<unsigned> people,traits,tactics,extras,policies;uint32_t every_form=2;bool colors=true;
    Tags trait_tags,tactic_tags;                                                         // who each made one here is (NumberTag of the edits here); empty = told apart by name alone
};
inline GuestHost guest_host(const World &w) {   // as the world on the screen has it; the DLL puts the game's own definitions in when it kept them
    GuestHost h;
    h.trait_here=[w](unsigned id) {return trait_at(w,id) && (!new_trait_number(id) || trait_in_use(w,id))?trait_name(w,id):std::wstring();};
    h.tactic_here=[w](unsigned id) {return tactic_at(w,id) && (!made_tactic(id) || tactic_in_use(w,id))?tactic_name(w,id):std::wstring();};
    h.trait_was=[w](unsigned id) {return trait_name(w,id);};h.tactic_was=[w](unsigned id) {return tactic_name(w,id);};
    h.trait_value=[w](unsigned id,unsigned f) {uint8_t *t=trait_at(w,id);return t?static_cast<uint32_t>(read_trait_field(t,f)):0u;};h.tactic_value=[w](unsigned id,unsigned f) {return read_tactic(w,id,f);};
    h.color_here=[w](unsigned id) {uint8_t *t=trait_at(w,id);return t?static_cast<uint32_t>(read_trait_field(t,TraitFieldColor)):0u;};
    for(unsigned n=person_room.last_new;n>=FirstNewPerson;--n)if(new_person_slot(w,n) && !new_person_in_use(w,n))h.people.push_back(n);
    for(unsigned id=MaxTrait;id>=FirstNewTrait;--id)if(trait_at(w,id) && !trait_in_use(w,id))h.traits.push_back(id);   // from the end, away from the player's own
    for(unsigned id=FirstExtraTrait;id<=trait_room.last;++id)if(!extra_made(id) && !extra_in_use(id))h.extras.push_back(id);   // traits1227
    for(unsigned id=1;id<=last_tactic();id=next_tactic(id))if(made_tactic(id) && tactic_at(w,id) && !tactic_in_use(w,id))h.tactics.push_back(id);
    h.policy_here=[w](unsigned id) {return policy_at(w,id) && !(new_policy_place(id) && spare_policy(w,id))?policy_title(w,id):std::wstring();};h.policy_was=[w](unsigned id) {return policy_title(w,id);};
    h.policy_value=[w](unsigned id,unsigned f) {return read_policy(w,id,f);};
    for(unsigned id=1;id<=MaxPolicy;++id)if(new_policy_place(id) && policy_at(w,id) && spare_policy(w,id))h.policies.push_back(id);
    return h;
}
struct GuestPlan {
    std::vector<Op> ops;std::vector<std::pair<unsigned,unsigned>> came;                  // number there, number here
    std::vector<std::wstring> no_trait,no_tactic,no_policy,ships;unsigned traits=0,tactics=0,policies=0,lost=0;   // no place for them, a trait whose ship stays there, how many were added, values the editor does not take
};
namespace guest_plan_part {
inline std::wstring trait_word(const std::vector<Op> &ops,unsigned id,const GuestHost &h) {
    uint32_t pair[3]={};bool any=false;for(const Op &o:ops)if(o.kind==OpKind::TraitName && o.a==id && o.b<3) {pair[o.b]=o.c;any=true;}
    if(!any)return new_trait_number(id)?std::wstring():h.trait_was(id);
    std::wstring s;for(unsigned k=0;k<off::TraitNameChars && k<6;++k) {const uint32_t c=pair[k/2]>>(k%2*16)&0xFFFFu;if(!c)break;s+=static_cast<wchar_t>(c);}
    return s;
}
inline std::wstring text_word(const std::vector<Op> &ops,unsigned a,unsigned kind) {for(auto i=ops.rbegin();i!=ops.rend();++i)if(i->kind==OpKind::Text && i->a==a && i->b==kind)return text_of(i->c);return {};}
inline std::wstring tactic_word(const std::vector<Op> &ops,unsigned id,const GuestHost &h) {const std::wstring s=text_word(ops,id,TextTacticName);return !s.empty()?s:made_tactic(id)?std::wstring():h.tactic_was(id);}
// traits1227-9: which of the made ones here (numbers of one name, the lowest first) is theirs of the number id: the one that came from it before (its tag), else the one on
// its number, else the first. One that already stands for another of theirs, or came from another of theirs, is not it: two made ones may have one name and not hit alike.
inline unsigned same_here(const std::vector<unsigned> &named,unsigned id,const Tags &there,const Tags &here,std::set<unsigned> &taken) {
    const uint32_t mine=tag_at(there,id);unsigned best=0;
    for(const unsigned n:named) {
        if(taken.count(n))continue;
        const uint32_t t=tag_at(here,n);if(t && t==mine) {best=n;break;}
        if((!best || n==id) && !(t && std::any_of(there.begin(),there.end(),[&](const auto &x) {return x.second==t;})))best=n;
    }
    if(best)taken.insert(best);
    return best;
}
inline const Op *last(const std::vector<Op> &ops,OpKind kind,unsigned a,unsigned b) {for(auto i=ops.rbegin();i!=ops.rend();++i)if(i->kind==kind && i->a==a && i->b==b)return &*i;return nullptr;}
}
inline GuestPlan guest_plan(const std::vector<const Guest *> &who,const std::vector<Op> &ops,unsigned city,const GuestHost &h) {
    using namespace guest_plan_part;GuestPlan p;std::vector<Op> front,people;std::map<unsigned,unsigned> trait_to,tactic_to;std::map<unsigned,uint32_t> color;std::set<uint32_t> pictures;
    std::map<std::wstring,unsigned> traits_here,tactics_here;std::map<std::wstring,std::vector<unsigned>> made_traits,made_tactics;std::set<unsigned> traits_taken,tactics_taken;   // by name; the lowest number of one name. made: those somebody made alone
    for(unsigned id=last_trait();id;--id) {const std::wstring n=h.trait_here(id);if(!n.empty()) {traits_here[n]=id;if(id>=FirstNewTrait)made_traits[n].insert(made_traits[n].begin(),id);}}
    for(unsigned id=last_tactic();id;--id) {const std::wstring n=h.tactic_here(id);if(!n.empty()) {tactics_here[n]=id;if(made_tactic(id))made_tactics[n].insert(made_tactics[n].begin(),id);}}
    size_t next_trait=0,next_extra=0;std::vector<unsigned> free_tactics=h.tactics;const Tags trait_tags=tags_of(ops,NumberTrait),tactic_tags=tags_of(ops,NumberTactic),face_tags=tags_of(ops,NumberFace);
    const auto put=[&](std::vector<Op> &to,const Op &o) {if(op_valid(o))to.push_back(o);else ++p.lost;};
    const auto picture=[&](uint32_t v) {const uint32_t t=tag_at(face_tags,v);if(t)pictures.insert(v);return t!=0;};
    const auto trait=[&](unsigned id)->unsigned {
        const auto was=trait_to.find(id);if(was!=trait_to.end())return was->second;
        std::wstring name=trait_word(ops,id,h);if(name.empty() && extra_number(id))if(const Op *o=last(ops,OpKind::TraitDef,id,TraitFieldBase))if(o->c)name=trait_word(ops,o->c,h);   // nobody named it: it has the name of the one it was made after
        unsigned &to=trait_to[id];to=0;if(name.empty()) {++p.lost;return 0;}
        if(id<FirstNewTrait && h.trait_here(id)==name) {color[id]=h.color_here(id);return to=id;}
        // traits1227-9: one somebody made is looked for among those made here alone. A copy of 「연전」 that kept the name and hits harder is not the 「연전」 of the original
        if(id>=FirstNewTrait) {if(const unsigned n=same_here(made_traits[name],id,trait_tags,h.trait_tags,traits_taken)) {color[n]=h.color_here(n);return to=n;}}
        else {const auto same=traits_here.find(name);if(same!=traits_here.end()) {color[same->second]=h.color_here(same->second);return to=same->second;}}
        // traits1227: after one of the original it is one of ours when there is room for it: it keeps what the game does for the number of the original
        const auto said=[&](unsigned f) {return last(ops,OpKind::TraitDef,id,f);};
        unsigned base=id<256?id:0u;if(extra_number(id))if(const Op *o=said(TraitFieldBase))base=o->c;
        if(base && next_extra<h.extras.size())to=h.extras[next_extra++];
        else {base=0;to=next_trait<h.traits.size()?h.traits[next_trait++]:next_extra<h.extras.size()?h.extras[next_extra++]:0u;}
        if(!to) {p.no_trait.push_back(name);return 0;}
        if(id<FirstNewTrait)traits_here.emplace(name,to);++p.traits;
        if(extra_number(to))put(front,Op{OpKind::TraitDef,to,TraitFieldBase,base});
        for(const Op &o:trait_name_ops(to,name))put(front,o);
        const auto value=[&](unsigned f) {const Op *o=said(f);return o?o->c:id<256?h.trait_value(id,f):base?h.trait_value(base,f):f==0 || f==2 || f==TraitFieldColor?1u:0u;};
        for(unsigned f=0;f<TraitFieldBase;++f) {
            if((f==TraitFieldSelf || f==TraitFieldFlags) && !base)continue;   // the game sets these of the numbers from 256 on
            uint32_t v=value(f);
            if(f==TraitFieldFlags)v=(v&31u)|16u;
            if(f==1 && id<256 && (value(0)==9 || value(0)==10))v=3;   // the one range of the original's own traits (22DDF0); from 256 on it is this value
            if(f==TraitFieldColor) {if(!h.colors && !extra_number(to))continue;if(v>3)v=1;color[to]=v;}
            put(front,Op{OpKind::TraitDef,to,f,v});
        }
        {const std::wstring s=text_word(ops,id,TextTraitDesc);if(!s.empty())put(front,Op{OpKind::Text,to,TextTraitDesc,intern_text(s)});}
        if(const Op *o=last(ops,OpKind::TraitShow,id,0))if(o->c)put(front,Op{OpKind::TraitShow,to,0,o->c});
        for(const Op &o:ops)if((o.kind==OpKind::TraitShip || o.kind==OpKind::TraitForm) && o.a==id && o.c) {p.ships.push_back(name);break;}
        if(const uint32_t t=tag_at(trait_tags,id))put(front,Op{OpKind::NumberTag,NumberTrait,to,t});
        return to;
    };
    const auto tactic=[&](unsigned id)->unsigned {
        const auto was=tactic_to.find(id);if(was!=tactic_to.end())return was->second;
        std::wstring name=tactic_word(ops,id,h);if(name.empty() && our_tactic(id))if(const Op *o=last(ops,OpKind::TacticDef,id,TacticFieldBase))name=tactic_word(ops,o->c,h);   // nobody named it: it has the name of the one it was made after
        unsigned &to=tactic_to[id];to=0;if(name.empty()) {++p.lost;return 0;}
        if(made_tactic(id)) {if(const unsigned n=same_here(made_tactics[name],id,tactic_tags,h.tactic_tags,tactics_taken))return to=n;}
        else {if(h.tactic_here(id)==name)return to=id;const auto same=tactics_here.find(name);if(same!=tactics_here.end())return to=same->second;}
        const auto value=[&](unsigned f)->uint32_t {const Op *o=last(ops,OpKind::TacticDef,id,f);return o?o->c:0u;};
        const bool spare=made_tactic(id);unsigned like=!spare?id:our_tactic(id)?value(TacticFieldBase):value(TacticFieldLook);if(!like || like>MaxTactic || spare_tactic(like))like=1;   // the tactic of the original it is made after (base_for_copy)
        const bool shaped=own_shape(our_tactic(id)?like:id);   // a number of the 고유 kind for one of them, as 「새 전법」 gives it (free_tactic)
        auto at=shaped?std::find_if(free_tactics.begin(),free_tactics.end(),[](unsigned v){return own_shape(v) || our_tactic(v);}):free_tactics.begin();if(at==free_tactics.end())at=free_tactics.begin();
        if(at==free_tactics.end()) {p.no_tactic.push_back(name);return 0;}
        to=*at;free_tactics.erase(at);if(!spare)tactics_here.emplace(name,to);++p.tactics;
        if(our_tactic(to))put(front,Op{OpKind::TacticDef,to,TacticFieldBase,like});
        put(front,Op{OpKind::Text,to,TextTacticName,intern_text(name)});
        const auto said=[&](unsigned f) {const Op *o=last(ops,OpKind::TacticDef,id,f);return o?o->c:!our_tactic(id)?h.tactic_value(id,f):f<TacticFieldLook?h.tactic_value(like,f):0u;};
        for(unsigned f=0;f<TacticFieldBase;++f) {   // what tactic_from takes when a new one is made after another
            uint32_t v=said(f);
            if(f==TacticFieldUsable)v=1;
            else if(f==TacticFieldAbility)v=v==2?2:1;
            else if(f==TacticFieldWait)v=std::min<uint32_t>(v,TacticWaitMax);
            else if(f==TacticFieldMask) {v&=(1u<<22)-2;if(!v)v=h.every_form;}
            else if(f==TacticFieldFamily && !v)v=1;
            else if(f==TacticFieldLook) {if(!v && (!spare || our_tactic(id)))v=like;if(!v || spare_tactic(v))continue;}
            else if(f==TacticFieldCut) {if(!v && !said(TacticFieldCutFace) && (!spare || our_tactic(id)) && drawn_tactic(like))v=like;if(!v || spare_tactic(v))continue;}
            else if(f==TacticFieldCutFace) {if(!v || (own_face_number(v) && !picture(v)))continue;}
            else if(f==TacticFieldLetter) {if(!spare || !v || (own_face_number(v) && !picture(v)))v=LetterName;}   // another name: another writing
            put(front,Op{OpKind::TacticDef,to,f,v});
        }
        {const std::wstring s=text_word(ops,id,TextTacticDesc);if(!s.empty())put(front,Op{OpKind::Text,to,TextTacticDesc,intern_text(s)});}
        if(const uint32_t t=tag_at(tactic_tags,id))put(front,Op{OpKind::NumberTag,NumberTactic,to,t});
        return to;
    };
    // review1228: his 시정 policy, by its name too. The number alone was somebody else's policy here, or an empty place.
    std::map<unsigned,unsigned> policy_to;std::map<std::wstring,unsigned> policies_here;for(unsigned id=MaxPolicy;id;--id) {const std::wstring n=h.policy_here(id);if(!n.empty())policies_here[n]=id;}
    size_t next_policy=0;const Tags policy_tags=tags_of(ops,NumberPolicy);
    const auto policy=[&](unsigned id)->unsigned {
        const auto was=policy_to.find(id);if(was!=policy_to.end())return was->second;
        const bool made=new_policy_place(id);std::wstring name=text_word(ops,id,TextPolicyName);if(name.empty() && !made)name=h.policy_was(id);
        unsigned &to=policy_to[id];to=0;if(name.empty()) {if(made) {++p.lost;return 0;}return to=id;}
        if(h.policy_here(id)==name)return to=id;
        {const auto same=policies_here.find(name);if(same!=policies_here.end())return to=same->second;}
        if(next_policy>=h.policies.size()) {p.no_policy.push_back(name);return 0;}
        to=h.policies[next_policy++];policies_here[name]=to;++p.policies;put(front,Op{OpKind::Text,to,TextPolicyName,intern_text(name)});
        for(unsigned f=0;f<PolicyFields;++f) {const Op *o=last(ops,OpKind::PolicyDef,id,f);const uint32_t v=o?o->c:made?0u:h.policy_value(id,f);if(v || f>=PolicyEffects)put(front,Op{OpKind::PolicyDef,to,f,v});}
        if(const Op *o=last(ops,OpKind::PolicyTrait,id,0))if(const unsigned t=policy_trait_number(o->c))if(const unsigned here=trait(t))put(front,Op{OpKind::PolicyTrait,to,0,policy_trait_word(here,policy_trait_level(o->c))});
        {const std::wstring s=text_word(ops,id,TextPolicyDesc);if(!s.empty())put(front,Op{OpKind::Text,to,TextPolicyDesc,intern_text(s)});}
        if(const uint32_t t=tag_at(policy_tags,id))put(front,Op{OpKind::NumberTag,NumberPolicy,to,t});
        return to;
    };
    for(const Guest *g:who) {
        if(p.came.size()>=h.people.size())break;
        const unsigned id=h.people[p.came.size()];p.came.push_back({g->number,id});put(people,Op{OpKind::PersonNew,id,0,city});
        std::wstring name[3]={g->name[0],g->name[1],g->name[2]};if(name[0].empty())name[0].swap(name[1]);   // the game shows no name without the first box
        for(unsigned k=0;k<3;++k)put(people,Op{OpKind::Text,id,TextSurname+k,intern_text(name[k].substr(0,text_limit(TextSurname+k)))});
        if(!g->bio.empty())put(people,Op{OpKind::Text,id,TextBio,intern_text(g->bio.substr(0,text_limit(TextBio)))});
        TraitRow row{};unsigned n=0;for(unsigned k=0;k<TraitSlots;++k)if(const uint32_t t=g->get(FieldTrait+k))if(const unsigned to=trait(t))if(std::find(row.begin(),row.end(),to)==row.end())row[n++]=to;
        std::stable_sort(row.begin(),row.end(),[&](uint32_t a,uint32_t b) {const auto rank=[&](uint32_t t) {if(!t)return 4u;const auto c=color.find(t);const uint32_t v=c==color.end()?0u:c->second;return v==3?0u:v==1?1u:v==2?2u:3u;};return rank(a)<rank(b);});   // 황금, 파랑, 적색
        for(unsigned k=0;k<TraitSlots;++k)if(row[k])put(people,Op{OpKind::PersonFieldSet,id,FieldTrait+k,row[k]});
        std::vector<unsigned> arts;for(unsigned k=0;k<TacticSlots;++k)if(const uint32_t t=g->get(FieldTactic+k))if(const unsigned to=tactic(t))if(std::find(arts.begin(),arts.end(),to)==arts.end())arts.push_back(to);
        for(size_t k=0;k<arts.size();++k)put(people,Op{OpKind::PersonFieldSet,id,FieldTactic+static_cast<unsigned>(k),arts[k]});
        for(const auto &v:g->value) {
            if(v.first>=FieldTrait && v.first<FieldTactic+TacticSlots)continue;
            if(v.first==FieldFace) {if(!v.second || v.second==FaceNone)continue;if(own_face_number(v.second))picture(v.second);}   // without a tag: a picture of the player's own tool, the same number here
            if(v.first==FieldPolicy && v.second) {if(const unsigned to=policy(v.second))put(people,Op{OpKind::PersonFieldSet,id,FieldPolicy,to});continue;}
            put(people,Op{OpKind::PersonFieldSet,id,v.first,v.second});
        }
        put(people,Op{OpKind::NumberTag,NumberPerson,id,g->tag});
    }
    for(const uint32_t v:pictures)p.ops.push_back(Op{OpKind::NumberTag,NumberFace,v,tag_at(face_tags,v)});
    for(const Op &o:ops)if(o.kind==OpKind::FaceBreath && pictures.count(o.a))p.ops.push_back(o);   // breath1229: a face breathes there as it did here
    p.ops.insert(p.ops.end(),front.begin(),front.end());p.ops.insert(p.ops.end(),people.begin(),people.end());return p;
}
inline unsigned guest_here(const Tags &here,const Guest &g) {return number_with(here,g.tag);}   // his number when he came before
}
