// edui1228-7: 「누가 쓰나」: a formation goes into the place of an original one, for whoever has a trait or for a whole force. Never to one officer (user 2026-12-28 「무장 한명에게 진형을 주는기능은 만들지마
// 개성을 통해서 주게 하는게 직관적이다」). The page draws the sortie window as it is and as it will be. Included by scenario_editor_form_screen.inl.
constexpr unsigned NewTrait=(1u<<20)-1u;   // m.form_to: a trait made for this formation
static unsigned form_now_at(bool trait,unsigned who,unsigned place) {   // what is written there now, 0 = nothing
    const sedit::FormRules &r=sedit::form_rules();if(who==NewTrait || !who)return 0;
    if(trait)return who>sedit::LastTrait?0u:sedit::land_place(place)?r.trait_land[who][place]:r.trait[who];
    return who>sedit::MaxForce?0u:sedit::water_place(place)?r.stage[who][place-sedit::ShipFirst]:sedit::land_place(place)?r.land[who][place]:0u;
}
static bool form_moving() {return (m.form_give&7u)==UsePlace && use_of(m.form_give).who!=0;}   // 「자리 바꾸기」: who has it stays
static void form_give_open(bool trait,const FormUse *move) {
    const unsigned n=m.formation;form_open(OvGive);m.form_give=move?use_arg(*move,UsePlace):trait?1u<<8:0u;m.form_to=move?move->who:0u;m.form_place=0;
    if(!move) {   // the place that is likely meant: of the one it was copied from
        const unsigned base=sedit::own_form(n)?sedit::form_rules().defs[n].base:n;if(sedit::own_form(n) && sedit::land_place(base))m.form_place=base;
        if(sedit::ship_number(n) && !trait && sedit::water_place(n))m.form_place=n==sedit::ShipFirst?n+1:sedit::ShipFirst;
    }
    scroll[LFormTo]=0;search[LFormTo].clear();
}
static bool form_place_needed(bool trait) {return !trait || !sedit::ship_number(m.formation);}   // a ship of a trait goes for every stage
static bool trait_dead(const sedit::World &w,unsigned t) {return !sedit::settled_trait(t) && !sedit::trait_on(sedit::trait_at(w,t));}   // the game counts nobody as having it
static std::wstring short_trait_name(const sedit::World &w,unsigned form) {return ship_name(w,form).substr(0,sedit::off::TraitNameChars);}
struct FormSeats {uint8_t *officer=nullptr;unsigned holders=0,full=0;std::vector<std::pair<unsigned,unsigned>> was,then;};   // the places of the sortie window (place, formation), now and after it; formation 0 = not learned yet. full: how many of the holders have no room for the place
static FormSeats form_seats(const sedit::World &w,bool trait,unsigned place,unsigned who) {
    FormSeats s;const unsigned n=m.formation;const sedit::FormRules &r=sedit::form_rules();uint32_t mask=0;
    if(who && who!=NewTrait) {   // one who will have it: he knows the place, or he learns it, or he has no room
        int best=3;
        for(uint8_t *p:form_knowers(w,{trait,who,place,n})) {
            const uint32_t has=sedit::formation_mask_fit(w,sedit::field<uint32_t>(p,0x12C)),with=has|1u<<place;++s.holders;
            const int rank=!sedit::land_place(place) || with==has?0:sedit::formation_mask_fit(w,with)==with?1:2;s.full+=rank==2;if(rank<best) {best=rank;s.officer=p;mask=has;}
        }
    }
    std::vector<unsigned> places;
    if(sedit::ship_number(n))for(unsigned i=0;i<sedit::ShipStages;++i)places.push_back(sedit::ShipFirst+i);
    else {
        if(s.officer) {if(place && sedit::formation_mask_fit(w,mask|1u<<place)==(mask|1u<<place))mask|=1u<<place;}else mask=place?1u<<place:0u;
        for(unsigned i=0,k=place && !s.officer?1u:0u;i<sedit::LandPlaces;++i) {const unsigned p=sedit::land_at(i);if(mask>>p&1u)places.push_back(p);else if(!s.officer && k<sedit::FormationSortieSlots) {places.push_back(p);++k;}}
    }
    const unsigned force=s.officer?sedit::person_force_of(w,s.officer):trait?0u:who;const auto has=[&](unsigned t) {return s.officer && officer_has(s.officer,t);};
    for(const unsigned p:places) {
        const bool learned=!s.officer || !sedit::land_place(p) || (sedit::field<uint32_t>(s.officer,0x12C)>>p&1u);const unsigned now=sedit::form_in(r,force,p,has);s.was.push_back({p,learned?now:0u});
        const bool here=trait && !place?sedit::water_place(p):p==place;unsigned then=here?n:now;
        if(here)if(const unsigned over=sedit::leader_form(r,p,[&](unsigned t) {return (!trait || t!=who) && has(t);}))then=trait?sedit::leader_first(n,over):over;   // a trait of his goes before the force, and one of two traits before the other
        if(form_moving() && !here && p==use_of(m.form_give).place)then=p;
        s.then.push_back({p,then});
    }
    return s;
}
static const wchar_t *form_give_why(const sedit::World &w,bool trait) {   // nullptr = it can be given
    if(form_place_needed(trait) && !m.form_place)return L"①에서 대신할 원작 진형을 먼저 누르세요.";
    if(form_place_needed(trait) && m.form_place==m.formation)return L"원작이 이미 이 자리에서 쓰는 진형입니다. 다른 자리를 고르세요.";
    if(!m.form_to)return trait?L"②에서 개성을 먼저 누르세요.":L"②에서 세력을 먼저 누르세요.";
    if(m.form_to!=NewTrait && form_now_at(trait,m.form_to,trait && sedit::ship_number(m.formation)?0u:m.form_place)==m.formation)return L"이미 이 자리에 이 진형을 씁니다.";
    if(trait && m.form_to!=NewTrait && trait_dead(w,m.form_to))return L"이 개성은 게임이 꺼 두었습니다. 개성 화면의 「발동 방식」에서 「켜짐」을 먼저 누르세요.";
    if(m.form_to==NewTrait && !sedit::free_new_trait(w))return L"빈 개성 칸이 없습니다. 쓰지 않는 새 개성을 먼저 지우세요.";
    return nullptr;
}
static void over_give(const sedit::World &w,double high) {
    using namespace gfx;const unsigned n=m.formation;const About about(AbFormation,n);const FormUse of=use_of(m.form_give);const bool trait=of.trait,ship=sedit::ship_number(n),moving=form_moving();
    if(m.form_place && (m.form_place==n || !(ship?sedit::water_place(m.form_place):sedit::land_place(m.form_place))))m.form_place=0;
    if(m.form_to && m.form_to!=NewTrait && (trait?sedit::trait_name(w,m.form_to).empty():!sedit::force_alive(w,m.form_to)))m.form_to=0;
    over_head(moving?L"「"+ship_name(w,n)+L"」의 자리 바꾸기":L"「"+ship_name(w,n)+L"」을(를) "+(trait?L"개성에 주기":L"세력에 주기"),L"",L"그만두기",ActFormOverClose);
    double y=52;
    if(form_place_needed(trait)) {
        text(20,y,596,24,ship?L"① 수군육성 어느 단계에서 탈까요?":L"① 어느 원작 진형 대신 쓸까요?",FBody,tone::Accent);y+=28;
        size_t longest=0;if(!ship)for(unsigned i=0;i<sedit::LandPlaces;++i)longest=std::max(longest,ship_name(w,sedit::land_at(i)).size());
        const unsigned count=ship?sedit::ShipStages:sedit::LandPlaces,across=ship?3:longest>3?4:6;const double wide=(600-(across-1)*8.0)/across;
        for(unsigned i=0;i<count;++i) {
            const unsigned p=ship?sedit::ShipFirst+i:sedit::land_at(i);const double x=16+(i%across)*(wide+8),cy=y+(i/across)*46;const bool here=p==m.form_place,hv=hovering(HFormPlace,p),same=p==n;   // its own place: the original has it there
            form_cell_box(x,cy,wide,42,here,hv);draw_form_mark(w,mark_now(p),x+5,cy+6,30);
            fit_text(x+38,cy,wide-42,42,(ship?std::wstring(stage_level(i))+L" ":L"")+ship_name(w,p),FSmall,here?tone::AccentHi:same?tone::Muted:tone::Text,DT_LEFT);
            if(same) {locked(x,cy,wide,42,L"원작이 이미 이 자리에서 쓰는 진형입니다. 다른 자리를 고르세요.");continue;}
            hot(x,cy,wide,42,HFormPlace,p);if(here)chosen_spot(HFormPlace,p);
        }
        y+=((count+across-1)/across)*46+4;
    } else {para(20,y,596,44,L"개성의 배는 수군육성 세 단계(주가, 몽충, 누선) 모두에서 탑니다. 수송 부대는 언제나 원작의 배를 탑니다.",FSmall,tone::Muted);y+=48;}
    const double low=high-262;   // where the picture of the sortie window begins
    if(moving)para(20,y+6,596,60,L"「"+use_who(w,of)+L"」 "+(trait?L"개성":L"세력")+L" 안에서 자리만 옮깁니다. 앞의 「"+seat_name(w,of.place)+L"」 자리는 "+(trait?L"비웁니다.":L"원작대로 돌아갑니다."),FSmall,tone::Text);
    else {
        text(20,y,300,24,trait?L"② 어느 개성에 줄까요?":L"② 어느 세력에 줄까요?",FBody,tone::Accent);y+=28;
        if(trait) {
            const bool here=m.form_to==NewTrait;const Why why(L"빈 개성 칸이 없습니다. 쓰지 않는 새 개성을 먼저 지우세요.");
            button(16,y,360,32,L"+ 이 진형만의 새 개성 「"+short_trait_name(w,n)+L"」 만들기",HAct,ActFormGiveNew,sedit::free_new_trait(w)!=0,here,SAdd,FSmall);
            search_box(LFormTo,384,y+1,232);y+=38;
        } else {search_box(LFormTo,384,y-28,232);y+=2;}
        std::vector<Row> rows;
        if(trait) {
            std::vector<unsigned> held(sedit::LastTrait+1,0);sedit::each_person(w,[&](unsigned,uint8_t *p) {for(const uint32_t t:sedit::trait_row(p))if(t && t<=sedit::LastTrait)++held[t];});
            for(unsigned t=1;t<=sedit::LastTrait;++t) {
                Row r;r.text=sedit::trait_name(w,t);if(r.text.empty())continue;
                r.value=static_cast<int>(t);r.dim=trait_dead(w,t);r.number=held[t];const unsigned now=form_now_at(true,t,ship?0u:m.form_place);r.right=r.dim?std::wstring(L"꺼져 있음"):now?L"지금 "+ship_name(w,now):held[t]?L"무장 "+std::to_wstring(held[t])+L"명":std::wstring(L"가진 무장 없음");
                r.key=r.text;r.order=(sedit::new_trait_number(t)?0u:held[t]?10000u:20000u)+t;rows.push_back(r);
            }
        } else for(unsigned f=1;f<=sedit::MaxForce;++f)if(sedit::force_alive(w,f)) {
            Row r;r.text=force_name(w,f);r.value=static_cast<int>(f);r.key=r.text;r.order=f;const unsigned now=form_now_at(false,f,m.form_place);const size_t k=now || ship || !m.form_place?0u:form_knowers(w,{false,f,m.form_place,n}).size();
            r.right=now?L"지금 "+ship_name(w,now):ship || !m.form_place?std::wstring():L"배운 무장 "+std::to_wstring(k)+L"명";rows.push_back(r);
        }
        std::stable_sort(rows.begin(),rows.end(),[](const Row &a,const Row &b) {return a.order<b.order;});filter_rows(LFormTo,rows);
        const double tall=46;const int visible=std::max(1,static_cast<int>((low-8-y)/tall)),lines=static_cast<int>((rows.size()+3)/4);int &top=scroll[LFormTo];
        if(reveal[LFormTo]!=NoReveal) {for(size_t i=0;i<rows.size();++i)if(rows[i].value==reveal[LFormTo])top=static_cast<int>(i/4)-1;reveal[LFormTo]=NoReveal;}
        top=std::max(0,std::min(top,lines-visible));fill(16,y,600,visible*tall+4,tone::Field);hot(16,y,600,visible*tall+4,HList,LFormTo);
        for(int l=0;l<visible && top+l<lines;++l)for(int c=0;c<4;++c) {
            const size_t at=static_cast<size_t>((top+l)*4+c);if(at>=rows.size())break;
            const Row &r=rows[at];const unsigned who=static_cast<unsigned>(r.value);const double x=20+c*146.0,cy=y+3+l*tall;const bool here=who==m.form_to,hv=hovering(HFormWho,who);
            form_cell_box(x,cy,142,42,here,hv);fill(x,cy,4,42,trait?tone::TraitEdge:tone::KindForce);fit_text(x+10,cy+1,128,23,r.text,FSmall,here?tone::AccentHi:r.dim?tone::Muted:tone::Text,DT_LEFT);fit_text(x+10,cy+22,128,18,r.right,FTiny,tone::Muted,DT_LEFT);
            hot(x,cy,142,42,HFormWho,who);if(here)chosen_spot(HFormWho,who);
        }
        if(lines>visible)scroll_bar(LFormTo,605,y+3,visible*tall-4,top,lines,visible);
        if(rows.empty())para(32,y+10,560,40,L"맞는 이름이 없습니다.",FSmall,tone::Muted);
    }
    // the sortie window
    y=low;const unsigned place=trait && ship?0u:m.form_place;const FormSeats row=form_seats(w,trait,place,m.form_to);
    text(20,y,596,24,ship?L"물에서 이렇게 바뀝니다":row.officer?L"「"+person_name_of(row.officer)+L"」의 출진 창에서 이렇게 보입니다":std::wstring(L"출진 창에서 이렇게 보입니다 (보기)"),FBody,tone::Title);y+=28;
    for(unsigned r=0;r<2;++r) {
        const std::vector<std::pair<unsigned,unsigned>> &v=r?row.then:row.was;fill(16,y,600,38,r?tone::Row:tone::PaperLow);text(24,y,60,38,r?L"바뀐 뒤":L"지금",FSmall,r?tone::Accent:tone::Muted);
        const double wide=(600-76)/static_cast<double>(std::max<size_t>(v.size(),1));
        for(size_t i=0;i<v.size();++i) {
            const double x=88+static_cast<double>(i)*wide;const bool turned=r && v[i].second!=row.was[i].second,goes=!r && i<row.then.size() && v[i].second!=row.then[i].second;
            if(turned) {fill(x,y+3,wide-6,32,tone::RowSel);frame(x,y+3,wide-6,32,tone::Accent,2);}else frame(x,y+3,wide-6,32,tone::GoldDim);
            if(!v[i].second) {fit_text(x+4,y,wide-14,38,ship_name(w,v[i].first)+L" 모름",FTiny,tone::Muted,DT_CENTER);continue;}
            draw_form_mark(w,mark_now(v[i].second),x+4,y+5,28);if(goes)struck_text(x+35,y,wide-46,38,ship_name(w,v[i].second),FTiny,tone::Muted);else fit_text(x+35,y,wide-46,38,ship_name(w,v[i].second),FTiny,turned?tone::AccentHi:tone::Text,DT_LEFT);
        }
        if(v.empty())text(88,y,500,38,L"①을 고르면 보입니다.",FSmall,tone::Muted);
        y+=42;
    }
    std::wstring line;const std::wstring to=m.form_to==NewTrait?short_trait_name(w,n):m.form_to?use_who(w,{trait,m.form_to,place,n}):std::wstring();
    const std::wstring old=place?L"「"+ship_name(w,place)+L"」":std::wstring(L"그 단계의 배");const unsigned taken=form_now_at(trait,m.form_to,place);
    if(m.form_to && (place || !form_place_needed(trait))) {
        line=(trait?L"「"+to+L"」 개성을 가진 무장이 대장이면 ":L"「"+to+L"」의 부대는 ")+old+L" 대신 「"+ship_name(w,n)+L"」을(를) 씁니다.";
        if(taken && taken!=n)line+=L" 지금 이 자리는 「"+ship_name(w,taken)+L"」입니다. 바뀝니다.";
        if(!ship && trait && row.full)line+=L" 가진 무장 "+std::to_wstring(row.holders)+L"명 가운데 "+std::to_wstring(row.full)+L"명은 진형 5칸이 모두 차서 "+old+L"을(를) 켤 수 없습니다.";
        else if(!ship)line+=trait?L" 이 개성을 가진 무장이 "+old+L"을(를) 모르면 함께 켜 줍니다.":L" 배운 무장만 쓰고, 무장의 진형은 바꾸지 않습니다. 대장의 개성에 정한 진형이 먼저입니다.";
        else if(!trait)line+=L" 대장의 개성에 정한 배가 먼저입니다.";
        if(row.officer)for(const auto &z:row.then)if((place?z.first==place:sedit::water_place(z.first)) && z.second!=n) {line+=L" 「"+person_name_of(row.officer)+L"」은(는) 다른 개성에 정한 「"+ship_name(w,z.second)+L"」을(를) 먼저 씁니다.";break;}
    } else line=trait?L"①과 ②를 고르세요. 대장의 개성만 봅니다. 개성과 세력이 겹치면 개성이 먼저입니다.":L"①과 ②를 고르세요. 개성과 세력이 겹치면 개성이 먼저입니다.";
    para(20,y+2,596,62,line,FSmall,tone::Text);
    const wchar_t *no=form_give_why(w,trait);const Why why(no?no:L"");button(16,high-54,456,40,moving?L"이 자리로 옮기기":m.form_to==NewTrait?L"새 개성을 만들어 주기":L"주기",HAct,ActFormGiveDo,!no,false,SPrimary);
    button(480,high-54,136,40,L"그만두기",HAct,ActFormOverClose,true,false,SPlain,FSmall);
}
static void over_who(const sedit::World &w) {   // the list of 「무장에게 주기」 in this window
    using namespace gfx;const unsigned t=m.give&0xFFFFFFu;const About about(AbTrait,t);const std::wstring name=L"「"+sedit::trait_name(w,t)+L"」";
    std::wstring line;const sedit::FormRules &r=sedit::form_rules();for(unsigned i=0;i<sedit::LandPlaces;++i)if(const unsigned p=sedit::land_at(i),n=r.trait_land[t][p];n)line+=(line.empty()?L"":L", ")+ship_name(w,p)+L" 대신 "+ship_name(w,n);
    if(r.trait[t])line+=(line.empty()?L"":L", ")+std::wstring(L"물에서는 ")+ship_name(w,r.trait[t]);
    fit_text(20,10,596,28,L"「"+ship_name(w,m.formation)+L"」을(를) 쓸 무장 정하기",FHead,tone::Title,DT_LEFT);fit_text(20,38,596,22,name+L" 개성: "+(line.empty()?std::wstring(L"정한 진형이 없습니다"):line)+L". 모르는 진형은 줄 때 함께 켜 줍니다.",FTiny,tone::Muted,DT_LEFT);
    const double x=ox,y=oy;ox=x+76;oy=y-130;give_page(w,AbTrait,t);ox=x;oy=y;button(100,722,432,38,L"다 됐습니다",HAct,ActFormOverClose,true,false,SPrimary);
}
// ---- presses
static void form_who_open(unsigned trait) {form_open(OvWho);m.give=about_of(AbTrait,trait);m.give_full=0;m.give_held=false;scroll[LGivePick]=0;search[LGivePick].clear();}
static bool form_put(const sedit::World &w,const FormUse &u,unsigned form,std::vector<sedit::Op> &ops,std::vector<Piece> &pieces) {   // the line of one place; form 0 = nothing
    if(u.trait) {
        uint8_t *row=sedit::trait_at(w,u.who);if(!row || !u.who || u.who>sedit::LastTrait)return false;
        ops.push_back(u.place && !sedit::water_place(u.place)?sedit::Op{sedit::OpKind::TraitForm,u.who,u.place,form}:sedit::Op{sedit::OpKind::TraitShip,u.who,0,form});if(pieces.empty())pieces.push_back(Piece{row+sedit::off::TraitName,0xB0});
    } else ops.push_back(sedit::water_place(u.place)?sedit::Op{sedit::OpKind::ForceShip,u.who,u.place-sedit::ShipFirst,form}:sedit::Op{sedit::OpKind::ForceForm,u.who,u.place,form});
    return true;
}
static void form_take_out(const FormUse &u) {
    const sedit::World w=game_world();if(!u.form)return;
    std::vector<sedit::Op> ops;std::vector<Piece> pieces;const std::wstring who=use_who(w,u);if(!form_put(w,u,0,ops,pieces))return;
    if(!live_keyed(ops,pieces)) {ship_op_done({},{},L"");return;}
    if(u.trait && sedit::settled_trait(u.who))plain_desc(w,u.who);
    session::say(L"「"+who+L"」에서 「"+ship_name(w,u.form)+L"」을(를) 뺐습니다. "+(u.trait?L"세력에 정한 것이 없으면 원작 진형을 씁니다.":L"원작의 「"+ship_name(w,u.place)+L"」을(를) 씁니다."));
}
static unsigned teach_holders(const sedit::World &w,unsigned trait) {   // who has the trait learns the places it speaks of; joined to the step before
    const uint32_t want=sedit::places_of_trait(trait);if(!want)return 0;
    std::vector<sedit::Op> ops;sedit::FormsLearned said;
    sedit::each_person(w,[&](unsigned n,uint8_t *p) {if(officer_has(p,trait) && sedit::person_field_allowed(w,n,sedit::FieldFormation))sedit::learn_places(w,n,sedit::field<uint32_t>(p,0x12C),want,ops,said);});
    unsigned done=0;if(!ops.empty()) {done=live_people_fields(ops);if(done)edit::undo.back().joined=true;}
    forms_learned=said;if(!done)forms_learned.officers=0;return done;
}
static void form_give_do() {
    const sedit::World w=game_world();const unsigned n=m.formation;const FormUse of=use_of(m.form_give);const bool trait=of.trait,ship=sedit::ship_number(n),moving=form_moving();
    if(const wchar_t *no=form_give_why(w,trait)) {session::say(no);return;}
    if(!form_here(w,n))return;
    unsigned who=m.form_to;bool joined=false;const unsigned place=trait && ship?0u:m.form_place,was_trait=m.trait;
    if(place && !sedit::form_fits(place,n)) {session::say(L"이 진형은 그 자리에 넣을 수 없습니다.");return;}
    if(who==NewTrait) {
        const std::wstring name=short_trait_name(w,n);who=trait_from(0,true);m.trait=was_trait;if(!who)return;
        joined=true;if(uint8_t *row=sedit::trait_at(w,who))if(live_keyed(sedit::trait_name_ops(who,name),{Piece{row+sedit::off::TraitName,0xB0}}))edit::undo.back().joined=true;
    }
    std::vector<sedit::Op> ops;std::vector<Piece> pieces;const FormUse to{trait,who,place,n};
    if(moving && !form_put(w,of,0,ops,pieces))return;
    if(!form_put(w,to,n,ops,pieces))return;
    if(!live_keyed(ops,pieces)) {session::say(L"진형을 게임에 연결하지 못해 바꿀 수 없습니다. 다른 모드가 같은 자리를 쓰고 있을 수 있습니다.");return;}
    if(joined)edit::undo.back().joined=true;
    if(trait && sedit::settled_trait(who))plain_desc(w,who);
    if(trait)teach_holders(w,who);
    editor_log("scenario_editor_form_give",n|(place<<8)|(trait?1u<<16:0u),who);
    const std::wstring name=use_who(w,to),old=place?L"「"+ship_name(w,place)+L"」 대신 ":std::wstring(L"물에서 언제나 ");const size_t k=trait || !ship?form_knowers(w,to).size():1u;
    form_leave();scroll[LFormUses]=0;
    if(trait && !k) {form_who_open(who);session::say(L"「"+name+L"」 개성은 "+old+L"「"+ship_name(w,n)+L"」을(를) 씁니다. 이제 이 개성을 가질 무장을 누르세요.");return;}
    session::say((trait?L"「"+name+L"」 개성은 ":L"「"+name+L"」의 부대는 ")+old+L"「"+ship_name(w,n)+L"」을(를) 씁니다."+(trait || ship?L"":k?L" 쓸 수 있는 무장은 "+std::to_wstring(k)+L"명입니다.":L" 지금은 이 진형을 배운 무장이 없습니다. 무장의 「진형」에서 켜 주세요."));
}
static bool form_give_press(const Event &e) {
    if(e.id==HFormPlace) {if(m.form_over==OvGive && (sedit::land_place(e.arg) || sedit::water_place(e.arg)) && e.arg!=m.formation)m.form_place=e.arg;return true;}
    if(e.id==HFormWho) {if(m.form_over==OvGive && !form_moving())m.form_to=e.arg;return true;}
    return false;
}
static bool form_give_act(unsigned code,unsigned) {
    if(code==ActFormGiveNew) {if(m.form_over==OvGive)m.form_to=NewTrait;return true;}
    if(code==ActFormGiveDo) {if(m.form_over==OvGive)form_give_do();return true;}
    return false;
}
