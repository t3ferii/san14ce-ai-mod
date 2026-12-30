// Dragging (edui1227, scenario_editor_drag.inl): every thing that can be held, a place that takes it, one that does not, Esc, one 되돌리기; the faces of the bound ones on the map.
// Included in namespace screen of scenario_editor_panel_harness.cpp after scenario_editor_recent_checks.inl.
static bool hold_of(unsigned id,unsigned arg,ULONGLONG &now) {POINT p{};if(!find_hot(id,arg,p)) {miss("nothing to hold",static_cast<long long>(id)<<16|arg);return false;}mouse(WM_MOUSEMOVE,p);mouse(WM_LBUTTONDOWN,p);edit_frame(now+=20);return true;}
static std::wstring hold_over(unsigned hex,ULONGLONG &now) {over_map(hex);edit_frame(now+=20);edit_frame(now+=20);return badge::last;}
static std::wstring hold_on(unsigned id,unsigned arg,ULONGLONG &now) {POINT p{};if(!find_hot(id,arg,p)) {miss("no place to let go",static_cast<long long>(id)<<16|arg);return {};}mouse(WM_MOUSEMOVE,p);edit_frame(now+=20);edit_frame(now+=20);return badge::last;}
static void let_go(unsigned hex,ULONGLONG &now) {mouse(WM_LBUTTONUP,on_screen(hex));settle(now+=10000);}
static void let_go_on(unsigned id,unsigned arg,ULONGLONG &now) {POINT p{};if(find_hot(id,arg,p))mouse(WM_LBUTTONUP,p);settle(now+=10000);}
static bool says(const std::wstring &s,const std::wstring &part) {return s.find(part)!=std::wstring::npos;}
static void drag_checks(const std::wstring &dir,ULONGLONG &now) {
    const sedit::World w=game_world();const size_t steps=edit::undo.size();const auto fresh_map=[&](unsigned b) {go_home();m.home=false;set_tab(TabBase);m.people_all=false;choose_base(b);look(centre[b],46);++rev;settle(now+=10000);};
    const auto all_back=[&] {while(edit::undo.size()>steps)undo_last();++rev;settle(now+=10000);};const auto one=[&](const char *what) {if(edit::undo.size()!=steps+1)miss(what,static_cast<long long>(edit::undo.size())-static_cast<long long>(steps));};
    // two forces with two bases or more, a plain officer of the first with a trait and a room for one more, one of the second
    unsigned mine=0,from=0,other=0,to=0,empty=0;
    const auto count=[&](unsigned f) {unsigned n=0;for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))n+=sedit::base_force(w,b)==f;return n;};
    const auto plain_at=[&](unsigned b,unsigned but=0) {unsigned got=0;sedit::each_person(w,[&](unsigned n,uint8_t *p) {if(!got && n!=but && sedit::field<uint8_t>(p,sedit::off::PersonStatus)==sedit::StPlain && place_of(w,p)==b)got=n;});return got;};
    for(unsigned b=1;b<=46;++b) {const unsigned f=sedit::base_force(w,b);if(!f) {if(!empty && sedit::building_at(w,b) && centre[b] && centre[b]<sedit::HexCount && base_pick(centre[b])==b)empty=b;continue;}if(!from && count(f)>1 && plain_at(b)) {from=b;mine=f;}else if(from && !to && f!=mine && count(f)>1 && plain_at(b)) {to=b;other=f;}}
    if(!from || !to) {miss("two forces to drag between",from*100+to);return;}
    const unsigned who=plain_at(from),his=plain_at(to);const auto at=[&](unsigned n) {return place_of(w,sedit::person_num(w,n));};
    const auto mate_now=[&] {fresh_map(from);unsigned got=0;for(const HotRect &r:surfaces[SurfFaces].hots)if(!got && r.id==HFace && r.arg!=who && sedit::field<uint8_t>(sedit::person_num(w,r.arg),sedit::off::PersonStatus)==sedit::StPlain)got=r.arg;return got;};   // one whose face is in the row below
    const auto tell_words=[](const std::wstring &s) {char t[600]={};WideCharToMultiByte(CP_UTF8,0,s.c_str(),-1,t,599,nullptr,nullptr);printf("  said: %s\n",t);};
    // ---- an officer from the large face of his card
    fresh_map(to);open_person(who);++rev;settle(now+=10000);
    if(hold_of(HAct,ActCardFace,now)) {
        const std::wstring words=hold_over(centre[to],now);if(!says(words,L"→") || !says(words,base_name(w,to)) || !says(words,L"무장이 됩니다"))miss("what will happen to him",static_cast<long long>(words.size()));
        shot(dir,L"150_drag_officer");let_go(centre[to],now);if(at(who)!=to)miss("the face of the card dropped on a city",at(who));one("one 되돌리기 for a drag");all_back();if(at(who)!=from)miss("and back",at(who));
    }
    open_person(who);++rev;settle(now+=10000);if(hold_of(HAct,ActCardFace,now)) {hold_over(centre[to],now);push(EvKey,VK_ESCAPE);edit_frame(now+=20);if(!badge::last.empty() || m.person!=static_cast<int>(who))miss("Esc lets go, the card stays",m.person);let_go(centre[to],now);if(at(who)!=from || edit::undo.size()!=steps)miss("Esc: nothing changes",at(who));}
    open_person(who);m.page=1;++rev;settle(now+=10000);click(HAct,ActCardFace,now+=10000);if(m.page!=5)miss("a press opens the faces as before",m.page);all_back();
    if(empty) {fresh_map(empty);open_person(who);look(centre[empty],46);++rev;settle(now+=10000);if(hold_of(HAct,ActCardFace,now)) {{const std::wstring words=hold_over(centre[empty],now);if(!says(words,L"재야")) {miss("an empty city: 재야",empty);tell_words(words);}}let_go(centre[empty],now);all_back();}}
    if(const unsigned ruler=ruler_of(w,mine)) {fresh_map(to);open_person(ruler);++rev;settle(now+=10000);if(hold_of(HAct,ActCardFace,now)) {const unsigned had=at(ruler);if(!says(hold_over(centre[to],now),L"군주·도독은"))miss("a ruler cannot be dragged");let_go(centre[to],now);if(at(ruler)!=had || edit::undo.size()!=steps)miss("he stays",at(ruler));}}
    // ---- a flag: from the row of the list and from the head of the force's page
    {fresh_map(to);set_tab(TabForce);m.force_open=false;m.force_mode=0;reveal[LForce2]=static_cast<int>(mine);++rev;settle(now+=10000);const std::vector<int> &rows=row_values[LForce2];const auto i=std::find(rows.begin(),rows.end(),static_cast<int>(mine));
     if(i==rows.end())miss("his row in the list of forces",mine);else {const unsigned arg=(LForce2<<16)|static_cast<unsigned>(i-rows.begin());
        if(hold_of(HRow,arg,now)) {const std::wstring words=hold_over(centre[to],now);if(!says(words,L"꽂기"))miss("what the flag does",static_cast<long long>(words.size()));shot(dir,L"151_drag_flag");let_go(centre[to],now);if(sedit::base_force(w,to)!=mine)miss("the flag in the city",sedit::base_force(w,to));one("one 되돌리기 for a flag");all_back();if(sedit::base_force(w,to)!=other)miss("the old owner again",sedit::base_force(w,to));}
        set_tab(TabForce);m.force_open=false;++rev;settle(now+=10000);click(HRow,arg,now+=10000);if(!m.force_open || m.force_a!=static_cast<int>(mine))miss("a press on the row opens the force",m.force_a);}
     look(centre[to],46);++rev;settle(now+=10000);if(hold_of(HFlag,mine,now)) {hold_over(centre[to],now);let_go(centre[to],now);if(sedit::base_force(w,to)!=mine)miss("the flag of the page",sedit::base_force(w,to));all_back();}
     // all his other places taken first: the last one is refused, in words and in fact
     {const int was=m.owner_force;m.owner_force=static_cast<int>(mine);for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))if(sedit::base_force(w,b)==other && !last_of_force(w,b))apply_base_owner(w,b);m.owner_force=was;}
     unsigned last=0;for(unsigned b=1;b<=46 && !last;++b)if(sedit::base_force(w,b)==other && last_of_force(w,b))last=b;const size_t taken=edit::undo.size();
     if(last) {set_tab(TabForce);m.force_a=static_cast<int>(mine);m.force_open=true;m.force_mode=0;look(centre[last],46);++rev;settle(now+=10000);if(hold_of(HFlag,mine,now)) {const unsigned had=sedit::base_force(w,last);if(!says(hold_over(centre[last],now),L"마지막"))miss("the last city is not taken");let_go(centre[last],now);if(sedit::base_force(w,last)!=had || edit::undo.size()!=taken)miss("it stays",last);}}
     else miss("a force with one place",other);
     all_back();}
    // ---- a trait and a tactic of the card on a face of the row below
    {const unsigned mate=mate_now();if(!mate)miss("two officers in one city",from);else {
        const auto slot=[&](unsigned n,unsigned field) {return static_cast<unsigned>(table_value(sedit::person_num(w,n),field));};const auto has=[&](unsigned n,unsigned first,unsigned slots,unsigned id) {for(unsigned k=0;k<slots;++k)if(slot(n,first+k)==id)return true;return false;};
        unsigned free_trait=0;for(unsigned t=1;t<=60 && !free_trait;++t)if(sedit::trait_at(w,t) && !has(who,sedit::FieldTrait,sedit::TraitSlots,t) && !has(mate,sedit::FieldTrait,sedit::TraitSlots,t))free_trait=t;
        std::vector<sedit::Op> clear;for(unsigned k=1;k<sedit::TraitSlots;++k)clear.push_back(sedit::Op{sedit::OpKind::PersonFieldSet,mate,sedit::FieldTrait+k,0});live_people_fields(clear);live_person_field(who,sedit::FieldTrait,free_trait);const size_t base=edit::undo.size();
        fresh_map(from);open_person(who);m.page=1;++rev;settle(now+=10000);unsigned field=0;for(unsigned k=0;k<sedit::TraitSlots;++k)if(slot(who,sedit::FieldTrait+k)==free_trait)field=sedit::FieldTrait+k;
        if(hold_of(HSlot,field,now)) {const std::wstring words=hold_on(HFace,mate,now);if(!says(words,L"주기"))miss("what the trait does",static_cast<long long>(words.size()));shot(dir,L"152_drag_trait");let_go_on(HFace,mate,now);
            if(!has(mate,sedit::FieldTrait,sedit::TraitSlots,free_trait) || !has(who,sedit::FieldTrait,sedit::TraitSlots,free_trait))miss("both have the trait",free_trait);if(edit::undo.size()!=base+1)miss("one 되돌리기 for a trait",static_cast<long long>(edit::undo.size()-base));if(m.picker || m.person!=static_cast<int>(who))miss("the card stays open",m.person);}
        if(hold_of(HSlot,field,now)) {if(!says(hold_on(HFace,mate,now),L"이미"))miss("he has it already");let_go_on(HFace,mate,now);if(edit::undo.size()!=base+1)miss("nothing is given twice");}
        click(HSlot,field,now+=10000);if(m.picker!=field)miss("a press opens the list of the slot",m.picker);m.picker=0;
        all_back();}
    // ---- a treasure: on a face, on a city
    unsigned thing=0;for(unsigned t=1;t<=sedit::MaxTreasure && !thing;++t)if(sedit::treasure_at(w,t) && sedit::treasure_kind(sedit::treasure_at(w,t)) && sedit::treasure_movable(w,t))thing=t;
    for(;thing && thing<=sedit::MaxTreasure;++thing)if(sedit::treasure_at(w,thing) && sedit::treasure_movable(w,thing)) {give_treasure(w,thing,who);if(item_owner(w,thing)==who)break;}
    if(thing>sedit::MaxTreasure) {miss("a treasure that can be given");thing=0;}
    if(thing && mate) {const size_t base=edit::undo.size();fresh_map(from);open_person(who);m.page=4;for(unsigned p=0;p<6;++p) {m.page=p;++rev;settle(now+=10000);POINT q{};if(find_hot(HRow,LHeldItem<<16,q))break;}
        const std::vector<int> &held=row_values[LHeldItem];const auto i=std::find(held.begin(),held.end(),static_cast<int>(thing));if(i==held.end())miss("his treasure on the card",thing);else {const unsigned arg=(LHeldItem<<16)|static_cast<unsigned>(i-held.begin());
            if(hold_of(HRow,arg,now)) {if(!says(hold_on(HFace,mate,now),L"주기"))miss("what the treasure does");let_go_on(HFace,mate,now);if(item_owner(w,thing)!=mate)miss("the treasure changes hands",item_owner(w,thing));if(edit::undo.size()>base+1)miss("one 되돌리기 for a treasure",static_cast<long long>(edit::undo.size()-base));}
            give_treasure(w,thing,who);++rev;settle(now+=10000);if(hold_of(HRow,arg,now)) {hold_over(centre[from],now);let_go(centre[from],now);if(!m.hide_to)miss("on a city: which of its officers",m.hide_to);shot(dir,L"153_drag_item_city");}}
        m.hide_to=0;all_back();}}
    // ---- the bound ones on the map; a face in a box of the relations
    {const unsigned mate=mate_now();std::vector<sedit::Op> none;for(unsigned k=0;k<16;++k)none.push_back(sedit::Op{sedit::OpKind::PersonRelation,who,k,0});for(const sedit::Op &o:none)set_relation(who,o.b,0);const size_t base=edit::undo.size();
     fresh_map(from);open_person(who);m.page=2;m.rel_slot=-1;++rev;settle(now+=10000);
     if(mate && hold_of(HFace,mate,now)) {if(!says(hold_on(HRel,1,now),L"친애"))miss("what the box does");shot(dir,L"154_drag_relation");let_go_on(HRel,1,now);if(sedit::field<uint16_t>(sedit::person_num(w,who),sedit::relation_offset(1))!=mate)miss("the face in the box",mate);if(edit::undo.size()!=base+1)miss("one 되돌리기 for a relation",static_cast<long long>(edit::undo.size()-base));}
     set_relation(who,9,his);++rev;settle(now+=10000);look(centre[from],24);++rev;settle(now+=10000);shot(dir,L"155_bound_map");
     const auto chip=[&](unsigned n) {for(const map_draw::ChipRect &r:map_draw::chip_rects)if(r.key==(PlFace|n))return r;return map_draw::ChipRect{};};
     const map_draw::ChipRect near_one=chip(mate),far_one=chip(his);if(!near_one.w || !far_one.w)miss("two faces on the map",near_one.w*1000ll+far_one.w);
     look(centre[from],150);++rev;settle(now+=10000);const map_draw::ChipRect out=chip(his);const POINT place=on_screen(centre[to]);if(!out.w)miss("a face far away waits at the side",his);
     else if((place.x<0 || place.y<0 || place.x>W || place.y>H)) {if(!out.edge)miss("it knows it is far",out.x);shot(dir,L"156_bound_far");harness_looked=0;const HotRect &spot=(*out.hots)[0];const POINT p{out.x+(spot.x0+spot.x1)/2,out.y+(spot.y0+spot.y1)/2};mouse(WM_MOUSEMOVE,p);mouse(WM_LBUTTONDOWN,p);edit_frame(now+=20);mouse(WM_LBUTTONUP,p);settle(now+=10000);if(!harness_looked || m.person!=static_cast<int>(who))miss("a press goes there, his card stays",m.person);}
     for(size_t a=0;a<map_draw::chip_rects.size();++a)for(size_t b=a+1;b<map_draw::chip_rects.size();++b) {const map_draw::ChipRect &x=map_draw::chip_rects[a],&y=map_draw::chip_rects[b];if(x.x<y.x+y.w && y.x<x.x+x.w && x.y<y.y+y.h && y.y<x.y+x.h)miss("two pictures lie on each other",static_cast<long long>(x.key)<<20|y.key);}
     look(centre[to],46);++rev;settle(now+=10000);if(chip(his).w) {click(HFace,his,now+=10000);if(m.person!=static_cast<int>(his))miss("a press on a face opens him",m.person);}
     m.page=1;++rev;settle(now+=10000);if(chip(his).w && !m.made)miss("another row of the card: no faces");all_back();}
    // ---- the one who is being made stands there already
    {fresh_map(from);click(HAct,ActNewPerson,now+=10000);if(m.copy_pick!=CopyNewPerson)miss("the page of a new officer",m.copy_pick);m.mk_from=who;++rev;look(centre[from],46);settle(now+=10000);bool ghost=false;for(const map_draw::ChipRect &r:map_draw::chip_rects)ghost=ghost || r.key==(PlFace|who);if(!ghost)miss("a faint face at the city");shot(dir,L"157_make_place");go_home();m.home=false;++rev;settle(now+=10000);}
    all_back();
}
