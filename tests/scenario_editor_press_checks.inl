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
    for(unsigned b=1;b<=LastCity;b=next_base(b)) {add('B',b,base_slot(w,b),0x10,0x100);add('b',b,building_slot(w,b),8,0x20);}   // cityedit1226-1: a new city too
    for(unsigned n=1;n<=MaxPerson;++n)add('P',n,person_slot(w,n),0x10,0x1F0);
    for(unsigned c=1;c<=MaxCorps;++c)add('C',c,corps_raw(w,c),0x10,0x2B);
    for(unsigned f=1;f<=MaxForce;++f)add('F',f,entry(w,off::ForceTable,f),0x10,0x1E0);
    for(unsigned k=1;k<=MaxPolicy;++k)add('L',k,entry(w,off::PolicyTable,k),0x10,PolicyEnd);
    for(unsigned k=1;k<=MaxPolicyEffect;++k)add('E',k,entry(w,PolicyEffectTable,k),0x10,0x98);
    for(unsigned k=1;k<=MaxKingdom;++k)add('N',k,entry(w,KingdomTable,k),0x10,0x40);
    for(unsigned t=1;t<=MaxTrait;++t)add('T',t,entry(w,off::TraitTable,t),0x10,0x100);
    for(unsigned t=1;t<=MaxTactic;++t)add('K',t,entry(w,off::TacticTable,t),0x10,0x90);
    for(unsigned t=1;t<=MaxTreasure;++t)add('R',t,entry(w,off::TreasureTable,t),0x10,0x80);
    for(unsigned k=1;k<=MaxFormation;++k)add('M',k,entry(w,off::FormationTable,k),0x10,0x100);
    for(unsigned g=1;g<=MaxGeo;++g)add('G',g,entry(w,GeoTable,g),0x10,0x9A);
    for(unsigned s=1;s<=MaxState;++s)add('S',s,entry(w,StateTable,s),0x10,0x40);
    for(unsigned k=1;k<=MaxPost;++k)add('O',k,entry(w,PostTable,k),0x10,0x60);
    for(unsigned h=0;h<HexCount;++h)add('H',h,hex_at(w,h),0x10,0x40);
}
// The tables outside the world: 규모별 상한, 교역·수리, 색, 관직·명품 traits.
static unsigned forms_at,defs_at,match_at,face_at;constexpr unsigned DefWords=sedit::FormStats+3;
static std::vector<uint32_t> tables() {
    std::vector<uint32_t> v;
    for(unsigned c=0;c<=sedit::CapClasses;++c)for(unsigned f=0;f<sedit::CapFields;++f)v.push_back(limits::read(c,f));
    for(unsigned i=0;i<sedit::PerkCells;++i)v.push_back(perks::read(i));
    for(unsigned i=0;i<sedit::ColorSlots;++i)v.push_back(palette::read(i));
    for(unsigned i=1;i<=sedit::MaxPost;++i)v.push_back(posts::read(i));
    for(unsigned i=1;i<=sedit::MaxTreasure;++i)v.push_back(posts::read_item(i));
    for(unsigned i=1;i<=sedit::MaxPolicy;++i)v.push_back(policies::read(i));
    for(unsigned i=1;i<=sedit::MaxForce;++i)v.push_back(flags::read(i));
    forms_at=static_cast<unsigned>(v.size());const sedit::FormRules &r=sedit::form_rules();   // ships1226: what stands where, then a block for each formation of ours
    for(const auto &f:r.stage)for(const auto &s:f)v.push_back(s);for(const auto &f:r.land)for(const auto &s:f)v.push_back(s);for(const auto &t:r.trait)v.push_back(t);for(const auto &t:r.trait_land)for(const auto &s:t)v.push_back(s);
    for(const auto &n:r.no_rapid)v.push_back(n);for(const auto &n:r.reach)v.push_back(n);
    face_at=static_cast<unsigned>(v.size());for(const auto &f:r.face)for(const auto &c:f)v.push_back(c);   // facing1228
    match_at=static_cast<unsigned>(v.size());for(const auto &a:r.match)for(const auto &d:a)for(const auto &k:d)v.push_back(k);v.push_back(uint32_t{r.matches});   // traits1227-2
    defs_at=static_cast<unsigned>(v.size());
    for(const sedit::FormDef &d:r.defs) {for(const auto &s:d.value)v.push_back(s);v.push_back(d.reach);v.push_back(d.base);uint32_t h=2166136261u;for(const wchar_t *t:{static_cast<const wchar_t *>(d.name),static_cast<const wchar_t *>(d.brief),static_cast<const wchar_t *>(d.desc)})for(;;++t) {h=(h^*t)*16777619u;if(!*t)break;}v.push_back(h);}
    return v;
}
struct Shot {std::vector<uint8_t> bytes;std::vector<uint32_t> tables;};
static Shot take() {const Clock t(2);sedit::scenic_marks(game_world());   // what the next frame puts right (scenery::follow)
    Shot s;size_t n=0;for(const Part &p:parts)n+=p.to-p.from;s.bytes.resize(n);n=0;for(const Part &p:parts) {memcpy(&s.bytes[n],p.o+p.from,p.to-p.from);
        if(p.kind=='B' && !sedit::base_at(game_world(),p.id))memset(&s.bytes[n+sedit::off::BaseName-p.from],0,16);   // te1222-52: the name of a base that is gone is not read by anyone
        n+=p.to-p.from;}s.tables=presses::tables();return s;}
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
    edit::reset_current(1);marks::reset_world();put_session(session0);ships::harness_reach=2;
}
static uint64_t picture() {
    const Clock t(1);
    uint64_t h=1469598103934665603ull;const auto mix=[&](const void *p,size_t n){const uint64_t *q=static_cast<const uint64_t *>(p);for(size_t i=0;i<n/8;++i)h=(h^q[i])*1099511628211ull;h^=h>>29;};
    mix(pixels.data(),pixels.size()*4);for(const Surface &f:surfaces)if(f.rev)mix(f.px.data(),f.px.size()*4);
    if(menu_rev)mix(menu_pixels.data(),menu_pixels.size()*4);
    for(wchar_t c:session::message)h=(h^c)*1099511628211ull;
    return h^(static_cast<uint64_t>(m.tool)<<40)^(static_cast<uint64_t>(m.chip_edit)<<8)^m.chip_sel.size()^(panel_right?1ull<<60:0)^(static_cast<uint64_t>(view::nums[0]*3+view::nums[1])<<60)^(static_cast<uint64_t>(harness_looked)<<20);
}
struct Spot {unsigned id,arg,about;int where;POINT at;};   // where: 0 panel, 1 menu, 2+ surface, -1 beside a name
static void collect(std::vector<Spot> &out) {
    const auto mid=[](const HotRect &r,int x,int y,bool row){return POINT{x+(row?r.x0+(r.x1-r.x0)/8:(r.x0+r.x1)/2),y+(r.y0+r.y1)/2};};
    if(menu_rev)for(const HotRect &r:menu_hots)out.push_back({r.id,r.arg,r.about,1,mid(r,menu_x,menu_y,false)});
    const bool whole=fit_view_on();   // edui1227: what lies under 「얼굴 맞추기」 cannot be pressed
    for(unsigned k=whole?static_cast<unsigned>(SurfFit):0u;k<SurfCount;++k)if(surfaces[k].rev)for(const HotRect &r:surfaces[k].hots)out.push_back({r.id,r.arg,r.about,static_cast<int>(2+k),mid(r,surfaces[k].x,surfaces[k].y,false)});
    if(have_raster && !panel_off)for(const HotRect &r:hots)out.push_back({r.id,r.arg,r.about,0,mid(r,pix_x,pix_y,r.id==HRow || r.id==HSlide)});   // a slider: not on its middle, where it may stand already
    if(!whole)for(const map_draw::ChipRect &r:map_draw::chip_rects)if(r.hots)for(const HotRect &t:*r.hots)out.push_back({t.id,t.arg,t.about,-1,mid(t,r.x,r.y,false)});
}
struct Page {const char *name;void (*set)();int more=0;};   // more: 1 the numbers beside the names too, 2 drawn twice (the table lays its rows out first)
static unsigned shard,shards=1,from_page;static std::string only;   // only = a part of a page name, from_page = the first one to press (h.exe <fonts> <png> press <share> <shares> <name or -> <from>)
static bool wanted(const std::string &name) {return only.empty() || name.find(only)!=std::string::npos;}

