// audit1226-2 (included in namespace screen of scenario_editor_panel_harness.cpp): a force born on the number of a dead one gets nothing of what the edits gave the dead one, in a game
// that has a letter or a council and no ship. The first such edit puts the hook of 2DA030 in; the bundle of the ships stays out. A mock check, not an in-game check.
static void reborn_checks() {
    using namespace sedit;const World w=game_world();const std::vector<Op> kept=edit::current.ops;edit::current.ops.clear();
    const bool had=new_force::asked,ships_had=ships::asked,ready=fixdefs::forms_ready;new_force::asked=ships::asked=fixdefs::forms_ready=false;
    const auto give=[&](const Op &o) {if(!fixdefs::write_op(w,o))miss("an edit of a force is taken",static_cast<long long>(o.kind));edit::current.ops.push_back(o);};
    for(unsigned k=0;k<2;++k) {
        flags::reset();councils::clear(1,0);councils::clear(2,0);edit::current.ops.clear();new_force::asked=false;
        const Op letter{OpKind::FlagLetter,1,0,flag_word(L'산',0,10)},other{OpKind::FlagLetter,2,0,flag_word(L'강',0,11)},seats{OpKind::CouncilRule,1,0,council_word(5,7)};
        if(new_force::hooked())miss("no edit, no hook");
        give(k?seats:letter);if(!new_force::hooked())miss("the first edit of a force puts the hook in",k);if(ships::asked || fixdefs::forms_ready)miss("without the ships",k);
        give(other);give(k?letter:seats);const unsigned room=council_room(w,1,0);if(!flags::read(1) || !flags::read(2) || room!=5)miss("the edits stand",static_cast<long long>(room));
        new_force::taken(1);
        if(flags::read(1) || council_room(w,1,0)==5)miss("the new force has neither the letter nor the seats",k);
        if(!flags::read(2) || edit::current.ops.size()!=2 || edit::current.ops[0].a!=2 || edit::current.ops[1].kind!=OpKind::ForceReborn)miss("the other force keeps its own",static_cast<long long>(edit::current.ops.size()));
        // a save, and the scenario file brings the letter again: the mark of the save takes it away
        std::vector<Op> again=edit::current.ops;again.push_back(letter);again.push_back(seats);if(drop_reborn(again)!=2 || again.size()!=2)miss("after a load too",static_cast<long long>(again.size()));
        const size_t n=edit::current.ops.size();new_force::taken(3);if(edit::current.ops.size()!=n)miss("a force without edits leaves nothing");
    }
    flags::reset();councils::clear(1,0);edit::current.ops=kept;new_force::asked=had;ships::asked=ships_had;fixdefs::forms_ready=ready;
}
