// map1225-4·8: 「만들어서 바로 주기」 and 「무장에게 주기」 pressed through the screen (included in namespace screen of scenario_editor_panel_harness.cpp after
// scenario_editor_people_press.inl). A slot, a new thing, 완료: the officer has it, one 되돌리기 takes both, 취소 leaves nothing, another officer never gets it.
static void make_checks(const std::wstring &dir,ULONGLONG &now) {
    const sedit::World w=game_world();
    const auto pick=[&](unsigned list,int value) {
        const std::vector<int> &v=row_values[list];size_t i=0;while(i<v.size() && v[i]!=value)++i;if(i==v.size()) {miss("make: a row of the list",static_cast<long long>(list)<<16|value);return;}
        reveal[list]=value;++rev;settle(now+=10000);click(HRow,(list<<16)|static_cast<unsigned>(i),now+=10000);
    };
    const auto write=[&](unsigned field,unsigned kind,const wchar_t *t) {click(HName,(field<<8)|kind,now+=10000);m.text.clear();m.caret=0;type(t,now+=10000);};
    const auto value=[&](unsigned n,unsigned f) {return static_cast<unsigned>(table_value(sedit::person_num(w,n),f));};
    const size_t steps=edit::undo.size(),ops=edit::current.ops.size();keep_ops(nullptr);
    const auto undo_to=[&](size_t n) {while(edit::undo.size()>n)undo_last();settle(now+=10000);};
    for(unsigned kind=0;kind<2;++kind) {
        const bool tactic=kind==1;const unsigned first=tactic?sedit::FieldTactic:sedit::FieldTrait,slots=tactic?sedit::TacticSlots:sedit::TraitSlots,make=tactic?ActMakeTactic:ActMakeTrait,who=21,other=33;
        const auto free_one=[&]{return tactic?sedit::free_tactic(w,sedit::own_shape(31)):sedit::free_new_trait(w);};
        const auto thing_bytes=[&](unsigned id) {return tactic?bytes_of(sedit::tactic_at(w,id),0,0x90):bytes_of(sedit::trait_at(w,id),0x10,0xC0);};
        set_tab(TabBase);m.people_all=true;m.owner_target=0;m.base_mode=1;m.person=static_cast<int>(who);m.page=1;m.picker=0;settle(now+=10000);
        const std::vector<uint8_t> officer=bytes_of(sedit::person_num(w,who),0x10,0x198),his=bytes_of(sedit::person_num(w,other),0x10,0x198);const unsigned id=free_one(),slot=[&]{if(value(who,first+1))return first+1;unsigned k=first;while(value(who,k))++k;return k;}();const std::vector<uint8_t> blank=thing_bytes(id);
        click(HSlot,slot,now+=10000);if(m.picker!=slot)miss("a slot opens its list",m.picker);shot(dir,tactic?L"a0_slot_tactic":L"a0_slot_trait");
        click(HAct,make,now+=10000);if(!m.make.kind || m.copy_pick==CopyNone || edit::undo.size()!=steps)miss("new: asks what to start from, nothing is written yet",m.make.kind);shot(dir,tactic?L"a1_from_tactic":L"a1_from_trait");
        click(HAct,ActCopyClose,now+=10000);if(m.make.kind || m.person!=static_cast<int>(who) || edit::undo.size()!=steps)miss("closed before a choice: nothing happened");
        click(HSlot,slot,now+=10000);click(HAct,make,now+=10000);pick(LCopyPick,tactic?31:5);
        if(value(who,slot)!=id || m.make.id!=id || thing_name(w,tactic,id).empty())miss("made: it stands in the slot at once",value(who,slot));
        const size_t handed=edit::undo.size();   // the thing and the slot: the steps after it are its names and numbers
        shot(dir,tactic?L"a2_made_tactic":L"a2_made_trait");
        if(tactic) {write(TfText,sedit::TextTacticName,L"번개");click(HAct,ActLookPick,now+=10000);if(!m.look_pick)miss("its pictures open inside the flow");shot(dir,L"a3_made_look");click(HAct,ActLookPart0+LookCutTactic,now+=10000);shot(dir,L"a4_board_cut");pick(LLookPick,33);if(sedit::read_tactic(w,id,sedit::TacticFieldCut)!=33 || m.look_part)miss("a picture of the board",sedit::read_tactic(w,id,sedit::TacticFieldCut));
            click(HAct,ActLookPart0+LookLetterTactic,now+=10000);shot(dir,L"a5_board_letter");click(HAct,ActLookPart0,now+=10000);click(HAct,ActLookClose,now+=10000);if(m.look_pick || !m.make.kind)miss("back to what is being made");}
        else write(TfTrait,0,L"번개눈");
        if(thing_name(w,tactic,id)!=(tactic?L"번개":L"번개눈"))miss("its name is written inside the flow");
        const size_t made=edit::undo.size();click(HAct,ActMakeDone,now+=10000);if(m.make.kind || m.person!=static_cast<int>(who) || m.page!=1 || m.picker || value(who,slot)!=id || edit::undo.size()!=made)miss("완료 goes back to him, he has it",value(who,slot));
        shot(dir,tactic?L"a6_done_tactic":L"a6_done_trait");keep_ops(tactic?"new tactic given":"new trait given");
        {sedit::EditSet back_in;unsigned skipped=0;if(!sedit::parse(sedit::serialize(edit::current),back_in,&skipped) || skipped || back_in.ops.size()!=edit::current.ops.size())miss("the file holds the thing and who has it",skipped);
         bool given=false,thing=false;for(const sedit::Op &o:back_in.ops) {given=given || (o.kind==sedit::OpKind::PersonFieldSet && o.a==who && o.b==slot && o.c==id);thing=thing || (o.a==id && o.kind==(tactic?sedit::OpKind::TacticDef:sedit::OpKind::TraitDef));}if(!given || !thing)miss("both are in the file");}
        undo_to(handed);if(edit::undo.size()!=handed || value(who,slot)!=id)miss("undone up to the making: he still has it",static_cast<long long>(edit::undo.size()));
        undo_last();settle(now+=10000);if(edit::undo.size()!=steps)miss("the last one takes the thing and the slot",static_cast<long long>(edit::undo.size()));
        if(edit::current.ops.size()!=ops || bytes_of(sedit::person_num(w,who),0x10,0x198)!=officer || thing_bytes(id)!=blank)miss("undone: he and the thing are as they were",static_cast<long long>(edit::current.ops.size()));
        // one 되돌리기 right after making takes both; 취소 too, with names and numbers written meanwhile
        click(HSlot,slot,now+=10000);click(HAct,make,now+=10000);pick(LCopyPick,tactic?31:5);undo_last();settle(now+=10000);
        if(edit::undo.size()!=steps || value(who,slot)==id || thing_bytes(id)!=blank || m.make.kind)miss("one 되돌리기 takes the thing and the slot",static_cast<long long>(edit::undo.size()));
        click(HSlot,slot,now+=10000);click(HAct,make,now+=10000);pick(LCopyPick,tactic?31:5);if(tactic)write(TfText,sedit::TextTacticName,L"취소");else write(TfTrait,0,L"취소");
        click(HAct,ActMakeCancel,now+=10000);if(edit::undo.size()!=steps || edit::current.ops.size()!=ops || thing_bytes(id)!=blank || bytes_of(sedit::person_num(w,who),0x10,0x198)!=officer || m.make.kind)miss("취소 leaves nothing",static_cast<long long>(edit::undo.size()));
        // another officer meanwhile
        click(HSlot,slot,now+=10000);click(HAct,make,now+=10000);m.person=static_cast<int>(other);m.page=1;++rev;settle(now+=10000);if(m.make.kind)miss("another officer: the choice is closed");
        if(!row_values[LCopyPick].empty())push(EvPress,HRow,(LCopyPick<<16)|1u);settle(now+=10000);if(edit::undo.size()!=steps || bytes_of(sedit::person_num(w,other),0x10,0x198)!=his)miss("he never gets it",static_cast<long long>(edit::undo.size()));
        // his own copy of what others have too
        m.person=static_cast<int>(who);m.page=1;m.picker=0;++rev;settle(now+=10000);unsigned held=0;for(unsigned k=0;k<slots && !held;++k)if(value(who,first+k) && thing_holders(w,tactic,value(who,first+k))>1)held=first+k;
        if(!held) {const unsigned give=value(other,first)?value(other,first):5u;live_person_field(other,first,give);live_person_field(who,first,give);held=first;++rev;settle(now+=10000);if(value(who,first)!=give || thing_holders(w,tactic,give)<2)miss("two officers of one thing",value(who,first));}
        {const size_t at=edit::undo.size();const unsigned was=value(who,held),many=thing_holders(w,tactic,was);click(HSlot,held,now+=10000);shot(dir,tactic?L"a7_slot_held_tactic":L"a7_slot_held_trait");click(HAct,ActMakeOwn,now+=10000);
         if(value(who,held)==was || thing_holders(w,tactic,was)!=many-1 || m.make.id!=value(who,held))miss("이 무장만 고치기: a copy of his own",value(who,held));
         escape(now);settle(now+=10000);if(m.make.kind || m.person!=static_cast<int>(who))miss("Esc: finished, back to him");undo_to(at);if(value(who,held)!=was)miss("and undone",value(who,held));
         click(HSlot,held,now+=10000);click(HAct,ActMakeAll,now+=10000);if(m.make.id!=was || m.make.made || edit::undo.size()!=at)miss("모두 고치기 opens the thing itself",m.make.id);shot(dir,tactic?L"a8_all_tactic":L"a8_all_trait");click(HAct,ActMakeDone,now+=10000);}
        undo_to(steps);
        // from the thing: 무장에게 주기
        set_tab(tactic?TabTactic:TabTrait);const unsigned thing=tactic?31u:5u;(tactic?m.tactic:m.trait)=thing;settle(now+=10000);
        click(HAct,ActGive,now+=10000);if(!m.give || row_values[LGivePick].size()<400)miss("무장에게 주기 lists the officers",static_cast<long long>(row_values[LGivePick].size()));shot(dir,tactic?L"a9_give_tactic":L"a9_give_trait");
        unsigned room=0,full=0;sedit::each_person(w,[&](unsigned n,uint8_t *p) {if(!sedit::person_field_allowed(w,n,first))return;unsigned used=0;bool has=false;for(unsigned k=0;k<slots;++k) {const unsigned v=static_cast<unsigned>(table_value(p,first+k));used+=v!=0;has=has || v==thing;}if(!has && used<slots && !room)room=n;if(!has && used==slots && !full)full=n;});
        const unsigned before=thing_holders(w,tactic,thing);pick(LGivePick,static_cast<int>(room));if(thing_holders(w,tactic,thing)!=before+1 || edit::undo.size()!=steps+1)miss("a press gives it",room);
        pick(LGivePick,static_cast<int>(room));if(thing_holders(w,tactic,thing)!=before)miss("another press takes it back",room);
        if(!full) {full=room;for(unsigned k=0;k<slots;++k)if(!value(full,first+k))live_person_field(full,first+k,thing+1+k);settle(now+=10000);}
        {const size_t at=edit::undo.size();pick(LGivePick,static_cast<int>(full));if(m.give_full!=full || edit::undo.size()!=at)miss("no empty slot: asks which one",m.give_full);shot(dir,tactic?L"b0_give_full_tactic":L"b0_give_full_trait");
         click(HAct,ActGiveSlot0+slots-1,now+=10000);if(value(full,first+slots-1)!=thing || m.give_full)miss("the chosen slot takes it",value(full,first+slots-1));}
        click(HAct,ActGiveHeld,now+=10000);if(row_values[LGivePick].size()!=thing_holders(w,tactic,thing))miss("가진 무장",static_cast<long long>(row_values[LGivePick].size()));
        click(HAct,ActGiveClose,now+=10000);if(m.give)miss("뒤로");undo_to(steps);
        (tactic?m.tactic:m.trait)=0;
        // 집중 편집, three officers at once: each his first empty slot, one step
        click(HAct,ActTable,now+=10000);table_clear();m.t_filters=false;m.t_kind=0;unsigned three=0;sedit::each_person(w,[&](unsigned n,uint8_t *p) {if(three<3 && sedit::person_field_allowed(w,n,first) && !table_value(p,first+slots-1)) {table_mark(n,true);++three;}});++m.t_sel_serial;table_settle();settle(now+=10000);
        m.t_field=tactic?static_cast<unsigned>(PkTacticIn):static_cast<unsigned>(PkTraitIn);++rev;settle(now+=10000);shot(dir,tactic?L"b1_many_tactic":L"b1_many_trait");const std::vector<unsigned> all=table_chosen();
        click(HAct,make,now+=10000);if(m.make.who!=all)miss("made for all three",static_cast<long long>(m.make.who.size()));pick(LCopyPick,tactic?31:5);if(thing_holders(w,tactic,id)!=all.size())miss("all three have it",thing_holders(w,tactic,id));shot(dir,tactic?L"b2_many_made_tactic":L"b2_many_made_trait");
        click(HAct,ActMakeDone,now+=10000);if(m.make.kind || !m.table || table_chosen()!=all)miss("back in 집중 편집, still chosen");undo_last();settle(now+=10000);if(edit::undo.size()!=steps || thing_holders(w,tactic,id))miss("one 되돌리기 for all three",static_cast<long long>(edit::undo.size()));
        table_clear();++m.t_sel_serial;m.t_field=0;click(HAct,ActTable,now+=10000);
    }
    if(edit::undo.size()!=steps || edit::current.ops.size()!=ops)miss("make: everything is undone",static_cast<long long>(edit::undo.size()));
}
