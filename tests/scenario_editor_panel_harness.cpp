// Panel raster check of SAN14_ScenarioEditor.dll (user 2026-12-03 「너가 시각적으로 잘 맞게 컨펌해봐」, 「해상도 문제는 아니고 UI자체
// 문제야」): the real panel code (scenario_editor_ui.inl, GDI, bundled Noto Sans KR) draws every panel state on a fake world with long
// names; each picture is written as PNG and every text-fit miss (gfx::miss: width, height, button padding, paragraph) is listed.
// A mock check without the game, not an in-game check. Usage: scenario_editor_panel_harness.exe <fonts dir> <png dir>
#define SEDIT_HARNESS
#include "scenario_editor_file_faults.inl"   // edui1227-35: a disk that says no
// edui1228-31: Windows draws letters one process at a time, so a page with its letters keeps every other part waiting. With SEDIT_NO_INK the letters of a page are
// measured (every fit is judged by that) and one dot made of the words, their colour and their face stands where they would, so a page with other words is another picture.
// Only the page itself: a writing or a badge that is read back is drawn. A check that looks at the drawn letters says Ink.
static bool page_dc(HDC);static void ink_dot(HDC,const wchar_t *,int,const RECT &,UINT);static int ink_again(HDC,const wchar_t *,int,RECT *,UINT);static int size_again(HDC,const wchar_t *,int,RECT *,UINT);
static bool no_ink=[]{wchar_t v[4];return GetEnvironmentVariableW(L"SEDIT_NO_INK",v,4)==1 && v[0]==L'1';}();
struct Ink {const bool was=no_ink;Ink() {no_ink=false;}~Ink() {no_ink=was;}};
static int page_text(HDC d,const wchar_t *t,int n,RECT *r,UINT how) {if(!page_dc(d))return (DrawTextW)(d,t,n,r,how);if(how&DT_CALCRECT)return size_again(d,t,n,r,how);if(!no_ink)return ink_again(d,t,n,r,how);ink_dot(d,t,n,*r,how);return 1;}
#define DrawTextW(d,t,n,r,how) page_text(d,t,n,r,how)
// edui1228-33: the numbers in use (scenario_editor_share.inl), held against the way before: one count in 16, SEDIT_SIZE_CHECK=1 every one, and every one of check_counts
static size_t count_asked,count_looked,count_wrong;static bool count_all;
template<class Before> static void count_checked(unsigned n,Before before) {
    static const bool check=GetEnvironmentVariableW(L"SEDIT_SIZE_CHECK",nullptr,0)!=0;if(!check && !count_all && count_asked++%16)return;
    if(check || count_all)++count_asked;
    ++count_looked;const unsigned was=before();if(was!=n && ++count_wrong<=5)printf("MISS the numbers in use: %u, number by number %u\n",n,was);
}
#include "../src/scenario_editor_dll.cpp"
#include <psapi.h>   // K32GetProcessMemoryInfo of kernel32: no library of its own
#include <array>
#include <filesystem>
#include <fstream>
#include <map>
#include <sstream>
#include <unordered_map>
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
static bool trait_alive(uint8_t *o) {   // te1223: 235C10, a new trait without a first effect is dead
    static std::vector<uint8_t *> made;   // read again until the world is built (it asks while it is being made)
    if(made.empty() || !made.front()) {made.clear();for(unsigned t=256;t<=sedit::MaxTrait;++t)made.push_back(sedit::field<uint8_t *>(fake.root.data(),sedit::off::TraitTable+t*8));std::sort(made.begin(),made.end());}
    if(std::binary_search(made.begin(),made.end(),o) && !sedit::field<uint8_t>(o,sedit::off::TraitEffect))return false;
    static std::vector<uint8_t *> goods;   // map1224-84: 235AD0, only a held treasure is alive
    if(goods.empty() || !goods.back()) {goods.clear();for(unsigned t=1;t<=sedit::MaxTreasure;++t)if(uint8_t *x=sedit::field<uint8_t *>(fake.root.data(),sedit::off::TreasureTable+t*8))goods.push_back(x);std::sort(goods.begin(),goods.end());if(goods.empty())goods.push_back(nullptr);}
    if(std::binary_search(goods.begin(),goods.end(),o) && sedit::field<uint8_t>(o,sedit::off::TreasureState)!=1)return false;
    return !harness_alive || harness_alive(o);
}
static sedit::World harness_world() {return sedit::World{fake.root.data(),&trait_alive};}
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
        uint8_t *p=f.make(off::PersonTable,id,0x200);field<uint16_t>(p,off::PersonNumber)=static_cast<uint16_t>(id<NewPersonSlot?id:0);
        if(id) {
            if(id<NewPersonSlot)*reinterpret_cast<uint8_t **>(f.root.data()+off::PersonNumbers+static_cast<size_t>(id)*8)=p;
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
        field<uint16_t>(o,off::BaseDurabilityCap)=9500;
        if(uint8_t *bd=building_at(w,b)) {field<uint8_t>(bd,off::BuildingOwner)=static_cast<uint8_t>(base_force(w,b));field<uint16_t>(bd,off::BuildingDurability)=9000;}
    }
    static const wchar_t *const traits[]={L"통찰",L"조정",L"백마장사",L"신산귀모",L"장강의패자",L"용장",L"철벽",L"명경지수",L"귀모",L"화신"};
    for(unsigned t=1;t<=MaxTrait;++t) {
        uint8_t *o=f.make(off::TraitTable,t,0x100);
        if(t>120)continue;   // 256..355 are blank in a new game (te1223: they were not here, which hid 235C10)
        put_name(o,off::TraitName,traits[t%10],off::TraitNameChars);
        o[off::TraitFlags]=0x10;   // on, as the game has them
        o[off::TraitCond]=static_cast<uint8_t>(t%4==0?20:t%3);field<int32_t>(o,off::TraitCond+4)=t%4==0?3000:3;
        o[off::TraitEffect]=static_cast<uint8_t>(4+t%17);field<int16_t>(o,off::TraitEffect+2)=static_cast<int16_t>(t%5==0?-2:2+t%3);
        o[off::TraitEffect+4]=static_cast<uint8_t>(t%2?0:62);field<int16_t>(o,off::TraitEffect+6)=20;
    }
    static const wchar_t *const tactics[]={L"돌격",L"일기당천",L"낙석계",L"화시",L"난사",L"고무",L"요격",L"함선돌진"};
    uint8_t *const tactic_row=f.make(off::TacticTable,0,(MaxTactic+1)*0x90);   // one block, as in the game: tactic_art::id_of tells the number from the place
    for(unsigned t=1;t<=MaxTactic;++t) {
        uint8_t *o=*reinterpret_cast<uint8_t **>(f.root.data()+off::TacticTable+static_cast<size_t>(t)*8)=tactic_row+t*0x90;if(spare_tactic(t) || t>120)continue;put_name(o,0x10,tactics[t%8],12);
        o[off::TacticKind]=static_cast<uint8_t>(1+t%18);o[off::TacticKind+1]=static_cast<uint8_t>(t%3?0:5);o[off::TacticRange]=2;o[off::TacticPower1]=120;o[off::TacticPower2]=4;o[off::TacticPower2+1]=2;o[off::TacticPower1+1]=40;
        field<uint32_t>(o,off::TacticMask)=0x3FFFFEu;o[off::TacticFamily]=static_cast<uint8_t>(1+t%8);field<uint16_t>(o,0x42)=static_cast<uint16_t>(40+t);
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
        if(k==3)o[ShipRowRanged]=1;   // 안행: two cells
        if(land_place(k)) {put_ship_text(o,TextShipName,names::formation(k));put_ship_text(o,TextShipShort,std::wstring(names::formation(k)).substr(0,2));put_ship_text(o,TextShipDesc,L"원작 진형의 설명");}   // edui1228-13
        if(k>=11 && k<=13) {o[ShipRowWater]=2;o[ShipRowRanged]=k!=12;put_ship_text(o,TextShipName,ship_word(k));put_ship_text(o,TextShipShort,ship_word(k));put_ship_text(o,TextShipDesc,L"강에서 싸우는 배. 원거리공격 가능");}   // ships1226
    }
    static const wchar_t *const policies[]={L"둔전제",L"상업진흥",L"청주병",L"군사교련",L"이민족회유",L"병량수송"};
    for(unsigned id=1;id<=MaxPolicy;++id) {   // map1224-22: a hundred with effects, the rest empty as in the game
        uint8_t *o=f.make(off::PolicyTable,id,0xB0);put_name(o,0x10,id<=100?policies[id%6]:L"정책",6);if(id>100)continue;
        o[PolicyEffectAt]=static_cast<uint8_t>(1+id%12);o[PolicyEffectAt+1]=static_cast<uint8_t>(id%3?0:22);o[PolicyRowAt]=static_cast<uint8_t>(id%5);o[PolicyCostAt]=static_cast<uint8_t>(1+id%6);
        put_name(o,PolicyDesc,L"부대 공격 상승",46);
    }
    static const wchar_t *const effects[]={L"부대공격",L"부대방어",L"공성위력",L"훈련효과",L"금수입",L"군량수입",L"치안상승",L"충성상승"};
    for(unsigned e=1;e<=MaxPolicyEffect;++e) {uint8_t *o=f.make(PolicyEffectTable,e,0x100);put_name(o,PolicyEffectName,effects[e%8],10);for(unsigned k=0;k<PolicyLevels;++k)field<uint16_t>(o,PolicyEffectLevels+k*2)=static_cast<uint16_t>(e+k*2);}
    static const wchar_t *const kingdoms[]={L"",L"위",L"오",L"촉",L"진",L"중",L"황건",L"한"};
    for(unsigned k=1;k<=MaxKingdom;++k)put_name(f.make(KingdomTable,k,0x90),KingdomName,k<8?kingdoms[k]:k==KingdomEmpire?L"제국":k==KingdomAlliance?L"동맹":k<FirstOwnKingdom?L"연":L"국호",4);
    for(unsigned k=1;k<=6;++k)for(unsigned r=0;r<CouncilRowCount;++r) {uint8_t *o=entry(w,PrincipleTable,k);if(!o)o=f.make(PrincipleTable,k,0x100);o[PrincipleSeats+r]=static_cast<uint8_t>(2+(k+r)%3);}
    static const wchar_t *const books[]={L"돌격의 서",L"화시의 서",L"낙석의 서",L"고무의 서"};for(unsigned k=1;k<31;++k)put_name(f.make(0x79118,k,0x60),0x10,books[k%4],12);
    static const wchar_t *const plans[]={L"지세활용",L"안민포고",L"조선술",L"공격계전법강화"};for(unsigned k=1;k<80;++k)put_name(f.make(0x85F20,k,0x80),0x10,plans[k%4],12);
    for(unsigned n=1;n<=400;++n)if(uint8_t *p=person_num(w,n)) {p[0x14C]=static_cast<uint8_t>(1+n%6);p[0x14D]=static_cast<uint8_t>(n%4?1+n%100:0);field<uint16_t>(p,0x182)=static_cast<uint16_t>(1+n%7);}
    field<uint8_t>(force_at(w,3),off::ForceKingdom)=7;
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
// The script deletes the pictures after a plain check, so it asks for none (SEDIT_NO_PICTURES, hookret1225-9): 1.2 GB a run, and every page is
// drawn and checked all the same. Its -KeepPictures and a run by hand write them.
static const bool no_pictures=[]{wchar_t v[4];return GetEnvironmentVariableW(L"SEDIT_NO_PICTURES",v,4)==1 && v[0]==L'1';}();
static bool write_png(const std::wstring &path,const uint32_t *px,int w,int h) {
    if(no_pictures)return true;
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
static void base_state() {panel::reset();panel::view::loaded=true;panel::view::nums[0]=panel::view::NumsHave;panel::view::nums[1]=panel::view::NumsOff;people::traits_on=people::officers_on=people::texts_on=true;sedit::live_stat_cap()=sedit::StatCapWide;panel::panel_right=false;panel::m.tab=panel::TabTerrain;session::message.clear();session::blocked=false;session::file=L"조조 독주 시험.txt";session::title=L"반동탁연합 편집 1";}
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
static unsigned total_misses;
static const State states[]={
    {"terrain_cells",[]{panel::m.tool=panel::ToolTerrain;panel::m.terrain=9;}},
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
    {"person_stats_off",[]{panel::m.tab=panel::TabPerson;panel::m.person=27;panel::m.page=0;sedit::live_stat_cap()=sedit::StatCapBase;}},   // v8, edui1227-33: 능력치 상한 200 is off
    {"force",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;}},
    {"force_absorb",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=1;}},
    {"force_home",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_open=true;}},
    {"force_leaders",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=panel::FmLeaders;}},{"force_ruler_pick",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=panel::FmLeaders;panel::m.force_pick=2;}},
    {"force_kingdom",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=panel::FmKingdom;}},{"force_kingdoms",[]{panel::m.tab=panel::TabForce;panel::m.force_mode=panel::FmKingdoms;}},
    {"force_supply",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=panel::FmSupply;}},{"force_council",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=panel::FmCouncil;}},
    {"force_council_pick",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=panel::FmCouncil;panel::m.force_pick=sedit::ForceFieldSeat;}},
    {"force_plans",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=panel::FmStudy;}},{"force_books",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=panel::FmStudy;panel::m.study_books=true;panel::m.book=2;}},
    {"ways",[]{panel::m.tab=panel::TabPolicy;panel::m.policy_list=false;panel::m.way=5;}},{"policies",[]{panel::m.tab=panel::TabPolicy;panel::m.policy_list=true;}},{"policy",[]{panel::m.tab=panel::TabPolicy;panel::m.policy_list=true;panel::m.policy=6;}},
    {"policy_effect",[]{panel::m.tab=panel::TabPolicy;panel::m.policy_list=true;panel::m.policy=6;panel::m.policy_fx=7;}},{"policy_effect_pick",[]{panel::m.tab=panel::TabPolicy;panel::m.policy_list=true;panel::m.policy=6;panel::m.force_pick=1;}},
    {"policy_give",[]{panel::m.tab=panel::TabPolicy;panel::m.policy_list=true;panel::m.policy=6;panel::m.force_pick=panel::PickGive;}},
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
    {"trait_two_wrong",[]{panel::m.tab=panel::TabTrait;panel::m.trait=300;set_trait(300,14,0,15,0,5,3,46,20);}},   // te1223-18: 조합 불가 twice
    {"trait_range_long",[]{panel::m.tab=panel::TabTrait;panel::m.trait=300;set_trait(300,22,3,23,0,98,-30,26,30);}},
    {"trait_effect_pick",[]{panel::m.tab=panel::TabTrait;panel::m.trait=300;set_trait(300,25,0,1,0,5,3,0,0);panel::m.trait_pick_field=5;}},
    {"trait_receiver_pick",[]{panel::m.tab=panel::TabTrait;panel::m.trait=300;set_trait(300,9,3,1,0,5,3,0,0);panel::m.trait_pick_field=2;}},
    {"trait_cond_pick",[]{panel::m.tab=panel::TabTrait;panel::m.trait=4;panel::m.trait_pick_field=0;}},
    {"trait_person_pick",[]{panel::m.tab=panel::TabTrait;panel::m.trait=258;set_trait(258,27,27,0,0,5,6,0,0);panel::m.trait_pick_field=1;}},
    // te1223: 「자세히」, the pages of what a player makes himself
    {"trait_detail_full",[]{panel::m.tab=panel::TabTrait;panel::m.trait=4;panel::m.full_page=true;}},
    {"trait_long_full",[]{panel::m.tab=panel::TabTrait;panel::m.trait=6;set_trait(6,20,99999999,30,0,83,1,31,32767);panel::m.full_page=true;}},
    {"trait_new_full",[]{panel::m.tab=panel::TabTrait;panel::m.trait=300;set_trait(300,9,3,20,3000,5,3,46,20);panel::m.full_page=true;}},
    {"trait_easy_full_rows",[]{panel::m.tab=panel::TabTrait;panel::m.trait=300;set_trait(300,9,3,20,3000,5,3,46,20);}},   // the most rows 쉽게 can have
    {"trait_easy_empty",[]{panel::m.tab=panel::TabTrait;panel::m.trait=301;set_trait(301,1,0,1,0,0,0,0,0);}},
    {"trait_easy_words",[]{panel::m.tab=panel::TabTrait;panel::m.trait=300;set_trait(300,25,0,1,0,5,3,0,0);
        const std::wstring s=L"퇴각하는 길에서 더 무서운 장수. 뒤를 쫓는 적은 반드시 후회한다. ";put_name(sedit::trait_at(game_world(),300),sedit::off::TraitDesc,s.c_str(),50);
        edit::current.put(sedit::Op{sedit::OpKind::Text,300,sedit::TextTraitDesc,sedit::intern_text(s)});}},
    {"trait_copy_new",[]{panel::m.tab=panel::TabTrait;panel::m.copy_pick=panel::CopyNewTrait;}},
    {"trait_copy_onto",[]{panel::m.tab=panel::TabTrait;panel::m.trait=300;panel::m.copy_pick=panel::CopyOntoTrait;}},
    {"tactic_detail_full",[]{panel::m.tab=panel::TabTactic;panel::m.tactic=7;panel::m.full_page=true;}},
    {"tactic_easy_two",[]{panel::m.tab=panel::TabTactic;panel::m.tactic=9;uint8_t *t=sedit::tactic_at(game_world(),9);t[sedit::off::TacticKind]=5;t[sedit::off::TacticKind+1]=6;}},   // the most rows
    {"tactic_words",[]{panel::m.tab=panel::TabTactic;panel::m.tactic=7;std::wstring s;while(s.size()<150)s+=L"적진 한가운데로 말을 몰아 적장을 흔든다. ";s.resize(150);
        edit::current.put(sedit::Op{sedit::OpKind::Text,7,sedit::TextTacticDesc,sedit::intern_text(s)});}},
    {"tactic_look",[]{panel::m.tab=panel::TabTactic;panel::m.tactic=7;panel::m.look_pick=true;}},
    {"tactic_look_own",[]{panel::m.tab=panel::TabTactic;panel::m.tactic=31;panel::m.look_pick=true;}},
    {"tactic_look_list",[]{panel::m.tab=panel::TabTactic;panel::m.tactic=31;panel::m.look_pick=true;panel::m.look_part=panel::LookCutTactic;}},
    {"tactic_look_file",[]{panel::m.tab=panel::TabTactic;panel::m.tactic=31;panel::m.look_pick=true;panel::m.look_part=panel::LookCutFile;}},
    {"tactic_look_shared",[]{panel::m.tab=panel::TabTactic;panel::m.tactic=31;panel::m.look_pick=true;panel::m.look_part=panel::LookCutShared;}},
    {"tactic_look_words",[]{panel::m.tab=panel::TabTactic;panel::m.tactic=31;panel::m.look_pick=true;panel::m.look_part=panel::LookLetterShared;}},
    {"person_face_shared",[]{panel::m.tab=panel::TabPerson;panel::m.person=27;panel::m.page=5;panel::m.face_pick=true;panel::m.face_kind=5;}},
    {"tactic_look_face",[]{panel::m.tab=panel::TabTactic;panel::m.tactic=31;panel::m.look_pick=true;panel::m.look_part=panel::LookCutFace;}},
    {"tactic_copy",[]{panel::m.tab=panel::TabTactic;panel::m.copy_pick=panel::CopyNewTactic;}},
    {"person_identity",[]{panel::m.tab=panel::TabPerson;panel::m.person=27;panel::m.page=5;}},
    {"person_voice",[]{panel::m.tab=panel::TabPerson;panel::m.person=27;panel::m.page=5;panel::m.id_page=1;uint8_t *p=sedit::person_num(harness_world(),27);p[0x14E]=5;p[0x14F]=30;
        std::wstring s;while(s.size()<300)s+=L"자는 공명. 낭야 사람으로 유비를 도와 촉한을 세웠다. ";s.resize(300);edit::current.put(sedit::Op{sedit::OpKind::Text,27,sedit::TextBio,sedit::intern_text(s)});}},
    {"person_voice_typing",[]{panel::m.tab=panel::TabPerson;panel::m.person=28;panel::m.page=5;panel::m.id_page=1;panel::m.text_field=panel::TfText;panel::m.text_list=sedit::TextBio;panel::m.text_about=panel::about_of(panel::AbPerson,28);
        panel::m.text=L"자는 자룡. 상산 진정 사람이다. 공손찬을 섬기다 유비를 따랐다.";panel::m.caret=9;}},
    {"person_faces",[]{panel::m.tab=panel::TabPerson;panel::m.person=27;panel::m.page=5;panel::m.face_pick=true;uint8_t *p=sedit::person_num(harness_world(),27);sedit::field<uint16_t>(p,0xA6)=40;
        panel::faces_read::start();for(unsigned f=1;f<=90;++f)panel::faces_read::get(f);panel::faces_read::collect();}},
    {"person_copy",[]{panel::m.tab=panel::TabPerson;panel::m.copy_pick=panel::CopyNewPerson;}},
    {"tactics",[]{panel::m.tab=panel::TabTactic;}},
    {"tactic_detail",[]{panel::m.tab=panel::TabTactic;panel::m.tactic=7;}},
    {"tactic_kind_pick",[]{panel::m.tab=panel::TabTactic;panel::m.tactic=7;panel::m.tactic_pick_field=0;}},
    {"treasures",[]{panel::m.tab=panel::TabTreasure;}},
    {"treasure_detail",[]{panel::m.tab=panel::TabTreasure;panel::m.treasure=4;}},
    {"treasure_trait_pick",[]{panel::m.tab=panel::TabTreasure;panel::m.treasure=4;panel::m.treasure_trait=true;}},   // ui1210-36 명품 개성
    {"formation",[]{panel::m.tab=panel::TabFormation;panel::m.formation=5;}},
    // ships1226: before the first ship edit, a new ship changed, the steps of a force, a list of ships, the ship of a 개성
    {"ships",[]{panel::m.tab=panel::TabFormation;panel::m.formation=13;}},
    {"ships_no_mod",[]{ships::harness_reach=0;panel::m.tab=panel::TabFormation;panel::m.formation=15;}},   // ships1226-16: why three cells are two now
    {"ships_reach_two",[]{ships::harness_reach=1;panel::m.tab=panel::TabFormation;panel::m.formation=15;}},
    {"ship_far",[]{ships::harness_reach=2;const bool first=!sedit::form_rules().on;const unsigned asked=ships::harness_reach_asked;fixdefs::start_forms(game_world());
        if(first && ships::harness_reach_asked==asked) {printf("MISS the reach of the ships goes to Convenience with the first ship edit, before any page\n");++total_misses;}
        panel::m.tab=panel::TabFormation;panel::m.formation=15;}},
    {"ship_new",[]{fixdefs::start_forms(game_world());sedit::form_rules().no_rapid[16]=1;panel::m.tab=panel::TabFormation;panel::m.formation=16;}},
    {"force_ships",[]{sedit::form_rules().stage[3][2]=15;sedit::form_rules().trait[4]=16;panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=panel::FmShips;}},
    {"force_ship_pick",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=panel::FmShips;panel::m.force_pick=3;}},
    // ships1226-24: the formations of the land: twelve of the player's own (the longest names), what a force and a 개성 have in their places
    {"forms_full",[]{sedit::FormRules &r=sedit::form_rules();r.on=1;for(unsigned n=sedit::FirstOwnForm;n<=sedit::LastForm;++n) {r.defs[n].base=static_cast<uint8_t>(1+n%10);sedit::put_form_text(r.defs[n],sedit::TextShipName,L"여섯글자이름");sedit::put_form_text(r.defs[n],sedit::TextShipDesc,L"마흔 글자까지 쓸 수 있는 설명이 두 줄로 들어가는지 보려고 길게 적은 글이다 끝");for(auto &v:r.defs[n].value)v=99;}
        panel::m.tab=panel::TabFormation;panel::m.formation=26;}},
    {"form_shape_first",[]{sedit::form_rules().defs[26].shape=0;panel::m.tab=panel::TabFormation;panel::m.formation=panel::m.form_shape=26;panel::scroll[panel::LShapeGrid]=0;}},   // troops1227: the 29 models, the top and the end
    {"form_shape_last",[]{for(unsigned n=sedit::FirstOwnForm;n<=sedit::LastForm;++n)sedit::form_rules().defs[n].shape=static_cast<uint8_t>(1+n%sedit::TroopShapes);sedit::form_rules().defs[26].shape=29;panel::m.tab=panel::TabFormation;panel::m.formation=panel::m.form_shape=26;panel::scroll[panel::LShapeGrid]=99;}},
    {"form_shape_shown",[]{panel::m.tab=panel::TabFormation;panel::m.form_shape=0;panel::m.formation=120;}},
    {"forms_far",[]{sedit::form_rules().defs[26].reach=2;ships::harness_reach=0;panel::m.tab=panel::TabFormation;panel::m.formation=26;}},
    {"forms_all",[]{ships::harness_reach=2;panel::m.tab=panel::TabFormation;panel::m.formation=3;}},
    // traits1227-2: 진형 상성, the longest names of the player's twelve; another mod in the place of the damage
    {"form_match",[]{sedit::FormRules &r=sedit::form_rules();sedit::put_match(r,26,1,0,130);sedit::put_match(r,26,1,1,999);sedit::put_match(r,26,1,2,999);sedit::put_match(r,26,3,2,30);panel::m.tab=panel::TabFormation;panel::m.formation=26;panel::m.match_open=true;panel::m.match_with=1;}},
    {"form_match_takes",[]{ships::harness_matchup=false;panel::m.tab=panel::TabFormation;panel::m.formation=1;panel::m.match_open=panel::m.match_takes=true;panel::m.match_with=26;}},
    {"ship_match",[]{ships::harness_matchup=true;panel::m.match_open=true;panel::m.match_takes=false;panel::m.tab=panel::TabFormation;panel::m.formation=16;}},
    {"form_face",[]{sedit::FormRules &r=sedit::form_rules();r.defs[26].base=3;r.face[26][sedit::FrontRear]=400;r.face[26][sedit::FrontCell+18]=4;r.face[26][sedit::FrontCell+3]=6;panel::m.tab=panel::TabFormation;panel::m.formation=26;panel::m.match_open=panel::m.match_face=true;}},   // facing1228
    {"form_face_far",[]{sedit::FormRules &r=sedit::form_rules();for(volatile auto &x:r.face[26])x=0;r.defs[26].base=1;r.defs[26].reach=2;panel::m.tab=panel::TabFormation;panel::m.formation=26;panel::m.match_open=panel::m.match_face=true;}},   // a longer reach and no cell said: as the original, three rings
    {"form_face_table",[]{facing::harness_works=true;for(unsigned part=0;part<sedit::FrontParts;++part)sedit::form_rules().face[2][part]=0;facing::recommend(2,1,[](unsigned part,unsigned v){sedit::form_rules().face[2][part]=static_cast<uint16_t>(v);});panel::m.tab=panel::TabFormation;panel::m.formation=2;panel::m.match_open=panel::m.match_face=true;panel::m.face_tool=2;panel::m.face_mirror=false;}},
    {"form_face_none",[]{facing::harness_works=false;panel::m.tab=panel::TabFormation;panel::m.formation=13;panel::m.match_open=panel::m.match_face=true;}},
    {"force_forms",[]{facing::harness_works=true;panel::m.match_face=false;panel::m.face_mirror=true;panel::m.face_tool=0;panel::m.match_open=false;sedit::FormRules &r=sedit::form_rules();r.land[3][1]=26;r.land[3][14]=4;r.trait_land[4][1]=27;r.trait_land[4][3]=5;sedit::list_worn(r);panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=panel::FmForms;}},
    {"force_form_pick",[]{panel::m.tab=panel::TabForce;panel::m.force_a=3;panel::m.force_mode=panel::FmForms;panel::m.force_pick=1;}},
    {"trait_forms",[]{panel::m.tab=panel::TabTrait;panel::m.trait=4;panel::m.trait_pick_field=panel::TraitFormPick;}},
    {"trait_form_pick",[]{panel::m.tab=panel::TabTrait;panel::m.trait=4;panel::m.trait_pick_field=panel::TraitFormFor+1;}},
    {"trait_ship_pick",[]{panel::m.tab=panel::TabTrait;panel::m.trait=5;panel::m.trait_pick_field=panel::TraitShipPick;}},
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
    {"base_detail_sum",[]{panel::m.tab=panel::TabBase;panel::m.base_mode=1;panel::m.base_detail=5;panel::m.yield_all=1;}},   // map1224-5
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
// hookret1225-9: the kept sizes (gfx::kept_size) are what Windows says now, before and after the window size changes the faces.
static void check_kept_sizes() {
    using namespace panel;
    static const wchar_t *const texts[]={L"가",L"성·관문을 누르면 무장이 열립니다. 이름 옆 숫자는 능력치입니다.",L"둘레 3칸 안에서 아군이 적 부대를 격파하면 사기가 오릅니다.\n값만큼 오릅니다.",L"ABC 123"};
    unsigned wrong=0,asked=0;
    for(const double s:{1.0,1.333,0.667,1.0}) {
        gfx::s=s;if(!gfx::ensure(200,100)) {++wrong;break;}
        gfx::make_faces();
        for(int turn=0;turn<2;++turn)for(const wchar_t *c:texts)for(unsigned f=0;f<gfx::FaceCount;++f) {
            const std::wstring t=c;const int n=static_cast<int>(t.size());
            SelectObject(gfx::dc,gfx::faces[f]);SIZE line{};GetTextExtentPoint32W(gfx::dc,c,n,&line);
            ++asked;if(gfx::text_width(t,f)!=line.cx)++wrong;
            for(const int w:{60,240,700})for(const int h:{0,18}) {   // 0: how high it gets; a height: the box para() fills
                SelectObject(gfx::dc,gfx::faces[f]);RECT box{37,11,37+w,11+h};(DrawTextW)(gfx::dc,c,n,&box,gfx::ParaFlags|DT_CALCRECT);
                const SIZE kept=gfx::para_size(t,f,w,h);++asked;if(kept.cx!=box.right-37 || kept.cy!=box.bottom-11)++wrong;
            }
        }
    }
    if(wrong || asked!=4*2*4*7*gfx::FaceCount) {printf("MISS kept sizes: %u of %u differ\n",wrong,asked);++total_misses;}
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
    for(unsigned c=0;c<42;++c)for(unsigned slot:{0u,1u})for(bool range:{false,true})box(264,nm::condition_label(c,slot,range));   // te1223-17
    for(unsigned e=0;e<127;++e)if(nm::listed_kind(false,e))box(264,nm::effect_label(e));
    // the sentence box of the trait page (412 x 98): the short text and the warnings always fit
    for(unsigned c1:{0u,9u,22u,25u,30u,40u})for(unsigned c2:{0u,1u,15u,23u})for(unsigned e2:{26u,31u,77u,98u,125u})for(unsigned e1=1;e1<127;++e1) {
        nm::TraitView t{};t.id=300;t.c1=c1;t.c2=c2;t.e1=e1;t.e2=e2;t.v1=-32768;t.v2=30;t=nm::settled(t);
        const std::wstring bad=nm::trait_problems(t);const double low=bad.empty()?0:gfx::para_height(412,bad,gfx::FTiny)+2;
        if(gfx::para_height(412,nm::trait_sentence(t),gfx::FTiny)<=98-low)continue;
        if(gfx::para_height(412,nm::trait_brief(t),gfx::FTiny)>98-low) {printf("MISS trait box %ux%u e %u %u\n",c1,c2,e1,e2);++total_misses;}
    }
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
    // map1224-16 (advisor): a game of an edited scenario, then another game. restore() runs at every new game and load, apply() only with an edited one's ops.
    {EditSet t;t.put({OpKind::TribeDef,46,TribeTroops,30000});t.put({OpKind::TribeDef,46,TribeSettled,1});t.put({OpKind::YearShown,0,0,1300});
     const auto on=[&]{return tribes::rule(46) && tribes::rule(46)->on(TribeTroops) && tribes::settled(46) && years::read()==1300 && shown_add_now()==1300;};
     const auto off=[&]{return !(tribes::rule(46) && tribes::rule(46)->on(TribeTroops)) && !tribes::settled(46) && !years::read() && !shown_add_now();};
     bool good=off();
     for(unsigned turn=0;turn<2;++turn) {for(const Op &o:t.ops)good=fixdefs::write_op(w,o) && good;good=on() && good;fixdefs::restore();good=off() && good;}
     EditSet back;good=parse(serialize(t),back) && back.ops.size()==t.ops.size() && good;for(const Op &o:back.ops)good=fixdefs::write_op(w,o) && good;good=on() && good;fixdefs::restore();
     if(!good || !off()) {printf("MISS tribe rules and shown years from one game to the next\n");++total_misses;}
     limits::asked=tribes::asked=years::asked=false;}   // as before the first op of an edited game: main checks that nothing stands yet
    {   // map1224-30: the names of a 주 and its 지역이점, with a look before and after them, from the file, and gone in another game
        fixdefs::restore();const std::wstring place=state_name(w,5);EditSet t;
        t.put({OpKind::Text,5,TextGeoName,intern_text(L"둔전")});t.put({OpKind::Text,5,TextStateName,intern_text(L"발칸")});t.put({OpKind::GeoDef,5,GeoFieldLook,9});t.put({OpKind::GeoDef,5,1,10});
        EditSet back;bool good=parse(serialize(t),back) && back.ops.size()==t.ops.size();
        {EditSet q;q.put({OpKind::GeoDef,5,1,1});q.put({OpKind::GeoDef,5,3,48});q.put({OpKind::GeoDef,5,2,0});q.put({OpKind::ForceSet,48,ForceFieldKingdom,90});q.put({OpKind::Text,90,TextKingdomName,intern_text(L"저족")});fixdefs::apply(w,q);
         std::wstring d;for(unsigned i=0;i<GeoDescChars && field<uint16_t>(g,GeoDesc+i*2);++i)d+=static_cast<wchar_t>(field<uint16_t>(g,GeoDesc+i*2));
         if(d!=L"이민족 세력「저족」과 외교 가능") {printf("MISS the tribe by its new name\n");++total_misses;}fixdefs::restore();}
        const std::vector<Op> kept=edit::current.ops;edit::current.ops=back.ops;
        fixdefs::apply(w,back);good=good && geo_name(w,5)==L"둔전" && state_name(w,5)==L"발칸" && g[GeoIcon]==src->icon && geo::read(g,1)==10;
        good=good && fixdefs::write_op(w,Op{OpKind::Text,5,TextGeoName,intern_text(L"")}) && geo_name(w,5)==geo_name(w,9);   // no name of his own: that of the look
        good=good && fixdefs::write_op(w,Op{OpKind::Text,5,TextStateName,intern_text(L"")}) && state_name(w,5)==place;
        fixdefs::write_op(w,Op{OpKind::Text,5,TextStateName,intern_text(L"발칸")});edit::current.ops=kept;fixdefs::restore();
        good=good && state_name(w,5)==place && geo_name(w,5)==L"공장" && state_short(L"형주북부")==L"형북" && state_short(L"이베리아")==L"이베" && state_short(L"발칸")==L"발칸";
        good=good && !op_valid({OpKind::Text,18,TextStateName,intern_text(L"발칸")}) && !op_valid({OpKind::Text,5,TextStateName,intern_text(L"브리타니아")});
        if(!good) {printf("MISS names of a 주 and a 지역이점\n");++total_misses;}
    }
    fixdefs::restore();
    if(geo::read(g,1)!=3 || geo_name(w,5)!=L"공장") {printf("MISS geo_restore\n");++total_misses;}
}
#include "scenario_editor_scenic_rounds.inl"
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
// The gates of the edits without the game's own lists: the maker of the model, then the same steps the DLL does (gate_first, gate_stamps).
namespace gate_mock {
using namespace base_ext_hooks;
static uint8_t block[4*base_ext::kGateStride];
static uint8_t *find(unsigned b) {for(const Made &m:made)if(m.n==b)return gate_object(b);return nullptr;}
static void down(const sedit::World &w) {
    for(const Made &m:made) {sedit::building_slot(w,m.n)[sedit::off::BuildingType]=0;gate_stamps(w,m.n,m.op.c,false);}
    for(unsigned h=0;h<sedit::HexCount;++h)if(uint8_t *x=sedit::hex_at(w,h)) {uint16_t &f=sedit::field<uint16_t>(x,sedit::off::HexFacility);if(f>=62 && f<66)f=0;}
    made.clear();memset(block,0,sizeof block);
}
static unsigned stand(const sedit::World &w,const std::vector<sedit::Op> &ops) {
    std::vector<sedit::Op> list;for(const sedit::Op &o:ops)if(o.kind==sedit::OpKind::BaseCreate)list.push_back(o);
    std::sort(list.begin(),list.end(),[](const sedit::Op &x,const sedit::Op &y){return sedit::new_base(x)<sedit::new_base(y);});
    for(const sedit::Op &o:list) {
        const unsigned n=sedit::new_base(o);if(n!=62+made.size() || n>65)return sedit::BaseCreateGap;
        const sedit::Op now=sedit::base_create_op(n,0,sedit::field<uint16_t>(sedit::area_at(w,o.c),sedit::off::AreaCenter),sedit::gate_angle(w,o.c),o.c);
        if(const unsigned why=sedit::base_create_check(w,now,true))return why;
        sedit::base_create(w,now,gate_object(n),true);made.push_back({n,o});gate_first(w,made.back(),ops);
    }
    for(const Made &m:made)gate_stamps(w,m.n,m.op.c,true);
    return 0;
}
static std::vector<uint8_t> all() {std::vector<uint8_t> b=world_bytes();b.insert(b.end(),block,block+sizeof block);return b;}
}
// te1222-30, 31 (user 「프리셋에서 내가 진창을 관문으로 바꿨는데 다른시나리오에서 왜 적용이 안되는거지?」): his very case, by the button, onto a scenario with edits of its own.
static void check_gate_preset(const sedit::World &w,unsigned town,unsigned open_cell) {
    using namespace sedit;const auto miss=[](const char *what,long long n=0){printf("MISS gate_preset %s %lld  %s\n",what,n,utf8(session::message).c_str());++total_misses;};
    const auto differ=[](const std::vector<uint8_t> &x,const std::vector<uint8_t> &y){size_t first=0;long long n=0;for(size_t i=0;i<x.size() && i<y.size();++i)if(x[i]!=y[i] && !n++)first=i;return n?static_cast<long long>(first)*1000+std::min(n,999ll):0ll;};
    for(unsigned n=62;n<66;++n)fake.make(off::BuildingTable,n,0x40);
    uint8_t *const old_block=base_ext_hooks::gate_block;const auto finder=extra_base;const auto old_made=base_ext_hooks::made;
    base_ext_hooks::made.clear();base_ext_hooks::gate_block=gate_mock::block;extra_base=&gate_mock::find;base_ext_hooks::harness_gates_down=&gate_mock::down;base_ext_hooks::harness_gates_stand=&gate_mock::stand;
    settle_world(w);   // as a scenario of the game: nothing to put right in it
    origin::take(w);const size_t start=edit::undo.size();const std::vector<uint8_t> clean=gate_mock::all();
    unsigned man=0;each_person(w,[&](unsigned n,uint8_t *p){if(!man && field<uint8_t>(p,off::PersonStatus)==StPlain && person_force_of(w,p)==1)man=n;});
    // scenario A: the town 진창 becomes a gate with its own troops, an officer in it, painted ground beside it, a trait changed
    if(!rename_place(town,L"진창") || !live_place_kind(town,TerrainGate) || area_place_base(w,town)!=62)miss("the town becomes a gate",area_place_base(w,town));
    live_tail(Op{OpKind::BaseFieldSet,62,BaseFieldTroops,4321});if(!live_structure_ops({Op{OpKind::PersonMove,man,1,62}}))miss("an officer in it",man);
    unsigned no=0;const unsigned ground=hex_step(hex_step(open_cell,2),2);live_bundle({Op{OpKind::Terrain,ground,7,0},Op{OpKind::TraitDef,3,1,5}},no);if(no)miss("ground and a trait",no);
    const std::vector<Op> preset=edit::current.ops;const unsigned troops=read_base_field(w,62,BaseFieldTroops);if(troops!=4321)miss("its troops",troops);
    while(edit::undo.size()>start)undo_last();if(const long long d=differ(gate_mock::all(),clean))miss("A taken back",d);
    CreateDirectoryW((game_folder()+L"\\AI_TacticsMod").c_str(),nullptr);(void)panel::preset_folder();
    Scenario s;s.name=L"진창 관문";s.base=1;session::base=1;s.rulers=panel::preset_rulers(w);s.edits.ops=preset;const std::wstring file=L"gate_preset_check.s14scn";
    if(!write_file(panel::preset_folder()+L"\\"+file,serialize_scenario(s)))miss("the preset file");
    for(const bool own:{false,true}) {
        unsigned other=0;
        if(own) {   // scenario B has a gate 62 of its own and a town changed: the preset's gate is 63 here
            other=live_place_add(open_cell,TerrainGate,2,0);if(!other)miss("a gate of B's own");
            live_person_field(man==1?2u:man-1,1,66);
            const unsigned f=base_force(w,62);unsigned who=0;each_person(w,[&](unsigned n,uint8_t *p){if(!who && n!=man && field<uint8_t>(p,off::PersonStatus)==StPlain && person_force_of(w,p)==f)who=n;});
            if(!f || !live_structure_ops({Op{OpKind::PersonMove,who,f,62}}) || field<uint16_t>(base_at(w,62),off::BaseGovernor)!=who)miss("its governor",who);
        }
        const std::vector<uint8_t> before=gate_mock::all();const std::vector<Op> told=edit::current.ops;const size_t at=edit::undo.size();const std::vector<uint16_t> walls=walled_areas();
        panel::m.p_file=file;panel::m.p_kinds=(1u<<PresetKinds)-1;panel::preset_here();
        for(const Drop &d:panel::report.out) {miss("left out",d.why);printf("  %s %u %u %u\n",op_word(d.op.kind),d.op.a,d.op.b,d.op.c);}
        const unsigned gate=area_place_base(w,town);
        if(gate!=(own?63u:62u) || place_name(w,PlaceBase|gate)!=L"진창" || read_base_field(w,gate,BaseFieldTroops)!=4321 || base_force(w,gate)!=base_force(w,area_city(w,town)))miss(own?"진창 is a gate of B":"진창 is a gate",gate);
        if(gate && field<uint16_t>(person_num(w,man),off::PersonLocation)!=gate)miss("his place is the gate",field<uint16_t>(person_num(w,man),off::PersonLocation));
        if(field<uint8_t>(hex_at(w,ground),off::HexTerrain)!=7)miss("the ground beside it");
        const std::vector<uint8_t> once=gate_mock::all();const size_t ops_once=edit::current.ops.size(),undo_once=edit::undo.size();
        panel::preset_here();if(const long long d=differ(gate_mock::all(),once))miss("the same preset again",d);
        if(edit::current.ops.size()!=ops_once)miss("and the list the same",static_cast<long long>(edit::current.ops.size()));
        while(edit::undo.size()>undo_once)undo_last();
        undo_last();if(edit::undo.size()!=at)miss("one 되돌리기",static_cast<long long>(edit::undo.size())-static_cast<long long>(at));
        if(const long long d=differ(gate_mock::all(),before))miss("every byte back",d);
        bool same=edit::current.ops.size()==told.size();for(size_t i=0;same && i<told.size();++i) {const Op &x=told[i],&y=edit::current.ops[i];same=x.kind==y.kind && x.a==y.a && x.b==y.b && x.c==y.c;}if(!same || walled_areas()!=walls)miss("the list and the walls back");
        while(edit::undo.size()>start)undo_last();if(const long long d=differ(gate_mock::all(),clean))miss("B taken back",d);
    }
    DeleteFileW((panel::preset_folder()+L"\\"+file).c_str());panel::m=panel::Model();
    base_ext_hooks::harness_gates_down=nullptr;base_ext_hooks::harness_gates_stand=nullptr;base_ext_hooks::made=old_made;base_ext_hooks::gate_block=old_block;extra_base=finder;origin::ready=false;
    for(unsigned n=62;n<66;++n)*reinterpret_cast<uint8_t **>(fake.root.data()+off::BuildingTable+n*8)=nullptr;
    printf("gate_preset ops %u\n",static_cast<unsigned>(preset.size()));
}
// review1228: the formations a preset brings stand beside the ones made here, a tactic without a free number stays out. Both took the place of what was there before.
static void check_form_preset(const sedit::World &w) {
    using namespace sedit;const auto miss=[](const char *what,long long n=0){printf("MISS form_preset %s %lld  %s\n",what,n,utf8(session::message).c_str());++total_misses;};using K=OpKind;
    const size_t start=edit::undo.size();const int base_was=session::base;const auto text_op=[](unsigned id,unsigned what,const wchar_t *t) {return Op{K::Text,id,what,intern_text(t)};};const FormRules &r=form_rules();
    CreateDirectoryW((game_folder()+L"\\AI_TacticsMod").c_str(),nullptr);(void)panel::preset_folder();session::base=1;const std::wstring file=L"form_preset_check.s14scn";
    const auto put=[&](std::vector<Op> ops) {Scenario s;s.name=L"진형 묶음";s.base=1;s.rulers=panel::preset_rulers(w);s.edits.ops=std::move(ops);if(!write_file(panel::preset_folder()+L"\\"+file,serialize_scenario(s)))miss("the preset file");panel::m.p_file=file;panel::m.p_kinds=(1u<<PresetKinds)-1;};
    const auto made=[&] {unsigned n=0;for(unsigned id=FirstOwnForm;id<=LastForm;++id)n+=form_there(r,id);return n;};
    const std::vector<Op> theirs{{K::FormBase,21,0,5},{K::FormBase,21,1,7},text_op(21,TextShipName,L"남의진형"),{K::FormationDef,21,1,61},{K::FormBase,22,0,3},text_op(22,TextShipName,L"둘째진형"),{K::FormMatch,21,match_b(22,MatchShare),150},{K::FormMatch,2,match_b(21,MatchMore),33},{K::TraitForm,5,1,21},{K::ForceForm,2,2,22},{K::ShipDef,22,ShipFieldReach,2}};
    unsigned no=0;live_bundle({Op{K::FormBase,21,0,1},text_op(21,TextShipName,L"내진형"),Op{K::FormationDef,21,1,44},Op{K::ForceForm,1,1,21},Op{K::FormMatch,21,match_b(2,MatchShare),70}},no);if(no || made()!=1)miss("one of mine",no);
    const size_t mine=edit::undo.size();put(theirs);panel::preset_here();
    if(r.defs[21].base!=1 || r.defs[21].value[1]!=44 || std::wstring(r.defs[21].name)!=L"내진형" || r.land[1][1]!=21 || match_value(r,21,2,MatchShare)!=70)miss("mine is as it was",r.defs[21].base);
    unsigned a=0,b=0;for(unsigned id=FirstOwnForm;id<=LastForm;++id)if(form_there(r,id)) {if(std::wstring(r.defs[id].name)==L"남의진형")a=id;if(std::wstring(r.defs[id].name)==L"둘째진형")b=id;}
    if(made()!=3 || !a || !b)miss("both of theirs are here",made());
    else if(r.defs[a].base!=5 || r.defs[a].shape!=7 || r.defs[a].value[1]!=61 || r.trait_land[5][1]!=a || r.land[2][2]!=b || r.defs[b].reach!=2 || match_value(r,a,b,MatchShare)!=150 || match_value(r,2,a,MatchMore)!=33)miss("with all that names them",a*1000ll+b);
    panel::preset_here();if(made()!=3)miss("the same preset again",made());while(edit::undo.size()>mine)undo_last();if(made()!=1 || r.defs[21].base!=1 || r.trait_land[5][1])miss("one 되돌리기 takes it back",made());
    // no number is left: it stays out, and what stands here stays
    {std::vector<Op> all;for(unsigned id=FirstOwnForm+1;id<=LastForm;++id)all.push_back(Op{K::FormBase,id,0,2});live_bundle(all,no);const size_t full=edit::undo.size();if(made()!=OwnForms)miss("a hundred of mine",made());panel::preset_here();
     if(r.defs[21].base!=1 || r.defs[22].base!=2 || std::wstring(r.defs[21].name)!=L"내진형" || r.trait_land[5][1] || panel::report.out.size()!=theirs.size() || panel::report.out[0].why!=DropFull)miss("no room: they stay out",static_cast<long long>(panel::report.out.size()));while(edit::undo.size()>full)undo_last();}
    while(edit::undo.size()>start)undo_last();
    // what one scenario alone has is told as left out (the list began anew behind it)
    session::base=2;put({Op{K::ForceForm,2,2,14},Op{K::TraitDef,3,1,5}});panel::preset_here();if(panel::report.out.size()!=1 || panel::report.out[0].why!=DropScene || edit::undo.size()!=start+1)miss("of another scenario: told",static_cast<long long>(panel::report.out.size()));session::base=1;while(edit::undo.size()>start)undo_last();
    // the same with a tactic
    {std::vector<Op> all;for(unsigned id=1;id<=MaxTactic;++id)if(spare_tactic(id) && tactic_at(w,id)) {all.push_back(Op{K::TacticDef,id,TacticFieldFamily,1});all.push_back(text_op(id,TextTacticName,L"내전법"));}
     live_bundle(all,no);const size_t full=edit::undo.size();if(free_tactic(w))miss("no tactic is free",free_tactic(w));put({Op{K::TacticDef,27,TacticFieldFamily,2},text_op(27,TextTacticName,L"남의것"),Op{K::PersonFieldSet,6,FieldTactic,27}});const uint32_t was=read_person_field(person_num(w,6),*person_field(FieldTactic));panel::preset_here();
     if(tactic_name(w,27)!=L"내전법" || read_tactic(w,27,TacticFieldFamily)!=1 || read_person_field(person_num(w,6),*person_field(FieldTactic))!=was)miss("no room for the tactic: mine stays",read_tactic(w,27,TacticFieldFamily));while(edit::undo.size()>full)undo_last();}
    while(edit::undo.size()>start)undo_last();if(made())miss("all taken back",made());
    DeleteFileW((panel::preset_folder()+L"\\"+file).c_str());panel::m=panel::Model();session::base=base_was;printf("form_preset checked\n");
}
#include "scenario_editor_form_checks.inl"   // edui1228
#include "scenario_editor_common_checks.inl"   // formrules1228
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
    for(unsigned n=1;n<=MaxPerson;++n) {uint8_t *p=person_num(raw,n);if(!p)continue;   // te1223: a new-officer slot nobody holds
        if(field<uint8_t>(p,off::PersonStatus)!=StRuler)field<uint8_t>(p,off::PersonStatus)=StPlain;field<uint8_t>(p,off::PersonCorps)=static_cast<uint8_t>(n<=100?1:2);field<uint16_t>(p,off::PersonHome)=field<uint16_t>(p,off::PersonLocation)=static_cast<uint16_t>(n<=100?1+n%2:3);}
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
    const std::vector<Op> preset=edit::current.ops;const std::vector<uint8_t> preset_end=world_bytes();
    while(!was.empty()) {
        undo_last();const std::vector<uint8_t> now=world_bytes();size_t at=0;while(at<now.size() && now[at]==was.back()[at])++at;
        if(at<now.size())miss("undo gives every byte back",static_cast<unsigned>(at));
        if(edit::current.ops.size()!=ops.back())miss("and the list",static_cast<unsigned>(was.size()));
        was.pop_back();ops.pop_back();
    }
    {   // te1222-31: the same edits as a preset, on the map without them: the same map in one step, one 되돌리기 gives every byte back, and twice changes nothing
        const std::vector<uint8_t> clean=world_bytes();const size_t at=edit::undo.size();origin::take(w);
        const auto differ=[&](const std::vector<uint8_t> &x,const std::vector<uint8_t> &y){size_t i=0,n=0,first=0;for(;i<x.size() && i<y.size();++i)if(x[i]!=y[i] && !n++)first=i;return n?static_cast<long long>(first)*1000+static_cast<long long>(std::min<size_t>(n,999)):0ll;};
        const auto put=[&]{std::vector<Drop> drops;std::vector<Op> l=without_done_places(w,edit::current.ops,settle_numbers(w,edit::current.ops,preset));l=fit_ops(w,l,{},drops,&preset);
            preset_places::stood=false;const size_t asked=l.size();const std::vector<Op> in=l.empty()?l:preset_places::apply(l,{},drops);
            if(in.size()!=asked || !drops.empty()) {miss("every op of the preset goes in",static_cast<unsigned>(in.size()*1000+drops.size()));for(const Drop &d:drops)printf("  %s %u %u %u why %u\n",op_word(d.op.kind),d.op.a,d.op.b,d.op.c,d.why);}return asked;};
        put();if(edit::undo.size()!=at+1)miss("one step",static_cast<unsigned>(edit::undo.size()));
        if(const long long d=differ(world_bytes(),preset_end))miss("the preset makes the same map",static_cast<unsigned>(d));
        const std::vector<uint8_t> once=world_bytes();const size_t told=edit::current.ops.size();
        if(put()!=0 || world_bytes()!=once || edit::current.ops.size()!=told)miss("the same preset again changes nothing");
        while(edit::undo.size()>at)undo_last();
        if(const long long d=differ(world_bytes(),clean))miss("one 되돌리기 gives every byte back",static_cast<unsigned>(d));
        if(edit::current.ops.size()!=0)miss("and the list",static_cast<unsigned>(edit::current.ops.size()));
        origin::ready=false;printf("preset_places ops %u\n",static_cast<unsigned>(preset.size()));
    }
    check_gate_preset(w,5,centre[2]+12);
    check_form_preset(w);check_form_names(w);
    // edui1228-30: a town and a port of the original, and the last city of a force with the force: the same 지우기, one 되돌리기 each, every byte back
    {const size_t at=edit::undo.size();unsigned took=0;
     const auto goes=[&](const char *what,unsigned a) {const std::vector<uint8_t> before_it=world_bytes();const size_t told=edit::current.ops.size();
        if(!live_place_remove(a) || area_at(w,a)) {miss(what);printf("  %s\n",utf8(session::message).c_str());return;}
        const std::vector<uint8_t> after_it=world_bytes();const std::vector<Op> list=edit::current.ops;undo_last();if(world_bytes()!=before_it || edit::current.ops.size()!=told)miss("and comes back",a);
        origin::take(w);std::vector<Drop> drops;std::vector<Op> l=fit_ops(w,list,{},drops,&list);preset_places::stood=false;const std::vector<Op> in=preset_places::apply(l,{},drops);if(!drops.empty() || in.size()!=l.size() || world_bytes()!=after_it)miss("the same as a preset",a);while(edit::undo.size()>at)undo_last();origin::ready=false;if(world_bytes()!=before_it)miss("the preset comes back",a);};
     uint8_t *jewel=treasure_at(raw,9);const uint8_t jewel_state=field<uint8_t>(jewel,off::TreasureState);const uint16_t jewel_place=field<uint16_t>(jewel,off::TreasureLocation);field<uint8_t>(jewel,off::TreasureState)=2;field<uint16_t>(jewel,off::TreasureLocation)=5;   // hidden there: it goes along
     goes("a town of the original goes",5);uint8_t *mid=hex_at(raw,centre[5]);const uint8_t was_ground=field<uint8_t>(mid,off::HexTerrain);field<uint8_t>(mid,off::HexTerrain)=TerrainPort;goes("a port of the original goes",5);field<uint8_t>(mid,off::HexTerrain)=was_ground;field<uint8_t>(jewel,off::TreasureState)=jewel_state;field<uint16_t>(jewel,off::TreasureLocation)=jewel_place;
     const std::vector<uint8_t> whole=world_bytes();
     if(live_area_void(3,took) || world_bytes()!=whole)miss("the last city needs the second press");
     panel::m=panel::Model();panel::m.menu_area=3;if(panel::fall_sure(w,3,1000) || !panel::fall_sure(w,3,2000) || panel::fall_sure(w,3,3000) || panel::fall_sure(w,3,9000) || !panel::fall_sure(w,1,1000))miss("two presses for a force");panel::m=panel::Model();
     if(!live_area_void(3,took,true) || force_alive(w,2) || base_at(w,3) || area_at(w,3)) {miss("a force goes with its last city");printf("  %s\n",utf8(session::message).c_str());}
     else {bool free=true;for(unsigned n=101;n<=MaxPerson;++n)if(uint8_t *p=person_num(w,n))free=free && !person_force_of(w,p);if(!free)miss("its officers are 재야");
        if(edit::undo.size()!=at+1)miss("one step for city and force",static_cast<unsigned>(edit::undo.size()-at));const std::vector<uint8_t> fallen=world_bytes();const std::vector<Op> list=edit::current.ops;undo_last();if(world_bytes()!=whole)miss("force and city come back");
        origin::take(w);std::vector<Drop> drops;std::vector<Op> l=fit_ops(w,list,{},drops,&list);preset_places::stood=false;const std::vector<Op> in=preset_places::apply(l,{},drops);
        if(in.size()!=l.size() || force_alive(w,2) || world_bytes()!=fallen) {miss("the fall as a preset",static_cast<unsigned>(in.size()));for(const Drop &d:drops)printf("  %s %u %u %u why %u\n",op_word(d.op.kind),d.op.a,d.op.b,d.op.c,d.why);}while(edit::undo.size()>at)undo_last();origin::ready=false;if(world_bytes()!=whole)miss("the fallen preset comes back");}
     while(edit::undo.size()>at)undo_last();}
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
    {   // map1224-16: one of the two is set down on the land of a third, its rules, its page, and 되돌리기 for all of it
        using namespace panel;const size_t at=edit::undo.size();const auto was_ops=edit::current.ops.size();unsigned cell=0;
        for(unsigned h=0;h<HexCount && !cell;h+=13)if(!sedit::plan_tribe_settle(w,edit::current.ops,46,h,2).why)cell=h;
        if(!cell || !live_tribe_settle(46,cell,2) || field<uint16_t>(building_at(w,47),off::BuildingCell)!=cell || !tribes::settled(46) || tribes::settled(47))miss("a tribe set down on other land",cell);
        else {
            if(live_tribe_settle(46,cell+1,2))miss("inside its own land it is refused");
            m.tab=TabForce;m.force_mode=5;m.force_a=46;num_active=false;
            step_tribe(46,TribeTroops,1,false);if(!tribes::rule(46)->on(TribeTroops) || tribes::rule(46)->value[TribeTroops]!=301000 || tribes::rule(47)->on(TribeTroops))miss("one tribe's cap",tribes::rule(46)->value[TribeTroops]);
            if(!live_tribe_reset(46) || tribes::rule(46)->on(TribeTroops) || !tribes::settled(46) || live_tribe_reset(46))miss("the rules go back, the place stays");
            undo_last();if(!tribes::rule(46)->on(TribeTroops))miss("되돌리기 brings the rule back");
            {std::vector<sedit::Op> kind;unsigned refused=0;for(unsigned f=1;f<=MaxForce;++f)if(f!=46 && force_alive(w,f))kind.push_back(sedit::Op{sedit::OpKind::ForceDiplo,46,sedit::diplo_b(f,DiploFriend),100});
             if(kind.empty() || live_bundle(kind,refused)!=kind.size())miss("friendships of a tribe to start from",static_cast<unsigned>(kind.size()));
             const size_t was_undo=edit::undo.size();const std::vector<sedit::Op> list=panel::tribe_friends(w,46);
             if(list.empty() || live_bundle(list,refused)!=list.size() || refused || !panel::tribe_friends(w,46).empty())miss("모두와 적대로 brings every friendship to 0",static_cast<unsigned>(list.size()));
             for(unsigned f=1;f<=MaxForce;++f)if(panel::tribe_force(f) && f!=46 && force_alive(w,f) && read_diplo(w,46,f,DiploFriend)!=100)miss("tribes stay as they were among themselves",f);
             while(edit::undo.size()>was_undo)undo_last();if(panel::tribe_friends(w,46).size()!=list.size())miss("the friendships come back");}
            m.tab=TabForce;m.force_mode=5;m.force_a=46;render({"tribe_page",[]{panel::m.tab=panel::TabForce;panel::m.force_mode=5;panel::m.force_a=46;}},1280,720,dir,950);
            render({"tribe_page_none",[]{panel::m.tab=panel::TabForce;panel::m.force_mode=5;panel::m.force_a=0;}},2560,1600,dir,950);
        }
        while(edit::undo.size()>at)undo_last();
        const std::vector<uint8_t> now=world_bytes();size_t first=0;while(first<now.size() && now[first]==tribes[first])++first;
        if(first<now.size() || edit::current.ops.size()!=was_ops || tribes::settled(46) || tribes::rule(46)->on(TribeTroops))miss("the tribe goes back whole",static_cast<unsigned>(first));
    }
    if(panel::tribe_sure(w,5,1000) || panel::tribe_sure(w,1,1001) || !panel::tribe_sure(w,1,1002) || !panel::tribe_sure(w,2,1003))miss("a tribe's city asks twice, another city does not");
    if(live_tribes_void()!=2) {miss("two tribe cities go");printf("  %s\n",utf8(session::message).c_str());}
    if(base_at(w,47) || base_at(w,48) || area_at(w,5) || area_at(w,1) || force_alive(w,46) || force_alive(w,47) || field<uint8_t>(person_num(w,lead[0]),off::PersonStatus)!=StFree || field<uint8_t>(person_num(w,lead[1]),off::PersonStatus)!=StFree || edit::undo.size()!=2)miss("the tribes are gone");
    if(live_tribes_void())miss("nothing is left to take");
    const std::vector<Op> gone=edit::current.ops;const std::vector<uint8_t> without=world_bytes();   // te1222-34: 「이민족 모두 지우기」 is of the kind 거점, whole
    for(const Op &o:gone)if(preset_kind(o)!=PresetPlaces)miss("the end of a tribe goes with the places",static_cast<unsigned>(o.kind));
    undo_last();{const std::vector<uint8_t> now=world_bytes();size_t at=0;while(at<now.size() && now[at]==tribes[at])++at;if(at<now.size() || edit::current.ops.size() || edit::undo.size())miss("one undo gives both back",static_cast<unsigned>(at));}
    {origin::take(w);std::vector<Drop> drops;const std::vector<Op> l=fit_ops(w,settle_numbers(w,{},gone),{},drops,&gone),in=preset_places::apply(l,{},drops);
     if(in.size()!=gone.size() || !drops.empty() || force_alive(w,46) || base_at(w,47) || world_bytes()!=without)miss("a preset takes the tribes away",static_cast<unsigned>(in.size()*100+drops.size()));
     undo_last();if(world_bytes()!=tribes || edit::current.ops.size() || edit::undo.size())miss("and one 되돌리기 brings them back");origin::ready=false;}
    for(const State &s:states)if(!strcmp(s.name,"force")) {panel::m=panel::Model();render(s,1280,720,dir,951);}
    harness_alive=nullptr;
}
// ---- baseid-71 the redesigned screen: the whole picture as Present makes it (WARP device, the editor's own present_draw) over a made-up map, and
// the presses that work it: the hit test, the window events and the edit frame's drain.
// te1222 a renderer made up: the original ground has hills by its terrain; it keeps what the editor sent and answers with it.
namespace fake_ground {
namespace ts=terrain_shape;
static std::vector<float> centre,corner;static std::vector<uint32_t> word;static std::unordered_map<uint32_t,uint32_t> corners;
static float at(unsigned h) {const unsigned t=original_terrain_of(game_world(),h);return ts::usual(t)+static_cast<float>((h*37u)%7u)*(ts::water(t)?2.0f:12.0f);}
static void learn() {
    centre.resize(ts::Hexes);corner.assign(ts::Corners,ts::WaterLevel);for(unsigned h=0;h<ts::Hexes;++h)centre[h]=at(h);
    for(unsigned i=0;i<ts::Corners;++i) {unsigned q[3];const unsigned n=ts::cells_of_corner(i,q);float v=0;for(unsigned k=0;k<n;++k)v+=centre[q[k]]/static_cast<float>(n);if(n)corner[i]=v;}
}
static bool __cdecl handles(unsigned hex,float *out) {
    if(hex>=ts::Hexes)return false;if(centre.empty())learn();
    for(unsigned k=0;k<6;++k) {const unsigned id=ts::corner_of(hex,k);const auto i=corners.find(id);out[k]=i==corners.end()?corner[id]:static_cast<float>(i->second);}
    out[6]=word.empty() || word[hex]==San14NoShape?centre[hex]:ts::cell_centre(word[hex]);return true;
}
static bool __cdecl originals(float *c,float *k) {learn();std::copy(centre.begin(),centre.end(),c);std::copy(corner.begin(),corner.end(),k);return true;}
static void __cdecl marks(const San14TerrainMark *m,const uint8_t *,const uint32_t *,const San14TerrainShape *s,unsigned n,const San14TerrainValue *c,unsigned cn,const San14TerrainValue *,unsigned) {
    word.resize(ts::Hexes,San14NoShape);for(unsigned i=0;i<n;++i)word[m[i].hex]=s[i].word;
    for(unsigned i=0;i<cn;++i)if(c[i].value==San14NoShape)corners.erase(c[i].id);else corners[c[i].id]=c[i].value;
}
static bool __cdecl picture(unsigned hex,unsigned side,float *heights,uint8_t *materials) {
    float h[ts::Handles];if(centre.empty())learn();if(hex>=ts::Hexes)return false;
    for(unsigned k=0;k<6;++k)h[k]=corner[ts::corner_of(hex,k)];
    h[6]=centre[hex];
    for(unsigned j=0;j<side;++j)for(unsigned i=0;i<side;++i) {
        const double x=((i+0.5)/side-0.5)*936,z=((j+0.5)/side-0.5)*811;heights[j*side+i]=static_cast<float>(ts::surface(h,x,z)+20*std::sin(x/60+hex)*std::cos(z/50));materials[j*side+i]=static_cast<uint8_t>(hex%8);}
    return true;
}
static void __cdecl sync(unsigned fresh) {if(fresh) {word.clear();corners.clear();centre.clear();}}
static float __cdecl height(unsigned hex) {float h[7];return handles(hex,h)?h[6]:-1.0e30f;}
static San14TerrainMarksV2Shape table;
static void on() {
    memset(&table,0,sizeof table);table.size=sizeof table;table.marks_shape=&marks;table.handles=&handles;table.original_handles=&originals;table.original_picture=&picture;table.sync=&sync;table.ground=&height;
    table.marks=[](const San14TerrainMark *,unsigned){};sync(1);::marks::harness_table=reinterpret_cast<const San14TerrainMarksV2 *>(&table);
}
}
namespace screen {
using namespace panel;
constexpr unsigned Cities=10,Gates=4,Places=40;
static unsigned centre[Places+1];static ID3D11Device *dev;static ID3D11DeviceContext *ctx;static unsigned misses;static int W,H;
static void miss(const char *what,long long n=0) {printf("MISS screen %dx%d %s %lld\n",W,H,what,n);++misses;++total_misses;}
static void tell() {char t[900]={};WideCharToMultiByte(CP_UTF8,0,session::message.c_str(),-1,t,899,nullptr,nullptr);printf("  %s\n",t);}
static void search_world();   // map1224-85: scenario_editor_search_checks.inl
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
    for(unsigned b=1;b<=61;++b)field<uint8_t>(building_slot(w,b),off::BuildingOwner)=static_cast<uint8_t>(base_at(w,b)?base_force(w,b):0u);   // te1222-52: as in the game, a building is its base's owner's
    for(unsigned n=1;n<=MaxPerson;++n) {   // forces 1..3 with ten cities; their rulers live in cities 3, 1, 2
        uint8_t *p=person_num(w,n);if(!p)continue;const unsigned b=n==9?3:n==18?1:n==27?2:1+n%10;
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
    {std::vector<unsigned> own(MaxArea+1);for(unsigned h=0;h<HexCount;++h)if(cell_area(w,h)<=MaxArea)++own[cell_area(w,h)];for(unsigned a=1;a<=Places;++a)field<uint16_t>(area_slot(w,a),off::AreaTiles)=static_cast<uint16_t>(own[a]);}   // te1222-52: the count of its cells, as in the game
    harness_alive=nullptr;edit::reset_current(1);marks::reset_world();refresh_owners();refresh_links();fake_ground::on();search_world();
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
static bool as_frame;   // the button is asked for as frame() asks (scenario_editor_stress_checks.inl); the other checks hold it until EvRelease
static void edit_frame(ULONGLONG now) {   // frame() without the game around it
    drain(now);photo::tick(now);
    const bool over=InterlockedCompareExchange(&over_panel,0,0)!=0;
    if(m.bar_drag) {if(key_down(VK_LBUTTON))bar_follow();else m.bar_drag=0;}   // as frame() has it: drag_hot holds the button (edui1227-34: a golden bar was only ever pressed here)
    if(as_frame)release_lost(now);
    if(as_frame && !key_down(VK_LBUTTON)) {if(m.slide || map_down)ground_release();if(map_down) {end_stroke();map_down=false;last_hex=sedit::HexCount;}}
    if(m.slide)slide_follow();   // the button is down until EvRelease
    if(map_down && !over) {stroke_step(hovered_hex());ground_drag(hovered_hex());}
    else if(!map_down && !over)ground_hover(hovered_hex());
    const unsigned hex=over?sedit::HexCount:hovered_hex();
    raster(hex,now);raster_badge(game_world());screen_frame(game_world(),hex,now);raster_menu();fixdefs::watch_locked();   // the last one before the frame in hook_us_update
}
static ID3D11Texture2D *back;static D3D11_TEXTURE2D_DESC bd;
static void present() {InterlockedExchange(&shown,1);InterlockedExchange64(&alive_until,static_cast<LONG64>(now_ms()+60000));present_draw(back,bd,false);if(as_frame)ctx->Flush();}   // as the game's Present: only then the device lets go of what was released
static void settle(ULONGLONG now) {for(int i=0;i<6;++i) {edit_frame(now+static_cast<ULONGLONG>(i)*500);present();}}   // numbers come after Present asked for them
static void ground() {   // the map under the editor's drawings
    const float sea[4]={0.10f,0.16f,0.20f,1};ID3D11RenderTargetView *v=nullptr;dev->CreateRenderTargetView(back,nullptr,&v);ctx->ClearRenderTargetView(v,sea);v->Release();
    AcquireSRWLockExclusive(&lock);map_draw::Scene keep=map_draw::shared_scene;std::vector<map_draw::Chip> chips;chips.swap(map_draw::chips);ReleaseSRWLockExclusive(&lock);
    map_draw::Scene s;map_draw::Heights hs;const sedit::World w=game_world();
    for(unsigned h=0;h<sedit::HexCount;++h) {const POINT p=on_screen(h);if(p.x<-60 || p.y<-60 || p.x>W+60 || p.y>H+60 || s.fills.size()>14000)continue;map_draw::fill(s,hs,static_cast<int>(h),sedit::terrain_info(sedit::cell_terrain(w,h)).rgb,(h+h/sedit::MapSide)%2?0.62f:0.56f);}
    map_draw::publish(std::move(s));map_draw::draw(back,bd,false);map_draw::publish(std::move(keep));
    AcquireSRWLockExclusive(&lock);chips.swap(map_draw::chips);++map_draw::chips_rev;ReleaseSRWLockExclusive(&lock);
}
// SEDIT_SHOTS=02_city,47_ : only the pictures whose name holds one of these are drawn whole and written (the work on one page); the check for text that does not fit stays for all
static bool shot_wanted(const std::wstring &name) {
    static const std::wstring only=[]{wchar_t v[256]{};const DWORD n=GetEnvironmentVariableW(L"SEDIT_SHOTS",v,256);return n && n<256?std::wstring(v):std::wstring();}();if(only.empty())return true;
    size_t at=0;while(at<=only.size()) {const size_t to=std::min(only.find(L',',at),only.size());if(to>at && name.find(only.substr(at,to-at))!=std::wstring::npos)return true;at=to+1;}
    return false;
}
static void shot(const std::wstring &dir,const wchar_t *name) {
    if(shot_wanted(name)) {
    if(!no_pictures)ground();   // only for the picture
    present();if(!no_pictures) {
    D3D11_TEXTURE2D_DESC sd=bd;sd.Usage=D3D11_USAGE_STAGING;sd.BindFlags=0;sd.CPUAccessFlags=D3D11_CPU_ACCESS_READ;ID3D11Texture2D *st=nullptr;dev->CreateTexture2D(&sd,nullptr,&st);
    ctx->CopyResource(st,back);D3D11_MAPPED_SUBRESOURCE map{};ctx->Map(st,0,D3D11_MAP_READ,0,&map);std::vector<uint32_t> px(static_cast<size_t>(W)*H);
    for(int y=0;y<H;++y)memcpy(&px[static_cast<size_t>(y)*W],static_cast<uint8_t *>(map.pData)+static_cast<size_t>(y)*map.RowPitch,static_cast<size_t>(W)*4);
    ctx->Unmap(st,0);st->Release();
    wchar_t file[160];swprintf(file,160,L"\\new_%s_%dx%d.png",name,W,H);write_png(dir+file,px.data(),W,H);}
    }
    for(const gfx::FitMiss &f:gfx::fit_log) {
        static const char *const kinds[6]={"","width","height","pad","para","bottom"};char t[400]={};WideCharToMultiByte(CP_UTF8,0,f.text.c_str(),static_cast<int>(std::min<size_t>(f.text.size(),60)),t,399,nullptr,nullptr);
        printf("MISS screen %dx%d %ls %-6s face%u box %dx%d need %dx%d \"%s\"\n",W,H,name,kinds[f.kind<6?f.kind:0],f.face,f.box_w,f.box_h,f.need_w,f.need_h,t);++misses;++total_misses;
    }
    gfx::fit_log.clear();
}
// map1225: what the pressed screens put into the file, line by line (engine_ops.txt beside the exe), for the restored engine (tools_editor/engine_run.sh of San14Headless)
static void keep_ops(const char *part) {
    static std::string base;static bool first=true;const std::string now=sedit::op_lines(edit::current.ops);if(!part) {base=now;return;}
    std::ofstream out("engine_ops.txt",first?std::ios::binary|std::ios::trunc:std::ios::binary|std::ios::app);first=false;out<<"# "<<part<<"\n";std::istringstream in(now);std::string l;
    while(std::getline(in,l))if((base+"\n").find(l+"\n")==std::string::npos)out<<l<<"\n";
}
// The mouse as the window procedure sees it (client = back buffer size).
static bool (*real_mouse)(unsigned,POINT,WPARAM);   // scenario_editor_stress_checks.inl: through the editor's own window procedure
static void mouse(unsigned message,POINT at,WPARAM wp=0) {RECT rc{0,0,W,H};if(real_mouse && real_mouse(message,at,wp))return;
    const Hit h=hit_test(at,rc);InterlockedExchange(&over_panel,h.in?1:0);InterlockedExchange(&over_menu,h.menu?1:0);InterlockedExchange(&over_surface,h.surface);
    InterlockedExchange64(&hover_key,h.in?static_cast<LONG64>((static_cast<uint64_t>(h.id)<<32)|h.arg):0);
    if(message==WM_LBUTTONDOWN) {if(h.in) {if(h.id==HName || h.id==HChip || (h.id==HNumCell && !wp && !key_down(VK_CONTROL)))InterlockedExchange(&text_focus,1);else if(h.id!=HKey && InterlockedExchange(&text_focus,0))push(EvNameCommit);push(EvPress,h.id,h.arg,h.menu?1:h.surface<0?0:2+static_cast<int>(h.surface),wp!=0,h.about);}
        else {if(InterlockedExchange(&text_focus,0))push(EvNameCommit);push(EvMapPress);}}
    if(message==WM_LBUTTONUP)push(EvRelease,h.id,h.arg,h.in && h.surface!=OverChip?1:0,false,h.about);
    if(message==WM_MOUSEWHEEL && h.in)push(EvWheel,h.id,h.arg,static_cast<int>(wp),false,h.about);
    if(message==WM_RBUTTONUP && !h.in)push(EvMapMenu,static_cast<unsigned>(at.x),static_cast<unsigned>(at.y));
}
static bool find_hot(unsigned id,unsigned arg,POINT &at) {
    for(const HotRect &r:menu_hots)if(menu_rev && r.id==id && r.arg==arg) {at={menu_x+(r.x0+r.x1)/2,menu_y+(r.y0+r.y1)/2};return true;}
    for(const Surface &f:surfaces)if(f.rev)for(const HotRect &r:f.hots)if(r.id==id && r.arg==arg) {at={f.x+(r.x0+r.x1)/2,f.y+(r.y0+r.y1)/2};return true;}
    for(const HotRect &r:hots)if(r.id==id && r.arg==arg) {at={pix_x+(id==HRow?r.x0+(r.x1-r.x0)/8:(r.x0+r.x1)/2),pix_y+(r.y0+r.y1)/2};return true;}
    const auto hits=[&]{const Hit h=hit_test(at,RECT{0,0,W,H});return h.id==id && h.arg==arg;};   // not under a panel
    for(const map_draw::ChipRect &r:map_draw::chip_rects)if(r.hots)for(const HotRect &t:*r.hots)if(t.id==id && t.arg==arg) {at={r.x+(t.x0+t.x1)/2,r.y+(t.y0+t.y1)/2};if(hits())return true;at={r.x+t.x0+3,r.y+(t.y0+t.y1)/2};if(hits())return true;}
    return false;
}
static bool click(unsigned id,unsigned arg,ULONGLONG now,bool shift=false) {   // on whatever stands there now: the press goes through the hit test
    POINT at{};
    if((id==HMinus || id==HPlus) && new_ui && !find_hot(id,arg,at)) {   // edui1227: a number shows its - and + after it was pressed
        if(find_hot(HName,(static_cast<unsigned>(TfNum)<<24)|arg,at)) {mouse(WM_MOUSEMOVE,at);mouse(WM_LBUTTONDOWN,at);edit_frame(now);mouse(WM_LBUTTONUP,at);settle(now);}
    }
    if(!find_hot(id,arg,at)) {miss("nothing to press",static_cast<long long>(id)<<16|arg);return false;}
    mouse(WM_MOUSEMOVE,at);mouse(WM_LBUTTONDOWN,at,shift?1:0);edit_frame(now);mouse(WM_LBUTTONUP,at);settle(now);return true;
}
static unsigned city_beside(unsigned but,POINT &to) {   // a city whose numbers are on the screen (the last one), with a spot of them
    unsigned b=0;for(const map_draw::ChipRect &r:map_draw::chip_rects)if(r.key>PlNumbers && r.key<PlNumbers+52 && r.key!=PlNumbers+but && r.hots)for(const HotRect &t:*r.hots) {
        const POINT at{r.x+(t.x0+t.x1)/2,r.y+(t.y0+t.y1)/2};if(t.id==HChip && hit_test(at,RECT{0,0,W,H}).id==HChip) {b=r.key-PlNumbers;to=at;break;}}
    return b;
}
static size_t label_count() {size_t n=0;for(const map_draw::Chip &c:map_draw::chips)n+=c.key<PlNumbers;return n;}   // the 주, the marks of 보물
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
    {   // edui1227-34: one slot of all the chosen: who has the trait in another slot is passed over (226DB0 empties all nine for a trait that stands twice)
     const sedit::World at=game_world();const size_t steps=edit::undo.size();const auto held=[&](unsigned n,unsigned id) {const sedit::TraitRow v=sedit::trait_row(sedit::person_num(at,n));return static_cast<unsigned>(std::count(v.begin(),v.end(),id));};
     const std::vector<unsigned> all=table_chosen();unsigned id=0;for(unsigned t=1;t<200 && !id;++t) {bool any=false;for(const unsigned n:all)any=any || held(n,t);if(!any)id=t;}
     if(all.size()!=5 || !id || !live_person_field(all[1],sedit::FieldTrait+4,id))miss("a trait nobody chosen has",id);
     table_slot(at,sedit::FieldTrait+2,id);for(const unsigned n:all)if(held(n,id)!=1)miss("once for everybody",static_cast<long long>(n)*10+held(n,id));if(session::message.find(L"이미 가진 무장 1명")==std::wstring::npos)miss("who had it is told");
     while(edit::undo.size()>steps)undo_last();for(const unsigned n:all)if(held(n,id))miss("and taken back",n);
    }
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
    {uint8_t *t=sedit::treasure_at(w,item);const uint8_t was=t[0x4F];t[0x4F]=9;settle(now+=10000);click(HMinus,0x506,now+=10000);if(t[0x4F]!=8)miss("양도 불가",t[0x4F]);shot(dir,L"41b_item_kept");   // map1224-81
     click(HPlus,0x506,now+=10000);if(t[0x4F]!=9)miss("양도 가능",t[0x4F]);while(edit::undo.size()>steps)undo_last();if(t[0x4F]!=9)miss("양도 undone",t[0x4F]);t[0x4F]=was;}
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
    click(HCell,(who<<8)|CeName,now+=10000);click(HAct,ActGiveItem,now+=10000);shot(dir,L"45_his_items");if(row_values[LPersonItem].empty())miss("treasures to give him");
    else {const unsigned id=static_cast<unsigned>(row_values[LPersonItem][0]);click(HRow,LPersonItem<<16,now+=10000);if(sedit::field<uint16_t>(sedit::treasure_at(w,id),sedit::off::TreasureOwner)!=who)miss("명품 given from his card",id);undo_last();}
    settle(now+=10000);live_person_field(who,sedit::FieldPost,2);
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
        const unsigned mine=sedit::base_force(w,place_of(w,p));bytes.assign(p,p+0x170);click(HCell,(who<<8)|CeName,now+=10000);click(HPage,3,now+=10000);click(HAct,ActCapture,now+=10000);shot(dir,L"47_captive_page");
        if(!m.hold || row_values[LDest].size()<2)miss("the forces he can be of",static_cast<long long>(row_values[LDest].size()));
        for(int f:row_values[LDest])if(static_cast<unsigned>(f)==mine)miss("the holder is not on the list",f);
        const unsigned other=static_cast<unsigned>(row_values[LDest][1]),at=place_of(w,p);click(HRow,(LDest<<16)|1u,now+=10000);
        if(sedit::field<uint8_t>(p,sedit::off::PersonStatus)!=sedit::StCaptive || shown_force(w,p)!=other || place_of(w,p)!=at || m.hold)miss("a prisoner of the force chosen",shown_force(w,p));
        shot(dir,L"48_captive_done");undo_last();if(memcmp(bytes.data(),p,bytes.size()))miss("no prisoner any more");
        live_structure(sedit::Op{sedit::OpKind::PersonFree,who,0,0});click(HCell,(who<<8)|CeName,now+=10000);m.page=CardMain;++rev;settle(now+=10000);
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
    const sedit::World w=game_world();const size_t steps=edit::undo.size();look(centre[5],46);settle(now+=10000);click_map(centre[5],now+=10000);   // edui1227: in the middle, 최근 편집 hangs at the top
    {const unsigned f=ChipSum+sedit::AreaFieldCommerce,arg=(5u<<8)|f;const long long was=chip_value(w,5,f);POINT at{};
     if(!find_hot(HChip,arg,at))miss("금 산출 beside the chosen city");
     else {mouse(WM_MOUSEMOVE,at);mouse(WM_MOUSEWHEEL,at,120);settle(now+=10000);if(chip_value(w,5,f)<=was)miss("the wheel raises 금 산출",chip_value(w,5,f));
         click(HChip,arg,now+=10000);type(L"1234",now+=10000);if(chip_value(w,5,f)!=std::min<long long>(1234,chip_limit(w,5,f)))miss("typed 금 산출",chip_value(w,5,f));}
     while(edit::undo.size()>steps)undo_last();if(chip_value(w,5,f)!=was)miss("금 산출 undone",chip_value(w,5,f));}
    // map1224-5: the city's page sums all its areas, one press is one 되돌리기; the area card's 산출 changes that area only
    {click_map(centre[5],now+=10000);const std::vector<unsigned> all=sedit::areas_of(w,5);const unsigned f=sedit::AreaFieldFarm,last=all.back();
     const long long sum=sedit::area_sum(w,5,f);const uint32_t one=sedit::read_area_field(w,last,f);const size_t at=edit::undo.size();
     step_area_sum(f,1,false,5);settle(now+=10000);
     if(sedit::area_sum(w,5,f)!=sum+100)miss("the sum goes up by its step",sedit::area_sum(w,5,f)-sum);
     if(edit::undo.size()!=at+1)miss("the sum is one 되돌리기",static_cast<long long>(edit::undo.size()-at));
     undo_last();
     click(HMode,51,now+=10000);if(m.yield_all!=1)miss("딸린 마을·항구까지",m.yield_all);shot(dir,L"47_city_yield");   // the same through the screen's own buttons
     if(!click(HPlus,0x430+f,now+=10000) || sedit::area_sum(w,5,f)!=sum+100)miss("+ on the sum",sedit::area_sum(w,5,f)-sum);
     while(edit::undo.size()>at)undo_last();settle(now+=10000);
     if(sum>=100 && (!click(HMinus,0x430+f,now+=10000) || sedit::area_sum(w,5,f)!=sum-100))miss("- on the sum",sedit::area_sum(w,5,f)-sum);
     while(edit::undo.size()>at)undo_last();
     click(HMode,50,now+=10000);if(m.yield_all)miss("본성만",m.yield_all);
     if(sedit::area_sum(w,5,f)!=sum || sedit::read_area_field(w,last,f)!=one)miss("the sum undone",sedit::area_sum(w,5,f));
     step_area_field(f,1,false,last);if(sedit::read_area_field(w,last,f)==one)miss("an area's own number");
     while(edit::undo.size()>at)undo_last();
     click(HTab,TabArea,now+=10000);choose_area(last);settle(now+=10000);if(!click(HMode,53,now+=10000) || m.area_tab!=1)miss("산출 on the area card",m.area_tab);shot(dir,L"47_area_yield");click(HMode,52,now+=10000);if(m.area_tab)miss("back to the neighbours");click(HTab,TabBase,now+=10000);}
    click_map(centre[5],now+=10000);click(HAct,ActPut,now+=10000);if(!m.put_pick)miss("무장 넣기 opens");shot(dir,L"47_put");
    unsigned b=0;POINT to{};for(const map_draw::ChipRect &r:map_draw::chip_rects)if(r.key>PlNumbers && r.key<PlNumbers+52 && r.hots && sedit::base_force(w,r.key-PlNumbers))for(const HotRect &t:*r.hots) {const POINT p{r.x+(t.x0+t.x1)/2,r.y+(t.y0+t.y1)/2};if(t.id==HChip && hit_test(p,RECT{0,0,W,H}).id==HChip) {b=r.key-PlNumbers;to=p;break;}}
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
static void near_checks(const std::wstring &dir,ULONGLONG &now) {   // te1222-32: the neighbour list the game keeps, shown and never changed
    const sedit::World w=game_world();const auto list=[&](unsigned b){return sedit::base_at(w,b)+sedit::BaseAdjacent;};
    std::vector<unsigned> four;for(unsigned a=1;a<=sedit::MaxArea && four.size()<4;++a)if(const unsigned b=sedit::area_at(w,a)?area_place_base(w,a):0u)if(sedit::city_number(b))four.push_back(b);
    if(four.size()<4) {miss("four cities");return;}
    uint8_t keep[4][sedit::BaseLinkMax];for(unsigned i=0;i<4;++i)memcpy(keep[i],list(four[i]),sedit::BaseLinkMax);
    list(four[0])[0]=static_cast<uint8_t>(four[1]);list(four[0])[1]=static_cast<uint8_t>(four[2]);list(four[1])[0]=static_cast<uint8_t>(four[0]);list(four[2])[0]=static_cast<uint8_t>(four[0]);list(four[2])[1]=static_cast<uint8_t>(four[3]);list(four[3])[0]=static_cast<uint8_t>(four[2]);
    const size_t steps=edit::undo.size();const unsigned a=base_area_of(w,four[0]);
    // te1222-37: city 0 - two places - city 1; city 2 has no way
    std::vector<unsigned> way={a};for(unsigned x=1;x<=sedit::MaxArea && way.size()<4;++x)if(sedit::area_at(w,x) && !sedit::area_castle(w,x) && sedit::area_kind_now(w,x)!=sedit::TerrainGate)way.push_back(x);
    way.push_back(base_area_of(w,four[1]));if(way.size()!=5) {miss("three places");return;}
    const unsigned two=base_area_of(w,four[2]);std::vector<unsigned> held=way;held.push_back(two);std::vector<std::array<uint8_t,0x11>> lines(held.size());
    const auto slots=[&](unsigned x){return sedit::area_at(w,x)+sedit::off::AreaAdjacent;};
    for(size_t i=0;i<held.size();++i) {memcpy(lines[i].data(),slots(held[i]),0x11);memset(slots(held[i]),0,0x11);}
    for(size_t i=0;i<way.size();++i) {uint16_t *s=reinterpret_cast<uint16_t *>(slots(way[i]));if(i)s[0]=static_cast<uint16_t>(way[i-1]);if(i+1<way.size())s[1]=static_cast<uint16_t>(way[i+1]);slots(way[i])[0x10]=0xFF;}
    set_tab(TabArea);choose_area(a);settle(now+=10000);shot(dir,L"70_area_links_button");
    click(HAct,ActBaseLinks,now+=10000);if(!m.near_page || row_values[LBaseLinks].size()!=2)miss("two neighbours, both shut",static_cast<long long>(row_values[LBaseLinks].size()));
    look(area_centre(w,a),46);settle(now+=10000);shot(dir,L"71_links");
    {const std::vector<NearMarch> all=near_marches(w,four[0]);
     if(all.size()!=2 || all[0].ways.size()!=1 || all[0].ways[0].areas.size()!=5 || !all[1].ways.empty() || !all[1].none.areas.empty())miss("one way over three places, one with none");}
    const auto drawn=[&]{map_draw::Scene s;map_draw::Heights hh;near_lines(w,s,hh);return s;};
    {const map_draw::Scene s=drawn();if(s.lines.size()!=1+2*4+2 || !s.fills.empty() || s.marks.size()!=3 || s.marks[0].pin!=editor_pins::Goal || s.marks[1].pin!=editor_pins::Blocked || s.marks[2].pin!=editor_pins::Start)miss("a thin line, four pieces of road, a red line; a banner, a broken one, the drum",static_cast<long long>(s.lines.size()));}
    click(HRow,LBaseLinks<<16|0u,now+=10000);if(m.near_goal!=four[1] || m.area!=a)miss("a press on the head chooses the bundle",m.near_goal);
    if(m.near_way || drawn().fills.empty())miss("the bundle alone, its places lit");
    settle(now+=10000);if(row_values[LBaseLinks].size()!=3)miss("the head opens its ways",static_cast<long long>(row_values[LBaseLinks].size()));
    click(HRow,LBaseLinks<<16|0u,now+=10000);settle(now+=10000);if(m.near_goal || row_values[LBaseLinks].size()!=2)miss("the head again shuts them",static_cast<long long>(row_values[LBaseLinks].size()));
    click(HRow,LBaseLinks<<16|0u,now+=10000);settle(now+=10000);
    click(HRow,LBaseLinks<<16|1u,now+=10000);if(m.near_goal!=four[1] || m.near_way!=1)miss("a press on a number chooses that way",m.near_way);
    settle(now+=10000);shot(dir,L"71b_way");if(drawn().fills.empty() || drawn().marks.size()!=2 || drawn().marks[0].pin!=editor_pins::Chosen)miss("the places of the way are lit");
    click(HRow,LBaseLinks<<16|1u,now+=10000);if(m.near_goal!=four[1] || m.near_way)miss("the number again: the whole bundle, still open");settle(now+=10000);
    click(HRow,LBaseLinks<<16|2u,now+=10000);settle(now+=10000);shot(dir,L"71c_no_way");
    push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.near_goal || !m.near_page)miss("Esc lets the way go first");
    {   // te1222-41: the place next to the start also joins the place before the goal, and the goal: several ways, one bundle, the short ones first
        uint16_t *p=reinterpret_cast<uint16_t *>(slots(way[1])),*q=reinterpret_cast<uint16_t *>(slots(way[3])),*z=reinterpret_cast<uint16_t *>(slots(way[4]));p[2]=static_cast<uint16_t>(way[3]);q[2]=static_cast<uint16_t>(way[1]);p[3]=static_cast<uint16_t>(way[4]);z[1]=static_cast<uint16_t>(way[1]);
        click(HRow,LBaseLinks<<16|0u,now+=10000);settle(now+=10000);shot(dir,L"71d_ways");click(HRow,LBaseLinks<<16|2u,now+=10000);settle(now+=10000);shot(dir,L"71e_second_way");if(m.near_goal!=four[1] || m.near_way!=2)miss("the second way",m.near_way);
        const std::vector<NearMarch> all=near_marches(w,four[0]);if(all.empty() || all[0].ways.size()!=2 || all[0].ways[0].areas.size()!=3 || all[0].ways[1].areas.size()!=4)miss("two ways, the short one first",all.empty()?-1:static_cast<long long>(all[0].ways.size()));
        look(area_centre(w,a),10);settle(now+=10000);shot(dir,L"71f_far");
        push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.near_way || m.near_goal!=four[1])miss("Esc: from the way to its bundle");
        push(EvKey,VK_ESCAPE);settle(now+=10000);shot(dir,L"71g_far_all");click(HRow,LBaseLinks<<16|0u,now+=10000);settle(now+=10000);
        p[2]=q[2]=p[3]=z[1]=0;push(EvKey,VK_ESCAPE);settle(now+=10000);
    }
    {   // te1222-50 거점 점령: the original's places within three areas, then the detachments of the mod by city
        look(area_centre(w,a),14);click(HAct,ActNearTake,now+=10000);settle(now+=10000);shot(dir,L"71h_take");look(area_centre(w,way[2]),9);settle(now+=10000);shot(dir,L"71l_take_map");
        if(!m.near_take || row_values[LBaseLinks].size()!=6)miss("three places, two cities",static_cast<long long>(row_values[LBaseLinks].size()));
        if(drawn().fills.empty() || drawn().marks.size()!=1 || drawn().marks[0].pin!=editor_pins::Start)miss("the places are lit");
        click(HRow,LBaseLinks<<16|3u,now+=10000);settle(now+=10000);shot(dir,L"71i_take_one");if(m.near_area!=way[3] || drawn().marks.size()!=2)miss("a place is chosen",m.near_area);
        click(HRow,LBaseLinks<<16|4u,now+=10000);settle(now+=10000);if(m.near_sect!=four[1] || m.near_area || row_values[LBaseLinks].size()!=4)miss("the detachments against that city",static_cast<long long>(row_values[LBaseLinks].size()));
        click(HRow,LBaseLinks<<16|2u,now+=10000);settle(now+=10000);shot(dir,L"71j_detachment");if(m.near_area!=way[3])miss("the place beside it",m.near_area);
        push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.near_area || !m.near_page)miss("Esc lets the place go first");
        click(HRow,LBaseLinks<<16|1u,now+=10000);settle(now+=10000);if(m.near_sect!=NearShut || row_values[LBaseLinks].size()!=3)miss("the head again shuts it",m.near_sect);
        click(HAct,ActNearMarch,now+=10000);settle(now+=10000);if(m.near_take || row_values[LBaseLinks].size()!=2)miss("back to the roads");
    }
    click(HRow,LBaseLinks<<16|1u,now+=10000);settle(now+=10000);
    click(HAct,ActNearGo,now+=10000);if(!m.near_page || m.near_goal || m.area!=two)miss("the button goes to that city",m.area);
    push(EvKey,VK_ESCAPE);settle(now+=10000);click(HAct,ActAreaNone,now+=10000);settle(now+=10000);shot(dir,L"71k_area_start");click(HAct,ActNearPage,now+=10000);settle(now+=10000);if(!m.near_page || m.area)miss("the button without an area");
    open_near(two);settle(now+=10000);
    if(edit::undo.size()!=steps)miss("looking changes nothing");
    push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.near_page || !m.area)miss("Esc closes the list");
    for(unsigned i=0;i<4;++i)memcpy(list(four[i]),keep[i],sedit::BaseLinkMax);
    for(size_t i=0;i<held.size();++i)memcpy(slots(held[i]),lines[i].data(),0x11);
    {   // siegepath1224-9 이웃 고치기: a press on the map or on a row turns the pair over, in both lists; undo brings the bytes back
        std::vector<uint8_t> before;const auto all_lists=[&]{std::vector<uint8_t> v;for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))if(sedit::base_at(w,b))v.insert(v.end(),list(b),list(b)+sedit::BaseLinkMax);return v;};
        memset(list(four[0]),0,sedit::BaseLinkMax);memset(list(four[3]),0,sedit::BaseLinkMax);list(four[0])[0]=static_cast<uint8_t>(four[1]);if(!sedit::base_links_now(w,four[1]).has(four[0])) {memset(list(four[1]),0,sedit::BaseLinkMax);list(four[1])[0]=static_cast<uint8_t>(four[0]);}
        before=all_lists();const auto has=[&](unsigned x,unsigned y){return sedit::base_links_now(w,x).has(y);};
        set_tab(TabArea);open_near(a);settle(now+=10000);click(HAct,ActNearEdit,now+=10000);settle(now+=10000);shot(dir,L"72_pairs");
        if(!m.near_edit || m.near_take || row_values[LBaseLinks].size()!=1)miss("one neighbour in the list",static_cast<long long>(row_values[LBaseLinks].size()));
        const auto press=[&](unsigned b){return area_press(w,area_centre(w,base_area_of(w,b)));};
        if(press(four[3])!=4 || !has(four[0],four[3]) || !has(four[3],four[0]) || edit::undo.size()!=steps+1 || m.area!=a || !m.near_edit)miss("a castle pressed on the map becomes a neighbour of the chosen one");
        settle(now+=10000);shot(dir,L"72b_pairs_new");if(row_values[LBaseLinks].size()!=2)miss("two neighbours",static_cast<long long>(row_values[LBaseLinks].size()));
        unsigned gate=0;for(unsigned x=1;x<=sedit::MaxArea && !gate;++x)if(sedit::area_at(w,x) && sedit::area_kind_now(w,x)==sedit::TerrainGate)gate=near_base(w,x);
        if(!gate)miss("a gate");else {const bool room=!sedit::base_links_now(w,gate).full();press(gate);if(room && (!has(four[0],gate) || !has(gate,four[0])))miss("a gate as well",gate);if(room)undo_last();}
        click(HRow,LBaseLinks<<16|0u,now+=10000);settle(now+=10000);shot(dir,L"72c_pairs_out");
        if(has(four[0],four[1]) || has(four[1],four[0]) || row_values[LBaseLinks].size()!=2)miss("a row takes the pair out, and stays to bring it back",static_cast<long long>(row_values[LBaseLinks].size()));
        click(HRow,LBaseLinks<<16|1u,now+=10000);settle(now+=10000);if(!has(four[0],four[1]) || !has(four[1],four[0]))miss("the row again brings it back");
        press(four[0]);if(edit::undo.size()!=steps+3)miss("the chosen one itself changes nothing",static_cast<long long>(edit::undo.size()));
        while(edit::undo.size()>steps)undo_last();if(all_lists()!=before)miss("undo: every list as it was");
        for(unsigned k=0;k<sedit::BaseLinkMax;++k)list(four[3])[k]=static_cast<uint8_t>(four[1]);
        press(four[3]);if(edit::undo.size()!=steps || has(four[0],four[3]))miss("ten already: refused");
        push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.near_edit || !m.near_page)miss("Esc: back to the roads");
        for(unsigned i=0;i<4;++i)memcpy(list(four[i]),keep[i],sedit::BaseLinkMax);
    }
    choose_area(0);set_tab(TabBase);settle(now+=10000);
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
    click(HAct,ActPresetSave,now+=10000);if(preset_files.size()!=1 || preset_files[0].n[sedit::PresetData]!=1 || preset_files[0].n[sedit::PresetScene]!=2 || preset_files[0].n[sedit::PresetGround]!=1)miss("the preset file",preset_files.empty()?-1:preset_files[0].n[0]*1000000ll+preset_files[0].n[1]*10000+preset_files[0].n[2]*100+preset_files[0].n[3]);
    while(edit::undo.size()>steps)undo_last();if(memcmp(p,p0.data(),0x1A0) || memcmp(q,q0.data(),0x1A0))miss("undone before the preset");
    settle(now+=10000);click(HRow,LPresets<<16,now+=10000);shot(dir,L"52_preset_open");click(HAct,ActPresetHere,now+=10000);
    if(!m.p_report || report.in.size()<4 || !report.out.empty())miss("what the preset did",static_cast<long long>(report.in.size()*100+report.out.size()));shot(dir,L"55_report");push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.p_report)miss("Esc closes the report");
    if(sedit::read_person_field(p,might)!=want || sedit::read_base_field(w,5,sedit::BaseFieldGold)==gold || place_of(w,q)!=place || sedit::field<uint8_t>(sedit::hex_at(w,cell),sedit::off::HexTerrain)==ground)miss("the preset is on",place_of(w,q));
    undo_last();if(edit::undo.size()!=steps || memcmp(p,p0.data(),0x1A0) || memcmp(q,q0.data(),0x1A0) || sedit::read_base_field(w,5,sedit::BaseFieldGold)!=gold || sedit::field<uint8_t>(sedit::hex_at(w,cell),sedit::off::HexTerrain)!=ground)miss("the preset undone at once",static_cast<long long>(edit::undo.size()));
    settle(now+=10000);click(HKindPick,sedit::PresetScene,now+=10000);click(HAct,ActPresetHere,now+=10000);click(HAct,ActReportClose,now+=10000);if(sedit::read_base_field(w,5,sedit::BaseFieldGold)!=gold || sedit::read_person_field(p,might)!=want)miss("only the kinds that are on");undo_last();m.p_kinds=(1u<<sedit::PresetKinds)-1;
    {   // baseid-94, te1222-31: a preset with a city that cannot stand here: nobody moves there, its land stays, and the page says why
        std::string text;sedit::Scenario s;const std::wstring at=preset_folder()+L"\\"+preset_files[0].file;if(!read_file(at,text) || !sedit::parse_scenario(text,s))miss("the preset file reads");
        const std::vector<sedit::Op> was_ops=s.edits.ops;const uint8_t land=sedit::field<uint8_t>(sedit::area_at(w,5),sedit::off::AreaHomeBase);
        s.edits.ops.push_back(sedit::base_stand_op(120,5));s.edits.ops.push_back(sedit::base_found_op(120,5,5));s.edits.ops.push_back(sedit::Op{sedit::OpKind::AreaBase,5,120,0});s.edits.ops.push_back(sedit::Op{sedit::OpKind::PersonMove,who,1,120});
        s.edits.ops.push_back(sedit::Op{sedit::OpKind::PersonMove,sedit::field<uint16_t>(sedit::force_at(w,sedit::base_force(w,5)),sedit::off::ForceRuler),1,1});
        write_file(at,sedit::serialize_scenario(s));list_presets();++rev;settle(now+=10000);
        const unsigned home=place_of(w,p);click(HAct,ActPresetHere,now+=10000);
        if(place_of(w,p)!=home || sedit::field<uint8_t>(sedit::area_at(w,5),sedit::off::AreaHomeBase)!=land)miss("nothing goes to a city that is not here",place_of(w,p));
        if(report.out.size()!=5 || !m.p_report_out)miss("five left out",static_cast<long long>(report.out.size()));shot(dir,L"56_report_out");
        click(HAct,ActReportIn,now+=10000);if(m.p_report_out)miss("the other list");click(HAct,ActReportClose,now+=10000);undo_last();if(edit::undo.size()!=steps)miss("one press",static_cast<long long>(edit::undo.size()));
        s.edits.ops=was_ops;write_file(at,sedit::serialize_scenario(s));list_presets();++rev;settle(now+=10000);
    }
    base_names={{1,190,L"반동탁 연합"},{2,194,L"군웅할거"},{3,200,L"관도 전투"},{4,208,L"적벽 대전"}};++rev;settle(now+=10000);click(HAct,ActPresetOther,now+=10000);shot(dir,L"53_preset_other");if(row_values[LPresetBase].size()!=4)miss("the scenarios to choose",static_cast<long long>(row_values[LPresetBase].size()));
    push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.p_other || m.p_file.empty())miss("Esc: back to the preset");
    click(HAct,ActPresetDelete,now+=10000);click(HAct,ActPresetDelete,now+=1000);if(!preset_files.empty())miss("the preset is gone",static_cast<long long>(preset_files.size()));
    // 찾기
    click(HName,(static_cast<unsigned>(TfSearch)<<8)|LFind,now+=10000);if(!m.hits || m.text_field!=TfSearch || m.text_list!=LFind)miss("찾기 opens",m.text_field);
    push(EvKey,VK_ESCAPE);settle(now+=10000);set_tab(TabBase);settle(now+=10000);push(EvKey,'F');settle(now+=10000);if(!m.hits || m.tab!=TabBase || m.text_field!=TfSearch || m.text_list!=LFind)miss("Ctrl+F",m.tab);
    for(wchar_t c:base_name(w,5))push(EvChar,c);settle(now+=10000);shot(dir,L"54_find");if(row_values[LFind].empty() || row_values[LFind][0]!=((1<<16)|5))miss("the city is found first",row_values[LFind].empty()?0:row_values[LFind][0]);
    push(EvNameCommit,VK_RETURN);settle(now+=10000);if(m.tab!=TabBase || m.base_detail!=5)miss("Enter goes there",m.base_detail);
    if(m.hits || surfaces[SurfHits].rev)miss("the answers close");click(HName,(static_cast<unsigned>(TfSearch)<<8)|LFind,now+=10000);end_text(true);search[LFind]=person_name(w,who);++rev;settle(now+=10000);
    {unsigned i=0;while(i<row_values[LFind].size() && row_values[LFind][i]!=static_cast<int>(who))++i;if(i>=row_values[LFind].size())miss("the officer is found",who);else find_go(i);++rev;settle(now+=10000);if(m.person!=static_cast<int>(who))miss("his page opens",m.person);}
    search[LFind].clear();close_person();choose_base(0);set_tab(TabBase);origin::ready=false;if(edit::undo.size()!=steps)miss("nothing left over",static_cast<long long>(edit::undo.size()));settle(now+=10000);
}
#include "scenario_editor_picture_checks.inl"   // audit1226-31
static void guest_page_for_presses(int what);   // scenario_editor_guest_page_checks.inl
#include "scenario_editor_press_checks.inl"
#include "scenario_editor_walk_checks.inl"
static void extra_package(bool on);static void tactic_package(bool on);   // scenario_editor_extra_round.inl, scenario_editor_tactic_round.inl
#include "scenario_editor_stress_checks.inl"
#include "scenario_editor_ground_checks.inl"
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
    {   // map1224-31: a colour and a label for every 주 that has a city; a press on its land opens it; the asked city goes where the map is pressed
        std::vector<unsigned> with;for(unsigned st=1;st<=sedit::MaxGeo;++st)if(const unsigned b=province_city_at(w,sedit::state_cities(w,st)))if(b<=Places)with.push_back(st);   // most cities of this world stand nowhere
        if(label_count()!=with.size())miss("a label for every 주",static_cast<long long>(label_count()));
        if(map_draw::shared_scene.fills.empty() || map_draw::shared_scene.fills.size()>20000)miss("the 주 on the map",static_cast<long long>(map_draw::shared_scene.fills.size()));
        const unsigned one=sedit::state_of(w,5);click_map(centre[5],now+=10000);
        if(m.tab!=TabGeo || m.geo!=sedit::state_geo(w,one))miss("the land opens its 주",m.geo);
        shot(dir,L"72b_province_on_map");
        const unsigned other=with[0]==one?with[1]:with[0],there=province_city_at(w,sedit::state_cities(w,other));const size_t was=edit::undo.size();
        look(centre[there],46);settle(now+=10000);click(HLabel,other<<8,now+=10000);if(m.geo!=sedit::state_geo(w,other))miss("the label opens its 주",m.geo);
        m.province_city=5;click_map(centre[there],now+=10000);
        if(sedit::state_of(w,5)!=other || edit::undo.size()!=was+1)miss("the city goes to the pressed 주",sedit::state_of(w,5));
        undo_last();if(sedit::state_of(w,5)!=one)miss("the 주 back",sedit::state_of(w,5));
        const auto look_of=[&](unsigned st) {m.geo=0;m.province_city=0;settle(now+=10000);uint64_t h=1469598103934665603ull;const auto add=[&](uint64_t v) {h=(h^v)*1099511628211ull;};
            for(const auto &f:map_draw::shared_scene.fills) {add(f.colour);add(static_cast<uint64_t>(f.corner[0].x*8));add(static_cast<uint64_t>(f.corner[0].z*8));}
            uint64_t p=0;for(const auto &c:map_draw::chips)if(c.key==(PlProvince|st))for(uint32_t v:*c.px)p=p*31+v;return std::pair<uint64_t,uint64_t>(h,p);};
        const Ink letters;const auto l0=look_of(other);province_move(w,5,other);const auto l1=look_of(other);undo_last();const auto l2=look_of(other);
        if(l1.first==l0.first || l1.second==l0.second || l2!=l0)miss("the map follows the move and its undo",other);
        m.geo=0;set_tab(TabForce);settle(now+=10000);if(label_count())miss("no label on another page",static_cast<long long>(label_count()));
        set_tab(TabGeo);m.geo=0;settle(now+=10000);
    }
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
#include "scenario_editor_people_press.inl"
#include "scenario_editor_make_press.inl"
#include "scenario_editor_shelf_checks.inl"   // artmix1226
#include "scenario_editor_reborn_checks.inl"   // audit1226-2
#include "scenario_editor_search_checks.inl"
static int only_part=0;   // bits: 1 the big table, 2 the people, 4 making and giving, 8 the map of treasures, 16 the rest; 0 = all of them, one after another
#include "scenario_editor_card_checks.inl"   // edui1227
#include "scenario_editor_officer_checks.inl"
#include "scenario_editor_guest_page_checks.inl"   // edui1227-34
#include "scenario_editor_recent_checks.inl"
#include "scenario_editor_face_view_checks.inl"
#include "scenario_editor_breath_view_checks.inl"
#include "scenario_editor_drag_checks.inl"
#include "scenario_editor_places_checks.inl"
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
    look(centre[5],36);settle(now+=10000);   // edui1227: 최근 편집 hangs at the top from the first change on
    // numbers: wheel, typing, several at once, one 되돌리기 each
    {const unsigned arg=(5u<<8)|sedit::BaseFieldTroops;const uint32_t was=sedit::read_base_field(w,5,sedit::BaseFieldTroops);POINT at{};
     if(!find_hot(HChip,arg,at))miss("the chosen city has its numbers");
     else {
        mouse(WM_MOUSEMOVE,at);mouse(WM_MOUSEWHEEL,at,120);settle(now+=10000);
        if(sedit::read_base_field(w,5,sedit::BaseFieldTroops)!=was+1000)miss("the wheel steps the troops",sedit::read_base_field(w,5,sedit::BaseFieldTroops));
        click(HChip,arg,now+=10000);if(m.text_field!=TfNum || !m.chip_edit || !surfaces[SurfPad].rev)miss("a press on a number starts typing",m.text_field);
        push(EvChar,L'4');push(EvChar,L'3');settle(now+=1000);shot(dir,L"03_number");
        type(L"210",now+=10000);if(sedit::read_base_field(w,5,sedit::BaseFieldTroops)!=43210 || m.chip_edit || surfaces[SurfPad].rev)miss("typed troops",sedit::read_base_field(w,5,sedit::BaseFieldTroops));
        std::vector<unsigned> seen;for(unsigned c=1;c<52;++c) {POINT p{};if(c!=5 && find_hot(HChip,(c<<8)|sedit::BaseFieldGold,p))seen.push_back(c);}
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
    look(centre[12],46);settle(now+=10000);
    // the owner from the city's page
    look(centre[5],46);settle(now+=10000);click_map(centre[5],now+=10000);click(HAct,ActOwnerPick,now+=10000);shot(dir,L"05_owner");   // in the middle: a smaller screen had it under the windows above
    {const unsigned to=sedit::base_force(w,5)==2?3u:2u;m.people_all=false;size_t i=0;for(;i<row_values[LForces].size();++i)if(row_values[LForces][i]==static_cast<int>(to))break;
     click(HRow,(LForces<<16)|static_cast<unsigned>(i),now+=10000);if(sedit::base_force(w,5)!=to || m.base_mode!=1){miss("a new owner",sedit::base_force(w,5));tell();}undo_last();}
    // an officer of the open city dragged onto another one's numbers
    click_map(centre[5],now+=10000);
    if(!row_values[LBaseOfficers].empty()) {
        const unsigned n=static_cast<unsigned>(row_values[LBaseOfficers][0]);POINT at{},to{};const unsigned b=city_beside(5,to);
        if(find_hot(HRow,LBaseOfficers<<16,at) && b) {
            mouse(WM_LBUTTONDOWN,at);edit_frame(now);over_map(centre[b]);edit_frame(now);settle(now);shot(dir,L"06_drag");mouse(WM_LBUTTONUP,to);settle(now+=10000);
            if(sedit::field<uint16_t>(sedit::person_num(w,n),sedit::off::PersonLocation)!=b)miss("an officer dropped on a city",sedit::field<uint16_t>(sedit::person_num(w,n),sedit::off::PersonLocation));
            undo_last();
        } else miss("an officer row and a city to drop on",b);
        if(find_hot(HRow,LBaseOfficers<<16,at)) {mouse(WM_LBUTTONDOWN,at);edit_frame(now);mouse(WM_LBUTTONUP,at);settle(now+=10000);if(m.person<0)miss("a press opens the officer");shot(dir,L"07_officer");}
    }
    push(EvKey,VK_ESCAPE);settle(now+=10000);if(m.person>=0)miss("Esc closes the officer");
    {   // 초상화 줄: a press opens him
        // edui1227-31: two rows of ten in the same columns, the rest row by row with the wheel; no arrows
        std::vector<HotRect> all;const auto read=[&]{all.clear();for(const HotRect &r:surfaces[SurfFaces].hots)if(r.id==HFace)all.push_back(r);};read();
        unsigned here=0;sedit::each_person(w,[&](unsigned,uint8_t *p) {const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);here+=st>=sedit::StRuler && st<=sedit::StCaptive && place_of(w,p)==5;});
        if(here<=20 || all.size()!=20)miss("two rows of portraits",static_cast<long long>(all.size()));
        else {
            for(size_t i=0;i<10;++i)if(all[i].x0!=all[i+10].x0 || all[i].y0!=all[0].y0 || all[i+10].y0!=all[10].y0 || all[i+10].y0<all[i].y1)miss("the rows stand in columns",static_cast<long long>(i));
            const unsigned second=all[10].arg;POINT at{};if(!find_hot(HFace,second,at))miss("a portrait of the second row");else {mouse(WM_MOUSEMOVE,at);mouse(WM_MOUSEWHEEL,at,static_cast<WPARAM>(-120));settle(now+=10000);read();if(all.empty() || all[0].arg!=second)miss("the wheel goes one row on",scroll[LFaces]);mouse(WM_MOUSEWHEEL,at,120);settle(now+=10000);}
        }
        const HotRect *f=nullptr;for(const HotRect &r:surfaces[SurfFaces].hots)if(r.id==HFace) {f=&r;break;}
        if(!f)miss("portraits of the open city");else {const unsigned n=f->arg;click(HFace,n,now+=10000);if(m.person!=static_cast<int>(n))miss("a portrait opens the officer",m.person);push(EvKey,VK_ESCAPE);settle(now+=10000);}
    }
    const auto part=[&](int bit) {return !only_part || (only_part&bit);};if(part(1))table_checks(dir,now);if(part(2)) {people_checks(dir,now);picture_checks(dir,now);shelf_checks(dir,now);reborn_checks();}if(part(4))make_checks(dir,now);if(part(8))search_checks(dir,now);if(part(32)){card_checks(dir,now);officer_checks(dir,now);guest_checks(dir,now);trait_order_checks(dir,now);sortie_checks(dir,now);}if(part(64))recent_checks(dir,now);if(part(128)) {face_view_checks(dir,now);breath_view_checks(dir,now);}if(part(256))drag_checks(dir,now);if(part(512))places_checks(dir,now);if(!part(16)) {back->Release();back=nullptr;return;}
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
    undo_last();click(HAct,ActGroundNatural,now+=10000);shot(dir,L"18_natural");ground_checks(dir,now,centre[12]);force_gate_checks(dir,now,13);
    // 자료
    over_map(centre[12]);click(HAct,ActMore,now+=10000);if(!surfaces[SurfMoreList].rev)miss("자료 opens");shot(dir,L"20_more");
    for(unsigned k=0;k<DataPages;++k) {
        if(!m.more_on)click(HAct,ActMore,now+=10000);
        click(HMore,k,now+=10000);const bool forms=data_pages[k].tab==TabFormation;if(ui_mode()!=(forms?ModeForm:ModeData) || m.more_on==forms)miss("자료 ▼ stays open while pages change",k);
        wchar_t name[32];swprintf(name,32,L"21_data%u",k);shot(dir,name);
    }
    click(HAct,ActMore,now+=10000);if(m.more_on)miss("자료 ▼ closes on its own button");
    set_tab(TabTrait);choose_trait_for_check();settle(now+=1000);shot(dir,L"24_holders_land");set_tab(TabTactic);m.tactic=1;over_map(centre[12]);settle(now+=1000);shot(dir,L"25_tactic_reach");
    click(HAct,ActDataClose,now+=10000);if(ui_mode()!=ModeGround)miss("닫기 goes back",ui_mode());
    click(HAct,ActSide,now+=10000);shot(dir,L"22_right");panel_right=false;
    siege_checks(dir,now);near_checks(dir,now);check_page_checks(dir,now);preset_checks(dir,now);feedback_checks(dir,now);
    {   // map1224-18: the start year moved far = the question in the middle; the two answers, Esc and 되돌리기
        const unsigned base=session::base_year,year=session::year;const size_t at=edit::undo.size();session::base_year=200;session::year=0;
        for(unsigned id=1;id<60;++id)if(uint8_t *p=sedit::person_num(w,id))sedit::field<uint16_t>(p,sedit::off::PersonDeath)=static_cast<uint16_t>(200+id);
        const auto type=[&](unsigned v) {num_active=true;num_target=v;step(0x303,1,false,0);num_active=false;settle(now+=1000);};
        type(205);if(m.year_ask || session::year!=205)miss("a few years need no question",session::year);type(200);
        type(240);if(m.year_ask!=240 || !surfaces[SurfAsk].rev || session::year!=200)miss("far asks",m.year_ask);shot(dir,L"27_year_ask_near");
        click(HAct,ActSide,now+=1000);if(!m.year_ask || panel_right)miss("nothing else is pressed under the question");
        click(HAct,ActYearStart,now+=1000);if(m.year_ask || session::year!=240 || sedit::shown_add_now())miss("시작 연도만",session::year);type(200);if(m.year_ask)click(HAct,ActYearStart,now+=1000);
        if(session::year!=200)miss("back to 200",session::year);
        type(1500);if(m.year_ask!=1500)miss("1500 asks",m.year_ask);shot(dir,L"28_year_ask_1500");{bool there=false;for(const HotRect &r:surfaces[SurfAsk].hots)there=there || (r.id==HAct && r.arg==ActYearStart);if(there)miss("1500 alone is refused");}
        push(EvKey,VK_ESCAPE);settle(now+=1000);if(m.year_ask || sedit::shown_add_now())miss("Esc leaves the year");
        type(1500);click(HAct,ActYearAll,now+=1000);if(session::year!=200 || sedit::shown_add_now()!=1300 || years::read()!=1300)miss("함께",sedit::shown_add_now());
        set_tab(TabInfo);settle(now+=1000);shot(dir,L"29_year_1500");
        const sedit::PersonField *fb=sedit::person_field(sedit::FieldYear+1);m.person=27;m.tab=TabPerson;m.page=0;settle(now+=1000);shot(dir,L"30_person_1500");
        {uint8_t *p=sedit::person_num(w,27);sedit::field<uint16_t>(p,sedit::off::PersonBirth)=180;num_active=true;num_target=1490;step(fb->id,1,false,about_of(AbPerson,27));num_active=false;
         if(sedit::field<uint16_t>(p,sedit::off::PersonBirth)!=190)miss("생년 1490 is kept as 190",sedit::field<uint16_t>(p,sedit::off::PersonBirth));}
        type(210);if(m.year_ask!=210)miss("a long way back asks too",m.year_ask);click(HAct,ActYearStart,now+=1000);if(sedit::shown_add_now()!=0 || session::year!=210)miss("back to the original's own years",session::year);
        while(edit::undo.size()>at)undo_last();if(sedit::shown_add_now())miss("되돌리기 takes the shown years back",sedit::shown_add_now());
        close_person();session::base_year=base;session::year=year;
    }
    session::blocked=true;++rev;settle(now+=10000);shot(dir,L"23_blocked");session::blocked=false;
    panel::reset();for(const Surface &f:surfaces)if(f.rev)miss("the end takes the pictures away");
    back->Release();back=nullptr;
}
static bool people_only;static unsigned people_part=31;static std::wstring people_dir;   // h.exe <fonts> <png> people: te1223's own pages alone
static uint64_t walk_from;static unsigned walk_seeds,walk_steps;static double walk_seconds;static int stress_size=-1;static int stress_full;
static void (*with_world)();   // edui1227-35: what else needs the drawn screen and the made-up world (scenario_editor_storage_checks.inl)
static void press_all() {   // one share of the pages (h.exe <fonts> <png> press <share> <shares>), or the mixed rows (walk)
    if(FAILED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&dev,nullptr,&ctx))) {miss("WARP device");return;}
    present_side::device=dev;present_side::context=ctx;const bool large=presses::layout_on && !GetEnvironmentVariableW(L"SEDIT_SMALL",nullptr,0);const bool widest=large && GetEnvironmentVariableW(L"SEDIT_BIG",nullptr,0);W=widest?2560:large?1920:1280;H=widest?1600:large?1080:720;   // SEDIT_SMALL, SEDIT_BIG: the pictures at the smallest and at the largest size
    
    bd=D3D11_TEXTURE2D_DESC();bd.Width=static_cast<UINT>(W);bd.Height=static_cast<UINT>(H);bd.MipLevels=bd.ArraySize=1;bd.Format=DXGI_FORMAT_B8G8R8A8_UNORM;bd.SampleDesc.Count=1;bd.BindFlags=D3D11_BIND_RENDER_TARGET;
    if(FAILED(dev->CreateTexture2D(&bd,nullptr,&back))) {miss("back buffer");return;}
    new_ui=true;base_state();make_map();session::base=1;session::title=L"반동탁 연합 편집 1";base_title=L"반동탁 연합";buffer_w=W;buffer_h=H;set_tab(TabBase);settle(100000);
    if(with_world) {with_world();back->Release();back=nullptr;return;}
    if(people_only) {ULONGLONG now=100000;if(people_part&32) {check_extra_round(people_dir);check_tactic_round(people_dir);}if(people_part&1)people_checks(people_dir,now);if(people_part&16)picture_checks(people_dir,now);if(people_part&2)make_checks(people_dir,now);if(people_part&4)search_checks(people_dir,now);if(people_part&8)shelf_checks(people_dir,now);}else if(walk_seeds && stress_size>=0)stress::run(walk_from,walk_seeds,walk_steps,walk_seconds,stress_size,stress_full);else if(walk_seeds)walks::run(walk_from,walk_seeds,walk_steps,walk_seconds);else presses::run();
    back->Release();back=nullptr;
}
static int only_size=-1;   // one of the three sizes (h.exe <fonts> <png> screen <size>): the script runs them side by side
static void check(const std::wstring &dir) {
    if(FAILED(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&dev,nullptr,&ctx))) {miss("WARP device");return;}
    present_side::device=dev;present_side::context=ctx;
    static const int sizes[3][2]={{1920,1080},{2560,1600},{1280,720}};
    for(int i=0;i<3;++i)if(only_size<0 || i==only_size)run(dir,sizes[i][0],sizes[i][1]);
    if(map_draw::retry.fails)miss("the border shaders");   // report1220-11 renamed map_draw::failed to retry (BuildRetry); 2026-12-21 te1221 harness follows
    new_ui=false;
}
}
static void (*tell_more)();
// The editor makes 새 세력 with the game's own function. There is no game here, so the call lands on the bare RVA; it answers 0 (refused), as the original does when it cannot. GA_33F140, called right after it, answers nothing. Random presses reach them (edui1228-30).
static LONG CALLBACK no_game(EXCEPTION_POINTERS *e) {
    CONTEXT &c=*e->ContextRecord;if(e->ExceptionRecord->ExceptionCode!=EXCEPTION_ACCESS_VIOLATION || (c.Rip!=static_cast<DWORD64>(GA(GA_2DA030)) && c.Rip!=static_cast<DWORD64>(GA(GA_33F140))))return EXCEPTION_CONTINUE_SEARCH;
    c.Rax=0;c.Rip=*reinterpret_cast<const DWORD64 *>(c.Rsp);c.Rsp+=8;return EXCEPTION_CONTINUE_EXECUTION;
}
static LONG WINAPI crash_site(EXCEPTION_POINTERS *e) {   // where it stopped, as offsets in the exe
    void *at[24]={};const USHORT n=RtlCaptureStackBackTrace(0,24,at,nullptr);const uint8_t *self=reinterpret_cast<const uint8_t *>(GetModuleHandleW(nullptr));
    printf("CRASH %08lX at %llX\n",e->ExceptionRecord->ExceptionCode,static_cast<unsigned long long>(static_cast<const uint8_t *>(e->ExceptionRecord->ExceptionAddress)-self));
    printf("at press %s id=%u arg=0x%X\n",screen::presses::now_page?screen::presses::now_page->name:"-",screen::presses::last_spot.id,screen::presses::last_spot.arg);screen::walks::tell_crash();if(tell_more)tell_more();
    for(unsigned i=0;i<200;++i) {const uint64_t v=reinterpret_cast<const uint64_t *>(e->ContextRecord->Rsp)[i]-reinterpret_cast<uint64_t>(self);if(v<0x400000)printf("  stack %llX\n",static_cast<unsigned long long>(v));}
    for(USHORT i=0;i<n;++i)printf("  %llX\n",static_cast<unsigned long long>(static_cast<const uint8_t *>(at[i])-self));
    return EXCEPTION_EXECUTE_HANDLER;
}
#include "scenario_share_round.inl"
#include "scenario_editor_storage_checks.inl"
#include "scenario_editor_names_checks.inl"   // edui1228-13
#include "scenario_editor_form_expect.inl"   // edui1228: FORM_EXPECT.md
#include "scenario_editor_form_flow.inl"   // edui1228-19
static bool page_dc(HDC d) {return d==panel::gfx::dc;}
static void ink_dot(HDC d,const wchar_t *t,int n,const RECT &r,UINT how) {
    using namespace panel;uint32_t h=2166136261u^how;const auto mix=[&](uint32_t v) {h=(h^v)*16777619u;};for(int i=0;n<0?t[i]!=0:i<n;++i)mix(t[i]);mix(GetTextColor(d));mix(static_cast<uint32_t>(r.right-r.left));
    for(unsigned f=0;f<gfx::FaceCount;++f)if(gfx::faces[f]==GetCurrentObject(d,OBJ_FONT))mix(f+1);
    const int x=(r.left+r.right)/2,y=(r.top+r.bottom)/2;if(gfx::bits && x>=0 && y>=0 && x<gfx::width && y<gfx::height && PtVisible(d,x,y))gfx::bits[static_cast<size_t>(y)*gfx::width+x]=0xFF000000u|h;
}
// The same words in the same colour and face over the same dots come out the same, so they are asked of Windows once and laid down again after that (edui1228-33: 19 of 20 are repeats).
// What stands under them is part of the question. SEDIT_INK_CHECK=1 draws the repeats too and counts those that come out otherwise (none may).
struct Inked {std::wstring words;uint32_t colour,face,size;UINT how;int w,h,left,top,wide,high,answer;double scale;std::vector<uint32_t> under,dots;};
static std::unordered_map<uint64_t,std::vector<Inked>> inked;static size_t ink_held,ink_asked,ink_repeats,ink_wrong;
// The first drawing of words, the quick way: a paragraph line by line (Windows lays each out several times), and one line without DT_END_ELLIPSIS, as gfx::text does when it has room.
// One in 16 is drawn the long way too and the dots are held against each other, SEDIT_INK_CHECK=1 does that for all; dots that differ end the run with 9.
static size_t quick_asked,quick_checked,quick_wrong;static bool size_of(HDC,const std::wstring &,int,SIZE &,std::vector<std::wstring> * =nullptr);
static int ink_first(HDC d,const std::wstring &words,RECT *r,UINT how,const std::vector<uint32_t> &under) {
    using namespace panel;const int n=static_cast<int>(words.size()),w=r->right-r->left,h=r->bottom-r->top;const auto slow=[&](UINT as) {RECT q=*r;return (DrawTextW)(d,words.c_str(),n,&q,as);};
    std::vector<std::wstring> pieces;SIZE z{};UINT whole=how;int answer=0;
    if(how==gfx::ParaFlags) {
        if(!size_of(d,words,w,z,&pieces) || z.cx>w || z.cy>h || pieces.empty())return slow(how);
        const int high=z.cy/static_cast<int>(pieces.size());answer=z.cy;
        for(size_t i=0;i<pieces.size();++i)if(!pieces[i].empty()) {RECT q{r->left,r->top+static_cast<int>(i)*high,r->right,r->bottom};(DrawTextW)(d,pieces[i].c_str(),static_cast<int>(pieces[i].size()),&q,DT_LEFT|DT_TOP|DT_SINGLELINE|DT_NOPREFIX);}
    } else {
        if(!(how&DT_SINGLELINE) || (how&DT_END_ELLIPSIS) || !GetTextExtentPoint32W(d,words.c_str(),n,&z) || z.cx>w)return slow(how);
        whole|=DT_END_ELLIPSIS;answer=slow(how);
    }
    static const bool check=GetEnvironmentVariableW(L"SEDIT_INK_CHECK",nullptr,0)!=0;
    if(check || quick_asked%16==0) {
        ++quick_checked;GdiFlush();const auto row=[&](int y) {return gfx::bits+static_cast<size_t>(r->top+y)*static_cast<size_t>(gfx::width)+r->left;};const size_t wide=static_cast<size_t>(w);
        std::vector<uint32_t> mine(wide*static_cast<size_t>(h));for(int y=0;y<h;++y) {memcpy(&mine[static_cast<size_t>(y)*wide],row(y),wide*4);memcpy(row(y),&under[static_cast<size_t>(y)*wide],wide*4);}
        const int want=slow(whole);GdiFlush();bool same=want==answer;for(int y=0;y<h && same;++y)same=!memcmp(&mine[static_cast<size_t>(y)*wide],row(y),wide*4);
        if(!same && ++quick_wrong<=5) {char u[400]={};WideCharToMultiByte(CP_UTF8,0,words.c_str(),std::min(n,120),u,399,nullptr,nullptr);printf("MISS dots of the quick drawing: %dx%d flags %X answer %d, Windows says %d \"%s\"\n",w,h,how,answer,want,u);}
    }
    ++quick_asked;return answer;
}
static int ink_again(HDC d,const wchar_t *t,int n,RECT *r,UINT how) {
    using namespace panel;const int x0=std::max<int>(r->left,0),y0=std::max<int>(r->top,0),x1=std::min<int>(r->right,gfx::width),y1=std::min<int>(r->bottom,gfx::height);uint32_t face=0;
    for(unsigned f=0;f<gfx::FaceCount;++f)if(gfx::faces[f] && gfx::faces[f]==GetCurrentObject(d,OBJ_FONT))face=f+1;
    if(!gfx::bits || !face || x0!=r->left || y0!=r->top || x1!=r->right || y1!=r->bottom || x1<=x0 || y1<=y0)return (DrawTextW)(d,t,n,r,how);   // cut by the edge of the page: always asked
    const int w=x1-x0,h=y1-y0;const auto row=[&](int y) {return gfx::bits+static_cast<size_t>(y0+y)*static_cast<size_t>(gfx::width)+x0;};
    GdiFlush();std::vector<uint32_t> under(static_cast<size_t>(w)*static_cast<size_t>(h));for(int y=0;y<h;++y)memcpy(&under[static_cast<size_t>(y)*static_cast<size_t>(w)],row(y),static_cast<size_t>(w)*4);
    const std::wstring words(t,n<0?wcslen(t):static_cast<size_t>(n));const uint32_t colour=GetTextColor(d);
    uint64_t key=1469598103934665603ull;const auto mix=[&](uint64_t v) {key=(key^v)*1099511628211ull;};for(const wchar_t c:words)mix(c);mix(colour);mix(face);mix(how);mix(static_cast<uint64_t>(w)<<32|static_cast<unsigned>(h));for(const uint32_t v:under)mix(v);
    ++ink_asked;
    for(const Inked &k:inked[key])if(k.words==words && k.colour==colour && k.face==face && k.how==how && k.w==w && k.h==h && k.scale==gfx::s && k.under==under) {
        ++ink_repeats;static const bool check=GetEnvironmentVariableW(L"SEDIT_INK_CHECK",nullptr,0)!=0;
        if(check) {(DrawTextW)(d,t,n,r,how);GdiFlush();std::vector<uint32_t> want=under;for(int y=0;y<k.high;++y)memcpy(&want[static_cast<size_t>(k.top+y)*static_cast<size_t>(w)+static_cast<size_t>(k.left)],&k.dots[static_cast<size_t>(y)*static_cast<size_t>(k.wide)],static_cast<size_t>(k.wide)*4);
            for(int y=0;y<h;++y)if(memcmp(&want[static_cast<size_t>(y)*static_cast<size_t>(w)],row(y),static_cast<size_t>(w)*4)) {++ink_wrong;break;}return k.answer;}
        for(int y=0;y<k.high;++y)memcpy(row(k.top+y)+k.left,&k.dots[static_cast<size_t>(y)*static_cast<size_t>(k.wide)],static_cast<size_t>(k.wide)*4);
        return k.answer;
    }
    const int answer=ink_first(d,words,r,how,under);GdiFlush();int l=w,top=h,right=0,low=0;
    for(int y=0;y<h;++y)for(int x=0;x<w;++x)if(row(y)[x]!=under[static_cast<size_t>(y)*static_cast<size_t>(w)+static_cast<size_t>(x)]) {l=std::min(l,x);right=std::max(right,x+1);top=std::min(top,y);low=y+1;}
    if(right<=l) {l=right=top=low=0;}
    Inked k{words,colour,face,0,how,w,h,l,top,right-l,low-top,answer,gfx::s,std::move(under),{}};for(int y=top;y<low;++y)k.dots.insert(k.dots.end(),row(y)+l,row(y)+right);
    ink_held+=(k.under.size()+k.dots.size())*4;if(ink_held>500u<<20) {inked.clear();ink_held=(k.under.size()+k.dots.size())*4;}
    inked[key].push_back(std::move(k));return answer;
}
// How large a paragraph gets, by the rules Windows itself breaks a line with (edui1228-33). It asks the kernel about the face again for each letter it might break behind: 3.6 ms a paragraph, and the
// name sweep asks for 6,600 different ones. Here the places of all letters of a line are asked for at once and the line is broken by them. Only plain Korean text (no Latin letter, none of the
// signs that reach over their own width), and where a break is in doubt (a word wider than the box, two signs in a row, a space at the end) it says so and Windows is asked.
// One in 16 answers is asked of Windows too, SEDIT_SIZE_CHECK=1 asks for all of them; one that comes out otherwise ends the run with 9.
static size_t size_asked,size_own,size_checked,size_wrong;
static bool size_of(HDC d,const std::wstring &text,int w,SIZE &z,std::vector<std::wstring> *pieces) {
    using namespace panel;static double scale;static int high[gfx::FaceCount];static std::unordered_map<std::wstring,std::vector<int>> ends[gfx::FaceCount];
    unsigned face=gfx::FaceCount;for(unsigned f=0;f<gfx::FaceCount;++f)if(gfx::faces[f] && gfx::faces[f]==GetCurrentObject(d,OBJ_FONT))face=f;
    if(face==gfx::FaceCount || w<=0 || text.empty() || wcscmp(gfx::face_name,gfx::Noto))return false;
    if(scale!=gfx::face_scale) {scale=gfx::face_scale;for(unsigned f=0;f<gfx::FaceCount;++f) {high[f]=0;ends[f].clear();}}
    if(!high[face]) {TEXTMETRICW tm{};if(!GetTextMetricsW(d,&tm))return false;high[face]=tm.tmHeight;}
    const auto own=[](wchar_t c) {return (c>=0xAC00 && c<=0xD7A3) || c==0x300C || c==0x300D || c==0xB7;};   // a letter that stands alone: a line may break on both its sides
    const auto shut=[](wchar_t c) {return c==L'.' || c==L',' || c==L':' || c==L'%' || c==L')' || c==0x300D || c==0xB7;};   // starts no line
    int most=0,lines=1;const std::wstring &t=text;const size_t n=t.size();std::vector<int> &e=ends[face][t];
    if(e.empty()) {
        for(const wchar_t c:t)if(!own(c) && !(c>=L'0' && c<=L'9') && !wcschr(L" .,:%+()",c)) {e.assign(1,-1);break;}   // -1: for Windows (a line break, a tab, anything not named here)
        if(e.empty()) {e.assign(n+1,0);SIZE all{};if(!GetTextExtentExPointW(d,t.c_str(),static_cast<int>(n),0,nullptr,e.data()+1,&all))e.assign(1,-1);}
    }
    if(e[0]<0)return false;
    size_t a=0,i=0;const auto cut=[&](size_t to) {most=std::max(most,e[to]-e[a]);if(pieces)pieces->push_back(t.substr(a,to-a));};
    while(i<n) {
        size_t j=i+1;if(t[i]!=L' ' && !own(t[i]))while(j<n && t[j]!=L' ' && !own(t[j]))++j;
        if(e[j]-e[a]<=w) {i=j;continue;}
        if(i==a)return false;
        if(t[i]==L' ') {if(i+1==n || t[i+1]==L' ')return false;cut(i);a=++i;++lines;continue;}   // the space it breaks at is gone
        if(shut(t[i])) {if(j-i>1 || i-1<=a || !own(t[i-1]) || shut(t[i-1]))return false;--i;}   // and takes the letter before it along
        cut(i);a=i;++lines;
    }
    cut(n);
    z=SIZE{most,lines*high[face]};return true;
}
static int size_again(HDC d,const wchar_t *t,int n,RECT *r,UINT how) {
    ++size_asked;SIZE z{};if(how!=(panel::gfx::ParaFlags|DT_CALCRECT) || !size_of(d,std::wstring(t,n<0?wcslen(t):static_cast<size_t>(n)),r->right-r->left,z))return (DrawTextW)(d,t,n,r,how);
    static const bool check=GetEnvironmentVariableW(L"SEDIT_SIZE_CHECK",nullptr,0)!=0;
    if(check || size_own%16==0) {RECT b=*r;const int high=(DrawTextW)(d,t,n,&b,how);++size_checked;
        if(b.left!=r->left || b.top!=r->top || b.right-b.left!=z.cx || b.bottom-b.top!=z.cy || high!=z.cy) {
            if(++size_wrong<=5) {char u[400]={};WideCharToMultiByte(CP_UTF8,0,t,std::min(n<0?static_cast<int>(wcslen(t)):n,120),u,399,nullptr,nullptr);printf("MISS size of a paragraph: %ldx%ld, Windows says %ldx%ld (%d) in %ld \"%s\"\n",z.cx,z.cy,b.right-b.left,b.bottom-b.top,high,r->right-r->left,u);}}}
    ++size_own;r->right=r->left+z.cx;r->bottom=r->top+z.cy;return z.cy;
}
static void size_told() {if(count_asked)fprintf(stderr,"  numbers in use: %zu counts, %zu of them the way before too, %zu otherwise\n",count_asked,count_looked,count_wrong);
    if(quick_asked)fprintf(stderr,"  first drawings: %zu the quick way, %zu of them drawn by Windows too, %zu otherwise\n",quick_asked,quick_checked,quick_wrong);
    if(size_asked)fprintf(stderr,"  sizes: %zu asked, %zu answered here, %zu of them asked of Windows too, %zu otherwise\n",size_asked,size_own,size_checked,size_wrong);if(size_wrong || quick_wrong || count_wrong) {fflush(nullptr);_exit(9);}}