static Spot last_spot;static bool old_page;static const State *old_state;static const Page *now_page;
static void draw(ULONGLONG now,int frames=1) {const Clock t(3);for(int i=0;i<frames;++i) {++rev;edit_frame(now+static_cast<ULONGLONG>(i));}}
static void start(bool touched,const Spot *s=nullptr) {
    AcquireSRWLockExclusive(&lock);events.clear();ReleaseSRWLockExclusive(&lock);
    if(touched)put_back();
    picture_reset();InterlockedExchange(&text_focus,0);harness_key=harness_looked=0;panel_right=false;m=Model();ground_edit::unpick();for(unsigned i=0;i<ListCount;++i) {scroll[i]=0;reveal[i]=NoReveal;search[i].clear();}
    ++people_epoch;table_order.clear();table_rows_key=0;++table_serial;map_down=want_exit=false;last_hex=sedit::HexCount;session::message.clear();session::blocked=false;
    // four different things: the city of 무장, the area of 영역, the 지역 of the city and the pressed place of the menu
    m.tab=TabBase;m.base_mode=1;m.base_detail=3;m.area=12;m.base_area=0;m.menu_area=19;m.back_tab=TabBase;
    recent::list.clear();recent::primed=false;made_now.clear();view::loaded=true;view::nums[0]=view::NumsHave;view::nums[1]=view::NumsOff;   // edui1227
    now_page->set();over_map(sedit::HexCount-1);harness_hex=sedit::HexCount;
    if(s) {InterlockedExchange(&over_panel,s->where<0?0:1);InterlockedExchange(&over_menu,s->where==1?1:0);InterlockedExchange(&over_surface,s->where>=2?s->where-2:-1);InterlockedExchange64(&hover_key,static_cast<LONG64>(static_cast<uint64_t>(s->id)<<32|s->arg));}   // the cursor is on it already
    draw(clock0+=100000,now_page->more?2:1);
    if(now_page->more==1)for(int i=0;i<4;++i) {present();draw(clock0+=500);}else map_draw::chip_rects.clear();   // the numbers come after Present asked for them
    if(now_page->more==1)present();
}
static unsigned class_of(const Spot &s) {   // spots of one class do the same to different things
    switch(s.id) {
    case HName:return s.arg>>8==TfFormFrom?static_cast<unsigned>(TfFormFrom)<<8:s.arg;
    case HRow:case HCycle:case HList:case HScroll:case HBar:return s.arg>>16?s.arg&0xFFFF0000u:s.arg;
    case HChip:return s.arg&0xFFu;case HNumCell:case HCell:return s.arg&0xFFu;case HFace:case HTItem:case HIssue:case HHome:case HLocked:return 0;
    default:return s.arg;}
}
static std::string pad(const std::wstring &t) {char b[600]={};WideCharToMultiByte(CP_UTF8,0,t.c_str(),-1,b,599,nullptr,nullptr);std::string s=b;for(char &c:s)if(c=='\t' || c=='\n' || c=='\r')c=' ';return s;}
static unsigned pressed,numbers,undone,replayed,wrong;static FILE *sheet;static std::set<unsigned> new_city_changed;   // which bytes of city 127 a press changed
static bool quiet;static std::string last_bad,last_more;   // the mixed rows tell it themselves
static void bad(const Spot &s,const char *what,const std::string &more={}) {
    last_bad=what;last_more=more;if(quiet) {++wrong;return;}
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
    case AbForce:return (c.kind=='F' && c.id==id) || (c.kind=='x' && s.id==HName && (s.arg>>8==TfColor || s.arg>>8==TfFlag)) || (c.kind=='C' && sedit::corps_force(w,c.id)==id);
    case AbTrait:return c.kind=='T' && c.id==id;case AbTactic:return c.kind=='K' && c.id==id;case AbTreasure:return c.kind=='R' && c.id==id;
    case AbFormation:if(c.kind=='x' && c.id>=face_at && c.id<match_at) {   // facing1228: a number changes its own share; a cell itself and the one on the other side of the troop
            const unsigned part=(c.id-face_at)%sedit::FrontParts,arg=s.arg&0xFFFFFFu;if((c.id-face_at)/sedit::FrontParts!=id)return false;
            if(s.id==HAct && arg>=ActFaceCell0 && arg<=ActFaceCellLast) {const int cell=static_cast<int>(arg-ActFaceCell0);return part==sedit::FrontCell+static_cast<unsigned>(cell) || (m.face_mirror && part==sedit::FrontCell+static_cast<unsigned>(mirror_cell(cell)));}
            return arg>=FaceArg && arg<FaceArg+sedit::FrontCell?part==arg-FaceArg:s.id==HAct && (arg==ActFacePlain || arg==ActFaceTable);
        }
        if(const unsigned arg=s.arg&0xFFFFFFu;arg>=MatchArg && arg<MatchArg+0x400 && c.kind=='x') {   // traits1227-2: the one value of the pair its number says, and how many there are
            const MatchPair p=match_pair(id,(arg-MatchArg)>>3,((arg-MatchArg)&4u)!=0);return c.id==match_at+(p.a*(sedit::LastForm+1)+p.d)*sedit::MatchKinds+(arg&3u) || c.id+1==defs_at;
        }
        return c.kind=='x'?sedit::our_form(id) && c.id>=defs_at && (c.id-defs_at)/DefWords==id:c.kind=='M' && c.id==id;case AbGeo:return c.kind=='G' && c.id==id;case AbProvince:return c.kind=='S' && c.id==id && s.id==HName && s.arg==(static_cast<unsigned>(TfText)<<8|sedit::TextStateName);case AbPost:return c.kind=='O' && c.id==id;
    case AbDiplo:return c.kind=='F' && (c.id==(id&255u) || c.id==id>>8);case AbState:return c.kind=='x';case AbPolicy:return (c.kind=='L' && c.id==id) || c.kind=='x';case AbEffect:return c.kind=='E' && c.id==id;case AbKingdom:return c.kind=='N' && c.id==id;default:return false;}
}
static std::string one_line(std::string t) {for(char &c:t)if(c=='\n')c=';';return t.size()>40?t.substr(40,160):t;}
static std::string ops_text() {sedit::EditSet t=edit::current;return sedit::serialize(t);}
static void replay(const Spot &s,const std::string &text,const Shot &after) {   // what a new game does with the saved text (hook_new_game)
    sedit::EditSet set;unsigned skipped=0;if(!sedit::parse(text,set,&skipped) || skipped) {bad(s,"the saved text is read again",std::to_string(skipped));return;}
    put_back();const Clock t(4);const sedit::World w=game_world();const unsigned was_bad=wrong;
    area_ext::create(w,set,true);base_ext_hooks::begin(w,set,true);
    extra_link::begin(set.ops);   // traits1227: as hook_new_game does
    const size_t split=sedit::first_deferred(set);std::vector<sedit::Op> not_done;
    const sedit::Counts a=sedit::apply_structure(w,set,split,&not_done),mm=marks::apply_map_marked(w,set);
    base_ext_hooks::finish(w);
    const sedit::Counts d=fixdefs::apply(w,set);
    for(size_t i=split;i<set.ops.size();++i)if(!sedit::map_level(set.ops[i].kind) && !sedit::load_level(set.ops[i]) && !sedit::treasure_op(set.ops[i].kind) && !sedit::apply_structure_op(w,set.ops[i]))not_done.push_back(set.ops[i]);
    const std::vector<sedit::Op> held=edit::current.ops;edit::current.ops=set.ops;refresh_owners();edit::current.ops=held;   // the game keeps the list as its own (무소속, an empty gate)
    if(a.refused || mm.refused || d.refused || !not_done.empty())bad(s,"the new game refuses an edit",std::to_string(a.refused)+"/"+std::to_string(mm.refused)+"/"+std::to_string(d.refused)+"/"+std::to_string(not_done.size())+" "+one_line(text));
    // te1222-52: two values of an area that the order of the edits leaves behind and nobody plays with: the scenario's first owner (the cells say whose it is) and the way of a gate that is none now
    const auto plain=[&](Shot x) {size_t n=0;for(const Part &p:parts) {if(p.kind=='A') {if(p.from<=sedit::off::AreaInitialForce && p.to>sedit::off::AreaInitialForce)x.bytes[n+sedit::off::AreaInitialForce-p.from]=0;
        if(p.from<=sedit::AreaDirection && p.to>=sedit::AreaDirection+2 && sedit::area_at(w,p.id) && sedit::area_kind_now(w,p.id)!=sedit::TerrainGate)memset(&x.bytes[n+sedit::AreaDirection-p.from],0,2);
        // the name of an area that is gone
        if(!sedit::area_at(w,p.id) && p.from<=sedit::off::AreaName && p.to>=sedit::off::AreaName+16)memset(&x.bytes[n+sedit::off::AreaName-p.from],0,16);
        if(!sedit::area_at(w,p.id) && p.from<=sedit::AreaCommerce && p.to>=sedit::AreaCommerce+6)memset(&x.bytes[n+sedit::AreaCommerce-p.from],0,6);}   // and what it yielded: the lines of its values went with it (walk 70026)
        n+=p.to-p.from;}return x;};
    const std::vector<Change> c=changes_of(plain(after),plain(take()));if(!c.empty()) {
        bad(s,"the new game makes another world",show(c));
        if(c[0].kind=='P') {unsigned at=0;for(const sedit::Op &o:set.ops) {++at;if(o.a==c[0].id && sedit::op_word(o.kind)[0]=='p')printf("    its line %u: %s %u %u %u\n",at,sedit::op_word(o.kind),o.a,o.b,o.c);}printf("    of the first world: %02X\n",static_cast<unsigned>([&]{const uint8_t *q=sedit::person_num(w,c[0].id);put_back();return q[c[0].at];}()));}
    }
    ++replayed;(void)was_bad;
}
static bool touched,made_forms;   // made_forms: the page before has put formations of the player's into the game (own_forms)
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
        if(box==TfText && m.text.size()>=sedit::text_limit(m.text_list)) {m.text.pop_back();m.caret=m.text.size();}   // ships1226: a full box takes no letter
        for(char c:typed)push(EvChar,static_cast<unsigned>(static_cast<unsigned char>(c)));
        InterlockedExchange(&text_focus,0);push(EvNameCommit);draw(clock0+200);
        if(m.text_field)bad(s,"the box closes after Enter");
    }
    const Shot w1=take();const std::vector<Change> c=changes_of(w0,w1);const std::string after=ops_text();const SessionKept ses=keep_session();const bool ses_changed=!same_session(ses,session0);
    if(num)for(const Change &x:c)if(x.kind=='B' && x.id==sedit::LastCity)new_city_changed.insert(x.at);
    if(targets_lost!=lost)bad(s,"the spot does not say what it is about");
    if(s.id==HLocked) {
        if(!c.empty() || after!=ops)bad(s,"a locked spot changed something",show(c));
        if(session::message.empty())bad(s,"a locked spot says nothing");else if(session::message.find(L"지금은 누를 수 없는 단추")!=std::wstring::npos)bad(s,"a locked spot gives no reason");
        return;
    }
    if(c.empty() && after==ops && !ses_changed && picture()==seen && !chosen && s.id!=HPenta && s.id!=HYear && !(s.id==HPage && s.arg==CardMain && m.page==CardMain))bad(s,"nothing happens");
    if(s.id==HName && s.arg>>8==TfFormFrom) {   // edui1228: a new formation, and nothing else
        const unsigned made=m.formation;if(!sedit::own_form(made) || sedit::form_there(sedit::form_rules(),before.formation)!=true || m.formation==before.formation)bad(s,"no new formation");
        for(const Change &x:c)if(const unsigned pair=x.id>=match_at?(x.id-match_at)/sedit::MatchKinds:0u;x.kind!='x' || !((x.id>=defs_at && (x.id-defs_at)/DefWords==made) || (x.id>=face_at && x.id<match_at && (x.id-face_at)/sedit::FrontParts==made)
            || (x.id>=match_at && x.id+1<defs_at && (pair/(sedit::LastForm+1)==made || pair%(sedit::LastForm+1)==made)) || x.id+1==defs_at)) {bad(s,"a new formation changes another thing",show(c));break;}
    } else if(num && !c.empty()) {++numbers;for(const Change &x:c)if(!allowed(s,about,x)) {bad(s,"another thing changed",show(c));break;}}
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
    {const Clock t(5);while(edit::undo.size()>steps)undo_last();fixdefs::watch_locked();}   // the next frame shuts what was opened for him
    const Shot w2=take();const std::string left_ops=ops_text();
    const std::vector<Change> left=changes_of(w0,w2);if(!left.empty())bad(s,"되돌리기 leaves bytes",show(left));
    if(left_ops!=ops)bad(s,"되돌리기 leaves edits",one_line(left_ops));
    ++undone;if(after.find("basecreate ")==std::string::npos)replay(s,after,w1);   // a new gate needs the game's own maker: tests/scenario_editor_fixture.cpp plays those
}
static std::map<uint64_t,unsigned> done_bars;
#include "scenario_editor_layout_checks.inl"
static void page(const Page &p) {
    if(layout_on) {layout(p);return;}
    const ULONGLONG t0=GetTickCount64();const unsigned p0=pressed;now_page=&p;const bool clean=touched || made_forms;made_forms=false;start(clean);touched=false;std::vector<Spot> all,use;collect(all);std::map<uint64_t,unsigned> n;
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
static void own_forms() {   // two of the player's: 21 of 어린, 22 of 안행 over three cells, and 21 in the place of 추행 for force 2 and for an officer with trait 5
    using K=sedit::OpKind;if(sedit::form_there(sedit::form_rules(),sedit::FirstOwnForm))return;
    made_forms=true;m.formation=1;new_form();m.formation=3;new_form();
    if(ship_def(game_world(),21,sedit::ShipFieldReach) || ship_def(game_world(),22,sedit::ShipFieldReach)!=1) {printf("MISS a copy has the reach of the formation it was made from\n");++wrong;++misses;++total_misses;}
    live_keyed({sedit::Op{K::ShipDef,22,sedit::ShipFieldReach,2},sedit::Op{K::ForceForm,2,4,21},sedit::Op{K::TraitForm,5,4,21}},{Piece{sedit::trait_at(game_world(),5)+sedit::off::TraitName,0xB0}});edit::undo.clear();session::message.clear();
}
static void many_forms() {   // troops1227: every number of the player's in use, the longest names, a shape for all but the first
    using K=sedit::OpKind;own_forms();scroll[LOwnForms]=0;reveal[LOwnForms]=static_cast<int>(sedit::FirstOwnForm);if(!free_form())return;
    std::vector<sedit::Op> ops;
    for(unsigned n=sedit::FirstOwnForm+2;n<=sedit::LastForm;++n) {m.formation=1+n%6;new_form();}   // as the button makes them, their values in the file too
    if(free_form()) {printf("MISS a hundred formations: %u is free\n",free_form());++wrong;++misses;++total_misses;}
    const size_t full=edit::current.ops.size();new_form();if(edit::current.ops.size()!=full) {printf("MISS the 101st formation is made\n");++wrong;++misses;++total_misses;}
    for(unsigned n=sedit::FirstOwnForm+1;n<=sedit::LastForm;++n)ops.push_back(sedit::Op{K::FormBase,n,1,1+n%sedit::TroopShapes});
    live_keyed(ops,{});edit::undo.clear();session::message.clear();reveal[LOwnForms]=static_cast<int>(sedit::FirstOwnForm);
}
static const Page pages[]={
    {"officers",[]{m.base_detail=0;},1},
    {"city",[]{}},{"city_numbers",[]{m.base_detail=5;},1},
    {"city_areas",[]{m.base_lower=1;const sedit::World w=game_world();for(unsigned b=1;b<=sedit::LastCity;++b)if(sedit::base_at(w,b) && !card_lands(w,b).empty()) {m.base_detail=b;break;}}},   // a city with towns
    {"gate",[]{m.base_detail=53;}},
    {"put",[]{m.put_pick=true;}},
    {"put_chosen",[]{m.put_pick=true;m.put_sel={33,44};}},
    {"owner",[]{m.owner_target=3;m.base_mode=0;act(ActOwnerPick,1000,about_of(AbBase,3));}},
    {"all",[]{m.people_all=true;}},
    {"person0",[]{m.person=21;}},{"person1",[]{m.person=21;m.page=1;}},{"person2",[]{m.person=21;m.page=2;}},{"person3",[]{m.person=21;m.page=3;}},{"person4",[]{m.person=21;m.page=4;}},
    {"person_dest",[]{m.person=21;m.page=3;m.dest=true;}},{"person_revive",[]{m.person=450;m.page=3;m.revive=true;}},{"person_home",[]{m.person=21;m.page=3;m.home_pick=true;}},
    {"person_hold",[]{m.person=21;m.page=3;m.hold=true;}},{"person_post",[]{m.person=21;m.page=3;m.post_pick=true;}},{"person_policy",[]{m.person=21;m.page=4;m.policy_pick=true;}},
    {"person_trait",[]{m.person=21;m.page=1;m.picker=sedit::FieldTrait;}},{"person_tactic",[]{m.person=21;m.page=1;m.picker=sedit::FieldTactic+1;}},{"person_relation",[]{m.person=21;m.page=2;m.rel_slot=0;}},
    {"ruler",[]{m.person=9;m.page=3;}},{"unborn",[]{m.person=450;m.page=3;}},
    {"area_none",[]{set_tab(TabArea);choose_area(0);}},{"area_town",[]{set_tab(TabArea);choose_area(19);m.menu_area=5;m.base_detail=3;}},{"area_city",[]{set_tab(TabArea);choose_area(5);m.menu_area=19;m.base_detail=3;}},
    {"area_gate",[]{set_tab(TabArea);choose_area(12);m.menu_area=19;m.base_detail=3;}},{"area_home",[]{set_tab(TabArea);choose_area(19);m.menu_area=5;m.area_base_pick=true;}},
    {"area_place",[]{set_tab(TabArea);choose_area(19);m.menu_area=5;m.place_page=true;}},{"area_siege",[]{set_tab(TabArea);choose_area(19);m.menu_area=5;m.siege_page=true;}},
    {"area_siege_list",[]{set_tab(TabArea);choose_area(19);m.menu_area=5;m.siege_page=m.siege_list=true;}},
    {"area_near",[]{set_tab(TabArea);choose_area(5);m.near_page=true;}},{"area_take",[]{set_tab(TabArea);choose_area(5);m.near_page=m.near_take=true;}},
    {"area_homes",[]{set_tab(TabArea);m.check_page=1;}},{"area_names",[]{set_tab(TabArea);m.check_page=2;}},
    {"ground",[]{set_tab(TabTerrain);}},{"ground_natural",[]{set_tab(TabTerrain);m.natural_mode=true;m.tool=ToolNatural;}},{"ground_shape",[]{set_tab(TabTerrain);m.ground=GpShape;ground_edit::pick_cells({centre[12]+5*sedit::MapSide+3,centre[12]+5*sedit::MapSide+4},0);}},{"ground_shape_height",[]{set_tab(TabTerrain);m.ground=GpShape;m.shape_tab=1;ground_edit::pick_cells({centre[12]+5*sedit::MapSide+3},0);}},
    {"ground_shape_pattern",[]{set_tab(TabTerrain);m.ground=GpShape;m.shape_tab=2;ground_edit::pick_cells({centre[12]+5*sedit::MapSide+3},0);}},{"ground_shape_none",[]{set_tab(TabTerrain);m.ground=GpShape;m.tool=ToolPick;}},{"ground_copy",[]{set_tab(TabTerrain);m.ground=GpCopy;copy_source=centre[12]+5*sedit::MapSide+3;}},{"ground_cell",[]{set_tab(TabTerrain);m.ground=GpCell;m.detail=centre[12]+5*sedit::MapSide+3;}},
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
    {"force_home",[]{set_tab(TabForce);m.force_a=2;m.force_open=true;}},{"force_leaders",[]{set_tab(TabForce);m.force_a=2;m.force_mode=FmLeaders;}},{"force_adviser",[]{set_tab(TabForce);m.force_a=2;m.force_mode=FmLeaders;m.force_pick=1;}},
    {"force_ruler",[]{set_tab(TabForce);m.force_a=2;m.force_mode=FmLeaders;m.force_pick=2;}},{"force_kingdom",[]{set_tab(TabForce);m.force_a=2;m.force_mode=FmKingdom;}},{"force_kingdoms",[]{set_tab(TabForce);m.force_mode=FmKingdoms;}},
    {"force_supply",[]{set_tab(TabForce);m.force_a=2;m.force_mode=FmSupply;}},{"force_council",[]{set_tab(TabForce);m.force_a=2;m.force_mode=FmCouncil;}},{"force_seat",[]{set_tab(TabForce);m.force_a=2;m.force_mode=FmCouncil;m.force_pick=sedit::ForceFieldSeat+7;}},
    {"force_plans",[]{set_tab(TabForce);m.force_a=2;m.force_mode=FmStudy;}},{"force_books",[]{set_tab(TabForce);m.force_a=2;m.force_mode=FmStudy;m.study_books=true;m.book=3;}},
    {"ways",[]{set_tab(TabPolicy);m.policy_list=false;m.way=5;}},{"policies",[]{set_tab(TabPolicy);m.policy_list=true;}},{"policy",[]{set_tab(TabPolicy);m.policy_list=true;m.policy=6;}},{"policy_fx",[]{set_tab(TabPolicy);m.policy_list=true;m.policy=6;m.policy_fx=7;}},
    {"policy_fx_pick",[]{set_tab(TabPolicy);m.policy_list=true;m.policy=6;m.force_pick=1;}},{"policy_trait",[]{set_tab(TabPolicy);m.policy_list=true;m.policy=6;m.force_pick=PickTrait;}},{"policy_give",[]{set_tab(TabPolicy);m.policy_list=true;m.policy=6;m.force_pick=PickGive;}},
    {"posts",[]{set_tab(TabPost);}},{"post",[]{set_tab(TabPost);m.post_fx_post=5;}},{"post_trait",[]{set_tab(TabPost);m.post_fx_post=5;m.post_fx_trait=true;}},
    {"traits",[]{set_tab(TabTrait);}},{"trait",[]{set_tab(TabTrait);m.trait=5;}},{"trait_new",[]{set_tab(TabTrait);m.trait=sedit::FirstFreeTrait;}},{"trait_pick0",[]{set_tab(TabTrait);m.trait=5;m.trait_pick_field=0;}},{"trait_pick1",[]{set_tab(TabTrait);m.trait=5;m.trait_pick_field=4;}},
    // map1225-4..6: made and given on the spot, the pictures of a tactic, what is found on the map
    {"q_make_trait",[]{m.person=21;m.page=1;m.picker=sedit::FieldTrait+3;make_start(MakeNew,false,about_of(AbPerson,21));}},{"q_make_tactic",[]{m.person=21;m.page=1;m.picker=sedit::FieldTactic+4;make_start(MakeNew,true,about_of(AbPerson,21));}},
    {"q_made_trait",[]{put_back();m.person=21;m.page=1;m.picker=sedit::FieldTrait+3;make_start(MakeNew,false,about_of(AbPerson,21));make_from(5,0);edit::undo.clear();}},{"q_made_tactic",[]{put_back();m.person=21;m.page=1;m.picker=sedit::FieldTactic+4;make_start(MakeNew,true,about_of(AbPerson,21));make_from(3,0);edit::undo.clear();}},
    {"q_give_trait",[]{set_tab(TabTrait);m.trait=5;m.give=about_of(AbTrait,5);}},{"q_give_tactic",[]{set_tab(TabTactic);m.tactic=3;m.give=about_of(AbTactic,3);}},{"q_give_held",[]{set_tab(TabTrait);m.trait=5;m.give=about_of(AbTrait,5);m.give_held=true;}},
    {"q_look",[]{set_tab(TabTactic);m.tactic=31;m.look_pick=true;}},{"q_look_face",[]{set_tab(TabTactic);m.tactic=31;m.look_pick=true;m.look_part=LookCutFace;}},{"q_look_cut",[]{set_tab(TabTactic);m.tactic=31;m.look_pick=true;m.look_part=LookCutTactic;}},{"q_look_file",[]{set_tab(TabTactic);m.tactic=31;m.look_pick=true;m.look_part=LookCutFile;}},{"q_look_shared",[]{set_tab(TabTactic);m.tactic=31;m.look_pick=true;m.look_part=LookCutShared;}},{"q_look_words",[]{set_tab(TabTactic);m.tactic=31;m.look_pick=true;m.look_part=LookLetterShared;}},{"q_face_shared",[]{m.person=21;m.page=5;m.face_pick=true;m.face_kind=5;}},{"q_look_letter",[]{set_tab(TabTactic);m.tactic=31;m.look_pick=true;m.look_part=LookLetterTactic;}},{"q_look_icon",[]{set_tab(TabTactic);m.tactic=31;m.look_pick=true;m.look_part=LookIcon;}},
    {"q_area",[]{set_tab(TabSearch);m.found_area=5;}},{"q_area_empty",[]{set_tab(TabSearch);m.found_area=19;}},{"q_held",[]{set_tab(TabSearch);m.search=SkItem;m.held_at=5;}},{"q_give",[]{set_tab(TabSearch);m.search=SkItem;m.hide=8;m.hide_to=5;}},
    {"q_here_scenic",[]{set_tab(TabSearch);m.search_all=false;m.found_area=19;m.put_here=centre[19]+2;}},{"q_here_item",[]{set_tab(TabSearch);m.search_all=false;m.search=SkItem;m.found_area=19;m.put_here=centre[19]+1;}},{"q_here_book",[]{set_tab(TabSearch);m.search_all=false;m.search=SkBook;m.found_area=19;m.put_here=centre[19]+1;}},
    {"q_here_book_full",[]{set_tab(TabSearch);m.search_all=false;m.search=SkBook;m.sbook=4;m.found_area=19;m.put_here=centre[19]+1;}},{"q_book_put",[]{set_tab(TabSearch);m.search=SkBook;m.sbook=4;m.tool=ToolSearchPut;m.sbook_at=1;}},
    {"q_land_scenic",[]{set_tab(TabSearch);m.scenic=7;m.land=SkScenic+1;}},{"q_land_item",[]{set_tab(TabSearch);m.search=SkItem;m.hide=8;m.land=SkItem+1;}},{"q_land_book",[]{set_tab(TabSearch);m.search=SkBook;m.sbook=4;m.land=SkBook+1;m.land_at=2;}},{"q_land_treasure",[]{set_tab(TabTreasure);m.treasure=4;m.treasure_give=true;m.land=SkItem+1;}},
    {"q_person_item",[]{m.person=21;m.page=1;m.item_pick=21;}},
    {"q_table_tactics",[]{m.table=true;m.t_kind=TkTactics;},2},{"q_table_tactic",[]{m.table=true;m.t_kind=TkTactics;m.tactic=3;},2},{"q_table_look",[]{m.table=true;m.t_kind=TkTactics;m.tactic=31;m.look_pick=true;},2},{"q_table_scenic",[]{m.table=true;m.t_kind=TkScenic;},2},{"q_table_scenic1",[]{m.table=true;m.t_kind=TkScenic;m.scenic=7;},2},
    {"q_table_books",[]{m.table=true;m.t_kind=TkBooks;m.search=SkBook;},2},{"q_table_book",[]{m.table=true;m.t_kind=TkBooks;m.search=SkBook;m.sbook=4;},2},{"q_table_hidden",[]{m.table=true;m.t_kind=TkItems;m.t_hidden=true;m.treasure=8;m.treasure_give=true;},2},{"q_table_land",[]{m.table=true;m.t_kind=TkBooks;m.search=SkBook;m.sbook=4;m.land=SkBook+1;},2},
    // te1223: the player's own things
    {"person5",[]{m.person=21;m.page=5;m.id_page=0;}},{"person_voice",[]{m.person=21;m.page=5;m.id_page=1;}},{"person_faces",[]{m.person=21;m.page=5;m.face_pick=true;}},
    // audit1226-31: a picture of the player's
    {"picture_files",[]{m.person=21;m.page=5;m.face_pick=true;open_picture_page(photo::Files,false,test_person(false));}},{"picture_fit",[]{m.person=21;m.page=5;m.face_pick=true;open_picture_page(photo::Fit,false,test_person(false));}},
    {"picture_fit_empty",[]{m.person=21;m.page=5;m.face_pick=true;open_picture_page(photo::Fit,false,test_person(true));}},
    // gamecheck1227-14: one size by itself, a face opened again, the officer who wears a face made here
    {"picture_fit_small",[]{m.person=21;m.page=5;m.face_pick=true;one_size_for_presses(false);}},{"picture_file_small",[]{m.person=21;m.page=5;m.face_pick=true;one_size_for_presses(true);}},
    {"picture_again",[]{m.person=21;m.page=5;again_page_for_presses(0);}},{"picture_again_large",[]{m.person=21;m.page=5;again_page_for_presses(1);}},{"picture_worn",[]{m.person=21;m.page=5;m.id_page=0;again_page_for_presses(4);}},
    {"picture_many",[]{m.person=21;m.page=5;m.face_pick=true;many_page_for_presses();}},{"picture_made",[]{m.person=21;m.page=5;m.face_pick=true;m.face_kind=4;}},
    {"picture_cut",[]{set_tab(TabTactic);m.tactic=3;m.look_pick=true;open_picture_page(photo::Show,true,test_person(false));}},{"picture_words",[]{set_tab(TabTactic);m.tactic=3;m.look_pick=true;open_picture_page(photo::Show,true,test_writing(),true);}},
    {"person_copy",[]{m.people_all=true;m.copy_pick=CopyNewPerson;}},{"person_make",[]{m.people_all=true;m.person=21;make_open(game_world());m.mk_chosen=true;m.mk_from=21;}},
    {"person_guests_from",[]{m.people_all=true;guest_page_for_presses(0);}},{"person_guests",[]{m.people_all=true;guest_page_for_presses(1);}},{"person_guests_city",[]{m.people_all=true;guest_page_for_presses(2);}},{"person_guests_many",[]{m.people_all=true;guest_page_for_presses(3);}},   // edui1227-34
    {"trait_full",[]{set_tab(TabTrait);m.trait=5;m.full_page=true;}},{"trait_full_new",[]{set_tab(TabTrait);m.trait=sedit::FirstFreeTrait;m.full_page=true;}},{"trait_copy",[]{set_tab(TabTrait);m.trait=0;m.copy_pick=CopyNewTrait;}},
    {"tactic_full",[]{set_tab(TabTactic);m.tactic=3;m.full_page=true;}},{"tactic_copy",[]{set_tab(TabTactic);m.tactic=0;m.copy_pick=CopyNewTactic;}},{"tactic_look",[]{set_tab(TabTactic);m.tactic=3;m.full_page=true;m.look_pick=true;}},
    {"tactics",[]{set_tab(TabTactic);}},{"tactic",[]{set_tab(TabTactic);m.tactic=3;}},{"tactic_pick",[]{set_tab(TabTactic);m.tactic=3;m.tactic_pick_field=0;}},
    {"treasures",[]{set_tab(TabTreasure);}},{"treasure",[]{set_tab(TabTreasure);m.treasure=4;}},{"treasure_give",[]{set_tab(TabTreasure);m.treasure=4;m.treasure_give=true;}},{"treasure_trait",[]{set_tab(TabTreasure);m.treasure=4;m.treasure_trait=true;}},
    {"formations",[]{set_tab(TabFormation);}},
    {"ships_first",[]{set_tab(TabFormation);m.formation=16;}},{"ships_reach_two",[]{ships::harness_reach=1;fixdefs::start_forms(game_world());set_tab(TabFormation);m.formation=15;}},{"ships",[]{fixdefs::start_forms(game_world());set_tab(TabFormation);m.formation=11;}},{"ship_new",[]{fixdefs::start_forms(game_world());set_tab(TabFormation);m.formation=17;}},   // ships1226
    {"force_ships",[]{fixdefs::start_forms(game_world());set_tab(TabForce);m.force_a=2;m.force_mode=FmShips;}},{"force_ship_pick",[]{fixdefs::start_forms(game_world());set_tab(TabForce);m.force_a=2;m.force_mode=FmShips;m.force_pick=2;}},
    {"trait_ship",[]{fixdefs::start_forms(game_world());set_tab(TabTrait);m.trait=5;m.trait_pick_field=TraitShipPick;}},{"force_ship_first",[]{set_tab(TabForce);m.force_a=2;m.force_mode=FmShips;m.force_pick=2;}},
    // ships1226-24: the player's own formations of the land; the page begins with one, made by the button itself
    {"form_land",[]{set_tab(TabFormation);m.formation=5;}},{"form_own",[]{own_forms();set_tab(TabFormation);m.formation=21;}},{"form_shape",[]{own_forms();set_tab(TabFormation);m.formation=21;form_open(OvShape);}},{"form_many",[]{many_forms();set_tab(TabFormation);m.formation=22;}},{"form_many_last",[]{many_forms();set_tab(TabFormation);m.formation=sedit::LastForm;reveal[LFormList]=static_cast<int>(sedit::LastForm);}},
    {"form_shape_end",[]{many_forms();set_tab(TabFormation);m.formation=28;form_open(OvShape);reveal[LShapeGrid]=static_cast<int>(form_shape_now(28));}},{"force_form_many",[]{many_forms();set_tab(TabForce);m.force_a=2;m.force_mode=FmForms;m.force_pick=1;}},{"trait_form_many",[]{many_forms();set_tab(TabTrait);m.trait=5;m.trait_pick_field=TraitFormFor+1;}},{"form_own_reach",[]{ships::harness_reach=0;own_forms();set_tab(TabFormation);m.formation=22;}},
    {"form_match_many",[]{many_forms();live_keyed({sedit::Op{sedit::OpKind::FormMatch,120,sedit::match_b(85,0),150}},{});edit::undo.clear();set_tab(TabFormation);m.formation=120;m.match_with=85;reveal[LFormMatch]=85;}},
    // traits1227-2: 진형 상성 of one of the original, of a ship, of one of ours; one line has values already
    {"form_match",[]{set_tab(TabFormation);m.formation=5;m.match_with=3;}},{"form_match_takes",[]{own_forms();set_tab(TabFormation);m.formation=21;m.match_takes=true;m.match_with=3;}},
    // facing1228: 앞·옆·뒤 of one of the original with every tool, of one of ours that has values, of a ship, and with one side alone
    {"form_face",[]{set_tab(TabFormation);m.formation=3;}},{"form_face_side",[]{set_tab(TabFormation);m.formation=1;m.face_tool=2;}},
    {"form_face_set",[]{own_forms();live_keyed({sedit::Op{sedit::OpKind::FormFacing,21,sedit::FrontCell+4,4},sedit::Op{sedit::OpKind::FormFacing,21,sedit::FrontRear,175}},{});edit::undo.clear();set_tab(TabFormation);m.formation=21;m.face_mirror=false;m.face_tool=3;}},
    {"form_face_ship",[]{fixdefs::start_forms(game_world());set_tab(TabFormation);m.formation=16;m.face_tool=1;}},
    {"form_match_set",[]{own_forms();live_keyed({sedit::Op{sedit::OpKind::FormMatch,16,sedit::match_b(21,0),150},sedit::Op{sedit::OpKind::FormMatch,16,sedit::match_b(21,2),40}},{});edit::undo.clear();set_tab(TabFormation);m.formation=16;m.match_with=21;}},
    // edui1228: what opens over the page of formations
    {"form_start",[]{own_forms();set_tab(TabFormation);m.formation=21;form_open(OvStart);}},{"form_start_many",[]{many_forms();set_tab(TabFormation);drop_form(sedit::LastForm);edit::undo.clear();m.formation=21;form_open(OvStart);reveal[LFormStart]=sedit::LastForm-1;}},
    {"form_mark",[]{own_forms();set_tab(TabFormation);m.formation=21;form_open(OvMark);}},{"form_mark_low",[]{own_forms();set_tab(TabFormation);m.formation=21;form_open(OvMark);reveal[LFormMarks]=17;}},{"form_files",[]{own_forms();set_tab(TabFormation);m.formation=21;form_act(ActFormFiles,0);}},
    {"form_picture",[]{own_forms();set_tab(TabFormation);m.formation=21;form_open(OvFiles);open_picture_page(photo::Show,false,test_person(false),false,about_of(AbFormation,21));}},
    {"form_give_trait",[]{own_forms();set_tab(TabFormation);m.formation=22;form_give_open(true,nullptr);}},{"form_give_trait_to",[]{own_forms();set_tab(TabFormation);m.formation=22;form_give_open(true,nullptr);m.form_place=4;m.form_to=5;}},{"form_give_new",[]{own_forms();set_tab(TabFormation);m.formation=22;form_give_open(true,nullptr);m.form_place=14;m.form_to=NewTrait;}},
    {"form_give_force",[]{own_forms();set_tab(TabFormation);m.formation=22;form_give_open(false,nullptr);m.form_place=4;m.form_to=2;}},{"form_give_move",[]{own_forms();set_tab(TabFormation);m.formation=21;const FormUse u{true,5,4,21};form_give_open(true,&u);m.form_place=1;}},
    {"ship_give_trait",[]{fixdefs::start_forms(game_world());set_tab(TabFormation);m.formation=16;form_give_open(true,nullptr);m.form_to=5;}},{"ship_give_force",[]{fixdefs::start_forms(game_world());set_tab(TabFormation);m.formation=16;form_give_open(false,nullptr);m.form_to=2;}},
    {"form_who",[]{own_forms();set_tab(TabFormation);m.formation=21;form_who_open(5);}},{"form_all_trait",[]{own_forms();set_tab(TabFormation);m.formation=21;m.form_give=use_arg({true,5,4,21},UseAll);form_open(OvAll);}},{"form_all_force",[]{own_forms();set_tab(TabFormation);m.formation=21;m.form_give=use_arg({false,2,4,21},UseAll);form_open(OvAll);}},
    {"form_big",[]{own_forms();set_tab(TabFormation);m.formation=21;m.form_big=true;}},{"form_big_edit",[]{own_forms();set_tab(TabFormation);m.formation=21;m.form_big=m.form_sea=true;m.pair_a=21;m.pair_d=16;}},{"form_big_many",[]{many_forms();set_tab(TabFormation);m.formation=60;m.form_big=true;m.form_col=1000;reveal[LFormBig]=60;}},{"form_big_told",[]{own_forms();set_tab(TabFormation);m.formation=21;m.form_big=m.form_told=true;}},
    {"force_forms",[]{own_forms();set_tab(TabForce);m.force_a=2;m.force_mode=FmForms;}},{"force_forms_first",[]{set_tab(TabForce);m.force_a=2;m.force_mode=FmForms;}},{"force_form_pick",[]{own_forms();set_tab(TabForce);m.force_a=2;m.force_mode=FmForms;m.force_pick=1;}},
    {"trait_forms",[]{own_forms();set_tab(TabTrait);m.trait=5;m.trait_pick_field=TraitFormPick;}},{"trait_form_pick",[]{own_forms();set_tab(TabTrait);m.trait=5;m.trait_pick_field=TraitFormFor+1;}},{"trait_form_new",[]{own_forms();set_tab(TabTrait);m.trait=260;m.trait_pick_field=TraitFormFor+2;}},
    {"search",[]{set_tab(TabSearch);}},{"scenic",[]{set_tab(TabSearch);m.scenic=7;}},{"scenic_lost",[]{set_tab(TabSearch);m.scenic=95;}},{"scenic_put",[]{set_tab(TabSearch);m.scenic=7;m.tool=ToolSearchPut;}},
    {"search_scenic",[]{set_tab(TabSearch);m.search_all=false;}},{"search_items",[]{set_tab(TabSearch);m.search_all=false;m.search=SkItem;}},{"search_hide",[]{set_tab(TabSearch);m.search=SkItem;m.hide_all=true;}},{"search_item",[]{set_tab(TabSearch);m.search=SkItem;m.hide=8;}},
    {"search_books",[]{set_tab(TabSearch);m.search_all=false;m.search=SkBook;}},{"search_book",[]{set_tab(TabSearch);m.search=SkBook;m.sbook=4;}},
    {"geos",[]{set_tab(TabGeo);}},{"geo",[]{set_tab(TabGeo);m.geo=4;}},{"geo_pick",[]{set_tab(TabGeo);m.geo=4;m.geo_pick=true;}},{"geo_city",[]{set_tab(TabGeo);m.geo=4;m.province_city=5;}},
    {"trade",[]{set_tab(TabTrade);}},{"caps",[]{set_tab(TabBase);m.base_mode=2;}},{"info",[]{set_tab(TabInfo);}},{"info_face",[]{set_tab(TabInfo);m.face_slot=1;}},
    {"changes",[]{live_tail(sedit::Op{sedit::OpKind::BaseFieldSet,5,sedit::BaseFieldGold,4321});live_city_province(5,9);live_person_field(21,1,77);edit::undo.clear();set_tab(TabChanges);}},
    {"presets",[]{set_tab(TabPreset);}},{"find",[]{m.hits=true;search[LFind]=L"업";}},{"home",[]{m.home=true;}},
    {"recent",[]{   // edui1227: one tile of each kind of thing
        recent::primed=true;recent::seen=edit::current.ops;recent::seen_undone=edit::undone;recent::kept_file=session::file;recent::seen_dirty=edit::dirty;
        const auto put=[](unsigned about,sedit::OpKind k,unsigned a,unsigned b) {recent::One e;e.about=about;e.op=sedit::Op{k,a,b,0};e.at=++recent::clock_now;e.what=L"값 1";recent::list.push_back(e);};using K=sedit::OpKind;
        put(about_of(AbPerson,7),K::PersonFieldSet,7,0);put(about_of(AbBase,3),K::BaseFieldSet,3,1);put(about_of(AbArea,12),K::AreaFieldSet,12,0);put(about_of(AbForce,1),K::ForceSet,1,0);put(about_of(AbTrait,5),K::TraitDef,5,0);
        put(about_of(AbTactic,5),K::TacticDef,5,0);put(about_of(AbTreasure,3),K::TreasureSet,3,0);put(about_of(AbState,static_cast<unsigned>(K::Terrain)),K::Terrain,0,0);put(about_of(AbGeo,3),K::GeoDef,3,0);put(about_of(AbState,static_cast<unsigned>(K::PerkDef)),K::PerkDef,3,0);
    }},{"more",[]{m.more_on=true;}},
};
// cityedit1226-1 (user 2026-12-26 「확대맵에 새로추가된 성들은 편집할수가없는데」): the pages above press cities 3 and 5 and gate 53 only, so nothing showed whether a city
// beyond the original's numbers can be edited. Area 19 gets city 127 and the pages of a city are pressed with it.
static const Page new_city_pages[]={{"newcity",[]{m.base_detail=sedit::LastCity;},1},{"newcity_areas",[]{m.base_detail=sedit::LastCity;m.base_lower=1;}},
    {"newcity_area",[]{set_tab(TabArea);choose_area(19);m.menu_area=5;m.base_detail=3;}}};
static uint8_t *city127;
static unsigned menu_cell,menu_page_now;
static void open_menu() {open_map_menu(menu_cell,W/2,H/2);m.menu_page=menu_page_now;m.base_detail=3;}
static void ring() {   // ships1226: a game with edits about ships, then one without them in the same process: everything is as the game had it
    using sedit::OpKind;using sedit::Op;put_back();const sedit::World w=game_world();const Shot first=take();
    const auto words=[](unsigned n,unsigned kind,const wchar_t *t) {return Op{OpKind::Text,n,kind,sedit::intern_text(t)};};
    const std::vector<Op> ops{{OpKind::ShipDef,11,sedit::ShipFieldRapid,1},{OpKind::ShipDef,12,sedit::ShipFieldReach,2},{OpKind::ShipDef,16,sedit::ShipFieldRapid,0},{OpKind::FormationDef,13,0,40},{OpKind::FormationDef,17,1,50},
        {OpKind::ForceShip,1,0,18},{OpKind::ForceShip,2,2,0},{OpKind::TraitShip,5,0,16},{OpKind::TraitShip,355,0,17},{OpKind::FormBase,21,0,3},{OpKind::FormBase,21,1,4},{OpKind::FormationDef,21,2,45},{OpKind::ForceForm,2,1,21},{OpKind::ForceForm,3,14,4},{OpKind::TraitForm,354,1,21},{OpKind::FormMatch,21,sedit::match_b(4,0),150},{OpKind::FormMatch,4,sedit::match_b(21,2),7},words(21,sedit::TextShipName,L"학익진"),words(11,sedit::TextShipName,L"작은배"),words(16,sedit::TextShipShort,L"귀선"),words(13,sedit::TextShipDesc,L"고친 글"),words(1,sedit::TextNavyDesc,L"우리 수군")};
    size_t done=0;for(const Op &o:ops)done+=fixdefs::write_op(w,o)?1u:0u;
    const size_t moved=changes_of(first,take()).size();uint8_t &effect=sedit::field<uint8_t>(sedit::trait_at(w,355),sedit::off::TraitEffect),&other=sedit::field<uint8_t>(sedit::trait_at(w,354),sedit::off::TraitEffect);const bool there=effect==sedit::ShipOnlyEffect && other==sedit::ShipOnlyEffect;
    fixdefs::restore();effect=other=0;   // the effects of all 356 traits are in the body of a scenario and of a save (table 22): the game has just read them again
    const std::vector<Change> left=changes_of(first,take());
    if(done!=ops.size() || moved<10 || !there || !left.empty() || sedit::form_rules().on || sedit::form_rules().reach[12] || sedit::form_there(sedit::form_rules(),21)) {printf("MISS ring: %zu of %zu written, %zu bytes changed, left %s\n",done,ops.size(),moved,show(left).c_str());++wrong;++misses;++total_misses;}
    put_back();
}
static void stand_new_city() {
    using namespace sedit;const World w{fake.root.data(),nullptr};
    fake.objects.emplace_back(new uint8_t[0x200]());fake.sizes.push_back(0x200);city127=fake.objects.back().get();
    new_city_common(city127,LastCity,base_slot(w,3));extra_city=[](unsigned b)->uint8_t * {return b==LastCity?city127:nullptr;};
    if(!building_slot(w,LastCity))fake.make(off::BuildingTable,LastCity,0x40);
    uint8_t *b=building_slot(w,LastCity),*a=area_slot(w,19);field<uint8_t>(b,off::BuildingType)=1;field<uint16_t>(b,off::BuildingCell)=static_cast<uint16_t>(centre[19]);field<uint16_t>(b,off::BuildingDurability)=5000;
    for(unsigned h:hex_disc(centre[19],1)) {field<uint8_t>(hex_at(w,h),off::HexTerrain)=TerrainCity;field<uint16_t>(hex_at(w,h),off::HexFacility)=LastCity;}
    a[off::AreaHomeBase]=a[off::AreaInitBase]=LastCity;put_name(city127,off::BaseName,L"정도",4);
    field<uint8_t>(city127,off::BaseCorps)=field<uint8_t>(base_slot(w,3),off::BaseCorps);field<uint16_t>(city127,off::BaseDurabilityCap)=9500;
    field<uint32_t>(city127,off::BaseTroops)=2000;field<uint32_t>(city127,off::BaseGold)=3000;field<uint32_t>(city127,off::BaseFood)=40000;
    field<uint8_t>(b,off::BuildingOwner)=static_cast<uint8_t>(base_force(w,LastCity));
    for(unsigned n:{52u,62u}) {uint8_t *p=person_num(w,n);field<uint8_t>(p,off::PersonCorps)=field<uint8_t>(city127,off::BaseCorps);field<uint16_t>(p,off::PersonHome)=field<uint16_t>(p,off::PersonLocation)=LastCity;}
    settle_world(w);refresh_owners();refresh_links();
}
static void new_city_says(bool ok,const char *what,unsigned n=0) {if(!ok) {printf("MISS press newcity %s %u\n",what,n);++misses;++total_misses;}}
static void press_new_city() {
    using namespace sedit;look(centre[12],46);put_back();const auto had=extra_city;   // the camera of the last menu page: which page comes before is another one in every share
    stand_new_city();origin::take(game_world());remember();touched=false;done_bars.clear();
    new_city_says(base_at(game_world(),LastCity)==city127 && area_city(game_world(),19)==LastCity,"stands");
    for(const Page &p:new_city_pages)if(wanted(p.name))page(p);
    if(!layout_on && wanted("newcity")) {for(unsigned at:{unsigned(off::BaseGold),unsigned(off::BaseFood),unsigned(off::BaseTroops)})new_city_says(new_city_changed.count(at)!=0,"a number of it is pressed, +",at);}
    for(unsigned k:{0u,1u,2u,3u}) {
        menu_cell=centre[19];menu_page_now=k;look(centre[19],46);static const char *const names[4]={"menu_newcity","menu_newcity_kinds","menu_newcity_values","menu_newcity_found"};
        const Page p{names[k],&open_menu};if(wanted(p.name))page(p);
    }
    {   // the most the editor takes (「무한대정도로」), and a new game from the saved text has it
        put_back();const World w=game_world();live_tail(Op{OpKind::BaseFieldSet,LastCity,BaseFieldGold,9999999});live_tail(Op{OpKind::BaseFieldSet,LastCity,BaseFieldFood,9999999});
        const auto rich=[&]{return read_base_field(w,LastCity,BaseFieldGold)==9999999 && read_base_field(w,LastCity,BaseFieldFood)==9999999;};
        new_city_says(rich(),"9,999,999");EditSet set;unsigned skipped=0;const bool read=parse(ops_text(),set,&skipped);put_back();new_city_says(read && !skipped && !rich(),"the text");
        const Counts a=apply_structure(w,set,set.ops.size());new_city_says(!a.refused && rich(),"the new game",a.refused);put_back();
    }
    extra_city=had;
}
static void run() {
    const ULONGLONG t0=GetTickCount64();sheet=nullptr;{wchar_t name[40];swprintf(name,40,L"presses%u.tsv",shard);_wfopen_s(&sheet,name,L"wb");}
    if(sheet)fprintf(sheet,"page\twhere\tid\targ\tabout\ttyped\tops\tbytes\tsession\tmessage\n");
    clock0=1000000000ull;while(!edit::undo.empty())undo_last();edit::reset_current(1);make_map();
    session::base_year=190;session::base_fact=1;
    origin::take(game_world());look(centre[12],46);remember();ring();touched=false;done_bars.clear();
    unsigned turn=0;const auto mine=[&]{const unsigned t=turn++;return t>=from_page && t%shards==shard;};
    for(const Page &p:pages)if(mine() && wanted(p.name))page(p);
    static const struct {const char *name;unsigned area;} places[5]={{"menu_city",5},{"menu_gate",12},{"menu_town",19},{"menu_port",20},{"menu_ground",0}};
    static const char *const names[4]={"","_kinds","_values","_found"};
    for(const auto &pl:places)for(unsigned k:{0u,1u,2u,3u}) {
        if(!pl.area && k)continue;if(k==2 && pl.area!=5 && pl.area!=12)continue;if(!mine())continue;
        menu_cell=pl.area?centre[pl.area]:centre[12]+3*sedit::MapSide+2;menu_page_now=k;look(centre[pl.area?pl.area:12],46);
        const std::string name=std::string(pl.name)+names[k];const Page p{name.c_str(),&open_menu};if(wanted(name))page(p);
    }
    if(mine() && (only.empty() || only.find("newcity")!=std::string::npos))press_new_city();
    put_back();m=Model();if(sheet)fclose(sheet);sheet=nullptr;if(layout_on) {printf("  layout: %u pages, %u rows, %u lie on each other\n",turn,layout_rows,layout_overlaps);return;}
    printf("  ms: back %.0f picture %.0f bytes %.0f draw %.0f replay %.0f undo %.0f\n",spent[0],spent[1],spent[2],spent[3],spent[4],spent[5]);
    printf("  pages: %u\n  presses: %u spots, %u numbers, %u taken back, %u played again, %u wrong, %.1f s\n",turn,pressed,numbers,undone,replayed,wrong,static_cast<double>(GetTickCount64()-t0)/1000);
}
}
