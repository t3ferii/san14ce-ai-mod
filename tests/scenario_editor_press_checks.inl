// baseid-125 (user 2026-12-19 「각각의 기능들이 어떻게 연결되는지 이런것들말이야」): every spot that can be pressed, on every page, is pressed once with the city of the
// 무장 page, the area of the 영역 page, the right-click menu and the 지역 list all on different things. Included by scenario_editor_panel_harness.cpp in namespace screen.
//   1. a number (−, +, typed, beside a name) changes only the thing it is drawn for; every other press is written down with what it changed
//   2. the press shows: the picture or the line at the bottom changes
//   3. 되돌리기 gives every byte and the list of edits back
//   4. the saved text, read again and played on the map as it was, makes the same world
// Checked on the made-up world of the harness, not in the game. The table of what was pressed goes to presses.tsv (docs/SCENARIO_EDITOR_WIRING.md).
namespace presses {
static double spent[8];struct Clock {unsigned k;LARGE_INTEGER a;Clock(unsigned n):k(n) {QueryPerformanceCounter(&a);} ~Clock() {LARGE_INTEGER b,f;QueryPerformanceCounter(&b);QueryPerformanceFrequency(&f);spent[k]+=static_cast<double>(b.QuadPart-a.QuadPart)*1000/f.QuadPart;}};   // where the time goes (ms)
struct Part {char kind;unsigned id;uint8_t *o;unsigned from,to;};
static std::vector<Part> parts;static std::vector<std::vector<uint8_t>> raw;static std::vector<uint8_t> raw_root;
static void find_parts() {
    using namespace sedit;const World w{fake.root.data(),nullptr};parts.clear();
    const auto add=[&](char k,unsigned id,uint8_t *o,unsigned from,unsigned to){if(o)parts.push_back({k,id,o,from,to});};
    for(unsigned a=1;a<=MaxArea;++a)add('A',a,area_slot(w,a),0x10,0x7A);
    for(unsigned b=1;b<=MaxBase;++b) {add('B',b,base_slot(w,b),0x10,0x100);add('b',b,building_slot(w,b),8,0x20);}
    for(unsigned n=1;n<=MaxPerson;++n)add('P',n,person_slot(w,n),0x10,0x1F0);
    for(unsigned c=1;c<=MaxCorps;++c)add('C',c,corps_raw(w,c),0x10,0x2B);
    for(unsigned f=1;f<=MaxForce;++f)add('F',f,entry(w,off::ForceTable,f),0x10,0x100);
    for(unsigned t=1;t<=MaxTrait;++t)add('T',t,entry(w,off::TraitTable,t),0x10,0x100);
    for(unsigned t=1;t<=120;++t)add('K',t,entry(w,off::TacticTable,t),0x10,0x100);
    for(unsigned t=1;t<=MaxTreasure;++t)add('R',t,entry(w,off::TreasureTable,t),0x10,0x80);
    for(unsigned k=1;k<=MaxFormation;++k)add('M',k,entry(w,off::FormationTable,k),0x10,0x100);
    for(unsigned g=1;g<=MaxGeo;++g)add('G',g,entry(w,GeoTable,g),0x10,0x9A);
    for(unsigned s=1;s<=MaxState;++s)add('S',s,entry(w,StateTable,s),0x10,0x40);
    for(unsigned k=1;k<=MaxPost;++k)add('O',k,entry(w,PostTable,k),0x10,0x60);
    for(unsigned h=0;h<HexCount;++h)add('H',h,hex_at(w,h),0x10,0x40);
}
// The tables outside the world: 규모별 상한, 교역·수리, 색, 관직·명품 traits.
static std::vector<uint32_t> tables() {
    std::vector<uint32_t> v;
    for(unsigned c=0;c<=sedit::CapClasses;++c)for(unsigned f=0;f<sedit::CapFields;++f)v.push_back(limits::read(c,f));
    for(unsigned i=0;i<sedit::PerkCells;++i)v.push_back(perks::read(i));
    for(unsigned i=0;i<sedit::ColorSlots;++i)v.push_back(palette::read(i));
    for(unsigned i=1;i<=sedit::MaxPost;++i)v.push_back(posts::read(i));
    for(unsigned i=1;i<=sedit::MaxTreasure;++i)v.push_back(posts::read_item(i));
    return v;
}
struct Shot {std::vector<uint8_t> bytes;std::vector<uint32_t> tables;};
static Shot take() {const Clock t(2);Shot s;size_t n=0;for(const Part &p:parts)n+=p.to-p.from;s.bytes.resize(n);n=0;for(const Part &p:parts) {memcpy(&s.bytes[n],p.o+p.from,p.to-p.from);n+=p.to-p.from;}s.tables=presses::tables();return s;}
struct Change {char kind;unsigned id,at,was,now;};
static std::vector<Change> changes_of(const Shot &a,const Shot &b) {
    std::vector<Change> out;size_t n=0;
    for(const Part &p:parts) {const unsigned len=p.to-p.from;
        if(memcmp(&a.bytes[n],&b.bytes[n],len)) {unsigned i=0;while(a.bytes[n+i]==b.bytes[n+i])++i;out.push_back({p.kind,p.id,p.from+i,a.bytes[n+i],b.bytes[n+i]});}
        n+=len;}
    for(size_t i=0;i<a.tables.size();++i)if(a.tables[i]!=b.tables[i])out.push_back({'x',static_cast<unsigned>(i),0,a.tables[i],b.tables[i]});
    return out;
}
struct SessionKept {std::wstring file,title,name,base_intro,intro;bool named,introed;unsigned year;int fact;int faces[sedit::HeaderFaces];};
static SessionKept keep_session() {SessionKept k{session::file,session::title,session::edit_name,session::base_intro,session::edit_intro,session::name_edited,session::intro_edited,session::year,session::fact,{}};
    for(unsigned i=0;i<sedit::HeaderFaces;++i)k.faces[i]=session::faces[i];return k;}
static void put_session(const SessionKept &k) {session::file=k.file;session::title=k.title;session::edit_name=k.name;session::base_intro=k.base_intro;session::edit_intro=k.intro;session::name_edited=k.named;session::intro_edited=k.introed;session::year=k.year;session::fact=k.fact;
    for(unsigned i=0;i<sedit::HeaderFaces;++i)session::faces[i]=k.faces[i];}
static bool same_session(const SessionKept &a,const SessionKept &b) {return a.file==b.file && a.title==b.title && a.name==b.name && a.intro==b.intro && a.named==b.named && a.introed==b.introed && a.year==b.year && a.fact==b.fact && !memcmp(a.faces,b.faces,sizeof(a.faces));}
static SessionKept session0;static Shot world0;static ULONGLONG clock0;
static void remember() {
    raw.clear();raw_root=fake.root;for(size_t i=0;i<fake.objects.size();++i)raw.emplace_back(fake.objects[i].get(),fake.objects[i].get()+fake.sizes[i]);
    find_parts();session0=keep_session();world0=take();
}
static void put_back() {   // the map as it was, no edits
    const Clock t(0);
    fixdefs::restore();fake.root=raw_root;for(size_t i=0;i<raw.size();++i)memcpy(fake.objects[i].get(),raw[i].data(),raw[i].size());
    edit::reset_current(1);marks::reset_world();put_session(session0);
}
static uint64_t picture() {
    const Clock t(1);
    uint64_t h=1469598103934665603ull;const auto mix=[&](const void *p,size_t n){const uint64_t *q=static_cast<const uint64_t *>(p);for(size_t i=0;i<n/8;++i)h=(h^q[i])*1099511628211ull;h^=h>>29;};
    mix(pixels.data(),pixels.size()*4);for(const Surface &f:surfaces)if(f.rev)mix(f.px.data(),f.px.size()*4);
    if(menu_rev)mix(menu_pixels.data(),menu_pixels.size()*4);
    for(wchar_t c:session::message)h=(h^c)*1099511628211ull;
    return h^(static_cast<uint64_t>(m.tool)<<40)^(static_cast<uint64_t>(m.chip_edit)<<8)^m.chip_sel.size()^(panel_right?1ull<<60:0)^(m.chips_on?1ull<<61:0);
}
struct Spot {unsigned id,arg,about;int where;POINT at;};   // where: 0 panel, 1 menu, 2+ surface, -1 beside a name
static void collect(std::vector<Spot> &out) {
    const auto mid=[](const HotRect &r,int x,int y,bool row){return POINT{x+(row?r.x0+(r.x1-r.x0)/8:(r.x0+r.x1)/2),y+(r.y0+r.y1)/2};};
    if(menu_rev)for(const HotRect &r:menu_hots)out.push_back({r.id,r.arg,r.about,1,mid(r,menu_x,menu_y,false)});
    for(unsigned k=0;k<SurfCount;++k)if(surfaces[k].rev)for(const HotRect &r:surfaces[k].hots)out.push_back({r.id,r.arg,r.about,static_cast<int>(2+k),mid(r,surfaces[k].x,surfaces[k].y,false)});
    if(have_raster)for(const HotRect &r:hots)out.push_back({r.id,r.arg,r.about,0,mid(r,pix_x,pix_y,r.id==HRow)});
    for(const map_draw::ChipRect &r:map_draw::chip_rects)for(int i=0;i<r.rows;++i) {
        out.push_back({HChip,r.base<<8|r.field[i],0,-1,{r.x+r.first/2,r.y+(2*i+1)*r.h/(2*r.rows)}});
        if(r.w>r.first)out.push_back({HChip,r.base<<8|r.field[4+i],0,-1,{r.x+(r.first+r.w)/2,r.y+(2*i+1)*r.h/(2*r.rows)}});
    }
}
struct Page {const char *name;void (*set)();int more=0;};   // more: 1 the numbers beside the names too, 2 drawn twice (the table lays its rows out first)
static unsigned shard,shards=1;static std::string only;   // only = a part of a page name (h.exe <fonts> <png> press <share> <shares> <name>)
static bool wanted(const std::string &name) {return only.empty() || name.find(only)!=std::string::npos;}

static Spot last_spot;static bool old_page;static const State *old_state;static const Page *now_page;
static void draw(ULONGLONG now,int frames=1) {const Clock t(3);for(int i=0;i<frames;++i) {++rev;edit_frame(now+static_cast<ULONGLONG>(i));}}
static void start(bool touched,const Spot *s=nullptr) {
    AcquireSRWLockExclusive(&lock);events.clear();ReleaseSRWLockExclusive(&lock);
    if(touched)put_back();
    InterlockedExchange(&text_focus,0);harness_key=0;panel_right=false;m=Model();for(unsigned i=0;i<ListCount;++i) {scroll[i]=0;reveal[i]=NoReveal;search[i].clear();}
    ++people_epoch;table_order.clear();table_rows_key=0;++table_serial;map_down=want_exit=false;last_hex=sedit::HexCount;session::message.clear();session::blocked=false;
    // four different things: the city of 무장, the area of 영역, the 지역 of the city and the pressed place of the menu
    m.tab=TabBase;m.base_mode=1;m.base_detail=3;m.area=12;m.base_area=0;m.menu_area=19;m.back_tab=TabBase;
    now_page->set();over_map(sedit::HexCount-1);harness_hex=sedit::HexCount;
    if(s) {InterlockedExchange(&over_panel,s->where<0?0:1);InterlockedExchange(&over_menu,s->where==1?1:0);InterlockedExchange(&over_surface,s->where>=2?s->where-2:-1);InterlockedExchange64(&hover_key,static_cast<LONG64>(static_cast<uint64_t>(s->id)<<32|s->arg));}   // the cursor is on it already
    draw(clock0+=100000,now_page->more?2:1);
    if(now_page->more==1)for(int i=0;i<4;++i) {present();draw(clock0+=500);}else map_draw::chip_rects.clear();   // the numbers come after Present asked for them
    if(now_page->more==1)present();
}
static unsigned class_of(const Spot &s) {   // spots of one class do the same to different things
    switch(s.id) {
    case HRow:case HCycle:case HList:case HScroll:case HBar:return s.arg>>16?s.arg&0xFFFF0000u:s.arg;
    case HChip:return s.arg&0xFFu;case HNumCell:case HCell:return s.arg&0xFFu;case HFace:case HTItem:case HIssue:case HHome:case HLocked:return 0;
    default:return s.arg;}
}
static std::string pad(const std::wstring &t) {char b[600]={};WideCharToMultiByte(CP_UTF8,0,t.c_str(),-1,b,599,nullptr,nullptr);std::string s=b;for(char &c:s)if(c=='\t' || c=='\n' || c=='\r')c=' ';return s;}
static unsigned pressed,numbers,undone,replayed,wrong;static FILE *sheet;
static void bad(const Spot &s,const char *what,const std::string &more={}) {
    if(++wrong<=400)printf("MISS press %s%s id=%u arg=0x%X about=%u:%u where=%d %s %s | %s\n",old_page?"old/":"",now_page->name,s.id,s.arg,s.about>>24,s.about&0xFFFFFFu,s.where,what,more.c_str(),pad(session::message).c_str());
    ++misses;++total_misses;
}
static std::string show(const std::vector<Change> &v,size_t most=6) {std::string t;for(size_t i=0;i<v.size() && i<most;++i) {char b[64];snprintf(b,64,"%s%c%u+%X:%X>%X",i?" ":"",v[i].kind,v[i].id,v[i].at,v[i].was,v[i].now);t+=b;}if(v.size()>most)t+=" …"+std::to_string(v.size());return t;}
static bool allowed(const Spot &s,unsigned about,const Change &c) {
    const sedit::World w=game_world();const unsigned id=about&0xFFFFFFu;
    switch(about>>24) {
    case AbBase:return ((c.kind=='B' || c.kind=='b') && c.id==id) || (c.kind=='A' && c.id==base_area_of(w,id));
    case AbArea:return (c.kind=='A' && c.id==id) || (s.id==HName && s.arg>>8==TfPlace && c.kind=='B' && c.id==area_place_base(w,id));   // a name stands in both
    case AbPerson:return c.kind=='P' && c.id==id;
    case AbForce:return (c.kind=='F' && c.id==id) || (c.kind=='x' && s.id==HName && s.arg>>8==TfColor) || (c.kind=='C' && sedit::corps_force(w,c.id)==id);
    case AbTrait:return c.kind=='T' && c.id==id;case AbTactic:return c.kind=='K' && c.id==id;case AbTreasure:return c.kind=='R' && c.id==id;
    case AbFormation:return c.kind=='M' && c.id==id;case AbGeo:return c.kind=='G' && c.id==id;case AbPost:return c.kind=='O' && c.id==id;
    case AbDiplo:return c.kind=='F' && (c.id==(id&255u) || c.id==id>>8);case AbState:return c.kind=='x';default:return false;}
}
static std::string one_line(std::string t) {for(char &c:t)if(c=='\n')c=';';return t.size()>40?t.substr(40,160):t;}
static std::string ops_text() {sedit::EditSet t=edit::current;return sedit::serialize(t);}
static void replay(const Spot &s,const std::string &text,const Shot &after) {   // what a new game does with the saved text (hook_new_game)
    sedit::EditSet set;unsigned skipped=0;if(!sedit::parse(text,set,&skipped) || skipped) {bad(s,"the saved text is read again",std::to_string(skipped));return;}
    put_back();const Clock t(4);const sedit::World w=game_world();const unsigned was_bad=wrong;
    area_ext::create(w,set,true);base_ext_hooks::begin(w,set,true);
    const size_t split=sedit::first_deferred(set);std::vector<sedit::Op> not_done;
    const sedit::Counts a=sedit::apply_structure(w,set,split,&not_done),mm=marks::apply_map_marked(w,set);
    base_ext_hooks::finish(w);
    const sedit::Counts d=fixdefs::apply(w,set);
    for(size_t i=split;i<set.ops.size();++i)if(!sedit::map_level(set.ops[i].kind) && !sedit::load_level(set.ops[i]) && !sedit::treasure_op(set.ops[i].kind) && !sedit::apply_structure_op(w,set.ops[i]))not_done.push_back(set.ops[i]);
    refresh_owners();
    if(a.refused || mm.refused || d.refused || !not_done.empty())bad(s,"the new game refuses an edit",std::to_string(a.refused)+"/"+std::to_string(mm.refused)+"/"+std::to_string(d.refused)+"/"+std::to_string(not_done.size())+" "+one_line(text));
    const std::vector<Change> c=changes_of(after,take());if(!c.empty())bad(s,"the new game makes another world",show(c));
    ++replayed;(void)was_bad;
}
static bool touched;
static std::vector<uint64_t> chosen_now;
static void one(const Spot &s) {
    last_spot=s;harness_chosen.clear();
    start(touched,&s);touched=false;
    std::vector<Spot> now_there;collect(now_there);if(!std::any_of(now_there.begin(),now_there.end(),[&](const Spot &x){return x.id==s.id && x.arg==s.arg && x.about==s.about && x.where==s.where;})) {if(!only.empty()) {std::string t;for(const Spot &x:now_there)if(x.id==s.id && x.where==s.where && t.size()<300) {char b[40];snprintf(b,40," %X/%X",x.arg,x.about);t+=b;}printf("  there:%s\n",t.c_str());}bad(s,"the page is not the same when it is drawn again");return;}
    RECT rc{0,0,W,H};const Hit h=hit_test(s.at,rc);if(h.id!=s.id || h.arg!=s.arg)return;   // under another spot; that one is pressed
    const uint64_t seen=picture();const Model before=m;const std::string ops=ops_text();const unsigned lost=targets_lost;const size_t steps=edit::undo.size();const Shot w0=take();
    const bool num=s.id==HMinus || s.id==HPlus || s.id==HName || s.id==HChip;
    const auto meta=[&](unsigned about,unsigned arg){const auto f=num_meta.find(num_key(about,arg));return f==num_meta.end()?NumMeta{0,0,-1}:f->second;};
    const unsigned field=s.id==HName?s.arg&0xFFFFFFu:s.arg;const NumMeta v0=meta(s.about,field);
    chosen_now=harness_chosen;const bool chosen=std::find(chosen_now.begin(),chosen_now.end(),static_cast<uint64_t>(s.id)<<32|s.arg)!=chosen_now.end();
    ++pressed;mouse(WM_LBUTTONDOWN,s.at);mouse(WM_LBUTTONUP,s.at);draw(clock0+100);
    unsigned about=s.about;std::string typed;
    if(m.text_field && m.text_field!=TfSearch) {   // the box opened: a new value is typed
        long long v=0;const unsigned box=m.text_field;
        if(box==TfNum) {
            if(m.chip_edit)about=about_of(AbBase,(m.chip_edit-1)>>8);else about=m.num_about?m.num_about:s.about;
            const NumMeta k=meta(m.num_about,m.num_arg);v=k.hi>=k.lo?(k.v<k.hi?k.v+1:k.v-1):7;
            if(m.t_cell)v=33;
            typed=std::to_string(v);while(!m.text.empty())m.text.pop_back();m.caret=0;
        } else {typed=box==TfColor?"":"1";if(box==TfColor) {m.text=L"200, 30, 40";m.caret=m.text.size();}else if(box==TfPlace) {m.text=L"시험";m.caret=2;}}
        for(char c:typed)push(EvChar,static_cast<unsigned>(static_cast<unsigned char>(c)));
        InterlockedExchange(&text_focus,0);push(EvNameCommit);draw(clock0+200);
        if(m.text_field)bad(s,"the box closes after Enter");
    }
    const Shot w1=take();const std::vector<Change> c=changes_of(w0,w1);const std::string after=ops_text();const SessionKept ses=keep_session();const bool ses_changed=!same_session(ses,session0);
    if(targets_lost!=lost)bad(s,"the spot does not say what it is about");
    if(s.id==HLocked) {
        if(!c.empty() || after!=ops)bad(s,"a locked spot changed something",show(c));
        if(session::message.empty())bad(s,"a locked spot says nothing");else if(session::message.find(L"지금은 누를 수 없는 단추")!=std::wstring::npos)bad(s,"a locked spot gives no reason");
        return;
    }
    if(c.empty() && after==ops && !ses_changed && picture()==seen && !chosen)bad(s,"nothing happens");
    if(num && !c.empty()) {++numbers;for(const Change &x:c)if(!allowed(s,about,x)) {bad(s,"another thing changed",show(c));break;}}
    if(num && v0.hi>=v0.lo && (s.id==HMinus || s.id==HPlus) && before.tab==m.tab) {
        const NumMeta v1=meta(s.about,field);const bool edge=s.id==HMinus?v0.v<=v0.lo:v0.v>=v0.hi;
        if(!edge && v1.hi>=v1.lo && v1.v==v0.v)bad(s,"the number stays as it was",std::to_string(v0.v));
    }
    if(sheet) {std::string what;std::map<std::string,unsigned> kinds;sedit::EditSet a0;sedit::parse(ops,a0);for(size_t i=0;i<edit::current.ops.size();++i)if(i>=a0.ops.size() || after!=ops)++kinds[sedit::op_word(edit::current.ops[i].kind)];
        for(const auto &k:kinds)what+=(what.empty()?"":",")+k.first+"x"+std::to_string(k.second);
        fprintf(sheet,"%s%s\t%d\t%u\t0x%X\t%u:%u\t%s\t%s\t%s\t%s\t%s\n",old_page?"old/":"",now_page->name,s.where,s.id,s.arg,s.about>>24,s.about&0xFFFFFFu,typed.c_str(),what.c_str(),show(c,3).c_str(),ses_changed?"session":"",pad(session::message).c_str());}
    if(after==ops && c.empty() && !ses_changed)return;
    touched=true;
    if(c.empty() && after==ops)return;
    {const Clock t(5);while(edit::undo.size()>steps)undo_last();}
    const std::vector<Change> left=changes_of(w0,take());if(!left.empty())bad(s,"되돌리기 leaves bytes",show(left));
    if(ops_text()!=ops)bad(s,"되돌리기 leaves edits",one_line(ops_text()));
    ++undone;if(after.find("basecreate ")==std::string::npos)replay(s,after,w1);   // a new gate needs the game's own maker: tests/scenario_editor_fixture.cpp plays those
}
static std::map<uint64_t,unsigned> done_bars;
static void page(const Page &p) {
    const ULONGLONG t0=GetTickCount64();const unsigned p0=pressed;now_page=&p;start(touched);touched=false;std::vector<Spot> all,use;collect(all);std::map<uint64_t,unsigned> n;
    for(const Spot &s:all) {
        if(s.id==HSave || s.id==HExit || s.id==HDelete || s.id==HScroll || s.id==HBar || s.id==HList || s.id==HKey || s.id==HHover)continue;   // the save, the end and the scrolling are pressed elsewhere
        const uint64_t key=static_cast<uint64_t>(s.where+1)<<56|static_cast<uint64_t>(s.id)<<48|static_cast<uint64_t>(s.about>>24)<<40|class_of(s);
        const bool shared=s.where>=2 && s.where!=static_cast<int>(2+SurfTable) && s.where!=static_cast<int>(2+SurfPad);
        unsigned &k=shared?done_bars[key]:n[key];if(k>=(s.id==HLocked?40u:s.id==HRow || s.id==HChip?3u:2u))continue;
        ++k;use.push_back(s);
    }
    if(p.more==1 && !std::any_of(use.begin(),use.end(),[](const Spot &s){return s.id==HChip;})) {printf("MISS press %s no numbers beside the names\n",p.name);++misses;++total_misses;}
    for(const Spot &s:use)one(s);
    const ULONGLONG t=GetTickCount64()-t0;if(t>3000)printf("  page %s: %u presses, %.1f s\n",p.name,pressed-p0,static_cast<double>(t)/1000);
}
static const Page pages[]={
    {"officers",[]{m.base_detail=0;},1},
    {"city",[]{}},{"city_numbers",[]{m.base_detail=5;},1},
    {"city_areas",[]{m.base_lower=1;}},
    {"gate",[]{m.base_detail=53;}},
    {"put",[]{m.put_pick=true;}},
    {"put_chosen",[]{m.put_pick=true;m.put_sel={33,44};}},
    {"owner",[]{m.owner_target=3;m.base_mode=0;act(ActOwnerPick,1000,about_of(AbBase,3));}},
    {"all",[]{m.people_all=true;}},
    {"person0",[]{m.person=21;}},{"person1",[]{m.person=21;m.page=1;}},{"person2",[]{m.person=21;m.page=2;}},{"person3",[]{m.person=21;m.page=3;}},{"person4",[]{m.person=21;m.page=4;}},
    {"person_dest",[]{m.person=21;m.page=3;m.dest=true;}},{"person_revive",[]{m.person=450;m.page=3;m.revive=true;}},{"person_home",[]{m.person=21;m.page=3;m.home_pick=true;}},
    {"person_hold",[]{m.person=21;m.page=3;m.hold=true;}},{"person_post",[]{m.person=21;m.page=3;m.post_pick=true;}},{"person_policy",[]{m.person=21;m.page=4;m.policy_pick=true;}},
    {"person_trait",[]{m.person=21;m.page=1;m.picker=1;}},{"person_tactic",[]{m.person=21;m.page=1;m.picker=2;}},{"person_relation",[]{m.person=21;m.page=2;m.rel_slot=0;}},
    {"ruler",[]{m.person=9;m.page=3;}},{"unborn",[]{m.person=450;m.page=3;}},
    {"area_none",[]{set_tab(TabArea);choose_area(0);}},{"area_town",[]{set_tab(TabArea);choose_area(19);m.menu_area=5;m.base_detail=3;}},{"area_city",[]{set_tab(TabArea);choose_area(5);m.menu_area=19;m.base_detail=3;}},
    {"area_gate",[]{set_tab(TabArea);choose_area(12);m.menu_area=19;m.base_detail=3;}},{"area_home",[]{set_tab(TabArea);choose_area(19);m.menu_area=5;m.area_base_pick=true;}},
    {"area_place",[]{set_tab(TabArea);choose_area(19);m.menu_area=5;m.place_page=true;}},{"area_siege",[]{set_tab(TabArea);choose_area(19);m.menu_area=5;m.siege_page=true;}},
    {"area_siege_list",[]{set_tab(TabArea);choose_area(19);m.menu_area=5;m.siege_page=m.siege_list=true;}},
    {"area_homes",[]{set_tab(TabArea);m.check_page=1;}},{"area_names",[]{set_tab(TabArea);m.check_page=2;}},
    {"ground",[]{set_tab(TabTerrain);}},{"ground_natural",[]{set_tab(TabTerrain);m.natural_mode=true;m.tool=ToolNatural;}},{"ground_height",[]{set_tab(TabTerrain);m.ground_height=true;m.tool=ToolHeight;}},
    {"table",[]{m.table=true;m.t_view=0;}},{"table_one",[]{m.table=true;m.t_view=0;m.t_on.assign(sedit::MaxPerson+1,0);m.t_on[21]=1;m.t_count=1;m.t_anchor=21;++m.t_sel_serial;m.person=21;}},
    {"table_many",[]{m.table=true;m.t_on.assign(sedit::MaxPerson+1,0);m.t_on[21]=m.t_on[33]=m.t_on[44]=1;m.t_count=3;m.t_anchor=21;++m.t_sel_serial;}},
    {"table_view1",[]{m.table=true;m.t_view=1;}},{"table_view2",[]{m.table=true;m.t_view=2;}},{"table_view3",[]{m.table=true;m.t_view=3;}},{"table_filters",[]{m.table=m.t_filters=true;}},
    {"table_base",[]{m.table=true;m.t_on.assign(sedit::MaxPerson+1,0);m.t_on[21]=1;m.t_count=1;m.t_anchor=21;m.t_field=PkBase;}},
    {"table_base_jail",[]{m.table=true;m.t_on.assign(sedit::MaxPerson+1,0);m.t_on[21]=1;m.t_count=1;m.t_anchor=21;m.t_field=PkBase;m.put_as=1;}},
    {"table_trait_in",[]{m.table=true;m.t_on.assign(sedit::MaxPerson+1,0);m.t_on[21]=m.t_on[33]=1;m.t_count=2;m.t_anchor=21;m.t_field=PkTraitIn;}},
    {"table_tactic_in",[]{m.table=true;m.t_on.assign(sedit::MaxPerson+1,0);m.t_on[21]=m.t_on[33]=1;m.t_count=2;m.t_anchor=21;m.t_field=PkTacticIn;}},
    {"table_traits",[]{m.table=true;m.t_kind=1;},2},{"table_trait",[]{m.table=true;m.t_kind=1;m.trait=5;},2},{"table_items",[]{m.table=true;m.t_kind=2;},2},{"table_item",[]{m.table=true;m.t_kind=2;m.treasure=4;},2},
    {"force",[]{set_tab(TabForce);}},{"force_one",[]{set_tab(TabForce);m.force_a=2;}},{"force_corps",[]{set_tab(TabForce);m.force_a=2;m.force_mode=2;}},{"force_corps_one",[]{set_tab(TabForce);m.force_a=2;m.force_mode=2;m.corps_sel=2;}},
    {"force_corps_new",[]{set_tab(TabForce);m.force_a=2;m.force_mode=2;m.corps_pick=1;}},{"force_join",[]{set_tab(TabForce);m.force_a=2;m.force_mode=1;}},{"force_new",[]{set_tab(TabForce);m.force_mode=3;}},{"force_color",[]{set_tab(TabForce);m.force_a=2;m.force_mode=4;m.diplo_other=3;}},
    {"posts",[]{set_tab(TabPost);}},{"post",[]{set_tab(TabPost);m.post_fx_post=5;}},{"post_trait",[]{set_tab(TabPost);m.post_fx_post=5;m.post_fx_trait=true;}},
    {"traits",[]{set_tab(TabTrait);}},{"trait",[]{set_tab(TabTrait);m.trait=5;}},{"trait_new",[]{set_tab(TabTrait);m.trait=sedit::FirstFreeTrait;}},{"trait_pick0",[]{set_tab(TabTrait);m.trait=5;m.trait_pick_field=0;}},{"trait_pick1",[]{set_tab(TabTrait);m.trait=5;m.trait_pick_field=4;}},
    {"tactics",[]{set_tab(TabTactic);}},{"tactic",[]{set_tab(TabTactic);m.tactic=3;}},{"tactic_pick",[]{set_tab(TabTactic);m.tactic=3;m.tactic_pick_field=0;}},
    {"treasures",[]{set_tab(TabTreasure);}},{"treasure",[]{set_tab(TabTreasure);m.treasure=4;}},{"treasure_give",[]{set_tab(TabTreasure);m.treasure=4;m.treasure_give=true;}},{"treasure_trait",[]{set_tab(TabTreasure);m.treasure=4;m.treasure_trait=true;}},
    {"formations",[]{set_tab(TabFormation);}},
    {"geos",[]{set_tab(TabGeo);}},{"geo",[]{set_tab(TabGeo);m.geo=4;}},{"geo_pick",[]{set_tab(TabGeo);m.geo=4;m.geo_pick=true;}},{"geo_city",[]{set_tab(TabGeo);m.geo=4;m.province_city=5;}},
    {"trade",[]{set_tab(TabTrade);}},{"caps",[]{set_tab(TabBase);m.base_mode=2;}},{"info",[]{set_tab(TabInfo);}},{"info_face",[]{set_tab(TabInfo);m.face_slot=1;}},
    {"changes",[]{live_tail(sedit::Op{sedit::OpKind::BaseFieldSet,5,sedit::BaseFieldGold,4321});live_city_province(5,9);live_person_field(21,1,77);edit::undo.clear();set_tab(TabChanges);}},
    {"presets",[]{set_tab(TabPreset);}},{"find",[]{set_tab(TabFind);search[LFind]=L"업";}},{"more",[]{m.more_on=true;}},
};
static unsigned menu_cell,menu_page_now;
static void open_menu() {open_map_menu(menu_cell,W/2,H/2);m.menu_page=menu_page_now;m.base_detail=3;}
static void run() {
    const ULONGLONG t0=GetTickCount64();sheet=nullptr;{wchar_t name[40];swprintf(name,40,L"presses%u.tsv",shard);_wfopen_s(&sheet,name,L"wb");}
    if(sheet)fprintf(sheet,"page\twhere\tid\targ\tabout\ttyped\tops\tbytes\tsession\tmessage\n");
    clock0=1000000000ull;while(!edit::undo.empty())undo_last();edit::reset_current(1);make_map();
    session::base_year=190;session::base_fact=1;
    origin::take(game_world());look(centre[12],46);remember();touched=false;done_bars.clear();
    unsigned turn=0;for(const Page &p:pages)if(turn++%shards==shard && wanted(p.name))page(p);
    static const struct {const char *name;unsigned area;} places[5]={{"menu_city",5},{"menu_gate",12},{"menu_town",19},{"menu_port",20},{"menu_ground",0}};
    static const char *const names[3]={"","_kinds","_values"};
    for(const auto &pl:places)for(unsigned k:{0u,1u,2u}) {
        if(!pl.area && k)continue;if(k==2 && pl.area!=5 && pl.area!=12)continue;if(turn++%shards!=shard)continue;
        menu_cell=pl.area?centre[pl.area]:centre[12]+3*sedit::MapSide+2;menu_page_now=k;look(centre[pl.area?pl.area:12],46);
        const std::string name=std::string(pl.name)+names[k];const Page p{name.c_str(),&open_menu};if(wanted(name))page(p);
    }
    put_back();m=Model();if(sheet)fclose(sheet);sheet=nullptr;
    printf("  ms: back %.0f picture %.0f bytes %.0f draw %.0f replay %.0f undo %.0f\n",spent[0],spent[1],spent[2],spent[3],spent[4],spent[5]);
    printf("  presses: %u spots, %u numbers, %u taken back, %u played again, %u wrong, %.1f s\n",pressed,numbers,undone,replayed,wrong,static_cast<double>(GetTickCount64()-t0)/1000);
}
}
