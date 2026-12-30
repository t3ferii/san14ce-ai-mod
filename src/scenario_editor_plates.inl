// What stands on the map beside a place (edui1227-8..11, 22..25, DESIGN 8-3, 8-5, 8-6): its numbers, the bar of its walls and, for the open one, its name to
// write in. Included by scenario_editor_screen.inl. One place = one number: a city's or a gate's own, or PlaceTown + the area of a town or a port.
// The pictures lie in map_draw::Chip; each carries the spots that can be pressed in it (HotRect, like a surface), so a press says itself what it changes.
constexpr unsigned PlaceTown=0x1000,PlacePart=0xFFFF;
enum PlateKind:unsigned {PlNumbers=3u<<16,PlWall=4u<<16,PlName=5u<<16,PlFace=6u<<16};   // | the place: the key of a picture (the 주 and the marks of 보물 lie below, scenario_editor_screen.inl)
static unsigned place_area(const sedit::World &w,unsigned pl) {return pl&PlaceTown?pl&(PlaceTown-1):base_area_of(w,pl);}
static bool town_kind(unsigned kind) {return kind==sedit::TerrainTown || kind==sedit::TerrainPort;}
static unsigned town_at(const sedit::World &w,unsigned hex) {   // the town or port on whose houses the cell is, 0 = none
    const unsigned a=hex<sedit::HexCount?sedit::cell_area(w,hex):0u;
    return a && town_kind(sedit::area_kind_now(w,a)) && sedit::hex_distance(area_centre(w,a),hex)<=1?a:0u;
}
static unsigned place_of_about(const sedit::World &w,unsigned about) {   // the base a spot of the map belongs to: an officer let go there goes to it
    const unsigned id=about&0xFFFFFFu;if(about>>24==AbBase)return id;if(about>>24!=AbArea)return 0;
    const unsigned own=area_place_base(w,id);return own?own:area_home_base(w,id);
}
// ---- the numbers of a place. 0.. = a value of the base, 16 + = one of the land it stands on (baseid-84, 120: 금 산출·군량 산출·병사 산출·인구). It was the sum over all
// areas of the city until 2026-12-19 (user 「본성 인구수를 따로 조절해야지 본성이 갖고 있는 거점 인구수 합계를 조절하면 안되지~」).
constexpr unsigned ChipSum=16;
static const wchar_t *sum_name(unsigned f) {return f==sedit::AreaFieldCommerce?L"금 산출":f==sedit::AreaFieldFarm?L"군량 산출":f==sedit::AreaFieldBarracks?L"병사 산출":f==sedit::AreaFieldSecurity?L"치안":f==sedit::AreaFieldBuildCap?L"시설 칸":L"인구";}
static bool chip_on(const sedit::World &w,unsigned pl,unsigned f) {
    if(f>=ChipSum)return f<ChipSum+sedit::AreaFields && place_area(w,pl);
    return !(pl&PlaceTown) && sedit::base_at(w,pl) && f<sedit::BaseFields && sedit::base_field_on(pl,f);
}
static long long chip_value(const sedit::World &w,unsigned pl,unsigned f) {return f>=ChipSum?sedit::read_area_field(w,place_area(w,pl),f-ChipSum):sedit::read_base_field(w,pl,f);}
static long long chip_limit(const sedit::World &w,unsigned pl,unsigned f) {
    return static_cast<long long>(f>=ChipSum?sedit::area_field_max(f-ChipSum):sedit::base_field_limit(w,pl,f));
}
static unsigned chip_about(const sedit::World &w,unsigned pl,unsigned f) {return f>=ChipSum?about_of(AbArea,place_area(w,pl)):about_of(AbBase,pl);}   // baseid-125
static const wchar_t *chip_name(unsigned f) {
    return f>=ChipSum?sum_name(f-ChipSum):f==sedit::BaseFieldTroops?L"병사":f==sedit::BaseFieldGold?L"금":f==sedit::BaseFieldFood?L"군량":f==sedit::BaseFieldMorale?L"사기":f==sedit::BaseFieldGateCap?L"최대 내구":L"내구";
}
static bool chip_chosen(unsigned pl) {return std::find(m.chip_sel.begin(),m.chip_sel.end(),pl)!=m.chip_sel.end();}
// Which of the two columns stands there. Column 0 = what the place has (금·군량·병사·사기 of a city, the order the user gave in baseid-80; 병사·사기·내구 of a gate),
// 1 = what its land gives. The one that was asked for stands there, the other one joins it while the place is open, pointed at or near (`more`).
struct PlateColumns {unsigned rows[2]={},f[2][4]={};unsigned count() const {return (rows[0]?1u:0u)+(rows[1]?1u:0u);}unsigned high() const {return std::max(rows[0],rows[1]);}};
static PlateColumns plate_columns(unsigned pl,unsigned mode,bool more) {
    PlateColumns c;if(mode==view::NumsOff)return c;
    const bool town=(pl&PlaceTown)!=0;
    if(!town && (mode==view::NumsHave || more)) {
        if(sedit::city_number(pl)) {c.rows[0]=4;c.f[0][0]=sedit::BaseFieldGold;c.f[0][1]=sedit::BaseFieldFood;c.f[0][2]=sedit::BaseFieldTroops;c.f[0][3]=sedit::BaseFieldMorale;}
        else {c.rows[0]=3;c.f[0][0]=sedit::BaseFieldTroops;c.f[0][1]=sedit::BaseFieldMorale;c.f[0][2]=sedit::BaseFieldDurability;}
    }
    if(mode==view::NumsYield || more) {c.rows[1]=4;c.f[1][0]=ChipSum+sedit::AreaFieldCommerce;c.f[1][1]=ChipSum+sedit::AreaFieldFarm;c.f[1][2]=ChipSum+sedit::AreaFieldBarracks;c.f[1][3]=ChipSum+sedit::AreaFieldPopulation;}
    return c;
}
constexpr double ChipW=146,ChipW2=172,ChipRow=28,PlateMiddle=-84,PlateButtons=36;   // baseid-74 「금 군량 병사가 조금 작은거같아 키워야할거같아」 (108 x 21 before); the name plate stands that far above the base's point
static void chip_number(const sedit::World &w,unsigned pl,unsigned f,double x,double y,double wide,double lw) {   // one row: a press anywhere on it writes the number
    using namespace gfx;const unsigned arg=(pl<<8)|f;const bool editing=m.chip_edit==arg+1 && m.text_field==TfNum,lit=editing || hovering(HChip,arg);
    const double vx=x+8+lw,vw=wide-lw-16;
    if(lit)fill(x+1,y+1,wide-2,ChipRow-2,tone::White);
    text(x+8,y,lw,ChipRow,chip_name(f),FSmall,lit?tone::BoxInk:tone::Title);
    const std::wstring v=grouped(static_cast<unsigned long long>(chip_value(w,pl,f)));const bool typed=editing && !m.text.empty();
    const std::wstring shown_v=editing?(typed?m.text+comp_now:v)+L"|":v;
    text(vx,y,vw,ChipRow,shown_v,FNum,editing && !typed?tone::BoxHint:lit?tone::BoxInk:tone::Text,DT_RIGHT);
    const double line_w=std::min(vw,std::max(30.0,static_cast<double>(text_width(shown_v,FNum))/s+4));fill(vx+vw-line_w,y+ChipRow-4,line_w,2,tone::Type);   // the blue line of what is written in
    const About about(static_cast<AboutKind>(chip_about(w,pl,f)>>24),chip_about(w,pl,f)&0xFFFFFFu);hot(x,y,wide,ChipRow,HChip,arg);
}
static double plate_width(const PlateColumns &c,bool buttons) {return std::max((c.rows[0]?ChipW:0.0)+(c.rows[1]?ChipW2:0.0),buttons?292.0:0.0);}
static void draw_plate(const sedit::World &w,unsigned pl,const PlateColumns &c,bool buttons,bool chosen,double wide,double high) {
    using namespace gfx;double x=0;const double top=c.high()*ChipRow;const bool stretch=c.count()==1 && wide>ChipW2;
    for(unsigned k=0;k<2;++k)if(c.rows[k]) {
        const double by=stretch?wide:k?ChipW2:ChipW,lw=k?68:36;
        for(unsigned i=0;i<c.rows[k];++i) {chip_number(w,pl,c.f[k][i],x,i*ChipRow,by,lw);if(i)fill(x+4,i*ChipRow,by-8,1,tone::GoldDim);}
        if(x>0)fill(x,3,1,top-6,tone::GoldDim);
        x+=by;
    }
    if(buttons) {   // edui1227-23: they stood round the city and hid the numbers of its neighbours
        const About about(AbBase,pl);const double y=top+3,by=(wide-10)/4;
        button(4,y,by-2,PlateButtons-6,L"무장",HAct,ActPlatePeople,true,false,SPlain,FSmall);button(4+by,y,by-2,PlateButtons-6,L"주인",HAct,ActOwnerPick,true,m.owner_target==pl,SPlain,FSmall);
        button(4+by*2,y,by-2,PlateButtons-6,L"영역",HAct,ActPlateLand,true,false,SPlain,FSmall);button(4+by*3,y,by-2,PlateButtons-6,L"내구",HChip,(pl<<8)|sedit::BaseFieldDurability,sedit::building_at(w,pl)!=nullptr,false,SPlain,FSmall);
    }
    frame(0,0,wide,high,chosen?tone::OnEdge:tone::GoldDim,chosen?2:1);
}
// ---- the walls: a thin bar below the name; open or pointed at it is the two numbers
constexpr double WallW=112,WallH=11,WallOpenW=246,WallOpenH=32;
static uint32_t wall_tone(long long now,long long cap) {return cap && now*100<cap*35?rgb24(0xFF,0x8A,0x6B):rgb24(0xA8,0xD3,0xE2);}
static void draw_wall(const sedit::World &w,unsigned pl,bool open) {
    using namespace gfx;const long long now=chip_value(w,pl,sedit::BaseFieldDurability),cap=std::max(1ll,chip_value(w,pl,sedit::BaseFieldGateCap));const About about(AbBase,pl);
    const double part=std::max(0.0,std::min(1.0,static_cast<double>(now)/static_cast<double>(cap)));
    if(!open) {fill(0,0,WallW,WallH,tone::PaperLow);fill(2,2,(WallW-4)*part,WallH-4,wall_tone(now,cap));frame(0,0,WallW,WallH,tone::PaperLow);hot(0,0,WallW,WallH,HChip,(pl<<8)|sedit::BaseFieldDurability);return;}
    fill(0,0,WallOpenW,WallOpenH,tone::PaperLow);fill(2,WallOpenH-5,(WallOpenW-4)*part,3,wall_tone(now,cap));
    text(8,0,36,WallOpenH-4,L"내구",FSmall,tone::Title);text(136,0,14,WallOpenH-4,L"/",FNum,tone::Muted,DT_CENTER);
    for(unsigned k=0;k<2;++k) {
        const unsigned f=k?sedit::BaseFieldGateCap:sedit::BaseFieldDurability,arg=(pl<<8)|f;const bool editing=m.chip_edit==arg+1 && m.text_field==TfNum,on=!k || !limits::refused() || !sedit::city_number(pl);
        const double x=k?152:48,bw=86;const std::wstring v=grouped(static_cast<unsigned long long>(k?cap:now));
        if(on)white_box(x,2,bw,WallOpenH-8,editing || hovering(HChip,arg));else fill(x,2,bw,WallOpenH-8,tone::OffBg);
        const bool typed=editing && !m.text.empty();text(x,1,bw,WallOpenH-8,editing?(typed?m.text+comp_now:v)+L"|":v,FNum,!on?tone::Off:editing && !typed?tone::BoxHint:tone::BoxInk,DT_CENTER);
        if(on)hot(k?WallOpenW/2+14:0,0,k?WallOpenW/2-14:WallOpenW/2+14,WallOpenH,HChip,arg);   // the thin bar becomes this under the cursor: its middle is the first number
    }
    frame(0,0,WallOpenW,WallOpenH,tone::GoldDim);
}
// ---- the name of the open place, over the game's own plate
constexpr double NameH=36;
static void draw_name(const sedit::World &w,unsigned pl,double wide) {
    using namespace gfx;const unsigned a=place_area(w,pl);if(!a)return;
    const About about(AbArea,a);const bool editing=editing_field(TfPlace,0);const std::wstring name=place_shown_name(w,a);
    text_box(0,0,wide,NameH,TfPlace,0,name,L"이름",editing?48:8);
    if(editing)text(wide-48,0,42,NameH-3,std::to_wstring(m.text.size())+L"/"+std::to_wstring(place_name_limit(a)),FTiny,tone::BoxHint,DT_RIGHT);
}
// ---- where the game's own name plate stands on the screen (the label object's place and size, +0x20..+0x2C). Only a measure: anything that is not where a plate can
// be leaves the usual place beside it. The labels of the towns and ports are kept by the second controller; both look one up with the same function (1B2530).
struct PlaceState {
    unsigned cell=sedit::HexCount;map_draw::P3 at{};bool measured=false,placed=false;float seen[2]={};ULONGLONG seen_at=0;unsigned asked=0;
    float mid=0,middle=0,right=0,name_w=0;   // pixels from the place's own point: the middle of the plate, its middle line, its end, its width
    Pic numbers,wall,name;
};
static std::map<unsigned,PlaceState> place_states;
static void usual_place(unsigned pl,PlaceState &c,float k) {const bool town=(pl&PlaceTown)!=0;c.mid=0;c.middle=(town?-46.0f:static_cast<float>(PlateMiddle))*k;c.right=(town?58.0f:110.0f)*k;c.name_w=(town?100.0f:150.0f)*k;}
#ifndef SEDIT_HARNESS
static bool label_box(Obj thing,bool town,uint32_t out[4]) {
    __try {
        Obj l=town?models::label_found_town(thing):models::label_found(thing);if(!l || l==thing)return false;
        memcpy(out,l+0x20,16);return true;
    } __except(EXCEPTION_EXECUTE_HANDLER) {return false;}
}
static void measure_label(const sedit::World &w,unsigned pl,PlaceState &c,const float m16[16],float W,float H) {
    ++c.asked;uint32_t raw[4]={};const bool town=(pl&PlaceTown)!=0;
    const map_draw::P2 p=map_draw::project(m16,c.at,W,H);if(!p.ok || p.x<0 || p.y<0 || p.x>W || p.y>H)return;
    const bool got=label_box(town?sedit::area_at(w,pl&(PlaceTown-1)):sedit::base_at(w,pl),town,raw);float v[4];memcpy(v,raw,sizeof(v));
    const auto sane=[](float f) {return std::isfinite(f) && f>0.5f && f<8000;};
    if(!(sane(v[0]) && sane(v[1]) && sane(v[2]) && sane(v[3])))for(int i=0;i<4;++i)v[i]=static_cast<float>(static_cast<int32_t>(raw[i]));
    const float k=static_cast<float>(gfx::s);bool ok=false;
    for(const float scale:{1.0f,W/1920.0f}) {   // screen pixels, or the 1920 wide design
        // (v[0], v[1]) is the middle of the plate, not its corner: in the user's picture of 2026-12-19 (1280 x 720) the numbers stood 35 pixels right of the
        // plate's end. 20 = that picture's plate end, measured from the middle, and a small gap.
        const float right=(v[0]+v[2]*0.5f)*scale-p.x,middle=v[1]*scale-p.y,least=town?18.0f:75.0f;
        // 75: the plate's end is never nearer than that. baseid-87: right after the map stops the label still has its old place, so a place counts only
        // when it is the same one a moment later (27..39 pixels instead of 62 put the numbers over 「장사」).
        if(got && !ok && right>least*k && right<260*k && middle>-200*k && middle<(town?60.0f:20.0f)*k) {
            if(std::fabs(c.seen[0]-right)>1.5f || std::fabs(c.seen[1]-middle)>1.5f) {c.seen[0]=right;c.seen[1]=middle;return;}
            c.right=right;c.middle=middle;c.mid=v[0]*scale-p.x;c.name_w=v[2]*scale;ok=c.placed=true;}
        if(ok) {v[0]=right;v[1]=middle;break;}
    }
    c.measured=ok;
    static unsigned logged,logged_town;unsigned &n=town?logged_town:logged;if(n<12) {++n;const auto clip=[](float f) {return static_cast<uint32_t>(static_cast<int>(std::max(-30000.0f,std::min(30000.0f,f))))&65535u;};
        editor_log(town?"scenario_editor_town_label":"scenario_editor_chip_label",(pl&(PlaceTown-1))|(got?512u:0u)|(ok?1024u:0u)|((clip(v[2])&4095u)<<16),clip(ok?v[0]:v[0]-p.x)|(clip(ok?v[1]:v[1]-p.y)<<16));}   // ok: where the plate ends and its middle, from the base's point
}
#endif
static void pad_surface(int x,int y) {
    using namespace gfx;
    put_surface(SurfPad,172,210,x,y,Hasher(),[&] {
        static const wchar_t *const pad_faces[12]={L"7",L"8",L"9",L"4",L"5",L"6",L"1",L"2",L"3",L"−",L"0",L"←"};
        static const unsigned keys[12]={'7','8','9','4','5','6','1','2','3','-','0',8};
        for(unsigned i=0;i<12;++i)button(6+(i%3)*54.0,6+(i/3)*40.0,52,36,pad_faces[i],HKey,keys[i]);
        button(6,166,79,36,L"지움",HKey,1,true,false,SPlain,FSmall);
        button(87,166,79,36,L"확인",HKey,13,true,false,SPrimary,FSmall);
    });
}
static void chip_pad(const std::vector<map_draw::ChipRect> &rects,int bw,int bh) {   // the number pad beside the number being typed
    using namespace gfx;const map_draw::ChipRect *at=nullptr;int below=0;
    if(m.chip_edit && m.text_field==TfNum)for(const map_draw::ChipRect &r:rects)if(!at && r.hots)for(const HotRect &h:*r.hots)if(!at && h.id==HChip && h.arg==m.chip_edit-1) {at=&r;below=h.y0;}
    if(!at) {hide_surface(SurfPad);return;}
    int x=at->x+at->w+X(8),y=at->y+std::min(below,X(112))-X(40);if(x+X(172)>bw)x=at->x-X(180);
    x=std::max(0,x);y=std::max(0,std::min(y,bh-X(210)));
    pad_surface(x,y);
}
static unsigned open_place() {   // the one whose card is open: a base, or a town / port
    return ui_mode()!=ModeOfficers || m.people_all?0u:m.base_detail?m.base_detail:m.place_sel?PlaceTown|m.place_sel:0u;
}
static void update_chips(const sedit::World &w,unsigned hex) {
    const bool ready=gfx::faces[gfx::FSmall] && map_draw::grid().ok && ui_mode()!=ModeTable && ui_mode()!=ModeForm && !session::blocked;
    static unsigned labels_were,swapped_at;static uint64_t list_was;static std::vector<map_draw::Chip> labels;
    const unsigned kind=!ready?0u:search_on()?2u:provinces_on()?1u:0u;if(kind!=labels_were) {labels_were=kind;labels.clear();label_epoch=label_epoch+1;}
    if(kind==1)update_provinces(w,labels);else if(kind==2)update_spots(w,labels);
    std::vector<map_draw::Chip> list=labels;std::vector<map_draw::ChipRect> rects;std::vector<unsigned> need;int bw=0,bh=0;
    if(ready) {
        AcquireSRWLockShared(&lock);need=map_draw::chips_wanted;rects=map_draw::chip_rects;bw=buffer_w;bh=buffer_h;ReleaseSRWLockShared(&lock);
        for(const map_draw::ChipRect &r:rects)need.push_back(r.key);
        const uint64_t hover=hover_on(OverChip);const unsigned over=InterlockedCompareExchange(&over_surface,0,0)==OverChip?static_cast<unsigned>(InterlockedCompareExchange(&over_chip,0,0)):0u;
        const unsigned town=town_at(w,hex),under=over>=PlNumbers && over<PlFace?over&PlacePart:over?0u:town?PlaceTown|town:hex<sedit::HexCount?base_pick(hex):0u;
        const unsigned typing=m.chip_edit?(m.chip_edit-1)>>8:0u,open=open_place(),mode=view::now();const float k=static_cast<float>(gfx::s);
        const bool land_page=view::group()==1,walls=!land_page || mode!=view::NumsOff;
        static uint64_t ground;const uint64_t ground_now=Hasher().add(u64(edit::current.ops.size())).add(u64(edit::undo.size())).add(u64(edit::dirty)).add(u64(map_rev)).add(static_cast<uint64_t>(gfx::s*100000)).h;
        const bool moved=ground!=ground_now || place_states.empty();static float size_was;const bool size=size_was!=k;size_was=k;ground=ground_now;
        if(moved || size) {   // where everything stands
            std::vector<unsigned> there;
            const auto put=[&](unsigned pl,unsigned cell) {
                if(!cell || cell>=sedit::HexCount)return;
                float at[3];if(!map_draw::cell_world(cell,at))return;
                there.push_back(pl);PlaceState &c=place_states[pl];const bool other=c.cell!=cell;c.cell=cell;c.at={at[0],at[1],at[2]};
                if(size || other)c.placed=c.measured=false;
                if(!c.placed)usual_place(pl,c,k);
            };
            for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b)) {uint8_t *bd=sedit::base_at(w,b)?sedit::building_at(w,b):nullptr;if(bd)put(b,sedit::field<uint16_t>(bd,sedit::off::BuildingCell));}
            for(unsigned a=1;a<=sedit::MaxArea;++a)if(town_kind(sedit::area_kind_now(w,a)))put(PlaceTown|a,area_centre(w,a));
            for(auto it=place_states.begin();it!=place_states.end();)if(std::find(there.begin(),there.end(),it->first)==there.end())it=place_states.erase(it);else ++it;
        }
