// edui1227-35 (user 2026-12-27 「어디까지 테스트 했나? 무작위 ui 클릭 조합 극한조건 테스트 다 해봤어?」, 「돌려 극한조건까지 전부 다」): the mixed rows of scenario_editor_walk_checks.inl with the rest of
// what a hand does, through the editor's own window procedure (window_inner): things held and let go on the map, on another thing or outside, with the wheel, Esc, 되돌리기, the right button or another
// window size in between, with Shift, Ctrl or Alt, a button whose release never comes; every key it knows; other window sizes, other places of the camera. And from a scenario where nothing more fits:
// 150 new officers, 100 new traits, 22 new tactics, every slot of an officer used. Included after it, in namespace screen.
// h.exe <fonts> <png> stress <first seed> <seeds> <steps> <seconds> <size 0..2> <0 plain, 1 full>
namespace stress {
using walks::Act;using walks::roll;using walks::fail;using presses::Spot;
static HWND window;static int start_size;static bool full;static std::map<std::string,unsigned> done;static std::set<unsigned> seen,pressed_ids;
static const int sizes[3][2]={{1280,720},{1920,1080},{2560,1600}};
static void set_size(int k) {
    if(W==sizes[k][0] && H==sizes[k][1] && back)return;
    if(back)back->Release();
    back=nullptr;W=sizes[k][0];H=sizes[k][1];bd.Width=static_cast<UINT>(W);bd.Height=static_cast<UINT>(H);if(FAILED(dev->CreateTexture2D(&bd,nullptr,&back))) {miss("back buffer");return;}
    buffer_w=W;buffer_h=H;SetWindowPos(window,nullptr,0,0,W,H,SWP_NOACTIVATE|SWP_NOZORDER);
}
static int real(unsigned message,POINT at,WPARAM wp=0) {POINT p=at;if(message==WM_MOUSEWHEEL)ClientToScreen(window,&p);return window_inner(window,message,wp,MAKELPARAM(static_cast<short>(p.x),static_cast<short>(p.y)));}
static bool all_real(unsigned message,POINT at,WPARAM wp) {   // the older acts too: the button is down for as long as they hold it
    if(message==WM_LBUTTONDOWN)harness_button=true;
    if(message==WM_LBUTTONUP)harness_button=false;
    if(message==WM_RBUTTONUP)real(WM_RBUTTONDOWN,at,MK_RBUTTON);
    real(message,at,message==WM_MOUSEWHEEL?MAKEWPARAM(0,static_cast<WORD>(static_cast<short>(wp))):wp);return true;
}
enum Kind:int {Hold=6,Key,Size,Away,Camera};enum Mid:int {Nothing=0,MidWheel,MidEsc,MidSize,MidRight,MidUndo,Mids};enum End:int {LetGo=0,Killed,Lost,EndCount};
static const int keys[]={VK_ESCAPE,'Z','F','V',VK_TAB,VK_UP,VK_DOWN,VK_RETURN,VK_BACK,VK_DELETE,VK_LEFT,VK_RIGHT,VK_HOME,VK_END,'7','A',VK_PROCESSKEY,VK_F5,VK_SPACE};
static bool choose(Act &a) {
    const unsigned r=roll(100);if(r>=44)return false;
    if(r<24) {
        std::vector<Spot> all=walks::there();if(all.empty())return false;
        a.kind=Hold;const unsigned what=roll(10);std::vector<Spot> v;
        if(what<7) {for(const Spot &s:all)if(s.id==HFace || s.id==HTItem || s.id==HRecent || s.id==HRow || s.id==HBar || s.id==HSlide || s.id==HWall || s.id==HPenta || s.id==HYear || s.id==HFlag || s.id==HPhoto || s.id==HNumCell || s.id==HCell || s.id==HChip || (s.id==HAct && s.arg==ActCardFace))v.push_back(s);
            if(!v.empty()) {std::set<unsigned> ids;for(const Spot &s:v)ids.insert(s.id);unsigned n=roll(static_cast<unsigned>(ids.size()));auto i=ids.begin();while(n--)++i;v.erase(std::remove_if(v.begin(),v.end(),[&](const Spot &s) {return s.id!=*i;}),v.end());}}
        if(v.empty())v=all;
        a.s=v[roll(static_cast<unsigned>(v.size()))];
        switch(roll(5)) {case 0:a.to=0;break;case 1:case 2:a.to=1;a.hex=centre[1+roll(Places)]+(roll(3)?0u:roll(4));break;case 3:a.to=2;a.d=all[roll(static_cast<unsigned>(all.size()))];break;default:a.to=3;}
        a.mid=roll(3)?Nothing:1+static_cast<int>(roll(Mids-1));a.end=roll(8)?LetGo:1+static_cast<int>(roll(EndCount-1));a.mod=roll(4)?0u:roll(3)==0?VK_MENU:roll(2)?VK_SHIFT:VK_CONTROL;return true;
    }
    if(r<36) {a.kind=Key;a.hex=static_cast<unsigned>(keys[roll(static_cast<unsigned>(std::size(keys)))]);a.mod=a.hex=='Z' || a.hex=='F' || a.hex=='V'?VK_CONTROL:roll(4)?0u:VK_SHIFT;return true;}
    if(r<38) {a.kind=Size;a.hex=roll(3);return true;}
    if(r<40) {a.kind=Away;a.hex=roll(3);return true;}
    a.kind=Camera;a.hex=centre[1+roll(Places)];a.to=14+roll(70);return true;
}
static std::string say_more(const Act &a) {
    static const char *const mids[]={"","wheel","Esc","another size","right button","Ctrl+Z"},*const ends[]={"let go","another window","the release is lost"},*const to[]={"where it was","on the map","on","outside"};char b[300]={};
    if(a.kind==Hold)snprintf(b,300,"hold id=%u arg=0x%X about=%u:%u where=%d key %u, %s, %s hex %u id=%u arg=0x%X where=%d, %s",a.s.id,a.s.arg,a.s.about>>24,a.s.about&0xFFFFFFu,a.s.where,a.mod,mids[a.mid],to[a.to],a.hex,a.d.id,a.d.arg,a.d.where,ends[a.end]);
    else if(a.kind==Key)snprintf(b,300,"key 0x%X with 0x%X",a.hex,a.mod);else snprintf(b,300,"%s %u %u",a.kind==Size?"size":a.kind==Away?"another window":"camera",a.hex,a.to);
    return b;
}
static std::string held() {   // what is still in the hand
    std::string s;const auto add=[&](bool on,const char *w) {if(on)s+=std::string(s.empty()?"":" ")+w;};
    add(m.drag_on,"officer");add(m.grab.kind!=0,"thing");add(m.carry.on,"carried");add(m.bar_drag!=0,"bar");add(m.slide!=0,"slider");add(map_down,"map");add(m.turning,"turning");add(m.link_drag,"line");add(m.t_drag!=0,"table");return s;
}
static void same_focus(const Act &a,unsigned at) {   // the keyboard goes where the box is
    const bool focus=InterlockedCompareExchange(&text_focus,0,0)!=0;if(focus!=(m.text_field!=0))fail(focus?"the keyboard is held and no box is open":"a box is open and the keyboard does not reach it",walks::say(a)+" box "+std::to_string(m.text_field)+" tab "+std::to_string(m.tab),at);
    if(m.text.size()>4000)fail("a text without an end",std::to_string(m.text.size()),at);
}
static void hold_button(int key) {harness_button=key!=0;}
static bool play(const Act &a,unsigned at) {
    using walks::frames;
    if(a.kind==Hold) {
        const std::vector<Spot> all=walks::there();const auto find=[&](const Spot &want) {return std::find_if(all.begin(),all.end(),[&](const Spot &x) {return x.id==want.id && x.arg==want.arg && x.about==want.about && x.where==want.where;});};
        const auto s=find(a.s);if(s==all.end())return false;
        POINT to=s->at;if(a.to==1) {if(a.hex>=sedit::HexCount)return false;to=on_screen(a.hex);}else if(a.to==2) {const auto d=find(a.d);if(d==all.end())return false;to=d->at;}else if(a.to==3)to={-40,-40};
        const std::string ops=s->id==HLocked?presses::ops_text():std::string();presses::last_spot=*s;harness_key=static_cast<int>(a.mod);hold_button(1);real(WM_MOUSEMOVE,s->at);real(WM_LBUTTONDOWN,s->at,MK_LBUTTON);frames();
        POINT mid={(s->at.x+to.x)/2,(s->at.y+to.y)/2};real(WM_MOUSEMOVE,mid,MK_LBUTTON);frames();
        if(a.mid==MidWheel)real(WM_MOUSEWHEEL,mid,MAKEWPARAM(0,static_cast<WORD>(-120)));else if(a.mid==MidEsc) {window_inner(window,WM_KEYDOWN,VK_ESCAPE,0);window_inner(window,WM_KEYUP,VK_ESCAPE,0);}
        else if(a.mid==MidSize)set_size((start_size+1)%3);else if(a.mid==MidRight) {real(WM_RBUTTONDOWN,mid,MK_RBUTTON);real(WM_RBUTTONUP,mid);}else if(a.mid==MidUndo) {const int k=harness_key;harness_key=VK_CONTROL;window_inner(window,WM_KEYDOWN,'Z',0);harness_key=k;}
        if(a.mid)frames();
        if(a.to==1)harness_hex=a.hex;
        real(WM_MOUSEMOVE,to,MK_LBUTTON);frames();hold_button(0);
        if(a.end==LetGo)real(WM_LBUTTONUP,to);else if(a.end==Killed) {window_inner(window,WM_KILLFOCUS,0,0);}
        harness_key=0;frames();frames();frames();harness_hex=sedit::HexCount;
        if(const std::string h=held();!h.empty())fail("something stays in the hand",h+" | "+say_more(a),at);
        if(s->id==HLocked && !a.mid && a.to==0 && presses::ops_text()!=ops)fail("a locked spot changed something",say_more(a),at);
        set_size(a.mid==MidSize?start_size:W==1280?0:W==1920?1:2);pressed_ids.insert(a.s.id);
    } else if(a.kind==Key) {
        const bool focus=InterlockedCompareExchange(&text_focus,0,0)!=0;harness_key=static_cast<int>(a.mod);const int down=window_inner(window,WM_KEYDOWN,a.hex,0),up=window_inner(window,WM_KEYUP,a.hex,1<<30);harness_key=0;
        if(focus && (!down || !up) && a.hex!=VK_ESCAPE && a.hex!=VK_RETURN)fail("a key of a box goes to the game",say_more(a),at);
        frames();
    } else if(a.kind==Size) {set_size(static_cast<int>(a.hex));frames();frames();
    } else if(a.kind==Away) {window_inner(window,a.hex==0?WM_KILLFOCUS:a.hex==1?WM_CAPTURECHANGED:WM_ACTIVATEAPP,0,0);frames();
    } else {if(a.hex>=sedit::HexCount)return false;look(a.hex,a.to);frames();frames();}
    same_focus(a,at);
    return true;
}
// ---- a scenario where nothing more fits
static unsigned made[3];static double fill_ms;static bool wide;   // wide: the traits past the original's table, a hundred formations and their 상성 too (edui1227-35, -38)
static void fill_forms() {
    using K=sedit::OpKind;for(unsigned n=0;n<200 && free_form();++n) {m.formation=1+n%6;new_form();}if(free_form())miss("a hundred formations",free_form());
    std::vector<sedit::Op> ops;for(unsigned n=sedit::FirstOwnForm;n<=sedit::LastForm;++n)ops.push_back(sedit::Op{K::FormBase,n,1,1+n%sedit::TroopShapes});
    for(unsigned a=1;a<=sedit::LastForm;++a)for(unsigned d=1;d<=sedit::LastForm;++d)if(sedit::match_form(a) && sedit::match_form(d) && (a+d)%4==0)ops.push_back(sedit::Op{K::FormMatch,a,sedit::match_b(d,(a+d/4)%sedit::MatchKinds),1+(a*7+d)%99});
    for(unsigned f=1;f<=46;++f)for(unsigned p=1;p<=10;++p)ops.push_back(sedit::Op{K::ForceForm,f,p,21+(f*10+p)%100});
    for(unsigned t=1;t<=150;++t)ops.push_back(sedit::Op{K::TraitForm,t,1+t%10,21+t%100});
    if(!live_keyed(ops,{}))miss("the 상성 of a hundred formations",static_cast<long long>(ops.size()));
}
static void fill() {
    const ULONGLONG t0=GetTickCount64();const sedit::World w=game_world();made[0]=made[1]=made[2]=0;
    for(unsigned k=0;k<(wide?1200u:110u) && trait_from(1+k%150,true);++k)++made[1];
    if(wide)fill_forms();
    for(unsigned k=0;k<(wide?1200u:150u);++k)if(tactic_from(1+k%150,true))++made[2];else if(!sedit::free_tactic(w,true) && !sedit::free_tactic(w,false))break;
    const std::wstring name[3]={L"일곱글자긴이름",L"가나다라마바사",L"아자차카타파하"};
    for(unsigned k=0;k<160;++k) {const unsigned id=person_from(1+k%200,1+k%46,0,k%9==0?name:nullptr);if(!id)break;++made[0];
        if(k%5==0)for(unsigned s=0;s<9;++s)live_tail(sedit::Op{sedit::OpKind::PersonFieldSet,id,sedit::FieldTrait+s,(wide?256u+(k*37+s*131)%1100u:256u+(k+s*7)%100)});
        if(wide && k%5==0)for(unsigned s=0;s<10;++s)live_tail(sedit::Op{sedit::OpKind::PersonFieldSet,id,sedit::FieldTactic+s,256u+(k*41+s*127)%1000u});}   // traits1227-9
    edit::undo.clear();++people_epoch;++rev;session::message.clear();fill_ms=static_cast<double>(GetTickCount64()-t0);
}
static void at_the_limit() {   // one more of each: told so, and nothing changes; one taken back makes room for one
    presses::now_page=&presses::pages[0];presses::put_back();presses::start(true);fill();printf("  full: %u officers, %u traits, %u tactics, %zu edits, %.0f ms\n",made[0],made[1],made[2],edit::current.ops.size(),fill_ms);
    if(made[0]!=150 || made[1]!=(wide?1100u:100u) || made[2]!=(wide?1022u:22u))miss("how many fit",made[0]*1000000ll+made[1]*1000+made[2]);
    const std::string ops=presses::ops_text();const auto before=presses::take();
    const auto refused=[&](const char *what,unsigned got) {if(got || session::message.empty() || presses::ops_text()!=ops || !presses::changes_of(before,presses::take()).empty() || !edit::undo.empty()) {miss(what,got);tell();}session::message.clear();};
    refused("officer 151",person_from(5,3));refused("trait 101",trait_from(5,true));refused("tactic 23",tactic_from(5,true));
    if(wide)return;
    presses::start(true);edit::undo.clear();for(unsigned k=0;k<110 && trait_from(1+k%150,true);++k) {}
    for(unsigned k=0;k<160 && person_from(1+k%200,1+k%46);++k) {}
    undo_last();const unsigned again=person_from(7,2);if(!again)miss("a place that was given back");if(person_from(7,2))miss("and only one");
}
// What the rows found on 2026-12-27, each by itself: the rows change with every new button.
static void found_before() {
    presses::now_page=&presses::pages[0];const sedit::World w=game_world();const auto clean=[] {while(!edit::undo.empty())undo_last();presses::put_back();presses::start(true);edit::undo.clear();};
    const auto brush=[](unsigned cell,unsigned flags) {begin_stroke();live_style(cell,flags,&edit::undo.back().cells);end_stroke();};
    clean();const std::string none=presses::ops_text();unsigned cell=0;for(unsigned h=centre[3]+3;!cell && h<sedit::HexCount;++h)if(sedit::hex_at(w,h))cell=h;
    brush(cell,1);live_person_field(7,1,91);brush(cell,0);live_person_field(8,1,92);undo_last();undo_last();
    if(edit::current.ops.size()!=2 || edit::current.ops.back().kind!=sedit::OpKind::PersonFieldSet)miss("되돌리기 of a brush puts the edits in another order",static_cast<long long>(edit::current.ops.size()));
    undo_last();undo_last();if(presses::ops_text()!=none)miss("an edit in front of a brush stays after 되돌리기",static_cast<long long>(edit::current.ops.size()));
    clean();uint8_t *p=sedit::person_num(w,10);uint8_t &room=sedit::field<uint8_t>(p,0xF4),&stat=sedit::field<uint8_t>(p,0xEE);const uint8_t was[2]={room,stat};
    stat=60;room=0;live_person_field(10,2,55);const uint8_t straight=room;undo_last();stat=60;room=0;live_person_field(10,2,200);live_person_field(10,2,55);if(room!=straight || stat!=55)miss("a value typed over another leaves something of the first",room);
    undo_last();if(stat!=60 || room!=0)miss("되돌리기 of a value typed twice",stat*1000+room);
    room=was[0];stat=was[1];clean();
    {   // edui1227-35, 2026-12-28: the first value, a definition of the list changed again, the second value; and one officer of 집중 편집 twice. The new game has the same 성장 여유
        const auto define=[&](unsigned v) {live_keyed({sedit::Op{sedit::OpKind::FormationDef,3,0,v}},form_pieces(w,3));};
        const auto look=[&](const char *what,size_t lines) {
            const unsigned wrong=presses::wrong,m0=misses,t0=total_misses;if(edit::current.ops.size()!=lines)miss(what,static_cast<long long>(edit::current.ops.size()));
            const presses::Shot now_here=presses::take();const std::string text=presses::ops_text();presses::replay(presses::last_spot,text,now_here);if(presses::wrong!=wrong) {presses::wrong=wrong;misses=m0;total_misses=t0;miss(what);}clean();
        };
        define(61);live_person_field(10,2,200);define(62);live_person_field(10,2,55);look("a definition changed between two values of one officer",3);
        define(61);live_person_field(10,2,200);define(62);live_person_field(10,2,55);undo_last();if(stat!=200 || edit::current.ops.size()!=2)miss("그 둘째 값을 되돌리기",stat);live_person_field(10,2,120);live_person_field(10,2,90);look("and typed on after 되돌리기",3);
        live_people_fields({{sedit::OpKind::PersonFieldSet,10,2,200}});live_people_fields({{sedit::OpKind::PersonFieldSet,10,2,55}});look("one officer of 집중 편집 twice",2);
        live_people_fields({{sedit::OpKind::PersonFieldSet,10,2,200}});live_person_field(10,2,55);look("집중 편집, then typed",1);
        live_people_fields({{sedit::OpKind::PersonFieldSet,10,2,200}});live_people_fields({{sedit::OpKind::PersonFieldSet,10,2,120}});live_person_field(10,2,55);look("집중 편집 twice, then typed",2);
        live_people_fields({{sedit::OpKind::PersonFieldSet,10,2,200}});{unsigned no=0;live_bundle({sedit::Op{sedit::OpKind::PersonFieldSet,10,2,55}},no);}look("집중 편집, then a bundle",1);
        define(61);live_person_field(10,2,200);define(62);{unsigned no=0;live_bundle({sedit::Op{sedit::OpKind::PersonFieldSet,10,2,120},sedit::Op{sedit::OpKind::PersonFieldSet,10,2,55}},no);}look("a bundle that says it twice, behind another value",4);
        for(const bool between:{false,true}) {   // 원본 값으로: the ability and its 성장 여유 as they were, no line left; one 되돌리기
            unsigned who=0;sedit::each_person(w,[&](unsigned n,uint8_t *q) {if(!who && n>1 && q[0xF0]<100 && q[0xF6]!=100-q[0xF0] && sedit::person_field_allowed(w,n,4))who=n;});if(!who) {miss("an officer who does not grow to 100");break;}
            uint8_t *q=sedit::person_num(w,who);const uint8_t had[2]={q[0xF0],q[0xF6]};live_person_field(who,4,200);if(between)live_person_field(who,3,7);
            std::vector<Change> lines;for(const Change &c:changes(w))if(c.kind==sedit::OpKind::PersonFieldSet && c.a==who && c.b==4)lines.push_back(c);if(lines.size()!=1)miss("고친 곳 has the ability",static_cast<long long>(lines.size()));
            change_back(lines);if(q[0xF0]!=had[0] || q[0xF6]!=had[1] || edit::current.ops.size()!=(between?1u:0u))miss("원본 값으로 of an ability",q[0xF0]*1000+q[0xF6]);
            undo_last();if(q[0xF0]!=200 || edit::current.ops.size()!=(between?2u:1u))miss("원본 값으로 taken back",q[0xF0]);change_back(lines);look("원본 값으로 of an ability, then a new game",between?1:0);
        }
        // the wall of a gate and of a city goes down with its 최대 내구: the same ways, and the wall of the new game
        unsigned gate=0;for(unsigned b=sedit::FirstGate;b<=sedit::MaxBase && !gate;++b)if(sedit::building_at(w,b))gate=b;
        for(const unsigned at:{gate,3u})for(int way=0;way<6;++way) {
            uint8_t *wall_=sedit::building_at(w,at);if(!wall_) {miss("a building",at);continue;}
            uint16_t &wall=sedit::field<uint16_t>(wall_,sedit::off::BuildingDurability);const uint16_t stood=wall;const auto cap=[&](unsigned v) {return sedit::Op{sedit::OpKind::BaseFieldSet,at,sedit::BaseFieldGateCap,v};};
            const auto bundle=[&](unsigned v) {unsigned no=0;live_bundle({cap(v)},no);};const auto to_original=[&] {std::vector<Change> lines;for(const Change &c:changes(w))if(c.kind==sedit::OpKind::BaseFieldSet && c.a==at && c.b==sedit::BaseFieldGateCap)lines.push_back(c);if(lines.size()!=1)miss("고친 곳 has 최대 내구",static_cast<long long>(lines.size()));change_back(lines);};
            const unsigned low=stood>40?stood/2u:20u;static const char *const ways_[]={"최대 내구 in a bundle twice","typed, then a bundle","a bundle, then typed","원본 값으로 of 최대 내구","원본 값으로 with another edit between","a bundle taken back, then typed twice"};
            if(way==0) {bundle(low);bundle(9000);}else if(way==1) {live_tail(cap(low));bundle(9000);}else if(way==2) {bundle(low);live_tail(cap(9000));live_tail(cap(8000));}
            else if(way==3) {live_tail(cap(low));to_original();if(wall!=stood || !edit::current.ops.empty())miss(ways_[way],wall);undo_last();if(wall!=low || edit::current.ops.size()!=1)miss("원본 값으로 of 최대 내구 taken back",wall);to_original();}
            else if(way==4) {live_tail(cap(low));live_person_field(8,1,92);to_original();if(wall!=stood || edit::current.ops.size()!=1)miss(ways_[way],wall);}
            else {bundle(low);undo_last();if(wall!=stood)miss("a bundle of 최대 내구 taken back",wall);live_tail(cap(low));live_tail(cap(9000));if(wall!=stood)miss(ways_[way],wall);}
            look(ways_[way],edit::current.ops.size());
        }
    }
    // Two values of one field with something between them; what is between them may leave the list again. The new game has what the map shows.
    const auto same_game=[&](const char *what) {const unsigned wrong=presses::wrong,m0=misses,t0=total_misses;const presses::Shot now=presses::take();const std::string text=presses::ops_text();presses::replay(presses::last_spot,text,now);if(presses::wrong!=wrong) {presses::wrong=wrong;misses=m0;total_misses=t0;miss(what);printf("    %s | %s\n",presses::one_line(text).c_str(),presses::last_more.c_str());}};
    const auto typed=[&](int way) {   // same_game puts the map back: one look each time
        live_person_field(10,2,200);if(way==0)live_person_field(11,1,77);else if(way<3 || way==6)brush(cell,1);else live_person_field(10,1,66);
        live_person_field(10,2,55);if(way==2)brush(cell,0);if(way==4 || way==5)undo_last();if(way==5)undo_last();if(way==6) {brush(cell,0);live_person_field(10,2,120);}
    };
    static const char *const ways[]={"a value typed twice with another officer between","a value typed twice with a brush between","a value typed twice and the brush between is rubbed out","a value typed twice with another value between","a value typed twice, the second taken back","a value typed twice, both later ones taken back","a third value after the brush between is rubbed out"};
    for(int way=0;way<7;++way) {typed(way);same_game(ways[way]);clean();}
    m.drag_on=true;m.drag_person=7;hold_button(1);walks::frames();if(!m.drag_on)miss("a held officer is dropped");hold_button(0);walks::frames();walks::frames();walks::frames();if(!held().empty())miss("the release is lost and he stays in the hand");
    {const unsigned waits=waited;{std::string none_read;const std::wstring f=data_folder(L"saves")+L"\\held.txt";write_file(f,"x");const HANDLE h=CreateFileW(f.c_str(),GENERIC_READ,0,nullptr,OPEN_EXISTING,0,nullptr);
        if(h==INVALID_HANDLE_VALUE)miss("a file to hold");
        else {read_file(f,none_read);if(waited!=waits)miss("a page that is drawn waits for a file",waited-waits);{const Patient pressed_now;for(int k=0;k<9;++k)read_file(f,none_read);}if(waited-waits!=12)miss("a press waits 12 times 20 ms at most",waited-waits);CloseHandle(h);}DeleteFileW(f.c_str());}}
    InterlockedExchange(&text_focus,1);walks::frames();if(InterlockedCompareExchange(&text_focus,0,0))miss("the keyboard is held and no box is open");
    clean();
}
static void begin_more() {if(full)fill();walks::undo_lost=false;hold_button(0);harness_key=0;set_size(start_size);}
// The window changes its size again and again: what the page of the old size used has to come back. The game's Present lets the graphics
// device throw away what was released; here Flush does.
static double grows(unsigned times,bool flush) {
    for(int k=0;k<9;++k) {set_size(k%3);walks::frames();ctx->Flush();}
    const double from=walks::held_mb();for(unsigned k=0;k<times;++k) {set_size(static_cast<int>(k%3));walks::frames();if(flush)ctx->Flush();}
    return walks::held_mb()-from;
}
static void sizes_come_back() {
    const double kept=grows(60,true),waiting=grows(60,false);ctx->Flush();printf("  60 changes of size: %.0f MB more, %.0f MB while nothing is presented\n",kept,waiting);
    if(kept>60)miss("a change of size keeps memory",static_cast<long long>(kept));
    set_size(start_size);
}
static void run(uint64_t from,unsigned seeds,unsigned steps,double seconds,int size,int filled) {
    if(filled==2) {wide=true;extra_package(true);tactic_package(true);fixdefs::restore();}
    WNDCLASSW c{};c.lpfnWndProc=DefWindowProcW;c.hInstance=GetModuleHandleW(nullptr);c.lpszClassName=L"san14_editor_stress";RegisterClassW(&c);window=CreateWindowExW(WS_EX_NOACTIVATE|WS_EX_TOOLWINDOW,c.lpszClassName,L"",WS_POPUP,0,0,W,H,nullptr,nullptr,c.hInstance,nullptr);   // never shown
    if(!window) {miss("a window");return;}
    as_frame=true;real_mouse=&all_real;start_size=size;walks::watch_steps=!filled;set_size(size);full=filled!=0;walks::more_choose=&choose;walks::more_play=&play;walks::more_say=&say_more;walks::more_begin=&begin_more;walks::more_hold=&same_focus;
    walks::ready();found_before();sizes_come_back();
    if(full) {presses::quiet=false;at_the_limit();while(!edit::undo.empty())undo_last();presses::put_back();}
    walks::run(from,seeds,steps,seconds);walks::more_choose=nullptr;walks::more_play=nullptr;walks::more_begin=nullptr;walks::more_hold=nullptr;as_frame=false;real_mouse=nullptr;DestroyWindow(window);
}
}
