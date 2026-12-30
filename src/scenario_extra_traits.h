// Scenario editor: the traits 356..1355 beside the 355 of the original (traits1227-1..6; the table of scenario_editor_rows.cpp, service traits.extra). Included by
// scenario_editor_model.h inside namespace sedit, before the officer fields (trait_room itself stands with person_room at the top).
// The officer's own slot, and with it the save, holds an original number always: the base (TraitDef field 11), the trait of the original one of ours was made after,
// 0 = made from nothing. The package's cell of the slot names ours, and counts while the slot still holds the base. Without the package he has the base.
// Everything of such a trait is an edit (load level): the records are filled anew at every start and load, the cells of a save are found again from the edits.
constexpr uint16_t NoTrait=0xFFFF;   // no edit makes this number
struct ExtraSaid {uint16_t base[LastTrait+1];uint8_t shut[256];};   // what the edits say: the base of each number, and which originals the player switched off (226DB0 empties all nine slots of who holds one)
inline ExtraSaid &extra_said() {static ExtraSaid s;static const bool once=(memset(s.base,0xFF,sizeof(s.base)),true);(void)once;return s;}
inline bool extra_made(uint32_t n) {return extra_number(n) && extra_said().base[n]!=NoTrait;}
// The trait of the original whose number the game's code looks at for this one: itself, the base of one of ours, 0 for a new one.
inline unsigned trait_base(uint32_t n) {return n<256?n:extra_made(n)?extra_said().base[n]:0u;}
inline bool settled_trait(uint32_t n) {return n>=256 && !trait_base(n);}   // the game works out 자기 부대, 지속 and the colour of these itself (206860; ours: the package does the same)
inline unsigned stored_trait(uint32_t n) {const unsigned b=trait_base(n);return b && !extra_said().shut[b]?b:0u;}
inline bool extra_op(const Op &o) {return (o.kind==OpKind::TraitDef || o.kind==OpKind::TraitName) && extra_number(o.a);}
inline void hear_extra_traits(const std::vector<Op> &ops) {   // beside what is known already
    ExtraSaid &s=extra_said();
    for(const Op &o:ops) {
        if(extra_op(o)) {if(o.kind==OpKind::TraitDef && o.b==TraitFieldBase)s.base[o.a]=static_cast<uint16_t>(o.c);else if(s.base[o.a]==NoTrait)s.base[o.a]=0;}
        else if(o.kind==OpKind::TraitDef && o.b==TraitFieldFlags && o.a<256)s.shut[o.a]=(o.c&0x10u)==0;
    }
}
inline bool extra_in_use(uint32_t n) {
    uint8_t *t=extra_trait_object(n);return t && (field<uint8_t>(t,off::TraitEffect) || field<uint8_t>(t,off::TraitEffect+4) || field<uint16_t>(t,off::TraitName));
}
// The package's records follow the numbers the edits make: a new number starts as its base is now, one that is no longer made is empty. What a record holds
// already (a step taken back put its bytes there) stays.
inline unsigned sync_extra_traits() {
    if(trait_room.last<FirstExtraTrait || !trait_room.make || !trait_room.bases)return 0;
    unsigned n=0;
    for(uint32_t id=FirstExtraTrait;id<=trait_room.last;++id) {
        const bool made=extra_made(id),used=extra_in_use(id);const uint32_t base=made?trait_base(id):0u,is=trait_room.bases[id];
        if(base==is && (made || !used))continue;
        uint8_t *t=extra_trait_object(id),kept[0xB0];memcpy(kept,t+off::TraitName,sizeof(kept));
        if(!trait_room.make(id,base))continue;
        if(made && used)memcpy(t+off::TraitName,kept,sizeof(kept));
        ++n;
    }
    return n;
}
inline unsigned learn_extra_traits(const std::vector<Op> &ops) {   // these edits and nothing else
    ExtraSaid &s=extra_said();memset(s.base,0xFF,sizeof(s.base));memset(s.shut,0,sizeof(s.shut));hear_extra_traits(ops);return sync_extra_traits();
}
inline unsigned admit_extra_traits(const std::vector<Op> &ops) {   // edits about to be made
    if(!std::any_of(ops.begin(),ops.end(),[](const Op &o) {return extra_op(o) || (o.kind==OpKind::TraitDef && o.b==TraitFieldFlags);}))return 0;
    hear_extra_traits(ops);return sync_extra_traits();
}
// ---- the nine slots of an officer as the game answers for them (232030)
using TraitRow=std::array<uint32_t,TraitSlots>;
inline ExtraCell *extra_cells(unsigned person) {return trait_room.rows && person<trait_room.people?trait_room.rows+static_cast<size_t>(person)*trait_room.cells:nullptr;}
constexpr unsigned ExtraCellBytes=TraitSlots*sizeof(ExtraCell);
inline TraitRow stored_trait_row(const uint8_t *p) {TraitRow v{};for(unsigned k=0;k<TraitSlots;++k)v[k]=reinterpret_cast<const uint16_t *>(p+off::PersonTraits)[k];return v;}   // the numbers of the original, also for a copy of a record
inline TraitRow trait_row(uint8_t *p) {
    TraitRow v=stored_trait_row(p);
    if(const ExtraCell *c=extra_cells(field<uint16_t>(p,off::PersonNumber)))for(unsigned k=0;k<TraitSlots;++k)if(c[k].extra && c[k].base==v[k])v[k]=c[k].extra;
    return v;
}
// A base that stands in another of his slots already is stored as 0: 226DB0 empties all nine slots of who has a number twice.
inline void put_trait_row(uint8_t *p,const TraitRow &to) {
    ExtraCell *c=extra_cells(field<uint16_t>(p,off::PersonNumber));TraitRow raw{};
    for(unsigned k=0;k<TraitSlots;++k)if(!extra_number(to[k]))raw[k]=to[k];
    for(unsigned k=0;k<TraitSlots;++k)if(extra_number(to[k])) {const uint32_t b=stored_trait(to[k]);if(b && std::find(raw.begin(),raw.end(),b)==raw.end())raw[k]=b;}
    for(unsigned k=0;k<TraitSlots;++k) {
        if(c)c[k]=ExtraCell{0,0};
        field<uint16_t>(p,off::PersonTraits+k*2)=static_cast<uint16_t>(raw[k]);
        if(c && extra_made(to[k]))c[k]=ExtraCell{static_cast<uint16_t>(raw[k]),static_cast<uint16_t>(to[k])};
    }
}
