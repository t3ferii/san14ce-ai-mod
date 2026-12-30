// 「다른 시나리오의 무장 데려오기」 (edui1227-34, user 2026-12-27): scenario -> officers by their portraits -> go. Whoever is chosen comes as a new officer without a force; the officers,
// traits and tactics that stand here stay as they are (scenario_guests.h). Included by scenario_editor_screen.inl after scenario_editor_person_card.inl. Edit frame only.
namespace guests {
struct File {std::wstring path,name;bool preset=false;};
struct Found {std::wstring path,name,note;bool preset=false;unsigned all=0,made=0,pictured=0;};   // note: why it cannot be read
struct Source {Found from;std::vector<sedit::Op> ops;std::vector<sedit::Guest> people;};
static std::vector<File> files;static size_t looked;static std::vector<Found> found;static unsigned nobody;   // the files still to be looked into; the ones with officers, in that order
static std::map<int,std::string> bodies;static Source source;static std::set<unsigned> chosen;static unsigned last_one,view,serial;
struct Kept {share::Stamp stamp;Found f;};static std::map<std::wstring,Kept> known;                          // a file that did not change is not read again
constexpr int Across=5;constexpr double Cell=83,Tall=107;
static bool game_body(int base,std::string &body) {std::string file;size_t head=0;return base>=1 && read_original(base,file) && scenario_body::unpack(file,head,body);}
static bool (*plain_body)(int,std::string &)=&game_body;   // the drawn checks have no game to ask
static const std::string &body_of(int base) {   // of the original scenario on this PC
    const auto b=bodies.find(base);if(b!=bodies.end())return b->second;
    std::string plain;if(!plain_body(base,plain))plain.clear();
    if(bodies.size()>=12)bodies.clear();   // 0.7 MB each
    return bodies.emplace(base,std::move(plain)).first->second;
}
static bool read(const File &f,Source &out) {
    out=Source{};out.from.path=f.path;out.from.name=f.name;out.from.preset=f.preset;std::string text;sedit::Scenario s;
    if(!read_file(f.path,text) || !library::parsed(text,s)) {out.from.note=L"파일을 읽지 못했습니다.";return false;}
    if(!s.name.empty())out.from.name=s.name;
    const std::string &original=body_of(s.base);std::string mine=original;
    if(original.empty())out.from.note=L"이 PC에 바탕이 된 원래 시나리오가 없습니다. 새로 만든 무장만 보입니다.";   // its new officers need no original
    else if(!s.body.empty() && scenario_body::apply_line(mine,s.body)!=scenario_body::Good) {out.from.note=L"이 PC의 원래 시나리오가 만든 사람의 것과 다릅니다. 새로 만든 무장만 보입니다.";mine.clear();}
    out.ops=std::move(s.edits.ops);out.people=sedit::guests_of(out.ops,mine,original);
    out.from.all=static_cast<unsigned>(out.people.size());for(const sedit::Guest &g:out.people) {out.from.made+=g.made;out.from.pictured+=g.pictured;}
    return true;
}
static void list_files() {
    files.clear();found.clear();looked=0;nobody=0;const std::wstring dir=share_folder();
    for(const bool preset:{false,true}) {
        const size_t first=files.size();const std::wstring in=preset?dir+L"\\프리셋":dir;WIN32_FIND_DATAW fd{};HANDLE h=FindFirstFileW((in+L"\\*"+ShareExtension).c_str(),&fd);if(h==INVALID_HANDLE_VALUE)continue;
        do {
            if((fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) || (!preset && session::file==fd.cFileName))continue;
            std::wstring n=fd.cFileName;n.resize(n.size()-std::min(n.size(),wcslen(ShareExtension)));files.push_back(File{in+L"\\"+fd.cFileName,n,preset});
        } while(FindNextFileW(h,&fd));
        FindClose(h);std::sort(files.begin()+static_cast<std::ptrdiff_t>(first),files.end(),[](const File &a,const File &b){return a.name<b.name;});
    }
}
static void look_on() {   // one file a picture of the panel, so the panel never stops; the list only grows at its end
    if(looked>=files.size())return;
    const File &f=files[looked++];share::Stamp now;Kept k;
    if(share::stamp_of(f.path,now)) {
        const auto was=known.find(f.path);
        if(was!=known.end() && was->second.stamp==now)k=was->second;
        else {Source s;read(f,s);k.stamp=now;k.f=s.from;known[f.path]=k;}
        if(k.f.all || !k.f.note.empty())found.push_back(k.f);else ++nobody;
    }
    if(looked>=files.size())bodies.clear();
    ++rev;
}
static bool picked() {return !source.from.path.empty();}
static void forget() {source=Source{};chosen.clear();last_one=view=0;++serial;}
static void open(unsigned place) {
    if(place>=found.size())return;
    forget();const Found f=found[place];if(!share::looked)share::look();
    if(!read(File{f.path,f.name,f.preset},source)) {const std::wstring why=source.from.note;forget();session::say(L"「"+f.name+L"」: "+why);return;}
    bodies.clear();scroll[LGuests]=0;search[LGuests].clear();
}
static void start() {   // from 모든 무장, the page of a new officer, the 프리셋 page
    const unsigned here=m.copy_pick==CopyNewPerson?m.mk_city:sedit::city_number(m.base_detail) && !m.people_all?m.base_detail:0u;const sedit::World w=game_world();
    if(ui_mode()!=ModeOfficers)set_tab(TabBase);
    copy_open(CopyGuests);forget();m.mk_force=0;m.mk_city=here;m.mk_city=make_city(w);m.card_pick=PickNone;m.table=false;scroll[LGuestFrom]=0;search[LGuestFrom].clear();list_files();
}
static bool close() {if(picked()) {forget();return true;}return false;}   // one step up
// ---- the traits and tactics of the game itself: what a line of the other scenario starts from, whatever is edited here
static std::vector<uint8_t> tactic_first(const sedit::World &w,unsigned id) {
    uint8_t *t=sedit::tactic_at(w,id);if(!t)return {};
    std::vector<uint8_t> b(t,t+0x90);
    for(const fixdefs::Saved &s:fixdefs::saved)if(s.owner==t && s.at>=t && s.at+s.bytes.size()<=t+b.size())memcpy(b.data()+(s.at-t),s.bytes.data(),s.bytes.size());
    return b;
}
static std::vector<uint8_t> policy_first(const sedit::World &w,unsigned id) {   // as many bytes as an edit keeps of it
    uint8_t *t=sedit::policy_at(w,id);if(!t)return {};
    std::vector<uint8_t> b(t,t+sedit::PolicyEnd);for(const fixdefs::Saved &s:fixdefs::saved)if(s.owner==t && s.at>=t && s.at+s.bytes.size()<=t+b.size())memcpy(b.data()+(s.at-t),s.bytes.data(),s.bytes.size());
    return b;
}
static std::wstring units(const uint8_t *p,unsigned most) {std::wstring s;for(unsigned i=0;i<most;++i) {uint16_t c=0;memcpy(&c,p+i*2,2);if(!c)break;s+=static_cast<wchar_t>(c);}return s;}
static sedit::GuestHost host(const sedit::World &w) {
    sedit::GuestHost h=sedit::guest_host(w);h.colors=people::traits_on;h.every_form=all_forms(w);h.trait_tags=sedit::tags_of(edit::current.ops,sedit::NumberTrait);h.tactic_tags=sedit::tags_of(edit::current.ops,sedit::NumberTactic);
    h.tactic_was=[w](unsigned id) {const auto b=tactic_first(w,id);return b.empty()?std::wstring():units(b.data()+sedit::off::TacticName,sedit::off::TacticNameChars+1);};
    h.tactic_value=[w](unsigned id,unsigned f) {auto b=tactic_first(w,id);return b.empty()?0u:sedit::read_tactic_field(b.data(),f);};
    h.policy_was=[w](unsigned id) {const auto b=policy_first(w,id);return b.empty()?std::wstring():units(b.data()+sedit::PolicyName,sedit::PolicyNameChars);};
    h.policy_value=[w](unsigned id,unsigned f) {auto b=policy_first(w,id);return b.empty()?0u:sedit::policy_field(b.data(),f);};
    if(origin::ready) {
        h.trait_was=[](unsigned id) {const uint8_t *t=origin::part(origin::traits,id);return t?units(t+sedit::off::TraitName,sedit::off::TraitNameChars+1):std::wstring();};
        h.trait_value=[](unsigned id,unsigned f) {uint8_t *t=origin::part(origin::traits,id);return t?static_cast<uint32_t>(sedit::read_trait_field(t,f)):0u;};
    }
    return h;
}
static std::vector<const sedit::Guest *> those() {std::vector<const sedit::Guest *> v;for(const sedit::Guest &g:source.people)if(chosen.count(g.number))v.push_back(&g);return v;}
static const sedit::GuestPlan &plan(const sedit::World &w) {   // of the chosen ones; made again when they or the edits change
    static sedit::GuestPlan p;static std::wstring key;
    const std::wstring now=std::to_wstring(serial)+L"|"+std::to_wstring(edit::dirty)+L"|"+std::to_wstring(edit::undo.size())+L"|"+std::to_wstring(edit::current.ops.size())+L"|"+std::to_wstring(m.mk_city);
    if(now!=key) {p=sedit::guest_plan(those(),source.ops,make_city(w),host(w));key=now;}
    return p;
}
static unsigned room(const sedit::World &w) {unsigned n=0;for(unsigned k=sedit::last_new_person();k>=sedit::FirstNewPerson;--k)n+=sedit::new_person_slot(w,k) && !sedit::new_person_in_use(w,k);return n;}
static std::wstring some(const std::vector<std::wstring> &names) {std::wstring s;for(size_t i=0;i<names.size() && i<2;++i)s+=(i?L", 「":L"「")+names[i]+L"」";return names.size()>2?s+L" 외 "+std::to_wstring(names.size()-2)+L"개":s;}
static std::wstring no_room(const sedit::GuestPlan &p,const wchar_t *between) {   // what found no free number
    std::wstring s;const auto add=[&](const wchar_t *what,const std::vector<std::wstring> &v) {if(!v.empty())s+=(s.empty()?L"":between)+std::wstring(what)+some(v);};
    add(L"개성 ",p.no_trait);add(L"전법 ",p.no_tactic);add(L"정책 ",p.no_policy);return s;
}
static bool no_picture(const sedit::Guest &g) {const uint32_t f=g.get(sedit::FieldFace);return sedit::own_face_number(f) && (g.picture?!share::arts.count(g.picture):!share::theirs(f));}
static unsigned face_id(const sedit::Guest &g) {return g.picture?ArtShelf+share::board_place(g.picture):g.get(sedit::FieldFace);}
static std::wstring count_words(const Found &f) {return std::to_wstring(f.all)+L"명"+(f.made && f.made<f.all?L" · 새 무장 "+std::to_wstring(f.made):std::wstring())+(f.pictured?L" · 다른 그림 "+std::to_wstring(f.pictured):std::wstring());}
static bool in_view(const sedit::Guest &g) {return view==0 || (view==1?g.pictured:g.made);}
static std::vector<Row> shown() {   // what the view and the search leave
    std::vector<Row> rows;unsigned order=0;
    for(const sedit::Guest &g:source.people)if(in_view(g)) {Row r;r.text=g.called();r.key=r.text+L" "+g.name[2];r.value=static_cast<int>(g.number);r.number=g.number;r.order=order++;rows.push_back(r);}
    filter_rows(LGuests,rows);return rows;
}
// ---- the two pages
static void from_page(double low) {
    using namespace gfx;
    fit_text(24,104,324,32,L"다른 시나리오의 무장 데려오기",FHead,tone::Title,DT_LEFT);button(grid_x(4,3),104,grid_w(4),32,L"그만두기",HAct,ActCopyClose,true,false,SPlain,FSmall);
    para(24,142,432,62,L"새로 만들거나 고친 무장을 얼굴·능력·개성·전법 그대로 데려옵니다. 어느 시나리오의 무장인지 고르세요. 그 시나리오는 바뀌지 않습니다.",FSmall,tone::Text);
    look_on();std::vector<Row> rows;
    for(size_t i=0;i<found.size();++i) {const Found &f=found[i];Row r;r.text=(f.preset?L"프리셋 · ":L"")+f.name;r.right=f.all?count_words(f):std::wstring(L"읽지 못함");r.dim=!f.all;r.value=static_cast<int>(i);r.order=static_cast<unsigned>(i);rows.push_back(r);}
    search_box(LGuestFrom,24,206,432);filter_rows(LGuestFrom,rows);
    const bool busy=looked<files.size();list_box(LGuestFrom,24,242,432,low-34-242,rows,busy?L"시나리오를 살펴보고 있습니다.":query_of(LGuestFrom).empty()?L"새로 만들거나 고친 무장이 있는 시나리오가 없습니다.":L"맞는 시나리오가 없습니다.");
    fit_text(24,low-28,432,24,busy?L"시나리오를 살펴보는 중 "+std::to_wstring(looked)+L" / "+std::to_wstring(files.size()):nobody?L"만들거나 고친 무장이 없는 시나리오 "+std::to_wstring(nobody)+L"개는 뺐습니다.":std::wstring(),FTiny,tone::Muted,DT_LEFT);
}
static unsigned not_shown,strip_of;   // for the checks: chips the strip had no room for, and whose strip it is
static double chips(double y,const std::vector<std::pair<std::wstring,uint32_t>> &words,bool trait,double low) {   // names in a row, as many as fit, and how many more there are; returns the next line
    using namespace gfx;double x=116;
    for(size_t i=0;i<words.size();++i) {
        const bool last_line=y+45>low;const double wide=std::min(160.0,text_width(words[i].first,FTiny)/s+16),after=i+1<words.size() && last_line?34:0;
        if(x+wide+after>452) {if(last_line) {text(x+2,y,32,21,L"+"+std::to_wstring(words.size()-i),FTiny,tone::Text);not_shown+=static_cast<unsigned>(words.size()-i);return y+24;}x=116;y+=24;}
        fill(x,y,wide,21,trait?tone::Trait:tone::Tactic);if(words[i].second)fill(x,y,4,21,words[i].second);frame(x,y,wide,21,trait?tone::TraitEdge:tone::TacticEdge);
        text(x+8,y,wide-12,21,words[i].first,FTiny,trait?tone::TraitInk:tone::TacticInk);x+=wide+4;
    }
    return words.empty()?y:y+24;
}
static void one_box(const sedit::World &w,const sedit::Guest *g,double y,double high) {   // who is under the mouse, or was pressed last
    using namespace gfx;strip_of=g?g->number:0;fill(24,y,432,high,tone::Field);frame(24,y,432,high,tone::GoldDim);
    if(!g) {para(38,y+10,404,high-20,L"무장을 누르면 고릅니다. 한 번 더 누르면 뺍니다. 마우스를 올리면 여기에 능력과 개성이 나옵니다.",FSmall,tone::Muted);return;}
    draw_picture(face_id(*g),g->called(),30,y+6,80,tone::GoldDim);
    static const wchar_t *const words[5]={L"통",L"무",L"지",L"정",L"매"};const double name=std::min(150.0,text_width(g->called(),FBody)/s+4);text(116,y+4,name,24,g->called(),FBody,tone::Title);
    double x=std::max(116+name+8,250.0);for(unsigned k=0;k<5;++k) {const unsigned v=g->get(sedit::FieldStat+k,50);text(x,y+4,14,24,words[k],FTiny,tone::Muted);text(x+14,y+4,26,24,std::to_wstring(v),FSmall,stat_tone(v));x+=40;}
    const sedit::GuestHost h=host(w);std::vector<std::pair<std::wstring,uint32_t>> traits,tactics;
    for(unsigned k=0;k<sedit::TraitSlots;++k)if(const uint32_t t=g->get(sedit::FieldTrait+k)) {
        const std::wstring n=sedit::guest_plan_part::trait_word(source.ops,t,h);const sedit::Op *c=sedit::guest_plan_part::last(source.ops,sedit::OpKind::TraitDef,t,sedit::TraitFieldColor);
        if(!n.empty())traits.push_back({n,trait_ink(c?c->c:sedit::new_trait_number(t)?1u:h.trait_value(t,sedit::TraitFieldColor))});
    }
    const auto rank=[](uint32_t ink) {return ink==trait_ink(3)?0:ink==trait_ink(1)?1:ink==trait_ink(2)?2:3;};std::stable_sort(traits.begin(),traits.end(),[&](const auto &a,const auto &b) {return rank(a.second)<rank(b.second);});
    for(unsigned k=0;k<sedit::TacticSlots;++k)if(const uint32_t t=g->get(sedit::FieldTactic+k)) {const std::wstring n=sedit::guest_plan_part::tactic_word(source.ops,t,h);if(!n.empty())tactics.push_back({n,0u});}
    double at=chips(y+32,traits,true,y+high-28);if(tactics.empty() && traits.empty())text(116,y+32,330,22,L"개성과 전법이 없습니다.",FTiny,tone::Muted);
    chips(at+1,tactics,false,y+high-4);
}
static void people_page(const sedit::World &w,double low) {
    using namespace gfx;const sedit::Tags here=sedit::tags_of(edit::current.ops,sedit::NumberPerson);const unsigned places=room(w);
    fit_text(24,104,grid_x(4,2)-32,32,L"「"+source.from.name+L"」의 무장",FHead,tone::Title,DT_LEFT);button(grid_x(4,2),104,grid_w(4),32,L"◀ 시나리오",HAct,ActGuestFrom,true,false,SPlain,FSmall);button(grid_x(4,3),104,grid_w(4),32,L"그만두기",HAct,ActCopyClose,true,false,SPlain,FSmall);
    if(m.card_pick==PickMakeCity) {city_choice(w,144,low);return;}
    para(24,139,432,43,source.from.note.empty()?L"데려올 무장을 누르세요. 새 무장이 되어 재야로 들어옵니다. 이 시나리오에 있던 무장은 바뀌지 않습니다.":source.from.note,FSmall,tone::Text);
    unsigned n[3]={};for(const sedit::Guest &g:source.people) {++n[0];n[1]+=g.pictured;n[2]+=g.made;}
    static const wchar_t *const views[3]={L"모두",L"그림이 다른 무장",L"새 무장"};const Why none(L"이 시나리오에는 그런 무장이 없습니다.");for(unsigned k=0;k<3;++k)grid_button(3,k,184,std::wstring(views[k])+L" "+std::to_wstring(n[k]),ActGuestView0+k,n[k]!=0,view==k,SPlain,HAct,30);
    search_box(LGuests,24,220,432);const std::vector<Row> rows=shown();std::map<unsigned,const sedit::Guest *> by;for(const sedit::Guest &g:source.people)by[g.number]=&g;
    const double foot=low-42-26-26-38-8,box=112,grid=256,high=foot-box-8-grid;const int Down=std::max(1,static_cast<int>((high-4)/Tall)),lines=(static_cast<int>(rows.size())+Across-1)/Across;
    int &top=scroll[LGuests];top=std::max(0,std::min(top,lines-Down));fill(24,grid,432,high,tone::Field);frame(24,grid,432,high,tone::GoldDim);hot(24,grid,432,high,HList,LGuests);
    if(rows.empty())para(38,grid+14,404,60,L"맞는 무장이 없습니다.",FSmall,tone::Muted);
    const sedit::Guest *under=nullptr;
    for(int i=0;i<Across*Down;++i) {
        const size_t at=static_cast<size_t>(top*Across+i);if(at>=rows.size())break;
        const sedit::Guest &g=*by[rows[at].number];const double x=28+(i%Across)*Cell,y=grid+4+(i/Across)*Tall;const bool in=chosen.count(g.number)!=0,came=sedit::guest_here(here,g)!=0,hv=hovering(HGuest,g.number);if(hv)under=&g;
        draw_picture(face_id(g),g.called(),x+1,y,Cell-3,in?tone::On:hv?tone::Gold:tone::GoldDim);
        if(in) {fill(x+1,y,24,24,tone::On);text(x+1,y,24,24,L"✓",FBody,tone::OnInk,DT_CENTER);}
        if(came) {fill(x+2,y+Cell-26,Cell-5,22,tone::Made);text(x+2,y+Cell-26,Cell-5,22,L"이미 있음",FTiny,tone::MadeInk,DT_CENTER);}
        else if(no_picture(g)) {fill(x+2,y+Cell-26,Cell-5,22,tone::Row);text(x+2,y+Cell-26,Cell-5,22,L"그림 없음",FTiny,tone::Danger,DT_CENTER);}
        fit_text(x,y+Cell-2,Cell-2,24,g.called(),FTiny,in?tone::AccentHi:came?tone::Muted:tone::Text,DT_CENTER);hot(x,y,Cell-1,Tall-2,HGuest,g.number);
    }
    if(lines>Down)scroll_bar(LGuests,445,grid+4,high-8,top,lines,Down);
    double y=grid+high+8;{const auto l=by.find(last_one);one_box(w,under?under:l==by.end()?nullptr:l->second,y,box);}y=foot+4;
    unsigned open=0;for(const Row &r:rows)open+=!chosen.count(r.number) && !sedit::guest_here(here,*by[r.number]);
    {const Why why(L"보이는 무장은 모두 골랐거나 이미 있습니다.");grid_button(3,0,y,L"모두 고르기",ActGuestAll,open!=0,false,SPlain,HAct,32);}{const Why why(L"고른 무장이 없습니다.");grid_button(3,1,y,L"모두 빼기",ActGuestNone,!chosen.empty(),false,SPlain,HAct,32);}
    grid_button(3,2,y,L"성: "+base_name(w,make_city(w))+L" ▼",ActMakeCity,true,false,SPlain,HAct,32);y+=36;
    const unsigned many=static_cast<unsigned>(chosen.size());const sedit::GuestPlan *p=many?&plan(w):nullptr;
    fit_text(24,y,432,24,L"고름 "+std::to_wstring(many)+L"명 · 새 무장 빈자리 "+std::to_wstring(places)+L"명"+(p && (p->traits || p->tactics || p->policies)?L" · 함께 오는 개성 "+std::to_wstring(p->traits)+L"개, 전법 "+std::to_wstring(p->tactics)+L"개"+(p->policies?L", 정책 "+std::to_wstring(p->policies)+L"개":std::wstring()):std::wstring()),FSmall,many>places?tone::Danger:tone::AccentHi,DT_LEFT);y+=26;
    std::wstring says=L"이름이 같은 개성·전법·정책은 이 시나리오의 것을 씁니다.";bool bad=false;
    if(p)if(const std::wstring without=no_room(*p,L" · ");!without.empty()) {bad=true;says=L"빈자리가 없어 못 가져오는 "+without;}
    fit_text(24,y,432,24,says,FTiny,bad?tone::Danger:tone::Muted,DT_LEFT);
    {const Why why(!people::officers_on?L"게임의 무장 함수에 연결하지 못해 새 무장을 만들 수 없습니다.":many>places?L"새 무장은 150명까지입니다. 고른 무장을 줄이세요.":L"데려올 무장을 먼저 고르세요.");
     button(24,low-42,432,40,many?L"고른 "+std::to_wstring(many)+L"명 데려오기":std::wstring(L"데려오기"),HAct,ActGuestGo,many && many<=places && people::officers_on,false,SPrimary);}
}
static void page(const sedit::World &w) {const double low=screen_height()-16;if(picked())people_page(w,low);else from_page(low);}
// ---- presses
static void press_one(unsigned n) {
    for(const sedit::Guest &g:source.people)if(g.number==n) {
        last_one=n;if(const unsigned at=sedit::guest_here(sedit::tags_of(edit::current.ops,sedit::NumberPerson),g)) {session::say(L"「"+g.called()+L"」은(는) 이미 데려왔습니다. 이 시나리오의 #"+std::to_wstring(at)+L" 무장입니다.");return;}
        if(!chosen.erase(n))chosen.insert(n);++serial;return;
    }
}
static void all_of_them() {   // what the view and the search show, as many as there is room for
    const sedit::World w=game_world();const sedit::Tags here=sedit::tags_of(edit::current.ops,sedit::NumberPerson);const unsigned places=room(w);unsigned left=0;
    for(const Row &r:shown())for(const sedit::Guest &g:source.people)if(g.number==r.number && !chosen.count(g.number) && !sedit::guest_here(here,g)) {if(chosen.size()>=places)++left;else chosen.insert(g.number);}
    ++serial;if(left)session::say(L"새 무장 빈자리가 "+std::to_wstring(places)+L"명이라 "+std::to_wstring(left)+L"명은 고르지 않았습니다.");
}
static void go() {
    const sedit::World w=game_world();const auto who=those();if(who.empty() || !people::officers_on)return;
    if(who.size()>room(w)) {session::say(L"새 무장은 150명까지입니다. 고른 무장을 줄이세요.");return;}
    if(m.text_field)end_text(true);
    sedit::GuestPlan p=sedit::guest_plan(who,source.ops,make_city(w),host(w));for(sedit::Op &o:p.ops)if(o.kind==sedit::OpKind::PersonNew)o.c=make_city(w);
    unsigned without=0;for(const sedit::Guest *g:who)without+=no_picture(*g);
    share::seat(p.ops);unsigned refused=0;std::vector<sedit::Op> out;const unsigned done=live_bundle(p.ops,refused,&out);
    unsigned came=0;std::vector<unsigned> now;{const sedit::World x=game_world();for(const auto &c:p.came)if(sedit::person_num(x,c.second)) {++came;now.push_back(c.second);}}
    editor_log("scenario_editor_guests",came|(static_cast<unsigned>(who.size())<<16),p.traits|(p.tactics<<8)|(std::min(refused,65535u)<<16));
    if(!done || !came) {if(done)undo_last();session::say(L"무장을 데려오지 못했습니다. 바뀐 것은 없습니다.");return;}
    made_now.insert(made_now.end(),now.begin(),now.end());
    std::wstring t=L"「"+source.from.name+L"」의 무장 "+std::to_wstring(came)+L"명이 「"+base_name(w,make_city(w))+L"」에 재야로 들어왔습니다.";
    if(const std::wstring none=no_room(p,L", ");!none.empty())t+=L" 빈자리가 없어 뺀 것: "+none+L".";
    if(!p.ships.empty())t+=L" 개성 "+some(p.ships)+L"의 전용 배는 오지 않았습니다.";
    if(without)t+=L" "+std::to_wstring(without)+L"명은 그림 파일이 없어 기본 얼굴로 나옵니다.";
    const std::wstring name=source.from.name;forget();m.copy_pick=CopyNone;m.card_pick=PickNone;m.made=0;++people_epoch;close_person();m.people_all=true;m.see=6;m.see_force=-1;m.put_mode=false;search[LPeople].clear();scroll[LPeople]=0;
    if(!out.empty()) {report=Report{};report.name=name;report.in=p.ops;for(const sedit::Op &o:out)report.out.push_back(sedit::Drop{o,sedit::DropRefused});set_tab(TabPreset);m.p_report=m.p_report_out=true;scroll[LReport]=0;t+=L" "+std::to_wstring(out.size())+L"건은 뺐습니다. 까닭은 왼쪽 목록에 있습니다.";}
    session::say(t);
}
static bool act(unsigned code) {
    switch(code) {
    case ActGuests:start();return true;
    case ActGuestFrom:close();return true;
    case ActGuestAll:all_of_them();return true;
    case ActGuestNone:chosen.clear();++serial;return true;
    case ActGuestGo:go();return true;
    default:break;
    }
    if(code>=ActGuestView0 && code<=ActGuestViewLast) {view=code-ActGuestView0;scroll[LGuests]=0;return true;}
    return false;
}
}
static void guest_page(const sedit::World &w) {guests::page(w);}
static bool guest_close() {return guests::close();}
static bool guest_act(unsigned code) {return guests::act(code);}
static bool guest_row(int value) {guests::open(static_cast<unsigned>(value));return true;}
static void guest_press(unsigned n) {guests::press_one(n);}
static bool guest_city() {return guests::picked();}