#ifndef SEDIT_HARNESS
        static float last_camera[16];float camera[16];const bool seen=map_draw::read_camera(camera),still=seen && !memcmp(camera,last_camera,sizeof(camera));
        if(seen)memcpy(last_camera,camera,sizeof(camera));
        static float zoom;const float zoom_now=map_draw::cell_px;   // another zoom: the plates are measured again
        if(still && std::fabs(zoom_now-zoom)>zoom*0.06f) {zoom=zoom_now;for(auto &c:place_states) {c.second.measured=false;c.second.asked=0;}}
#endif
        const bool near_by=map_draw::cell_px*1080.0f>=44.0f*static_cast<float>(bh);   // the second column stands there from this zoom on; before it, for the place pointed at or open
        std::sort(need.begin(),need.end());need.erase(std::unique(need.begin(),need.end()),need.end());
        unsigned budget=12;const uint64_t scale=static_cast<uint64_t>(gfx::s*100000);
        for(auto &entry:place_states) {
            const unsigned pl=entry.first;PlaceState &c=entry.second;const bool is_town=(pl&PlaceTown)!=0,chosen=pl==open || chip_chosen(pl),strong=chosen || pl==under || pl==typing;
            const auto needed=[&](unsigned key) {return std::binary_search(need.begin(),need.end(),key);};
#ifndef SEDIT_HARNESS
            if(still && !c.measured && c.asked<24 && now_ms()>=c.seen_at+140 && (needed(PlNumbers|pl) || needed(PlWall|pl) || needed(PlName|pl))) {c.seen_at=now_ms();measure_label(w,pl,c,camera,static_cast<float>(bw),static_cast<float>(bh));}
#endif
            const auto hover_of=[&](unsigned key) {return over==key?hover:0ull;};
            const auto typed_key=[&](Hasher &key) {if(typing==pl)key.add(u64(m.chip_edit)).add(m.text).add(comp_now).add(u64(static_cast<unsigned>(m.text_field)));};
            const auto send=[&](Pic &p,unsigned id,float dx,float dy,float near_px,unsigned layer) {
                p.chip.key=id|pl;p.chip.at=c.at;p.chip.dx=dx;p.chip.dy=dy;p.chip.strong=strong;p.chip.near_px=near_px;p.chip.layer=(strong?0u:8u)+layer;list.push_back(p.chip);
            };
            if(pl==open && place_area(w,pl)) {   // the name first: nothing of the others may lie on it
                const double wide=std::max(150.0,static_cast<double>(c.name_w)/gfx::s);Hasher key;const unsigned a=place_area(w,pl);const uint64_t hv=hover_of(PlName|pl);const bool writes=m.text_field==TfPlace && m.text_about==about_of(AbArea,a);
                key.add(hv).add(scale).add(static_cast<uint64_t>(wide*8)).add(place_shown_name(w,a)).add(u64(writes));if(writes)key.add(m.text).add(comp_now).add(u64(m.caret));
                if(budget && make_pic(c.name,wide,NameH,hv,key.h,[&]{draw_name(w,pl,wide);}))--budget;
                send(c.name,PlName,c.mid-static_cast<float>(wide/2)*k,c.middle-static_cast<float>(NameH/2)*k,0,0);
            }
            const bool buttons=pl==open && !is_town;const PlateColumns cols=plate_columns(pl,mode,strong || (near_by && !is_town));
            if(cols.count() || buttons) {
                const double wide=plate_width(cols,buttons),high=cols.high()*ChipRow+(buttons?PlateButtons:0);const unsigned id=PlNumbers|pl;
                if(needed(id) || !c.numbers.chip.rev) {
                    Hasher key;const uint64_t hv=hover_of(id);key.add(hv).add(scale).add(u64(chosen)).add(u64(buttons)).add(u64(m.owner_target==pl));
                    for(unsigned n=0;n<2;++n) {key.add(u64(cols.rows[n]));for(unsigned i=0;i<cols.rows[n];++i)key.add(static_cast<uint64_t>(chip_value(w,pl,cols.f[n][i])));}
                    typed_key(key);
                    if(needed(id) && budget && make_pic(c.numbers,wide,high,hv,key.h,[&]{draw_plate(w,pl,cols,buttons,chosen,wide,high);}))--budget;
                }
                const float beside=c.right+(is_town?8.0f:20.0f)*k,name_end=pl==open?c.mid+static_cast<float>(std::max(150.0,static_cast<double>(c.name_w)/gfx::s)/2+8)*k:beside;   // right of the name that is written in
                send(c.numbers,PlNumbers,std::max(beside,name_end),c.middle-static_cast<float>(cols.count()?cols.high()*ChipRow/2:PlateButtons/2)*k,is_town?33.0f:22.0f,is_town?3u:1u);
            }
            if(!is_town && walls && sedit::building_at(w,pl)) {
                const unsigned id=PlWall|pl;const bool wide_open=pl==open || over==id || (typing==pl && ((m.chip_edit-1)&255u)==sedit::BaseFieldGateCap);const double wide=wide_open?WallOpenW:WallW,high=wide_open?WallOpenH:WallH;
                Hasher key;const uint64_t hv=hover_of(id);key.add(hv).add(scale).add(u64(wide_open)).add(static_cast<uint64_t>(chip_value(w,pl,sedit::BaseFieldDurability))).add(static_cast<uint64_t>(chip_value(w,pl,sedit::BaseFieldGateCap)));if(wide_open)typed_key(key);
                if(needed(id) && budget && make_pic(c.wall,wide,high,hv,key.h,[&]{draw_wall(w,pl,wide_open);}))--budget;
                const float left=std::min(c.mid-static_cast<float>(wide/2)*k,c.right+16*k-static_cast<float>(wide)*k);   // never under its own numbers
                send(c.wall,PlWall,left,c.middle+static_cast<float>(NameH/2+2)*k,22,2);
            }
        }
        {   // the part of the screen no window of ours covers (edui1227)
            int box[4]={gfx::X(8),gfx::X(86),bw-gfx::X(8),bh-gfx::X(8)};
            if(!panel_off) {const int wide=pix_w+gfx::X(16+8);if(panel_right)box[2]=bw-wide;else box[0]=wide;}
            for(const unsigned id:{static_cast<unsigned>(SurfRecent),static_cast<unsigned>(SurfFaces),static_cast<unsigned>(SurfGuide)})if(const Surface &f=surfaces[id];f.rev) {if(id==SurfRecent)box[1]=std::max(box[1],f.y+f.h+gfx::X(8));else box[3]=std::min(box[3],f.y-gfx::X(8));}
            AcquireSRWLockExclusive(&lock);memcpy(map_draw::free_box,box,sizeof(box));ReleaseSRWLockExclusive(&lock);
        }
        map_faces(w,list);
        std::stable_sort(list.begin(),list.end(),[](const map_draw::Chip &a,const map_draw::Chip &b) {return a.layer<b.layer;});
    } else place_states.clear();
    Hasher now;for(const map_draw::Chip &c:list)now.add(u64(c.key)|u64(c.rev)<<32).add(u64(static_cast<uint32_t>(static_cast<int>(c.dx*4)))|u64(static_cast<uint32_t>(static_cast<int>(c.dy*4)))<<32).add(u64(c.layer)|u64(c.strong)<<8).add(static_cast<uint64_t>(c.near_px)).add(u64(static_cast<uint32_t>(static_cast<int>(c.at.x*8)))|u64(static_cast<uint32_t>(static_cast<int>(c.at.y*8)))<<32).add(u64(static_cast<uint32_t>(static_cast<int>(c.at.z*8))));
    if(now.h!=list_was || !swapped_at || swapped_at!=map_draw::chips_rev) {
        list_was=now.h;const bool none=list.empty();AcquireSRWLockExclusive(&lock);map_draw::chips.swap(list);swapped_at=++map_draw::chips_rev;if(none)map_draw::chip_rects.clear();ReleaseSRWLockExclusive(&lock);
    }
    if(ready)chip_pad(rects,bw,bh);else if(ui_mode()!=ModeForm)hide_surface(SurfPad);   // edui1228: there it stands beside a number of its own (form_surfaces)
}
// ---- presses
static void choose_town(unsigned a) {   // the card of a town or a port
    choose_base(0);m.place_sel=a;
}
static void choose_place(unsigned pl) {if(pl&PlaceTown)choose_town(pl&(PlaceTown-1));else choose_base(pl);}
static void choose_chip(unsigned b) {const auto it=std::find(m.chip_sel.begin(),m.chip_sel.end(),b);if(it!=m.chip_sel.end())m.chip_sel.erase(it);else m.chip_sel.push_back(b);}
// One value for every chosen place (each within its own cap), one 되돌리기.
static void chip_apply(unsigned f,long long v) {
    const sedit::World w=game_world();unsigned done=0;
    for(unsigned b:m.chip_sel) {
        if(!chip_on(w,b,f))continue;
        const long long to=std::max(f==sedit::BaseFieldGateCap?100ll:0ll,std::min<long long>(chip_limit(w,b,f),v));if(to==chip_value(w,b,f))continue;
        const size_t before=edit::undo.size();const unsigned dirty=edit::dirty;
        if(!(f>=ChipSum?set_area_field(place_area(w,b),f-ChipSum,static_cast<uint32_t>(to)):live_tail(sedit::Op{sedit::OpKind::BaseFieldSet,b,f,static_cast<uint32_t>(to)})))continue;
        if(done && (edit::dirty!=dirty || edit::undo.size()!=before) && !edit::undo.empty())edit::undo.back().joined=true;
        ++done;
    }
    session::say(L"거점 "+std::to_wstring(done)+L"곳의 "+chip_name(f)+L" 수치를 함께 바꿨습니다.");
    editor_log("scenario_editor_chip_many",f|(done<<8),static_cast<unsigned>(v));
}
static unsigned chip_step_arg(unsigned f) {return f>=ChipSum?0x420+f-ChipSum:0x400+f;}
static void chip_press(unsigned arg,bool shift) {
    const sedit::World w=game_world();const unsigned b=arg>>8,f=arg&255u;
    if(m.text_field)end_text(true);
    if(!chip_on(w,b,f)) {drop_focus();return;}
    if(shift) {choose_chip(b);drop_focus();session::say(m.chip_sel.empty()?std::wstring(L"고른 거점이 없습니다."):L"거점 "+std::to_wstring(m.chip_sel.size())+L"곳을 골랐습니다. 숫자를 눌러 값을 쓰면 모두 바뀝니다.");return;}
    if(!m.chip_sel.empty() && !chip_chosen(b))m.chip_sel.clear();
    if(ui_mode()==ModeOfficers && (open_place()!=b || m.person>=0))choose_place(b);   // on the other pages a number is only a number: the page stays
    m.num_arg=chip_step_arg(f);m.num_about=chip_about(w,b,f);num_meta[num_key(m.num_about,m.num_arg)]=NumMeta{chip_value(w,b,f),f==sedit::BaseFieldGateCap?100ll:0ll,chip_limit(w,b,f)};
    start_text(TfNum,0,m.num_about);
    if(m.text_field==TfNum)m.chip_edit=arg+1;else drop_focus();
}
static void chip_wheel(unsigned arg,int dir,bool shift) {
    const unsigned b=arg>>8,f=arg&255u;const sedit::World w=game_world();
    if(m.text_field==TfNum) {end_text(true);drop_focus();}
    if(chip_on(w,b,f))step(chip_step_arg(f),dir,shift,chip_about(w,b,f));
}
// Tab in a name (DESIGN 8-5): the next place, city after city, each followed by the gates, towns and ports of its land.
static unsigned next_name(const sedit::World &w,unsigned area,int dir) {
    std::vector<std::array<unsigned,3>> all;
    for(unsigned a=1;a<=sedit::MaxArea;++a)if(sedit::area_kind_now(w,a)) {const unsigned own=area_place_base(w,a);all.push_back({own?(sedit::city_number(own)?own:std::max(1u,area_home_base(w,a))):area_home_base(w,a),own && sedit::city_number(own)?0u:own?1u:2u,a});}
    std::sort(all.begin(),all.end());
    for(size_t i=0;i<all.size();++i)if(all[i][2]==area)return all[(i+all.size()+static_cast<size_t>(dir>0?1:all.size()-1))%all.size()][2];
    return 0;
}
static bool places_on();static void place_name_next(int dir);
static void name_next(int dir) {
    if(places_on()) {place_name_next(dir);return;}
    const unsigned about=m.text_about;const sedit::World w=game_world();const unsigned a=about>>24==AbArea?next_name(w,about&0xFFFFFFu,dir):0u;
    end_text(true);if(!a) {drop_focus();return;}
    if(ui_mode()==ModeOfficers) {const unsigned b=area_place_base(w,a);choose_place(b?b:PlaceTown|a);}else if(ui_mode()==ModeArea)choose_area(a);
    look_at(area_centre(w,a));start_text(TfPlace,0,about_of(AbArea,a));if(m.text_field!=TfPlace)drop_focus();
}
