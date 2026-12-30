// 세력 → 「다른 시나리오의 세력 데려오기」 (map1224-39 B): scenario → force → city → go. Included by scenario_editor_presets.inl (its report shows who was left out).
namespace seat {
struct Source {unsigned id=0;std::wstring name,note;sedit::Roster forces;std::vector<sedit::Op> ops;std::string mine,original;};
static Source source;static std::vector<BaseName> choices;static bool listed;
static bool plain(const std::string &file,std::string &body) {size_t head=0;return scenario_body::unpack(file,head,body);}
static const std::vector<BaseName> &all() {   // the original ones (the 영웅집결 ones too: they are only read), then the player's
    if(!listed) {
        listed=true;choices.clear();
        for(unsigned id=1;id<sedit::FirstNumber;++id) {std::string bytes;if(!read_original(static_cast<int>(id),bytes))continue;const std::wstring n=sedit::header_name(bytes);if(!n.empty())choices.push_back(BaseName{id,sedit::header_year(bytes),n});}
        library::Slot s;for(unsigned id=sedit::FirstNumber;id<=sedit::LastNumber;++id)if(library::lookup(id,s) && s.file!=session::file)choices.push_back(BaseName{id,0,s.name});
    }
    return choices;
}
static void open(unsigned id) {
    source=Source{};source.id=id;library::Slot slot;sedit::Scenario s;std::string bytes,text;
    for(const BaseName &b:all())if(b.id==id)source.name=b.name;
    const bool own=id>=sedit::FirstNumber;
    if(own && !(library::lookup(id,slot) && read_file(share_folder()+L"\\"+slot.file,text) && library::parsed(text,s))) {source.note=L"시나리오 파일을 읽지 못했습니다.";return;}
    if(!read_original(own?s.base:static_cast<int>(id),bytes) || !plain(bytes,source.original)) {source.note=L"원래 시나리오 파일을 읽지 못했습니다.";return;}
    source.mine=source.original;source.ops=s.edits.ops;
    if(!s.body.empty() && scenario_body::apply_line(source.mine,s.body)!=scenario_body::Good) {source.note=L"이 PC의 원본 시나리오가 만든 사람의 원본과 다릅니다.";return;}
    for(const std::string &line:s.roster) {sedit::SeatForce f;if(sedit::read_roster_line(line,f))source.forces.push_back(std::move(f));}
    if(!source.forces.empty())return;
    for(const sedit::Op &o:source.ops)if(sedit::preset_kind(o)==sedit::PresetScene) {source.note=L"이 시나리오는 예전 판으로 저장해서 세력 명단이 없습니다. 편집 화면에서 한 번 열어 「저장」을 누르면 보입니다.";return;}
    source.forces=sedit::roster_from_body(source.mine);if(source.forces.empty())source.note=L"이 시나리오에는 데려올 세력이 없습니다.";
}
static const sedit::SeatForce *chosen() {for(const sedit::SeatForce &f:source.forces)if(f.ruler==m.seat_ruler)return &f;return nullptr;}
static void reset() {listed=false;source=Source{};m.seat_from=m.seat_ruler=m.new_ruler=m.new_base=0;}
static bool close() {   // one step up
    if(m.new_base) {m.new_base=0;return true;}
    if(m.seat_ruler) {m.seat_ruler=m.new_ruler=0;m.tool=ToolNone;return true;}
    if(m.seat_from) {m.seat_from=0;source=Source{};return true;}
    return false;
}
static unsigned start_now() {return session::year?session::year:start_year;}
static void page(const sedit::World &w) {
    using namespace gfx;std::vector<Row> rows;const sedit::SeatForce *f=chosen();
    if(!m.seat_from) {
        back_head(L"어느 시나리오의 세력인가요?");para(24,230,432,40,L"고른 시나리오의 세력을 무장과 함께 이 지도로 데려옵니다. 그 시나리오는 바뀌지 않습니다.",FSmall,tone::Muted);
        for(const BaseName &b:all()) {Row r;r.text=b.name;r.right=b.year?std::to_wstring(b.year)+L"년":std::wstring(L"만든 시나리오");r.value=static_cast<int>(b.id);r.number=r.order=b.id;rows.push_back(r);}
        search_box(LSeatFrom,24,274,432);filter_rows(LSeatFrom,rows);list_box(LSeatFrom,24,308,432,544,rows,L"맞는 시나리오가 없습니다.");return;
    }
    if(!f) {
        back_head(L"「"+source.name+L"」의 세력");
        if(!source.note.empty()) {para(24,240,432,120,source.note,FBody,tone::Text);return;}
        for(const sedit::SeatForce &one:source.forces) {Row r;r.text=one.name;r.right=L"무장 "+std::to_wstring(one.people.size())+L"명";r.value=static_cast<int>(one.ruler);r.number=r.order=one.ruler;rows.push_back(r);}
        search_box(LSeatForce,24,234,432);filter_rows(LSeatForce,rows);list_box(LSeatForce,24,268,432,584,rows,L"맞는 세력이 없습니다.");return;
    }
    const unsigned here=sedit::force_led_by(w,f->ruler);
    if(!here && !m.new_base) {
        back_head(L"「"+f->name+L"」이 시작할 성");para(24,230,432,40,L"빈 성이나, 군주가 살지 않고 마지막 성도 아닌 성을 고르세요. 지도에서 눌러도 됩니다.",FSmall,tone::Muted);
        for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b)) {
            if(!sedit::new_force_base_ok(w,b))continue;
            const unsigned owner=sedit::base_force(w,b);Row r;r.text=base_name(w,b);r.right=owner?force_name(w,owner):std::wstring(L"빈 성");r.number=b;r.value=static_cast<int>(b);r.order=owner?1:0;rows.push_back(r);
        }
        search_box(LNewBase,24,274,432);sort_or_filter(LNewBase,rows);list_box(LNewBase,24,308,432,544,rows,L"쓸 수 있는 성이 없습니다.");return;
    }
    back_head(L"「"+f->name+L"」 데려오기");
    const unsigned to=here?sedit::field<uint16_t>(sedit::force_ruler(w,here),sedit::off::PersonHome):m.new_base;
    fill(24,234,432,32,tone::Row);text(34,234,412,32,L"성: "+base_name(w,to)+(here?L" (이미 이 지도에 있는 세력입니다)":L""),FBody,tone::AccentHi);
    fill(24,272,432,32,tone::Row);text(34,272,412,32,L"무장: "+std::to_wstring(f->people.size())+L"명",FBody,tone::AccentHi);
    button(24,322,432,44,here?L"무장만 이 세력으로 보내기":L"이 성에 세력 세우기",HAct,ActSeatGo,true,false,SPrimary);
    para(24,378,432,300,here?std::wstring(L"군주가 이미 이 지도에서 세력을 이끌고 있습니다. 그래서 무장만 그 성으로 보냅니다. 「되돌리기」 한 번으로 취소합니다."):
        std::wstring(L"능력·개성·전법·얼굴·벼슬·충성은 그 시나리오에서 고친 그대로 옵니다. 새 진형과 전용 배는 오지 않습니다. 무장은 모두 이 성에서 시작합니다. 이 지도에서 군주·도독·포로인 무장은 그대로 두고, 끝난 뒤 목록으로 알려 줍니다.\n\n세력을 세우고 나면 그 앞의 되돌리기 기록은 지워집니다."),FSmall,tone::Muted);
}
static void go() {
    const sedit::SeatForce *picked=chosen();if(!picked)return;
    sedit::SeatForce s=*picked;sedit::World w=game_world();const unsigned start=start_now();
    unsigned here=sedit::force_led_by(w,s.ruler);const unsigned base=here?0u:m.new_base;
    const unsigned block=sedit::seat_block(w,here,base);
    if(block==sedit::SeatFull) {session::say(L"세력 자리가 모두 찼습니다. 세력 하나를 없앤 뒤 다시 하세요.");return;}
    if(block==sedit::SeatBase) {session::say(L"이 성으로는 세력을 세울 수 없습니다. 다른 성을 고르세요.");m.new_base=0;return;}
    // 1. who they are: their values and the traits, tactics, policies and 국호 they need, with numbers of this scenario
    std::set<unsigned> who;for(const sedit::SeatPerson &p:s.people)who.insert(p.number);
    unsigned lost=0,full=0;std::vector<sedit::Op> data=sedit::seat_data(source.ops,source.mine,source.original,who,here?0u:s.kingdom,lost);
    const sedit::Numbers moved=sedit::merge_numbers(w,edit::current.ops,data,[&](uint32_t k) {return sedit::kingdom_at(w,k) && !kingdom_named(w,k);},full);
    sedit::renumber(data,moved);share::seat(data);sedit::renumber_seat(s,moved);
    if(!here)here=sedit::force_led_by(w,s.ruler);
    if(full) {session::say(L"새 무장이나 새 개성을 넣을 빈 번호가 모자랍니다.");return;}
    const unsigned home=here?sedit::field<uint16_t>(sedit::force_ruler(w,here),sedit::off::PersonHome):base;
    for(sedit::Op &o:data)if(o.kind==sedit::OpKind::PersonNew)o.c=sedit::city_number(home)?home:1u;
    report=Report{};report.name=s.name;unsigned steps=0,refused=0;std::vector<sedit::Op> not_done;
    if(!data.empty() && live_bundle(data,refused,&not_done))++steps;
    for(const sedit::Op &o:not_done)report.out.push_back(sedit::Drop{o,sedit::DropRefused});
    const auto stop=[&](const std::wstring &why) {while(steps--)undo_last();session::say(why+L" 바뀐 것은 없습니다.");};
    // 2. the force
    unsigned f=here;
    if(!f) {
        w=game_world();std::vector<sedit::Op> prep;const unsigned why=sedit::new_force_prep(w,s.ruler,base,start,prep);
        if(why) {stop(why==sedit::ForceBusy?L"「"+s.name+L"」은 이 지도에서 도독이거나 포로라서 군주가 될 수 없습니다.":why==sedit::ForceBase?std::wstring(L"이 성은 비울 수 없습니다."):std::wstring(L"군주가 될 무장이 이 시나리오에 없습니다."));return;}
        if(!prep.empty()) {if(!live_structure_ops(prep)) {stop(L"성을 비우거나 군주를 옮길 수 없습니다.");return;}++steps;}
        const unsigned color=s.color && s.color<=sedit::ColorSlotMax && !sedit::color_in_use(game_world(),s.color)?s.color:0u;
        if(!sedit::new_force_allowed(game_world(),s.ruler,base) || !live_new_force(s.ruler,base,color)) {stop(L"세력을 세우지 못했습니다.");return;}
        f=sedit::force_led_by(game_world(),s.ruler);if(!f) {session::say(L"세력은 세웠지만 찾지 못해 무장을 옮기지 않았습니다.");return;}
    }
    // 3. what the force is, 4. its officers, then loyalty and post
    w=game_world();std::vector<sedit::Op> ops;
    if(!here) {if(s.rank)ops.push_back(sedit::Op{sedit::OpKind::ForceSet,f,sedit::ForceFieldRank,s.rank});if(s.kingdom)ops.push_back(sedit::Op{sedit::OpKind::ForceSet,f,sedit::ForceFieldKingdom,s.kingdom});}
    for(const sedit::Op &o:sedit::seat_people(w,s,f,home,start,report.out))ops.push_back(o);
    not_done.clear();if(!ops.empty())live_bundle(ops,refused,&not_done);
    std::vector<unsigned> stayed;for(const sedit::Op &o:not_done)if(o.kind==sedit::OpKind::PersonMove)stayed.push_back(o.a);
    for(const sedit::Op &o:not_done)if(o.kind==sedit::OpKind::PersonMove || std::find(stayed.begin(),stayed.end(),o.a)==stayed.end())report.out.push_back(sedit::Drop{o,sedit::DropRefused});
    unsigned came=0;w=game_world();for(const sedit::SeatPerson &p:s.people)if(uint8_t *q=sedit::person_num(w,p.number)){const unsigned st=sedit::field<uint8_t>(q,sedit::off::PersonStatus);came+=st>=sedit::StRuler && st<=sedit::StPlain && sedit::person_force_of(w,q)==f;}
    report.in=data;report.in.insert(report.in.end(),ops.begin(),ops.end());
    editor_log("scenario_editor_seat",f|(source.id<<8)|(here?1u<<31:0u),came|(static_cast<unsigned>(report.out.size())<<16));
    const std::wstring name=s.name;reset();m.force_mode=FmList;m.tool=ToolNone;m.force_a=static_cast<int>(f);m.force_open=true;m.force_pick=0;refresh_colors();
    std::wstring t=L"「"+name+(here?L"」 세력으로 무장을 보냈습니다. 모두 ":L"」 세력을 세웠습니다. 무장 ")+std::to_wstring(came)+L"명이 있습니다.";
    if(lost)t+=L" 편집기가 받지 않는 값 "+std::to_wstring(lost)+L"개는 뺐습니다.";
    if(!report.out.empty()) {set_tab(TabPreset);m.p_report=m.p_report_out=true;scroll[LReport]=0;t+=L" "+std::to_wstring(report.out.size())+L"건은 뺐습니다. 까닭은 왼쪽 목록에 있습니다.";}
    session::say(t);
}
static bool pressed(unsigned lid,int value) {
    const unsigned v=static_cast<unsigned>(value);
    if(lid==LSeatFrom) {m.seat_from=v;m.seat_ruler=m.new_base=0;open(v);scroll[LSeatForce]=0;search[LSeatForce].clear();return true;}
    if(lid==LSeatForce) {m.seat_ruler=m.new_ruler=v;m.new_base=0;scroll[LNewBase]=0;if(!sedit::force_led_by(game_world(),v))m.tool=ToolCreateBase;return true;}
    return false;
}
}
static void seat_page(const sedit::World &w) {seat::page(w);}
static bool seat_close() {return seat::close();}
static bool seat_pressed(unsigned lid,int value) {return seat::pressed(lid,value);}
static void seat_open() {seat::reset();m.force_mode=FmSeat;m.tool=ToolNone;scroll[LSeatFrom]=0;search[LSeatFrom].clear();}
static void seat_go() {seat::go();}
