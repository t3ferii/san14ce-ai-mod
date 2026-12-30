// ships1226: 수군 진형 and 「진형 바꿔 읽기」: what stands in the place of a formation for a force and for a leader, 격류, 사거리, saves, what a new ruler keeps and a new force
// does not get. Mock world, not an in-game check; the original's side of it is tests/ship_original_emulate.py.
static uint8_t *ship_army(Fake &f,unsigned id,unsigned kind,unsigned leader,unsigned ship) {
    uint8_t *a=f.make(off::ArmyTable,id,0x80);a[ArmyKindAt]=static_cast<uint8_t>(kind);field<uint16_t>(a,ArmyLeaderAt)=static_cast<uint16_t>(leader);a[ArmyShipAt]=static_cast<uint8_t>(ship);return a;
}
static void test_ships() {
    FormRules &r=form_rules();reset_forms(r);
    // ---- words
    CHECK(op_valid({OpKind::ShipDef,15,ShipFieldRapid,1}) && op_valid({OpKind::ShipDef,11,ShipFieldReach,0}) && !op_valid({OpKind::ShipDef,14,0,1}) && !op_valid({OpKind::ShipDef,19,0,1}) && !op_valid({OpKind::ShipDef,15,2,1}) && op_valid({OpKind::ShipDef,15,0,2}) && !op_valid({OpKind::ShipDef,15,0,3}) && !op_valid({OpKind::ShipDef,15,1,2}));
    CHECK(op_valid({OpKind::ForceShip,51,2,18}) && !op_valid({OpKind::ForceShip,0,0,15}) && !op_valid({OpKind::ForceShip,52,0,15}) && !op_valid({OpKind::ForceShip,1,3,15}) && !op_valid({OpKind::ForceShip,1,0,20}) && op_valid({OpKind::ForceShip,1,0,0}));
    CHECK(op_valid({OpKind::TraitShip,MaxTrait,0,16}) && op_valid({OpKind::TraitShip,1,0,0}) && !op_valid({OpKind::TraitShip,1,1,16}) && !op_valid({OpKind::TraitShip,1,0,20}));
    CHECK(op_valid({OpKind::UnitShip,500,0,18}) && !op_valid({OpKind::UnitShip,501,0,18}) && !op_valid({OpKind::UnitShip,1,0,13}) && op_valid(plain_ships_mark()) && !op_valid({OpKind::UnitShip,0,0,15}) && op_valid({OpKind::ForceReborn,3,0,1}) && !op_valid({OpKind::ForceReborn,3,0,2}));
    CHECK(op_valid(text_op(15,TextShipName,L"세키부네큰배")) && !op_valid(text_op(15,TextShipName,L"일곱글자이름임")) && !op_valid(text_op(15,TextShipShort,L"세글자")) && !op_valid(text_op(19,TextShipName,L"배")) && !op_valid(text_op(20,TextShipName,L"배")) && !op_valid(text_op(0,TextShipName,L"배")) && op_valid(text_op(14,TextShipName,L"사이진바꿈")) && op_valid(text_op(1,TextShipShort,L"어진")) && !op_valid(text_op(1,TextShipShort,L"어린진")) && !op_valid(text_op(1,TextShipName,L"일곱글자이름임")) && op_valid(text_op(51,TextNavyDesc,std::wstring(45,L'가').c_str())) && !op_valid(text_op(52,TextNavyDesc,L"가")));
    CHECK(op_valid({OpKind::ForceForm,51,14,LastForm}) && op_valid({OpKind::ForceForm,1,1,3}) && op_valid({OpKind::ForceForm,1,1,0}) && !op_valid({OpKind::ForceForm,1,11,3}) && !op_valid({OpKind::ForceForm,1,1,11}) && !op_valid({OpKind::ForceForm,1,1,15}) && !op_valid({OpKind::ForceForm,1,15,1}) && !op_valid({OpKind::ForceForm,1,1,LastForm+1}) && !op_valid({OpKind::ForceForm,1,1,20}) && !op_valid({OpKind::ForceForm,0,1,3}));
    CHECK(op_valid({OpKind::TraitForm,MaxTrait,10,21}) && op_valid({OpKind::TraitForm,LastTrait,10,21}) && !op_valid({OpKind::TraitForm,LastTrait+1,10,21}) && !op_valid({OpKind::TraitForm,1,13,21}) && op_valid({OpKind::FormBase,21,0,14}) && op_valid({OpKind::FormBase,LastForm,0,0}) && !op_valid({OpKind::FormBase,LastForm+1,0,1}) && !op_valid({OpKind::FormBase,20,0,1}) && !op_valid({OpKind::FormBase,21,0,11}) && op_valid({OpKind::FormBase,21,1,1}) && op_valid({OpKind::FormBase,LastForm,1,TroopShapes}) && op_valid({OpKind::FormBase,21,1,0}) && !op_valid({OpKind::FormBase,21,1,TroopShapes+1}) && !op_valid({OpKind::FormBase,20,1,1}) && !op_valid({OpKind::FormBase,LastForm+1,1,1}) && !op_valid({OpKind::FormBase,21,3,1}) && LastForm==120);
    CHECK(op_valid({OpKind::FormationDef,21,4,60}) && op_valid({OpKind::FormationDef,15,0,60}) && !op_valid({OpKind::FormationDef,21,5,60}) && op_valid({OpKind::ShipDef,21,ShipFieldReach,2}) && !op_valid({OpKind::ShipDef,21,ShipFieldRapid,1}) && op_valid(text_op(LastForm,TextShipName,L"학익진")) && op_valid(text_op(21,TextShipShort,L"학익")) && !op_valid(text_op(LastForm+1,TextShipName,L"가")));
    EditSet s,back;s.name=L"배";s.base=3;unsigned skipped=9;
    for(const Op &o:{Op{OpKind::ShipDef,15,1,0},Op{OpKind::ForceShip,1,0,11},Op{OpKind::ForceShip,1,2,15},Op{OpKind::TraitShip,300,0,16},Op{OpKind::UnitShip,7,0,17},Op{OpKind::ForceReborn,2,0,1},Op{OpKind::ForceShip,1,2,16},text_op(1,TextNavyDesc,L"조선의 배"),
        Op{OpKind::FormBase,21,0,3},Op{OpKind::ForceForm,1,1,21},Op{OpKind::ForceForm,1,1,3},Op{OpKind::ForceForm,1,2,21},Op{OpKind::TraitForm,300,14,21},Op{OpKind::FormationDef,21,2,33},text_op(21,TextShipName,L"학익진"),plain_ships_mark()})CHECK(s.put(o));
    CHECK(s.ops.size()==14 && parse(serialize(s),back,&skipped) && !skipped && back.ops.size()==14 && back.find_keyed(OpKind::ForceForm,1,1)->c==3 && back.find_keyed(OpKind::ForceForm,1,2)->c==21 && back.find_keyed(OpKind::TraitForm,300,14)->c==21 && back.find_keyed(OpKind::FormBase,21,0)->c==3 && ships_are_plain(back.ops) && back.find_keyed(OpKind::ForceShip,1,2)->c==16);
    CHECK(load_level({OpKind::ForceShip,1,0,11}) && load_level({OpKind::ShipDef,15,0,1}) && load_level({OpKind::TraitShip,1,0,16}) && load_level(text_op(1,TextNavyDesc,L"가")) && !load_level({OpKind::UnitShip,1,0,15}) && !load_level({OpKind::ForceReborn,1,0,1}) && !follows_save({OpKind::UnitShip,1,0,15}) && !follows_save({OpKind::ForceReborn,1,0,1}));
    CHECK(preset_kind({OpKind::ForceShip,1,0,15})==PresetScene && preset_kind(text_op(1,TextNavyDesc,L"가"))==PresetScene && preset_kind({OpKind::TraitShip,1,0,16})==PresetData && preset_kind({OpKind::ShipDef,15,0,1})==PresetData);
    CHECK(load_level({OpKind::ForceForm,1,1,3}) && load_level({OpKind::TraitForm,1,1,3}) && load_level({OpKind::FormBase,21,0,3}) && preset_kind({OpKind::ForceForm,1,1,3})==PresetScene && preset_kind({OpKind::TraitForm,1,1,3})==PresetData && preset_kind({OpKind::FormBase,21,0,3})==PresetData && names_number({OpKind::TraitForm,300,1,3},NumberTrait,300));
    CHECK(names_number({OpKind::TraitShip,300,0,16},NumberTrait,300) && !names_number({OpKind::TraitShip,300,0,16},NumberTrait,16));
    // ---- what stands in a place: nothing of ours while `on` is 0; then the leader's trait, the force, the original
    const auto nobody=[](unsigned) {return false;};const auto one=[](unsigned x) {return [x](unsigned t) {return t==x;};};
    const auto first=[](unsigned id,unsigned k) {return id*10+k;};const auto put=[&](const Op &o) {CHECK(op_valid(o) && put_form_op(r,o,first));list_worn(r);};
    put({OpKind::ForceShip,1,2,15});put({OpKind::ForceShip,2,2,18});put({OpKind::ForceShip,2,0,15});
    for(unsigned n=0;n<=40;++n)CHECK(form_in(r,1,n,nobody)==n);
    r.on=1;
    CHECK(form_in(r,1,11,nobody)==11 && form_in(r,1,12,nobody)==12 && form_in(r,1,13,nobody)==15 && form_in(r,2,13,nobody)==18 && form_in(r,3,13,nobody)==13 && form_in(r,0,13,nobody)==13 && form_in(r,99,13,nobody)==13);
    CHECK(form_in(r,2,11,nobody)==15 && form_in(r,2,12,nobody)==12);   // the same ship in another place of another force
    for(const unsigned n:{0u,15u,16u,17u,18u,19u,20u,21u,255u})CHECK(form_in(r,1,n,one(300))==n);   // no place: a supply troop's numbers and the like
    for(const Op &o:{Op{OpKind::TraitShip,300,0,16},Op{OpKind::TraitShip,301,0,17},Op{OpKind::TraitShip,5,0,18}})put(o);
    CHECK(form_in(r,1,11,one(300))==16 && form_in(r,3,13,one(301))==17 && form_in(r,1,13,[](unsigned t) {return t==300 || t==301;})==16 && form_in(r,1,13,[](unsigned t) {return t==5 || t==301;})==17 && form_in(r,1,13,one(7))==15);
    CHECK(form_in(r,1,1,one(300))==1);   // a ship is for the water alone
    put({OpKind::ForceForm,1,1,3});put({OpKind::ForceForm,1,2,21});CHECK(form_in(r,1,1,nobody)==3 && form_in(r,2,1,nobody)==1 && form_in(r,1,2,nobody)==2);   // 21 is not there yet
    put({OpKind::FormBase,21,0,3});CHECK(form_in(r,1,2,nobody)==21 && r.defs[21].base==3 && r.defs[21].value[0]==30 && r.defs[21].value[4]==34 && !r.defs[21].reach);
    put({OpKind::FormationDef,21,4,77});put({OpKind::FormBase,21,0,4});CHECK(r.defs[21].value[4]==77 && r.defs[21].value[0]==30 && r.defs[21].base==4);   // the base comes once with its values
    put({OpKind::TraitForm,40,1,4});put({OpKind::TraitForm,41,1,21});put({OpKind::TraitForm,42,1,2});
    CHECK(form_in(r,1,1,one(40))==4 && form_in(r,3,1,one(42))==2 && form_in(r,1,1,[](unsigned t) {return t>=40 && t<=42;})==21 && form_in(r,1,1,[](unsigned t) {return t==40 || t==42;})==2 && form_in(r,3,2,one(40))==2);
    put({OpKind::FormBase,21,0,0});CHECK(form_in(r,1,1,one(41))==3 && form_in(r,1,2,nobody)==2);   // taken away: the places fall back
    unsigned asked=0;CHECK(form_in(r,1,14,[&](unsigned) {++asked;return true;})==14 && !asked);   // no trait has anything for this place, none is asked for
    put({OpKind::ForceForm,1,1,0});put({OpKind::ForceShip,1,2,0});CHECK(form_in(r,1,1,nobody)==1 && form_in(r,1,13,nobody)==13);
    {   // the tables from the edits alone: whatever was in them goes, the base of a formation is there before its values wherever it stands in the list
        const std::vector<Op> ops{{OpKind::FormationDef,22,1,50},{OpKind::ForceForm,4,5,22},{OpKind::FormBase,22,0,5},{OpKind::ForceShip,4,1,16},{OpKind::ShipDef,16,ShipFieldReach,2},text_op(22,TextShipName,L"학익진")};
        rebuild_forms(r,ops,first);
        CHECK(r.on==1 && form_in(r,4,5,nobody)==22 && r.defs[22].value[0]==50 && r.defs[22].value[1]==50 && r.defs[22].value[2]==52 && std::wstring(r.defs[22].name)==L"학익진" && form_in(r,4,12,nobody)==16 && r.defs[16].reach==2 && form_in(r,2,11,nobody)==11 && !r.trait[300] && form_in(r,3,1,one(42))==1);
        rebuild_forms(r,{},first);CHECK(form_in(r,4,5,nobody)==5 && !r.defs[16].reach && r.defs[16].value[1]==36 && r.defs[15].reach==2 && !r.defs[22].base && !r.worn_n[r.worn_now]);
    }
    {   // troops1227: the shape of a formation: its own row beside the base, kept through a base that changes, gone with the tables; numbers past a word of bits
        const std::vector<Op> ops{{OpKind::FormBase,21,1,5},{OpKind::FormBase,21,0,3},{OpKind::FormBase,120,0,2},{OpKind::FormBase,120,1,29},{OpKind::ForceForm,1,1,120},{OpKind::ForceForm,2,1,64},{OpKind::FormBase,64,0,1},{OpKind::FormBase,85,0,4},{OpKind::TraitForm,40,1,85},{OpKind::TraitForm,41,1,120}};
        EditSet es,again;es.name=L"진";es.base=3;for(const Op &o:ops)CHECK(es.put(o));unsigned lost=9;
        CHECK(parse(serialize(es),again,&lost) && !lost && again.ops.size()==ops.size() && again.find_keyed(OpKind::FormBase,21,1)->c==5 && again.find_keyed(OpKind::FormBase,21,0)->c==3);
        rebuild_forms(r,again.ops,first);
        CHECK(form_shape(r,21)==5 && form_shape(r,120)==29 && !form_shape(r,64) && !form_shape(r,3) && !form_shape(r,16) && !form_shape(r,0) && !form_shape(r,255) && r.defs[21].base==3);
        CHECK(form_in(r,1,1,nobody)==120 && form_in(r,2,1,nobody)==64 && form_in(r,3,1,one(40))==85 && form_in(r,3,1,one(41))==120 && form_in(r,3,1,one(42))==1);
        put({OpKind::FormBase,21,0,4});CHECK(form_shape(r,21)==5);put({OpKind::FormBase,21,1,0});CHECK(!form_shape(r,21) && r.defs[21].base==4);
        rebuild_forms(r,{},first);CHECK(!form_shape(r,120));
        CHECK(load_level({OpKind::FormBase,21,1,3}) && preset_kind({OpKind::FormBase,21,1,3})==PresetData && has_forms({{OpKind::FormBase,21,1,3}}));
    }
    {   // edui1228-6: whose picture a formation has. Every number at its ends, kept through a base that changes, gone with the formation
        const auto f=[](uint32_t id,uint32_t v) {return Op{OpKind::FormBase,id,FormBaseMark,v};};reset_form_tables(r);
        for(const uint32_t v:{0u,1u,10u,11u,13u,14u,15u,18u,0x101u,0x120u,7000u,7999u})for(const uint32_t id:{21u,120u})CHECK(op_valid(f(id,v)));
        for(const uint32_t v:{19u,20u,21u,120u,0xFFu,0x100u,0x121u,0x1FFu,6999u,8000u,0xFFFFu,0x10001u,0x1001Du,0xFFFFFFFFu})CHECK(!op_valid(f(21,v)));
        for(const uint32_t id:{0u,1u,14u,18u,20u,121u,0xFFFFFFFFu})CHECK(!op_valid(f(id,3)) && !op_valid(f(id,0)));
        for(const uint32_t part:{3u,4u,255u,0xFFFFFFFFu})CHECK(!op_valid({OpKind::FormBase,21,part,0}) && !op_valid({OpKind::FormBase,21,part,1}));
        CHECK(op_valid({OpKind::FormBase,21,0,3}) && !op_valid({OpKind::FormBase,21,0,16}) && op_valid({OpKind::FormBase,21,1,32}) && !op_valid({OpKind::FormBase,21,1,33}));
        const std::vector<Op> ops{f(21,7003),{OpKind::FormBase,21,0,3},{OpKind::FormBase,21,1,5},{OpKind::FormBase,22,0,2},f(23,0x105),{OpKind::FormBase,24,0,1},f(24,17)};
        EditSet es,again;es.name=L"그림";es.base=3;for(const Op &o:ops)CHECK(es.put(o));unsigned lost=9;
        CHECK(parse(serialize(es),again,&lost) && !lost && again.ops.size()==ops.size()-1 && !again.find_keyed(OpKind::FormBase,23,2) &&   // edui1228-20: 23 is made by nothing here, so its picture goes
              again.find_keyed(OpKind::FormBase,21,2)->c==7003 && again.find_keyed(OpKind::FormBase,21,1)->c==5);
        rebuild_forms(r,again.ops,first);
        CHECK(form_mark(r,21)==7003 && form_shape(r,21)==5 && r.defs[21].base==3 && form_mark(r,22)==2 && form_mark(r,23)==23 && form_mark(r,24)==17 && form_mark(r,25)==25 && form_mark(r,3)==3 && form_mark(r,16)==16 && form_mark(r,0)==0 && form_mark(r,121)==121);
        put({OpKind::FormBase,21,0,4});CHECK(form_mark(r,21)==7003 && r.defs[21].base==4);put(f(21,0));CHECK(form_mark(r,21)==4);put(f(21,0x11D));CHECK(form_mark(r,21)==0x11D);
        Probe p{};uint32_t v=0;CHECK(op_fixed_value(f(21,0x11D),p,v) && p.kind==PrFormBase && p.field==2 && v==0x11D && probe_value(World{},p,nullptr)==0x11Du && probe_value(World{},Probe{PrFormBase,1,21},nullptr)==5u && probe_value(World{},Probe{PrFormBase,0,21},nullptr)==4u);
        rebuild_forms(r,{},first);CHECK(form_mark(r,21)==21 && !r.defs[21].mark);
        CHECK(load_level(f(21,3)) && preset_kind(f(21,3))==preset_kind({OpKind::FormBase,21,0,3}) && has_forms({f(21,3)}));
        // a picture of the player's is one wherever it is named, and only there
        for(const Op &o:{f(21,7003),Op{OpKind::TacticDef,184,TacticFieldCutFace,7003},Op{OpKind::TacticDef,184,TacticFieldLetter,7003},Op{OpKind::PersonFieldSet,5,FieldFace,7003}}) {
            unsigned pictures=0;Op x=o;CHECK(picture_op(o));each_number(x,[&](NumberKind k,uint32_t &n) {if(k==NumberFace) {++pictures;n=7999;}});CHECK(pictures==1 && x.c==7999 && made_of({o},NumberFace)==std::set<uint32_t>{7003});
        }
        for(const Op &o:{f(21,3),f(21,0x105),f(21,0),Op{OpKind::FormBase,21,1,29},Op{OpKind::TacticDef,184,TacticFieldLook,50}}) {Op x=o;CHECK(!picture_op(o));each_number(x,[&](NumberKind k,uint32_t &) {CHECK(k!=NumberFace);});CHECK(made_of({o},NumberFace).empty());}
        // the same formation of another PC: its picture has another number there, and the same tag
        const std::vector<Op> here{{OpKind::FormBase,21,0,3},f(21,7003),{OpKind::NumberTag,NumberFace,7003,500}},there{{OpKind::FormBase,21,0,3},f(21,7100),{OpKind::NumberTag,NumberFace,7100,500}},other{{OpKind::FormBase,21,0,3},f(21,7003),{OpKind::NumberTag,NumberFace,7003,501}};
        CHECK(form_said(here,21)==form_said(there,21) && form_said(here,21)!=form_said(other,21));
    }
    {   // facing1228: 앞·옆·뒤. Only what was said differs from the original (edui1228-11); every part at its ends
        const auto f=[](uint32_t a,uint32_t part,uint32_t v) {return Op{OpKind::FormFacing,a,part,v};};reset_form_tables(r);facing::Own o;
        for(uint32_t id=0;id<=LastForm+2;++id)for(uint32_t part:{0u,1u,2u,37u,38u,0xFFFFFFFFu})for(uint32_t v:{0u,1u,6u,7u,400u,401u,0xFFFFFFFFu})CHECK(op_valid(f(id,part,v))==(match_form(id) && part<=37 && v<=(part<2?400u:6u)));
        CHECK(front_base(r,3)==3 && front_base(r,14)==14 && !front_base(r,0) && !front_base(r,21) && !front_base(r,19) && !front_rule(r,21,1,o));
        for(unsigned n=FirstNewShip;n<=ShipLast;++n)CHECK(front_base(r,n)==(r.defs[n].reach?13u:12u));
        put({OpKind::FormBase,21,0,3});CHECK(front_base(r,21)==3 && front_rule(r,21,2,o)->rear==100 && o.plain && front_rule(r,21,2,o)->attack[17]=='1' && front_rule(r,21,1,o)->attack[17]=='0' && o.plain);
        put(f(21,FrontRear,400));put(f(21,FrontCell+3,5));put(f(21,FrontCell+35,4));const facing::Rule *q=front_rule(r,21,1,o);
        CHECK(q->rear==400 && q->side==100 && q->attack[3]=='1' && q->zone[3]=='s' && q->attack[35]=='1' && q->zone[35]=='f' && q->attack[0]=='1' && q->attack[6]=='0' && !o.plain && front_rule(r,3,2,o)->rear==100 && o.plain);
        put(f(21,FrontCell+3,0));put(f(21,FrontCell+35,0));put(f(21,FrontRear,0));CHECK(front_rule(r,21,1,o)->rear==100 && o.plain);
        put(f(21,FrontCell+3,5));CHECK(front_rule(r,21,1,o)->zone[3]=='s' && o.plain && front_rule(r,21,0,o) && !o.plain);put(f(21,FrontCell+3,0));   // another name for a cell alone changes nothing in a fight
        EditSet t,b;unsigned lost=9;for(uint32_t id=FirstOwnForm;id<=LastForm;++id)CHECK(t.put({OpKind::FormBase,id,0,1+id%6}));
        for(uint32_t id=1;id<=LastForm;++id)if(match_form(id))for(uint32_t part=0;part<FrontParts;++part)CHECK(t.put(f(id,part,part<2?1+(id*7+part)%400:1+(id+part)%6)));
        const size_t many=t.ops.size();CHECK(t.put(f(1,0,77)) && t.ops.size()==many && parse(serialize(t),b,&lost) && !lost && b.ops.size()==many && b.find_keyed(OpKind::FormFacing,1,0)->c==77);
        rebuild_forms(r,b.ops,first);bool same=r.on==1;for(const Op &x:t.ops)same=same && (x.kind==OpKind::FormFacing?front_value(r,x.a,x.b)==x.c:r.defs[x.a].base==x.c);CHECK(same);
        EditSet few;CHECK(few.put(f(1,0,77)) && serialize(few).find("formface 1 0 77\n")!=std::string::npos && load_level(f(1,2,4)) && keyed(OpKind::FormFacing) && preset_kind(f(1,2,4))==PresetData && has_forms({f(1,2,4)}) && form_table_op(OpKind::FormFacing,1,2));
        rebuild_forms(r,{},first);bool clean=true;for(const auto &x:r.face)for(const auto &y:x)clean=clean && !y;CHECK(clean);
    }
    {   // traits1227-2: 진형 상성. One way of one pair; the original's answer changed, never under one soldier, never over what stands there
        const auto m=[](uint32_t a,uint32_t d,uint32_t kind,uint32_t v) {return Op{OpKind::FormMatch,a,match_b(d,kind),v};};reset_form_tables(r);
        CHECK(!r.matches && matched(r,1,2,300,5000)==300 && match_value(r,1,2,MatchShare)==100 && !match_value(r,1,2,MatchMore) && !match_value(r,0,0,MatchLess));
        put(m(1,2,MatchShare,130));CHECK(r.matches==1 && matched(r,1,2,300,5000)==390 && matched(r,2,1,300,5000)==300 && matched(r,1,1,300,5000)==300 && matched(r,1,3,300,5000)==300);
        put(m(1,2,MatchMore,50));put(m(1,2,MatchLess,20));CHECK(r.matches==3 && matched(r,1,2,300,5000)==420 && matched(r,1,2,300,400)==400 && matched(r,1,2,1,5000)==31);
        put(m(1,2,MatchShare,0));put(m(1,2,MatchMore,0));CHECK(r.matches==2 && matched(r,1,2,300,5000)==1 && matched(r,1,2,0,5000)==0 && matched(r,1,2,-5,5000)==-5);
        put(m(1,2,MatchShare,100));CHECK(r.matches==1 && matched(r,1,2,300,5000)==280 && matched(r,1,2,20,5000)==1 && matched(r,1,2,7,5000)==1);put(m(1,2,MatchLess,0));CHECK(!r.matches && matched(r,1,2,7,5000)==7);
        put(m(21,17,MatchShare,400));put(m(21,17,MatchMore,999));CHECK(matched(r,21,17,9000,0)==9999 && matched(r,21,17,9000,700)==700 && matched(r,21,0,300,5000)==300 && matched(r,0,17,300,5000)==300 && matched(r,99,17,300,5000)==300 && matched(r,21,99,300,5000)==300);
        put(m(21,21,MatchShare,50));CHECK(matched(r,21,21,301,5000)==150);reset_form_tables(r);CHECK(!r.matches && matched(r,21,17,300,5000)==300 && matched(r,21,21,300,5000)==300);
        CHECK(op_valid(m(14,18,MatchLess,999)) && op_valid(m(32,1,MatchShare,400)) && !op_valid(m(32,1,MatchShare,401)) && !op_valid(m(32,1,MatchLess,1000)) && !op_valid(m(0,1,0,100)) && !op_valid(m(1,0,0,100)) && op_valid(m(33,64,0,100)) && op_valid(m(LastForm,LastForm,MatchLess,1)) && !op_valid(m(LastForm+1,1,0,100)) && !op_valid(m(1,LastForm+1,0,100)) && !op_valid(m(1,255,0,100)) && !op_valid(m(19,1,0,100)) && !op_valid(m(1,20,0,100)) && !op_valid(Op{OpKind::FormMatch,1,match_b(2,3),1}));
        EditSet t,b;unsigned lost=9;CHECK(t.put(m(1,2,MatchShare,130)) && t.put(m(1,2,MatchMore,5)) && t.put(m(1,2,MatchShare,90)) && t.ops.size()==2 && parse(serialize(t),b,&lost) && !lost && b.ops.size()==2 && b.find_keyed(OpKind::FormMatch,1,match_b(2,MatchShare))->c==90);
        CHECK(serialize(t).find("formmatch 1 258 5")!=std::string::npos && load_level(m(1,2,0,90)) && preset_kind(m(1,2,0,90))==PresetData && has_forms({m(1,2,0,90)}));
        {   // edui1227-38: numbers past 63, where six bits gave another pair and another kind; 21 and 85 differ by one of the old steps only
            reset_form_tables(r);put(m(85,120,MatchShare,150));put(m(120,85,MatchLess,7));put(m(64,1,MatchMore,9));
            CHECK(r.matches==3 && matched(r,85,120,100,5000)==150 && matched(r,21,120,100,5000)==100 && matched(r,85,56,100,5000)==100 && matched(r,120,85,100,5000)==93 && matched(r,120,21,100,5000)==100 && matched(r,64,1,100,5000)==109 && matched(r,0,1,100,5000)==100 && match_value(r,120,85,MatchLess)==7);
            for(unsigned d=1;d<=LastForm;++d)for(unsigned k=0;k<MatchKinds;++k)if(match_form(d))CHECK(match_to(match_b(d,k))==d && match_kind(match_b(d,k))==k);reset_form_tables(r);
        }
        rebuild_forms(r,{m(4,22,MatchShare,150),{OpKind::FormBase,22,0,5}},first);CHECK(r.on==1 && r.matches==1 && matched(r,4,22,100,5000)==150);rebuild_forms(r,{},first);CHECK(!r.matches);
    }
    CHECK(form_fits(13,15) && form_fits(11,13) && !form_fits(13,3) && !form_fits(13,21) && form_fits(14,21) && !form_fits(14,16) && form_fits(1,14) && !form_fits(15,15) && !form_fits(0,1) && !form_fits(20,21));
    CHECK(ship_stage(11)==0 && ship_stage(12)==1 && ship_stage(13)==2 && ship_stage(20)==0 && ship_stage(17)==1 && ship_stage(18)==2);
    reset_forms(r);
    // ---- rapids: as the original without an edit, then each ship by its own mark (a supply troop is the original's: the hooks never ask)
    CHECK(!passes_rapids(r,11) && passes_rapids(r,12) && passes_rapids(r,13) && !passes_rapids(r,14) && !passes_rapids(r,19) && !passes_rapids(r,20) && !passes_rapids(r,21));
    for(unsigned n=15;n<=18;++n)CHECK(passes_rapids(r,n));
    // ---- pictures, models, saves
    unsigned at=9;bool edge=false;
    CHECK(ship_mark(15,false)==0x7000 && ship_mark(18,true)==0x7013 && !ship_mark(13,false) && mark_number(0x7012,at,edge) && at==2 && edge && mark_number(0x7003,at,edge) && at==3 && !edge && !mark_number(0x7004,at,edge) && !mark_number(0x1A6,at,edge) && !mark_number(0x7014,at,edge));
    CHECK(ship_model(15)==0x61 && ship_model(18)==0x64 && !ship_model(13) && model_piece_fits(9,49) && !model_piece_fits(9,50) && model_piece_fits(0x61,50) && model_piece_fits(0x61,99) && !model_piece_fits(0x61,100) && model_piece_fits(0x64,249) && !model_piece_fits(0x64,250) && !model_piece_fits(9,120));
    // ---- a world
    reset_forms(r);Fake f;build(f);World w=f.world();
    for(unsigned k=1;k<=MaxFormation;++k) {uint8_t *o=f.make(off::FormationTable,k,0xD0);if(k>=11 && k<=13) {o[ShipRowWater]=2;put_ship_text(o,TextShipName,ship_word(k));o[0x7F]=30;o[0x80]=30;o[0x81]=90;o[0x83]=28;o[0x86]=24;o[ShipRowRanged]=1;field<uint16_t>(o,0x88)=100;}}
    {   // the four new ships stand in the table with their own values and words; the game's rows 15..18 stay as they were
        const std::vector<uint8_t> was(formation_at(w,15),formation_at(w,15)+0xD0);
        CHECK(r.defs[15].value[0]==26 && r.defs[16].value[4]==36 && r.defs[17].value[1]==34 && r.defs[18].value[0]==30 && read_ship(w,15,ShipFieldReach)==2 && !read_ship(w,16,ShipFieldReach) && read_ship(w,17,ShipFieldReach)==1 && !read_ship(w,18,ShipFieldReach));
        CHECK(ship_text_now(w,18,TextShipName)==L"세키부네" && ship_text_now(w,18,TextShipShort)==L"세키" && ship_text_now(w,16,TextShipDesc)==new_ship_row(16).desc && ship_text_now(w,13,TextShipName)==L"누선");
        for(unsigned n=15;n<=18;++n)CHECK(std::wstring(new_ship_row(n).desc).size()<=ShipDescChars && std::wstring(new_ship_row(n).name).size()<=ShipNameChars && std::wstring(new_ship_row(n).brief).size()==ShipShortChars);
        const auto given=[&](const Op &o) {return apply_form_op(w,o,first);};
        CHECK(given({OpKind::ShipDef,15,ShipFieldReach,0}) && given({OpKind::FormationDef,15,0,44}) && given(text_op(15,TextShipName,L"큰배")) && read_ship(w,15,ShipFieldReach)==0 && r.defs[15].value[0]==44 && ship_text_now(w,15,TextShipName)==L"큰배");
        CHECK(given(text_op(15,TextShipName,L"")) && ship_text_now(w,15,TextShipName)==L"판옥선" && !memcmp(was.data(),formation_at(w,15),was.size()));
    }
    {   // 사거리 (ships1226-16): one cell or two of an original ship is the bit of its row, three is ours; a file keeps the words of local749
        const auto bit=[&](unsigned n) {return formation_at(w,n)[ShipRowRanged]&1u;};const auto given=[&](const Op &o) {return apply_form_op(w,o,first);};
        CHECK(!r.reach[13] && read_ship(w,13,ShipFieldReach)==1 && given({OpKind::ShipDef,13,ShipFieldReach,2}) && r.reach[13]==3 && bit(13)==1 && read_ship(w,13,ShipFieldReach)==2);
        CHECK(given({OpKind::ShipDef,13,ShipFieldReach,0}) && !r.reach[13] && !bit(13) && !read_ship(w,13,ShipFieldReach) && given({OpKind::ShipDef,13,ShipFieldReach,1}) && bit(13)==1 && read_ship(w,13,ShipFieldReach)==1);
        EditSet file,read;file.name=L"배";file.base=3;unsigned lost=9;for(const Op &o:{Op{OpKind::ShipDef,17,0,1},Op{OpKind::ShipDef,18,0,0},Op{OpKind::ShipDef,15,0,2}})CHECK(file.put(o));   // 0 and 1 are the words of local749: one cell and two
        const auto text=serialize(file);const std::string flat(text.begin(),text.end());CHECK(flat.find("shipdef 17 0 1")!=std::string::npos && flat.find("shipdef 15 0 2")!=std::string::npos);
        CHECK(parse(text,read,&lost) && !lost && read.find_keyed(OpKind::ShipDef,17,0)->c==1 && read.find_keyed(OpKind::ShipDef,15,0)->c==2);
        CHECK(given({OpKind::ShipDef,16,ShipFieldRapid,0}) && !read_ship(w,16,ShipFieldRapid) && !passes_rapids(r,16) && given({OpKind::ShipDef,11,ShipFieldRapid,1}) && passes_rapids(r,11));
    }
    CHECK(!has_forms({{OpKind::FormationDef,13,0,40},{OpKind::TraitDef,1,0,1}}) && has_forms({{OpKind::FormationDef,15,0,40}}) && has_forms({{OpKind::FormationDef,21,0,40}}) && has_forms({{OpKind::ForceShip,1,0,11}}) && has_forms({{OpKind::ForceForm,1,1,3}}) && has_forms({{OpKind::FormBase,21,0,3}}) && has_forms({text_op(1,TextNavyDesc,L"가")}));
    {   // an index file: the bank a resource lies in
        std::vector<uint8_t> d(16,0);memcpy(d.data(),"_DRK0000",8);const uint32_t head=16;memcpy(&d[8],&head,4);
        const auto entry=[&](uint32_t id,const char *where) {const size_t at=d.size(),n=strlen(where)+1,size=40+n;d.resize(at+((size+3)&~size_t(3)),0);memcpy(&d[at],"IDRK0000",8);const uint32_t v[2]={static_cast<uint32_t>(size),0};memcpy(&d[at+8],v,8);
            const uint32_t text=static_cast<uint32_t>(n);memcpy(&d[at+16],&text,4);memcpy(&d[at+36],&id,4);memcpy(&d[at+40],where,n);};
        entry(7u,"0@10#1");char sets_at[40];snprintf(sets_at,sizeof(sets_at),"1a0@%x#1e",ShipSetsRecord);entry(ShipSetsKtid,sets_at);entry(9u,"5@6");
        CHECK(rdb_bank_of(d.data(),d.size(),7,0)==1 && rdb_bank_of(d.data(),d.size(),ShipSetsKtid,ShipSetsRecord)==ShipBank && !rdb_bank_of(d.data(),d.size(),ShipSetsKtid,5) && !rdb_bank_of(d.data(),d.size(),9,0) && !rdb_bank_of(d.data(),d.size(),8,0));
        CHECK(!rdb_bank_of(d.data(),60,ShipSetsKtid,0) && !rdb_bank_of(nullptr,0,7,0));d[0]='x';CHECK(!rdb_bank_of(d.data(),d.size(),7,0));
    }
    {   // a new trait whose one work is its ship is there (an effect 1 that nothing reads) and on; one with an effect, and the original's own, are left alone
        uint8_t *none=f.make(off::TraitTable,300,0x100),*some=f.make(off::TraitTable,301,0x100),*old=f.make(off::TraitTable,30,0x100);none[off::TraitFlags]=8;some[off::TraitEffect]=5;
        const auto effect=[&](unsigned t,unsigned v) {return apply_trait_def(w,{OpKind::TraitDef,t,5,v});};
        const auto given=[&](const Op &o) {return apply_form_op(w,o,first);};
        for(const unsigned t:{300u,301u,30u})CHECK(given({OpKind::TraitShip,t,0,16}));
        CHECK(none[off::TraitFlags]==0x12 && trait_on(none) && none[off::TraitEffect]==ShipOnlyEffect && !read_trait_field(none,5) && !read_trait_field(none,6) && trait_in_use(w,300));
        CHECK(!some[off::TraitFlags] && some[off::TraitEffect]==5 && !old[off::TraitFlags] && !old[off::TraitEffect] && r.trait[300]==16 && r.trait[30]==16);
        CHECK(names::effect_reach(ShipOnlyEffect)==names::Reach::None && names::trait_problems(names::trait_view(none,300)).empty() && names::trait_view(none,300).ship==16);
        CHECK(trait_form_words(w,300)==L"대장이면 물에서 언제나 거북선에 탄다" && given({OpKind::FormBase,21,0,3}) && given(text_op(21,TextShipName,L"학익진")) && given({OpKind::TraitForm,300,1,21}) && trait_form_words(w,300).find(L"거북선에 탄다, ")!=std::wstring::npos && trait_form_words(w,300).find(L" → 학익진")!=std::wstring::npos && trait_form_words(w,300).size()<=50 && trait_form_words(w,302).empty() && given({OpKind::TraitForm,300,1,0}));
        CHECK(effect(300,7) && none[off::TraitEffect]==7 && effect(300,0) && none[off::TraitEffect]==ShipOnlyEffect && effect(30,0) && !old[off::TraitEffect]);   // an effect of its own and back
        CHECK(given({OpKind::TraitShip,300,0,0}) && given({OpKind::TraitForm,300,2,4}) && trait_on(none) && given({OpKind::TraitShip,300,0,16}));   // a formation of the land keeps it on as a ship does
        none[off::TraitEffect]=ShipOnlyEffectOld;CHECK(!read_trait_field(none,5) && given({OpKind::TraitShip,300,0,16}) && none[off::TraitEffect]==ShipOnlyEffect && none[off::TraitFlags]==0x12);   // a save of v18.8.7 or before
        rebuild_world_forms(w,{},first);
        CHECK(!none[off::TraitFlags] && !none[off::TraitEffect] && some[off::TraitEffect]==5 && !r.trait[300] && effect(300,0) && !none[off::TraitEffect] && !names::trait_problems(names::trait_view(none,300)).empty());
    }
    // ---- 툴팁: a force with ships of its own; the others keep the original's sentence
    CHECK(navy_words(w,1,L"").empty() && apply_form_op(w,{OpKind::ForceShip,1,2,15},first) && navy_words(w,1,L"")==L"Lv에 따라 함선개방(1:주가，5:몽충，10:판옥선)" && navy_words(w,2,L"").empty() && navy_words(w,2,L"내 글")==L"내 글" && navy_words(w,1,L"내 글")==L"내 글");
    // ---- a save: the troops have the original's numbers, always; a save of local749..756 has an original ship in another stage's place under its own number
    f.make(off::ArmyTable,0,0x80);uint8_t *a=ship_army(f,1,1,10,13),*b=ship_army(f,2,1,11,12),*c=ship_army(f,3,ArmyKindSupply,12,18),*d=ship_army(f,4,1,13,11);force_at(w,1)[ForceShipStage]=13;force_at(w,2)[ForceShipStage]=11;
    const auto whose=[&](const uint8_t *x) {return x==b || x==d?2u:1u;};const auto stands=[&](const uint8_t *x,unsigned place) {return form_in(r,whose(x),place,nobody);};
    CHECK(apply_form_op(w,{OpKind::ForceShip,2,0,12},first));r.on=0;CHECK(!settle_ships(w,whose,stands) && b[ArmyShipAt]==12);   // no such edit in this game: nothing is touched
    r.on=1;CHECK(settle_ships(w,whose,stands)==1 && b[ArmyShipAt]==11 && a[ArmyShipAt]==13 && c[ArmyShipAt]==18 && d[ArmyShipAt]==11 && !settle_ships(w,whose,stands));   // 몽충 for Lv1 was 12; now 11, and 몽충 stands there
    b[ArmyShipAt]=13;CHECK(!settle_ships(w,whose,stands) && b[ArmyShipAt]==13);b[ArmyShipAt]=11;   // made at another stage: the original leaves such a troop its ship, so do we
    {std::vector<Op> mark{{OpKind::ForceShip,1,2,15},{OpKind::UnitShip,9,0,18}};CHECK(!ships_are_plain(mark));drop_unit_ships(mark);CHECK(mark.size()==1);mark.push_back(plain_ships_mark());CHECK(ships_are_plain(mark));}
    r.on=0;
    // ---- 계승: a new ruler keeps all of it (by the number of the force), his letter too; a new force on the number gets nothing, nor after a load
    uint32_t letter=flag_word(L'조',0,10);
    CHECK(!letter_follows(letter,0,10,true) && !letter_follows(letter,0,12,false) && !letter_follows(letter,5,12,true) && letter_follows(letter,0,12,true) && flag_letter_of(letter,0,12)==L'조' && !flag_letter_of(letter,0,10));
    uint32_t named=flag_word(L'라',49,10);CHECK(!letter_follows(named,0,12,true));
    std::vector<Op> now{{OpKind::FlagLetter,1,0,flag_word(L'산',0,10)},{OpKind::ForceShip,1,2,15}},was{{OpKind::FlagLetter,1,0,letter}};
    keep_letter_owners(now,was);CHECK(now[0].c==flag_word(L'산',0,12));   // the scenario's letter of now, the ruler of the save
    std::vector<Op> game{{OpKind::ForceShip,1,2,15},{OpKind::ForceShip,2,2,18},{OpKind::FlagLetter,1,0,letter},{OpKind::CouncilRule,1,0,council_word(1,2)},text_op(1,TextNavyDesc,L"가"),{OpKind::TraitShip,1,0,16},{OpKind::ForceForm,1,3,21}};
    note_reborn(game,1);CHECK(game.size()==3 && game[0].a==2 && game[1].kind==OpKind::TraitShip && game[2].kind==OpKind::ForceReborn);
    game.push_back({OpKind::ForceShip,1,0,12});game.push_back({OpKind::CouncilRule,1,0,council_word(1,2)});CHECK(drop_reborn(game)==2 && game.size()==3 && !drop_reborn(game));   // the scenario file brought them again
    // ---- the same process, a game without ships after one with them
    for(const Op &o:{Op{OpKind::ForceShip,1,2,15},Op{OpKind::TraitShip,300,0,16},Op{OpKind::ForceForm,1,1,3},Op{OpKind::TraitForm,300,1,3},Op{OpKind::FormBase,21,0,3},Op{OpKind::ShipDef,16,ShipFieldRapid,0}})CHECK(put_form_op(r,o,first));
    list_worn(r);r.on=1;reset_forms(r);bool clean=!r.on;for(auto &x:r.stage)for(auto &y:x)clean=clean && !y;for(auto &x:r.land)for(auto &y:x)clean=clean && !y;for(auto &x:r.trait)clean=clean && !x;for(auto &x:r.trait_land)for(auto &y:x)clean=clean && !y;
    CHECK(clean && !r.defs[21].base && !r.worn_n[r.worn_now] && passes_rapids(r,13) && !passes_rapids(r,11) && read_ship(w,16,ShipFieldRapid));
    {   // a preset brought into another scenario: the force moves with its number
        std::vector<Drop> drops;const std::vector<Op> to=fit_ops(w,{{OpKind::ForceShip,7,2,15},text_op(7,TextNavyDesc,L"가"),{OpKind::TraitShip,30,0,16},{OpKind::ForceForm,7,1,21},{OpKind::FormBase,21,0,3}},{{7u,20u}},drops);
        CHECK(drops.empty() && to.size()==5 && to[3].a==2 && to[3].b==1 && to[4].a==21 && to[0].a==2 && to[1].a==2 && to[2].a==30);
        // edui1227-40: the shape comes with the formation; 「원작 그대로」 (0) is a shape and never takes the formation away
        const std::vector<Op> shaped=fit_ops(w,{{OpKind::FormBase,21,0,3},{OpKind::FormBase,21,1,5},{OpKind::FormBase,22,0,4},{OpKind::FormBase,22,1,7},{OpKind::FormBase,22,1,0},{OpKind::FormBase,120,0,1},{OpKind::FormBase,120,1,29},{OpKind::ForceForm,7,1,120}},{{7u,20u}},drops);
        CHECK(drops.empty() && shaped.size()==8);rebuild_forms(r,shaped,first);r.on=1;   // as a new game does it
        CHECK(form_there(r,21) && form_shape(r,21)==5 && form_there(r,22) && r.defs[22].base==4 && !form_shape(r,22) && form_there(r,120) && form_shape(r,120)==29 && r.land[2][1]==120);
        EditSet brought;for(const Op &o:shaped)CHECK(brought.put(o));CHECK(brought.ops.size()==7);EditSet reread;unsigned missed=0;CHECK(parse(serialize(brought),reread,&missed) && !missed && reread.ops.size()==7);
        CHECK(preset_kind(Op{OpKind::FormBase,21,1,5})==preset_kind(Op{OpKind::FormBase,21,0,3}));   // both or neither
        reset_forms(r);
    }
    {Probe p;uint32_t v=0;CHECK(op_fixed_value({OpKind::ForceShip,1,2,15},p,v) && v==15 && p.kind==PrForceShip && probe_value(w,p,nullptr)==0u && apply_form_op(w,{OpKind::ForceShip,1,2,15},first) && probe_value(w,p,nullptr)==15u);
     for(const Op &o:{Op{OpKind::FormFacing,1,FrontSide,9},Op{OpKind::FormFacing,LastForm,FrontParts-1,6}}) {CHECK(op_fixed_value(o,p,v) && v==o.c && p.kind==PrFormFacing && probe_value(w,p,nullptr)==0u && apply_form_op(w,o,first) && probe_value(w,p,nullptr)==o.c);}
     for(const Op &o:{Op{OpKind::FormMatch,32,match_b(32,MatchLess),7},Op{OpKind::FormMatch,LastForm,match_b(85,MatchMore),7},Op{OpKind::FormMatch,85,match_b(LastForm,MatchLess),7}}) {CHECK(op_fixed_value(o,p,v) && v==7 && p.kind==PrFormMatch && probe_value(w,p,nullptr)==0u && apply_form_op(w,o,first) && probe_value(w,p,nullptr)==7u);}
     CHECK(op_fixed_value({OpKind::ForceForm,1,2,3},p,v) && v==3 && p.kind==PrForceForm && !probe_value(w,p,nullptr) && apply_form_op(w,{OpKind::ForceForm,1,2,3},first) && probe_value(w,p,nullptr)==3u && op_fixed_value({OpKind::FormBase,21,0,4},p,v) && v==4 && !probe_value(w,p,nullptr));}
    reset_forms(r);
}
// audit1226-24: the scenario's own 조타 lines (river_castles.h).
static void test_form_numbers() {   // review1228: a formation of the player's has a number like a trait: a preset's own ones go beside those that are here
    std::set<unsigned> seen;Op all[]={{OpKind::FormBase,21,0,3},{OpKind::FormBase,120,1,2},{OpKind::FormBase,21,2,0x103},{OpKind::FormationDef,21,4,7},{OpKind::ShipDef,120,ShipFieldReach,1},text_op(21,TextShipName,L"가"),text_op(120,TextShipDesc,L"나"),{OpKind::ForceForm,1,1,21},{OpKind::TraitForm,5,14,120},{OpKind::FormMatch,21,match_b(120,MatchLess),4},{OpKind::NumberTag,NumberForm,21,9},{OpKind::FormFacing,21,5,2}};
    for(Op &o:all) {CHECK(op_valid(o));const Op was=o;unsigned n=0;CHECK(each_number(o,[&](NumberKind k,uint32_t &v) {if(k==NumberForm) {++n;v=v==21?120u:21u;}}) && n==(o.kind==OpKind::FormMatch?2u:1u) && op_valid(o));each_number(o,[&](NumberKind k,uint32_t &v) {if(k==NumberForm)v=v==21?120u:21u;});CHECK(o.a==was.a && o.b==was.b && o.c==was.c);}
    for(Op o:{Op{OpKind::FormationDef,3,1,7},Op{OpKind::ShipDef,15,0,1},text_op(16,TextShipName,L"가"),Op{OpKind::ForceForm,1,1,3},Op{OpKind::FormMatch,2,match_b(12,MatchMore),5},Op{OpKind::ForceForm,1,1,0}})each_number(o,[&](NumberKind k,uint32_t &) {CHECK(k!=NumberForm);});
    CHECK(!op_valid({OpKind::NumberTag,NumberForm,20,9}) && !op_valid({OpKind::NumberTag,NumberForm,121,9}) && op_valid({OpKind::NumberTag,NumberForm,120,9}) && made_of({{OpKind::FormBase,21,0,3},{OpKind::FormBase,22,0,0},{OpKind::FormBase,23,1,3}},NumberForm)==std::set<uint32_t>{21});
    // both have one on 21, theirs names itself in five ways; tags keep two apart that look the same and find one again that was changed since
    FormRules &r=form_rules();const FormRules kept=r;Fake f;World w=f.world();const auto stands=[&](std::initializer_list<unsigned> ids) {for(unsigned id=FirstOwnForm;id<=LastForm;++id)r.defs[id].base=0;for(const unsigned id:ids)r.defs[id].base=3;};
    const std::vector<Op> now{{OpKind::FormBase,21,0,3}},theirs{{OpKind::FormBase,21,0,3},{OpKind::ForceForm,1,2,21},{OpKind::FormBase,22,0,4},{OpKind::FormMatch,22,match_b(21,MatchShare),50}};const auto merge=[&](std::vector<Op> mine,std::vector<Op> ops,unsigned &lost,Without &out) {const Numbers n=merge_numbers(w,mine,ops,[](uint32_t) {return true;},lost,&out);renumber(ops,n);return ops;};
    unsigned lost=9;Without out;stands({21});CHECK(merge(now,theirs,lost,out)[1].c==21 && !lost && out.empty());                                  // word for word the same one
    std::vector<Op> tagged=theirs,mine=now;tagged.push_back({OpKind::NumberTag,NumberForm,21,5});mine.push_back({OpKind::NumberTag,NumberForm,21,6});
    {const auto v=merge(mine,tagged,lost,out);CHECK(!lost && v[0].a!=21 && v[0].a!=22 && v[1].c==v[0].a && v[2].a==22 && match_to(v[3].b)==v[0].a && v[3].a==22 && match_kind(v[3].b)==MatchShare && v[4].b==v[0].a);}
    mine={{OpKind::FormBase,40,0,9},{OpKind::NumberTag,NumberForm,40,5}};stands({40});{const auto v=merge(mine,tagged,lost,out);CHECK(!lost && v[0].a==40 && v[1].c==40 && match_to(v[3].b)==40 && v[2].a==22);}
    // one place left: one comes, the other stays out with everything that names it
    mine.clear();for(unsigned id=FirstOwnForm;id<=LastForm;++id) {r.defs[id].base=id==77?0:3;if(id!=77)mine.push_back({OpKind::FormBase,id,0,9});}
    {std::vector<Op> v=theirs;const Numbers n=merge_numbers(w,mine,v,[](uint32_t) {return true;},lost,&out);CHECK(lost==1 && out.size()==1 && out[0]==(std::pair<unsigned,uint32_t>(NumberForm,22)));unsigned gone=0;leave_out(v,out,[&](const Op &) {++gone;});renumber(v,n);CHECK(gone==2 && v.size()==2 && v[0].a==77 && v[1].c==77);}
    r=kept;
}
static void test_river_rule() {
    using namespace sedit;
    CHECK(op_valid({OpKind::RiverRule,28,RiverCastle,1}) && op_valid({OpKind::RiverRule,127,RiverCastle,RiverOrderMost}) && op_valid({OpKind::RiverRule,28,RiverHelped,1}) && op_valid({OpKind::RiverRule,33,RiverClosed,1}));
    CHECK(!op_valid({OpKind::RiverRule,0,RiverCastle,1}) && !op_valid({OpKind::RiverRule,55,RiverCastle,1}) && !op_valid({OpKind::RiverRule,28,RiverCastle,0}) && !op_valid({OpKind::RiverRule,28,RiverCastle,61}) && !op_valid({OpKind::RiverRule,28,3,1}) && !op_valid({OpKind::RiverRule,28,RiverClosed,2}));
    CHECK(keyed(OpKind::RiverRule) && load_level({OpKind::RiverRule,28,0,1}) && ground_bound({OpKind::RiverRule,28,0,1}) && preset_kind({OpKind::RiverRule,28,0,1})==PresetPlaces && planted({OpKind::RiverRule,28,0,1}));
    Scenario s;s.name=L"강";s.base=3;for(const Op &o:{Op{OpKind::RiverRule,28,0,2},Op{OpKind::RiverRule,25,0,3},Op{OpKind::RiverRule,28,0,1},Op{OpKind::RiverRule,25,RiverHelped,1},Op{OpKind::RiverRule,33,RiverClosed,1}})CHECK(s.edits.put(o));
    CHECK(s.edits.ops.size()==4);
    Scenario r;unsigned lost=0;CHECK(parse_scenario(serialize_scenario(s),r,&lost) && !lost && r.edits.ops.size()==4);
    uint8_t castle[RiverBases],closed[RiverBases];unsigned helped=0;river_table(r.edits.ops,castle,closed,helped);
    CHECK(castle[28]==1 && castle[25]==3 && !castle[33] && helped==25 && closed[33]==1 && !closed[28]);
    const Op moved=renumbered({OpKind::RiverRule,70,RiverCastle,2},[](unsigned a){return a+100;},[](unsigned b){return b+20;});CHECK(moved.a==90 && moved.b==RiverCastle && moved.c==2);
}
// edui1227 8-4: a 개성 in the window of a troop about to leave.
static void test_trait_show() {
    using namespace sedit;const auto op=[](uint32_t a,uint32_t c) {return Op{OpKind::TraitShow,a,0,c};};
    CHECK(op_valid(op(1,SortieAlways)) && op_valid(op(MaxTrait,SortieNever)) && op_valid(op(5,SortiePlain)));
    CHECK(!op_valid(op(0,1)) && op_valid(op(LastTrait,1)) && !op_valid(op(LastTrait+1,1)) && !op_valid(op(5,3)) && !op_valid({OpKind::TraitShow,5,1,1}));
    CHECK(keyed(OpKind::TraitShow) && load_level(op(5,1)) && !ground_bound(op(5,1)) && preset_kind(op(5,1))==PresetData);
    Scenario s;s.name=L"눈";s.base=3;for(const Op &o:{op(5,1),op(300,2),op(5,2)})CHECK(s.edits.put(o));CHECK(s.edits.ops.size()==2);
    Scenario r;unsigned lost=0;CHECK(parse_scenario(serialize_scenario(s),r,&lost) && !lost && r.edits.ops.size()==2);
    const Op *five=r.edits.find_keyed(OpKind::TraitShow,5,0),*other=r.edits.find_keyed(OpKind::TraitShow,300,0);CHECK(five && five->c==SortieNever && other && other->c==SortieNever);
    uint8_t *t=sortie_shows();memset(t,0,MaxTrait+1);t[5]=SortieAlways;t[6]=SortieNever;t[MaxTrait]=SortieAlways;
    CHECK(sortie_answer(5,0)==1 && sortie_answer(5,1)==1 && sortie_answer(6,1)==0 && sortie_answer(6,0)==0 && sortie_answer(7,1)==1 && sortie_answer(7,0)==0 && sortie_answer(MaxTrait,0)==1);
    CHECK(sortie_answer(0,0)==0 && sortie_answer(MaxTrait+1,0)==0 && sortie_answer(0xFFFFFFFFu,1)==1);memset(t,0,MaxTrait+1);
    unsigned hidden=0;for(unsigned e=1;e<=126;++e)hidden+=!sortie_effect(e);CHECK(hidden==56 && !sortie_effect(0) && !sortie_effect(127) && sortie_effect(5) && !sortie_effect(40) && sortie_effect(19) && sortie_effect(51));
}
