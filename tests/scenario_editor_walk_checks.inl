// te1222-52 (user 2026-12-23 「여러 기능을 조합해서 실험해보고 에러가 있으면 고쳐야지. 내가 일일히 다 못건드려」): the presses of scenario_editor_press_checks.inl in long
// mixed rows, each on whatever the last one left: pages, maps, numbers, names, the right-click menu, Esc, 되돌리기. Included after it, in namespace screen.
//   at every step: no crash, a locked spot changes nothing, a text fits its box, a picture is not slow
//   at the end   : the rules of scenario_editor_audit.h hold as before; the saved text is read again as it is, 되돌리기 gives every byte and the list of edits back, a new game with that text makes the same world
// A row that fails is run again without parts of it until only what is needed is left. h.exe <fonts> <png> walk <first seed> <seeds> <steps> <seconds>
namespace walks {
using presses::Spot;
struct Act {int kind=0;Spot s{};unsigned hex=0,to=0;std::wstring text;Spot d{};int mid=0,end=0;unsigned mod=0;};   // 0 press, 1 map (hex to `to`), 2 right button, 3 key (hex), 4 typed, 5 wheel over a spot (to 1 up)
static uint64_t seed;static unsigned roll(unsigned n) {seed^=seed<<13;seed^=seed>>7;seed^=seed<<17;return n?static_cast<unsigned>((seed>>11)%n):0u;}
static std::string fault,fault_more;static unsigned fault_at;static std::map<std::string,unsigned> slow;static std::map<std::string,unsigned> misfits;static double slowest;
static void fail(const char *what,const std::string &more,unsigned at) {if(fault.empty()) {fault=what;fault_more=more;fault_at=at;}}
static bool (*more_choose)(Act &);static bool (*more_play)(const Act &,unsigned);static std::string (*more_say)(const Act &);static void (*more_begin)();static void (*more_hold)(const Act &,unsigned);static bool undo_lost;   // edui1227-35: scenario_editor_stress_checks.inl
static std::map<int,unsigned> acts_done;static std::map<unsigned,unsigned> ids_seen,ids_done;
static std::string say(const Act &a) {
    if(a.kind>5)return more_say?more_say(a):std::string();
    char b[200]={};static const char *const kinds[6]={"press","map","menu","key","type","wheel"};
    if(a.kind==0 || a.kind==5)snprintf(b,200,"%s id=%u arg=0x%X about=%u:%u where=%d",kinds[a.kind],a.s.id,a.s.arg,a.s.about>>24,a.s.about&0xFFFFFFu,a.s.where);
    else snprintf(b,200,"%s %u>%u %s",kinds[a.kind],a.hex,a.to,presses::pad(a.text).c_str());
    return b;
}
static std::vector<Spot> there() {std::vector<Spot> v;presses::collect(v);RECT rc{0,0,W,H};v.erase(std::remove_if(v.begin(),v.end(),[&](const Spot &s) {const Hit h=hit_test(s.at,rc);return h.id!=s.id || h.arg!=s.arg || s.id==HSave || s.id==HExit || s.id==HKey || s.id==HHover;}),v.end());return v;}
static Act choose() {
    Act a;if(more_choose && more_choose(a))return a;
    const unsigned r=roll(100);
    if(m.text_field && r<92) {   // a box is open: mostly it is filled in
        a.kind=4;static const wchar_t *const words[]={L"0",L"1",L"7",L"33",L"100",L"255",L"4321",L"65535",L"99999999",L"-5",L"",L"시험",L"여섯글자를넘는긴이름",L"업",L"200, 30, 40",L"a\tb;c"};
        a.text=words[roll(16)];return a;
    }
    if(r<9) {a.kind=1;const unsigned c=centre[1+roll(Places)];a.hex=roll(3)?c:c+(roll(9)-4)*sedit::MapSide+roll(9)-4;a.to=roll(2)?a.hex:a.hex+(roll(5)-2)*sedit::MapSide+roll(5)-2;return a;}
    if(r<13) {a.kind=2;const unsigned c=centre[1+roll(Places)];a.hex=roll(4)?c:c+(roll(7)-3)*sedit::MapSide+roll(7)-3;return a;}
    if(r<17) {a.kind=3;a.hex=roll(3)?static_cast<unsigned>(VK_ESCAPE):static_cast<unsigned>('Z');return a;}
    const std::vector<Spot> all=there();if(all.empty()) {a.kind=3;a.hex=VK_ESCAPE;return a;}
    std::map<uint64_t,std::vector<size_t>> kinds;   // a list of 500 is one thing to press, as a button is
    for(size_t i=0;i<all.size();++i) {const Spot &s=all[i];const bool list=s.id==HRow || s.id==HCycle || s.id==HChip || s.id==HNumCell || s.id==HCell || s.id==HFace || s.id==HTItem || s.id==HList || s.id==HScroll || s.id==HBar || s.id==HTab || s.id==HLocked;
        kinds[static_cast<uint64_t>(s.id)<<40|(list?presses::class_of(s):s.arg)].push_back(i);}
    const auto draw_one=[&]{unsigned n=roll(static_cast<unsigned>(kinds.size()));auto k=kinds.begin();while(n--)++k;return k;};auto k=draw_one();
    if(const unsigned id=static_cast<unsigned>(k->first>>40);(id==HTab || id==HLocked || id==HScroll || id==HBar || id==HList || id==HTView || id==HTSort || id==HUndo) && roll(3))k=draw_one();   // less turning of pages, more edits
a.s=all[k->second[roll(static_cast<unsigned>(k->second.size()))]];
    if(r<20) {a.kind=5;a.to=roll(2);}
    return a;
}
static uint64_t now_seed;static const std::vector<Act> *now_acts;
static void tell_crash() {if(now_acts) {printf("at walk seed %llu page %s\n",static_cast<unsigned long long>(now_seed),presses::now_page->name);for(size_t i=now_acts->size()>12?now_acts->size()-12:0;i<now_acts->size();++i)printf("    %s\n",say((*now_acts)[i]).c_str());}}
static ULONGLONG at_ms;static unsigned since_present;static bool again_now,want_chip;
static void frames() {const presses::Clock t(3);LARGE_INTEGER x,y,f;QueryPerformanceFrequency(&f);QueryPerformanceCounter(&x);if(!as_frame)++rev;edit_frame(at_ms+=700);QueryPerformanceCounter(&y);
    const double ms=static_cast<double>(y.QuadPart-x.QuadPart)*1000/f.QuadPart;if(ms>slowest)slowest=ms;if(ms>1500 && now_acts && !now_acts->empty() && !again_now)printf("  long %.0f ms at %u | %s | put %.0f\n",ms,static_cast<unsigned>(now_acts->size()),say(now_acts->back()).c_str(),presses::spent[3]);if(ms>120)++slow["tab "+std::to_string(m.tab)+" mode "+std::to_string(static_cast<int>(ui_mode()))+" tool "+std::to_string(static_cast<int>(m.tool))];if(view::now() && (again_now?want_chip:++since_present%4==0))present();}
static bool play_one(const Act &a,unsigned at) {   // false: there is nothing like it now
    if(a.kind>5) {if(!more_play || !more_play(a,at))return false;}else {
    const std::string ops=a.s.id==HLocked?presses::ops_text():std::string();
    if(a.kind==0 || a.kind==5) {
        const std::vector<Spot> all=there();const auto s=std::find_if(all.begin(),all.end(),[&](const Spot &x){return x.id==a.s.id && x.arg==a.s.arg && x.about==a.s.about && x.where==a.s.where;});if(s==all.end())return false;
        presses::last_spot=*s;
        if(a.kind==5) {mouse(WM_MOUSEWHEEL,s->at,static_cast<WPARAM>(static_cast<LONG_PTR>(a.to?120:-120)));frames();return true;}
        mouse(WM_MOUSEMOVE,s->at);mouse(WM_LBUTTONDOWN,s->at);if(m.slide)frames();mouse(WM_LBUTTONUP,s->at);frames();
        if(s->id==HLocked && presses::ops_text()!=ops)fail("a locked spot changed something",say(a),at);
    } else if(a.kind==1) {
        if(a.hex>=sedit::HexCount || a.to>=sedit::HexCount)return false;
        look(a.hex,30);frames();over_map(a.hex);mouse(WM_LBUTTONDOWN,on_screen(a.hex));frames();if(a.to!=a.hex) {over_map(a.to);frames();}mouse(WM_LBUTTONUP,on_screen(a.to));frames();harness_hex=sedit::HexCount;
    } else if(a.kind==2) {
        if(a.hex>=sedit::HexCount)return false;
        look(a.hex,30);frames();over_map(a.hex);mouse(WM_RBUTTONUP,on_screen(a.hex));frames();harness_hex=sedit::HexCount;
    } else if(a.kind==3) {
        if(a.hex==VK_ESCAPE && InterlockedCompareExchange(&text_focus,0,0))InterlockedExchange(&text_focus,0);
        push(EvKey,a.hex);frames();
    } else {
        if(!m.text_field)return false;
        while(!m.text.empty())m.text.pop_back();m.caret=0;for(wchar_t c:a.text)push(EvChar,c);InterlockedExchange(&text_focus,0);push(EvNameCommit);frames();
    }
    if(more_hold)more_hold(a,at);
    }
    for(const gfx::FitMiss &f:gfx::fit_log)++misfits[presses::pad(f.text.substr(0,40))+" kind "+std::to_string(f.kind)+" tab "+std::to_string(m.tab)+" mode "+std::to_string(static_cast<int>(ui_mode()))+" box "+std::to_string(f.box_w)+"x"+std::to_string(f.box_h)+" need "+std::to_string(f.need_w)+"x"+std::to_string(f.need_h)];
    gfx::fit_log.clear();if(want_exit)want_exit=false;
    return true;
}
static std::map<size_t,std::pair<std::string,std::string>> steps_seen;static bool watch_steps=true;   // edui1227-35: the edits as they were with so many steps of 되돌리기 to go: each of them must bring its own back
static void keep_step(const std::string &what) {if(!watch_steps || edit::stroke_open)return;const size_t n=edit::undo.size();steps_seen.erase(steps_seen.upper_bound(n),steps_seen.end());steps_seen[n]={presses::ops_text(),what};}
static void step_back(unsigned at) {   // one 되돌리기
    undo_last();const auto i=steps_seen.find(edit::undo.size());if(!watch_steps || undo_lost || !fault.empty() || i==steps_seen.end())return;
    const std::string now_ops=presses::ops_text();if(now_ops!=i->second.first)fail("one 되돌리기 brings back other edits",std::to_string(edit::undo.size())+" left, before "+(steps_seen.count(edit::undo.size()+1)?steps_seen[edit::undo.size()+1].second:std::string("?"))+" | "+presses::one_line(i->second.first)+" | "+presses::one_line(now_ops),at);
}
// edui1227-35: the memory a row takes and does not give back.
static double held_mb() {PROCESS_MEMORY_COUNTERS_EX c{};c.cb=sizeof(c);K32GetProcessMemoryInfo(GetCurrentProcess(),reinterpret_cast<PROCESS_MEMORY_COUNTERS *>(&c),sizeof(c));return static_cast<double>(c.PrivateUsage)/1048576;}
static std::map<std::string,double> grew;
struct Grew {std::string what;double from=held_mb();~Grew() {const double d=held_mb()-from;if(d>0.5 || d<-0.5)grew[what]+=d;}};
static bool play(const Act &a,unsigned at) {{const Grew g{"act "+say(a).substr(0,60)+" tab "+std::to_string(m.tab)+" mode "+std::to_string(static_cast<int>(ui_mode()))};if(!play_one(a,at))return false;}keep_step(say(a));++acts_done[a.kind];if(a.kind==0 || a.kind==6)++ids_done[a.s.id];if(edit::undo.size()>=150)undo_lost=true;return true;}
static unsigned edits,played;
// The rules of a sound world (scenario_editor_audit.h): what a row breaks that was whole before it.
#ifndef NO_RUNTIME_LOG
static std::map<std::pair<unsigned,unsigned>,unsigned> wrongs() {sedit::audit::Result r;sedit::audit::run(game_world(),r,100000);std::map<std::pair<unsigned,unsigned>,unsigned> v;const sedit::World w=game_world();
    const auto no_city=[&](unsigned f) {for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_city(b))if(sedit::base_at(w,b) && sedit::base_force(w,b)==f)return false;return true;};
    for(const sedit::audit::Hit &h:r.hits)if(h.rule!=sedit::audit::GateHome || !no_city(h.detail>>16))v[{h.rule,h.id}]=h.detail;
    return v;   // left out: a force that holds gates only (settle_gates lets it be)
}
static const char *rule_name(unsigned r) {return sedit::audit::name(r);}
#else   // the public DLL has no audit: the other promises are looked at there
static std::map<std::pair<unsigned,unsigned>,unsigned> wrongs() {return {};}
static const char *rule_name(unsigned) {return "";}
#endif
static std::map<std::pair<unsigned,unsigned>,unsigned> wrong0;static std::map<std::string,unsigned> broken;
static const presses::Page *first_page;static std::string ops0,last_ops;static bool made0;   // the page of the row and the edits it begins with (q_made_trait: a made trait)
static void finish(unsigned at) {   // the three promises
    const Grew g{"finish"};end_stroke();InterlockedExchange(&text_focus,0);
    const presses::Shot after=presses::take();const std::string text=last_ops=presses::ops_text();edits+=static_cast<unsigned>(edit::undo.size());
    std::string rule,rule_more;for(const auto &h:wrongs())if(!wrong0.count(h.first)) {const std::string what=std::string("rule ")+rule_name(h.first.first);++broken[what];if(rule.empty()) {rule=what;rule_more="id "+std::to_string(h.first.second)+" detail "+std::to_string(h.second);}}
    {sedit::EditSet t;unsigned skipped=0;if(!sedit::parse(text,t,&skipped) || skipped)fail("the saved text is read again",std::to_string(skipped),at);else {sedit::EditSet u;const std::string once=sedit::serialize(t);if(!sedit::parse(once,u,&skipped) || skipped || sedit::serialize(u)!=once)fail("the saved text changes when it is read",presses::one_line(once),at);}}   // the first reading joins two values of one field that an undone edit stood between
    const bool all=edit::undo.size()<150 && !undo_lost;while(!edit::undo.empty())step_back(at);
    fixdefs::watch_locked();   // the next frame does it
    if(all) {
        const std::string rest=presses::ops_text();if(rest!=ops0)fail("되돌리기 leaves edits",presses::one_line(rest),at);
        const presses::Shot undone=presses::take(),*from=&presses::world0;presses::Shot begun;
        if(made0) {presses::start(true);if(more_begin)more_begin();edit::undo.clear();begun=presses::take();from=&begun;}
        const auto left=presses::changes_of(*from,undone);if(!left.empty())fail("되돌리기 leaves bytes",presses::show(left),at);
    }
    if(text.find("basecreate ")==std::string::npos) {   // as presses::replay, with the words of this file
        const unsigned wrong=presses::wrong,m0=misses,t0=total_misses;presses::replay(presses::last_spot,text,after);++played;
        if(presses::wrong!=wrong) {presses::wrong=wrong;misses=m0;total_misses=t0;fail(presses::last_bad.c_str(),presses::last_more,at);}
    }
    if(!rule.empty())fail(rule.c_str(),rule_more,at);
}
// What is in use, as the game tells it (its own check of a pointer): a base that is given up, a building taken away and an area without a city are not.
static std::map<uint8_t *,unsigned> things;
static bool in_use(uint8_t *o) {
    using namespace sedit;const auto it=things.find(o);if(it==things.end())return true;
    if(it->second==1)return !field<uint8_t>(o,BaseDead);
    if(it->second==2)return field<uint8_t>(o,off::BuildingType)!=0;
    return field<uint8_t>(o,off::AreaInitBase)!=0;
}
static void learn_things() {
    using namespace sedit;const World w{fake.root.data(),nullptr};things.clear();
    for(unsigned b=1;b<=MaxBase;++b) {if(uint8_t *o=base_slot(w,b))things[o]=1;if(uint8_t *o=building_slot(w,b))things[o]=2;}
    for(unsigned a=1;a<=MaxArea;++a)if(uint8_t *o=area_slot(w,a))things[o]=3;
}
static void begin() {const Grew g{"begin"};presses::now_page=first_page;presses::start(true);if(more_begin)more_begin();edit::undo.clear();ops0=presses::ops_text();made0=!edit::current.ops.empty();look(centre[12],46);at_ms=presses::clock0+=1000000;since_present=3;frames();undo_lost=false;steps_seen.clear();keep_step("the beginning");}
static bool row(const std::vector<Act> &acts) {begin();fault.clear();again_now=true;unsigned i=0;for(const Act &a:acts) {want_chip=i+1<acts.size() && acts[i+1].kind==0 && acts[i+1].s.where==-1;play(a,i++);if(!fault.empty())break;}again_now=false;if(fault.empty())finish(i);return !fault.empty();}
// 2026-12-26 (row 1046): 최대 내구 goes below the wall and up again. The list keeps the last cap only, so the map has the wall a new game has; each 되돌리기 goes back.
static void check_wall() {
    using namespace sedit;presses::put_back();const World w=game_world();uint16_t &wall=field<uint16_t>(building_at(w,8),off::BuildingDurability);const unsigned was=wall;
    const auto say_wall=[&](unsigned want,const char *what) {if(wall!=want) {printf("MISS wall: %s %u, not %u\n",what,wall,want);++misses;++total_misses;}};
    const auto cap=[](unsigned v){live_tail(Op{OpKind::BaseFieldSet,8,BaseFieldGateCap,v});};
    cap(2100);say_wall(2100,"a lower cap");cap(9899);say_wall(was,"the cap up again");cap(3000);say_wall(3000,"down again");undo_last();say_wall(was,"되돌리기");
    live_tail(Op{OpKind::BaseFieldSet,8,BaseFieldDurability,5000});cap(2100);cap(9000);say_wall(5000,"a wall of the player");undo_last();say_wall(5000,"되돌리기 of the cap");undo_last();say_wall(was,"되돌리기 of both");
    if(!edit::current.ops.empty()) {printf("MISS wall: edits left\n");++misses;++total_misses;}
    presses::put_back();edit::undo.clear();
}
static void ready() {   // the made-up world as every row finds it
    presses::clock0=1000000000ull;while(!edit::undo.empty())undo_last();edit::reset_current(1);make_map();learn_things();harness_alive=&in_use;refresh_owners();refresh_links();session::base_year=190;session::base_fact=1;origin::take(game_world());look(centre[12],46);presses::remember();presses::quiet=true;wrong0=wrongs();
}
static std::vector<std::string> lists(uint64_t from,unsigned rows,unsigned steps) {   // the edits of rows nobody looks at, for the files that are broken (scenario_editor_storage_checks.inl)
    ready();std::vector<std::string> out;
    for(uint64_t n=from;n<from+rows;++n) {seed=n*0x9E3779B97F4A7C15ull|1;for(int i=0;i<8;++i)roll(2);do first_page=&presses::pages[roll(static_cast<unsigned>(std::size(presses::pages)))];while(!strcmp(first_page->name,"changes") || !presses::wanted(first_page->name));
        begin();fault.clear();for(unsigned i=0;i<steps && edit::undo.size()<140;++i)play(choose(),i);end_stroke();out.push_back(presses::ops_text());}
    presses::put_back();fault.clear();return out;
}
static void run(uint64_t from,unsigned seeds,unsigned steps,double seconds) {
    const ULONGLONG t0=GetTickCount64();const auto spent=[&]{return static_cast<double>(GetTickCount64()-t0)/1000;};
    ready();printf("  rules: %u wrong in the made-up world\n",static_cast<unsigned>(wrong0.size()));
    check_wall();double first_mb=0;unsigned rows=0,pressed=0,bad=0;std::map<std::string,unsigned> known;
    for(uint64_t n=from;n<from+seeds && spent()<seconds;++n) {
        seed=n*0x9E3779B97F4A7C15ull|1;for(int i=0;i<8;++i)roll(2);
        do first_page=&presses::pages[roll(static_cast<unsigned>(std::size(presses::pages)))];while(!strcmp(first_page->name,"changes") || !presses::wanted(first_page->name));
        begin();fault.clear();std::vector<Act> acts;++rows;now_seed=n;now_acts=&acts;
        for(unsigned i=0;i<steps && fault.empty() && (edit::undo.size()<140 || (more_begin && n%4==0));++i) {acts.push_back(choose());play(acts.back(),i);++pressed;}
        if(fault.empty())finish(steps);
        if(rows==1)first_mb=held_mb();else if(rows%10==0)printf("  held %u rows %.0f MB\n",rows,held_mb());
        if(fault.empty())continue;
        const std::string what=fault,more=fault_more,row_ops=last_ops;++bad;if(known[what]++>=4)continue;   // the same words four times are enough
        const ULONGLONG s0=GetTickCount64(),most=seeds==1?static_cast<ULONGLONG>(seconds*1000):12000;std::vector<Act> least=acts;const bool again=row(least) && fault==what;std::string last=more;
        if(again)for(size_t part=std::max<size_t>(1,least.size()/2);;part=std::max<size_t>(1,part/2)) {
            bool cut=false;for(size_t i=0;i<least.size() && GetTickCount64()-s0<most;) {std::vector<Act> t=least;t.erase(t.begin()+static_cast<ptrdiff_t>(i),t.begin()+static_cast<ptrdiff_t>(std::min(t.size(),i+part)));if(row(t) && fault==what) {least=t;last=fault_more;cut=true;}else i+=part;}
            if(GetTickCount64()-s0>=most || (part==1 && !cut))break;
        }
        printf("MISS walk seed %llu page %s: %s | %s%s\n",static_cast<unsigned long long>(n),first_page->name,what.c_str(),last.c_str(),again?"":" (not again)");++misses;++total_misses;
        if(!again) {printf("    ops %s\n",row_ops.c_str());for(const Act &a:acts)printf("    %s\n",say(a).c_str());}   // the whole row: something it needs is not made again by begin()
        if(again) {begin();fault.clear();unsigned i=0;for(const Act &a:least) {play(a,i++);printf("    %s | %s\n",say(a).c_str(),presses::pad(session::message).substr(0,150).c_str());}printf("    ops %s\n",[] {std::string t=presses::ops_text();for(char &c:t)if(c=='\n')c=';';return t;}().c_str());finish(i);}
    }
    presses::quiet=false;now_acts=nullptr;presses::put_back();harness_alive=nullptr;m=Model();
    if(rows<seeds && seeds<=10) {printf("MISS walk: only %u of %u rows in %.0f s\n",rows,seeds,seconds);++total_misses;}   // edui1228-31: a busy PC must not check less and pass
    for(const auto &k:misfits)printf("  fit %u x %s\n",k.second,k.first.c_str());
    for(const auto &k:slow)printf("  slow %u x %s\n",k.second,k.first.c_str());
    for(const auto &k:broken)printf("  broken %u x %s\n",k.second,k.first.c_str());
    for(const auto &k:known)printf("  fault %u x %s\n",k.second,k.first.c_str());
    if(more_begin) {static const char *const k[]={"press","map","menu","key","type","wheel","hold","real key","size","another window","camera"};printf("  kinds:");for(const auto &d:acts_done)printf(" %s %u",k[d.first],d.second);printf("\n  spots pressed:");for(const auto &d:ids_done)printf(" %u:%u",d.first,d.second);printf("\n  time: put back %.0f, picture %.0f, bytes %.0f, frames %.0f, replay %.0f s\n",presses::spent[0]/1000,presses::spent[1]/1000,presses::spent[2]/1000,presses::spent[3]/1000,presses::spent[4]/1000);}
    {std::vector<std::pair<double,std::string>> v;for(const auto &g:grew)v.push_back({g.second,g.first});std::sort(v.rbegin(),v.rend());for(size_t i=0;i<v.size() && i<12;++i)printf("  grew %.1f MB x %s\n",v[i].first,v[i].second.c_str());}
    printf("  memory: %.0f MB after the first row, %.0f MB at the end\n",first_mb,held_mb());
    printf("  walk: %u rows, %u presses, %u edits taken back, %u played again, %u bad, slowest %.0f ms, %.1f s\n",rows,pressed,edits,played,bad,slowest,spent());
}
}
