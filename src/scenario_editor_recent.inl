// What was edited last, the find box with its answers, the first screen (edui1227). Included by scenario_editor_screen.inl after scenario_editor_person_card.inl.
// ---- 최근 편집 칸 (user 「최근 수정사항이 네모칸으로 화면어디 10개정도 떠서 그걸 누르면 편집을 이어갈 수 있게 한다던지」): one tile for one thing, however often it is
// changed. A new one comes in on the left, one that is there keeps its place, the one untouched for the longest goes. What 되돌리기 takes back altogether goes too.
namespace recent {
constexpr size_t Tiles=10;
struct One {unsigned about=0;sedit::Op op{};unsigned page=CardMain;int mode=0;unsigned at=0;std::wstring what;};   // at: when it was changed last, in changes
static std::vector<One> list;static unsigned clock_now,shown_rev;
static std::vector<sedit::Op> seen;static unsigned seen_undone,seen_rev,seen_serial,seen_dirty;static bool primed;static std::wstring kept_file;static ULONGLONG looked;
static bool same(const sedit::Op &x,const sedit::Op &y) {return x.kind==y.kind && x.a==y.a && x.b==y.b && x.c==y.c;}
static uint64_t key_of(const sedit::Op &o) {return Hasher().add(u64(static_cast<unsigned>(o.kind))).add(u64(o.a)).add(u64(o.b)).h;}
static unsigned thing_of(const sedit::World &w,const sedit::Op &o) {   // 0 = nothing a tile could open
    using K=sedit::OpKind;
    const auto place=[&](unsigned a) {if(!sedit::area_at(w,a))return 0u;const unsigned b=area_place_base(w,a);return b?about_of(AbBase,b):about_of(AbArea,a);};
    const auto base=[&](unsigned b) {return sedit::base_at(w,b)?about_of(AbBase,b):0u;};
    if(o.kind==K::Terrain || sedit::ground_draw_op(o.kind))return about_of(AbState,static_cast<unsigned>(K::Terrain));
    switch(o.kind) {
    case K::PersonMove:case K::PersonFree:case K::PersonKill:case K::PersonCapture:case K::PersonRevive:case K::PersonHomeSet:case K::PersonFieldSet:case K::PersonRelation:case K::PersonNew:case K::NewForce:
        return sedit::person_num(w,o.a)?about_of(AbPerson,o.a):0u;
    case K::GateFree:case K::GovernorSet:case K::BaseOwner:case K::BaseFieldSet:case K::RiverRule:case K::CityProvince:case K::BaseState:case K::BaseFound:case K::BaseStand:return base(o.a);
    case K::BaseCreate:return base(o.a&0xFFu);
    case K::BaseLink:return base(o.a&0xFFFFu);
    case K::AreaFieldSet:case K::AreaBase:case K::AreaCreate:case K::AreaMove:case K::AreaKind:case K::AreaNeutral:case K::GateTurn:case K::GateAngle:return place(o.a);
    case K::HexArea:return place(o.b);
    case K::AreaLink:return place(o.a&0xFFFFu);
    case K::PlaceName:return o.a&sedit::PlaceBase?base(o.a&~sedit::PlaceBase):place(o.a);
    case K::ForceSet:case K::ForceDiplo:case K::RulerSet:case K::FlagLetter:case K::CouncilRule:case K::RulerMove:case K::ForceShip:case K::ForceForm:case K::TribeDef:case K::ForceDisband:case K::ForceExtinct:case K::ForceAbsorb:
        return sedit::force_alive(w,o.a)?about_of(AbForce,o.a):0u;
    case K::TreasureSet:case K::TreasureOwner:case K::TreasureName:case K::TreasureTrait:return sedit::treasure_at(w,o.a)?about_of(AbTreasure,o.a):0u;
    case K::TraitDef:case K::TraitName:case K::TraitShip:case K::TraitForm:case K::TraitShow:return sedit::trait_at(w,o.a)?about_of(AbTrait,o.a):0u;
    case K::TacticDef:return sedit::tactic_at(w,o.a)?about_of(AbTactic,o.a):0u;
    case K::FormationDef:case K::ShipDef:case K::FormBase:case K::FormMatch:case K::FormFacing:return about_of(AbFormation,o.a);
    case K::GeoDef:return sedit::geo_at(w,o.a)?about_of(AbGeo,o.a):0u;
    case K::ScenicSet:case K::ScenicFound:return sedit::scenic_at(w,o.a)?about_of(AbScenic,o.a):0u;
    case K::BookPlace:return sedit::book_at(w,o.a)?about_of(AbBook,o.a):0u;
    case K::PostTrait:case K::PostSet:return about_of(AbPost,o.a);
    case K::PolicyDef:case K::PolicyTrait:return about_of(AbPolicy,o.a);
    case K::PolicyLevel:return about_of(AbEffect,o.a);
    case K::PrincipleDef:return about_of(AbWay,o.a);
    case K::Text:
        if(sedit::officer_name_text(o.b) || o.b==sedit::TextBio)return sedit::person_num(w,o.a)?about_of(AbPerson,o.a):0u;
        if(sedit::ship_text(o.b))return about_of(AbFormation,o.a);
        if(o.b==sedit::TextNavyDesc)return sedit::force_alive(w,o.a)?about_of(AbForce,o.a):0u;
        if(o.b==sedit::TextTraitDesc)return about_of(AbTrait,o.a);if(o.b==sedit::TextTacticName || o.b==sedit::TextTacticDesc)return about_of(AbTactic,o.a);
        if(o.b==sedit::TextKingdomName || o.b==sedit::TextKingdomDesc)return about_of(AbKingdom,o.a);if(o.b==sedit::TextPolicyName || o.b==sedit::TextPolicyDesc)return about_of(AbPolicy,o.a);
        if(o.b==sedit::TextScenicName)return about_of(AbScenic,o.a);if(o.b==sedit::TextGeoName)return about_of(AbGeo,o.a);
        if(o.b==sedit::TextStateName) {const unsigned g=sedit::state_geo(w,o.a);return g?about_of(AbGeo,g):0u;}
        return 0;
    case K::PerkDef:case K::PaletteDef:case K::CapDef:case K::YearShown:return about_of(AbState,static_cast<unsigned>(o.kind));
    default:return 0;   // 군단 편제, what an edit leaves behind it, what only files and saves carry
    }
}
static std::wstring name_of(const sedit::World &w,unsigned about) {
    const unsigned id=about&0xFFFFFFu;
    switch(about>>24) {
    case AbPerson:return person_name(w,id);case AbBase:return base_name(w,id);case AbArea:return area_label(w,id);case AbForce:return force_name(w,id);
    case AbTrait:return slot_name(w,sedit::FieldTrait,id);case AbTactic:return slot_name(w,sedit::FieldTactic,id);case AbTreasure:return treasure_label(w,id);case AbFormation:return ship_name(w,id);
    case AbGeo:return sedit::geo_name(w,id);case AbPost:return table_name(w,sedit::PostTable,id,sedit::MaxPost);case AbPolicy:return sedit::policy_title(w,id);case AbEffect:return effect_word(w,id);
    case AbWay:return sedit::names::principle(id);case AbKingdom:return kingdom_word(w,id);case AbScenic:return sedit::scenic_name(w,id);case AbBook:return book_name(w,id);
    default:break;
    }
    switch(static_cast<sedit::OpKind>(id)) {case sedit::OpKind::Terrain:return L"지형";case sedit::OpKind::PerkDef:return L"교역";case sedit::OpKind::PaletteDef:return L"세력 색";case sedit::OpKind::CapDef:return L"규모별 상한";default:return L"연도 표시";}
}
static std::wstring word_of(const sedit::World &w,const sedit::Op &o,unsigned about) {   // 「통솔 95」: what was changed last, as it stands now
    if(about==about_of(AbState,static_cast<unsigned>(sedit::OpKind::Terrain))) {size_t n=0;for(const sedit::Op &x:edit::current.ops)n+=x.kind==sedit::OpKind::Terrain;return n?std::to_wstring(n)+L"칸":std::wstring(L"모양·무늬");}
    if(about>>24==AbState)return L"고침";
    if(o.kind==sedit::OpKind::PlaceName)return L"이름";if(o.kind==sedit::OpKind::PersonNew)return L"새 무장";
    Change c{};change_of(w,o,c);const size_t dot=c.what.find(L" · ");std::wstring s=dot==std::wstring::npos?std::wstring():c.what.substr(dot+3);
    if(s.empty())return c.now.empty()?std::wstring(L"고침"):c.now;
    return c.now.empty()?s:c.now.compare(0,s.size()+1,s+L" ")==0?c.now:s+L" "+c.now;   // 「주인 하후돈」, not 「주인 주인 ..」
}
static void touch(const sedit::World &w,unsigned about,const sedit::Op &o) {
    One *e=nullptr;for(One &x:list)if(x.about==about)e=&x;
    if(!e) {
        if(list.size()>=Tiles) {size_t old=0;for(size_t i=1;i<list.size();++i)if(list[i].at<list[old].at)old=i;list.erase(list.begin()+static_cast<std::ptrdiff_t>(old));}
        list.insert(list.begin(),One());e=&list.front();e->about=about;
    }
    e->op=o;e->at=++clock_now;e->mode=ui_mode();e->page=about>>24==AbPerson && m.person==static_cast<int>(about&0xFFFFFFu)?m.page:static_cast<unsigned>(CardMain);e->what=word_of(w,o,about);++shown_rev;
}
static void refresh(const sedit::World &w) {   // after 되돌리기 or at the start: what no edit is left of goes, the words are read again
    if(list.empty())return;
    std::map<unsigned,sedit::Op> last;std::map<uint64_t,sedit::Op> kept;std::vector<uint64_t> asked;for(const One &e:list)asked.push_back(key_of(e.op));
    for(const sedit::Op &o:edit::current.ops) {
        const unsigned t=thing_of(w,o);if(!t)continue;bool any=false;for(const One &e:list)any=any || e.about==t;if(!any)continue;
        last[t]=o;const uint64_t k=key_of(o);if(std::find(asked.begin(),asked.end(),k)!=asked.end())kept[k]=o;
    }
    for(size_t i=list.size();i-->0;) {
        One &e=list[i];const auto l=last.find(e.about);if(l==last.end()) {list.erase(list.begin()+static_cast<std::ptrdiff_t>(i));continue;}
        const auto k=kept.find(key_of(e.op));e.op=k!=kept.end()?k->second:l->second;e.what=word_of(w,e.op,e.about);
    }
    ++shown_rev;
}
static void note(const sedit::World &w) {   // what differs between the edits as they were and as they are
    const std::vector<sedit::Op> &now=edit::current.ops;const size_t a=seen.size(),b=now.size();size_t p=0,q=0;
    while(p<a && p<b && same(seen[p],now[p]))++p;while(q<a-p && q<b-p && same(seen[a-1-q],now[b-1-q]))++q;
    if(p==a && p==b)return;
    std::unordered_map<uint64_t,uint32_t> had;had.reserve(a-q-p);for(size_t i=p;i<a-q;++i)had[key_of(seen[i])]=seen[i].c;
    std::vector<std::pair<unsigned,sedit::Op>> things;bool ground=false;for(size_t i=p;i<b-q;++i)ground=ground || now[i].kind==sedit::OpKind::Terrain;
    for(size_t i=p;i<b-q && things.size()<3;++i)if(now[i].kind==sedit::OpKind::PersonNew && !had.count(key_of(now[i])))if(const unsigned t=thing_of(w,now[i]))things.push_back({t,now[i]});   // who came is meant, not the traits that came with him
    for(size_t i=p;i<b-q;++i) {
        const sedit::Op &o=now[i];if(ground && o.kind==sedit::OpKind::HexArea)continue;   // the area a painted cell joins
        const auto was=had.find(key_of(o));if(was!=had.end() && was->second==o.c)continue;
        const unsigned t=thing_of(w,o);if(!t)continue;
        size_t k=0;while(k<things.size() && things[k].first!=t)++k;
        if(k==things.size()) {if(things.size()<3)things.push_back({t,o});}   // many at once (a preset, a whole city moved): three of them, the rest is under 「모두」
        else if(things[k].second.kind!=sedit::OpKind::PersonNew)things[k].second=o;
    }
    for(size_t k=things.size();k-->0;)touch(w,things[k].first,things[k].second);
}
// Kept on this PC beside the other things of the screen (view.txt), for the scenario's file; the scenario itself does not carry it.
static std::string mark() {char s[40];sprintf_s(s,"recent %016llx ",static_cast<unsigned long long>(Hasher().add(session::file).h));return s;}
static void drop_kept() {const std::string head=mark();view::other.erase(std::remove_if(view::other.begin(),view::other.end(),[&](const std::string &l) {return l.compare(0,head.size(),head)==0;}),view::other.end());}
static void store() {
    view::load();drop_kept();const std::string head=mark();
    for(const One &e:list)view::other.push_back(head+std::to_string(e.about)+" "+std::to_string(static_cast<unsigned>(e.op.kind))+" "+std::to_string(e.op.a)+" "+std::to_string(e.op.b)+" "+std::to_string(e.page)+" "+std::to_string(e.mode)+" "+std::to_string(e.at));
    if(view::other.size()>300)view::other.erase(view::other.begin(),view::other.end()-300);   // the scenarios saved the longest ago go first
    view::save();
}
static void start(const sedit::World &w) {
    list.clear();clock_now=0;view::load();
    if(!session::file.empty()) {
        const std::string head=mark();
        for(const std::string &l:view::other)if(l.compare(0,head.size(),head)==0) {
            One e;unsigned kind=0;if(sscanf_s(l.c_str()+head.size(),"%u %u %u %u %u %d %u",&e.about,&kind,&e.op.a,&e.op.b,&e.page,&e.mode,&e.at)!=7 || !kind || kind>static_cast<unsigned>(sedit::OpKindLast) || e.page>5 || list.size()>=Tiles)continue;
            e.op.kind=static_cast<sedit::OpKind>(kind);clock_now=std::max(clock_now,e.at);list.push_back(e);
        }
        refresh(w);
    }
    seen=edit::current.ops;seen_undone=edit::undone;kept_file=session::file;primed=true;seen_dirty=edit::dirty;++shown_rev;
}
static void follow(const sedit::World &w,ULONGLONG now) {   // once a frame
    if(!primed) {start(w);return;}
    if(session::blocked || (edit::stroke_open && now-looked<250))return;   // a brush stroke: four times a second
    if(seen_rev==rev && seen_serial==edit::change_serial && seen_undone==edit::undone && seen_dirty==edit::dirty && kept_file==session::file && seen.size()==edit::current.ops.size())return;
    const bool saved=!session::file.empty() && !edit::dirty && (seen_dirty || kept_file!=session::file);
    looked=now;seen_rev=rev;seen_serial=edit::change_serial;seen_dirty=edit::dirty;kept_file=session::file;
    const std::vector<sedit::Op> &ops=edit::current.ops;
    if(ops.size()!=seen.size() || (!ops.empty() && memcmp(ops.data(),seen.data(),ops.size()*sizeof(sedit::Op)))) {if(seen_undone!=edit::undone)refresh(w);else note(w);seen=ops;}
    seen_undone=edit::undone;if(saved)store();
}
static bool open_now(const One &e) {   // what the window shows
    const int mode=ui_mode(),id=static_cast<int>(e.about&0xFFFFFFu);
    switch(e.about>>24) {
    case AbPerson:return m.person==id && (mode==ModeOfficers || mode==ModeTable) && !m.home;
    case AbBase:return (mode==ModeOfficers || places_on()) && m.base_detail==static_cast<unsigned>(id) && m.person<0 && !m.people_all && !m.home;
    case AbArea:return ((mode==ModeOfficers || places_on()) && m.place_sel==static_cast<unsigned>(id) && m.person<0) || (mode==ModeArea && m.area==static_cast<unsigned>(id));
    case AbForce:return mode==ModeData && m.tab==TabForce && m.force_open && m.force_a==id;
    case AbTrait:return mode==ModeData && m.tab==TabTrait && m.trait==static_cast<unsigned>(id);
    case AbTactic:return mode==ModeData && m.tab==TabTactic && m.tactic==static_cast<unsigned>(id);
    case AbTreasure:return mode==ModeData && m.tab==TabTreasure && m.treasure==static_cast<unsigned>(id);
    case AbFormation:return mode==ModeForm && m.formation==static_cast<unsigned>(id);
    case AbState:return mode==ModeGround && id==static_cast<int>(sedit::OpKind::Terrain);
    default:return false;
    }
}
static void go(size_t i) {   // where it was changed last, with the same row open
    if(i>=list.size())return;const One e=list[i];const sedit::World w=game_world();const unsigned id=e.about&0xFFFFFFu;
    if(m.text_field)end_text(true);m.home=false;m.copy_pick=CopyNone;m.card_pick=PickNone;
    if(places_on() && (e.about>>24==AbBase?sedit::base_at(w,id)!=nullptr:e.about>>24==AbArea && place_here(w,id))) {places_choose(e.about>>24==AbBase?base_area_of(w,id):id);return;}   // the table stays
    switch(e.about>>24) {
    case AbPerson:
        if(!sedit::person_num(w,id))return;
        if(ui_mode()==ModeTable && !m.t_kind) {for(const unsigned n:table_chosen())table_mark(n,false);table_mark(id,true);++m.t_sel_serial;table_settle();reveal[LTable]=static_cast<int>(id);}   // the table stays
        else go_person(w,id);
        m.page=e.page;break;
    case AbBase:if(!sedit::base_at(w,id))return;if(e.mode==ModeArea)go_area(w,base_area_of(w,id));else go_base(w,id);break;
    case AbArea:if(!sedit::area_at(w,id))return;if(e.mode==ModeOfficers && town_kind(sedit::area_kind_now(w,id))) {set_tab(TabBase);choose_town(id);look_at(area_centre(w,id));}else go_area(w,id);break;
    case AbKingdom:set_tab(TabForce);m.force_mode=FmKingdoms;m.kingdom=id;break;
    default: {Change c{};c.kind=e.op.kind;c.a=e.op.a;c.b=e.op.b;change_of(w,e.op,c);if(e.op.kind==sedit::OpKind::YearShown)set_tab(TabInfo);else change_go(w,c);}
    }
    session::say(L"「"+name_of(w,e.about)+L"」을(를) 고치던 자리입니다.");
}
static size_t latest() {size_t k=0;for(size_t i=1;i<list.size();++i)if(list[i].at>list[k].at)k=i;return k;}
static uint32_t kind_colour(unsigned about) {
    switch(about>>24) {
    case AbPerson:return tone::KindPerson;case AbBase:return tone::KindCity;case AbForce:case AbKingdom:case AbPolicy:case AbEffect:case AbWay:case AbPost:return tone::KindForce;
    case AbTreasure:case AbScenic:case AbBook:return tone::KindItem;case AbTrait:case AbTactic:return tone::KindTrait;
    case AbArea: {const sedit::World w=game_world();return town_kind(sedit::area_kind_now(w,about&0xFFFFFFu))?tone::KindCity:tone::KindLand;}
    default:return tone::KindLand;
    }
}
}
// ---- pictures of the kinds
static void star_picture(double x,double y,double size,uint32_t c) {std::vector<ShapePoint> v;for(unsigned k=0;k<10;++k) {const double a=-1.5707963267948966+k*0.6283185307179586,r=size*(k&1?0.21:0.5);v.push_back({x+size/2+r*std::cos(a),y+size*0.53+r*std::sin(a)});}poly(v,c);}
static void plus_picture(double x,double y,double size,uint32_t c) {const double t=size*0.2;gfx::fill(x+size*0.12,y+(size-t)/2,size*0.76,t,c);gfx::fill(x+(size-t)/2,y+size*0.12,t,size*0.76,c);}
static void kind_picture(const sedit::World &w,unsigned about,double x,double y,double size,uint32_t c) {
    const unsigned id=about&0xFFFFFFu;
    switch(about>>24) {
    case AbPerson:if(uint8_t *p=sedit::person_num(w,id))draw_face(p,x,y,size,tone::GoldDim);return;
    case AbForce:flag_box(w,x,y,size,id);return;
    case AbBase:draw_icon(sedit::city_number(id)?editor_icons::Castle:editor_icons::Gate,x,y,size,c);return;
    case AbArea: {const unsigned k=sedit::area_kind_now(w,id);draw_icon(k==sedit::TerrainPort?editor_icons::Port:k==sedit::TerrainTown?editor_icons::Village:editor_icons::Hex,x,y,size,c);return;}
    case AbTrait:star_picture(x,y,size,c);return;
    case AbTactic:draw_icon(editor_icons::Scroll,x,y,size,c);return;
    case AbTreasure:draw_icon(editor_icons::Gem,x,y,size,c);return;
    case AbScenic:draw_icon(editor_icons::Pavilion,x,y,size,c);return;case AbBook:draw_icon(editor_icons::BookIcon,x,y,size,c);return;
    case AbFormation:draw_icon(editor_icons::Helmet,x,y,size,c);return;
    case AbState:draw_icon(id==static_cast<unsigned>(sedit::OpKind::Terrain)?editor_icons::Mountain:editor_icons::Scroll,x,y,size,c);return;
    default:draw_icon(editor_icons::Banner,x,y,size,c);
    }
}
constexpr double RecentH=92;
static bool recent_shown() {return !session::blocked && (!recent::list.empty() || ui_mode()==ModeTable || ui_mode()==ModeForm);}   // the table keeps its place whether something was edited or not
static void recent_go(size_t i) {recent::go(i);}
static void recent_surface(const sedit::World &w,int bw) {
    using namespace gfx;
    if(!recent_shown()) {hide_surface(SurfRecent);return;}
    Hasher k;k.add(u64(recent::shown_rev)).add(u64(edit::undo.size())).add(u64(edit::dirty)).add(u64(m.tab==TabChanges && ui_mode()==ModeData));
    for(const recent::One &e:recent::list) {k.add(u64(e.about)).add(u64(recent::open_now(e))).add(e.what);if(e.about>>24==AbPerson)if(uint8_t *p=sedit::person_num(w,e.about&0xFFFFFFu))k.add(u64(face_of(p))).add(u64(faces_read::get(face_of(p))!=nullptr));}
    put_surface(SurfRecent,920,RecentH,(bw-X(920))/2,X(86),k,[&] {
        if(recent::list.empty()) {text(20,8,880,38,L"고친 것이 여기에 차례로 쌓입니다.",FBody,tone::Text,DT_CENTER);text(20,44,880,32,L"칸을 누르면 고치던 자리로 바로 갑니다.",FSmall,tone::Muted,DT_CENTER);return;}
        for(size_t i=0;i<recent::Tiles;++i) {
            const double x=8+static_cast<double>(i)*86,y=7;
            if(i>=recent::list.size()) {fill(x,y,81,78,tone::PaperLow);frame(x,y,81,78,tone::Strip);continue;}
            const recent::One &e=recent::list[i];const bool on=recent::open_now(e),hv=hovering(HRecent,static_cast<unsigned>(i));const uint32_t kind=recent::kind_colour(e.about);
            if(on)shade(x,y,81,78,tone::On,tone::On2);else fill(x,y,81,78,hv?tone::RowSel:tone::Row);
            frame(x,y,81,78,on?tone::OnEdge:hv?tone::White:tone::GoldDim,on || hv?2:1);fill(x,y,81,4,kind);
            kind_picture(w,e.about,x+23.5,y+7,34,on?tone::OnInk:kind);
            fit_text(x+2,y+39,77,20,recent::name_of(w,e.about),FSmall,on?tone::OnInk:tone::Text,DT_CENTER);
            fit_text(x+2,y+58,77,19,e.what,FTiny,on?tone::OnInk:tone::Muted,DT_CENTER);
            if(e.about>>24==AbPerson && std::find(made_now.begin(),made_now.end(),e.about&0xFFFFFFu)!=made_now.end()) {fill(x+60,y+6,19,19,tone::Made);frame(x+60,y+6,19,19,tone::MadeEdge);text(x+60,y+6,19,19,L"새",FTiny,tone::MadeInk,DT_CENTER);}
            hot(x,y,81,78,HRecent,static_cast<unsigned>(i));if(on)chosen_spot(HRecent,static_cast<unsigned>(i));
        }
        const bool all=m.tab==TabChanges && ui_mode()==ModeData;button(868,7,44,78,L"",HRecent,static_cast<unsigned>(recent::Tiles),true,all);
        const uint32_t ink=all?tone::OnInk:tone::Ink;text(868,22,44,22,L"모두",FSmall,ink,DT_CENTER);text(868,46,44,22,all?L"▲":L"▼",FSmall,ink,DT_CENTER);
    });
}
// ---- 찾기: the box stands on the screen all the time; its answers hang under it
constexpr int FindBase=1<<16,FindArea=2<<16,FindForce=3<<16,FindTrait=4<<16,FindTactic=5<<16,FindItem=6<<16,FindScenic=7<<16,FindBook=8<<16,FindForm=9<<16;
static void find_things(const sedit::World &w,std::vector<Row> &rows) {   // beside the places and the officers (find_rows)
    const auto add=[&](const std::wstring &name,const wchar_t *right,int value,uint32_t band) {if(name.empty())return;Row r;r.text=name;r.right=right;r.value=value;r.order=static_cast<unsigned>(value);r.band=band;rows.push_back(r);};
    for(unsigned f=1;f<=sedit::MaxForce;++f)if(sedit::force_alive(w,f))add(force_name(w,f),L"세력",FindForce|static_cast<int>(f),tone::KindForce);
    for(unsigned t=1;t<=sedit::last_trait();++t)add(table_name(w,sedit::off::TraitTable,t,sedit::last_trait()),L"개성",FindTrait|static_cast<int>(t),tone::KindTrait);
    for(unsigned t=1;t<=sedit::last_tactic();t=sedit::next_tactic(t))if(sedit::tactic_at(w,t))add(table_name(w,sedit::off::TacticTable,t,sedit::last_tactic()),L"전법",FindTactic|static_cast<int>(t),tone::TacticEdge);
    for(unsigned t=1;t<=sedit::MaxTreasure;++t)if(sedit::treasure_at(w,t))add(sedit::treasure_name(w,t),L"명품",FindItem|static_cast<int>(t),tone::KindItem);
    for(unsigned k=1;k<=sedit::MaxScenic;++k)if(sedit::scenic_at(w,k))add(sedit::scenic_name(w,k),L"명승지",FindScenic|static_cast<int>(k),tone::KindItem);
    for(unsigned k=1;k<=sedit::MaxHiddenBook;++k)if(sedit::book_at(w,k))add(book_name(w,k),L"전법서",FindBook|static_cast<int>(k),tone::KindItem);
    for(const unsigned n:form_order(w,true)) {add(ship_name(w,n),sedit::own_form(n)?L"내가 만든 진형":sedit::ship_number(n)?L"배":L"진형",FindForm|static_cast<int>(n),tone::Accent);if(!rows.empty() && rows.back().value==(FindForm|static_cast<int>(n)))rows.back().key=rows.back().text+L" "+form_first(w,n);}   // edui1228: by the name it had before, too
}
static bool find_thing_go(const sedit::World &w,int value) {   // true = one of these
    const unsigned id=static_cast<unsigned>(value)%(1u<<16);
    switch(static_cast<unsigned>(value)-id) {
    case FindForce:set_tab(TabForce);m.force_a=static_cast<int>(id);m.force_open=true;reveal[LForce2]=static_cast<int>(id);return true;
    case FindTrait:set_tab(TabTrait);m.trait=id;return true;
    case FindTactic:set_tab(TabTactic);m.tactic=id;return true;
    case FindItem:set_tab(TabTreasure);m.treasure=id;return true;
    case FindScenic:go_search(SkScenic,id);return true;
    case FindBook:go_search(SkBook,id);return true;
    case FindForm:set_tab(TabFormation);if(form_here(w,id)) {form_leave();m.formation=id;reveal[LFormList]=static_cast<int>(id);}return true;
    default:(void)w;return false;
    }
}
static void hits_surface(const sedit::World &w,int at,const std::wstring &comp) {
    using namespace gfx;
    if(!m.hits || session::blocked) {hide_surface(SurfHits);bars[LFind].on=false;return;}
    const std::wstring comp_was=comp_now;comp_now=comp;const std::wstring asked=query_of(LFind);comp_now=comp_was;
    static std::vector<Row> rows;static uint64_t key;const uint64_t now=Hasher().add(asked).add(u64(edit::current.ops.size())).add(u64(edit::undo.size())).add(u64(edit::dirty)).add(u64(people_epoch)).add(u64(reinterpret_cast<uintptr_t>(w.root))).h;
    if(now!=key) {key=now;rows.clear();if(!asked.empty()) {comp_now=comp;find_rows(w,rows);comp_now=comp_was;}}
    constexpr int Most=14;const int seen=std::max(1,std::min(Most,static_cast<int>(rows.size())));const double list_h=asked.empty()?0:rows.empty()?50:seen*RowH+4.0,high=8+list_h+(list_h>0?4:0)+(asked.empty()?48:26)+4;
    static Bar kept;Hasher k;k.add(now).add(u64(static_cast<uint32_t>(scroll[LFind]))).add(u64(rows.size())).add(u64(static_cast<uint32_t>(reveal[LFind])));
    put_surface(SurfHits,TopW,high,at,X(84),k,[&] {
        double y=8;if(list_h>0) {bars[LFind].on=false;list_box(LFind,8,y,TopW-16,list_h,rows,L"맞는 이름이 없습니다.");kept=bars[LFind];y+=list_h+4;}
        else {row_values[LFind].clear();kept.on=false;para(12,y,TopW-24,48,L"무장, 성, 관문, 항구, 마을, 세력, 개성, 전법, 명품, 진형을 이름으로 찾습니다. 초성만 써도 됩니다.",FSmall,tone::Muted);return;}
        text(12,y,TopW-24,24,rows.empty()?std::wstring(L"다른 글자로 찾아보세요."):std::to_wstring(rows.size())+L"개 · Enter = 첫째 줄 · 무장은 지도로 끌어 놓아도 됩니다",FTiny,tone::Muted);
    });
    bars[LFind]=kept;   // a drawing of the panel puts every bar off
}
static void find_open() {start_text(TfSearch,LFind,0);m.hits=true;}
static void find_box(double x,double y,double w,double h) {
    const bool has=!search[LFind].empty() || editing_field(TfSearch,LFind);text_box(x,y,has?w-h-4:w,h,TfSearch,LFind,search[LFind],L"무엇이든 찾기 (Ctrl+F)");if(has)button(x+w-h,y,h,h,L"×",HClear,LFind);
}
static unsigned about_area(const sedit::World &w,unsigned about) {   // where on the map it is, 0 = nowhere
    const unsigned id=about&0xFFFFFFu;
    if(about>>24==AbPerson) {uint8_t *p=sedit::person_num(w,id);const unsigned b=p?place_of(w,p):0u;return b?base_area_of(w,b):0u;}
    return about>>24==AbBase?base_area_of(w,id):about>>24==AbArea && sedit::area_at(w,id)?id:0u;
}
static unsigned pointed_area(const sedit::World &w) {
    if(const uint64_t h=hover_on(static_cast<LONG>(SurfRecent))) {const unsigned i=static_cast<unsigned>(h);return h>>32==HRecent && i<recent::list.size()?about_area(w,recent::list[i].about):0u;}
    const uint64_t h=hover_on(static_cast<LONG>(SurfHits));const unsigned i=static_cast<unsigned>(h)&65535u;
    if(h>>32!=HRow || static_cast<unsigned>(h)>>16!=LFind || i>=row_values[LFind].size())return 0;
    const unsigned v=static_cast<unsigned>(row_values[LFind][i]),id=v&0xFFFFu;return v>>16==0?about_area(w,about_of(AbPerson,id)):v>>16==1?about_area(w,about_of(AbBase,id)):v>>16==2?about_area(w,about_of(AbArea,id)):0u;
}
// ---- 처음 화면: six ways in, what the colours mean, and the last thing again
struct HomeCard {const wchar_t *name,*line;int picture;uint32_t band,ink;};   // picture: an icon, -1 a plus, -2 a star
static const HomeCard home_cards[6]={
    {L"새 무장 만들기",L"본뜰 무장과 이름을 정하면\n고른 성에 생깁니다.",-1,tone::KindPerson,rgb24(0x5B,0x3A,0x9E)},
    {L"무장 고치기",L"이름, 얼굴, 능력, 개성, 관계를\n한 카드에서 고칩니다.",editor_icons::Helmet,tone::KindPerson,rgb24(0x5B,0x3A,0x9E)},
    {L"성과 관문 고치기",L"이름, 주인, 병사, 내구를 고칩니다.\n마을과 항구도 여기서 고칩니다.",editor_icons::Castle,tone::KindCity,rgb24(0x1E,0x5F,0x7A)},
    {L"땅과 영역",L"지도에 지형을 칠합니다.\n영역은 위의 「영역」에서 넓힙니다.",editor_icons::Mountain,tone::KindLand,rgb24(0x2F,0x6B,0x1E)},
    {L"세력과 깃발",L"군주, 색, 외교, 시정을 고치고\n깃발을 성에 꽂습니다.",editor_icons::Banner,tone::KindForce,rgb24(0xA0,0x2C,0x4E)},
    {L"개성과 전법",L"이름, 효과, 그림을 고치고\n새로 만듭니다.",-2,tone::KindTrait,rgb24(0x0F,0x5C,0x66)}};
