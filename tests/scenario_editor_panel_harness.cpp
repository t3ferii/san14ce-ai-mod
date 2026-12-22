// Panel raster check of SAN14_ScenarioEditor.dll (user 2026-12-03 「너가 시각적으로 잘 맞게 컨펌해봐」, 「해상도 문제는 아니고 UI자체
// 문제야」): the real panel code (scenario_editor_ui.inl, GDI, bundled Noto Sans KR) draws every panel state on a fake world with long
// names; each picture is written as PNG and every text-fit miss (gfx::miss: width, height, button padding, paragraph) is listed.
// A mock check without the game, not an in-game check. Usage: scenario_editor_panel_harness.exe <fonts dir> <png dir>
#define SEDIT_HARNESS
#include "../src/scenario_editor_dll.cpp"
#include <map>
static std::wstring harness_fonts;
static std::vector<std::wstring> font_dirs() {return {harness_fonts};}
// ---- fake world (same table layout as tests/scenario_editor_fixture.cpp) with Korean names of the longest lengths the game uses
struct Fake {
    std::vector<uint8_t> root=std::vector<uint8_t>(0x90000,0);
    std::vector<std::unique_ptr<uint8_t[]>> objects;std::vector<size_t> sizes;
    uint8_t *make(unsigned table,unsigned id,size_t size=0x200) {
        objects.emplace_back(new uint8_t[size]());sizes.push_back(size);uint8_t *o=objects.back().get();
        *reinterpret_cast<uint8_t **>(root.data()+table+static_cast<size_t>(id)*8)=o;return o;
    }
};
static Fake fake;
static bool (*harness_alive)(uint8_t *);   // nullptr: every object is in use
static sedit::World harness_world() {return sedit::World{fake.root.data(),harness_alive};}
static void put_name(uint8_t *o,unsigned at,const wchar_t *s,unsigned max) {
    for(unsigned i=0;i<max && s[i];++i)sedit::field<uint16_t>(o,at+i*2)=static_cast<uint16_t>(s[i]);
}
static void build_world() {
    using namespace sedit;
    Fake &f=fake;
    static const wchar_t *const areas[]={L"하내",L"진류 북쪽",L"영천",L"남양 서쪽",L"강하",L"여남 동쪽 들",L"회계",L"교지"};
    for(unsigned h=0;h<HexCount;++h) {
        uint8_t *x=f.make(off::HexTable,h,0x40);
        field<uint8_t>(x,off::HexTerrain)=static_cast<uint8_t>(1+(h/7)%14);
        field<uint16_t>(x,off::HexArea)=static_cast<uint16_t>(1+(h/MapSide)/28);
    }
    for(unsigned a=1;a<=8;++a) {
        uint8_t *o=f.make(off::AreaTable,a,0x100);put_name(o,off::AreaName,areas[a-1],9);
        field<uint8_t>(o,off::AreaHomeBase)=static_cast<uint8_t>(a);field<uint16_t>(o,off::AreaTiles)=static_cast<uint16_t>(MapSide*28);
    }
    for(unsigned id=1;id<=MaxForce;++id)f.make(off::ForceTable,id,0x200);
    for(unsigned id=1;id<=MaxCorps;++id)f.make(off::CorpsTable,id,0x40);
    static const wchar_t *const sur[]={L"제갈",L"하후",L"사마",L"공손",L"조",L"유",L"손",L"관",L"장",L"마",L"황보",L"태사"};
    static const wchar_t *const giv[]={L"근",L"돈",L"의",L"찬",L"운",L"비",L"권",L"우",L"패",L"초",L"숭",L"자의"};
    for(unsigned id=0;id<=MaxPerson;++id) {
        uint8_t *p=f.make(off::PersonTable,id,0x200);field<uint16_t>(p,off::PersonNumber)=static_cast<uint16_t>(id);
        if(id) {
            *reinterpret_cast<uint8_t **>(f.root.data()+off::PersonNumbers+static_cast<size_t>(id)*8)=p;
            put_name(p,off::PersonSurname,sur[id%12],7);put_name(p,off::PersonGiven,giv[(id/12)%12],7);
            field<uint8_t>(p,off::PersonStatus)=static_cast<uint8_t>(id<=400?1+(id%9):0);
            for(unsigned k=0;k<5;++k)p[0xEC+k]=static_cast<uint8_t>(40+(id*7+k*13)%81);
            field<uint16_t>(p,off::PersonLocation)=static_cast<uint16_t>(1+id%51);field<uint16_t>(p,off::PersonHome)=static_cast<uint16_t>(1+id%51);
            field<uint8_t>(p,off::PersonLoyalty)=90;field<uint16_t>(p,off::PersonBirth)=160;field<uint16_t>(p,off::PersonDeath)=230;field<uint16_t>(p,off::PersonAppear)=180;
            for(unsigned k=0;k<TraitSlots;++k)field<uint16_t>(p,off::PersonTraits+k*2)=static_cast<uint16_t>(k<4?1+(id+k*31)%120:0);
            for(unsigned k=0;k<8;++k)field<uint16_t>(p,off::PersonLikes+k*2)=static_cast<uint16_t>(k<3?1+(id+k+1)%400:0);
        }
    }
    for(unsigned id=1;id<=MaxBuilding;++id)f.make(off::BuildingTable,id,0x40);
    static const wchar_t *const cities[]={L"낙양",L"장안",L"업",L"허창",L"완",L"양양",L"강릉",L"건업",L"오",L"회계",L"성도",L"한중",L"무위",L"계",L"북평",L"남피"};
    for(unsigned id=1;id<FirstGate;++id) {uint8_t *o=f.make(off::CityTable,id,0x100);put_name(o,off::BaseName,cities[id%16],4);}
    static const wchar_t *const gates[]={L"호로관",L"함곡관",L"무관",L"동관",L"검각",L"양평관",L"가맹관",L"면죽관",L"호관",L"수춘관",L"합비신성"};
    for(unsigned i=0;i<11;++i) {uint8_t *g=f.make(off::GateTable,i,0x100);field<uint8_t>(g,off::GateNumber)=static_cast<uint8_t>(i);put_name(g,off::BaseName,gates[i?i-1:10],8);}   // local378: +0x10 = table index, #0 empty
    const World w=harness_world();
    for(unsigned force=1;force<=12;++force) {
        field<uint16_t>(force_at(w,force),off::ForceRuler)=static_cast<uint16_t>(force*9);
        uint8_t *c=corps_at(w,force);field<uint8_t>(c,off::CorpsForce)=static_cast<uint8_t>(force);field<uint8_t>(c,off::CorpsOrder)=1;field<uint16_t>(c,off::CorpsLeader)=static_cast<uint16_t>(force*9);
        field<uint8_t>(person_num(w,force*9),off::PersonStatus)=StRuler;field<uint8_t>(person_num(w,force*9),off::PersonCorps)=static_cast<uint8_t>(force);
    }
    for(unsigned b=1;b<=MaxBase;++b)if(uint8_t *o=base_at(w,b)) {
        field<uint8_t>(o,off::BaseCorps)=static_cast<uint8_t>(b<=36?1+b%12:0);field<uint32_t>(o,off::BaseTroops)=b*2357;field<uint8_t>(o,off::BaseMorale)=70;
        field<uint16_t>(o,off::BaseDurabilityCap)=12000;
        if(uint8_t *bd=building_at(w,b)) {field<uint8_t>(bd,off::BuildingOwner)=static_cast<uint8_t>(base_force(w,b));field<uint16_t>(bd,off::BuildingDurability)=9000;}
    }
    static const wchar_t *const traits[]={L"통찰",L"조정",L"백마장사",L"신산귀모",L"장강의패자",L"용장",L"철벽",L"명경지수",L"귀모",L"화신"};
    for(unsigned t=1;t<=MaxTrait;++t) {
        uint8_t *o=f.make(off::TraitTable,t,0x100);
        if(t>120 && t<FirstFreeTrait)continue;
        if(t<FirstFreeTrait)put_name(o,off::TraitName,traits[t%10],off::TraitNameChars);
        o[off::TraitCond]=static_cast<uint8_t>(t%4==0?20:t%3);field<int32_t>(o,off::TraitCond+4)=t%4==0?3000:3;
        o[off::TraitEffect]=static_cast<uint8_t>(4+t%17);field<int16_t>(o,off::TraitEffect+2)=static_cast<int16_t>(t%5==0?-2:2+t%3);
        o[off::TraitEffect+4]=static_cast<uint8_t>(t%2?0:62);field<int16_t>(o,off::TraitEffect+6)=20;
    }
    static const wchar_t *const tactics[]={L"돌격",L"일기당천",L"낙석계",L"화시",L"난사",L"고무",L"요격",L"함선돌진"};
    for(unsigned t=1;t<=120;++t) {
        uint8_t *o=f.make(off::TacticTable,t,0x100);put_name(o,0x10,tactics[t%8],12);
        o[off::TacticKind]=static_cast<uint8_t>(1+t%18);o[off::TacticKind+1]=static_cast<uint8_t>(t%3?0:5);o[off::TacticRange]=2;o[off::TacticPower1]=120;
        field<uint32_t>(o,off::TacticMask)=0x3FFFFEu;o[0x41]=static_cast<uint8_t>(1+t%8);field<uint16_t>(o,0x42)=static_cast<uint16_t>(40+t);
    }
    static const wchar_t *const treasures[]={L"청룡언월도",L"적토마",L"맹덕신서",L"손자병법",L"의천검",L"쌍고검"};
    for(unsigned t=1;t<=60;++t) {
        uint8_t *o=f.make(off::TreasureTable,t,0x80);put_name(o,off::TreasureName,treasures[t%6],off::TreasureNameChars);
        o[off::TreasureKind]=static_cast<uint8_t>(1+t%20);o[0x45]=static_cast<uint8_t>(1+t%5);o[0x46]=static_cast<uint8_t>(t%20);o[0x49]=static_cast<uint8_t>(t%100);
        o[off::TreasureState]=static_cast<uint8_t>(t%3);field<uint16_t>(o,off::TreasureOwner)=static_cast<uint16_t>(t*3);field<uint16_t>(o,off::TreasureLocation)=static_cast<uint16_t>(1+t%8);
    }
    for(unsigned k=1;k<=MaxFormation;++k) {
        uint8_t *o=f.make(off::FormationTable,k,0x100);
        for(unsigned s=0;s<FormationFields;++s)o[formation_field(s).offset]=static_cast<uint8_t>(formation_field(s).max);
    }
    static const wchar_t *const policies[]={L"둔전제",L"상업진흥",L"청주병",L"군사교련",L"이민족회유",L"병량수송"};
    for(unsigned id=1;id<=MaxPolicy;++id) {uint8_t *o=f.make(off::PolicyTable,id,0x80);put_name(o,0x10,policies[id%6],6);}
    static const wchar_t *const posts[]={L"대장군",L"표기장군",L"거기장군",L"위장군",L"진군장군",L"편장군",L"아문장",L"도위"};
    for(unsigned id=1;id<=MaxPost;++id) {   // the first twenty as in the game: a 관작 the ruler needs, 지휘병사, 봉록 and what it adds
        uint8_t *o=f.make(PostTable,id,0x60);if(id>20)continue;put_name(o,0x10,posts[id%8],6);
        o[PostRankReq]=static_cast<uint8_t>(1+(id-1)*8/20);field<uint16_t>(o,PostTroops)=static_cast<uint16_t>(15000-id*400);o[PostSalary]=static_cast<uint8_t>(60-id*2);
        for(unsigned k=0;k<4;++k)o[PostStats+k]=static_cast<uint8_t>((id+k)%4);
    }
    // v7 지역이점: the 17 original names and effects (fixdata table 35); 주 s holds advantage 1 + (s - 1) % 17, city b sits in 주 1 + b % 22
    static const wchar_t *const geos[]={L"",L"교오",L"교선",L"위신",L"중평",L"공장",L"용간",L"충지",L"지연",L"대진",L"안식",L"교강",L"교월",L"천축",L"학궁",L"수사",L"귀상",L"교만"};
    static const uint8_t gk[18][4]={{0,0,0,0},{1,0,46,0},{1,0,47,0},{13,12,0,30},{9,0,5,0},{3,4,20,20},{11,0,50,0},{8,0,150,0},{5,0,5,0},{2,0,4,0},
        {2,0,3,0},{1,0,48,0},{1,0,49,0},{2,0,1,0},{6,7,20,5},{10,0,20,0},{2,0,2,0},{1,0,50,0}};
    for(unsigned id=1;id<=MaxGeo;++id) {
        uint8_t *o=f.make(GeoTable,id,0xB8);put_name(o,GeoName,geos[id],GeoNameChars);
        o[GeoNeed]=static_cast<uint8_t>(1+id%4);o[GeoKind]=gk[id][0];o[GeoKind+1]=gk[id][1];o[GeoValue]=gk[id][2];o[GeoValue+1]=gk[id][3];
        put_name(o,GeoDesc,names::geo_description(gk[id][0],gk[id][2],gk[id][1],gk[id][3],GeoDescChars).c_str(),GeoDescChars);
    }
    // the 주 as the game has them: one 지역이점 each, the tribes' five without one
    static const wchar_t *const states[]={L"",L"유주",L"병주",L"기주",L"청주",L"서주",L"회남",L"연주",L"예주",L"사례",L"경조",L"량주",L"양주",L"교주",L"형주북부",L"형주남부",L"익주",L"남중",L"오환",L"선비",L"강",L"산월",L"남만"};
    for(unsigned st=1;st<=MaxState;++st) {uint8_t *o=f.make(StateTable,st,0x40);put_name(o,0x10,states[st],6);o[StateGeo]=static_cast<uint8_t>(st<=MaxGeo?st:0);}
    for(unsigned b=1;b<FirstGate;++b)if(uint8_t *c=base_at(w,b))c[CityState]=static_cast<uint8_t>(b>=FirstTribeCity?18+b-FirstTribeCity:1+b%MaxGeo);
}
// ---- PNG (stored deflate blocks)
static uint32_t crc_table[256];
static void crc_init() {for(uint32_t n=0;n<256;++n) {uint32_t c=n;for(int k=0;k<8;++k)c=c&1?0xEDB88320u^(c>>1):c>>1;crc_table[n]=c;}}
static uint32_t crc(const uint8_t *p,size_t n,uint32_t c=0xFFFFFFFFu) {for(size_t i=0;i<n;++i)c=crc_table[(c^p[i])&255]^(c>>8);return c;}
static void be32(std::string &o,uint32_t v) {o+=static_cast<char>(v>>24);o+=static_cast<char>(v>>16);o+=static_cast<char>(v>>8);o+=static_cast<char>(v);}
static void chunk(std::string &out,const char *type,const std::string &data) {
    be32(out,static_cast<uint32_t>(data.size()));
    std::string body=std::string(type,4)+data;out+=body;
    be32(out,crc(reinterpret_cast<const uint8_t *>(body.data()),body.size())^0xFFFFFFFFu);
}
static bool write_png(const std::wstring &path,const uint32_t *px,int w,int h) {
    std::string raw;raw.reserve(static_cast<size_t>(h)*(static_cast<size_t>(w)*3+1));
    for(int y=0;y<h;++y) {raw+='\0';for(int x=0;x<w;++x) {const uint32_t c=px[static_cast<size_t>(y)*w+x];raw+=static_cast<char>((c>>16)&255);raw+=static_cast<char>((c>>8)&255);raw+=static_cast<char>(c&255);}}
    std::string z="\x78\x01";uint32_t a=1,b=0;
    for(unsigned char c:raw) {a=(a+c)%65521;b=(b+a)%65521;}
    for(size_t i=0;i<raw.size();) {
        const size_t n=std::min<size_t>(65535,raw.size()-i);const bool last=i+n==raw.size();
        z+=static_cast<char>(last?1:0);z+=static_cast<char>(n&255);z+=static_cast<char>(n>>8);z+=static_cast<char>(~n&255);z+=static_cast<char>((~n>>8)&255);
        z.append(raw,i,n);i+=n;
    }
    be32(z,(b<<16)|a);
    std::string png="\x89PNG\r\n\x1a\n",ihdr;be32(ihdr,static_cast<uint32_t>(w));be32(ihdr,static_cast<uint32_t>(h));ihdr+="\x08\x02\x00\x00\x00";ihdr.resize(13);
    ihdr[8]=8;ihdr[9]=2;ihdr[10]=0;ihdr[11]=0;ihdr[12]=0;
    chunk(png,"IHDR",ihdr);chunk(png,"IDAT",z);chunk(png,"IEND",std::string());
    return write_file(path,png);
}
// ---- states
struct State {const char *name;void (*set)();};
static void set_trait(unsigned id,unsigned c1,int v1,unsigned c2,int v2,unsigned e1,int x1,unsigned e2,int x2) {
    using namespace sedit;
    uint8_t *o=trait_at(game_world(),id);if(!o)return;
    put_name(o,off::TraitName,L"시험개성",off::TraitNameChars);
    o[off::TraitCond]=static_cast<uint8_t>(c1);field<int32_t>(o,off::TraitCond+4)=v1;o[off::TraitCond+8]=static_cast<uint8_t>(c2);field<int32_t>(o,off::TraitCond+12)=v2;
    o[off::TraitEffect]=static_cast<uint8_t>(e1);field<int16_t>(o,off::TraitEffect+2)=static_cast<int16_t>(x1);
    o[off::TraitEffect+4]=static_cast<uint8_t>(e2);field<int16_t>(o,off::TraitEffect+6)=static_cast<int16_t>(x2);
}
static void base_state() {panel::reset();sedit::live_stat_cap()=sedit::StatCapBase;panel::panel_right=false;panel::m.tab=panel::TabTerrain;session::message.clear();session::blocked=false;session::file=L"조조 독주 시험.txt";session::title=L"반동탁연합 편집 1";}
static void menu_state(unsigned area,unsigned kind,unsigned page,bool ground) {   // the area's centre gets that ground and (city 5 / gate 53) its building
    using namespace sedit;const World w=game_world();
    const unsigned c=(area-1)*28*MapSide+10*MapSide+60,b=kind==TerrainCity?5u:kind==TerrainGate?53u:0u;
    field<uint16_t>(area_at(w,area),off::AreaCenter)=static_cast<uint16_t>(c);uint8_t *h=hex_at(w,c);
    field<uint8_t>(h,off::HexTerrain)=static_cast<uint8_t>(kind);field<uint16_t>(h,off::HexFacility)=static_cast<uint16_t>(b);
    if(b) {field<uint8_t>(building_at(w,b),off::BuildingType)=static_cast<uint8_t>(b<FirstGate?1:2);field<uint16_t>(building_at(w,b),off::BuildingCell)=static_cast<uint16_t>(c);}
    panel::m.menu_on=true;panel::m.menu_area=area;panel::m.menu_hex=c;panel::m.menu_page=page;panel::m.menu_ground=ground;panel::m.area=area;
}
static void menu_tribe(unsigned page,ULONGLONG armed) {
    using namespace sedit;menu_state(5,16,page,false);const World w{fake.root.data(),nullptr};const unsigned c=panel::m.menu_hex;
    field<uint16_t>(hex_at(w,c),off::HexFacility)=47;uint8_t *bd=building_slot(w,47);field<uint8_t>(bd,off::BuildingType)=1;field<uint16_t>(bd,off::BuildingCell)=static_cast<uint16_t>(c);
    field<uint8_t>(corps_raw(w,46),off::CorpsForce)=46;field<uint8_t>(base_slot(w,47),off::BaseCorps)=46;panel::m.tribe_armed=armed;panel::m.tribe_armed_for=5;
}
static const State states[]={
    {"terrain_cells",[]{panel::m.tool=panel::ToolTerrain;panel::m.terrain=9;}},
    {"terrain_height",[]{panel::m.tool=panel::ToolHeight;panel::m.height=-1850;panel::m.radius=2;}},   // v10 높이 붓
    {"terrain_height_zero",[]{panel::m.tool=panel::ToolHeight;panel::m.height=0;}},
    {"terrain_height_pick",[]{panel::m.tool=panel::ToolHeightPick;panel::m.height=2000;}},
    // v10 footer: an entry with a file shows 저장 / 새로 저장 (every other state); a new one the single 「시나리오로 저장」; exit armed
    {"footer_unsaved",[]{session::file.clear();panel::m.exit_armed=~0ull;}},
    {"footer_fork_armed",[]{panel::m.exit_armed=~0ull;session::message=L"「반동탁연합 편집 12」로 새로 저장했습니다. 「반동탁연합 편집 11」 파일은 마지막으로 저장한 그대로 둡니다. 이제부터 저장은 새 시나리오에 합니다.";}},
    {"terrain_natural",[]{panel::m.natural_mode=true;panel::m.tool=panel::ToolNatural;panel::m.natural_last=true;}},
    {"area_units",[]{panel::m.tab=panel::TabArea;panel::m.area=2;panel::m.tool=panel::ToolAreaTransfer;}},
    {"area_units_pick",[]{panel::m.tab=panel::TabArea;panel::m.area=6;panel::m.area_base_pick=true;}},
    {"area_place_town",[]{panel::m.tab=panel::TabArea;panel::m.area=2;panel::m.place_page=true;panel::m.tool=panel::ToolPlaceAdd;panel::m.place_kind=15;}},   // baseid-29
    {"area_place_city",[]{panel::m.tab=panel::TabArea;panel::m.area=2;panel::m.place_page=true;panel::m.tool=panel::ToolPlaceAdd;panel::m.place_kind=16;}},   // baseid-44
    {"area_place_gate",[]{panel::m.tab=panel::TabArea;panel::m.area=6;panel::m.place_page=true;panel::m.tool=panel::ToolPlaceAdd;panel::m.place_kind=17;panel::m.place_home=2;}},
    {"area_place_idle",[]{panel::m.tab=panel::TabArea;panel::m.area=0;panel::m.place_page=true;}},
    {"area_bases",[]{panel::m.tab=panel::TabArea;panel::m.area_mode=1;panel::m.area_base=61;panel::m.tool=panel::ToolTransferFrom;}},
    {"base_owner",[]{panel::m.tab=panel::TabBase;panel::m.owner_force=3;}},
    {"base_detail_list",[]{panel::m.tab=panel::TabBase;panel::m.base_mode=1;}},
    {"base_detail",[]{panel::m.tab=panel::TabBase;panel::m.base_mode=1;panel::m.base_detail=5;}},
    {"base_detail_gate",[]{panel::m.tab=panel::TabBase;panel::m.base_mode=1;panel::m.base_detail=sedit::FirstGate;}},
    {"base_put",[]{panel::m.tab=panel::TabBase;panel::m.base_mode=1;panel::m.base_detail=5;panel::m.put_pick=true;}},
    // v8: officers chosen for 「N명 넣기」 (more than four: the 「외 N명」 tail)
    {"base_put_chosen",[]{panel::m.tab=panel::TabBase;panel::m.base_mode=1;panel::m.base_detail=5;panel::m.put_pick=true;panel::m.put_sel={27,28,40,41,42,43};}},
    {"person_list",[]{panel::m.tab=panel::TabPerson;panel::m.pfilter=0;}},
    // local405: the 무장 panel docked beside the main one (city click: 거점 상세 + that base's officers), chosen rows, a docked officer page
    {"dock_base",[]{panel::open_base_with_people(5);}},
    {"dock_chosen",[]{panel::m.tab=panel::TabTerrain;panel::m.dock=true;panel::m.pfilter=0;panel::m.put_mode=true;panel::m.drag_sel={27,28,40};}},   // local406 무장 넣기
    {"dock_folded",[]{panel::m.tab=panel::TabTerrain;panel::m.dock=false;}},
    {"dock_sort_pad",[]{panel::m.tab=panel::TabBase;panel::m.base_mode=1;panel::m.base_detail=5;panel::m.pfilter=0;panel::m.psort=3;panel::m.pdesc=true;panel::m.text_field=panel::TfNum;panel::m.num_arg=0x400;panel::m.text=L"12";panel::m.caret=2;}},   // local408 정렬·숫자 단추
    {"dock_person_inner",[]{panel::m.tab=panel::TabTerrain;panel::m.person=27;panel::m.page=0;}},   // local408 내면
    {"dock_filters",[]{panel::m.tab=panel::TabTerrain;panel::m.pfilter=0;panel::m.stat_on[0]=panel::m.stat_on[2]=true;panel::m.stat_lo[0]=80;panel::m.stat_lo[2]=70;panel::m.stat_hi[2]=120;panel::m.filter_or=true;panel::m.compat_base=75;panel::m.compat_range=5;}},   // local407
    {"dock_person",[]{panel::m.tab=panel::TabBase;panel::m.base_mode=1;panel::m.base_detail=5;panel::m.dock=true;panel::m.person=27;panel::m.page=1;}},
    {"person_list_filtered",[]{panel::m.tab=panel::TabPerson;panel::m.pforce=3;panel::m.pbase=61;}},
    {"person_trait_pick",[]{panel::m.tab=panel::TabPerson;panel::m.plist_mode=1;}},
    {"person_trait_found",[]{panel::m.tab=panel::TabPerson;panel::m.plist_mode=1;panel::m.trait_find=4;}},
    {"person_bonds",[]{panel::m.tab=panel::TabPerson;panel::m.plist_mode=2;panel::m.bond_of=27;}},
    {"person_stats",[]{panel::m.tab=panel::TabPerson;panel::m.person=27;panel::m.page=0;}},
    {"person_slots",[]{panel::m.tab=panel::TabPerson;panel::m.person=27;panel::m.page=1;}},
    {"person_slot_pick",[]{panel::m.tab=panel::TabPerson;panel::m.person=27;panel::m.page=1;panel::m.picker=sedit::FieldTrait+1;}},
    {"person_relations",[]{panel::m.tab=panel::TabPerson;panel::m.person=27;panel::m.page=2;}},
    {"person_family_pick",[]{panel::m.tab=panel::TabPerson;panel::m.person=27;panel::m.page=2;panel::m.rel_slot=static_cast<int>(sedit::RelSworn);}},   // v11
    {"person_status",[]{panel::m.tab=panel::TabPerson;panel::m.person=28;panel::m.page=3;}},
    {"person_status_serving",[]{panel::m.tab=panel::TabPerson;panel::m.person=27;panel::m.page=3;}},   // v11 관직·태수
    {"person_status_merit_max",[]{panel::m.tab=panel::TabPerson;panel::m.person=29;panel::m.page=3;
        uint8_t *p=sedit::person_num(harness_world(),29);
        sedit::field<uint8_t>(p,sedit::off::PersonMeritRank)=6;sedit::field<int16_t>(p,sedit::off::PersonMerit)=12000;
        sedit::field<uint8_t>(p,sedit::off::PersonMeritTroops)=3;sedit::field<uint8_t>(p,sedit::off::PersonMeritArea)=3;}},   // local409 공로 최대/선택3 (StGovernor)
    {"person_post_pick",[]{panel::m.tab=panel::TabPerson;panel::m.person=27;panel::m.page=3;panel::m.post_pick=true;}},
    {"person_status_dest",[]{panel::m.tab=panel::TabPerson;panel::m.person=28;panel::m.page=3;panel::m.dest=true;}},
    {"person_policy",[]{panel::m.tab=panel::TabPerson;panel::m.person=27;panel::m.page=4;}},
    {"person_policy_pick",[]{panel::m.tab=panel::TabPerson;panel::m.person=27;panel::m.page=4;panel::m.policy_pick=true;}},   // v8
    {"person_stats_200",[]{panel::m.tab=panel::TabPerson;panel::m.person=27;panel::m.page=0;sedit::live_stat_cap()=sedit::StatCapWide;}},   // v8
    {"force",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;}},
    {"force_absorb",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=1;}},
    {"force_corps",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=2;panel::m.corps_sel=0;panel::m.corps_pick=0;}},   // v11
    {"force_corps_pick",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=2;panel::m.corps_sel=0;panel::m.corps_pick=1;}},
    {"force_corps_base",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=2;panel::m.corps_sel=0;panel::m.corps_pick=3;}},
    {"force_corps_leader",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=2;panel::m.corps_sel=0;panel::m.corps_pick=4;panel::m.corps_new_base=1;}},   // local388
    {"dock_person_inner_hover",[]{panel::m.tab=panel::TabBase;panel::m.dock=true;panel::m.person=27;panel::m.page=0;
        panel::hover_now=(static_cast<uint64_t>(panel::HHover)<<32)|(sedit::FieldInner+6);}},
    {"force_create",[]{panel::m.tab=panel::TabForce;panel::m.force_mode=3;panel::m.new_ruler=40;panel::m.new_base=40;panel::m.new_color=7;}},
    {"traits",[]{panel::m.tab=panel::TabTrait;}},
    {"post_fx",[]{panel::m.tab=panel::TabPost;panel::m.post_fx=true;panel::m.post_fx_post=0;}},   // v12 관직 효과
    {"post_fx_post",[]{panel::m.tab=panel::TabPost;panel::m.post_fx=true;panel::m.post_fx_post=1;}},
    {"post_fx_pick",[]{panel::m.tab=panel::TabPost;panel::m.post_fx=true;panel::m.post_fx_post=1;panel::m.post_fx_trait=true;}},
    {"trait_detail",[]{panel::m.tab=panel::TabTrait;panel::m.trait=4;}},
    // v7: the longest sentences (event condition with a radius value, two long effects + a marker; value rows with extreme values)
    {"trait_long_event",[]{panel::m.tab=panel::TabTrait;panel::m.trait=300;set_trait(300,40,99,11,0,98,-32768,88,1);}},
    {"trait_long_values",[]{panel::m.tab=panel::TabTrait;panel::m.trait=6;set_trait(6,20,99999999,30,0,83,1,31,32767);}},
    {"trait_cond27",[]{panel::m.tab=panel::TabTrait;panel::m.trait=258;set_trait(258,27,27,0,0,5,6,0,0);panel::m.trait_pick_field=-1;}},
    {"trait_cond_pick",[]{panel::m.tab=panel::TabTrait;panel::m.trait=4;panel::m.trait_pick_field=0;}},
    {"trait_person_pick",[]{panel::m.tab=panel::TabTrait;panel::m.trait=258;set_trait(258,27,27,0,0,5,6,0,0);panel::m.trait_pick_field=1;}},
    {"tactics",[]{panel::m.tab=panel::TabTactic;}},
    {"tactic_detail",[]{panel::m.tab=panel::TabTactic;panel::m.tactic=7;}},
    {"tactic_kind_pick",[]{panel::m.tab=panel::TabTactic;panel::m.tactic=7;panel::m.tactic_pick_field=0;}},
    {"treasures",[]{panel::m.tab=panel::TabTreasure;}},
    {"treasure_detail",[]{panel::m.tab=panel::TabTreasure;panel::m.treasure=4;}},
    {"treasure_trait_pick",[]{panel::m.tab=panel::TabTreasure;panel::m.treasure=4;panel::m.treasure_trait=true;}},   // ui1210-36 명품 개성
    {"formation",[]{panel::m.tab=panel::TabFormation;panel::m.formation=5;}},
    {"geo",[]{panel::m.tab=panel::TabGeo;}},
    {"geo_detail",[]{panel::m.tab=panel::TabGeo;panel::m.geo=3;}},
    {"geo_detail_tribe",[]{panel::m.tab=panel::TabGeo;panel::m.geo=17;}},
    {"geo_pick",[]{panel::m.tab=panel::TabGeo;panel::m.geo=5;panel::m.geo_pick=true;}},
    {"info",[]{panel::m.tab=panel::TabInfo;session::base_year=190;session::base_fact=1;session::base_intro=L"동탁이 낙양에 들어와 황제를 마음대로 바꾸자, 각지의 제후가 연합군을 일으켰다. 원소를 맹주로 한 연합군이 사수관으로 모인다.";}},
    {"name_typing",[]{panel::m.text_field=panel::TfName;panel::m.text=L"반동탁연합 편집 시험판";panel::m.caret=6;
        session::say(L"「시나리오로 저장」을 누르면 이 이름으로 새로시작 목록에 나옵니다. 같은 이름의 파일이 있으면 그 파일에 덮어씁니다. 되돌리기 기록은 그대로 남습니다.");}},
    // v8 (last: the area states change the fake world): 교역 특전, 성 규모 and the base's areas (인구·치안), the panel at the right edge
    {"face_pick",[]{panel::m.tab=panel::TabInfo;panel::m.face_slot=2;session::base_faces[0]=5;session::base_faces[1]=60;session::base_faces[2]=36;}},   // local403
    {"trade",[]{panel::m.tab=panel::TabTrade;}},
    {"trade_changed",[]{panel::m.tab=panel::TabTrade;*perks::cell(6)=1000;*perks::cell(2)=100;}},
    {"base_detail_size",[]{panel::m.tab=panel::TabBase;panel::m.base_mode=1;panel::m.base_detail=5;base_at(game_world(),5)[0xB8]=4;}},
    {"base_detail_areas",[]{panel::m.tab=panel::TabBase;panel::m.base_mode=1;panel::m.base_detail=5;panel::m.base_lower=1;
        using namespace sedit;const World w=game_world();
        for(unsigned a=5;a<=7;++a) {uint8_t *o=area_at(w,a);field<uint8_t>(o,off::AreaHomeBase)=5;field<uint16_t>(o,off::AreaPopulation)=static_cast<uint16_t>(60000-a*7);o[off::AreaSecurity]=static_cast<uint8_t>(a==6?100:88);}
        panel::m.base_area=6;}},
    {"number_box_typing",[]{panel::m.tab=panel::TabBase;panel::m.base_mode=1;panel::m.base_detail=5;panel::m.base_lower=1;
        using namespace sedit;const World w=game_world();
        for(unsigned a=5;a<=7;++a) {uint8_t *o=area_at(w,a);field<uint8_t>(o,off::AreaHomeBase)=5;field<uint16_t>(o,off::AreaPopulation)=static_cast<uint16_t>(60000-a*7);o[off::AreaSecurity]=static_cast<uint8_t>(a==6?100:88);}
        panel::m.base_area=6;panel::m.text_field=panel::TfNum;panel::m.num_arg=0x420;panel::m.text=L"12345";panel::m.caret=5;}},   // v12 number box
    {"base_detail_gate_areas",[]{panel::m.tab=panel::TabBase;panel::m.base_mode=1;panel::m.base_detail=sedit::FirstGate;panel::m.base_lower=1;}},
    {"right_side",[]{panel::panel_right=true;panel::m.tab=panel::TabTrade;}},
    {"right_side_dock",[]{panel::panel_right=true;panel::m.tab=panel::TabTrade;panel::m.dock=true;panel::m.pfilter=0;}},   // local405
    // v9: 색·외교 (a shared colour slot, diplomacy rows with alliances) and 규모별 상한 (original and edited values)
    {"force_color",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=4;panel::m.diplo_other=5;panel::m.color_text=L"#C83232";
        using namespace sedit;const World w=game_world();
        for(unsigned f=1;f<=12;++f)force_at(w,f)[off::ForceColor]=static_cast<uint8_t>(f);
        force_at(w,3)[off::ForceFriendBase+5]=200;force_at(w,3)[off::ForceAllianceBase+5]=48;force_at(w,3)[off::ForceAllianceBase+7]=12;force_at(w,3)[off::ForceFriendBase+7]=150;}},
    {"force_color_shared",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=4;
        using namespace sedit;const World w=game_world();force_at(w,3)[off::ForceColor]=11;force_at(w,11)[off::ForceColor]=11;}},
    {"force_color_typing",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=4;panel::m.text_field=panel::TfColor;panel::m.text=L"255, 128, 0";panel::m.caret=11;}},
    {"base_caps",[]{panel::m.tab=panel::TabBase;panel::m.base_mode=2;limits::reset();}},
    // baseid-32 map menu: the ground, a city, a gate (its numbers too), a new town and its kinds
    {"menu_ground",[]{menu_state(2,18,0,true);}},
    {"menu_city",[]{menu_state(5,16,0,false);}},
    {"menu_city_values",[]{menu_state(5,16,2,false);}},
    {"menu_tribe",[]{menu_tribe(0,0);}},   // baseid-46
    {"menu_tribe_sure",[]{menu_tribe(0,~0ull);}},
    {"menu_tribe_kinds",[]{menu_tribe(1,0);}},
    {"menu_gate",[]{menu_state(3,17,0,false);}},
    {"menu_gate_values",[]{menu_state(3,17,2,false);}},
    {"menu_town",[]{menu_state(4,15,0,false);edit::current.ops.push_back(sedit::area_create_op(4,220*100+5,15,1));}},
    {"menu_town_typing",[]{menu_state(4,15,0,false);panel::m.text_field=panel::TfPlace;panel::m.text=L"새 마을";panel::m.caret=4;}},
    {"menu_kinds",[]{menu_state(4,15,1,false);}},
    {"link_tool",[]{panel::m.tab=panel::TabArea;panel::m.area=4;panel::m.tool=panel::ToolAreaLink;edit::current.ops.clear();}},
    {"base_caps_edited",[]{panel::m.tab=panel::TabBase;panel::m.base_mode=2;limits::reset();
        limits::value[1][sedit::CapGold]=9999999;limits::has[1][sedit::CapGold]=1;limits::value[4][sedit::CapTroops]=999999;limits::has[4][sedit::CapTroops]=1;
        limits::value[5][sedit::CapDurability]=100;limits::has[5][sedit::CapDurability]=1;limits::value[6][sedit::CapTroops]=999999;limits::has[6][sedit::CapTroops]=1;}},
};
static unsigned total_misses;
static void render_menu(const State &st,int bw,int bh,const std::wstring &dir,unsigned index) {   // baseid-32: the map menu's own picture
    using namespace panel;
    if(!m.menu_on)return;
    buffer_w=bw;buffer_h=bh;menu_rev=0;pix_rev=1;pix_x=pix_y=0;pix_w=pix_h=1;m.menu_bx=bw-40;m.menu_by=bh-60;gfx::fit_log.clear();
    raster_menu();
    if(!menu_rev || menu_x<0 || menu_y<0 || menu_x+menu_w>bw || menu_y+menu_h>bh || menu_hots.empty()) {printf("MISS %dx%d menu %s not drawn inside the screen\n",bw,bh,st.name);++total_misses;return;}
    if(menu_h>=gfx::Y(menu::Room)) {printf("MISS %dx%d menu %s too high\n",bw,bh,st.name);++total_misses;}
    for(const HotRect &r:menu_hots)if(r.x0<0 || r.y0<0 || r.x1>menu_w || r.y1>menu_h) {printf("MISS menu %s hot rectangle outside\n",st.name);++total_misses;}
    RECT rc{0,0,bw,bh};const Hit h=hit_test(POINT{menu_x+menu_w/2,menu_y+menu_h-gfx::X(20)},rc);
    if(!h.in || !h.menu || h.id!=HAct) {printf("MISS menu %s the last item takes no press (%u)\n",st.name,h.id);++total_misses;}
    wchar_t file[160];swprintf(file,160,L"\\%02u_%hs_menu_%dx%d.png",index,st.name,bw,bh);
    if(!write_png(dir+file,menu_pixels.data(),menu_w,menu_h))printf("FAIL png %s\n",st.name);
}
static void render(const State &st,int bw,int bh,const std::wstring &dir,unsigned index) {
    using namespace panel;
    hover_now=0;base_state();st.set();
    const double s=std::min(bw/1920.0,bh/1080.0);
    const int w=static_cast<int>(DesignW*(m.dock?2:1)*s+0.5),h=static_cast<int>(DesignH*s+0.5);   // local405: docked = two panels
    gfx::s=s;
    if(!gfx::ensure(w,h)) {printf("FAIL ensure %s\n",st.name);++total_misses;return;}
    gfx::make_faces();
    comp_now.clear();fresh.clear();gfx::fit_log.clear();
    compose(220*60+70,1000);
    GdiFlush();
    wchar_t file[160];swprintf(file,160,L"\\%02u_%hs_%dx%d.png",index,st.name,bw,bh);
    if(!write_png(dir+file,gfx::bits,w,h))printf("FAIL png %s\n",st.name);
    const std::vector<gfx::FitMiss> panel_log=gfx::fit_log;render_menu(st,bw,bh,dir,index);
    gfx::fit_log.insert(gfx::fit_log.begin(),m.menu_on?panel_log.begin():panel_log.end(),panel_log.end());
    for(const gfx::FitMiss &f:gfx::fit_log) {
        static const char *const kinds[6]={"","width","height","pad","para","bottom"};
        char t[400]={};WideCharToMultiByte(CP_UTF8,0,f.text.c_str(),static_cast<int>(std::min<size_t>(f.text.size(),60)),t,399,nullptr,nullptr);
        printf("MISS %dx%d %-20s %-6s face%u box %dx%d need %dx%d \"%s\"\n",bw,bh,st.name,kinds[f.kind<6?f.kind:0],f.face,f.box_w,f.box_h,f.need_w,f.need_h,t);
        ++total_misses;
    }
}
// v7: every kind name and value text in the box width its stepper gives it (name_stepper text box = bw - 8): trait kinds 264, trait
// values 164, tactic kinds 264, tactic range / power 212. Extreme values included.
static void sweep_names(int bw,int bh) {
    using namespace panel;
    const double s=std::min(bw/1920.0,bh/1080.0);
    gfx::s=s;
    if(!gfx::ensure(static_cast<int>(DesignW*s+0.5),static_cast<int>(DesignH*s+0.5))) {printf("FAIL ensure sweep\n");++total_misses;return;}
    gfx::make_faces();gfx::fit_log.clear();gfx::oy=0;gfx::bottom=0;
    auto box=[](double w,const std::wstring &t) {if(!t.empty())gfx::text(0,0,w,28,t,gfx::FSmall,tone::Ink,DT_CENTER);};
    namespace nm=sedit::names;
    for(unsigned c=0;c<42;++c)if(const wchar_t *n=nm::trait_condition(c))box(264,n);
    for(unsigned c:{20u,27u,9u,21u})for(int v:{0,3000,99999999,-99999999})box(164,nm::condition_value_text(c,v));
    for(unsigned e=0;e<127;++e) {
        if(const wchar_t *n=nm::trait_effect(e))box(264,n);
        for(int v:{-32768,-100,-1,0,1,100,32767})box(164,nm::trait_value_text(e,v));
    }
    for(unsigned k=0;k<nm::TacticKinds;++k) {
        if(const wchar_t *n=nm::tactic_kind(k))box(264,n);
        for(unsigned r:{0u,1u,255u})box(212,nm::tactic_range_text(k,r));
        for(unsigned which=0;which<2;++which)for(unsigned v:{0u,1u,99u,255u})box(212,nm::tactic_power_text(k,which,v));
    }
    // v7 지역이점: kind names (box 264), value faces (164), the picker's short pair (row right column, 245), the sentence box (412 x 54)
    for(unsigned k=0;k<=nm::GeoKinds;++k) {
        if(const wchar_t *n=nm::geo_kind(k))box(264,n);
        int lo=0,hi=0;nm::geo_value_range(k,lo,hi);
        for(int v:{lo,hi,255})box(164,panel::geo_value_face(k,static_cast<unsigned>(v)));
        for(unsigned k2=0;k2<=nm::GeoKinds;++k2) {
            int lo2=0,hi2=0;nm::geo_value_range(k2,lo2,hi2);
            gfx::text(0,0,245,RowH,nm::geo_short_pair(k,hi,k2,hi2),gfx::FSmall,tone::Ink,DT_RIGHT);
            gfx::para(0,0,412,54,nm::geo_description(k,hi,k2,hi2,200),gfx::FSmall,tone::Ink);
        }
    }
    for(const gfx::FitMiss &f:gfx::fit_log) {
        char t[400]={};WideCharToMultiByte(CP_UTF8,0,f.text.c_str(),static_cast<int>(std::min<size_t>(f.text.size(),60)),t,399,nullptr,nullptr);
        printf("MISS %dx%d %-20s kind%u face%u box %dx%d need %dx%d \"%s\"\n",bw,bh,"name_sweep",f.kind,f.face,f.box_w,f.box_h,f.need_w,f.need_h,t);
        ++total_misses;
    }
}
// v7 지역이점 replay order: edit 효과 1, take another advantage's look, edit 효과 1 again; the keyed ops keep their places in the set, so
// replaying the set in order (as a load does) must end where the live edits ended. Counted as a miss when it does not.
static void check_palette_order() {   // the two byte orders of the colour tables; 0 = blue, 2 = red on the user's map
    const int kept=palette::format[1];bool ok=true;
    palette::format[1]=palette::Abgr;
    ok=ok && palette::rgb_of(true,0xFFE82828u)==0x2828E8u && palette::rgb_of(true,0xFF3606C9u)==0xC90636u && palette::pack(true,0xFF0000u,0xFF123456u)==0xFF0000FFu && palette::rgb_of(true,palette::pack(true,0x123456u,0xFF000000u))==0x123456u;
    palette::format[1]=palette::Rgba;
    ok=ok && palette::rgb_of(true,0x2828E8FFu)==0x2828E8u && palette::pack(true,0xFF0000u,0xFFu)==0xFF0000FFu;
    palette::format[1]=kept;if(!ok) {printf("MISS palette byte order\n");++total_misses;}
}
static void check_geo_replay() {
    using namespace sedit;
    const World w=harness_world();
    fixdefs::restore();
    uint8_t *g=geo_at(w,5);const geo::Original *src=geo::original(w,9);
    EditSet s;
    s.put({OpKind::GeoDef,5,1,6});
    s.put({OpKind::GeoDef,5,GeoFieldLook,9});
    for(unsigned k=0;k<2;++k) {s.put({OpKind::GeoDef,5,1+k,src->kind[k]});s.put({OpKind::GeoDef,5,3+k,src->value[k]});}
    s.put({OpKind::GeoDef,5,1,10});
    bool ok=true;
    for(const Op &o:s.ops)ok=fixdefs::write_op(w,o) && ok;
    const bool same=ok && geo::read(g,1)==10 && geo::read(g,2)==src->kind[1] && geo::read(g,3)==src->value[0] && geo_name(w,5)==geo_name(w,9);
    if(!same) {printf("MISS geo_replay ok=%d kind1=%u name_same=%d\n",ok?1:0,geo::read(g,1),geo_name(w,5)==geo_name(w,9)?1:0);++total_misses;}
    fixdefs::restore();
    if(geo::read(g,1)!=3 || geo_name(w,5)!=L"공장") {printf("MISS geo_restore\n");++total_misses;}
}
// v12 number box: type into a drawn box and commit; the value must arrive through the same handler as -/+.
static void check_number_entry(const std::wstring &dir) {
    struct Case {const char *state;unsigned arg;const wchar_t *typed;long long expect;};
    static const Case cases[]={{"base_detail_areas",0x420,L"12345",12345},{"base_caps",0xA00+1*4+0,L"50000",50000},
        {"dock_person_inner",sedit::FieldInner+11,L"20",40},{"person_status_merit_max",sedit::FieldMerit,L"2100",2100+sedit::MeritBias}};
    for(const Case &c:cases) {
        const State *st=nullptr;for(const State &s:states)if(!strcmp(s.name,c.state))st=&s;
        if(!st) {printf("MISS number_entry no state %s\n",c.state);++total_misses;continue;}
        panel::num_meta.clear();render(*st,1280,720,dir,900);
        const auto box=std::find_if(panel::num_meta.begin(),panel::num_meta.end(),[&](const auto &e){return static_cast<unsigned>(e.first)==c.arg;});
        if(box==panel::num_meta.end()) {printf("MISS number_entry no box %s 0x%X\n",c.state,c.arg);++total_misses;continue;}
        panel::m.num_arg=c.arg;panel::m.num_about=static_cast<unsigned>(box->first>>32);panel::m.text_field=panel::TfNum;panel::m.text=c.typed;panel::m.caret=panel::m.text.size();
        panel::end_text(true);
        const sedit::World w=harness_world();
        const long long got=c.arg==0x420?static_cast<long long>(sedit::read_area_field(w,panel::m.base_area,sedit::AreaFieldPopulation)):
            c.arg>=0xA00?static_cast<long long>(limits::read(1,0)):
            static_cast<long long>(sedit::read_person_field(sedit::person_num(w,static_cast<unsigned>(panel::m.person)),*sedit::person_field(c.arg)));
        if(got!=c.expect) {printf("MISS number_entry %s got %lld expect %lld\n",c.state,got,c.expect);++total_misses;}
    }
    limits::reset();
}
// baseid-38: the edit session's own functions change a city / an original gate and 되돌리기 gives every byte back.
static bool base_alive(uint8_t *o) {
    using namespace sedit;const World w{fake.root.data(),nullptr};
    static std::map<uint8_t *,unsigned> kind;
    if(kind.empty()) {for(unsigned b=1;b<=MaxBase;++b) {kind[base_slot(w,b)]=1;kind[building_slot(w,b)]=2;}for(unsigned a=1;a<=8;++a)kind[area_slot(w,a)]=3;kind[area_slot(w,FirstFreeArea)]=3;}
    const auto it=kind.find(o);if(it==kind.end())return true;
    if(it->second==1)return !field<uint8_t>(o,BaseDead);
    if(it->second==2)return field<uint8_t>(o,off::BuildingType)!=0;
    const unsigned h=field<uint8_t>(o,off::AreaInitBase);return h>=1 && h<=51;
}
static std::vector<uint8_t> world_bytes() {
    using namespace sedit;std::vector<uint8_t> v;const World w{fake.root.data(),nullptr};
    const auto add=[&](uint8_t *o,unsigned from,unsigned to){if(o)v.insert(v.end(),o+from,o+to);};
    for(unsigned h=0;h<HexCount;++h)add(hex_at(w,h),0x10,0x40);
    for(unsigned a=1;a<=8;++a)add(area_slot(w,a),0x10,0x7A);
    add(area_slot(w,FirstFreeArea),0x10,0x7A);
    for(unsigned b=1;b<=MaxBase;++b) {add(base_slot(w,b),0x10,0x100);add(building_slot(w,b),8,0x20);}
    for(unsigned n=1;n<=MaxPerson;++n)add(person_slot(w,n),0x10,0x1F0);
    for(unsigned c=1;c<=MaxCorps;++c)add(corps_raw(w,c),0x10,0x2B);
    for(unsigned f=1;f<=MaxForce;++f)add(force_at(w,f),0x10,0x100);
    return v;
}
static void check_base_change(const std::wstring &dir) {
    using namespace sedit;
    const auto miss=[](const char *what,unsigned n=0){printf("MISS base_change %s %u\n",what,n);++total_misses;};
    const World raw{fake.root.data(),nullptr};unsigned centre[6];
    for(unsigned h=0;h<HexCount;++h) {field<uint8_t>(hex_at(raw,h),off::HexTerrain)=1;field<uint16_t>(hex_at(raw,h),off::HexFacility)=0;}
    for(unsigned b=1;b<=61;++b) {field<uint8_t>(building_slot(raw,b),off::BuildingType)=1;field<uint16_t>(building_slot(raw,b),off::BuildingCell)=0xFFFF;}
    for(unsigned a=1;a<=8;++a)field<uint8_t>(area_slot(raw,a),off::AreaInitBase)=static_cast<uint8_t>(a<=4?a:1);
    for(unsigned a=1;a<=5;++a) {   // cities 1..3, gate 53 in area 4 (of city 4), a town in area 5
        centre[a]=(a-1)*28*MapSide+14*MapSide+60;field<uint16_t>(area_slot(raw,a),off::AreaCenter)=static_cast<uint16_t>(centre[a]);
        const unsigned b=a<=3?a:a==4?53u:0u;
        if(!b) {field<uint8_t>(hex_at(raw,centre[a]),off::HexTerrain)=15;continue;}
        field<uint16_t>(building_slot(raw,b),off::BuildingCell)=static_cast<uint16_t>(centre[a]);
        for(unsigned k=0;k<7;++k)if(b!=53 || k==0 || k==3 || k==6) {uint8_t *x=hex_at(raw,k<6?hex_step(centre[a],k):centre[a]);field<uint8_t>(x,off::HexTerrain)=b==53?17:16;field<uint16_t>(x,off::HexFacility)=static_cast<uint16_t>(b);}
    }
    for(unsigned b=1;b<=MaxBase;++b)field<uint8_t>(base_at(raw,b),off::BaseCorps)=static_cast<uint8_t>(b<=2?1:b==3?2:0);
    for(unsigned n=1;n<=MaxPerson;++n) {uint8_t *p=person_num(raw,n);if(field<uint8_t>(p,off::PersonStatus)!=StRuler)field<uint8_t>(p,off::PersonStatus)=StPlain;field<uint8_t>(p,off::PersonCorps)=static_cast<uint8_t>(n<=100?1:2);field<uint16_t>(p,off::PersonHome)=field<uint16_t>(p,off::PersonLocation)=static_cast<uint16_t>(n<=100?1+n%2:3);}
    for(unsigned t=1;t<=60;++t)field<uint8_t>(entry(raw,off::TreasureTable,t),off::TreasureState)=0;   // a hidden treasure keeps its area
    fake.make(off::AreaTable,FirstFreeArea,0x100);   // a free number for baseid-44
    harness_alive=&base_alive;edit::reset_current(1);marks::reset_world();refresh_owners();   // the owner bytes as an edit leaves them
    const World w=harness_world();std::vector<std::vector<uint8_t>> was;std::vector<size_t> ops;unsigned heir=0;
    const auto step=[&](const char *what,bool ok){if(!ok) {miss(what);printf("  %s\n",utf8(session::message).c_str());was.pop_back();ops.pop_back();}};
    const auto keep=[&]{was.push_back(world_bytes());ops.push_back(edit::current.ops.size());};
    if(live_place_kind(3,TerrainTown) || edit::current.ops.size() || world_bytes()!=(refresh_owners(),world_bytes()))miss("the last city of a force stays");
    keep();step("a city becomes a town",live_place_kind(1,TerrainTown));
    if(base_at(w,1) || area_kind_now(w,1)!=15 || field<uint16_t>(person_num(w,10),off::PersonHome)!=2 || free_city(w,edit::current.ops)!=1)miss("city 1 is gone");
    keep();step("an original gate goes",live_area_void(4,heir));
    if(heir!=4 || base_at(w,53) || area_at(w,4) || field<uint16_t>(hex_at(w,centre[4]),off::HexArea)==4)miss("gate 53 is gone",heir);
    // baseid-123 (「진창 우클릭으로 관문 바꿨는데 이름이 왜 진창을 이어받질 않는거야」): the name goes along with every change of the kind, in the area and in the base
    const std::wstring jinchang=L"진창";keep();step("a town of that name",rename_place(5,jinchang));
    keep();step("a town becomes a city",live_place_kind(5,TerrainCity));
    if(shown_name(w,5)!=jinchang || place_name(w,5)!=jinchang || place_name(w,PlaceBase|1u)!=jinchang)miss("the city keeps the town's name");
    if(!base_at(w,1) || building_on(w,centre[5])!=1 || area_city(w,5)!=1 || (free_city(w,edit::current.ops) && free_city(w,edit::current.ops)<=MaxBase))miss("city 1 stands in area 5");
    keep();step("and a port is refused, a town again",!live_place_kind(5,TerrainPort) && live_place_kind(5,TerrainTown));
    if(base_at(w,1))miss("city 1 is gone again");
    if(shown_name(w,5)!=jinchang || place_name(w,5)!=jinchang)miss("the town keeps the city's name");
    {   // the gate: the game's own maker sets gate 62 up with the name 새관, then the place's name goes to it
        static uint8_t gate62[0x200];memset(gate62,0,sizeof gate62);field<uint8_t>(gate62,off::GateNumber)=11;const auto finder=extra_base;extra_base=[](unsigned b)->uint8_t * {return b==62?gate62:nullptr;};fake.make(off::BuildingTable,62,0x40);uint8_t *bd=building_slot(raw,62),*x=hex_at(raw,centre[5]);field<uint8_t>(bd,off::BuildingType)=1;field<uint16_t>(bd,off::BuildingCell)=static_cast<uint16_t>(centre[5]);
        const uint8_t ground=field<uint8_t>(x,off::HexTerrain);const uint16_t stood=field<uint16_t>(x,off::HexFacility);field<uint16_t>(x,off::HexFacility)=62;field<uint8_t>(x,off::HexTerrain)=TerrainGate;
        for(const Op &o:place_name_ops(PlaceBase|62u,L"새관"))apply_place_name(w,o);
        const size_t n=edit::undo.size();keep_place_name(5,jinchang);
        if(area_place_base(w,5)!=62 || shown_name(w,5)!=jinchang || place_name(w,PlaceBase|62u)!=jinchang || edit::undo.size()!=n+1)miss("진창 as a gate keeps its name",area_place_base(w,5));
        if(!edit::undo.back().joined)miss("the name is one step with the change");
        edit::undo.back().joined=false;++edit::dirty;undo_last();if(place_name(w,PlaceBase|62u)!=L"새관")miss("and back");   // only the name: the change itself was made by hand here
        field<uint16_t>(x,off::HexFacility)=stood;field<uint8_t>(x,off::HexTerrain)=ground;
        extra_base=finder;*reinterpret_cast<uint8_t **>(fake.root.data()+off::BuildingTable+62*8)=nullptr;
    }
    if(josa(L"「정도」을 관문으로")!=L"「정도」를 관문으로" || josa(L"「낙양」은 「수춘」(으)로,")!=L"「낙양」은 「수춘」으로," || josa(L"「서울」으로 「새관2」을(를)")!=L"「서울」로 「새관2」를" || josa(L"신분을 재야(으)로, 마을을(를) 지")!=L"신분을 재야로, 마을을 지" || josa(L"「유비」이라는 「ABC」을 ")!=L"「유비」이라는 「ABC」을 ")miss("particles after a name");
    // baseid-44 성 추가: one press, one 되돌리기; a place without room for the ring leaves nothing behind
    const unsigned spot=centre[2]+12,before=static_cast<unsigned>(edit::undo.size());
    {const PlaceAddPlan t=plan_place_add(w,edit::current.ops,spot,TerrainTown,2,0);if(t.why)miss("room for a place",t.why|t.source<<8|t.home<<16);}
    keep();step("a city on open ground",live_place_add(spot,TerrainCity,2,0)!=0);
    const unsigned stood=building_on(w,spot);
    if(!stood || !base_at(w,stood) || area_city(w,field<uint16_t>(hex_at(w,spot),off::HexArea))!=stood || edit::undo.size()!=before+3)miss("the city stands on its own new area",stood);   // the place, its kind and its name (baseid-116), one 되돌리기
    if(made_up_name(shown_name(w,field<uint16_t>(hex_at(w,spot),off::HexArea)))==false)miss("a new city is named by its kind and a number",stood);
    {const std::vector<uint8_t> now=world_bytes();const size_t list=edit::current.ops.size(),presses=edit::undo.size();const int dirty=static_cast<int>(edit::dirty);
     const unsigned tight=centre[3]+12;field<uint8_t>(hex_at(raw,hex_step(tight,2)),off::HexTerrain)=13;const std::vector<uint8_t> rough=world_bytes();
     if(live_place_add(tight,TerrainCity,2,0) || world_bytes()!=rough || edit::current.ops.size()!=list || edit::undo.size()!=presses || static_cast<int>(edit::dirty)!=dirty)miss("a refused city leaves the map alone");
     field<uint8_t>(hex_at(raw,hex_step(tight,2)),off::HexTerrain)=1;if(world_bytes()!=now)miss("the map is as it was");}
    const unsigned steps=static_cast<unsigned>(was.size());
    while(!was.empty()) {
        undo_last();const std::vector<uint8_t> now=world_bytes();size_t at=0;while(at<now.size() && now[at]==was.back()[at])++at;
        if(at<now.size())miss("undo gives every byte back",static_cast<unsigned>(at));
        if(edit::current.ops.size()!=ops.back())miss("and the list",static_cast<unsigned>(was.size()));
        was.pop_back();ops.pop_back();
    }
    // baseid-130: a new place where a city stood goes by the same 지우기, and one 되돌리기 gives it back
    {const size_t at=edit::undo.size();const unsigned ground_cell=centre[2]+12;if(!live_place_kind(1,TerrainTown))miss("a number is free");const unsigned made=live_place_add(ground_cell,TerrainCity,2,0);
     if(!made){miss("a new city place");printf("  %s\n",utf8(session::message).c_str());}
     else {
        if(!live_place_kind(made,TerrainTown))miss("the new city becomes a town");
        const std::vector<uint8_t> as_town=world_bytes();const size_t told=edit::current.ops.size();
        if(!live_place_remove(made) || area_at(w,made)) {miss("a place where a city stood goes");printf("  %s\n",utf8(session::message).c_str());}
        else {undo_last();if(world_bytes()!=as_town || edit::current.ops.size()!=told)miss("and comes back");}
     }
     while(edit::undo.size()>at)undo_last();}
    *reinterpret_cast<uint8_t **>(fake.root.data()+off::AreaTable+FirstFreeArea*8)=nullptr;
    printf("base_change steps %u\n",steps);
    // every panel state with city 1 and gate 53 out of use: the lists skip them
    if(!live_place_kind(1,TerrainTown) || !live_area_void(4,heir))miss("twice");
    for(const State &s:states)if(strncmp(s.name,"menu",4))render(s,1280,720,dir,950);
    // baseid-46: towns 5 and 1 stand as the cities of two tribes: both go in one press and one 되돌리기
    edit::reset_current(1);
    const unsigned lead[2]={150,151};
    for(unsigned i=0;i<2;++i) {
        const unsigned b=47+i,a=i?1u:5u,f=46+i,c=field<uint16_t>(area_slot(raw,a),off::AreaCenter);
        uint8_t *bd=building_slot(raw,b),*corps=corps_raw(raw,f),*p=person_num(raw,lead[i]);
        field<uint8_t>(base_slot(raw,b),off::BaseCorps)=static_cast<uint8_t>(f);field<uint16_t>(base_slot(raw,b),off::BaseGovernor)=static_cast<uint16_t>(lead[i]);
        field<uint8_t>(bd,off::BuildingType)=1;field<uint8_t>(bd,off::BuildingOwner)=static_cast<uint8_t>(f);field<uint16_t>(bd,off::BuildingCell)=static_cast<uint16_t>(c);
        field<uint8_t>(corps,off::CorpsForce)=static_cast<uint8_t>(f);field<uint8_t>(corps,off::CorpsOrder)=1;field<uint16_t>(corps,off::CorpsLeader)=static_cast<uint16_t>(lead[i]);
        field<uint16_t>(force_at(raw,f),off::ForceRuler)=static_cast<uint16_t>(lead[i]);
        field<uint8_t>(p,off::PersonStatus)=StRuler;field<uint8_t>(p,off::PersonCorps)=static_cast<uint8_t>(f);field<uint16_t>(p,off::PersonHome)=field<uint16_t>(p,off::PersonLocation)=static_cast<uint16_t>(b);
        field<uint8_t>(area_slot(raw,a),off::AreaInitBase)=field<uint8_t>(area_slot(raw,a),off::AreaHomeBase)=static_cast<uint8_t>(b);
        for(unsigned k=0;k<7;++k) {uint8_t *x=hex_at(raw,k<6?hex_step(c,k):c);field<uint8_t>(x,off::HexTerrain)=16;field<uint16_t>(x,off::HexFacility)=static_cast<uint16_t>(b);}
    }
    marks::reset_world();refresh_owners();refresh_links();
    const std::vector<uint8_t> tribes=world_bytes();
    if(panel::tribe_sure(w,5,1000) || panel::tribe_sure(w,1,1001) || !panel::tribe_sure(w,1,1002) || !panel::tribe_sure(w,2,1003))miss("a tribe's city asks twice, another city does not");
    if(live_tribes_void()!=2) {miss("two tribe cities go");printf("  %s\n",utf8(session::message).c_str());}
    if(base_at(w,47) || base_at(w,48) || area_at(w,5) || area_at(w,1) || force_alive(w,46) || force_alive(w,47) || field<uint8_t>(person_num(w,lead[0]),off::PersonStatus)!=StFree || field<uint8_t>(person_num(w,lead[1]),off::PersonStatus)!=StFree || edit::undo.size()!=2)miss("the tribes are gone");
    if(live_tribes_void())miss("nothing is left to take");
    undo_last();{const std::vector<uint8_t> now=world_bytes();size_t at=0;while(at<now.size() && now[at]==tribes[at])++at;if(at<now.size() || edit::current.ops.size() || edit::undo.size())miss("one undo gives both back",static_cast<unsigned>(at));}
    for(const State &s:states)if(!strcmp(s.name,"force")) {panel::m=panel::Model();render(s,1280,720,dir,951);}
    harness_alive=nullptr;
}
// ---- baseid-71 the redesigned screen: the whole picture as Present makes it (WARP device, the editor's own present_draw) over a made-up map, and
// the presses that work it: the hit test, the window events and the edit frame's drain.
namespace screen {
using namespace panel;
constexpr unsigned Cities=10,Gates=4,Places=40;
static unsigned centre[Places+1];static ID3D11Device *dev;static ID3D11DeviceContext *ctx;static unsigned misses;static int W,H;
static void miss(const char *what,long long n=0) {printf("MISS screen %dx%d %s %lld\n",W,H,what,n);++misses;++total_misses;}
static void tell() {char t[900]={};WideCharToMultiByte(CP_UTF8,0,session::message.c_str(),-1,t,899,nullptr,nullptr);printf("  %s\n",t);}
static void make_map() {
    using namespace sedit;const World w{fake.root.data(),nullptr};
    static const wchar_t *const names[Places]={L"업",L"평원",L"진양",L"하비",L"낙양",L"장안",L"완",L"수춘",L"강릉",L"건업",L"호로관",L"사수관",L"동관",L"무관",L"여양",L"백마",L"관도",L"연진",L"정도",L"소패",
        L"광릉",L"합비",L"여강",L"시상",L"파양",L"번성",L"신야",L"엽",L"허창",L"진류",L"영천",L"여남",L"강하",L"장사",L"계양",L"무릉",L"영릉",L"공안",L"이릉",L"자귀"};
    for(unsigned b=1;b<=61;++b)field<uint16_t>(building_slot(w,b),off::BuildingCell)=0xFFFF;
    for(unsigned k=0;k<Places;++k) {
        const unsigned a=k+1,col=40+(k%8)*13+(k*7)%5,row=60+(k/8)*12+(k*5)%4;centre[a]=row*MapSide+col;
        uint8_t *o=area_slot(w,a)?area_slot(w,a):fake.make(off::AreaTable,a,0x100);memset(o,0,0x100);
        for(unsigned i=0;i<9;++i)field<uint16_t>(o,off::AreaName+i*2)=0;
        put_name(o,off::AreaName,names[k],9);field<uint16_t>(o,off::AreaCenter)=static_cast<uint16_t>(centre[a]);field<uint16_t>(o,off::AreaPopulation)=static_cast<uint16_t>(20000+k*911);
        o[off::AreaSecurity]=static_cast<uint8_t>(40+k);
    }
    for(unsigned a=1;a<=Places;++a) {unsigned best=1;for(unsigned c=2;c<=Cities;++c)if(hex_distance(centre[a],centre[c])<hex_distance(centre[a],centre[best]))best=c;
        area_slot(w,a)[off::AreaHomeBase]=area_slot(w,a)[off::AreaInitBase]=static_cast<uint8_t>(best);}
    for(unsigned h=0;h<HexCount;++h) {
        unsigned best=0,reach=9;for(unsigned a=1;a<=Places;++a) {const unsigned d=hex_distance(h,centre[a]);if(d<reach) {reach=d;best=a;}}
        uint8_t *x=hex_at(w,h);field<uint16_t>(x,off::HexArea)=static_cast<uint16_t>(best);field<uint16_t>(x,off::HexFacility)=0;
        const unsigned patch=((h%MapSide)/5*7+(h/MapSide)/4*13)%11;static const uint8_t ground[11]={1,1,5,1,3,8,1,9,4,1,5};
        field<uint8_t>(x,off::HexTerrain)=best?ground[patch]:static_cast<uint8_t>(13);
    }
    for(unsigned a=1;a<=Places;++a) {
        const unsigned b=a<=Cities?a:a<=Cities+Gates?52+a-Cities:0u;uint8_t *c=hex_at(w,centre[a]);
        if(!b) {field<uint8_t>(c,off::HexTerrain)=static_cast<uint8_t>(a%5==0?TerrainPort:TerrainTown);continue;}
        for(unsigned h:hex_disc(centre[a],b<52?1:0)) {field<uint8_t>(hex_at(w,h),off::HexTerrain)=static_cast<uint8_t>(b<52?TerrainCity:TerrainGate);field<uint16_t>(hex_at(w,h),off::HexFacility)=static_cast<uint16_t>(b);}
        field<uint8_t>(building_slot(w,b),off::BuildingType)=static_cast<uint8_t>(b<52?1:2);field<uint16_t>(building_slot(w,b),off::BuildingCell)=static_cast<uint16_t>(centre[a]);
        uint8_t *o=base_at(w,b);for(unsigned i=0;i<8;++i)if(b>51 || i<4)field<uint16_t>(o,off::BaseName+i*2)=0;
        put_name(o,off::BaseName,names[a-1],b<52?4:8);field<uint8_t>(o,off::BaseCorps)=static_cast<uint8_t>(1+(b>51?area_slot(w,a)[off::AreaHomeBase]:b)%3);
        field<uint32_t>(o,off::BaseTroops)=b*1357;if(b<52) {field<uint32_t>(o,off::BaseGold)=4000+b*311;field<uint32_t>(o,off::BaseFood)=90000+b*1013;}
    }
    for(unsigned b=1;b<=61;++b)if(field<uint16_t>(building_slot(w,b),off::BuildingCell)==0xFFFF)field<uint8_t>(base_slot(w,b),off::BaseCorps)=0;
    for(unsigned n=1;n<=MaxPerson;++n) {   // forces 1..3 with ten cities; their rulers live in cities 3, 1, 2
        uint8_t *p=person_num(w,n);const unsigned b=n==9?3:n==18?1:n==27?2:1+n%10;
        field<uint8_t>(p,off::PersonStatus)=static_cast<uint8_t>(n>400?0:n==9 || n==18 || n==27?StRuler:StPlain);field<uint8_t>(p,off::PersonCorps)=static_cast<uint8_t>(1+b%3);
        field<uint16_t>(p,off::PersonHome)=field<uint16_t>(p,off::PersonLocation)=static_cast<uint16_t>(b);field<uint16_t>(p,0xA6)=static_cast<uint16_t>(n);
    }
    // gate 14 (무관) leads to one place only: closed ground all around but toward its city
    for(unsigned h=0;h<HexCount;++h)if(cell_area(w,h)!=14 && cell_area(w,h)!=6 && touches_area(w,h,14))field<uint8_t>(hex_at(w,h),off::HexTerrain)=22;
    {   // the neighbour lists as the game's file has them: whatever touches, eight at most
        std::vector<Adjacency> l(Places+1);for(Adjacency &a:l)a=Adjacency{};
        for(unsigned h=0;h<HexCount;++h)if(const unsigned a=cell_area(w,h)) {unsigned n[6];const unsigned c=hex_neighbors(h,n);for(unsigned k=0;k<c;++k) {const unsigned b=cell_area(w,n[k]);if(b && b!=a)link_set(l[a],b,true);}}
        for(unsigned a=1;a<=Places;++a)write_adjacency(w,a,l[a]);
    }
    harness_alive=nullptr;edit::reset_current(1);marks::reset_world();refresh_owners();refresh_links();
}
static void look(unsigned hex,double cell) {   // a camera like the game's: tilted, `cell` pixels from one column to the next at 1920 wide
    float p[3];map_draw::cell_world(hex,p);
    const double sy=2.2,sx=sy*H/W,L=173.0*sx*960/cell,D=L*0.62,Y=std::sqrt(L*L-D*D);   // eye = target + (0, Y, D)
    const double f[3]={0,-Y/L,-D/L},u[3]={0,D/L,-Y/L},e[3]={p[0],Y,p[2]+D};
    float *m4=map_draw::harness_camera;memset(m4,0,sizeof(map_draw::harness_camera));
    m4[0]=static_cast<float>(sx);m4[12]=static_cast<float>(-e[0]*sx);
    for(int k=1;k<3;++k) {m4[k*4+1]=static_cast<float>(u[k]*sy);m4[k*4+3]=static_cast<float>(f[k]);}
    m4[13]=static_cast<float>(-(e[1]*u[1]+e[2]*u[2])*sy);m4[15]=static_cast<float>(-(e[1]*f[1]+e[2]*f[2]));m4[14]=1;
    map_draw::harness_camera_on=true;
}
static POINT on_screen(unsigned hex) {float p[3];map_draw::cell_world(hex,p);const map_draw::P2 q=map_draw::project(map_draw::harness_camera,map_draw::P3{p[0],p[1],p[2]},static_cast<float>(W),static_cast<float>(H));return POINT{static_cast<LONG>(q.x),static_cast<LONG>(q.y)};}
static void edit_frame(ULONGLONG now) {   // frame() without the game around it
    drain(now);
    const bool over=InterlockedCompareExchange(&over_panel,0,0)!=0;
    if(map_down && !over)stroke_step(hovered_hex());
    const unsigned hex=over?sedit::HexCount:hovered_hex();
    raster(hex,now);raster_badge(game_world());screen_frame(game_world(),hex,now);raster_menu();
}
static ID3D11Texture2D *back;static D3D11_TEXTURE2D_DESC bd;
static void present() {InterlockedExchange(&shown,1);InterlockedExchange64(&alive_until,static_cast<LONG64>(now_ms()+60000));present_draw(back,bd,false);}
static void settle(ULONGLONG now) {for(int i=0;i<6;++i) {edit_frame(now+static_cast<ULONGLONG>(i)*500);present();}}   // numbers come after Present asked for them
static void ground() {   // the map under the editor's drawings
    const float sea[4]={0.10f,0.16f,0.20f,1};ID3D11RenderTargetView *v=nullptr;dev->CreateRenderTargetView(back,nullptr,&v);ctx->ClearRenderTargetView(v,sea);v->Release();
    AcquireSRWLockExclusive(&lock);map_draw::Scene keep=map_draw::shared_scene;std::vector<map_draw::Chip> chips;chips.swap(map_draw::chips);ReleaseSRWLockExclusive(&lock);
    map_draw::Scene s;map_draw::Heights hs;const sedit::World w=game_world();
    for(unsigned h=0;h<sedit::HexCount;++h) {const POINT p=on_screen(h);if(p.x<-60 || p.y<-60 || p.x>W+60 || p.y>H+60 || s.fills.size()>14000)continue;map_draw::fill(s,hs,static_cast<int>(h),sedit::terrain_info(sedit::cell_terrain(w,h)).rgb,(h+h/sedit::MapSide)%2?0.62f:0.56f);}
    map_draw::publish(std::move(s));map_draw::draw(back,bd,false);map_draw::publish(std::move(keep));
    AcquireSRWLockExclusive(&lock);chips.swap(map_draw::chips);++map_draw::chips_rev;ReleaseSRWLockExclusive(&lock);
}
static void shot(const std::wstring &dir,const wchar_t *name) {
    ground();present();
    D3D11_TEXTURE2D_DESC sd=bd;sd.Usage=D3D11_USAGE_STAGING;sd.BindFlags=0;sd.CPUAccessFlags=D3D11_CPU_ACCESS_READ;ID3D11Texture2D *st=nullptr;dev->CreateTexture2D(&sd,nullptr,&st);
    ctx->CopyResource(st,back);D3D11_MAPPED_SUBRESOURCE map{};ctx->Map(st,0,D3D11_MAP_READ,0,&map);std::vector<uint32_t> px(static_cast<size_t>(W)*H);
    for(int y=0;y<H;++y)memcpy(&px[static_cast<size_t>(y)*W],static_cast<uint8_t *>(map.pData)+static_cast<size_t>(y)*map.RowPitch,static_cast<size_t>(W)*4);
    ctx->Unmap(st,0);st->Release();
    wchar_t file[160];swprintf(file,160,L"\\new_%s_%dx%d.png",name,W,H);write_png(dir+file,px.data(),W,H);
    for(const gfx::FitMiss &f:gfx::fit_log) {
        static const char *const kinds[6]={"","width","height","pad","para","bottom"};char t[400]={};WideCharToMultiByte(CP_UTF8,0,f.text.c_str(),static_cast<int>(std::min<size_t>(f.text.size(),60)),t,399,nullptr,nullptr);
        printf("MISS screen %dx%d %ls %-6s face%u box %dx%d need %dx%d \"%s\"\n",W,H,name,kinds[f.kind<6?f.kind:0],f.face,f.box_w,f.box_h,f.need_w,f.need_h,t);++misses;++total_misses;
    }
    gfx::fit_log.clear();
}
// The mouse as the window procedure sees it (client = back buffer size).
static void mouse(unsigned message,POINT at,WPARAM wp=0) {RECT rc{0,0,W,H};
    const Hit h=hit_test(at,rc);InterlockedExchange(&over_panel,h.in?1:0);InterlockedExchange(&over_menu,h.menu?1:0);InterlockedExchange(&over_surface,h.surface);
    InterlockedExchange64(&hover_key,h.in?static_cast<LONG64>((static_cast<uint64_t>(h.id)<<32)|h.arg):0);
    if(message==WM_LBUTTONDOWN) {if(h.in) {if(h.id==HName || h.id==HChip || (h.id==HNumCell && !wp && !key_down(VK_CONTROL)))InterlockedExchange(&text_focus,1);else if(h.id!=HKey && InterlockedExchange(&text_focus,0))push(EvNameCommit);push(EvPress,h.id,h.arg,h.menu?1:h.surface<0?0:2+static_cast<int>(h.surface),wp!=0,h.about);}
        else {if(InterlockedExchange(&text_focus,0))push(EvNameCommit);push(EvMapPress);}}
    if(message==WM_LBUTTONUP)push(EvRelease,h.id,h.arg,h.in && h.id!=HChip?1:0,false,h.about);
    if(message==WM_MOUSEWHEEL && h.in)push(EvWheel,h.id,h.arg,static_cast<int>(wp),false,h.about);
    if(message==WM_RBUTTONUP && !h.in)push(EvMapMenu,static_cast<unsigned>(at.x),static_cast<unsigned>(at.y));
}
static bool find_hot(unsigned id,unsigned arg,POINT &at) {
    for(const HotRect &r:menu_hots)if(menu_rev && r.id==id && r.arg==arg) {at={menu_x+(r.x0+r.x1)/2,menu_y+(r.y0+r.y1)/2};return true;}
    for(const Surface &f:surfaces)if(f.rev)for(const HotRect &r:f.hots)if(r.id==id && r.arg==arg) {at={f.x+(r.x0+r.x1)/2,f.y+(r.y0+r.y1)/2};return true;}
    for(const HotRect &r:hots)if(r.id==id && r.arg==arg) {at={pix_x+(id==HRow?r.x0+(r.x1-r.x0)/8:(r.x0+r.x1)/2),pix_y+(r.y0+r.y1)/2};return true;}
    for(const map_draw::ChipRect &r:map_draw::chip_rects)if(id==HChip && r.base==arg>>8)for(int i=0;i<r.rows;++i)if(r.field[i]==(arg&255u)) {at={r.x+r.first/2,r.y+(2*i+1)*r.h/(2*r.rows)};return true;}
    for(const map_draw::ChipRect &r:map_draw::chip_rects)if(id==HChip && r.base==arg>>8 && r.w>r.first)for(int i=0;i<r.rows;++i)if(r.field[4+i]==(arg&255u)) {at={r.x+(r.first+r.w)/2,r.y+(2*i+1)*r.h/(2*r.rows)};return hit_test(at,RECT{0,0,W,H}).id==HChip;}   // not under a panel
    return false;
}
static bool click(unsigned id,unsigned arg,ULONGLONG now,bool shift=false) {   // on whatever stands there now: the press goes through the hit test
    POINT at{};if(!find_hot(id,arg,at)) {miss("nothing to press",static_cast<long long>(id)<<16|arg);return false;}
    mouse(WM_MOUSEMOVE,at);mouse(WM_LBUTTONDOWN,at,shift?1:0);edit_frame(now);mouse(WM_LBUTTONUP,at);settle(now);return true;
}
static void over_map(unsigned hex) {harness_hex=hex;mouse(WM_MOUSEMOVE,on_screen(hex));}
static void click_map(unsigned hex,ULONGLONG now) {over_map(hex);mouse(WM_LBUTTONDOWN,on_screen(hex));edit_frame(now);mouse(WM_LBUTTONUP,on_screen(hex));settle(now);}
static unsigned cells(unsigned area) {unsigned n=0;const sedit::World w=game_world();for(unsigned h=0;h<sedit::HexCount;++h)n+=sedit::cell_area(w,h)==area;return n;}
static void type(const wchar_t *t,ULONGLONG now) {for(;*t;++t)push(EvChar,*t);InterlockedExchange(&text_focus,0);push(EvNameCommit);settle(now);}
static void choose_trait_for_check() {const sedit::World w=game_world();for(unsigned t=1;t<=sedit::MaxTrait;++t)if(!sedit::trait_holders(w,t).empty()) {m.trait=t;return;}}
// 집중 편집: order, choosing, typing, several at once, one 되돌리기 for each, and the time a picture takes
static void table_checks(const std::wstring &dir,ULONGLONG &now) {
    using sedit::FieldStat;const sedit::World w=game_world();
    const auto stat=[&](unsigned n,unsigned k) {return static_cast<unsigned>(sedit::person_num(w,n)[0xEC+k]);};
    const auto cell=[](unsigned n,unsigned c) {return (n<<8)|c;};
    click(HAct,ActTable,now+=10000);if(ui_mode()!=ModeTable || !surfaces[SurfTable].rev || table_rows.size()<400)miss("집중 편집 opens",static_cast<long long>(table_rows.size()));
    if(!map_draw::chip_rects.empty())miss("no numbers over the table",static_cast<long long>(map_draw::chip_rects.size()));
    shot(dir,L"30_table");
    click(HTSort,CeField+1,now+=10000);for(size_t i=1;i<table_rows.size();++i)if(stat(table_rows[i-1],1)<stat(table_rows[i],1)) {miss("무력 from the top",static_cast<long long>(i));break;}
    click(HTSort,CeField+1,now+=10000);for(size_t i=1;i<table_rows.size();++i)if(stat(table_rows[i-1],1)>stat(table_rows[i],1)) {miss("the same head turns it round",static_cast<long long>(i));break;}
    click(HTSort,CeForce,now+=10000);{const unsigned a=sedit::person_force_of(w,sedit::person_num(w,table_rows[0])),b=sedit::person_force_of(w,sedit::person_num(w,table_rows[1]));
     if(!a || a!=b || stat(table_rows[0],1)>stat(table_rows[1],1))miss("세력 keeps the order before it",a);}
    for(unsigned k=0;k<3;++k)click(HTSort,k==0?static_cast<unsigned>(CeName):k==1?CeField+sedit::FieldPost:CeField+sedit::FieldAffinity,now+=10000);
    click(HTSort,CeField+1,now+=10000);
    const std::vector<unsigned> r(table_rows.begin(),table_rows.begin()+8);
    click(HCell,cell(r[0],CeName),now+=10000);if(m.t_count!=1 || m.person!=static_cast<int>(r[0]))miss("a press chooses one",m.t_count);shot(dir,L"31_one");
    // typing: Enter goes down, Tab goes right, the rows stay where they are
    {const size_t steps=edit::undo.size();click(HNumCell,cell(r[0],CeField+2),now+=10000);if(m.text_field!=TfNum || !m.t_cell)miss("a press on a number types",m.text_field);
     push(EvChar,L'3');push(EvChar,L'3');settle(now+=1000);shot(dir,L"32_typing");push(EvNameCommit,VK_RETURN);settle(now+=1000);
     if(stat(r[0],2)!=33 || m.t_cell!=cell(r[1],CeField+2)+1 || !text_focus)miss("Enter goes on below",m.t_cell);
     push(EvChar,L'4');push(EvChar,L'4');push(EvKey,VK_TAB);settle(now+=1000);if(stat(r[1],2)!=44 || m.t_cell!=cell(r[1],CeField+3)+1)miss("Tab goes on beside",m.t_cell);
     push(EvNameCancel);InterlockedExchange(&text_focus,0);settle(now+=1000);if(m.text_field || m.t_cell)miss("Esc ends typing",m.t_cell);
     if(!std::equal(r.begin(),r.end(),table_rows.begin()))miss("rows move while typing");
     undo_last();undo_last();if(edit::undo.size()!=steps || stat(r[0],2)==33 || stat(r[1],2)==44)miss("two undos",static_cast<long long>(edit::undo.size()));}
    // dragging over names, Shift and Ctrl
    {POINT a{},b{};if(!find_hot(HCell,cell(r[1],CeName),a) || !find_hot(HCell,cell(r[5],CeName),b))miss("names to drag over");
     mouse(WM_MOUSEMOVE,a);mouse(WM_LBUTTONDOWN,a);edit_frame(now);mouse(WM_MOUSEMOVE,b);edit_frame(now);edit_frame(now);mouse(WM_LBUTTONUP,b);settle(now+=10000);if(m.t_count!=5)miss("dragging chooses rows",m.t_count);
     harness_key=VK_CONTROL;click(HCell,cell(r[3],CeName),now+=10000);harness_key=0;if(m.t_count!=4 || table_on(r[3]))miss("Ctrl takes one out",m.t_count);
     harness_key=VK_CONTROL;click(HCell,cell(r[3],CeName),now+=10000);harness_key=0;
     click(HCell,cell(r[1],CeName),now+=10000);click(HCell,cell(r[5],CeName),now+=10000,true);if(m.t_count!=5)miss("Shift chooses up to here",m.t_count);}
    shot(dir,L"33_many");
    {   // a picture made row by row is the same as one made at once
        const std::vector<uint32_t> bit=surfaces[SurfTable].px;surfaces[SurfTable].rev=0;settle(now+=10000);if(bit!=surfaces[SurfTable].px)miss("rows drawn one by one");
    }
    // one cell of a chosen row = all of them, one undo
    {std::vector<unsigned> was;for(unsigned i=1;i<=5;++i)was.push_back(stat(r[i],0));const size_t steps=edit::undo.size(),ops=edit::current.ops.size();
     click(HNumCell,cell(r[2],CeField+0),now+=10000);type(L"77",now+=10000);for(unsigned i=1;i<=5;++i)if(stat(r[i],0)!=77)miss("one cell for all chosen",i);
     if(edit::undo.size()!=steps+1)miss("one step",static_cast<long long>(edit::undo.size()-steps));
     click(HNumCell,cell(r[2],CeField+0),now+=10000);type(L"+5",now+=10000);if(stat(r[4],0)!=82)miss("+5 adds",stat(r[4],0));undo_last();undo_last();
     for(unsigned i=1;i<=5;++i)if(stat(r[i],0)!=was[i-1])miss("one undo for all",i);if(edit::current.ops.size()!=ops)miss("the list of changes after undo",static_cast<long long>(edit::current.ops.size()));
     click(HTItem,TableAll,now+=10000);m.t_amount=7;click(HAct,ActBulkAdd,now+=10000);if(stat(r[1],0)!=was[0]+7 || edit::undo.size()!=steps+1)miss("다섯 능력 +7",stat(r[1],0));undo_last();if(stat(r[1],0)!=was[0])miss("다섯 능력 undo",stat(r[1],0));}
    {const size_t steps=edit::undo.size();click(HAct,ActBulkTraitIn,now+=10000);shot(dir,L"34_trait_in");if(row_values[LCellPick].size()<20)miss("traits to give",static_cast<long long>(row_values[LCellPick].size()));
     const unsigned t=static_cast<unsigned>(row_values[LCellPick][5]);click(HRow,(LCellPick<<16)|5,now+=10000);
     const auto has=[&](unsigned n) {for(unsigned k=0;k<sedit::TraitSlots;++k)if(sedit::field<uint16_t>(sedit::person_num(w,n),sedit::off::PersonTraits+k*2)==t)return true;return false;};
     for(unsigned i=1;i<=5;++i)if(!has(r[i]))miss("개성 넣기",i);if(!m.t_field)miss("the list stays for the next trait");undo_last();if(edit::undo.size()!=steps)miss("개성 undo",static_cast<long long>(edit::undo.size()));click(HAct,ActPickBack,now+=10000);}
    {std::vector<unsigned> was;const size_t steps=edit::undo.size();for(unsigned i=1;i<=5;++i)was.push_back(place_of(w,sedit::person_num(w,r[i])));click(HAct,ActBulkBase,now+=10000);shot(dir,L"35_send");click(HRow,LCellPick<<16,now+=10000);unsigned moved=0;for(unsigned i=1;i<=5;++i)moved+=place_of(w,sedit::person_num(w,r[i]))==static_cast<unsigned>(row_values[LCellPick][0]);
     if(!moved)miss("거점으로 보내기");if(edit::undo.size()!=steps+1)miss("보내기 is one step",static_cast<long long>(edit::undo.size()-steps));
     undo_last();for(unsigned i=1;i<=5;++i)if(place_of(w,sedit::person_num(w,r[i]))!=was[i-1])miss("보내기 undone",i);click(HAct,ActPickBack,now+=10000);}
    for(unsigned v=1;v<4;++v) {click(HTView,v,now+=10000);wchar_t name[32];swprintf(name,32,L"36_view%u",v);shot(dir,name);}
    click(HTView,0,now+=10000);
    {POINT at{};find_hot(HCell,cell(r[0],CeName),at);mouse(WM_MOUSEMOVE,at);mouse(WM_MOUSEWHEEL,at,static_cast<WPARAM>(-120));settle(now+=10000);if(!scroll[LTable])miss("the wheel scrolls the table",scroll[LTable]);
     const std::vector<uint32_t> bit=surfaces[SurfTable].px;const std::vector<HotRect> spots=surfaces[SurfTable].hots;surfaces[SurfTable].rev=0;settle(now+=10000);size_t off=0;for(size_t i=0;i<bit.size() && i<surfaces[SurfTable].px.size();++i)off+=bit[i]!=surfaces[SurfTable].px[i];
     if(off)miss("rows moved by the wheel",static_cast<long long>(off));if(spots.size()!=surfaces[SurfTable].hots.size())miss("spots after the wheel",static_cast<long long>(spots.size()));else for(size_t i=0;i<spots.size();++i)if(spots[i].y0!=surfaces[SurfTable].hots[i].y0 || spots[i].arg!=surfaces[SurfTable].hots[i].arg) {miss("a spot after the wheel",static_cast<long long>(i));break;}
     mouse(WM_MOUSEWHEEL,at,1200);settle(now+=10000);}
    {POINT at{};find_hot(HBar,LTable,at);if(!at.x)miss("the table's bar");}
    push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.t_count)miss("Esc lets the rows go",m.t_count);shot(dir,L"37_none");
    m.pfilter=0;click(HAct,ActTableTraitFilter,now+=10000);click(HRow,(LCellPick<<16)|2,now+=10000);if(!m.t_trait || table_rows.size()!=sedit::trait_holders(w,m.t_trait).size())miss("개성으로 찾기",static_cast<long long>(table_rows.size()));
    click(HAct,ActTableAll,now+=10000);if(m.t_count!=table_rows.size())miss("보이는 무장 모두",m.t_count);click(HAct,ActTableNone,now+=10000);click(HAct,ActTableAllFilters,now+=10000);
    {LARGE_INTEGER f,a,b;QueryPerformanceFrequency(&f);const auto ms=[&] {return static_cast<double>(b.QuadPart-a.QuadPart)*1000/f.QuadPart;};
     raster(sedit::HexCount,now);scroll[LTable]+=9;QueryPerformanceCounter(&a);screen_surfaces(w,sedit::HexCount,now);QueryPerformanceCounter(&b);const double all=ms();
     scroll[LTable]+=3;QueryPerformanceCounter(&a);screen_surfaces(w,sedit::HexCount,now);QueryPerformanceCounter(&b);const double notch=ms();
     POINT at{};find_hot(HCell,cell(table_rows[12],CeName),at);mouse(WM_MOUSEMOVE,at);QueryPerformanceCounter(&a);screen_surfaces(w,sedit::HexCount,now);QueryPerformanceCounter(&b);const double over=ms();
     QueryPerformanceCounter(&a);screen_surfaces(w,sedit::HexCount,now);QueryPerformanceCounter(&b);printf("  table %dx%d: every row %.1f ms, one notch %.1f ms, one row %.1f ms, nothing new %.2f ms\n",W,H,all,notch,over,ms());scroll[LTable]=0;}
    click(HAct,ActSide,now+=10000);shot(dir,L"38_table_right");click(HAct,ActSide,now+=10000);
    push(EvKey,VK_ESCAPE);settle(now+=10000);if(ui_mode()!=ModeOfficers || surfaces[SurfTable].rev)miss("Esc goes back to the map",ui_mode());
    click_map(centre[5],now+=10000);click(HAct,ActTableBase,now+=10000);if(ui_mode()!=ModeTable || m.t_base!=5 || table_rows.empty())miss("표에서 고치기 of a city",m.t_base);
    for(unsigned n:table_rows)if(place_of(w,sedit::person_num(w,n))!=5) {miss("only who is there",n);break;}
    click(HTab,TabBase,now+=10000);if(ui_mode()!=ModeOfficers)miss("a mode button leaves the table",ui_mode());m.t_base=0;
}
// 개성 / 명품 lists of the table, and where an officer of another force goes (baseid-85, 89, 90)
static void thing_checks(const std::wstring &dir,ULONGLONG &now) {
    const sedit::World w=game_world();const size_t steps=edit::undo.size();
    for(unsigned t=1;t<=60;++t)if(uint8_t *o=sedit::treasure_at(w,t)) {   // some held, some hidden, pictures of their own
        o[sedit::off::TreasureState]=static_cast<uint8_t>(t%3);o[sedit::off::TreasurePicture]=static_cast<uint8_t>(t);
        if(t%3==1) {sedit::field<uint16_t>(o,sedit::off::TreasureOwner)=static_cast<uint16_t>(t*3);sedit::field<uint16_t>(o,sedit::off::TreasureLocation)=0;}
    }
    if(ui_mode()!=ModeTable)click(HAct,ActTable,now+=10000);
    click(HAct,ActKindItems,now+=10000);if(m.t_kind!=2 || table_rows.empty())miss("명품 표",static_cast<long long>(table_rows.size()));shot(dir,L"40_items");
    click(HTSort,ThWorth,now+=10000);for(size_t i=1;i<table_rows.size();++i)if(sedit::read_treasure_field(sedit::treasure_at(w,table_rows[i-1]),4)<sedit::read_treasure_field(sedit::treasure_at(w,table_rows[i]),4)) {miss("가치 from the top",static_cast<long long>(i));break;}
    unsigned item=0;for(unsigned i=0;i<10 && i<table_rows.size();++i)if(sedit::treasure_movable(w,table_rows[i]) && !sedit::treasure_fixed(sedit::treasure_at(w,table_rows[i]))) {item=table_rows[i];break;}
    click(HCell,(item<<8)|ThName,now+=10000);if(!item || m.treasure!=item)miss("a press opens the treasure",m.treasure);shot(dir,L"41_item");
    {const unsigned was=sedit::read_treasure_field(sedit::treasure_at(w,item),4);click(HCell,(item<<8)|ThWorth,now+=10000);if(m.text_field!=TfNum)miss("가치 is typed in its cell",m.text_field);type(L"44",now+=10000);
     if(sedit::read_treasure_field(sedit::treasure_at(w,item),4)!=44)miss("typed 가치",sedit::read_treasure_field(sedit::treasure_at(w,item),4));undo_last();if(sedit::read_treasure_field(sedit::treasure_at(w,item),4)!=was)miss("가치 undone");}
    click(HCell,(item<<8)|ThWhere,now+=10000);if(!m.treasure_give)miss("주인 opens the officers");shot(dir,L"42_item_owner");
    {const unsigned n=static_cast<unsigned>(row_values[LTreasureOwner].empty()?0:row_values[LTreasureOwner][0]);click(HRow,LTreasureOwner<<16,now+=10000);uint8_t *t=sedit::treasure_at(w,item);
     if(!n || sedit::field<uint16_t>(t,sedit::off::TreasureOwner)!=n || sedit::field<uint8_t>(t,sedit::off::TreasureState)!=1)miss("a treasure given",n);undo_last();}
    settle(now+=10000);{const int row=table_row_of(m.treasure);if(!arrows_on)miss("arrow keys go to the list");push(EvKey,VK_DOWN);settle(now+=10000);if(table_row_of(m.treasure)!=row+1)miss("the down key",table_row_of(m.treasure));}
    click(HAct,ActKindTraits,now+=10000);if(m.t_kind!=1 || table_rows.size()<20)miss("개성 표",static_cast<long long>(table_rows.size()));shot(dir,L"43_traits");
    click(HTSort,ThHeld,now+=10000);click(HCell,(table_rows[0]<<8)|ThWords,now+=10000);if(m.trait!=table_rows[0])miss("a press opens the trait",m.trait);shot(dir,L"44_trait");
    push(EvKey,VK_ESCAPE);settle(now+=10000);click(HAct,ActKindOfficers,now+=10000);if(m.t_kind || table_rows.size()<400)miss("back to the officers",static_cast<long long>(table_rows.size()));
    if(edit::undo.size()!=steps)miss("things undone",static_cast<long long>(edit::undo.size()-steps));
    // another force's city: a member without his post, a prisoner, 재야
    unsigned who=0,to=0;const sedit::PersonField *post=sedit::person_field(sedit::FieldPost);
    for(unsigned n:table_rows) {uint8_t *p=sedit::person_num(w,n);if(sedit::field<uint8_t>(p,sedit::off::PersonStatus)==sedit::StPlain && sedit::person_force_of(w,p)) {who=n;break;}}
    if(!who) {miss("an officer to send");return;}
    uint8_t *p=sedit::person_num(w,who);const unsigned from=sedit::person_force_of(w,p);
    click(HCell,(who<<8)|CeName,now+=10000);click(HAct,ActItemPick,now+=10000);shot(dir,L"45_his_items");if(row_values[LCellPick].empty())miss("treasures to give him");
    else {const unsigned id=static_cast<unsigned>(row_values[LCellPick][0]);click(HRow,LCellPick<<16,now+=10000);if(sedit::field<uint16_t>(sedit::treasure_at(w,id),sedit::off::TreasureOwner)!=who)miss("명품 given from his card",id);undo_last();}
    click(HAct,ActPickBack,now+=10000);
    live_person_field(who,sedit::FieldPost,2);
    const unsigned had=post?sedit::read_person_field(p,*post):0u;if(!had)miss("a post to lose");const size_t before=edit::undo.size();std::vector<uint8_t> bytes(p,p+0x170);
    for(unsigned as=0;as<3;++as) {
        click(HAct,ActBulkBase,now+=10000);click(HAct,ActAsMember+as,now+=10000);
        if(as==1) {   // baseid-126: the cities at once, no force asked for; his own force's cities are refused with the reason
            shot(dir,L"46_send_as");size_t own=0;while(own<row_values[LCellPick].size() && sedit::base_force(w,static_cast<unsigned>(row_values[LCellPick][own]))!=from)++own;
            if(own>=row_values[LCellPick].size())miss("the cities are listed at once",static_cast<long long>(row_values[LCellPick].size()));
            else {if(own>=8) {scroll[LCellPick]=static_cast<int>(own);settle(now+=10000);}click(HRow,(LCellPick<<16)|static_cast<unsigned>(own),now+=10000);
                if(edit::undo.size()!=before || session::message.find(L"자기 세력")==std::wstring::npos) {miss("a prisoner of his own force");tell();}scroll[LCellPick]=0;settle(now+=10000);}
        }
        size_t i=0;for(;i<row_values[LCellPick].size();++i) {const unsigned b=static_cast<unsigned>(row_values[LCellPick][i]),f=sedit::base_force(w,b);if(sedit::city_number(b) && f && f!=from) {to=b;break;}}
        if(i>=8 && i<row_values[LCellPick].size()) {scroll[LCellPick]=static_cast<int>(i);settle(now+=10000);}
        click(HRow,(LCellPick<<16)|static_cast<unsigned>(i),now+=10000);
        const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);
        if(place_of(w,p)!=to || st!=(as==0?sedit::StPlain:as==1?sedit::StCaptive:sedit::StFree))miss("sent to another force as",as*100+st);
        if(as==0 && sedit::person_force_of(w,p)!=sedit::base_force(w,to))miss("he serves the new force",sedit::person_force_of(w,p));
        if(as==1 && shown_force(w,p)!=from)miss("a prisoner keeps the force he served",shown_force(w,p));
        if(sedit::field<uint8_t>(p,sedit::off::PersonPost)!=sedit::FreePost)miss("the old post is gone",sedit::field<uint8_t>(p,sedit::off::PersonPost));
        while(edit::undo.size()>before)undo_last();
        if(memcmp(bytes.data(),p,bytes.size())) {size_t k=0;while(bytes[k]==p[k])++k;miss("sent back as he was",static_cast<long long>(k));}
        settle(now+=10000);if(m.t_field)click(HAct,ActPickBack,now+=10000);
    }
    m.put_as=0;while(edit::undo.size()>steps)undo_last();
    {   // baseid-91 포로: any force but the holder's, for 재야 and the holder's own officers too, from the 신분 page, the many and 보내기
        const unsigned mine=sedit::base_force(w,place_of(w,p));bytes.assign(p,p+0x170);click(HCell,(who<<8)|CeName,now+=10000);click(HTItem,0x103,now+=10000);click(HAct,ActCapture,now+=10000);shot(dir,L"47_captive_page");
        if(!m.hold || row_values[LDest].size()<2)miss("the forces he can be of",static_cast<long long>(row_values[LDest].size()));
        for(int f:row_values[LDest])if(static_cast<unsigned>(f)==mine)miss("the holder is not on the list",f);
        const unsigned other=static_cast<unsigned>(row_values[LDest][1]),at=place_of(w,p);click(HRow,(LDest<<16)|1u,now+=10000);
        if(sedit::field<uint8_t>(p,sedit::off::PersonStatus)!=sedit::StCaptive || shown_force(w,p)!=other || place_of(w,p)!=at || m.hold)miss("a prisoner of the force chosen",shown_force(w,p));
        shot(dir,L"48_captive_done");undo_last();if(memcmp(bytes.data(),p,bytes.size()))miss("no prisoner any more");
        live_structure(sedit::Op{sedit::OpKind::PersonFree,who,0,0});click(HCell,(who<<8)|CeName,now+=10000);m.t_pages=false;++rev;settle(now+=10000);
        const size_t free_steps=edit::undo.size();size_t i=0;   // baseid-126: 재야 serves nobody: refused, with where to go instead; 재야로 moves him anywhere, also in his old force's land
        const auto send=[&](unsigned act,unsigned b) {click(HAct,act,now+=10000);for(i=0;i<row_values[LCellPick].size() && static_cast<unsigned>(row_values[LCellPick][i])!=b;)++i;scroll[LCellPick]=i>=8?static_cast<int>(i):0;settle(now+=10000);click(HRow,(LCellPick<<16)|static_cast<unsigned>(i),now+=10000);};
        for(unsigned b=1;b<=10;++b)if(sedit::base_force(w,b)==from && b!=place_of(w,p))to=b;
        click(HAct,ActBulkBase,now+=10000);send(ActAsCaptive,to);if(edit::undo.size()!=free_steps || session::message.find(L"「신분」")==std::wstring::npos) {miss("재야 sent as a prisoner");tell();}
        send(ActAsFree,to);if(sedit::field<uint8_t>(p,sedit::off::PersonStatus)!=sedit::StFree || place_of(w,p)!=to) {miss("재야로 to another city",place_of(w,p));tell();}
        undo_last();undo_last();settle(now+=10000);send(ActAsFree,to);if(sedit::field<uint8_t>(p,sedit::off::PersonStatus)!=sedit::StFree || place_of(w,p)!=to) {miss("재야로 in a city of the force he serves",place_of(w,p));tell();}
        {   // a prisoner is moved on to another holder, still of the same force
            while(edit::undo.size()>steps)undo_last();unsigned first=0,next=0;for(unsigned b=1;b<=10;++b)if(const unsigned f=sedit::base_force(w,b))if(f!=from) {if(!first)first=b;else if(f!=sedit::base_force(w,first))next=b;}
            settle(now+=10000);send(ActAsCaptive,first);if(next) {send(ActAsCaptive,next);if(sedit::field<uint8_t>(p,sedit::off::PersonStatus)!=sedit::StCaptive || shown_force(w,p)!=from || place_of(w,p)!=next) {miss("a prisoner moved on",shown_force(w,p));tell();}}else miss("a third force");
        }
        while(edit::undo.size()>steps)undo_last();if(memcmp(bytes.data(),p,bytes.size()) && sedit::field<uint8_t>(p,sedit::off::PersonStatus)!=sedit::StPlain)miss("back as he was");
        m.put_as=0;if(m.t_field)click(HAct,ActPickBack,now+=10000);
        table_clear();unsigned marked=0;for(unsigned n:table_rows)if(marked<6) {table_mark(n,true);++marked;}table_settle();++rev;settle(now+=10000);
        click(HAct,ActBulkCapture,now+=10000);shot(dir,L"49_captive_many");i=0;while(i<row_values[LCellPick].size() && static_cast<unsigned>(row_values[LCellPick][i])!=other)++i;
        unsigned can=0;for(unsigned n:table_chosen())if(sedit::person_movable(w,n)) {const unsigned at2=held_base(w,sedit::person_num(w,n));can+=at2 && sedit::base_force(w,at2) && sedit::base_force(w,at2)!=other;}
        click(HRow,(LCellPick<<16)|static_cast<unsigned>(i),now+=10000);unsigned held=0;for(unsigned n:table_chosen()) {uint8_t *q=sedit::person_num(w,n);held+=sedit::field<uint8_t>(q,sedit::off::PersonStatus)==sedit::StCaptive && shown_force(w,q)==other;}
        if(held!=can || !can)miss("many prisoners at once",held*100+can);while(edit::undo.size()>steps)undo_last();table_clear();table_settle();
    }
    click(HTab,TabBase,now+=10000);
}
static void city_checks(const std::wstring &dir,ULONGLONG &now) {   // baseid-82, 84: the second column, the page's sums, dragging out of 무장 넣기
    const sedit::World w=game_world();const size_t steps=edit::undo.size();click_map(centre[5],now+=10000);
    {const unsigned f=ChipSum+sedit::AreaFieldCommerce,arg=(5u<<8)|f;const long long was=chip_value(w,5,f);POINT at{};
     if(!find_hot(HChip,arg,at))miss("금 산출 beside the chosen city");
     else {mouse(WM_MOUSEMOVE,at);mouse(WM_MOUSEWHEEL,at,120);settle(now+=10000);if(chip_value(w,5,f)<=was)miss("the wheel raises 금 산출",chip_value(w,5,f));
         click(HChip,arg,now+=10000);type(L"1234",now+=10000);if(chip_value(w,5,f)!=std::min<long long>(1234,chip_limit(w,5,f)))miss("typed 금 산출",chip_value(w,5,f));}
     while(edit::undo.size()>steps)undo_last();if(chip_value(w,5,f)!=was)miss("금 산출 undone",chip_value(w,5,f));}
    click_map(centre[5],now+=10000);click(HAct,ActPut,now+=10000);if(!m.put_pick)miss("무장 넣기 opens");shot(dir,L"47_put");
    unsigned b=0;POINT to{};for(const map_draw::ChipRect &r:map_draw::chip_rects)if(r.base<52 && sedit::base_force(w,r.base) && hit_test(POINT{r.x+r.first/2,r.y+r.h/2},RECT{0,0,W,H}).id==HChip) {b=r.base;to={r.x+r.first/2,r.y+r.h/2};}
    for(unsigned k=0;k<2 && b;++k) {   // two, one after the other
        unsigned n=0,i=0;for(;i<row_values[LPutPick].size();++i) {n=static_cast<unsigned>(row_values[LPutPick][i]);uint8_t *p=sedit::person_num(w,n);if(!put_refused(p) && place_of(w,p)!=b)break;}
        POINT at{};scroll[LPutPick]=static_cast<int>(i);settle(now+=10000);if(!find_hot(HRow,(LPutPick<<16)|i,at)) {miss("an officer to drag",i);break;}
        mouse(WM_MOUSEMOVE,at);mouse(WM_LBUTTONDOWN,at);edit_frame(now);mouse(WM_MOUSEMOVE,to);edit_frame(now);settle(now);if(!k)shot(dir,L"48_put_drag");mouse(WM_LBUTTONUP,to);settle(now+=10000);
        if(place_of(w,sedit::person_num(w,n))!=b)miss("dropped into the city",n);if(!m.put_pick)miss("the list stays for the next one",k);
    }
    if(!b)miss("a city to drop on");
    while(edit::undo.size()>steps)undo_last();push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.put_pick)click(HAct,ActPutClose,now+=10000);
}
static void siege_checks(const std::wstring &dir,ULONGLONG &now) {   // baseid-98: 포위점령 예외
    const sedit::World w=game_world();const size_t steps=edit::undo.size();origin::take(w);
    uint8_t &five=sedit::field<uint8_t>(sedit::area_at(w,5),sedit::AreaFlags),&six=sedit::field<uint8_t>(sedit::area_at(w,6),sedit::AreaFlags);const uint8_t was5=five,was6=six;
    click(HTab,TabArea,now+=10000);choose_area(0);settle(now+=10000);shot(dir,L"60_area_start");
    click(HAct,ActSiege,now+=10000);if(!m.siege_page || m.area)miss("포위점령 설정 opens",m.area);shot(dir,L"61_siege");
    click_map(centre[5],now+=10000);if(m.area!=5 || !m.siege_page || five!=was5)miss("a press chooses the area",m.area);
    click_map(centre[5]+1,now+=10000);if(five!=static_cast<uint8_t>(was5^0x40) || edit::undo.size()!=steps+1)miss("a second press turns it over",five);
    shot(dir,L"62_siege_area");
    click(HAct,ActSiegeOff,now+=10000);click(HAct,ActSiegeOn,now+=10000);if(!(five&0x40) || ((five^was5)&0xBF))miss("예외, and no other bit",five);
    click(HAct,ActSiegeCityOff,now+=10000);for(unsigned a:siege_city(w,5))if(siege_out(w,a))miss("모두 일어남",a);
    click(HAct,ActSiegeCityOn,now+=10000);const std::vector<unsigned> all=siege_city(w,5);for(unsigned a:all)if(!siege_out(w,a))miss("모두 예외",a);
    click(HAct,ActSiegeList,now+=10000);if(row_values[LSiege].size()<all.size())miss("the list of them",static_cast<long long>(row_values[LSiege].size()));shot(dir,L"63_siege_list");
    {const unsigned first=static_cast<unsigned>(row_values[LSiege][0]);click(HCycle,LSiege<<16,now+=10000);if(siege_out(w,first))miss("예외 풀기",first);}
    {set_tab(TabChanges);settle(now+=10000);bool seen=false;for(const Change &c:changes(w))seen=seen || (c.kind==sedit::OpKind::AreaFieldSet && c.b==sedit::AreaFieldEdge && c.now==(c.back && c.was==L"예외"?L"됨":L"예외"));if(!seen)miss("in 고친 곳");set_tab(TabArea);m.siege_page=m.siege_list=true;settle(now+=10000);}
    click(HAct,ActSiegeReset,now+=10000);if(five!=was5 || six!=was6)miss("모두 원래대로",five);
    push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.siege_page)miss("Esc closes it");
    click_map(centre[5],now+=10000);shot(dir,L"64_area_page");
    while(edit::undo.size()>steps)undo_last();if(five!=was5 || six!=was6)miss("포위점령 undone",five);
    origin::ready=false;choose_area(0);set_tab(TabBase);settle(now+=10000);
}
static void check_page_checks(const std::wstring &dir,ULONGLONG &now) {   // baseid-115·116: 확인할 것
    const sedit::World w=game_world();const size_t steps=edit::undo.size();
    unsigned a=0,b=0;for(unsigned x=1;x<=sedit::MaxArea && !b;++x)if(sedit::area_at(w,x) && sedit::area_kind_now(w,x) && !sedit::area_castle(w,x) && !sedit::near_cities(w,x).empty()) {if(!a)a=x;else b=x;}
    if(!a || !b) {miss("two places to name");return;}
    if(rename_places({{a,L"새마을"},{b,L"새마을"}})!=2 || edit::undo.size()!=steps+1)miss("two names in one step");
    dead_key=0;check_places(w);if(name_list.size()<2)miss("the same name twice",static_cast<long long>(name_list.size()));
    click(HAct,ActIssues,now+=10000);shot(dir,L"65_check_box");
    click(HAct,ActNames,now+=10000);if(m.check_page!=2 || !m.area)miss("이름 고치기 opens",m.area);shot(dir,L"66_names");
    click(HAct,ActNamesNumber,now+=10000);dead_key=0;check_places(w);for(const sedit::NameClash &c:name_list)if(c.own)miss("모두 번호 붙이기",c.area);
    open_check(1);check_choose(a,true);settle(now+=10000);shot(dir,L"67_homes");
    {const unsigned was=area_home_base(w,a),to=sedit::near_cities(w,a)[0].city;click(HHome,to,now+=10000);const sedit::Op *o=edit::current.find(sedit::OpKind::AreaBase,a);
     if(area_home_base(w,a)!=to || !o || !o->c)miss("a city for the place",to);undo_last();if(area_home_base(w,a)!=was)miss("and back",was);}
    push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.check_page)miss("Esc closes the page",m.check_page);
    while(edit::undo.size()>steps)undo_last();dead_key=0;check_places(w);choose_area(0);set_tab(TabBase);settle(now+=10000);
}
static void preset_checks(const std::wstring &dir,ULONGLONG &now) {   // baseid-86, 87: 고친 곳, 프리셋, 찾기
    const sedit::World w=game_world();
    while(!edit::undo.empty())undo_last();
    edit::current.ops.clear();origin::take(w);const size_t steps=edit::undo.size();
    unsigned who=0,moved=0,to=0;
    for(unsigned n=1;n<=400;++n) {uint8_t *p=sedit::person_num(w,n);if(!p || sedit::field<uint8_t>(p,sedit::off::PersonStatus)!=sedit::StPlain || !sedit::person_force_of(w,p) || !place_of(w,p))continue;if(!who)who=n;else {moved=n;break;}}
    if(!who || !moved) {miss("two officers");return;}
    const unsigned from=sedit::person_force_of(w,sedit::person_num(w,moved));
    for(unsigned b=1;b<46;++b)if(sedit::base_force(w,b) && sedit::base_force(w,b)!=from) {to=b;break;}
    uint8_t *p=sedit::person_num(w,who),*q=sedit::person_num(w,moved);const std::vector<uint8_t> p0(p,p+0x1C8),q0(q,q+0x1C8);
    const sedit::PersonField &might=*sedit::person_field(1);const unsigned was=sedit::read_person_field(p,might),want=was==77?78u:77u;const uint32_t gold=sedit::read_base_field(w,5,sedit::BaseFieldGold);
    live_person_field(who,1,want);live_tail(sedit::Op{sedit::OpKind::BaseFieldSet,5,sedit::BaseFieldGold,gold==4321?4322u:4321u});
    {std::vector<sedit::Op> ops;bool dead=false;if(!put_ops(w,moved,to,ops,dead) || !live_structure_ops(ops))miss("an officer moved",moved);}
    unsigned cell=0,ground=0;
    for(unsigned k=0;k<400 && !cell;++k) {const unsigned c=centre[12]+300+k;if(c>=sedit::HexCount)break;uint8_t *x=sedit::hex_at(w,c);ground=sedit::field<uint8_t>(x,sedit::off::HexTerrain);const unsigned g=ground==2?3u:2u;
        begin_stroke();unsigned no=0;if(sedit::paintable_terrain(ground) && live_cell(sedit::Op{sedit::OpKind::Terrain,c,g,0},&edit::undo.back().cells,no,false)) {cell=c;++edit::dirty;}end_stroke();}
    if(!cell)miss("a painted cell");
    const unsigned place=place_of(w,q);++rev;
    // 고친 곳
    click(HAct,ActMore,now+=10000);settle(now);{unsigned i=0;while(i<DataPages && data_pages[i].tab!=TabChanges)++i;shot(dir,L"49_more");click(HMore,i,now+=10000);}m.more_on=false;settle(now+=10000);
    if(m.tab!=TabChanges || row_values[LChanges].size()!=4)miss("four changes",static_cast<long long>(row_values[LChanges].size()));
    for(unsigned i=0;i<row_values[LChanges].size();++i)if(changes(w)[static_cast<size_t>(row_values[LChanges][i])].kind==sedit::OpKind::PersonMove)click(HRow,(LChanges<<16)|i,now+=10000);
    shot(dir,L"50_changes");{const size_t before=edit::undo.size();click(HAct,ActChangeBack,now+=10000);
    if(place_of(w,q)!=place_of(w,const_cast<uint8_t *>(q0.data())) || sedit::person_force_of(w,q)!=from)miss("he is back where he was",place_of(w,q));
    if(changes(w).size()!=3)miss("a change that went back is not listed",static_cast<long long>(changes(w).size()));
    while(edit::undo.size()>before)undo_last();}
    if(place_of(w,q)!=place)miss("되돌리기 of 원본 값으로",place_of(w,q));
    {const size_t before=edit::undo.size();settle(now+=10000);click(HAct,ActChangeRedo,now+=10000);
    if(!changes(w).empty() || sedit::read_person_field(p,might)!=was || sedit::read_base_field(w,5,sedit::BaseFieldGold)!=gold || sedit::field<uint8_t>(sedit::hex_at(w,cell),sedit::off::HexTerrain)!=ground)miss("everything at its original value",static_cast<long long>(changes(w).size()));
    undo_last();if(edit::undo.size()!=before || changes(w).size()!=4)miss("one press brings all back",static_cast<long long>(changes(w).size()));}
    // 프리셋: saved, everything undone, put on again, one 되돌리기
    const std::wstring root=game_folder()+L"\\AI_TacticsMod";CreateDirectoryW(root.c_str(),nullptr);
    {unsigned i=0;while(i<DataPages && data_pages[i].tab!=TabPreset)++i;click(HAct,ActMore,now+=10000);click(HMore,i,now+=10000);m.more_on=false;settle(now+=10000);}
    for(const PresetFile &f:preset_files)DeleteFileW((preset_folder()+L"\\"+f.file).c_str());list_presets();++rev;settle(now+=10000);
    if(m.tab!=TabPreset)miss("the preset page",m.tab);
    click(HName,TfPreset<<8,now+=10000);type(L"능력치 조정",now+=10000);if(m.p_name!=L"능력치 조정")miss("the name of the preset",static_cast<long long>(m.p_name.size()));shot(dir,L"51_preset");
    click(HAct,ActPresetSave,now+=10000);if(preset_files.size()!=1 || preset_files[0].n[sedit::PresetPeople]!=2 || preset_files[0].n[sedit::PresetBases]!=1 || preset_files[0].n[sedit::PresetGround]!=1)miss("the preset file",static_cast<long long>(preset_files.size()));
    while(edit::undo.size()>steps)undo_last();if(memcmp(p,p0.data(),0x1A0) || memcmp(q,q0.data(),0x1A0))miss("undone before the preset");
    settle(now+=10000);click(HRow,LPresets<<16,now+=10000);shot(dir,L"52_preset_open");click(HAct,ActPresetHere,now+=10000);
    if(!m.p_report || report.in.size()<4 || !report.out.empty())miss("what the preset did",static_cast<long long>(report.in.size()*100+report.out.size()));shot(dir,L"55_report");push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.p_report)miss("Esc closes the report");
    if(sedit::read_person_field(p,might)!=want || sedit::read_base_field(w,5,sedit::BaseFieldGold)==gold || place_of(w,q)!=place || sedit::field<uint8_t>(sedit::hex_at(w,cell),sedit::off::HexTerrain)==ground)miss("the preset is on",place_of(w,q));
    undo_last();if(edit::undo.size()!=steps || memcmp(p,p0.data(),0x1A0) || memcmp(q,q0.data(),0x1A0) || sedit::read_base_field(w,5,sedit::BaseFieldGold)!=gold || sedit::field<uint8_t>(sedit::hex_at(w,cell),sedit::off::HexTerrain)!=ground)miss("the preset undone at once",static_cast<long long>(edit::undo.size()));
    settle(now+=10000);click(HKindPick,sedit::PresetBases,now+=10000);click(HAct,ActPresetHere,now+=10000);click(HAct,ActReportClose,now+=10000);if(sedit::read_base_field(w,5,sedit::BaseFieldGold)!=gold || sedit::read_person_field(p,might)!=want)miss("only the kinds that are on");undo_last();m.p_kinds=31;
    {   // baseid-94: a preset with a city that is not here: nobody moves there, its land stays, and the page says why
        std::string text;sedit::Scenario s;const std::wstring at=preset_folder()+L"\\"+preset_files[0].file;if(!read_file(at,text) || !sedit::parse_scenario(text,s))miss("the preset file reads");
        const std::vector<sedit::Op> was_ops=s.edits.ops;const uint8_t land=sedit::field<uint8_t>(sedit::area_at(w,5),sedit::off::AreaHomeBase);
        s.edits.ops.push_back(sedit::base_found_op(46,5,5));s.edits.ops.push_back(sedit::Op{sedit::OpKind::AreaBase,5,46,0});s.edits.ops.push_back(sedit::Op{sedit::OpKind::PersonMove,who,1,46});
        s.edits.ops.push_back(sedit::Op{sedit::OpKind::PersonMove,sedit::field<uint16_t>(sedit::force_at(w,sedit::base_force(w,5)),sedit::off::ForceRuler),1,1});
        write_file(at,sedit::serialize_scenario(s));list_presets();++rev;settle(now+=10000);
        const unsigned home=place_of(w,p);click(HAct,ActPresetHere,now+=10000);
        if(place_of(w,p)!=home || sedit::field<uint8_t>(sedit::area_at(w,5),sedit::off::AreaHomeBase)!=land)miss("nothing goes to a city that is not here",place_of(w,p));
        if(report.out.size()!=4 || !m.p_report_out)miss("four left out",static_cast<long long>(report.out.size()));shot(dir,L"56_report_out");
        click(HAct,ActReportIn,now+=10000);if(m.p_report_out)miss("the other list");click(HAct,ActReportClose,now+=10000);undo_last();if(edit::undo.size()!=steps)miss("one press",static_cast<long long>(edit::undo.size()));
        s.edits.ops=was_ops;write_file(at,sedit::serialize_scenario(s));list_presets();++rev;settle(now+=10000);
    }
    base_names={{1,190,L"반동탁 연합"},{2,194,L"군웅할거"},{3,200,L"관도 전투"},{4,208,L"적벽 대전"}};++rev;settle(now+=10000);click(HAct,ActPresetOther,now+=10000);shot(dir,L"53_preset_other");if(row_values[LPresetBase].size()!=4)miss("the scenarios to choose",static_cast<long long>(row_values[LPresetBase].size()));
    push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.p_other || m.p_file.empty())miss("Esc: back to the preset");
    click(HAct,ActPresetDelete,now+=10000);click(HAct,ActPresetDelete,now+=1000);if(!preset_files.empty())miss("the preset is gone",static_cast<long long>(preset_files.size()));
    // 찾기
    click(HAct,ActFind,now+=10000);if(m.tab!=TabFind)miss("찾기 opens",m.tab);
    set_tab(TabBase);settle(now+=10000);push(EvKey,'F');settle(now+=10000);if(m.tab!=TabFind || m.text_field!=TfSearch || m.text_list!=LFind)miss("Ctrl+F",m.tab);
    for(wchar_t c:base_name(w,5))push(EvChar,c);settle(now+=10000);shot(dir,L"54_find");if(row_values[LFind].empty() || row_values[LFind][0]!=((1<<16)|5))miss("the city is found first",row_values[LFind].empty()?0:row_values[LFind][0]);
    push(EvNameCommit,VK_RETURN);settle(now+=10000);if(m.tab!=TabBase || m.base_detail!=5)miss("Enter goes there",m.base_detail);
    click(HAct,ActFind,now+=10000);search[LFind]=person_name(w,who);++rev;settle(now+=10000);
    {unsigned i=0;while(i<row_values[LFind].size() && row_values[LFind][i]!=static_cast<int>(who))++i;if(i>=row_values[LFind].size())miss("the officer is found",who);else find_go(i);++rev;settle(now+=10000);if(m.person!=static_cast<int>(who))miss("his page opens",m.person);}
    search[LFind].clear();close_person();choose_base(0);set_tab(TabBase);origin::ready=false;if(edit::undo.size()!=steps)miss("nothing left over",static_cast<long long>(edit::undo.size()));settle(now+=10000);
}
#include "scenario_editor_press_checks.inl"
static void feedback_checks(const std::wstring &dir,ULONGLONG &now) {   // baseid-119~122, the way the user came to each of them (baseid-123: check_base_change)
    const sedit::World w=game_world();const size_t steps=edit::undo.size();
    const auto row=[&](unsigned list,int value)->int {const std::vector<int> &v=row_values[list];for(size_t i=0;i<v.size();++i)if(v[i]==value)return static_cast<int>(i);return -1;};
    const auto undo_all=[&]{while(edit::undo.size()>steps)undo_last();};
    // 119: 무장 has city 3, then 영역, then the right-click numbers of three cities one after the other: each its own, shown and changed
    click(HTab,TabBase,now+=10000);look(centre[12],46);click_map(centre[5],now+=10000);m.base_detail=3;settle(now+=1000);click(HTab,TabArea,now+=10000);
    const unsigned fields[3]={sedit::BaseFieldGold,sedit::BaseFieldFood,sedit::BaseFieldTroops};
    const unsigned three[3]={5,6,7};
    for(unsigned k=0;k<3;++k) {
        const unsigned c=three[k];look(centre[c],46);uint32_t was[sedit::FirstGate][3];for(unsigned b=1;b<sedit::FirstGate;++b)for(unsigned f=0;f<3;++f)was[b][f]=sedit::base_at(w,b)?sedit::read_base_field(w,b,fields[f]):0u;
        over_map(centre[c]);mouse(WM_RBUTTONUP,on_screen(centre[c]));settle(now+=10000);click(HAct,ActMenuValues,now+=10000);if(m.menu_page!=2) {miss("the numbers of the menu",c);continue;}
        if(!k)shot(dir,L"70_menu_values");
        for(unsigned f=0;f<3;++f) {
            const NumMeta on_menu=num_meta[num_key(about_of(AbBase,c),0x400+fields[f])];if(on_menu.v!=static_cast<long long>(was[c][f]))miss("the menu shows the pressed city",on_menu.v);
            click(HPlus,0x400+fields[f],now+=10000);
            for(unsigned b=1;b<sedit::FirstGate;++b)if(sedit::base_at(w,b)) {const bool changed=sedit::read_base_field(w,b,fields[f])!=was[b][f];if(changed!=(b==c))miss(b==c?"the pressed city's number":"another city's number",b);}
        }
        push(EvKey,VK_ESCAPE);push(EvKey,VK_ESCAPE);settle(now+=10000);
    }
    undo_all();
    // 120: 인구 beside the name = the land the city stands on; the places of the city keep theirs
    click(HTab,TabBase,now+=10000);look(centre[5],46);click_map(centre[5],now+=10000);
    {const unsigned f=ChipSum+sedit::AreaFieldPopulation,own=base_area_of(w,5);std::vector<uint32_t> was(sedit::MaxArea+1,0u);unsigned others=0;
     for(unsigned a=1;a<=sedit::MaxArea;++a)if(sedit::area_at(w,a)) {was[a]=sedit::read_area_field(w,a,sedit::AreaFieldPopulation);others+=a!=own && area_home_base(w,a)==5;}
     if(!others)miss("the city has places of its own");
     if(chip_value(w,5,f)!=static_cast<long long>(was[own]))miss("인구 is the city's own land",chip_value(w,5,f));
     click(HChip,(5u<<8)|f,now+=10000);type(L"54321",now+=10000);
     for(unsigned a=1;a<=sedit::MaxArea;++a)if(sedit::area_at(w,a)) {const uint32_t v=sedit::read_area_field(w,a,sedit::AreaFieldPopulation);if(v!=(a==own?54321u:was[a])) {miss("인구 of an area",a);printf("  own %u, %u instead of %u\n",own,v,was[a]);tell();}}
     shot(dir,L"71_city_population");undo_all();if(sedit::read_area_field(w,own,sedit::AreaFieldPopulation)!=was[own])miss("인구 undone",own);}
    // 121: 주 → its city → another 주: the number of cities asked for follows on both sides, one 되돌리기
    if(m.more_on)click(HAct,ActMore,now+=10000);
    set_tab(TabGeo);m.geo=0;settle(now+=10000);shot(dir,L"72_provinces");
    {const unsigned city=5,from=sedit::state_of(w,city),id=sedit::state_geo(w,from);const int at=row(LGeo,static_cast<int>(id));
     if(at<0)miss("the 주 of the city in the list",id);
     else {
        click(HRow,(LGeo<<16)|static_cast<unsigned>(at),now+=10000);if(m.geo!=id)miss("a 주 opens",m.geo);shot(dir,L"73_province");
        const int c=row(LProvinceCity,static_cast<int>(city));if(c<0)miss("its cities",city);
        else {
            const unsigned to=from==1?2u:1u,had=static_cast<unsigned>(sedit::state_cities(w,from).size()),have=static_cast<unsigned>(sedit::state_cities(w,to).size());
            uint8_t *g0=sedit::geo_at(w,id),*g1=sedit::geo_at(w,sedit::state_geo(w,to));const unsigned n0=geo::read(g0,0),n1=geo::read(g1,0);
            click(HRow,(LProvinceCity<<16)|static_cast<unsigned>(c),now+=10000);if(m.province_city!=city)miss("the city is asked about",m.province_city);shot(dir,L"74_province_pick");
            const int r=row(LProvincePick,static_cast<int>(to));if(r<0)miss("the 주 to choose from",to);
            else {
                scroll[LProvincePick]=0;settle(now+=1000);click(HRow,(LProvincePick<<16)|static_cast<unsigned>(r),now+=10000);
                if(sedit::state_of(w,city)!=to)miss("the city goes to the 주",sedit::state_of(w,city));
                if(sedit::state_cities(w,from).size()!=had-1 || sedit::state_cities(w,to).size()!=have+1)miss("both lists",static_cast<long long>(sedit::state_cities(w,to).size()));
                if(geo::read(g0,0)!=sedit::geo_fit_need(geo::original(w,id)->need,had,had-1) || geo::read(g1,0)!=sedit::geo_fit_need(geo::original(w,sedit::state_geo(w,to))->need,have,have+1))miss("필요한 성 수 of both",geo::read(g1,0));
                {sedit::EditSet back_in;unsigned skipped=0;sedit::EditSet out=edit::current;if(!sedit::parse(sedit::serialize(out),back_in,&skipped) || skipped || !back_in.find_keyed(sedit::OpKind::CityProvince,city,0))miss("the 주 in the file",skipped);}
                shot(dir,L"75_province_moved");if(edit::undo.size()!=steps+1)miss("one step",static_cast<long long>(edit::undo.size())-static_cast<long long>(steps));
                undo_last();if(sedit::state_of(w,city)!=from || geo::read(g0,0)!=n0 || geo::read(g1,0)!=n1)miss("one 되돌리기 gives the 주 back",sedit::state_of(w,city));
            }
        }
        push(EvKey,VK_ESCAPE);push(EvKey,VK_ESCAPE);settle(now+=10000);
     }}
    // 122: 규모별 상한 connects when its page opens, and a press changes the number
    limits::reset();set_tab(TabBase);m.base_mode=2;settle(now+=10000);shot(dir,L"76_caps");
    if(!limits::hooked())miss("규모별 상한 connects when its page opens");
    {const uint32_t was=limits::read(1,0);click(HMinus,0xA04,now+=10000);if(limits::read(1,0)>=was)miss("규모별 상한 changes",limits::read(1,0));undo_all();if(limits::read(1,0)!=was)miss("규모별 상한 undone",limits::read(1,0));}
    m.base_mode=1;set_tab(TabBase);settle(now+=10000);
}
static void run(const std::wstring &dir,int bw,int bh) {
    W=bw;H=bh;bd=D3D11_TEXTURE2D_DESC();bd.Width=static_cast<UINT>(W);bd.Height=static_cast<UINT>(H);bd.MipLevels=bd.ArraySize=1;bd.Format=DXGI_FORMAT_B8G8R8A8_UNORM;bd.SampleDesc.Count=1;bd.BindFlags=D3D11_BIND_RENDER_TARGET;
    if(FAILED(dev->CreateTexture2D(&bd,nullptr,&back))) {miss("back buffer");return;}
    new_ui=true;base_state();make_map();session::base=1;session::title=L"반동탁 연합 편집 1";base_title=L"반동탁 연합";
    buffer_w=W;buffer_h=H;set_tab(TabBase);gfx::fit_log.clear();
    const sedit::World w=game_world();ULONGLONG now=100000;look(centre[12],46);over_map(centre[12]+1500);
    settle(now);
    if(ui_mode()!=ModeOfficers || map_draw::chip_rects.empty())miss("numbers beside the names",static_cast<long long>(map_draw::chip_rects.size()));
    shot(dir,L"01_officers_start");
    click_map(centre[5],now+=10000);if(m.base_detail!=5 || ui_mode()!=ModeOfficers)miss("a city opens its officers",m.base_detail);
    shot(dir,L"02_city");
    // numbers: wheel, typing, several at once, one 되돌리기 each
    {const unsigned arg=(5u<<8)|sedit::BaseFieldTroops;const uint32_t was=sedit::read_base_field(w,5,sedit::BaseFieldTroops);POINT at{};
     if(!find_hot(HChip,arg,at))miss("the chosen city has its numbers");
     else {
        mouse(WM_MOUSEMOVE,at);mouse(WM_MOUSEWHEEL,at,120);settle(now+=10000);
        if(sedit::read_base_field(w,5,sedit::BaseFieldTroops)!=was+1000)miss("the wheel steps the troops",sedit::read_base_field(w,5,sedit::BaseFieldTroops));
        click(HChip,arg,now+=10000);if(m.text_field!=TfNum || !m.chip_edit || !surfaces[SurfPad].rev)miss("a press on a number starts typing",m.text_field);
        push(EvChar,L'4');push(EvChar,L'3');settle(now+=1000);shot(dir,L"03_number");
        type(L"210",now+=10000);if(sedit::read_base_field(w,5,sedit::BaseFieldTroops)!=43210 || m.chip_edit || surfaces[SurfPad].rev)miss("typed troops",sedit::read_base_field(w,5,sedit::BaseFieldTroops));
        std::vector<unsigned> seen;for(const map_draw::ChipRect &r:map_draw::chip_rects)if(r.base<52 && r.base!=5 && hit_test(POINT{r.x+r.w/2,r.y+4},RECT{0,0,W,H}).id==HChip)seen.push_back(r.base);
        if(seen.size()<2)miss("cities in sight",static_cast<long long>(seen.size()));
        else {
            const size_t steps=edit::undo.size();
            click(HChip,(seen[0]<<8)|sedit::BaseFieldGold,now+=10000,true);click(HChip,(seen[1]<<8)|sedit::BaseFieldGold,now+=10000,true);shot(dir,L"04_number_many");
            const uint32_t a=sedit::read_base_field(w,seen[0],sedit::BaseFieldGold),b=sedit::read_base_field(w,seen[1],sedit::BaseFieldGold);
            click(HChip,(seen[0]<<8)|sedit::BaseFieldGold,now+=10000);type(L"7777",now+=10000);
            if(sedit::read_base_field(w,seen[0],sedit::BaseFieldGold)!=7777 || sedit::read_base_field(w,seen[1],sedit::BaseFieldGold)!=7777)miss("one value for two cities",sedit::read_base_field(w,seen[1],sedit::BaseFieldGold));
            undo_last();if(sedit::read_base_field(w,seen[0],sedit::BaseFieldGold)!=a || sedit::read_base_field(w,seen[1],sedit::BaseFieldGold)!=b || edit::undo.size()!=steps)miss("one press undoes both",static_cast<long long>(edit::undo.size())-static_cast<long long>(steps));
            m.chip_sel.clear();
        }
     }}
    // the owner from the city's page
    click_map(centre[5],now+=10000);click(HAct,ActOwnerPick,now+=10000);shot(dir,L"05_owner");
    {const unsigned to=sedit::base_force(w,5)==2?3u:2u;m.people_all=false;size_t i=0;for(;i<row_values[LForces].size();++i)if(row_values[LForces][i]==static_cast<int>(to))break;
     click(HRow,(LForces<<16)|static_cast<unsigned>(i),now+=10000);if(sedit::base_force(w,5)!=to || m.base_mode!=1){miss("a new owner",sedit::base_force(w,5));tell();}undo_last();}
    // an officer of the open city dragged onto another one's numbers
    click_map(centre[5],now+=10000);
    if(!row_values[LBaseOfficers].empty()) {
        const unsigned n=static_cast<unsigned>(row_values[LBaseOfficers][0]);POINT at{},to{};unsigned b=0;for(const map_draw::ChipRect &r:map_draw::chip_rects)if(r.base<52 && r.base!=5 && hit_test(POINT{r.x+r.w/2,r.y+r.h/2},RECT{0,0,W,H}).id==HChip) {b=r.base;to={r.x+r.w/2,r.y+r.h/2};}
        if(find_hot(HRow,LBaseOfficers<<16,at) && b) {
            mouse(WM_LBUTTONDOWN,at);edit_frame(now);over_map(centre[b]);edit_frame(now);settle(now);shot(dir,L"06_drag");mouse(WM_LBUTTONUP,to);settle(now+=10000);
            if(sedit::field<uint16_t>(sedit::person_num(w,n),sedit::off::PersonLocation)!=b)miss("an officer dropped on a city",sedit::field<uint16_t>(sedit::person_num(w,n),sedit::off::PersonLocation));
            undo_last();
        } else miss("an officer row and a city to drop on",b);
        if(find_hot(HRow,LBaseOfficers<<16,at)) {mouse(WM_LBUTTONDOWN,at);edit_frame(now);mouse(WM_LBUTTONUP,at);settle(now+=10000);if(m.person<0)miss("a press opens the officer");shot(dir,L"07_officer");}
    }
    push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.person>=0)miss("Esc closes the officer");
    {   // 초상화 줄: a press opens him
        const HotRect *f=nullptr;for(const HotRect &r:surfaces[SurfFaces].hots)if(r.id==HFace) {f=&r;break;}
        if(!f)miss("portraits of the open city");else {const unsigned n=f->arg;click(HFace,n,now+=10000);if(m.person!=static_cast<int>(n))miss("a portrait opens the officer",m.person);push(EvKey,VK_ESCAPE);settle(now+=10000);}
    }
    table_checks(dir,now);
    thing_checks(dir,now);city_checks(dir,now);
    click(HAct,ActPeopleAll,now+=10000);shot(dir,L"08_all");
    // 영역: choose, grow by dragging, cut, join, gate warning
    click(HTab,TabArea,now+=10000);over_map(centre[12]+2);settle(now+=1000);shot(dir,L"09_area_start");
    click_map(centre[12],now+=10000);if(m.area!=12)miss("a gate chooses its area",m.area);
    {
        const unsigned was=cells(12);m.radius=1;unsigned from=centre[12];while(sedit::cell_area(w,from)==12)++from;   // the first cell beyond the border
        over_map(from);settle(now+=1000);shot(dir,L"10_area_gate");
        mouse(WM_LBUTTONDOWN,on_screen(from));edit_frame(now);for(unsigned k=1;k<=3;++k) {over_map(from+k);edit_frame(now);}
        shot(dir,L"11_area_growing");mouse(WM_LBUTTONUP,on_screen(from+3));settle(now+=10000);
        if(cells(12)<=was || m.area!=12 || map_down)miss("dragging grows the area",static_cast<long long>(cells(12))-was);
        undo_last();if(cells(12)!=was)miss("one press undoes the stroke",cells(12));
        click(HAct,ActAreaCut,now+=10000);unsigned rim=centre[12];while(sedit::cell_area(w,rim+1)==12)++rim;
        over_map(rim);settle(now+=1000);shot(dir,L"12_area_cut");click_map(rim,now+=10000);if(cells(12)>=was || sedit::cell_area(w,rim)==12 || m.area!=12)miss("떼어내기",cells(12));
        undo_last();click(HAct,ActAreaGrow,now+=10000);
        if(!row_values[LAreaNear].empty()) {
            const unsigned next=static_cast<unsigned>(row_values[LAreaNear][0]);const bool joined=sedit::areas_linked(w,12,next);POINT at{};
            if(!find_hot(HCycle,LAreaNear<<16,at))miss("길 끊기 button");else {click(HCycle,LAreaNear<<16,now+=10000);if(sedit::areas_linked(w,12,next)==joined)miss("길 잇기·끊기",next);undo_last();}
        } else miss("neighbours listed");
    }
    {   // the middle cell dragged: onto a neighbour = the way there, inside the area = the new middle
        const sedit::World wd=game_world();unsigned next=0;for(const Beside &b:beside_areas(wd,12))if(sedit::hex_distance(centre[12],centre[b.area])<26)next=b.area;
        if(next) {
            const bool joined=sedit::areas_linked(wd,12,next);over_map(centre[12]);mouse(WM_LBUTTONDOWN,on_screen(centre[12]));edit_frame(now);if(!m.link_drag)miss("the middle cell in the hand");
            over_map(centre[next]);edit_frame(now);settle(now+=1000);shot(dir,L"26_link_drag");mouse(WM_LBUTTONUP,on_screen(centre[next]));settle(now+=10000);
            if(sedit::areas_linked(wd,12,next)==joined || m.link_drag || m.area!=12) {miss("길 잇기 by dragging",next);tell();}
            undo_last();if(sedit::areas_linked(wd,12,next)!=joined)miss("one undo gives the way back",next);
        } else miss("a neighbour to drag to");
        const unsigned to=centre[12]+1;over_map(centre[12]);mouse(WM_LBUTTONDOWN,on_screen(centre[12]));edit_frame(now);over_map(to);edit_frame(now);mouse(WM_LBUTTONUP,on_screen(to));settle(now+=10000);
        if(area_centre(wd,12)!=to) {miss("중심 옮기기 by dragging",area_centre(wd,12));tell();}else undo_last();
        if(area_centre(wd,12)!=centre[12])miss("one undo gives the middle back",area_centre(wd,12));
    }
    const bool held=edit::dirty!=0;(void)held;
    if(dead_list.size()!=1 || dead_list[0].area!=14) {for(const unsigned g:{11u,12u,13u,14u}) {printf("  gate %u leads to",g);for(unsigned x:sedit::gate_leads_to(w,g))printf(" %u",x);printf("\n");}}
    if(dead_list.size()!=1 || dead_list[0].area!=14)miss("막다른 관문",static_cast<long long>(dead_list.size()));
    if(!dead_list.empty())click(HSave,0,now+=10000);if(!m.issues_on || !surfaces[SurfIssues].rev)miss("저장 asks first");shot(dir,L"13_save_warning");
    click(HIssue,14,now+=10000);if(m.area!=14 || ui_mode()!=ModeArea || m.issues_on)miss("고치러 가기",m.area);look(centre[14],46);over_map(centre[14]);settle(now+=1000);shot(dir,L"14_dead_gate");
    // right button: 영역 넓히기
    look(centre[12],46);click(HTab,TabBase,now+=10000);
    for(const unsigned kind:{static_cast<unsigned>(sedit::TerrainCity),static_cast<unsigned>(sedit::TerrainGate),static_cast<unsigned>(sedit::TerrainPort),static_cast<unsigned>(sedit::TerrainTown),0u}) {   // 0: bare ground
        const unsigned a=kind==sedit::TerrainCity?5u:kind==sedit::TerrainPort?20u:kind==sedit::TerrainTown?19u:12u;look(centre[a],46);
        if(kind && sedit::cell_terrain(w,centre[a])!=kind)miss("a place to press",kind);
        const unsigned at=kind?centre[a]:centre[12]+3*sedit::MapSide+2;over_map(at);mouse(WM_RBUTTONUP,on_screen(at));settle(now+=10000);
        wchar_t name[32];swprintf(name,32,L"15_menu%u",kind);
        if(!m.menu_on || !menu_rev)miss("the map menu",kind);else if(menu_x<0 || menu_y<0 || menu_x+menu_w>W || menu_y+menu_h>H)miss("the menu is on the screen",kind);
        shot(dir,name);click(HAct,ActMenuGrow,now+=10000);if(ui_mode()!=ModeArea || m.area!=sedit::cell_area(w,at) || m.menu_on)miss("영역 넓히기 of the menu",kind);
    }
    look(centre[12],46);push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.area)miss("Esc lets the area go",m.area);
    click(HAct,ActPlacePage,now+=10000);shot(dir,L"16_new_place");push(EvKey,VK_ESCAPE);settle(now+=1000);
    // 지형
    click(HTab,TabTerrain,now+=10000);click(HSwatch,5,now+=10000);m.radius=2;const unsigned spot=centre[12]+5*sedit::MapSide+3;over_map(spot);settle(now+=1000);shot(dir,L"17_ground");
    mouse(WM_LBUTTONDOWN,on_screen(spot));edit_frame(now);mouse(WM_LBUTTONUP,on_screen(spot));settle(now+=10000);if(sedit::cell_terrain(w,spot)!=5)miss("terrain painted",sedit::cell_terrain(w,spot));
    undo_last();click(HAct,ActGroundNatural,now+=10000);shot(dir,L"18_natural");click(HAct,ActGroundHeight,now+=10000);shot(dir,L"19_height");
    // 자료
    over_map(centre[12]);click(HAct,ActMore,now+=10000);if(!surfaces[SurfMoreList].rev)miss("자료 opens");shot(dir,L"20_more");
    for(unsigned k=0;k<DataPages;++k) {
        if(!m.more_on)click(HAct,ActMore,now+=10000);
        click(HMore,k,now+=10000);if(ui_mode()!=ModeData || !m.more_on)miss("자료 ▼ stays open while pages change",k);
        wchar_t name[32];swprintf(name,32,L"21_data%u",k);shot(dir,name);
    }
    click(HAct,ActMore,now+=10000);if(m.more_on)miss("자료 ▼ closes on its own button");
    set_tab(TabTrait);choose_trait_for_check();settle(now+=1000);shot(dir,L"24_holders_land");set_tab(TabTactic);m.tactic=1;over_map(centre[12]);settle(now+=1000);shot(dir,L"25_tactic_reach");
    click(HAct,ActDataClose,now+=10000);if(ui_mode()!=ModeGround)miss("닫기 goes back",ui_mode());
    click(HAct,ActSide,now+=10000);shot(dir,L"22_right");panel_right=false;
    siege_checks(dir,now);check_page_checks(dir,now);preset_checks(dir,now);feedback_checks(dir,now);
    session::blocked=true;++rev;settle(now+=10000);shot(dir,L"23_blocked");session::blocked=false;
    panel::reset();for(const Surface &f:surfaces)if(f.rev)miss("the end takes the pictures away");
    back->Release();back=nullptr;
}
static void press_all() {   // one share of the pages (h.exe <fonts> <png> press <share> <shares>)
    if(FAILED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&dev,nullptr,&ctx))) {miss("WARP device");return;}
    present_side::device=dev;present_side::context=ctx;W=1280;H=720;
    bd=D3D11_TEXTURE2D_DESC();bd.Width=static_cast<UINT>(W);bd.Height=static_cast<UINT>(H);bd.MipLevels=bd.ArraySize=1;bd.Format=DXGI_FORMAT_B8G8R8A8_UNORM;bd.SampleDesc.Count=1;bd.BindFlags=D3D11_BIND_RENDER_TARGET;
    if(FAILED(dev->CreateTexture2D(&bd,nullptr,&back))) {miss("back buffer");return;}
    new_ui=true;base_state();make_map();session::base=1;session::title=L"반동탁 연합 편집 1";base_title=L"반동탁 연합";buffer_w=W;buffer_h=H;set_tab(TabBase);settle(100000);
    presses::run();back->Release();back=nullptr;
}
static void check(const std::wstring &dir) {
    if(FAILED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&dev,nullptr,&ctx))) {miss("WARP device");return;}
    present_side::device=dev;present_side::context=ctx;
    static const int sizes[3][2]={{1920,1080},{2560,1600},{1280,720}};
    for(const auto &z:sizes)run(dir,z[0],z[1]);
    if(map_draw::retry.fails)miss("the border shaders");   // report1220-11 renamed map_draw::failed to retry (BuildRetry); 2026-12-21 te1221 harness follows
    new_ui=false;
}
}
static LONG WINAPI crash_site(EXCEPTION_POINTERS *e) {   // where it stopped, as offsets in the exe
    void *at[24]={};const USHORT n=RtlCaptureStackBackTrace(0,24,at,nullptr);const uint8_t *self=reinterpret_cast<const uint8_t *>(GetModuleHandleW(nullptr));
    printf("CRASH %08lX at %llX\n",e->ExceptionRecord->ExceptionCode,static_cast<unsigned long long>(static_cast<const uint8_t *>(e->ExceptionRecord->ExceptionAddress)-self));
    printf("at press %s id=%u arg=0x%X\n",screen::presses::now_page?screen::presses::now_page->name:"-",screen::presses::last_spot.id,screen::presses::last_spot.arg);
    for(unsigned i=0;i<200;++i) {const uint64_t v=reinterpret_cast<const uint64_t *>(e->ContextRecord->Rsp)[i]-reinterpret_cast<uint64_t>(self);if(v<0x400000)printf("  stack %llX\n",static_cast<unsigned long long>(v));}
    for(USHORT i=0;i<n;++i)printf("  %llX\n",static_cast<unsigned long long>(static_cast<const uint8_t *>(at[i])-self));
    return EXCEPTION_EXECUTE_HANDLER;
}
int wmain(int argc,wchar_t **argv) {
    SetUnhandledExceptionFilter(&crash_site);
    if(argc<3) {printf("usage: harness <fonts dir> <png dir>\n");return 2;}
    harness_fonts=argv[1];if(!harness_fonts.empty() && harness_fonts.back()!=L'\\')harness_fonts+=L'\\';
    panel::new_ui=false;   // the states of the old panel first
    const bool only_new=argc>3;
    setvbuf(stdout,nullptr,_IONBF,0);
    crc_init();build_world();check_palette_order();check_geo_replay();
    // baseid-125: the pages used to see hooks that were always there. As in the game: 개성·진형 go in at the start, 규모별 상한 when its page is drawn.
    if(caps::raised() || posts::hooked() || limits::hooked()) {printf("MISS hooks stand before anyone asked for them\n");++total_misses;}
    caps::install();posts::install();
    if(!caps::raised() || !posts::hooked() || limits::hooked()) {printf("MISS hooks after the start\n");++total_misses;}
    const std::wstring dir=argv[2];CreateDirectoryW(dir.c_str(),nullptr);
    if(argc>5 && !wcscmp(argv[3],L"press")) {screen::presses::shard=static_cast<unsigned>(_wtoi(argv[4]));screen::presses::shards=static_cast<unsigned>(_wtoi(argv[5]));if(argc>6)for(const wchar_t *c=argv[6];*c;++c)screen::presses::only+=static_cast<char>(*c);screen::press_all();return total_misses?1:0;}
    static const int sizes[3][2]={{2560,1600},{1920,1080},{1280,720}};
    unsigned index=0;
    if(!only_new)for(const State &st:states) {
        for(const auto &z:sizes)render(st,z[0],z[1],dir,index);
        ++index;
    }
    check_number_entry(dir);
    const unsigned before_change=total_misses;check_base_change(dir);const unsigned change_misses=total_misses-before_change;
    for(const auto &z:sizes)sweep_names(z[0],z[1]);
    screen::check(dir);
    const unsigned screen_misses=screen::misses;
    // glyph coverage: every character drawn must exist in both weights of the realized face
    wchar_t face[LF_FACESIZE]{};SelectObject(panel::gfx::dc,panel::gfx::faces[panel::gfx::FBody]);GetTextFaceW(panel::gfx::dc,LF_FACESIZE,face);
    unsigned missing=0;
    for(unsigned k:{static_cast<unsigned>(panel::gfx::FBody),static_cast<unsigned>(panel::gfx::FNum)}) {
        SelectObject(panel::gfx::dc,panel::gfx::faces[k]);
        const std::wstring &cs=panel::gfx::seen_chars;std::vector<WORD> idx(cs.size());
        GetGlyphIndicesW(panel::gfx::dc,cs.c_str(),static_cast<int>(cs.size()),idx.data(),GGI_MARK_NONEXISTING_GLYPHS);
        for(size_t i=0;i<cs.size();++i)if(idx[i]==0xFFFF && cs[i]!=L'\n') {printf("GLYPH missing U+%04X face%u\n",static_cast<unsigned>(cs[i]),k);++missing;}
    }
    char fa[64]={};WideCharToMultiByte(CP_UTF8,0,face,-1,fa,63,nullptr,nullptr);
    printf("{\"face\":\"%s\",\"states\":%u,\"misses\":%u,\"missing_glyphs\":%u,\"chars\":%zu}\n",fa,index,total_misses,missing,panel::gfx::seen_chars.size());
    return wcscmp(face,L"Noto Sans KR")==0 && !missing && !change_misses && !screen_misses?0:1;
}