// What the two quick ways rest on, at the edge: words in a box as wide as they are, one dot more and one less, at 100, 150 and 200 %, in our faces and in others (slanted, 맑은 고딕, Segoe UI).
static void check_quick_text(int size) {   // a scale for each of old 0, 1 and 2; -1 all three
    using namespace panel;const double was=gfx::s;unsigned looked=0,wrong=0,cut=0;SIZE z{};
    static const wchar_t *const words[]={L"거점을 고르세요",L"「점술」 효과 10%",L"AVA fj Lv10 → 다음",L"i",L"병력 12,000 / 30,000",L"가\t나",L"e\x0301 각 \xD83D\xDE00",L" 앞뒤 칸 ",L"이 개성의 무장이 대장인 부대는 정한 진형을 씁니다."};
    if(!gfx::ensure(1600,200)) {++total_misses;return;}
    const auto dots=[&](const std::wstring &t,RECT r,UINT how) {const size_t wide=static_cast<size_t>(std::min<LONG>(1600,r.right+40)),high=static_cast<size_t>(std::min<LONG>(200,r.bottom+30));for(size_t y=0;y<high;++y)memset(gfx::bits+y*1600u,0x30,wide*4);(DrawTextW)(gfx::dc,t.c_str(),static_cast<int>(t.size()),&r,how);GdiFlush();std::vector<uint32_t> o;o.reserve(wide*high);for(size_t y=0;y<high;++y)o.insert(o.end(),gfx::bits+y*1600u,gfx::bits+y*1600u+wide);return o;};
    for(int at=0;at<3;++at) {const double scale=1+at*.5;if(size>=0 && at!=size)continue;
        gfx::s=scale;gfx::make_faces();std::vector<HFONT> fonts(gfx::faces,gfx::faces+gfx::FaceCount),made;
        for(const wchar_t *name:{L"Noto Sans KR",L"맑은 고딕",L"Segoe UI"})for(const int slant:{0,1})made.push_back(CreateFontW(-static_cast<int>(16*scale),0,0,0,400,static_cast<DWORD>(slant),0,0,DEFAULT_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH|FF_SWISS,name));
        fonts.insert(fonts.end(),made.begin(),made.end());SetTextColor(gfx::dc,0xE0D0C0);
        for(const HFONT f:fonts)for(const wchar_t *one:words) {
            SelectObject(gfx::dc,f);const std::wstring t=one;GetTextExtentPoint32W(gfx::dc,t.c_str(),static_cast<int>(t.size()),&z);
            for(const int more:{-1,0,1,9})for(const UINT align:{UINT(DT_LEFT),UINT(DT_CENTER),UINT(DT_RIGHT)}) {
                const RECT r{20,20,20+z.cx+more,20+z.cy+6};const UINT how=align|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX;const bool same=dots(t,r,how|DT_END_ELLIPSIS)==dots(t,r,how);
                if(more<0) {cut+=!same;continue;}   // no room: gfx::text keeps the flag
                ++looked;if(!same && ++wrong<=5) {printf("MISS the dots without DT_END_ELLIPSIS: scale %.1f, %+d, \"%ls\"\n",scale,more,one);}
            }
        }
        SelectObject(gfx::dc,GetStockObject(SYSTEM_FONT));for(const HFONT f:made)DeleteObject(f);
        for(unsigned f=0;f<gfx::FaceCount;++f)for(const wchar_t *one:{L"이 개성의 무장이 대장인 부대는 「정한 진형」을 씁니다. 능력을 바꾸는 효과는 없습니다.",L"병력 12,000 이상 (30%)이면 받습니다.",L"가나다」」가 ·12) 라",L"둘\n줄",L"탭\t탭 가나다",L"e\x0301 각 \xD83D\xDE00 가나"}) {
            SelectObject(gfx::dc,gfx::faces[f]);const std::wstring t=one;
            for(int w=8;w<700;w+=7) {
                SIZE mine{};std::vector<std::wstring> pieces;if(!size_of(gfx::dc,t,w,mine,&pieces))continue;
                RECT q{0,0,w,0};(DrawTextW)(gfx::dc,t.c_str(),static_cast<int>(t.size()),&q,gfx::ParaFlags|DT_CALCRECT);++looked;
                if(q.right!=mine.cx || q.bottom!=mine.cy || t.find_first_of(L"\n\t\x0301")!=std::wstring::npos)if(++wrong<=5)printf("MISS a paragraph at the edge: scale %.1f face%u in %d\n",scale,f,w);
            }
        }
    }
    gfx::s=was;gfx::make_faces();if(!cut) {printf("MISS words without room come out the same: nothing was looked at\n");++wrong;}
    fprintf(stderr,"  quick text at the edges: %u looked at, %u otherwise\n",looked,wrong);total_misses+=wrong;if(wrong) {fflush(nullptr);_exit(9);}
}
// The count of the numbers in use with no folder, nothing in it, all 1,000, and names that are not ours; a folder in place of a file and an empty file are no pictures.
static void check_counts() {
    const std::wstring root=share::own_folder(),aside=root.substr(0,root.size()-1)+L"_aside";const bool had=MoveFileW(root.substr(0,root.size()-1).c_str(),aside.c_str())!=0;
    count_all=true;const size_t from=count_looked;const auto want=[](unsigned n,const char *what) {const unsigned got=share::numbers_used();if(got!=n) {printf("MISS the numbers in use, %s: %u, not %u\n",what,got,n);++total_misses;}};
    if(GetFileAttributesW(root.c_str())!=INVALID_FILE_ATTRIBUTES) {printf("MISS the folder of the player's faces cannot be put aside\n");++total_misses;return;}
    const unsigned book=share::numbers_used();std::vector<std::wstring> made;CreateDirectoryW(root.c_str(),nullptr);want(book,"an empty folder");
    const auto kind=[&](unsigned k) {return root+L"EDIT_KAO_"+share::part_letter[k]+L"\\";};const auto put=[&](const std::wstring &at,const char *text) {std::ofstream(at.c_str(),std::ios::binary)<<text;made.push_back(at);};
    for(unsigned k=0;k<3;++k)CreateDirectoryW(kind(k).c_str(),nullptr);
    want(book,"three empty folders");
    const auto free=[](unsigned v) {const auto b=share::book.at.find(sedit::FirstOwnFace+v);return b==share::book.at.end() || !share::arts.count(b->second);};unsigned n=book;
    const std::wstring l=kind(0)+L"EDIT_KAO_L_",m=kind(1)+L"EDIT_KAO_M_",s=kind(2)+L"EDIT_KAO_S_",z=L".s14.zp";
    put(l+L"0"+z,"x");n+=free(0);put(kind(0)+L"edit_kao_l_1.S14.ZP","x");n+=free(1);put(m+L"2"+z,"x");n+=free(2);put(s+L"999"+z,"x");n+=free(999);put(l+L"2"+z,"x");want(n,"names in both cases, one number in two folders");
    for(const wchar_t *no:{L"03",L"1000",L"70000",L"4294967300",L"-5",L"",L"5x",L" 6",L"６"})put(l+no+z,"x");
    put(l+L"7.s14","x");put(l+L"7.s14.zp.bak","x");put(l+L"7.s14.zpx","x");put(kind(0)+L"EDIT_KAO_M_8.s14.zp","x");put(kind(0)+L"desktop.ini","x");put(root+L"EDIT_KAO_L_9.s14.zp","x");want(n,"names that are not ours");
    put(l+L"10"+z,"");CreateDirectoryW((l+L"11"+z).c_str(),nullptr);want(n,"an empty file and a folder of that name");put(m+L"10"+z,"x");n+=free(10);want(n,"the empty file has a whole one beside it");
    share::book.at.emplace(sedit::FirstOwnFace+20u,0xFFFFFFF1u);want(n,"a number of the book without its picture");put(s+L"20"+z,"x");n+=free(20);want(n,"and with a file of the player's");
    RemoveDirectoryW((l+L"11"+z).c_str());for(unsigned v=0;v<1000;++v)put((v%3==0?l:v%3==1?m:s)+std::to_wstring(v)+z,"x");want(1000,"all of them");
    DeleteFileW((l+L"600"+z).c_str());want(1000-free(600),"one taken away since");
    {const auto b=share::book.at.find(sedit::FirstOwnFace+20u);if(b!=share::book.at.end() && b->second==0xFFFFFFF1u)share::book.at.erase(b);}
    for(const std::wstring &f:made)DeleteFileW(f.c_str());
    for(unsigned k=0;k<3;++k)RemoveDirectoryW(kind(k).c_str());
    if(!RemoveDirectoryW(root.c_str())) {printf("MISS the folder of the check is not empty\n");++total_misses;}
    if(had && !MoveFileW(aside.c_str(),root.substr(0,root.size()-1).c_str())) {printf("MISS the folder of the player's faces is not back\n");++total_misses;}
    count_all=false;fprintf(stderr,"  counts with folders of our own: %zu held against the way before\n",count_looked-from);
}
static void ink_told() {if(ink_asked)fprintf(stderr,"  letters: %zu asked, %zu laid down again, %zu otherwise, %zu MB\n",ink_asked,ink_repeats,ink_wrong,ink_held>>20);if(ink_wrong) {fflush(nullptr);_exit(9);}}
int wmain(int argc,wchar_t **argv) {
    atexit(ink_told);atexit(size_told);
    SetUnhandledExceptionFilter(&crash_site);AddVectoredExceptionHandler(1,&no_game);
    if(argc<3) {printf("usage: harness <fonts dir> <png dir>\n");return 2;}
    harness_fonts=argv[1];if(!harness_fonts.empty() && harness_fonts.back()!=L'\\')harness_fonts+=L'\\';
    panel::new_ui=false;   // the states of the old panel first
    const bool only_new=argc>3 && !wcscmp(argv[3],L"screen"),only_old=argc>3 && !wcscmp(argv[3],L"old");if(only_new && argc>4)screen::only_size=_wtoi(argv[4]);if(only_new && argc>5)screen::only_part=_wtoi(argv[5]);   // the old panel's states, or the new screen
    setvbuf(stdout,nullptr,_IONBF,0);
    InitializeCriticalSection(&edit_lock);share::prepare();tactic_art::on=true;tactic_art::face_on=true;CreateDirectoryW((game_folder()+L"\\AI_TacticsMod").c_str(),nullptr);   // map1224-62: the pictures of a tactic are files beside the exe
    crc_init();build_world();if(wchar_t v[4]{};GetEnvironmentVariableW(L"SEDIT_LONG_NAMES",v,4))for(unsigned k=1;k<=14;++k)if(uint8_t *f=sedit::formation_at(harness_world(),k)) {sedit::put_ship_text(f,sedit::TextShipName,L"여섯글자이름");sedit::put_ship_text(f,sedit::TextShipShort,L"여섯");}   // edui1228-13: every page with the longest names a player can write
    check_palette_order();check_geo_replay();
    // baseid-125: the pages used to see hooks that were always there. As in the game: 개성·진형 go in at the start, 규모별 상한 when its page is drawn.
    if(caps::raised() || posts::hooked() || limits::hooked()) {printf("MISS hooks stand before anyone asked for them\n");++total_misses;}
    caps::install();posts::install();
    if(!caps::raised() || !posts::hooked() || limits::hooked()) {printf("MISS hooks after the start\n");++total_misses;}
    const std::wstring dir=argv[2];CreateDirectoryW(dir.c_str(),nullptr);
    if(argc>5 && !wcscmp(argv[3],L"layout")) {screen::presses::layout_on=true;screen::presses::layout_dir=dir;}   // edui1227-30
    if(argc>5 && (!wcscmp(argv[3],L"press") || !wcscmp(argv[3],L"layout"))) {screen::presses::shard=static_cast<unsigned>(_wtoi(argv[4]));screen::presses::shards=static_cast<unsigned>(_wtoi(argv[5]));if(argc>6 && wcscmp(argv[6],L"-"))for(const wchar_t *c=argv[6];*c;++c)screen::presses::only+=static_cast<char>(*c);if(argc>7)screen::presses::from_page=static_cast<unsigned>(_wtoi(argv[7]));screen::press_all();printf("{\"misses\":%u}\n",total_misses);return total_misses?1:0;}
    if(argc>6 && !wcscmp(argv[3],L"round"))return round_trip::run(argv[4],argv[5],argv[6]);   // round <step> <game> <result file>
    if(argc>3 && !wcscmp(argv[3],L"people")) {screen::people_only=true;screen::people_dir=dir;if(argc>4)screen::people_part=static_cast<unsigned>(_wtoi(argv[4]));   // 1 people, 2 made and given, 4 what is found, 8 the pictures of scenarios; the sum of them
        {wchar_t at[MAX_PATH]{};if(GetEnvironmentVariableW(L"SEDIT_FACES",at,MAX_PATH)) {round_trip::start(at);const ULONGLONG from=GetTickCount64();panel::shelf::look();printf("  the first reading, with the bodies: %llu ms\n",GetTickCount64()-from);image=nullptr;share::next_entry=nullptr;}}   // artmix1226-5: the names of real scenarios need the game's own scenario files; the board keeps them
        screen::press_all();printf("{\"misses\":%u}\n",total_misses);return total_misses?1:0;}
    if(argc>9 && !wcscmp(argv[3],L"stress")) {screen::stress_size=std::min(2,std::max(0,_wtoi(argv[8])));screen::stress_full=_wtoi(argv[9]);}
    if(argc>7 && (!wcscmp(argv[3],L"walk") || !wcscmp(argv[3],L"stress"))) {screen::walk_from=_wcstoui64(argv[4],nullptr,10);screen::walk_seeds=static_cast<unsigned>(_wtoi(argv[5]));screen::walk_steps=static_cast<unsigned>(_wtoi(argv[6]));screen::walk_seconds=_wtof(argv[7]);{wchar_t v[40]{};GetEnvironmentVariableW(L"SEDIT_WALK_PAGES",v,40);for(const wchar_t *c=v;*c;++c)screen::presses::only+=static_cast<char>(*c);}screen::press_all();printf("{\"misses\":%u}\n",total_misses);return total_misses?1:0;}
    if(argc>3 && !wcscmp(argv[3],L"saving")) {tell_more=&storage::tell_crash;return argc>5?storage::saving(static_cast<unsigned>(_wtoi(argv[4])),static_cast<unsigned>(std::max(1,_wtoi(argv[5])))):storage::saving();}
    if(argc>5 && !wcscmp(argv[3],L"broken")) {tell_more=&storage::tell_crash;storage::from_=_wcstoui64(argv[4],nullptr,10);storage::rounds_=static_cast<unsigned>(_wtoi(argv[5]));screen::with_world=&storage::broken;screen::press_all();printf("{\"misses\":%u}\n",total_misses);return total_misses?1:0;}
    if(argc>4 && !wcscmp(argv[3],L"formexpect")) {screen::presses::layout_on=_wtoi(argv[4])!=0;screen::with_world=&formexpect::run;screen::press_all();printf("{\"misses\":%u}\n",total_misses);return total_misses?1:0;}   // edui1228: FORM_EXPECT.md
    if(argc>4 && !wcscmp(argv[3],L"names")) {screen::presses::layout_on=_wtoi(argv[4])!=0;screen::with_world=&names::run;screen::press_all();printf("{\"misses\":%u}\n",total_misses);return total_misses?1:0;}   // edui1228-13
    if(argc>4 && !wcscmp(argv[3],L"formflow")) {screen::presses::layout_on=_wtoi(argv[4])!=0;screen::with_world=&names::forms_run;screen::press_all();printf("{\"misses\":%u}\n",total_misses);return total_misses?1:0;}   // edui1228-19
    if(argc>3 && !wcscmp(argv[3],L"clip")) {screen::clip_checks();printf("{\"misses\":%u}\n",total_misses);return total_misses?1:0;}
    if(argc>3 && !wcscmp(argv[3],L"common")) {harness_alive=&base_alive;check_common_forms(harness_world());printf("{\"misses\":%u}\n",total_misses);return total_misses?1:0;}   // formrules1228
    if(argc>3 && !wcscmp(argv[3],L"forms")) {harness_alive=&base_alive;check_form_names(harness_world());printf("{\"misses\":%u}\n",total_misses);return total_misses?1:0;}   // edui1228: the formations alone, for the work on them
    if(argc>3 && !wcscmp(argv[3],L"places")) {check_base_change(dir);printf("{\"misses\":%u}\n",total_misses);return total_misses?1:0;}   // the places alone, for the work on them
    static const int sizes[3][2]={{2560,1600},{1920,1080},{1280,720}};
    unsigned index=0;
    const int old_size=only_old && argc>4?_wtoi(argv[4]):-1;const auto mine=[&](const int (&z)[2]) {return old_size<0 || &z==&sizes[old_size%3];};   // old <size>: the script runs the three side by side
    const std::string part=[&]{std::string s;if(only_old && argc>5)for(const wchar_t *c=argv[5];*c;++c)s+=static_cast<char>(*c);return s;}();   // old <size> <part of a name>: those pages alone, for the work on them
    if(!part.empty()) {for(const State &st:states)if(strstr(st.name,part.c_str()))for(const auto &z:sizes)if(mine(z))render(st,z[0],z[1],dir,index++);printf("{\"misses\":%u}\n",total_misses);return total_misses?1:0;}
    if(!only_new)for(const State &st:states) {
        for(const auto &z:sizes)if(mine(z))render(st,z[0],z[1],dir,index);
        ++index;
    }
    if(!only_new && old_size<=0) {check_number_entry(dir);check_kept_sizes();}
    const unsigned before_change=total_misses;if(!only_new && old_size<=0)check_base_change(dir);const unsigned change_misses=total_misses-before_change;
    if(!only_new)for(const auto &z:sizes)if(mine(z))sweep_names(z[0],z[1]);
    if(!only_new) {check_quick_text(old_size);if(old_size<0 || old_size==2)check_counts();}
    if(!only_old) {screen::check(dir);screen::check_save_round();}   // the load is the last: nothing of the screen is left as it was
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
