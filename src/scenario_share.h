#pragma once
// map1224-42..47 (user 2026-12-24 「이 2개만 우리 공유폴더에 넣으면 작동하게」, 「상대 컴퓨터에 그 사용자료가 없어도 적용되게끔」): what makes a scenario stand on
// its own: the officers and traits the maker keeps in the game's own lists go into the file with the first save, everything the scenario made gets a tag
// (NumberTag), and where the file is opened each finds a place (docs/SCENARIO_SHARE_DESIGN.md). Pure functions; included by scenario_editor_model.h last.
namespace sedit {
inline uint32_t tag_hash(const void *data,size_t n,uint32_t h=2166136261u) {const uint8_t *p=static_cast<const uint8_t *>(data);while(n--)h=(h^*p++)*16777619u;return h?h:1u;}
inline uint32_t tag_text(const std::wstring &s,uint32_t h) {for(const wchar_t c:s) {const uint16_t u=static_cast<uint16_t>(c);h=tag_hash(&u,2,h);}const uint16_t end=0;return tag_hash(&end,2,h);}
// An officer of the game's own list is the same one on two PCs when these agree; the number he has there says nothing.
inline uint32_t officer_tag(const std::wstring &surname,const std::wstring &given,const std::wstring &style,unsigned gender,unsigned birth) {
    const uint16_t v[2]={static_cast<uint16_t>(gender),static_cast<uint16_t>(birth)};return tag_hash(v,4,tag_text(style,tag_text(given,tag_text(surname,2166136261u))));
}
inline uint32_t trait_tag(const std::wstring &name,const int32_t (&v)[8]) {return tag_hash(v,sizeof(v),tag_text(name,2166136261u));}   // conditions 0..3, effects 5..8
// ---- with the save: who the edits name and nobody in the list makes. `bio` = his story, `own` = the tag of the player's own officer or trait of that number (0 none).
inline std::set<uint32_t> named_not_made(const World &w,const std::vector<Op> &ops,unsigned kind) {
    const std::set<uint32_t> made=made_of(ops,kind);std::set<uint32_t> out;
    for(Op o:ops) {
        if(o.kind==OpKind::NumberTag || o.kind==OpKind::NumberMap)continue;
        each_number(o,[&](NumberKind k,uint32_t &v) {if(k==kind && !made.count(v) && (kind==NumberTrait?new_trait_number(v) && trait_in_use(w,v):new_person_number(v) && new_person_in_use(w,v)))out.insert(v);});
    }
    return out;
}
inline unsigned embed_town(const World &w,const std::vector<Op> &ops,uint8_t *p) {   // a city that stands before any edit of the list
    const auto good=[&](unsigned b) {return city_number(b) && base_at(w,b) && !makes_base(ops,b);};
    for(const unsigned b:{static_cast<unsigned>(field<uint16_t>(p,off::PersonLocation)),static_cast<unsigned>(field<uint16_t>(p,off::PersonHome))})if(good(b))return b;
    for(unsigned b=1;b<=LastCity;b=next_city(b))if(good(b))return b;
    return 0;
}
template<class B,class T> inline unsigned embed_own(const World &w,std::vector<Op> &ops,B bio,T own) {
    std::vector<Op> front,ties;unsigned n=0;
    const auto has=[&](OpKind k,uint32_t a,uint32_t b) {for(const Op &o:ops)if(o.kind==k && o.a==a && o.b==b)return true;return false;};
    const auto add=[&](std::vector<Op> &to,const Op &o) {if(op_valid(o) && !has(o.kind,o.a,o.b))to.push_back(o);};
    const std::set<uint32_t> people=named_not_made(w,ops,NumberPerson),made=made_of(ops,NumberPerson);std::set<uint32_t> done;
    for(const uint32_t v:people) {
        uint8_t *p=person_num(w,v);const unsigned town=p?embed_town(w,ops,p):0u;const Op o{OpKind::PersonNew,v,0,town};
        if(town && op_valid(o)) {front.push_back(o);done.insert(v);++n;}
    }
    for(const uint32_t v:done) {
        uint8_t *p=person_num(w,v);
        for(const unsigned k:{TextSurname,TextGiven,TextStyle})add(front,Op{OpKind::Text,v,k,intern_text(person_text(p,k))});
        {const std::wstring s=bio(v);if(!s.empty())add(front,Op{OpKind::Text,v,TextBio,intern_text(s.substr(0,text_limit(TextBio)))});}
        for(unsigned f=0;f<=FieldEnd;++f) {
            const PersonField *k=person_field(f);if(!k || f==FieldLoyalty || f==FieldPost || f==FieldGovernorFirst || f==FieldJoined || (f>=FieldMeritRank && f<=FieldMeritArea))continue;   // whom he serves is said by the edits
            uint32_t c=read_person_field(p,*k);if(f==FieldClan && new_person_number(c) && c!=v && !done.count(c) && !made.count(c))c=v;
            add(front,Op{OpKind::PersonFieldSet,v,f,c});
        }
        for(unsigned s=0;s<RelSlots;++s) {   // family of the maker's list that this scenario does not have stays out
            const uint32_t c=field<uint16_t>(p,relation_offset(s));if(!c || !person_number_ok(c) || (new_person_number(c) && !done.count(c) && !made.count(c)))continue;
            add(ties,Op{OpKind::PersonRelation,v,s,c});
        }
        const uint32_t t=own(NumberPerson,v);if(t)add(front,Op{OpKind::NumberTag,NumberPerson,v,t});
    }
    ops.insert(ops.begin(),front.begin(),front.end());
    size_t at=0;for(size_t i=0;i<ops.size();++i)if(ops[i].kind==OpKind::PersonNew)at=i+1;   // both ends of a tie have to be there
    ops.insert(ops.begin()+static_cast<std::ptrdiff_t>(at),ties.begin(),ties.end());
    front.clear();
    for(const uint32_t v:named_not_made(w,ops,NumberTrait)) {   // after the officers: theirs too
        uint8_t *t=trait_at(w,v);++n;
        for(const Op &o:trait_name_ops(v,trait_name(w,v)))add(front,o);
        for(unsigned f=0;f<TraitFields;++f)add(front,Op{OpKind::TraitDef,v,f,f==TraitFieldBase?trait_base(v):static_cast<uint32_t>(read_trait_field(t,f))});
        const std::wstring s=wide_units(t+off::TraitDesc,off::TraitDescChars+1);if(!s.empty())add(front,Op{OpKind::Text,v,TextTraitDesc,intern_text(s.substr(0,text_limit(TextTraitDesc)))});
        const uint32_t g=own(NumberTrait,v);if(g)add(front,Op{OpKind::NumberTag,NumberTrait,v,g});
    }
    ops.insert(ops.begin(),front.begin(),front.end());
    return n;
}
// Tags of what is not in the list any more go, what has none gets one. face(number) = the tag of the picture (0 = no picture is here: none).
template<class R,class F> inline unsigned give_tags(std::vector<Op> &ops,R random,F face) {
    unsigned n=0;
    for(unsigned kind=NumberTrait;kind<NumberKinds;++kind) {
        const std::set<uint32_t> made=made_of(ops,kind);std::set<uint32_t> tags;Tags have;
        for(size_t i=0;i<ops.size();) {
            if(ops[i].kind==OpKind::NumberTag && ops[i].a==kind && (!made.count(ops[i].b) || have.count(ops[i].b))) {ops.erase(ops.begin()+static_cast<std::ptrdiff_t>(i));continue;}
            if(ops[i].kind==OpKind::NumberTag && ops[i].a==kind) {have[ops[i].b]=ops[i].c;tags.insert(ops[i].c);}
            ++i;
        }
        for(const uint32_t v:made)if(!have.count(v)) {
            uint32_t t=0;if(kind==NumberFace)t=face(v);else do t=random();while(!t || tags.count(t));
            const Op o{OpKind::NumberTag,kind,v,t};if(t && op_valid(o)) {ops.push_back(o);tags.insert(t);++n;}
        }
    }
    return n;
}
// breath1229: how a face breathes goes with the face; what nobody in the game or the list wears any more would only bring its picture along. worn(number): somebody in the game has it.
template<class W> inline void drop_breath(std::vector<Op> &ops,W worn) {
    std::set<uint32_t> used;for(const Op &o:ops)if(picture_op(o))used.insert(o.c);
    ops.erase(std::remove_if(ops.begin(),ops.end(),[&](const Op &o) {return o.kind==OpKind::FaceBreath && !used.count(o.a) && !worn(o.a);}),ops.end());
}
inline void drop_maps(std::vector<Op> &ops) {ops.erase(std::remove_if(ops.begin(),ops.end(),[](const Op &o) {return o.kind==OpKind::NumberMap;}),ops.end());}   // the lines of a save
// ---- a preset put into the scenario on the screen (map1224-47: two presets made on the same numbers, or the same one twice). The list moves; false in `lost` = all found a place.
inline bool own_name(const std::vector<Op> &ops,unsigned kind,uint32_t v,const World &w) {   // lists from before the tags: the same number and the same name
    if(kind==NumberTrait) {
        uint32_t n[3]={0,0,0};bool any=false;for(const Op &o:ops)if(o.kind==OpKind::TraitName && o.a==v && o.b<3) {n[o.b]=o.c;any=true;}
        uint8_t *t=trait_at(w,v);return any && t && !memcmp(n,t+off::TraitName,10);
    }
    uint8_t *p=kind==NumberPerson?person_num(w,v):nullptr;if(!p)return false;
    bool any=false;for(const Op &o:ops)if(o.kind==OpKind::Text && o.a==v && officer_name_text(o.b)) {any=true;if(person_text(p,o.b)!=text_of(o.c))return false;}
    return any;
}
// What a list says of a formation of its own, without the places it stands in: from before the tags the very same words are the same one.
inline std::map<std::pair<unsigned,uint32_t>,std::wstring> form_said(const std::vector<Op> &ops,uint32_t id) {
    std::map<std::pair<unsigned,uint32_t>,std::wstring> s;const Tags pictures=tags_of(ops,NumberFace);   // a picture has another number on another PC
    for(const Op &o:ops)if(o.a==id && (o.kind==OpKind::FormBase || o.kind==OpKind::FormationDef || o.kind==OpKind::ShipDef || (o.kind==OpKind::Text && ship_text(o.b))))s[{static_cast<unsigned>(o.kind),o.b}]=o.kind==OpKind::Text?text_of(o.c):std::to_wstring(picture_op(o) && tag_at(pictures,o.c)?tag_at(pictures,o.c):o.c);
    return s;
}
using Without=std::vector<std::pair<unsigned,uint32_t>>;   // kind, number in the list: what found no place
template<class K> inline Numbers merge_numbers(const World &w,const std::vector<Op> &now,const std::vector<Op> &ops,K kingdom_free,unsigned &lost,Without *without=nullptr) {
    Numbers n;lost=0;
    for(unsigned kind=NumberTrait;kind<NumberKinds;++kind) {
        if(kind==NumberFace)continue;   // a picture has one number in the whole game (FaceBook)
        const std::set<uint32_t> here=made_of(now,kind);const Tags mine=tags_of(now,kind),theirs=tags_of(ops,kind);
        const auto taken=[&](unsigned,uint32_t v) {
            if(here.count(v))return true;
            switch(kind) {
            case NumberTrait:return trait_in_use(w,v);case NumberPerson:return new_person_in_use(w,v);case NumberTactic:return !made_tactic(v) || tactic_in_use(w,v);
            case NumberPolicy:return !spare_policy(w,v);case NumberForm:return form_there(form_rules(),v);default:return !kingdom_free(v);
            }
        };
        const auto home=[&](unsigned,uint32_t v)->uint32_t {
            const uint32_t t=tag_at(theirs,v);if(const uint32_t h=number_with(mine,t))return h;
            if(t && tag_at(mine,v))return 0;   // both are known, and they are two
            if(kind==NumberTrait || kind==NumberPerson)return own_name(ops,kind,v,w)?v:0u;
            if(kind==NumberForm) {const auto said=form_said(ops,v);for(const uint32_t h:here)if(!tag_at(mine,h) && form_said(now,h)==said)return h;return 0;}
            return 0;
        };
        std::set<uint32_t> none;lost+=place_numbers_of(ops,n,kind,taken,[](unsigned,uint32_t) {return false;},home,false,&none);
        if(without)for(const uint32_t v:none)without->push_back({kind,v});
    }
    return n;
}
// Before the numbers move: what found no place stays out with everything that names it (review1228). It kept its number, and that is somebody else's here.
template<class Out> inline void leave_out(std::vector<Op> &ops,const Without &without,Out out) {
    if(without.empty())return;
    ops.erase(std::remove_if(ops.begin(),ops.end(),[&](const Op &o) {
        for(const auto &v:without)if(names_number(o,static_cast<NumberKind>(v.first),v.second)) {out(o);return true;}
        return false;
    }),ops.end());
}
// ---- a save and the file it was made from: number in the file -> number in this game. The tag says who it is; a marker or a file from before them, the kept numbers.
inline Numbers known_numbers(const std::vector<Op> &mark,const std::vector<Op> &file) {
    Numbers n;const Numbers old=kept_numbers(mark);
    for(const unsigned kind:{static_cast<unsigned>(NumberTrait),static_cast<unsigned>(NumberPerson)}) {
        const Tags here=tags_of(mark,kind),there=tags_of(file,kind);const std::set<uint32_t> made=made_of(mark,kind);const auto &kept=old.of(kind);
        for(const uint32_t v:made_of(file,kind)) {
            const uint32_t t=tag_at(there,v);
            if(const uint32_t at=number_with(here,t)) {n.of(kind)[v]=at;continue;}
            const auto k=kept.find(v);const uint32_t at=k!=kept.end()?k->second:made.count(v)?v:0u;
            if(at && !(t && tag_at(here,at)))n.of(kind)[v]=at;
        }
    }
    {   // traits1227-9: the tactics from 256 on. One of the 22 stands under its own number in the officers' slots, in the file and in the save
        const Tags here=tags_of(mark,NumberTactic),there=tags_of(file,NumberTactic);const std::set<uint32_t> made=made_of(mark,NumberTactic);
        for(const uint32_t v:made_of(file,NumberTactic)) {
            if(!our_tactic(v)) {n.tactic[v]=v;continue;}
            const uint32_t t=tag_at(there,v);
            if(const uint32_t at=number_with(here,t);at && our_tactic(at))n.tactic[v]=at;else if(made.count(v) && !(t && tag_at(here,v)))n.tactic[v]=v;
        }
    }
    return n;
}
inline unsigned untagged(const std::vector<Op> &ops,unsigned kind) {   // artmix1226: after give_tags, what is used and has no tag (a picture that is not whole): it does not go into the file
    const Tags t=tags_of(ops,kind);unsigned n=0;for(const uint32_t v:made_of(ops,kind))n+=t.count(v)?0u:1u;return n;
}
// ---- pictures. One number per picture for the whole game, on every PC its own: FaceBook, kept in a file, so a save finds its pictures again.
struct FaceBook {
    std::map<uint32_t,uint32_t> at;   // number -> tag
    // same(number) = the player's own picture of that number is this very one; theirs(number) = the player has a picture of his own there. 0 = no number is left.
    template<class S,class T> uint32_t number_for(uint32_t tag,uint32_t wanted,S same,T theirs) {
        if(!tag)return 0;
        if(own_face_number(wanted) && theirs(wanted) && same(wanted))return wanted;
        for(auto i=at.begin();i!=at.end();)if(i->second!=tag)++i;else if(theirs(i->first))i=at.erase(i);else return i->first;   // he put a picture of his own there since
        if(own_face_number(wanted) && !at.count(wanted) && !theirs(wanted)) {at[wanted]=tag;return wanted;}
        for(uint32_t v=LastOwnFace;v>=FirstOwnFace;--v)if(!at.count(v) && !theirs(v)) {at[v]=tag;return v;}
        return 0;
    }
    std::string text() const {std::string s;for(const auto &e:at)s+=std::to_string(e.first)+" "+std::to_string(e.second)+"\n";return s;}
    void read(const std::string &s) {
        at.clear();std::set<uint32_t> tags;const char *p=s.c_str();char *e=nullptr;
        for(;;) {const unsigned long v=strtoul(p,&e,10);if(e==p)return;p=e;const unsigned long t=strtoul(p,&e,10);if(e==p)return;p=e;if(own_face_number(static_cast<uint32_t>(v)) && t && tags.insert(static_cast<uint32_t>(t)).second)at[static_cast<uint32_t>(v)]=static_cast<uint32_t>(t);}
    }
};
// `이름.s14art`: "S14ART1\0", u32 how many, then for each picture {u32 tag, u32 part (0 L, 1 M, 2 S), u64 where, u32 size, u32 check}, then the files of the game's own
// 「무장 CG 추가 툴」 as they are. The tag of a face = the checks of its three parts, so a picture is the same one on every PC and one that was changed is another.
constexpr unsigned FaceParts=3;constexpr size_t ArtRow=24,ArtHead=12;constexpr uint32_t ArtFacesMost=4000,ArtPartMost=16u<<20;
// map1224-62: a picture of a tactic has no middle size (part 1: size 0, check 0). A PC without that passes such a picture over and takes the rest.
constexpr char ArtMark[9]="S14ART1\0";
struct ArtPart {uint32_t tag=0,part=0;uint64_t at=0;uint32_t size=0,check=0;};
inline uint32_t face_tag(const uint32_t (&checks)[FaceParts]) {return tag_hash(checks,sizeof(checks));}
inline std::string art_head(std::vector<ArtPart> &parts) {   // the places are given here: in the order of the list
    std::string s(ArtMark,8);const uint32_t n=static_cast<uint32_t>(parts.size());s.append(reinterpret_cast<const char *>(&n),4);uint64_t at=ArtHead+static_cast<uint64_t>(n)*ArtRow;
    for(ArtPart &p:parts) {p.at=at;at+=p.size;char row[ArtRow];memcpy(row,&p.tag,4);memcpy(row+4,&p.part,4);memcpy(row+8,&p.at,8);memcpy(row+16,&p.size,4);memcpy(row+20,&p.check,4);s.append(row,ArtRow);}
    return s;
}
inline uint32_t art_count(const std::string &head) {uint32_t n=0;if(head.size()>=ArtHead && !memcmp(head.data(),ArtMark,8))memcpy(&n,head.data()+8,4);return n && n<=ArtFacesMost*FaceParts && n%FaceParts==0?n:0u;}
inline bool art_read(const std::string &head,uint64_t file_size,std::vector<ArtPart> &out) {   // only whole pictures whose tag is right
    out.clear();const uint32_t n=art_count(head);if(!n || head.size()<ArtHead+static_cast<size_t>(n)*ArtRow)return false;
    for(uint32_t i=0;i+FaceParts<=n;i+=FaceParts) {
        ArtPart p[FaceParts];uint32_t checks[FaceParts]={};bool good=true;
        for(unsigned k=0;k<FaceParts;++k) {
            const char *r=head.data()+ArtHead+(static_cast<size_t>(i)+k)*ArtRow;memcpy(&p[k].tag,r,4);memcpy(&p[k].part,r+4,4);memcpy(&p[k].at,r+8,8);memcpy(&p[k].size,r+16,4);memcpy(&p[k].check,r+20,4);checks[k]=p[k].check;
            good=good && p[k].part==k && p[k].tag==p[0].tag && (p[k].size || (k==1 && !p[k].check)) && p[k].size<=ArtPartMost && p[k].at<=file_size && p[k].size<=file_size-p[k].at;
        }
        if(good && p[0].tag==face_tag(checks))out.insert(out.end(),p,p+FaceParts);
    }
    return !out.empty();
}
}
