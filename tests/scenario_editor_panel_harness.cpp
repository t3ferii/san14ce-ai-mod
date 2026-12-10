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
    std::vector<std::unique_ptr<uint8_t[]>> objects;
    uint8_t *make(unsigned table,unsigned id,size_t size=0x200) {
        objects.emplace_back(new uint8_t[size]());uint8_t *o=objects.back().get();
        *reinterpret_cast<uint8_t **>(root.data()+table+static_cast<size_t>(id)*8)=o;return o;
    }
};
static Fake fake;
static sedit::World harness_world() {return sedit::World{fake.root.data(),nullptr};}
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
    // v7 지역이점: the 17 original names and effects (fixdata table 35); 주 s holds advantage 1 + (s - 1) % 17, city b sits in 주 1 + b % 22
    static const wchar_t *const geos[]={L"",L"교오",L"교선",L"위신",L"중평",L"공장",L"용간",L"충지",L"지연",L"대진",L"안식",L"교강",L"교월",L"천축",L"학궁",L"수사",L"귀상",L"교만"};
    static const uint8_t gk[18][4]={{0,0,0,0},{1,0,46,0},{1,0,47,0},{13,12,0,30},{9,0,5,0},{3,4,20,20},{11,0,50,0},{8,0,150,0},{5,0,5,0},{2,0,4,0},
        {2,0,3,0},{1,0,48,0},{1,0,49,0},{2,0,1,0},{6,7,20,5},{10,0,20,0},{2,0,2,0},{1,0,50,0}};
    for(unsigned id=1;id<=MaxGeo;++id) {
        uint8_t *o=f.make(GeoTable,id,0xB8);put_name(o,GeoName,geos[id],GeoNameChars);
        o[GeoNeed]=static_cast<uint8_t>(1+id%4);o[GeoKind]=gk[id][0];o[GeoKind+1]=gk[id][1];o[GeoValue]=gk[id][2];o[GeoValue+1]=gk[id][3];
        put_name(o,GeoDesc,names::geo_description(gk[id][0],gk[id][2],gk[id][1],gk[id][3],GeoDescChars).c_str(),GeoDescChars);
    }
    for(unsigned st=1;st<=MaxState;++st) {uint8_t *o=f.make(StateTable,st,0x40);o[StateGeo]=static_cast<uint8_t>(1+(st-1)%MaxGeo);}
    for(unsigned b=1;b<FirstGate;++b)if(uint8_t *c=base_at(w,b))c[CityState]=static_cast<uint8_t>(1+b%MaxState);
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
    {"base_caps_edited",[]{panel::m.tab=panel::TabBase;panel::m.base_mode=2;limits::reset();
        limits::value[1][sedit::CapGold]=9999999;limits::has[1][sedit::CapGold]=1;limits::value[4][sedit::CapTroops]=999999;limits::has[4][sedit::CapTroops]=1;
        limits::value[5][sedit::CapDurability]=100;limits::has[5][sedit::CapDurability]=1;limits::value[6][sedit::CapTroops]=999999;limits::has[6][sedit::CapTroops]=1;}},
};
static unsigned total_misses;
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
        if(!panel::num_meta.count(c.arg)) {printf("MISS number_entry no box %s 0x%X\n",c.state,c.arg);++total_misses;continue;}
        panel::m.num_arg=c.arg;panel::m.text_field=panel::TfNum;panel::m.text=c.typed;panel::m.caret=panel::m.text.size();
        panel::end_text(true);
        const sedit::World w=harness_world();
        const long long got=c.arg==0x420?static_cast<long long>(sedit::read_area_field(w,panel::m.base_area,sedit::AreaFieldPopulation)):
            c.arg>=0xA00?static_cast<long long>(limits::read(1,0)):
            static_cast<long long>(sedit::read_person_field(sedit::person_num(w,static_cast<unsigned>(panel::m.person)),*sedit::person_field(c.arg)));
        if(got!=c.expect) {printf("MISS number_entry %s got %lld expect %lld\n",c.state,got,c.expect);++total_misses;}
    }
    limits::reset();
}
int wmain(int argc,wchar_t **argv) {
    if(argc<3) {printf("usage: harness <fonts dir> <png dir>\n");return 2;}
    harness_fonts=argv[1];if(!harness_fonts.empty() && harness_fonts.back()!=L'\\')harness_fonts+=L'\\';
    crc_init();build_world();check_geo_replay();
    const std::wstring dir=argv[2];CreateDirectoryW(dir.c_str(),nullptr);
    static const int sizes[3][2]={{2560,1600},{1920,1080},{1280,720}};
    unsigned index=0;
    for(const State &st:states) {
        for(const auto &z:sizes)render(st,z[0],z[1],dir,index);
        ++index;
    }
    check_number_entry(dir);
    for(const auto &z:sizes)sweep_names(z[0],z[1]);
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
    return wcscmp(face,L"Noto Sans KR")==0 && !missing?0:1;
}