constexpr double HomeW=1000,HomeH=590;
static void home_surface(const sedit::World &w,int bw) {
    using namespace gfx;
    if(!m.home || session::blocked) {hide_surface(SurfHome);return;}
    const std::wstring last=recent::list.empty()?std::wstring():recent::name_of(w,recent::list[recent::latest()].about);
    put_surface(SurfHome,HomeW,HomeH,(bw-X(HomeW))/2,X(200),Hasher().add(last),[&] {
        text(24,14,952,44,L"무엇을 고칠까요?",FTitle,tone::Title,DT_CENTER);
        text(24,56,952,26,L"하나를 고르면 그 화면이 열립니다. 지도의 성이나 관문을 바로 눌러도 됩니다. 왼쪽 위의 「처음 화면」을 누르면 다시 옵니다.",FSmall,tone::Muted,DT_CENTER);
        for(unsigned i=0;i<6;++i) {
            const HomeCard &c=home_cards[i];const double x=24+(i%3)*320.0,y=96+(i/3)*190.0,wide=312,high=182;const bool hv=hovering(HHomeCard,i);
            if(hv) {fill(x,y,wide,high,tone::PlateHot);frame(x,y,wide,high,tone::White,2);}else plate(x,y,wide,high,tone::Plate,tone::Plate2,tone::PlateEdge);
            fill(x,y,wide,6,c.band);
            if(c.picture>=0)draw_icon(static_cast<unsigned>(c.picture),x+122,y+16,68,c.ink);else if(c.picture==-2)star_picture(x+122,y+14,68,c.ink);else plus_picture(x+124,y+18,64,c.ink);
            text(x+8,y+88,wide-16,34,c.name,FHead,tone::Ink,DT_CENTER);
            {const std::wstring l=c.line;const size_t cut=l.find(L'\n');text(x+8,y+124,wide-16,24,l.substr(0,cut),FSmall,tone::BoxHint,DT_CENTER);text(x+8,y+148,wide-16,24,l.substr(cut+1),FSmall,tone::BoxHint,DT_CENTER);}
            hot(x,y,wide,high,HHomeCard,i);
        }
        const double y=486;   // the colours
        const auto sample=[&](double x,double wide,const wchar_t *in,const wchar_t *means,int which) {
            if(which==0)plate(x,y,wide,28,tone::Plate,tone::Plate2,tone::PlateEdge);else if(which==1)white_box(x,y,wide,28,false);else if(which==2)plate(x,y,wide,28,tone::On,tone::On2,tone::OnEdge);else plate(x,y,wide,28,tone::Go,tone::Go2,tone::GoEdge);
            text(x,y,wide,28,in,FSmall,which==2?tone::OnInk:which==3?tone::GoInk:which==1?tone::BoxInk:tone::Ink,DT_CENTER);text(x+wide+8,y,150,28,means,FSmall,tone::Text);
        };
        sample(24,84,L"상아색",L"누르는 것",0);sample(264,84,L"123",L"써넣는 것",1);sample(504,84,L"주홍",L"지금 고른 것",2);sample(744,84,L"노랑",L"다음에 할 일",3);
        if(last.empty())button(344,534,312,40,L"바로 지도로",HHomeCard,7);
        else {button(184,534,312,40,L"이어서 고치기: "+last,HHomeCard,6,true,false,SPrimary);button(504,534,312,40,L"바로 지도로",HHomeCard,7);}
    });
}
static void home_first() {m.home=new_ui && !session::blocked;++rev;}   // a sitting begins
static void home_open() {if(!new_ui || session::blocked)return;set_tab(TabBase);choose_base(0);m.people_all=false;m.home=true;m.hits=false;}
static void home_go(unsigned i) {
    m.home=false;const sedit::World w=game_world();
    switch(i) {
    case 0:set_tab(TabBase);choose_base(0);make_open(w);return;
    case 1:set_tab(TabBase);m.people_all=true;close_person();session::say(L"이름을 누르면 카드가 열립니다. 지도의 성으로 끌면 그 성에 들어갑니다.");return;
    case 2:set_tab(TabBase);choose_base(0);session::say(L"지도의 성이나 관문을 누르세요. 마을과 항구도 누를 수 있습니다.");return;
    case 3:set_tab(TabTerrain);return;
    case 4:set_tab(TabForce);return;
    case 5:set_tab(TabTrait);session::say(L"전법은 오른쪽 위 「자료」에 있습니다.");return;
    case 6:recent::go(recent::latest());return;
    default:return;
    }
}
// What a press outside the answers or the first screen closes. Called before the press is taken.
static void overlays_press(const Event &e) {
    const unsigned lid=e.id==HRow || e.id==HScroll || e.id==HCycle?e.arg>>16:e.id==HList || e.id==HBar || e.id==HClear?e.arg:static_cast<unsigned>(ListCount);
    const bool box=e.id==HName && e.arg==((static_cast<unsigned>(TfSearch)<<8)|LFind);
    if(box)m.hits=true;else if(m.hits && lid!=LFind)m.hits=false;
    if(m.home && (e.id==HTab || e.id==HChip || e.id==HMore || e.id==HIssue || e.id==HLabel || e.id==HWall || (e.id==HName && (e.arg>>8)==TfPlace) || (e.id==HAct && (e.arg==ActTable || e.arg==ActPlatePeople || e.arg==ActPlateLand || e.arg==ActOwnerPick || e.arg==ActHomes || e.arg==ActNames || e.arg==ActPlateOpen))))m.home=false;
}
