// Scenario editor: the tactics 256..1255 beside the 200 of the original (traits1227-9; the table of scenario_editor_rows.cpp, service tactics.extra). Included by
// scenario_editor_model.h inside namespace sedit behind scenario_extra_traits.h (tactic_room itself stands with trait_room at the top). 201..255 are no tactics.
// The sister of the traits with three differences:
//   - the base is never 0 and never one of the 22 numbers the original left empty: an officer whose slot says 0 would have no tactic at all, for the original too;
//   - one of his slots may say the same base as another: 226DB0 looks at the tactics for being usable alone;
//   - the game itself moves the slots (an officer learns from a book, all ten are written anew), so a save has to say who had which of ours where: TacticHeld.
constexpr uint16_t NoTactic=0xFFFF;   // no edit makes this number
inline bool spare_tactic(unsigned id);
struct ExtraTacticSaid {uint16_t base[LastTactic+1];uint8_t shut[MaxTactic+1];uint8_t family[MaxTactic+1],open[MaxTactic+1];};   // the edits: the base of each number, which originals the player switched off. The original's data: 계통, usable
inline ExtraTacticSaid &extra_tactic_said() {static ExtraTacticSaid s;static const bool once=(memset(&s,0,sizeof(s)),memset(s.base,0xFF,sizeof(s.base)),true);(void)once;return s;}
inline bool our_tactic_made(uint32_t n) {return our_tactic(n) && extra_tactic_said().base[n]!=NoTactic;}
inline bool made_tactic(uint32_t n) {return n<=MaxTactic?spare_tactic(n):our_tactic(n);}   // a number that has a tactic by the edits alone
// The tactic of the original a number was made after: itself, the player's choice for one of ours, 0 for one nobody made.
inline unsigned tactic_base(uint32_t n) {return n<=MaxTactic?n:our_tactic_made(n)?extra_tactic_said().base[n]:0u;}
// What the slot holds for it. 226DB0 gives an officer who holds a tactic that can not be used number 1 ten times: a base the player switched off gives its place to
// the first one of the same 계통 that is on (by the original's data, so a save and its load come to the same one), else to number 1.
inline unsigned stored_tactic(uint32_t n) {
    if(!our_tactic(n))return n<=MaxTactic?n:0u;
    const ExtraTacticSaid &s=extra_tactic_said();const unsigned b=tactic_base(n);if(!b || !s.shut[b])return b;
    if(s.family[b])for(unsigned id=1;id<=MaxTactic;++id)if(s.family[id]==s.family[b] && s.open[id] && !s.shut[id] && !spare_tactic(id))return id;
    return 1;
}
inline bool our_tactic_op(const Op &o) {return our_tactic(o.a) && (o.kind==OpKind::TacticDef || (o.kind==OpKind::Text && (o.b==TextTacticName || o.b==TextTacticDesc)));}
inline void hear_extra_tactics(const std::vector<Op> &ops) {   // beside what is known already
    ExtraTacticSaid &s=extra_tactic_said();
    for(const Op &o:ops) {
        if(our_tactic_op(o)) {if(o.kind==OpKind::TacticDef && o.b==TacticFieldBase)s.base[o.a]=static_cast<uint16_t>(o.c);else if(s.base[o.a]==NoTactic)s.base[o.a]=1;}
        else if(o.kind==OpKind::TacticDef && o.b==TacticFieldUsable && o.a<=MaxTactic)s.shut[o.a]=o.c==0;
    }
}
inline bool extra_tactic_in_use(uint32_t n) {uint8_t *t=extra_tactic_object(n);return t && (field<uint8_t>(t,off::TacticFamily) || field<uint16_t>(t,off::TacticName));}
// The package's records follow the numbers the edits make (sync_extra_traits). One of ours can always be used: its record starts as the base's, and one of the 80
// the original keeps shut would hand that on.
inline unsigned sync_extra_tactics() {
    if(tactic_room.last<FirstExtraTactic || !tactic_room.make || !tactic_room.bases)return 0;
    constexpr unsigned Bytes=off::TacticCodes-off::TacticName;unsigned n=0;
    for(uint32_t id=FirstExtraTactic;id<=tactic_room.last;++id) {
        const bool made=our_tactic_made(id),used=extra_tactic_in_use(id);const uint32_t base=made?stored_tactic(id):0u,is=tactic_room.bases[id];uint8_t *t=extra_tactic_object(id);
        if(base!=is || (!made && used)) {
            uint8_t kept[Bytes];memcpy(kept,t+off::TacticName,Bytes);
            if(!tactic_room.make(id,base))continue;
            if(made && used)memcpy(t+off::TacticName,kept,Bytes);
            ++n;
        }
        if(made)field<uint8_t>(t,off::TacticFlags)|=TacticUsable;
    }
    return n;
}
inline unsigned learn_extra_tactics(const std::vector<Op> &ops) {   // these edits and nothing else
    ExtraTacticSaid &s=extra_tactic_said();memset(s.base,0xFF,sizeof(s.base));memset(s.shut,0,sizeof(s.shut));hear_extra_tactics(ops);return sync_extra_tactics();
}
inline unsigned admit_extra_tactics(const std::vector<Op> &ops) {   // edits about to be made
    if(!std::any_of(ops.begin(),ops.end(),[](const Op &o) {return our_tactic_op(o) || (o.kind==OpKind::TacticDef && o.b==TacticFieldUsable);}))return 0;
    hear_extra_tactics(ops);return sync_extra_tactics();
}
// ---- the ten slots of an officer as the game answers for them (22BD60)
using TacticRow=std::array<uint32_t,TacticSlots>;
constexpr unsigned PersonTactics=0x130,TacticCellBytes=TacticSlots*sizeof(ExtraCell);
inline bool tactic_field(unsigned f) {return f>=FieldTactic && f<FieldTactic+TacticSlots;}
inline ExtraCell *tactic_cells(unsigned person) {return tactic_room.rows && person<tactic_room.people?tactic_room.rows+static_cast<size_t>(person)*tactic_room.cells:nullptr;}
inline TacticRow stored_tactic_row(const uint8_t *p) {TacticRow v{};for(unsigned k=0;k<TacticSlots;++k)v[k]=p[PersonTactics+k];return v;}   // the numbers of the original, also for a copy of a record
inline TacticRow tactic_row(uint8_t *p) {
    TacticRow v=stored_tactic_row(p);
    if(const ExtraCell *c=tactic_cells(field<uint16_t>(p,off::PersonNumber)))for(unsigned k=0;k<TacticSlots;++k)if(c[k].extra && c[k].base==v[k])v[k]=c[k].extra;
    return v;
}
inline void put_tactic_row(uint8_t *p,const TacticRow &to) {
    ExtraCell *c=tactic_cells(field<uint16_t>(p,off::PersonNumber));
    for(unsigned k=0;k<TacticSlots;++k) {
        const unsigned raw=stored_tactic(to[k]);p[PersonTactics+k]=static_cast<uint8_t>(raw);
        if(c)c[k]=our_tactic_made(to[k])?ExtraCell{static_cast<uint16_t>(raw),static_cast<uint16_t>(to[k])}:ExtraCell{0,0};
    }
}
