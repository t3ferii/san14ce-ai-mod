// The ships and the player's formations on a world (numbers and decisions: scenario_ship_rules.h, scenario_form_rules.h). Included by scenario_editor_model.h inside namespace sedit, after scenario_force_model.h.
// The formation row (fixdata table 11 - 10h): short name +10h, name +16h, use +24h, description +2Ch, +7Eh 2 = on water, 기동 +7Fh, widths +80h/+81h, 공군 +83h, 공성
// +84h, 파성 +85h, 방어 +86h, weights of the tactics +88h, cost +9Ah, 원거리 +A6h, and an encoded copy of eight of them (vector +A8h/+B0h) that every reader prefers
// when it has eight words. The three rows of the water are the only ones the edits of a ship write (11..13); each is read once with the game's own readers, written to the plain bytes, and its copy closed (end = begin).
constexpr unsigned ShipRowShort=0x10,ShipRowName=0x16,ShipRowDesc=0x2C,ShipRowWater=0x7E,ShipRowRanged=0xA6,ShipRowCodes=0xA8,ShipRowFrom=0x10,ShipRowHire=0xC0,ShipPlains=8;
constexpr unsigned FormTextBytes=ShipRowWater-ShipRowFrom;   // edui1228-14: the three texts of a row and nothing of its values
constexpr unsigned ArmyKindAt=0x10,ArmyLeaderAt=0x12,ArmyLandAt=0x1B,ArmyShipAt=0x1C,ArmyKindSupply=2,MaxArmy=500,ForceShipStage=0x15E;
inline unsigned ship_plain_at(unsigned i) {static const uint8_t at[ShipPlains]={0x7F,0x80,0x81,0x83,0x84,0x85,0x86,0xA6};return at[i<ShipPlains?i:0];}
inline uint8_t *army_at(const World &w,unsigned id) {return id>=1 && id<=MaxArmy?entry(w,off::ArmyTable,id):nullptr;}
inline bool ship_text(unsigned kind) {return kind>=TextShipName && kind<=TextShipDesc;}
inline bool navy_text(const Op &o) {return o.kind==OpKind::Text && o.b==TextNavyDesc;}
// Only these edits put the hooks of the formations to work. Without one everything is the original's.
inline bool form_op(const Op &o) {
    return o.kind==OpKind::ShipDef || o.kind==OpKind::ForceShip || o.kind==OpKind::TraitShip || o.kind==OpKind::ForceForm || o.kind==OpKind::TraitForm || o.kind==OpKind::FormBase || o.kind==OpKind::FormMatch || o.kind==OpKind::FormFacing ||
        (o.kind==OpKind::FormationDef && our_form(o.a)) || (o.kind==OpKind::Text && ((ship_text(o.b) && !land_place(o.a)) || o.b==TextNavyDesc));   // the name of an original of the land is its row's alone
}
inline bool has_forms(const std::vector<Op> &ops) {return std::any_of(ops.begin(),ops.end(),form_op);}
// The edits whose value is in the table alone (scenario_form_rules.h): 되돌리기 makes the table again from the edits that are left.
inline bool form_table_op(OpKind k,uint32_t a,uint32_t b) {
    return k==OpKind::ShipDef || k==OpKind::ForceShip || k==OpKind::TraitShip || k==OpKind::ForceForm || k==OpKind::TraitForm || k==OpKind::FormBase || k==OpKind::FormMatch || k==OpKind::FormFacing || (our_form(a) && (k==OpKind::FormationDef || (k==OpKind::Text && ship_text(b))));
}
inline bool put_ship_text(uint8_t *f,unsigned kind,const std::wstring &s) {
    if(!f || s.empty())return false;
    if(kind==TextShipName)put_text(f,ShipRowName,ShipNameChars+1,s);else if(kind==TextShipShort)put_text(f,ShipRowShort,ShipShortChars+1,s);else if(kind==TextShipDesc)put_text(f,ShipRowDesc,ShipDescChars+1,s);else return false;
    return true;
}
inline std::wstring ship_text_now(const World &w,unsigned ship,unsigned kind) {   // any formation: a row of the original, or one of ours
    if(our_form(ship))return form_text(form_rules().defs[ship],kind);
    const uint8_t *f=formation_at(w,ship);
    return kind==TextShipName?text_at(f,ShipRowName,ShipNameChars):kind==TextShipShort?text_at(f,ShipRowShort,ShipShortChars):text_at(f,ShipRowDesc,ShipDescChars);
}
// A new trait (256..355) is there only when it has an effect 1 (235C10), and then an officer has it only while bit 4 of its flags is on (2346A0, 232030), which
// 206860 sets. One whose one work is its ship or its formation gets both here (tests/ship_original_emulate.py, 10). Bit 1 shows a trait with a fighting troop and bit 3 with a
// supply troop (1707A0 is asked for 1 or 3 by 234560 = the 수송 formation: 1AD330 of CArmyInfoLayout, 1808D0, 92B530): a ship of ours is for fighting troops only.
constexpr unsigned TraitOn=0x10,TraitOnTroop=0x02,TraitOnSupply=0x08;
inline bool trait_on(uint8_t *t) {return t && (field<uint8_t>(t,off::TraitFlags)&TraitOn)!=0;}
inline std::wstring trait_form_words(const World &w,unsigned trait) {   // what the game says of such a trait (50 characters): the places as they are named in the game
    const FormRules &r=form_rules();if(!trait_has_form(r,trait))return {};
    const auto name=[&](unsigned n) {const std::wstring s=ship_text_now(w,n,TextShipName);return s.empty()?L"진형 "+std::to_wstring(n):s;};
    std::wstring s=r.trait[trait]?L"물에서 언제나 "+name(r.trait[trait])+L"에 탄다":std::wstring();
    for(unsigned i=0;i<LandPlaces;++i)if(const unsigned p=land_at(i),n=r.trait_land[trait][p];n) {
        const std::wstring one=(s.empty()?L"":L", ")+name(p)+L" → "+name(n);if(s.size()+one.size()>45)break;
        s+=one;
    }
    return L"대장이면 "+s;
}
inline bool trait_names_form(unsigned trait,unsigned form) {   // the sentence above has this formation in it
    const FormRules &r=form_rules();if(trait>LastTrait || !form)return false;
    if(r.trait[trait]==form)return true;
    for(unsigned i=0;i<LandPlaces;++i)if(const unsigned p=land_at(i),n=r.trait_land[trait][p];n && (n==form || p==form))return true;
    return false;
}
inline void light_form_trait(const World &w,unsigned trait) {
    uint8_t *t=settled_trait(trait)?trait_at(w,trait):nullptr;if(!t)return;   // traits1227: a copy of one of the original is there without an effect too
    uint8_t &e=field<uint8_t>(t,off::TraitEffect),&f=field<uint8_t>(t,off::TraitFlags);if(e && !ship_only_effect(e))return;
    const bool ours=trait_has_form(form_rules(),trait);if(!ours && !e)return;
    e=static_cast<uint8_t>(ours?ShipOnlyEffect:0u);f=static_cast<uint8_t>(ours?(f&~TraitOnSupply)|TraitOn|TraitOnTroop:f&~(TraitOn|TraitOnTroop));
}
template<class First> inline bool apply_form_op(const World &w,const Op &o,First first) {   // the texts and the values of the original rows are the DLL's (they need what was there before)
    if(!op_valid(o))return false;
    FormRules &r=form_rules();
    if(o.kind==OpKind::ShipDef && o.b==ShipFieldReach && !our_form(o.a)) {
        uint8_t *f=formation_at(w,o.a);if(!f)return false;
        f[ShipRowRanged]=static_cast<uint8_t>((f[ShipRowRanged]&~1u)|(o.c?1u:0u));
    }
    if(!put_form_op(r,o,first))return false;
    if(o.kind==OpKind::TraitShip || o.kind==OpKind::TraitForm) {list_worn(r);light_form_trait(w,o.a);}
    return true;
}
template<class First> inline void rebuild_world_forms(const World &w,const std::vector<Op> &ops,First first) {   // 되돌리기, a load: one cell or two of an original ship is a byte of its row, which the snapshot puts back
    FormRules &r=form_rules();std::vector<uint8_t> had(LastTrait+1,0);for(unsigned t=256;t<=last_trait();++t)had[t]=trait_has_form(r,t);
    rebuild_forms(r,ops,first);
    for(unsigned t=256;t<=last_trait();++t)if(had[t] || trait_has_form(r,t))light_form_trait(w,t);
}
inline uint32_t read_ship(const World &w,unsigned ship,unsigned field) {   // ShipDef, as the game has it now
    const FormRules &r=form_rules();
    if(field==ShipFieldRapid)return passes_rapids(r,ship)?1u:0u;
    if(our_form(ship))return r.defs[ship].reach;
    const uint8_t *f=formation_at(w,ship);return !f || !(f[ShipRowRanged]&1u)?0u:ship_number(ship) && r.reach[ship]==3?ShipReachMost:1u;   // bit 1 = a siege engine (none of the ships)
}
// ---- saves. A troop holds the number of the stage it was made at, as in the original, and a save needs nothing of ours but this line in its marker.
inline Op plain_ships_mark() {return Op{OpKind::UnitShip,0,0,1};}
inline bool ships_are_plain(const std::vector<Op> &ops) {return std::any_of(ops.begin(),ops.end(),[](const Op &o) {return o.kind==OpKind::UnitShip && !o.a;});}
inline void drop_unit_ships(std::vector<Op> &ops) {ops.erase(std::remove_if(ops.begin(),ops.end(),[](const Op &o) {return o.kind==OpKind::UnitShip;}),ops.end());}
// A save of local749..756 (no such line) has a new ship written as the number of the stage already, but an original one that stood in another stage's place under its
// own number (몽충 for Lv10 = 12). Those troops get the number of the place: `ship_of(troop, place)` = what stands there for the troop.
template<class ForceOf,class ShipOf> inline unsigned settle_ships(const World &w,ForceOf force_of,ShipOf ship_of) {
    if(!form_rules().on)return 0;
    unsigned n=0;
    for(unsigned id=1;id<=MaxArmy;++id)if(uint8_t *a=army_at(w,id))if(a[ArmyKindAt]!=ArmyKindSupply && water_place(a[ArmyShipAt])) {
        const uint8_t *f=force_at(w,force_of(a));const unsigned place=ShipFirst+ship_stage(f?f[ForceShipStage]:0u);
        if(f && a[ArmyShipAt]!=place && ship_of(a,place)==a[ArmyShipAt]) {a[ArmyShipAt]=static_cast<uint8_t>(place);++n;}
    }
    return n;
}
// ---- 계승
inline bool of_force(const Op &o,unsigned force) {return o.a==force && (o.kind==OpKind::ForceShip || o.kind==OpKind::ForceForm || o.kind==OpKind::FlagLetter || o.kind==OpKind::CouncilRule || navy_text(o));}
inline unsigned drop_reborn(std::vector<Op> &ops) {   // a load: what the scenario gives to a number that a new force has taken in this game
    std::vector<uint8_t> gone(MaxForce+1,0);for(const Op &o:ops)if(o.kind==OpKind::ForceReborn && o.a<=MaxForce)gone[o.a]=1;
    const size_t n=ops.size();ops.erase(std::remove_if(ops.begin(),ops.end(),[&](const Op &o) {return o.a<=MaxForce && gone[o.a] && of_force(o,o.a);}),ops.end());
    return static_cast<unsigned>(n-ops.size());
}
inline void note_reborn(std::vector<Op> &ops,unsigned force) {   // in the game: 2DA030 has put a new force on the number
    ops.erase(std::remove_if(ops.begin(),ops.end(),[&](const Op &o) {return of_force(o,force) || (o.kind==OpKind::ForceReborn && o.a==force);}),ops.end());
    ops.push_back(Op{OpKind::ForceReborn,force,0,1});
}
// A letter of the player's own is told by the 국호, or by the ruler of a force without one. `was` = the marker of the save: it knows the ruler of now (hand_letters_on).
inline void keep_letter_owners(std::vector<Op> &ops,const std::vector<Op> &was) {
    for(Op &o:ops)if(o.kind==OpKind::FlagLetter && o.c && (o.c>>16)<=FlagKingdom)for(const Op &p:was)if(p.kind==OpKind::FlagLetter && p.a==o.a && p.c && (p.c>>16)<=FlagKingdom)o.c=(o.c&0xFFFFu)|(p.c&0xFFFF0000u);
}
// The ruler of a force has changed in the game: its letter follows. `stood` = the letter was this force's when the game began (nobody else's number).
inline bool letter_follows(uint32_t &word,unsigned kingdom,unsigned ruler,bool stood) {
    if(!word || !stood || kingdom || (word>>16)>FlagKingdom || !ruler || (word>>16)==ruler)return false;
    word=(word&0xFFFFu)|(static_cast<uint32_t>(ruler)<<16);return true;
}
// ---- what 수군육성 says. `own` = the player's text; without one the sentence with the names of this force's ships, when it has a ship of its own.
inline std::wstring navy_words(const World &w,unsigned force,const std::wstring &own) {
    if(!own.empty())return own;
    const FormRules &r=form_rules();bool any=false;std::wstring names[ShipStages];
    for(unsigned s=0;s<ShipStages;++s) {
        const unsigned n=force_form(r,force,ShipFirst+s);any=any || (force<=MaxForce && r.stage[force][s]);
        names[s]=ship_text_now(w,n,TextShipName);if(names[s].empty())names[s]=ship_word(n);
    }
    return any?navy_sentence(names).substr(0,NavyDescChars):std::wstring();
}
