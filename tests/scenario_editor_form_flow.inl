// edui1228-1..13, 19 (user 2026-12-28 「새로만든 기능도 극한테스트나 여러 UI조합 테스트를 거쳐서 버그를 잡아내야함은 물론이야」): the screen of formations, pressed in the order a player presses it, with the
// smallest and the largest numbers, an officer whose five places are full, a trait another formation of his goes before, and 되돌리기 down to the first byte.
// h.exe <fonts> <png> formflow <0 small, 1 large>. Included by scenario_editor_panel_harness.cpp after scenario_editor_names_checks.inl.
namespace names {
using sedit::OpKind;
static presses::Shot at0;static std::string ops0;static size_t steps0;
static void hold() {step();at0=presses::take();ops0=presses::ops_text();steps0=edit::undo.size();}
static void back(size_t steps,const char *what) {   // so many presses of 되돌리기, and everything is as it was
    if(edit::undo.size()<=steps0) {wrong(std::string(what)+": nothing to take back");return;}
    for(size_t i=0;i<steps;++i)undo_last();
    step();if(edit::undo.size()!=steps0)wrong(std::string(what)+": the steps of it, "+std::to_string(edit::undo.size())+" and "+std::to_string(steps0));while(edit::undo.size()>steps0)undo_last();
    const std::vector<presses::Change> c=presses::changes_of(at0,presses::take());if(!c.empty())wrong(std::string(what)+": bytes are left, "+presses::show(c));if(presses::ops_text()!=ops0)wrong(std::string(what)+": edits are left, "+presses::ops_text().substr(0,200));
}
static void act(unsigned code) {press(HAct,code);}
static bool there(unsigned id,unsigned arg) {POINT at{};return find_hot(id,arg,at);}
static void number(unsigned arg,const std::wstring &t) {press(HName,(static_cast<unsigned>(TfNum)<<24)|arg);if(m.text_field!=TfNum) {wrong("the box of a number "+std::to_string(arg));return;}wipe_box();letters(t);enter();}
static uint32_t mask_of(unsigned n) {return sedit::field<uint32_t>(sedit::person_num(game_world(),n),0x12C);}
static void set_mask(unsigned n,uint32_t v) {sedit::field<uint32_t>(sedit::person_num(game_world(),n),0x12C)=v;}
static unsigned used_by(unsigned n,unsigned force,unsigned place) {const uint8_t *p=sedit::person_num(game_world(),n);return sedit::form_in(sedit::form_rules(),force,place,[&](unsigned t) {return officer_has(const_cast<uint8_t *>(p),t);});}
static void same(const char *what,long long is,long long want) {if(is!=want)wrong(std::string(what)+": "+std::to_string(is)+", not "+std::to_string(want));}
static void over(unsigned is) {same("what is open over the page",m.form_over,is);}
static void open_form(unsigned n) {set_tab(TabFormation);m.formation=n;m.form_over=OvNone;m.form_big=false;++rev;step();}
static void formations() {
    const auto w=[] {return game_world();};const sedit::FormRules &r=sedit::form_rules();
    part="a new formation";set_tab(TabFormation);step();const unsigned n=free_form();same("the first free number",n,sedit::FirstOwnForm);hold();
    act(ActFormStart);over(OvStart);press(HName,(static_cast<unsigned>(TfFormFrom)<<8)|3);over(OvNone);same("it is open",m.formation,n);same("made of",r.defs[n].base,3);
    if(m.text_field!=TfText || m.text_list!=sedit::TextShipName || m.text_about!=about_of(AbFormation,n) || !text_focus)wrong("the box of its name is open at once");
    wipe_box();letters(L"화차진");enter();if(ship_name(w(),n)!=L"화차진")wrong("its name",ship_name(w(),n));if(!form_named(w(),n))wrong("이름 has a tick");
    back(edit::undo.size()-steps0,"made and named");same("gone",sedit::form_there(r,n),0);
    act(ActFormStart);press(HName,(static_cast<unsigned>(TfFormFrom)<<8)|3);wipe_box();letters(L"화차진");enter();
    part="Esc in the name of a new one";hold();press(HName,(static_cast<unsigned>(TfText)<<8)|sedit::TextShipName);wipe_box();letters(L"버릴이름");leave();if(ship_name(w(),n)!=L"화차진" || edit::undo.size()!=steps0)wrong("Esc keeps the name",ship_name(w(),n));
    // ---- numbers: the least, the most, more than the most, nothing
    part="numbers";
    for(unsigned k=0;k<sedit::FormationFields;++k) {
        const unsigned most=caps::limit(k);hold();const unsigned first=ship_value(w(),n,k);
        number(0x600+k,L"0");same("the least",ship_value(w(),n,k),1);number(0x600+k,std::to_wstring(most));same("the most",ship_value(w(),n,k),most);number(0x600+k,L"9999");same("more than the most",ship_value(w(),n,k),most);
        number(0x600+k,L"");same("nothing written keeps it",ship_value(w(),n,k),most);number(0x600+k,std::to_wstring(first));same("the first again",ship_value(w(),n,k),first);while(edit::undo.size()>steps0+1)undo_last();back(edit::undo.size()-steps0,"the numbers");
    }
    part="Shift";hold();{const unsigned v=ship_value(w(),n,0);if(click(HPlus,0x600,now_+=10000,true))same("Shift and + is ten",ship_value(w(),n,0),std::min(v+10,caps::limit(0)));back(1,"Shift and +");}
    part="reach";ships::harness_reach=2;for(unsigned i=0;i<=sedit::ShipReachMost;++i) {act(ActFormReachTo0+i);same("사거리",ship_def(w(),n,sedit::ShipFieldReach),i);}hold();
    part="picture";act(ActFormMark);over(OvMark);hold();
    for(const unsigned v:{sedit::MarkOfShape+1,sedit::MarkOfShape+sedit::TroopShapes,1u,14u,16u}) {reveal[LFormMarks]=static_cast<int>(v);++rev;step();press(HFormMark,v);same("그림",mark_now(n),v);over(OvMark);}
    back(5,"five pictures");reveal[LFormMarks]=3;++rev;step();press(HFormMark,3);same("the picture of the one it is made of is no edit",edit::undo.size(),steps0);act(ActFormOverClose);over(OvNone);
    part="부대 모양";hold();act(ActFormShape);over(OvShape);act(ActShape0+7);same("모양",form_shape_now(n),7);same("its picture goes along",mark_now(n),sedit::MarkOfShape+7);
    act(ActShape0+3);same("모양",form_shape_now(n),3);same("along again",mark_now(n),sedit::MarkOfShape+3);act(ActFormMark);reveal[LFormMarks]=2;++rev;step();press(HFormMark,2);act(ActFormShape);act(ActShape0+5);same("a chosen picture stays",mark_now(n),2);
    act(ActShape0);same("원작 병사",form_shape_now(n),0);same("and the picture stays",mark_now(n),2);act(ActFormOverClose);back(5,"shapes and pictures");
    // ---- 앞·옆·뒤
    part="방향";open_form(n);hold();{facing::Own o;const facing::Rule *z=face_rule(n,o);if(!z || !o.plain)wrong("it begins as the original");}
    act(ActFaceTool0);act(ActFaceCell0);{facing::Own o;const facing::Rule *z=face_rule(n,o);if(!z || z->attack[0]!='0' || o.plain)wrong("a cell in front is taken out");}act(ActFacePlain);{facing::Own o;face_rule(n,o);if(!o.plain)wrong("원작과 같게");}
    act(ActFaceTable);{facing::Own o;face_rule(n,o);if(o.plain)wrong("추천값");}number(FaceArg,L"0");number(FaceArg+1,L"9999");{facing::Own o;const facing::Rule *z=face_rule(n,o);same("옆 the least",z->side,1);same("뒤 the most",z->rear,facing::ShareMost);}
    act(ActFacePlainAll);for(unsigned k=1;k<=sedit::LastForm;++k)if(form_here(w(),k)) {facing::Own o;if(face_rule(k,o) && !o.plain) {wrong("모두 원작과 같게, "+std::to_string(k));break;}}
    act(ActFaceTableAll);{unsigned k=0;for(const unsigned f:form_order(w(),true)) {facing::Own o;if(face_rule(f,o) && !o.plain)++k;}if(k<10)wrong("모두 추천값, "+std::to_string(k));}back(edit::undo.size()-steps0,"방향");
    // ---- 상성, beside it and in the whole table
    part="상성";hold();press(HFormPair,(n<<8)|1);same("the row",m.match_with,1);same("it strikes",m.match_takes,0);
    number(MatchArg+(1<<3)+sedit::MatchShare,L"150");same("비율",sedit::match_value(r,n,1,sedit::MatchShare),150);number(MatchArg+(1<<3)+sedit::MatchMore,L"99999");same("더하기 the most",sedit::match_value(r,n,1,sedit::MatchMore),sedit::match_most(sedit::MatchMore));
    number(MatchArg+(1<<3)+sedit::MatchLess,L"99999");same("빼기 the most",sedit::match_value(r,n,1,sedit::MatchLess),sedit::match_most(sedit::MatchLess));act(ActMatchPlain);if(!match_plain(n,1).empty())wrong("원작대로");
    press(HFormPair,(1<<8)|n);same("it is struck",m.match_takes,1);number(MatchArg+(1<<3)+4+sedit::MatchShare,L"0");same("the other way round",sedit::match_value(r,1,n,sedit::MatchShare),0);
    act(ActFormBig);same("the whole table",m.form_big,1);same("on the pair it showed",m.pair_a*1000+m.pair_d,1000+n);act(ActFormBigTurn);same("the other way round",m.pair_a*1000+m.pair_d,n*1000+1);
    if(!m.form_sea)act(ActFormBigShips);m.form_col=0;reveal[LFormBig]=16;++rev;step();press(HFormPair,(16<<8)|n);same("a ship strikes it",m.pair_a*1000+m.pair_d,16000+n);number(MatchArg+(n<<3)+sedit::MatchShare,L"40");same("written there",sedit::match_value(r,16,n,sedit::MatchShare),40);
    act(ActFormBigTold);if(!there(HFormPair,(16<<8)|n) || !there(HFormPair,(1<<8)|n) || there(HFormPair,(2<<8)|3))wrong("고친 것만");act(ActFormBigTold);
    reveal[LFormBig]=16;++rev;step();press(HFormPair,(16<<8)|n);act(ActFormPairPlain);if(!match_plain(16,n).empty())wrong("이 칸 원작대로");act(ActFormBig);same("닫기",m.form_big,0);act(ActMatchPlainAll);if(!match_plain_all(n).empty())wrong("상성 모두 지우기");
    back(edit::undo.size()-steps0,"상성");
    // ---- to a trait: 1..n of its holders. The first has all five places full, the second knows the place, the others know nothing
    part="to a trait";std::vector<unsigned> has;for(unsigned k=1;k<sedit::MaxPerson && has.size()<400;++k)if(uint8_t *p=sedit::person_num(w(),k))if(officer_has(p,5) && sedit::person_field_allowed(w(),k,sedit::FieldFormation))has.push_back(k);
    if(has.size()<4) {wrong("officers with trait 5");return;}
    const uint32_t full=1u<<1|1u<<2|1u<<3|1u<<5|1u<<6;std::vector<uint32_t> was;for(const unsigned k:has)was.push_back(mask_of(k));set_mask(has[0],full);set_mask(has[1],1u<<4);
    open_form(n);hold();act(ActFormGiveTrait);over(OvGive);same("the place it was made of is meant",m.form_place,3);if(there(HAct,ActFormGiveDo))wrong("nothing is chosen, and 주기 can be pressed");
    press(HFormPlace,4);reveal[LFormTo]=5;++rev;step();press(HFormWho,5);{const FormSeats s=form_seats(w(),true,4,5);same("those without room",s.full,1);same("who is shown knows the place",sedit::field<uint32_t>(s.officer,0x12C)>>4&1u,1);if(s.was.size()!=s.then.size())wrong("both rows have the same places");}
    act(ActFormGiveDo);over(OvNone);same("the rule",r.trait_land[5][4],n);same("one press",edit::undo.size()>steps0,1);
    same("no room: his places stay",mask_of(has[0]),full);for(size_t i=1;i<has.size();++i) {if(!(mask_of(has[i])>>4&1u)) {wrong("officer "+std::to_string(has[i])+" learns the place");break;}if(sedit::formation_mask_fit(w(),mask_of(has[i]))!=mask_of(has[i])) {wrong("more than five places");break;}}
    same("what he brings to the field",used_by(has[1],0,4),n);same("another place stays",used_by(has[1],0,2),2);if(session::message.find(L"모두 차서")==std::wstring::npos || session::message.find(L"켰습니다")==std::wstring::npos)wrong("who learned it, and who could not");
    back(1,"given to a trait");
    act(ActFormGiveTrait);press(HFormPlace,4);reveal[LFormTo]=5;++rev;step();press(HFormWho,5);act(ActFormGiveDo);const size_t given=edit::undo.size();
    part="given twice";act(ActFormGiveTrait);press(HFormPlace,4);reveal[LFormTo]=5;++rev;step();press(HFormWho,5);if(there(HAct,ActFormGiveDo))wrong("the same again can be pressed");act(ActFormOverClose);
    part="a second trait of his";{   // another formation of the player's, for another trait of the same officer in the same place: the smaller number goes first, and the page says so
        act(ActFormStart);press(HName,(static_cast<unsigned>(TfFormFrom)<<8)|1);enter();const unsigned second=m.formation;same("the second one",second,n+1);unsigned t2=0;for(const uint32_t t:sedit::trait_row(sedit::person_num(w(),has[1])))if(t && t!=5 && t<=sedit::LastTrait)t2=t;
        if(!t2) {const auto row=sedit::trait_row(sedit::person_num(w(),has[1]));unsigned slot=0;while(slot<sedit::TraitSlots && row[slot])++slot;t2=7;live_people_fields({sedit::Op{OpKind::PersonFieldSet,has[1],sedit::FieldTrait+slot,t2}});}
        const FormSeats s=[&] {m.formation=second;m.form_give=1u<<8;return form_seats(w(),true,4,t2);}();unsigned seen_now=0;for(const auto &z:s.then)if(z.first==4)seen_now=z.second;
        const unsigned officer=s.officer?[&] {for(unsigned k=1;k<sedit::MaxPerson;++k)if(sedit::person_num(w(),k)==s.officer)return k;return 0u;}():0u;
        act(ActFormGiveTrait);press(HFormPlace,4);reveal[LFormTo]=static_cast<int>(t2);++rev;step();press(HFormWho,t2);act(ActFormGiveDo);if(m.form_over)act(ActFormOverClose);if(officer)same("the page showed what he brings",used_by(officer,0,4),seen_now);same("the first of the two",used_by(has[1],0,4),n);
        while(edit::undo.size()>given)undo_last();m.formation=n;++rev;step();
    }
    part="another place";hold();press(HFormUse,use_arg({true,5,4,n},UsePlace));over(OvGive);if(there(HFormWho,5))wrong("who has it stays");press(HFormPlace,14);act(ActFormGiveDo);same("the old place is free",r.trait_land[5][4],0);same("the new one",r.trait_land[5][14],n);if(!(mask_of(has[1])>>14&1u))wrong("the new place is learned");
    same("the old place brings the original",used_by(has[1],0,4),4);back(1,"another place");
    part="all places";press(HFormUse,use_arg({true,5,4,n},UseAll));over(OvAll);press(HFormUse,use_arg({true,5,4,n},UseOut));same("taken out",r.trait_land[5][4],0);over(OvAll);back(1,"taken out");act(ActFormOverClose);
    press(HFormUse,use_arg({true,5,4,n},UseWho));over(OvWho);{const unsigned k=has[2];const size_t s=edit::undo.size();reveal[LGivePick]=static_cast<int>(k);pick(LGivePick,static_cast<int>(k));if(officer_has(sedit::person_num(w(),k),5))wrong("who has it gives it back");undo_last();same("one step",edit::undo.size(),s);}act(ActFormOverClose);over(OvNone);
    while(edit::undo.size()>given)undo_last();while(edit::undo.size()>=given)undo_last();
    // ---- to a trait of its own
    part="a trait of its own";open_form(n);hold();act(ActFormGiveTrait);press(HFormPlace,4);act(ActFormGiveNew);const unsigned made=sedit::free_new_trait(w());act(ActFormGiveDo);over(OvWho);
    if(sedit::trait_name(w(),made)!=L"화차진")wrong("the name of the trait",sedit::trait_name(w(),made));same("its rule",r.trait_land[made][4],n);same("who gets it is open",m.give,about_of(AbTrait,made));
    {const unsigned k=has[2];set_mask(k,0);pick(LGivePick,static_cast<int>(k));if(!officer_has(sedit::person_num(w(),k),made))wrong("a press gives it");if(!(mask_of(k)>>4&1u))wrong("and the place with it");same("he brings it",used_by(k,0,4),n);if(session::message.find(L"켰습니다")==std::wstring::npos)wrong("it says so");
     undo_last();step();same("되돌리기 takes both",mask_of(k),0);set_mask(k,was[2]);}
    {const unsigned k=has[0];pick(LGivePick,static_cast<int>(k));same("no room: his places stay",mask_of(k),full);if(session::message.find(L"모두 차서")==std::wstring::npos)wrong("it says why");undo_last();step();}
    act(ActFormOverClose);over(OvNone);back(1,"a trait of its own");
    // ---- to a force
    part="to a force";open_form(n);hold();act(ActFormGiveForce);press(HFormPlace,4);press(HFormWho,2);act(ActFormGiveDo);same("the rule",r.land[2][4],n);{const std::vector<presses::Change> c=presses::changes_of(at0,presses::take());for(const presses::Change &x:c)if(x.kind!='x') {wrong("nothing but the rule changes, "+presses::show(c));break;}}
    same("one of the force",used_by(has[1],2,4),n);same("one of another",used_by(has[1],3,4),4);back(1,"to a force");
    // ---- ships
    part="ships";open_form(16);hold();act(ActFormGiveTrait);if(there(HFormPlace,11))wrong("a ship of a trait has no place");reveal[LFormTo]=5;++rev;step();press(HFormWho,5);act(ActFormGiveDo);same("the rule",r.trait[5],16);for(unsigned i=0;i<sedit::ShipStages;++i)same("every stage",used_by(has[1],0,sedit::ShipFirst+i),16);back(1,"a ship to a trait");
    act(ActFormGiveForce);press(HFormPlace,sedit::ShipFirst+2);press(HFormWho,2);act(ActFormGiveDo);same("the rule",r.stage[2][2],16);same("one stage alone",used_by(has[1],2,sedit::ShipFirst),sedit::ShipFirst);act(ActFormRapid);same("격류",ship_def(w(),16,sedit::ShipFieldRapid),0);act(ActFormRapid);act(ActFormReachTo0+1);same("사거리 of a ship",ship_def(w(),16,sedit::ShipFieldReach),1);back(edit::undo.size()-steps0,"a ship to a force");
    // ---- the names of the originals, as often as wanted
    part="names of the originals";
    for(const unsigned k:{1u,14u,11u,16u}) {
        open_form(k);hold();const std::wstring first=ship_name(w(),k);for(const wchar_t *t:{L"가",L"여섯글자이름",L"둘"}) {press(HName,(static_cast<unsigned>(TfText)<<8)|sedit::TextShipName);wipe_box();letters(t);enter();if(ship_name(w(),k)!=t)wrong("written",ship_name(w(),k));}
        press(HName,(static_cast<unsigned>(TfText)<<8)|sedit::TextShipShort);wipe_box();letters(L"짧음");enter();act(ActFormNameBack);if(ship_name(w(),k)!=first)wrong("원래 이름으로",ship_name(w(),k));if(there(HAct,ActFormNameBack))wrong("once more can be pressed");back(edit::undo.size()-steps0,"names");
    }
    // ---- Esc: what lies on top goes first, and no press of it is lost
    part="Esc";open_form(n);hold();const auto esc=[] {push(EvKey,VK_ESCAPE);step();};
    for(const unsigned code:{unsigned(ActFormStart),unsigned(ActFormMark),unsigned(ActFormShape),unsigned(ActFormGiveTrait),unsigned(ActFormGiveForce)}) {act(code);if(!m.form_over)wrong("it opens");esc();over(OvNone);same("the page stays",ui_mode(),ModeForm);same("the formation stays",m.formation,n);}
    act(ActFormMark);act(ActFormFiles);over(OvFiles);esc();if(ui_mode()!=ModeForm)wrong("files: the page stays");while(m.form_over)esc();act(ActFormBig);esc();same("the table",m.form_big,0);same("the page stays",ui_mode(),ModeForm);if(edit::undo.size()!=steps0)wrong("Esc writes nothing");esc();if(ui_mode()==ModeForm)wrong("the last Esc leaves the page");
    // ---- 지우기 takes it out of every place
    part="지우기";open_form(n);act(ActFormGiveForce);press(HFormPlace,4);press(HFormWho,2);act(ActFormGiveDo);hold();act(ActFormDrop);if(sedit::form_there(r,n))act(ActFormDrop);same("gone",sedit::form_there(r,n),0);for(const sedit::Op &o:edit::current.ops)if(sedit::names_number(o,sedit::NumberForm,n)) {wrong("a line of it stays");break;}same("and out of the force",r.land[2][4],0);same("the original stands there",used_by(has[1],2,4),4);if(!form_here(w(),m.formation))wrong("another one is open");back(edit::undo.size()-steps0,"지우기");same("it is there again",r.land[2][4],n);
    // ---- a hundred of them
    part="a hundred";{open_form(n);unsigned count=0;while(free_form() && count<200) {act(ActFormStart);press(HName,(static_cast<unsigned>(TfFormFrom)<<8)|(1+count%10));leave();++count;}same("made by presses",count,99);if(there(HAct,ActFormStart))wrong("one more can be pressed");
        std::wstring why;for(const Surface &f:surfaces)(void)f;press(HLocked,[&] {for(const HotRect &h:hots)if(h.id==HLocked)return h.arg;return 0u;}());if(session::message.find(L"100개")==std::wstring::npos)wrong("it says why");
        open_form(sedit::LastForm);reveal[LFormList]=static_cast<int>(sedit::LastForm);++rev;step();if(!there(HForm,sedit::LastForm))wrong("the last one is in the list");act(ActFormGiveForce);press(HFormPlace,1);press(HFormWho,3);act(ActFormGiveDo);same("the last one is given",r.land[3][1],sedit::LastForm);}
    for(size_t i=0;i<has.size();++i)set_mask(has[i],was[i]);
}
static void forms_run() {
    now_=200000;who_="formations";presses::remember();ships::harness_reach=2;facing::harness_works=true;session::blocked=false;fixdefs::start_forms(game_world());edit::reset_current(1);step();
    const std::vector<uint8_t> first=presses::take().bytes;formations();while(!edit::undo.empty())undo_last();if(presses::take().bytes!=first)wrong("the end: the first bytes");if(!edit::current.ops.empty())wrong("the end: no edit is left, "+std::to_string(edit::current.ops.size()));
    presses::put_back();printf("  forms: %u bad\n",bad);total_misses+=bad;
}
}
