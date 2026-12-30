// edui1228-13 (user 2026-12-28 「그리고 시나리오 편집기에서 원작의 진형 이름도 바꿀 수 있으면 너무 좋아. 이름 수정은 자유로워야해 직관적이고 (무장이나 성이름처럼 또 못고치면 안돼 화병나)」):
// the names of the eleven formations of the land and of the ships, changed again and again, blank, back, saved, opened, another scenario after it. Mock world, not an in-game check.
static void check_form_names(const sedit::World &w) {
    const auto differ=[](const std::vector<uint8_t> &x,const std::vector<uint8_t> &y){size_t first=0;long long n=0;for(size_t i=0;i<x.size() && i<y.size();++i)if(x[i]!=y[i] && !n++)first=i;return n?static_cast<long long>(first)*1000+std::min<long long>(n,999):static_cast<long long>(x.size())-static_cast<long long>(y.size());};
    using namespace sedit;using K=OpKind;const auto miss=[](const char *what,long long n=0){printf("MISS form_names %s %lld  %s\n",what,n,utf8(session::message).c_str());++total_misses;};
    const auto row=[&](unsigned n) {const uint8_t *f=formation_at(w,n);return f?std::vector<uint8_t>(f,f+0xD0):std::vector<uint8_t>();};const auto name=[&](unsigned n) {return ship_text_now(w,n,TextShipName);};
    const auto live=[&](std::vector<Op> ops) {unsigned no=0;live_bundle(ops,no);return no==0;};const auto say=[&](unsigned n,unsigned kind,const wchar_t *t) {panel::text_done(kind,n,t);};
    fixdefs::restore();edit::reset_current(3);const std::vector<uint8_t> clean=gate_mock::all();const size_t start=edit::undo.size();
    static const unsigned places[]={1,2,3,4,5,6,7,8,9,10,14,11,12,13};static const unsigned ours[]={15,16,17,18};
    for(const unsigned n:places) {   // one after another, each from its own bytes
        const std::vector<uint8_t> was=row(n);const std::wstring first=name(n),brief=ship_text_now(w,n,TextShipShort),desc=ship_text_now(w,n,TextShipDesc);const size_t at=edit::undo.size();
        if(first.empty() || panel::formation_label(n)!=first)miss("its first name",n);
        const std::vector<Op> plain{Op{K::Text,n,TextShipName,intern_text(L"하나")}};if(has_forms(plain)==land_place(n))miss("a name puts no hook for the land",n);
        for(const wchar_t *t:{L"가",L"새이름진",L"여섯글자이름",L"다시고침",L"가"}) {say(n,TextShipName,t);if(name(n)!=t || panel::formation_label(n)!=t || !panel::ship_changed(w,n))miss("changed again",n);}
        say(n,TextShipName,L"일곱글자를넘는이름");if(name(n).size()!=ShipNameChars)miss("no more than fits",n);
        say(n,TextShipShort,L"새것");say(n,TextShipDesc,L"설명도 고친다");if(ship_text_now(w,n,TextShipShort)!=L"새것" || ship_text_now(w,n,TextShipDesc)!=L"설명도 고친다")miss("short and sentence",n);
        {const std::vector<uint8_t> now=row(n);for(size_t i=0;i<now.size();++i)if(now[i]!=was[i] && (i<ShipRowFrom || i>=ShipRowFrom+FormTextBytes) && (land_place(n) || (i<ShipRowFrom || (i>=ShipRowCodes+16 && i!=ShipRowHire)))) {miss("a byte that is no text",static_cast<long long>(n*1000+i));break;}}
        say(n,TextShipName,L"");say(n,TextShipShort,L"");say(n,TextShipDesc,L"");if(name(n)!=first || ship_text_now(w,n,TextShipShort)!=brief || ship_text_now(w,n,TextShipDesc)!=desc || panel::formation_label(n)!=first)miss("blank is the game's own",n);
        say(n,TextShipName,L"또한번");if(name(n)!=L"또한번")miss("and once more",n);
        panel::reset_ship(n);if(name(n)!=first || panel::ship_changed(w,n))miss("「원래대로」",n);
        {std::wstring back;say(n,TextShipName,L"목록에서");const Op o{K::Text,n,TextShipName,0};if(!panel::first_name(w,o,back) || back!=first)miss("the list of changes knows its first name",n);if(!panel::first_name(w,Op{K::Text,n,TextShipShort,0},back) || back!=brief)miss("and the short one",n);}
        while(edit::undo.size()>at)undo_last();if(row(n)!=was && land_place(n))miss("every byte back",n);if(name(n)!=first)miss("its name back",n);
    }
    for(const unsigned n:ours) {const std::wstring first=name(n);for(const wchar_t *t:{L"큰배",L"더큰배"})say(n,TextShipName,t);if(name(n)!=L"더큰배")miss("a ship of ours",n);say(n,TextShipName,L"");if(name(n)!=first)miss("and back",n);}
    while(edit::undo.size()>start)undo_last();
    // the values and the words of one row, whichever is first; each 되돌리기 takes its own
    for(const bool words_first:{false,true}) {
        const std::vector<uint8_t> was=row(4);const auto words=[&]{say(4,TextShipName,L"둥근진");};const auto value=[&]{if(!live({Op{K::FormationDef,4,4,77}}))miss("a value",words_first);};
        if(words_first) {words();value();}else {value();words();}
        if(name(4)!=L"둥근진" || panel::ship_value(w,4,4)!=77)miss("both are there",words_first);
        undo_last();if((name(4)==L"둥근진")!=words_first || (panel::ship_value(w,4,4)==77)==words_first)miss("one 되돌리기 takes the later",words_first);
        undo_last();if(row(4)!=was)miss("the other too",words_first);
        // another scenario after it: every byte is the game's again
        if(words_first) {words();value();}else {value();words();}
        edit::reset_current(1);fixdefs::restore();if(row(4)!=was)miss("another scenario: the row of the game",words_first);
    }
    // a file: written, read, given to the game again; the names stand, and are changed and taken back there
    {
        for(const unsigned n:places)say(n,TextShipName,(L"이름"+std::to_wstring(n)).c_str());for(const unsigned n:ours)say(n,TextShipShort,L"둘");
        EditSet back;unsigned lost=9;if(!parse(serialize(edit::current),back,&lost) || lost || back.ops.size()!=edit::current.ops.size())miss("the file",lost);
        const std::vector<uint8_t> told=gate_mock::all();edit::reset_current(1);fixdefs::restore();if(name(3)!=names::formation(3))miss("nothing stays for the next game");
        for(unsigned turn=0;turn<3;++turn) {
            edit::reset_current(3);edit::current.ops=back.ops;const Counts c=fixdefs::apply(w,edit::current);if(c.refused)miss("opened again",c.refused);
            for(const unsigned n:places)if(name(n)!=L"이름"+std::to_wstring(n) || panel::formation_label(n)!=name(n))miss("its name is there",n);
            for(const unsigned n:ours)if(ship_text_now(w,n,TextShipShort)!=L"둘")miss("its short name",n);
            say(3,TextShipName,L"다시바꿈");if(name(3)!=L"다시바꿈")miss("changed after a load");say(3,TextShipName,L"");if(name(3)!=names::formation(3))miss("and the game's own after a load");
            undo_last();undo_last();if(name(3)!=L"이름3")miss("되돌리기 after a load");
            fixdefs::restore();if(name(3)!=names::formation(3) || name(12)!=ship_word(12))miss("and away again",turn);
        }
        edit::reset_current(3);(void)told;
    }
    // the sentence of a trait that gives it, whichever is named: 「안행 → 학익」
    {
        uint8_t *t300=trait_at(w,300);const auto sentence=[&]{return text_at(trait_at(w,300),off::TraitDesc,off::TraitDescChars);};if(!t300)miss("trait 300 is there");
        else {
            const uint8_t held[2]={t300[off::TraitEffect],t300[off::TraitEffect+4]};t300[off::TraitEffect]=t300[off::TraitEffect+4]=0;   // a page drawn before may have left an effect there: the sentence is about that then
            const std::vector<uint8_t> was(t300,t300+0x100);if(!live({Op{K::TraitForm,300,3,5}}) || sentence().find(L"안행")==std::wstring::npos || sentence().find(L"학익")==std::wstring::npos)miss("the sentence says both");
            say(3,TextShipName,L"기러기");if(sentence().find(L"기러기")==std::wstring::npos || sentence().find(L"안행")!=std::wstring::npos)miss("it follows the first name");
            say(5,TextShipName,L"날개진");if(sentence().find(L"날개진")==std::wstring::npos)miss("and the other");
            undo_last();if(sentence().find(L"학익")==std::wstring::npos || sentence().find(L"기러기")==std::wstring::npos)miss("되돌리기: the sentence too");
            say(3,TextShipName,L"");if(sentence().find(L"안행")==std::wstring::npos)miss("the game's own name in it");
            {unsigned no=0;live_bundle({Op{K::Text,3,TextShipName,intern_text(L"묶음")}},no);if(no || sentence().find(L"묶음")==std::wstring::npos)miss("in a bundle",no);undo_last();if(sentence().find(L"안행")==std::wstring::npos)miss("the bundle back");}
            // his own words stay
            panel::text_done(TextTraitDesc,300,L"내가 쓴 글");say(3,TextShipName,L"또");if(sentence()!=L"내가 쓴 글")miss("words of his own stay");
            // the file: the name stands before or behind the gift
            for(const bool first:{false,true}) {EditSet e;const Op gift{K::TraitForm,300,3,5},called{K::Text,3,TextShipName,intern_text(L"차례진")};e.put(first?called:gift);e.put(first?gift:called);edit::reset_current(3);fixdefs::restore();edit::current=e;fixdefs::apply(w,e);if(sentence().find(L"차례진")==std::wstring::npos)miss("the sentence after a load",first);}
            edit::reset_current(3);fixdefs::restore();uint8_t *now=trait_at(w,300);now[off::TraitEffect]=was[off::TraitEffect];for(unsigned i=0;i<0x100;++i)if(now[i]!=was[i] && i!=off::TraitEffect) {/* the effect comes with the scenario (table 22) */miss("trait 300 as it was",i*1000000ll+was[i]*1000ll+now[i]);break;}
            t300[off::TraitEffect]=held[0];t300[off::TraitEffect+4]=held[1];
        }
    }
    while(edit::undo.size()>start && !edit::undo.empty())undo_last();edit::reset_current(3);fixdefs::restore();reset_forms(form_rules());
    if(const long long d=differ(gate_mock::all(),clean))miss("the world as it was",d);
    printf("form_names checked\n");
}
