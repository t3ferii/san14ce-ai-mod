// What is held with the mouse and where it can be let go (edui1227, DESIGN 8): an officer from every face, the flag of a force, a 개성, a 전법 or a 명품 of the open card. What letting go
// does stands beside the cursor and in the line below before it is done; every one of them can be done with presses too. Then the faces that stand on the map: whom the open officer
// is bound to, and who is being made. Included by scenario_editor_screen.inl after scenario_editor_recent.inl.
enum GrabKind:unsigned {GrabNone=0,GrabTrait,GrabTactic,GrabItem,GrabFlag};
constexpr unsigned DragCard=2u<<16;   // m.drag_from: the large face of the card
struct Bond {unsigned n=0,base=0,kind=0;};   // kind: 0 family, 1 의형제, 2 친애, 3 혐오
static const uint32_t bond_ink[4]={rgb24(0xBF,0xD7,0xFF),rgb24(0xFF,0xD1,0x66),rgb24(0x86,0xDD,0x9A),rgb24(0xFF,0x8A,0x6B)};
static void press(const Event &e,ULONGLONG now);
static uint64_t pointed_spot() {   // id << 32 | arg of what is under the cursor, on the panel, a surface or the map
    return static_cast<uint64_t>(InterlockedCompareExchange64(&hover_key,0,0));
}
static bool on_the_map() {return !InterlockedCompareExchange(&over_panel,0,0) || InterlockedCompareExchange(&over_surface,0,0)==OverChip;}
static unsigned drop_base(const sedit::World &w) {   // the base that gets it, as EvRelease will tell it
    if(!on_the_map())return 0;
    if(InterlockedCompareExchange(&over_surface,0,0)==OverChip) {
        const unsigned key=static_cast<unsigned>(InterlockedCompareExchange(&over_chip,0,0)),pl=key&PlacePart;
        if(key>=PlNumbers && key<PlFace) {if(!(pl&PlaceTown))return pl;const unsigned a=pl&(PlaceTown-1),own=area_place_base(w,a);return own?own:area_home_base(w,a);}
    }
    const unsigned hex=hovered_hex();return hex<sedit::HexCount?base_pick(hex):0u;
}
static unsigned officer_of_spot(unsigned id,unsigned arg) {   // whose face, tile or row it is
    if(id==HFace)return arg;
    if(id==HRecent)return arg<recent::list.size() && recent::list[arg].about>>24==AbPerson?recent::list[arg].about&0xFFFFFFu:0u;
    if(id==HRow) {const unsigned lid=arg>>16,i=arg&65535u;if((lid==LPeople || lid==LBaseOfficers) && i<row_values[lid].size())return static_cast<unsigned>(std::max(0,row_values[lid][i]));}
    return 0;
}
static std::wstring base_words(const sedit::World &w,unsigned b) {return L"「"+base_name(w,b)+L"」";}
static std::wstring rel_word(unsigned k) {static const wchar_t *const family[4]={L"부친",L"모친",L"배우자",L"의형제"};return k<8?L"친애":k<16?L"혐오":family[(k-sedit::RelFather)&3u];}
// ---- 깃발
static bool last_of_force(const sedit::World &w,unsigned b) {   // with the gates that go along (sedit::apply_base_owner)
    const unsigned f=sedit::base_force(w,b);if(!f)return false;
    std::vector<unsigned> gates;if(sedit::city_number(b))gates=sedit::city_gates(w,b);
    for(unsigned x=1;x<=sedit::LastCity;x=sedit::next_base(x))if(x!=b && sedit::base_force(w,x)==f && (std::find(gates.begin(),gates.end(),x)==gates.end() || sedit::base_holds_leader(w,x)))return false;
    return true;
}
static std::wstring flag_words(const sedit::World &w,unsigned f,unsigned b) {
    const std::wstring flag=L"「"+force_name(w,f)+L"」의 깃발";if(!b)return flag+L" → 성·관문에 꽂으세요";
    const unsigned from=sedit::base_force(w,b);if(from==f)return base_words(w,b)+L" · 이미 이 세력의 거점입니다";
    if(from && last_of_force(w,b))return base_words(w,b)+L" · 「"+force_name(w,from)+L"」의 마지막 거점이라 넘길 수 없습니다";
    unsigned ruler_to=0;const bool moves=sedit::empty_base_check(w,b,ruler_to)==sedit::EmptyRulerHome && ruler_to;uint8_t *ruler=from?sedit::force_ruler(w,from):nullptr;
    const unsigned to=moves?ruler_to:ruler?sedit::field<uint16_t>(ruler,sedit::off::PersonHome):0u;unsigned many=0;
    if(from)sedit::each_person(w,[&](unsigned,uint8_t *p) {const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);if(st>sedit::StRuler && st<=sedit::StPlain && sedit::person_force_of(w,p)==from)many+=sedit::field<uint16_t>(p,sedit::off::PersonHome)==b || sedit::field<uint16_t>(p,sedit::off::PersonLocation)==b;});
    std::wstring s=flag+L" → "+base_words(w,b)+L"에 꽂기";
    if(moves)s+=many?L" (군주와 무장 "+std::to_wstring(many)+L"명은 "+base_words(w,to)+L"(으)로 갑니다)":L" (군주는 "+base_words(w,to)+L"(으)로 갑니다)";
    else if(many && to)s+=L" (무장 "+std::to_wstring(many)+L"명은 "+base_words(w,to)+L"(으)로 갑니다)";
    return s;
}
// ---- 무장
static std::wstring officer_words(const sedit::World &w,size_t many,unsigned n,unsigned b,unsigned as) {
    uint8_t *p=sedit::person_num(w,n);const std::wstring who=many==1?L"「"+person_name(w,n)+L"」":std::to_wstring(many)+L"명";
    if(many==1 && p && put_refused(p))return who+L" · 군주·도독은 끌어서 옮길 수 없습니다";
    if(!b)return who+L" → 성·관문에 놓으세요";
    std::wstring s=who+L" → "+base_words(w,b)+L"에 놓기";if(as==1)return s+L" (포로로)";if(as==2)return s+L" (재야로)";
    const unsigned f=sedit::base_force(w,b);if(!f)return s+L" (주인이 없어 재야가 됩니다)";
    if(many!=1 || !p)return s;
    if(sedit::revivable(p))return s+L" (되살려 「"+force_name(w,f)+L"」의 무장으로)";
    if(sedit::person_force_of(w,p)!=f || sedit::field<uint8_t>(p,sedit::off::PersonStatus)>sedit::StPlain)return s+L" (「"+force_name(w,f)+L"」의 무장이 됩니다)";
    return place_of(w,p)==b?who+L" · 이미 "+base_words(w,b)+L"에 있습니다":s;
}
// ---- 개성, 전법, 명품
static std::wstring thing_label(const sedit::World &w,const Model::Grab &g) {return L"「"+(g.kind==GrabItem?treasure_label(w,g.id):slot_name(w,g.kind==GrabTactic?sedit::FieldTactic:sedit::FieldTrait,g.id))+L"」";}
static std::wstring thing_refusal(const sedit::World &w,const Model::Grab &g,unsigned to) {   // empty = he can have it
    uint8_t *p=sedit::person_num(w,to);if(!p)return L"줄 수 없습니다";const std::wstring who=L"「"+person_name_of(p)+L"」";
    if(g.kind==GrabItem) {
        if(!sedit::treasure_movable(w,g.id))return L"옮길 수 없는 명품입니다";
        return sedit::field<uint8_t>(p,sedit::off::PersonStatus)==sedit::StDead?who+L"은(는) 사망한 무장입니다":std::wstring();
    }
    const bool tactic=g.kind==GrabTactic;const unsigned first=tactic?sedit::FieldTactic:sedit::FieldTrait,slots=tactic?sedit::TacticSlots:sedit::TraitSlots;
    if(!sedit::person_field_allowed(w,to,first))return who+L"은(는) 아직 나오지 않았거나 사망한 무장입니다";
    bool room=false;for(unsigned k=0;k<slots;++k) {const unsigned v=static_cast<unsigned>(table_value(p,first+k));if(v==g.id)return who+L"은(는) 이미 가지고 있습니다";room=room || !v;}
    return room?std::wstring():who+L"의 칸이 모두 찼습니다";
}
// ---- what letting go does now; empty = nothing
static std::wstring drag_words(const sedit::World &w) {
    const uint64_t spot=pointed_spot();const unsigned id=static_cast<unsigned>(spot>>32),arg=static_cast<unsigned>(spot);const bool map=on_the_map();
    if(m.grab.kind) {
        const Model::Grab &g=m.grab;if(id==g.hot && arg==g.arg)return {};
        if(g.kind==GrabFlag)return map?flag_words(w,g.id,drop_base(w)):std::wstring();
        const unsigned to=officer_of_spot(id,arg);
        if(to && to!=g.from) {const std::wstring no=thing_refusal(w,g,to);return thing_label(w,g)+(no.empty()?L" → 「"+person_name(w,to)+L"」에게 주기":L" · "+no);}
        if(!map || to)return {};
        if(g.kind==GrabItem)if(const unsigned b=drop_base(w))return thing_label(w,g)+(give_base(w,hovered_hex())?L" → "+base_words(w,b)+L"의 무장에게 주기":L" · "+base_words(w,b)+L"에는 줄 무장이 없습니다");
        return thing_label(w,g)+L" → 받을 무장의 얼굴에 놓으세요";
    }
    if(!m.drag_on || m.drag_shift)return {};
    const unsigned n=m.drag_person;if((id==HFace && arg==n) || (id==HAct && arg==ActCardFace))return {};
    if(!map)return id==HRel && m.person>=0 && static_cast<int>(n)!=m.person?L"「"+person_name(w,n)+L"」 → 「"+person_name(w,static_cast<unsigned>(m.person))+L"」의 "+rel_word(arg):std::wstring();
    const std::vector<unsigned> &sel=m.drag_put?m.put_sel:m.drag_sel;size_t many=sel.size();if(m.drag_put && !put_chosen(n))many=1;else if(std::find(sel.begin(),sel.end(),n)==sel.end())++many;
    return officer_words(w,many,n,drop_base(w),m.drag_put?put_as_now():0u);
}
static unsigned drag_into(const sedit::World &w) {   // the base that lights up
    return (m.drag_on && !m.drag_shift) || m.grab.kind==GrabFlag || (m.grab.kind==GrabItem && !officer_of_spot(static_cast<unsigned>(pointed_spot()>>32),static_cast<unsigned>(pointed_spot())))?drop_base(w):0u;
}
// ---- taking hold (EvPress, before anything else looks at it). true = nothing else happens until the button is let go
static bool grab_press(const Event &e) {
    m.grab=Model::Grab{};if(ui_mode()==ModeTable || ui_mode()==ModeForm || session::blocked)return false;
    const auto hold=[&](unsigned kind,unsigned id,unsigned from) {m.grab.kind=kind;m.grab.id=id;m.grab.from=from;m.grab.hot=e.id;m.grab.arg=e.arg;m.grab.about=e.about;};
    const sedit::World w=game_world();
    if(e.id==HFlag) {if(e.arg && sedit::force_alive(w,e.arg))hold(GrabFlag,e.arg,0);return true;}
    if(e.id==HRow && e.arg>>16==LForce2 && m.tab==TabForce && !m.force_open && !m.force_mode && (e.arg&65535u)<row_values[LForce2].size()) {   // the rows of the list of forces carry their flags
        const int f=row_values[LForce2][e.arg&65535u];if(f>0 && sedit::force_alive(w,static_cast<unsigned>(f))) {hold(GrabFlag,static_cast<unsigned>(f),0);return true;}
    }
    if(e.id==HRecent && e.arg<recent::list.size() && recent::list[e.arg].about>>24==AbForce) {hold(GrabFlag,recent::list[e.arg].about&0xFFFFFFu,0);return true;}
    if(e.id==HAct && e.arg==ActCardFace)if(const unsigned n=target(e.about,AbPerson)) {m.drag_on=true;m.drag_shift=m.drag_put=false;m.drag_person=n;m.drag_sel.clear();m.drag_from=DragCard;return true;}
    if(e.id==HRow && e.arg>>16==LHeldItem && !search_on() && m.person>0 && (e.arg&65535u)<row_values[LHeldItem].size()) {hold(GrabItem,static_cast<unsigned>(row_values[LHeldItem][e.arg&65535u]),static_cast<unsigned>(m.person));return true;}
    if(e.id==HSlot && e.arg>=sedit::FieldTrait && e.arg<sedit::FieldTactic+sedit::TacticSlots)if(const unsigned n=target(e.about,AbPerson))if(uint8_t *p=sedit::person_num(w,n))   // the press opens the list of the slot as well
        if(const unsigned v=static_cast<unsigned>(table_value(p,e.arg)))hold(e.arg>=sedit::FieldTactic?GrabTactic:GrabTrait,v,n);
    return false;
}
// ---- letting go
static void give_items_at(const sedit::World &w,unsigned id,unsigned b) {   // on a castle: which of its officers
    if(!sedit::treasure_movable(w,id)) {session::say(L"이 명품은 옮길 수 없습니다.");return;}
    go_search(SkItem,id);open_found(SkItem,id);m.found_area=0;m.hide_to=b;scroll[LItemTo]=0;search[LItemTo].clear();
}
static void grab_release(const Event &e) {
    const Model::Grab g=m.grab;m.grab=Model::Grab{};if(!g.kind)return;
    const sedit::World w=game_world();const bool over=e.value!=0,same=e.id==g.hot && e.arg==g.arg;
    if(g.kind==GrabFlag) {
        if(same && g.hot==HRecent)recent_go(g.arg);else if(same && g.hot==HRow)press(e,now_ms());
        else if(same)session::say(L"깃발을 지도의 성·관문으로 끌면 그 거점의 주인이 됩니다.");
        if(over || same)return;
        unsigned b=place_of_about(w,e.about);if(!b)b=base_pick(hovered_hex());
        if(!b) {session::say(L"깃발은 지도의 성·관문이나 그 땅에 놓으세요.");return;}
        if(sedit::base_force(w,b) && sedit::base_force(w,b)!=g.id && last_of_force(w,b)) {session::say(L"「"+force_name(w,sedit::base_force(w,b))+L"」의 마지막 거점이라 넘길 수 없습니다. 세력을 없애려면 세력 화면의 「멸망」을 쓰세요.");return;}
        const int was=m.owner_force;m.owner_force=static_cast<int>(g.id);apply_base_owner(w,b);m.owner_force=was;editor_log("scenario_editor_drag_flag",b,g.id);return;
    }
    const unsigned to=officer_of_spot(e.id,e.arg);
    if(to && to!=g.from) {
        m.picker=0;const std::wstring no=thing_refusal(w,g,to);if(!no.empty()) {session::say(thing_label(w,g)+L": "+no+L".");return;}
        if(g.kind==GrabItem)give_treasure(w,g.id,to);
        else {unsigned full=0;if(give_to(w,g.kind==GrabTactic,g.id,{to},0,0,full))session::say(L"「"+person_name(w,to)+L"」에게 "+thing_label(w,g)+L"을(를) 주었습니다.");}
        editor_log("scenario_editor_drag_give",to,g.kind<<16|g.id);return;
    }
    if(g.kind!=GrabItem)return;   // a slot: its list is open already
    if(over || same) {search_row(LHeldItem,static_cast<int>(g.id));return;}
    if(give_base(w,hovered_hex()))give_items_at(w,g.id,drop_base(w));else session::say(L"명품은 받을 무장의 얼굴이나 무장이 있는 성에 놓으세요.");
}
static bool grab_stop() {if(!m.grab.kind && !m.drag_on)return false;m.grab=Model::Grab{};m.drag_on=m.drag_put=false;m.drag_from=0;return true;}   // Esc
static bool face_at_edge(unsigned n) {bool edge=false;AcquireSRWLockShared(&lock);for(const map_draw::ChipRect &r:map_draw::chip_rects)if(r.key==(PlFace|n))edge=r.edge;ReleaseSRWLockShared(&lock);return edge;}
static void drag_released(const Event &e) {
    const unsigned n=m.drag_person;const sedit::World w=game_world();
    if(e.id==HRel && m.person>0 && static_cast<int>(n)!=m.person && !m.drag_shift) {m.drag_on=m.drag_put=false;m.drag_from=0;m.hits=false;m.rel_slot=-1;set_relation(static_cast<unsigned>(m.person),e.arg,n);return;}
    if(m.drag_from==DragCard) {
        if(e.value!=0) {m.drag_on=false;m.drag_from=0;if(e.id==HAct && e.arg==ActCardFace)people_act(ActCardFace,now_ms(),e.about);return;}
        m.drag_from=0;
    }
    if(e.id==HFace && e.arg==n && e.value==0) {   // a face on the map, let go where it was pressed
        m.drag_on=false;uint8_t *p=sedit::person_num(w,n);const unsigned b=p?place_of(w,p):0u;const auto it=place_states.find(b);
        if(face_at_edge(n) && it!=place_states.end())look_at(it->second.cell);else open_person(n);return;
    }
    drag_release(e.value!=0,place_of_about(w,e.about));
}
// ---- faces on the map
static std::vector<Bond> bonds_now(const sedit::World &w) {
    std::vector<Bond> out;if(!new_ui || ui_mode()!=ModeOfficers || m.person<=0 || m.page!=2 || m.copy_pick || session::blocked)return out;
    const unsigned me=static_cast<unsigned>(m.person);uint8_t *p=sedit::person_num(w,me);if(!p)return out;
    const auto add=[&](unsigned n,unsigned kind) {
        if(!n || n==me || n>sedit::MaxPersonNumber)return;uint8_t *q=sedit::person_num(w,n);const unsigned b=q?place_of(w,q):0u,st=q?sedit::field<uint8_t>(q,sedit::off::PersonStatus):0u;if(!b || st<sedit::StRuler || st>sedit::StCaptive)return;
        for(const Bond &x:out)if(x.n==n)return;out.push_back({n,b,kind});
    };
    if(const unsigned lead=sedit::field<uint16_t>(p,sedit::relation_offset(sedit::RelSworn)))sedit::each_person(w,[&](unsigned n,uint8_t *q) {if(sedit::field<uint16_t>(q,sedit::relation_offset(sedit::RelSworn))==lead)add(n,1);});
    for(unsigned k=sedit::RelFather;k<sedit::RelSlots;++k)if(k!=sedit::RelSworn)add(sedit::field<uint16_t>(p,sedit::relation_offset(k)),0);
    for(unsigned k=0;k<16;++k)add(sedit::field<uint16_t>(p,sedit::relation_offset(k)),k<8?2u:3u);
    return out;
}
static uint64_t bonds_key(const sedit::World &w) {Hasher k;const std::vector<Bond> all=bonds_now(w);if(!all.empty()) {k.add(u64(static_cast<unsigned>(m.person))).add(u64(place_of(w,sedit::person_num(w,static_cast<unsigned>(m.person)))));for(const Bond &b:all)k.add(u64(b.n|b.kind<<24)).add(u64(b.base));}return k.h;}
static void bond_lines(const sedit::World &w,map_draw::Scene &s,map_draw::Heights &heights) {
    const std::vector<Bond> all=bonds_now(w);if(all.empty())return;
    const auto cell_of=[&](unsigned b) {uint8_t *q=sedit::building_at(w,b);return q?static_cast<unsigned>(sedit::field<uint16_t>(q,sedit::off::BuildingCell)):static_cast<unsigned>(sedit::HexCount);};
    const unsigned from=cell_of(place_of(w,sedit::person_num(w,static_cast<unsigned>(m.person))));if(!from || from>=sedit::HexCount)return;
    std::vector<std::pair<unsigned,unsigned>> done;   // one line for one kind to one place
    for(size_t i=all.size();i-->0;) {   // the first kinds over the others
        const Bond &b=all[i];const unsigned to=cell_of(b.base);const std::pair<unsigned,unsigned> way{to,b.kind};
        if(!to || to>=sedit::HexCount || to==from || std::find(done.begin(),done.end(),way)!=done.end())continue;
        done.push_back(way);float p[3],q[3];if(!map_draw::cell_world(from,p) || !map_draw::cell_world(to,q))continue;
        const std::vector<unsigned> under=sedit::hex_line(from,to);const float len=std::max(1.0f,std::hypot(q[0]-p[0],q[2]-p[2])),side=(static_cast<float>(b.kind)-1.5f)*0.12f*map_draw::grid().dx;   // four kinds to one city lie side by side
        map_draw::Line l;constexpr int Steps=24;
        for(int k=0;k<=Steps;++k) {const float t=static_cast<float>(k)/Steps;const size_t c=std::min(under.size()-1,static_cast<size_t>(t*static_cast<float>(under.size()-1)+0.5f));
            l.p.push_back(map_draw::P3{p[0]+(q[0]-p[0])*t-(q[2]-p[2])/len*side,heights.at(static_cast<int>(under[c])),p[2]+(q[2]-p[2])*t+(q[0]-p[0])/len*side});}
        for(size_t k=l.p.size()-1;k>1;--k)l.p.push_back(l.p[k-1]);   // there and back: the drawn lines are closed
        map_draw::Line shade=l;shade.colour=0;shade.half=5.0f;shade.alpha=0.45f;s.lines.push_back(std::move(shade));l.colour=bond_ink[b.kind];l.half=2.6f;l.alpha=1;s.lines.push_back(std::move(l));
    }
}
static void map_faces(const sedit::World &w,std::vector<map_draw::Chip> &list) {
    using namespace gfx;struct One {unsigned n,base;uint32_t ink;unsigned how;};constexpr double Wide=66,High=84;constexpr unsigned Row=5;   // how: 0 bound to him, 1 will be made there, 2 just made
    std::vector<One> who;for(const Bond &b:bonds_now(w))who.push_back({b.n,b.base,bond_ink[b.kind],0});
    if(new_ui && ui_mode()==ModeOfficers && m.copy_pick==CopyNewPerson && m.mk_from)who.push_back({m.mk_from,make_city(w),tone::MadeEdge,1});
    else if(new_ui && ui_mode()==ModeOfficers && m.made && m.person==static_cast<int>(m.made) && m.page!=2)if(uint8_t *p=sedit::person_num(w,m.made))if(const unsigned b=place_of(w,p))who.push_back({m.made,b,tone::MadeEdge,2});
    static std::map<unsigned,Pic> kept;if(who.empty()) {kept.clear();return;}
    const float k=static_cast<float>(gfx::s);std::map<unsigned,unsigned> all,at;for(const One &o:who)++all[o.base];
    std::map<unsigned,Pic> next;const uint64_t hover=hover_on(OverChip);
    for(const One &o:who) {
        const auto it=place_states.find(o.base);uint8_t *p=sedit::person_num(w,o.n);if(it==place_states.end() || !p)continue;
        const PlaceState &c=it->second;const unsigned i=at[o.base]++,row=i/Row,col=i%Row,cols=std::min(Row,all[o.base]-row*Row);
        Pic pic;if(const auto was=kept.find(o.n);was!=kept.end())pic=was->second;const uint64_t hv=static_cast<unsigned>(hover>>32)==HFace && static_cast<unsigned>(hover)==o.n?hover:0u;
        Hasher key;key.add(static_cast<uint64_t>(gfx::s*100000)).add(u64(o.ink)).add(u64(o.how)).add(u64(face_of(p))).add(person_name_of(p)).add(u64(faces_read::get(face_of(p))!=nullptr)).add(hv);
        make_pic(pic,Wide,High,hv,key.h,[&] {
            fill(0,0,Wide,High,tone::PaperLow);draw_face(p,3,3,Wide-6,tone::GoldDim);
            if(o.how==1)for(uint32_t *q=bits,*end=bits+static_cast<size_t>(width)*static_cast<size_t>(height);q<end;++q)*q=mix(*q&0xFFFFFFu,tone::PaperLow,140);   // not there yet
            fit_text(2,Wide-4,Wide-4,High-Wide+2,o.how==1?std::wstring(L"여기에"):person_name_of(p),FTiny,o.how?tone::MadeInk:tone::Text,DT_CENTER);
            if(o.how==2) {fill(3,3,24,20,tone::Made);text(3,3,24,20,L"새",FTiny,tone::MadeInk,DT_CENTER);}
            frame(0,0,Wide,High,hv?tone::White:o.ink,2);if(o.how!=1)hot(0,0,Wide,High,HFace,o.n);
        });
        pic.chip.key=PlFace|o.n;pic.chip.at=c.at;pic.chip.strong=pic.chip.edge=true;pic.chip.layer=0;pic.chip.near_px=0;
        pic.chip.dx=c.mid+static_cast<float>((col-(cols-1)/2.0)*(Wide+4)-Wide/2)*k;pic.chip.dy=c.middle-static_cast<float>(NameH/2+8+High+row*(High+4))*k;
        next[o.n]=pic;if(pic.chip.rev)list.push_back(pic.chip);
    }
    kept.swap(next);
}
