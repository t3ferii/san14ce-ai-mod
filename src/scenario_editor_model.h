#pragma once
// Scenario editor data model (SAN14_ScenarioEditor.dll, user 2026-12-02, docs/SCENARIO_EDITOR.md). No game calls here:
// the edit set (our own file, never an original file), its text form, and the rules that apply it to the world objects.
// Offsets are the runtime ones of San14Library/docs/orig/structs.md (not the 402-byte scenario file records).
// The DLL applies map-level ops on every load of an edited game and structural ops only on the new game, both right after
// the original read the body and before the original rebuild (331FE0) runs; tests/scenario_editor_fixture.cpp checks it.
#include <cmath>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <array>
#include <map>
#include <memory>
#include <string>
#include <tuple>
#include <vector>
namespace sedit {
// v5: officers are addressed by their number (person +0x10, 1..6000) everywhere (force ruler +0x10, governor +0x2E and corps leader +0x12
// hold numbers); the slot table +0x73A50 (0..1850) is only walked. Slot and number agree for 1..1000 only (tribe officers 5001.. are the
// v4 「?군」).
constexpr unsigned HexCount=48400,MapSide=220,MaxArea=500,MaxBase=61,MaxForce=51,MaxCorps=51,MaxPerson=1850,MaxPersonNumber=6000,MaxBuilding=3000;
constexpr unsigned FirstGate=52,FirstFacility=62,FirstUnitLocation=62,FirstAreaLocation=562;
// baseid-42 (user 2026-12-18 「66칸 나눠 쓰기로 진행해」): the numbers 62..127 are shared by new gates (from 62 up) and new cities (from 127 down). A
// new city's object is the DLL's (native_base_create.inl); extra_city gives it from the moment the edits name it, in use or not (+0x69).
constexpr unsigned LastCity=127;
inline uint8_t *(*extra_city)(unsigned)=nullptr;
inline bool new_city(unsigned b) {return b>MaxBase && b<=LastCity && extra_city && extra_city(b);}
inline bool city_number(unsigned b) {return (b>=1 && b<FirstGate) || new_city(b);}
inline bool land_base(unsigned b) {return (b>=1 && b<=MaxBase) || new_city(b);}   // what the structural rules know: cities and original gates (a new gate follows its city)
inline unsigned next_base(unsigned b) {do ++b;while(b>MaxBase && b<=LastCity && !new_city(b));return b;}   // for(b=1;b<=LastCity;b=next_base(b))
inline unsigned next_city(unsigned b) {do ++b;while(b<=LastCity && !city_number(b));return b;}
constexpr unsigned FreeStatus=5,FreePost=73,DeadStatus=9,EmptyRank=9,EmptyFavor=50,SelfFavor=100,EmptyDurability=1000;
constexpr unsigned FirstTribeForce=46,LastTribeForce=50,FirstTribeCity=47,LastTribeCity=51;   // rules_time.md 71 (0x2E..0x32); cities 오환..남만
enum Status : uint8_t {StRuler=1,StViceroy=2,StGovernor=3,StPlain=4,StFree=5,StCaptive=6,StHidden=7,StUnfound=8,StDead=9};
namespace off {
// world root (structs.md section 2): pointer tables, 8 bytes per id
constexpr unsigned CityTable=0xDD38,GateTable=0xDED8,ForceTable=0xDF30,CorpsTable=0xE0D0,HexTable=0xE270,AreaTable=0x6CAF0,
    BuildingTable=0x6DA98,PersonTable=0x73A50,ArmyTable=0x7E838,ScenarioId=0xDC1C,TraitTable=0x7DD18,TacticTable=0x774D0,   // v4: name at +0x10
    TreasureTable=0x77B18,FormationTable=0x77428,PolicyTable=0x78D50,WorldData=0x871E8;   // v6
constexpr unsigned PersonNumbers=0x158;   // number -> person (refilled by the original rebuild 331FE0, so not valid in the load hooks)
constexpr unsigned HexTerrain=0x10,HexArea=0x12,HexOwner=0x14,HexFacility=0x1A;
// local378: AreaInitBase +0x34 = 도시권 (scenario initial home base). The new-game rebuild 332DB0 copies it into +0x35 through 242340, so an
// AreaBase edit writes both (San14Library structs.md area +0x34, 2026-12-03; local377 run: 9 areas with only +0x35 written reverted).
constexpr unsigned AreaInitBase=0x34;
constexpr unsigned AreaName=0x10,AreaHomeBase=0x35,AreaCenter=0x3A,AreaAdjacent=0x56,AreaAdjMask=0x66,AreaInitialForce=0x6A,AreaTiles=0x76;
constexpr unsigned AreaPopulation=0x52,AreaSecurity=0x54;   // v8: u16 인구 0..60000, u8 치안 0..100 (San14Library structs.md 3.6, rules_domestic 4.2/4.3)
constexpr unsigned BaseName=0x12,BaseGovernor=0x2E,BaseCorps=0x30,BaseGold=0x34,BaseFood=0x38,BaseTroops=0x3C,BaseWounded=0x40,BaseMorale=0x44,
    BaseDurabilityCap=0x46,GateNumber=0x10;
// v6 treasure (runtime, CItemData stride 0x80; San14Library structs.md 3.19, original setter 325F80): name u16[7] +0x10 and its copy +0x1E,
// kind +0x44, ability +0x45, value +0x46, effect +0x47, effect value +0x48, worth +0x49, owner officer u16 +0x4A, location (area) u16 +0x4C,
// state +0x50 (1 held by an officer, 2 hidden in an area, 0 not appeared, 3..6 others), picture +0x51.
constexpr unsigned TreasureName=0x10,TreasureNameCopy=0x1E,TreasureNameChars=6,TreasureKind=0x44,TreasureOwner=0x4A,TreasureLocation=0x4C,
    TreasureState=0x50,TreasurePicture=0x51;
// v6 scenario info (CWorldData, 339CF0): name u16[9] +0x10, start date +0x2E and current date +0x34 (u16 year, u8 month, u8 day, u8 hour).
constexpr unsigned WorldName=0x10,WorldNameChars=8,WorldStartYear=0x2E,WorldNowYear=0x34;
// local379: +0x3A u8 = the player's force number (330B90 reads the force table with it; 44CBE0 caches its id at the game start).
constexpr unsigned WorldPlayerForce=0x3A;
constexpr unsigned BuildingCell=0x10,BuildingType=0x12,BuildingOwner=0x13,BuildingDurability=0x14;
constexpr unsigned ForceRuler=0x10,ForceFriendBase=0x13,ForceRank=0x47,ForceKingdom=0x48,ForceColor=0x49,ForceAdvisor=0x52,
    ForceAllianceBase=0xEA,ForceBooks=0x120;
constexpr unsigned CorpsForce=0x10,CorpsOrder=0x11,CorpsLeader=0x12;
constexpr unsigned PersonNumber=0x10,PersonSurname=0x12,PersonGiven=0x20,PersonAppear=0xAA,PersonBirth=0xAC,PersonDeath=0xAE,PersonClan=0xB2,
    PersonFather=0xB4,PersonMother=0xB6,PersonSpouse=0xBA,PersonSworn=0xBC,PersonLikes=0xC0,PersonHates=0xD0,PersonCorps=0xE0,PersonHome=0xE2,
    PersonLocation=0xE4,PersonStatus=0xE6,PersonPost=0xE7,PersonLoyalty=0xE8,PersonTraits=0x118,
    PersonMeritRank=0x1BC,PersonMerit=0x1BE,PersonMeritTroops=0x1C2,PersonMeritArea=0x1C3;
// v5 trait (runtime, 23C500 reads the scenario / save copy into these; 2404F0 the common data): name u16[6] +0x10, condition k u8 at
// +0xA4+8k with its value i32 at +0xA8+8k, self-include s16 +0xB4 (common data only), effect k id u8 +0xB6+4k, value s16 +0xB8+4k.
constexpr unsigned TraitName=0x10,TraitNameChars=5,TraitCond=0xA4,TraitSelf=0xB4,TraitEffect=0xB6;
constexpr unsigned TraitDesc=0x3C,TraitDescChars=50;   // v7: in-game description (fixdata table 22 +0x2C, 51 units with the terminator; common data)
// v5 tactic (common data, 241530): effect kind u8[2] +0x62, range +0x64, power 1 +0x66, power 2 +0x68, ability +0x6A, formation mask u32
// +0x6C (plain only). The values also sit encoded in a 10-entry u32 vector (begin +0x70, end +0x78); the getters 16E4C0..16E670 read it.
constexpr unsigned TacticKind=0x62,TacticRange=0x64,TacticPower1=0x66,TacticPower2=0x68,TacticAbility=0x6A,TacticMask=0x6C,TacticCodes=0x70;
constexpr unsigned ArmyCell=0x2A;
}
// ---- terrain (ids 1..24, runtime hex +0x10). The brush list is the 부동산 개발 picker (native_terrain_edit_ui.inl picker_entries).
// colours are written as byte triples so the address checker never reads them as original RVAs
constexpr uint32_t rgb24(unsigned r,unsigned g,unsigned b) {return (r<<16)|(g<<8)|b;}
struct TerrainInfo {const wchar_t *name;uint32_t rgb;};
inline const TerrainInfo &terrain_info(unsigned id) {
    static const TerrainInfo table[31]={
        {L"없음",rgb24(0x1A,0x1D,0x1F)},{L"평지",rgb24(0xA9,0xB5,0x7E)},{L"가도",rgb24(0xD2,0xC0,0x8F)},{L"모래",rgb24(0xDC,0xCB,0x98)},{L"습지",rgb24(0x7F,0x9C,0x88)},{L"숲",rgb24(0x55,0x80,0x4F)},
        {L"밀림",rgb24(0x3B,0x6A,0x44)},{L"독늪",rgb24(0x66,0x74,0x54)},{L"저산",rgb24(0xA4,0x8B,0x69)},{L"중산",rgb24(0x8C,0x71,0x58)},{L"고산",rgb24(0x73,0x5B,0x4A)},{L"산길",rgb24(0xBB,0xA2,0x7E)},
        {L"여울",rgb24(0x93,0xBC,0xC4)},{L"강",rgb24(0x5F,0x98,0xAE)},{L"대하",rgb24(0x3F,0x73,0x92)},{L"마을",rgb24(0xCD,0xA7,0x6E)},{L"도시",rgb24(0xB9,0x50,0x3A)},{L"관문",rgb24(0x8A,0x6F,0xA8)},
        {L"항",rgb24(0x6E,0x8F,0xB0)},{L"험산",rgb24(0x5B,0x4B,0x42)},{L"절벽",rgb24(0x42,0x38,0x33)},{L"급류",rgb24(0x4C,0x88,0xA6)},{L"통행불가",rgb24(0x2B,0x2F,0x31)},{L"통행불가",rgb24(0x2B,0x2F,0x31)},
        {L"격류",rgb24(0x2F,0x65,0x84)},{L"없음",rgb24(0x1A,0x1D,0x1F)},{L"없음",rgb24(0x1A,0x1D,0x1F)},{L"없음",rgb24(0x1A,0x1D,0x1F)},{L"없음",rgb24(0x1A,0x1D,0x1F)},{L"없음",rgb24(0x1A,0x1D,0x1F)},{L"없음",rgb24(0x1A,0x1D,0x1F)}};
    return table[id<31?id:0];
}
// Same rule as terrain_edit::allowed (부동산 개발): towns, cities, gates, ports and the closed tiles are never painted or painted over.
inline bool paintable_terrain(unsigned id) {return (id>=1 && id<=14) || (id>=19 && id<=21) || id==24;}
// te1221 round 1 (user 「이동불가 타일이 아직도 편집이 안되는 문제」): the brush may paint over 통행불가 22·23 too (it never paints them: no
// picture). Impassable = cost 0 (19 험산, 20 절벽, 21 급류, 22, 23; San14Library rules_movement.md): such cells have no area (structs.md
// +0x12), so a cell painted passable takes the area of its neighbours (nearest_area, the DLL's live_cell and the HexArea op below).
inline bool repaintable_terrain(unsigned id) {return paintable_terrain(id) || id==22 || id==23;}
inline bool impassable_terrain(unsigned id) {return id>=19 && id<=23;}
constexpr uint32_t TerrainOptionPadsOff=1;
struct BrushGroup {const wchar_t *name;unsigned ids[3];};
inline const BrushGroup *brush_groups(unsigned &count) {
    static const BrushGroup groups[]={
        {L"평지류",{1,2,3}},{L"습지",{4,7,0}},{L"숲",{5,6,0}},{L"산",{8,9,10}},{L"험지",{11,19,20}},{L"물",{12,13,14}},{L"급류",{21,24,0}}};
    count=static_cast<unsigned>(sizeof(groups)/sizeof(groups[0]));return groups;
}
// ---- hex geometry (flat-top, column offset: even columns sit half a cell lower; rules_movement.md, 2A9A80)
inline unsigned hex_neighbors(unsigned hex,unsigned out[6]) {
    if(hex>=HexCount)return 0;
    const int x=static_cast<int>(hex%MapSide),y=static_cast<int>(hex/MapSide);
    static const int even[6][2]={{0,-1},{1,0},{1,1},{0,1},{-1,1},{-1,0}},odd[6][2]={{0,-1},{1,-1},{1,0},{0,1},{-1,0},{-1,-1}};
    const int (*d)[2]=(x&1)?odd:even;unsigned n=0;
    for(unsigned i=0;i<6;++i) {
        int nx=x+d[i][0],ny=y+d[i][1];
        if(nx>=0 && ny>=0 && nx<static_cast<int>(MapSide) && ny<static_cast<int>(MapSide))out[n++]=static_cast<unsigned>(ny*static_cast<int>(MapSide)+nx);
    }
    return n;
}
// Cells within `radius` steps of `hex` (radius 0..6), centre first, ring by ring; `rings` (optional) gets each cell's ring.
inline std::vector<unsigned> hex_disc(unsigned hex,unsigned radius,std::vector<unsigned> *rings=nullptr) {
    std::vector<unsigned> out;if(hex>=HexCount)return out;
    out.push_back(hex);if(rings)rings->assign(1,0);size_t begin=0;
    for(unsigned r=0;r<radius && r<6;++r) {
        size_t end=out.size();
        for(size_t i=begin;i<end;++i) {
            unsigned n[6];unsigned c=hex_neighbors(out[i],n);
            for(unsigned k=0;k<c;++k) {bool seen=false;for(unsigned v:out)if(v==n[k]){seen=true;break;}if(!seen){out.push_back(n[k]);if(rings)rings->push_back(r+1);}}
        }
        begin=end;
    }
    return out;
}
// Hex steps between two cells (column-offset layout of hex_neighbors -> cube coordinates).
inline unsigned hex_distance(unsigned a,unsigned b) {
    auto cube=[](unsigned h,int &x,int &z) {const int c=static_cast<int>(h%MapSide),r=static_cast<int>(h/MapSide);x=c;z=r-(c+(c&1))/2;};
    int ax,az,bx,bz;cube(a,ax,az);cube(b,bx,bz);
    const int dx=ax-bx,dz=az-bz,dy=-dx-dz;
    return static_cast<unsigned>((abs(dx)+abs(dy)+abs(dz))/2);
}
// te1221 round 2 (원작 지형 붙이기): the cell `hex` moved by the step from `from` to `to` (a translation of the hex lattice, so a pasted group
// keeps its shape whatever the columns' parity); HexCount when it leaves the map.
inline unsigned hex_translate(unsigned hex,unsigned from,unsigned to) {
    if(hex>=HexCount || from>=HexCount || to>=HexCount)return HexCount;
    auto cube=[](unsigned h,int &x,int &z) {const int c=static_cast<int>(h%MapSide),r=static_cast<int>(h/MapSide);x=c;z=r-(c+(c&1))/2;};
    int hx,hz,fx,fz,tx,tz;cube(hex,hx,hz);cube(from,fx,fz);cube(to,tx,tz);
    const int x=hx+tx-fx,z=hz+tz-fz,r=z+(x+(x&1))/2;
    if(x<0 || r<0 || x>=static_cast<int>(MapSide) || r>=static_cast<int>(MapSide))return HexCount;
    return static_cast<unsigned>(r*static_cast<int>(MapSide)+x);
}
// ---- officer fields (v4, user 2026-12-02 「무장편집 무장개성편집등 그런게 내가 첨부했던 에디터수준으로」). Runtime person object offsets of
// San14Library/docs/orig/structs.md (person table): 충성 +0xE8, 상성 +0xBE (0..149), 능력 +0xEC..+0xF0, 성장여유 +0xF2[5], 개성 u16[9]
// +0x118 (0 = empty; the original reads 5 slots, the traits9 feature 9), 전법 u8[10] +0x130 (0 = empty, ids of the +0x774D0 table).
// v5: 등장 +0xAA, 생년 +0xAC, 졸년 +0xAE (u16 years, any status, also for the dead and the not yet appeared).
// v6 (user 2026-12-03 「무장의 진형도」「시정」): 진형 u32 +0x12C (bit i = formation i), 주의 +0x14C (0..6), 정책 +0x14D, 정책 Lv u16 +0x182
// (offsets agree with the reference editor's memschema: record +0x40/+0x60/+0x61/+0x96, record = object +0xEC).
struct PersonField {uint8_t id;const wchar_t *label;uint16_t offset;uint8_t size;uint32_t min,max;};
constexpr unsigned FieldStat=0,FieldLoyalty=5,FieldAffinity=6,FieldTrait=10,FieldTactic=20,FieldYear=30,TraitSlots=9,TacticSlots=10,MaxTrait=355,MaxTactic=200;
constexpr unsigned FieldFormation=40,FieldPrinciple=41,FieldPolicy=42,FieldPolicyLevel=43,MaxFormation=20,MaxPolicy=120,FormationMaskMax=(1u<<22)-2;
constexpr unsigned FirstFreeTrait=257,YearMin=100,YearMax=500;
// v11 (user 2026-12-04 「무장들 거점 태수 우선 설정이나 무장들 관직도 군주 작위따라서 부여할 수 있으면 좋겠어」): 44 관직 +0xE7 (post table
// world +0x784F8, 1..255, 73 = 없음), 45 【태수우선】 = bit 0 of +0x160 (size 0 = that bit only; bit 1 belongs to other original code).
// The original governor order 255A10: 군주 -> 도독 -> 태수우선 -> 관직 -> 임관 연도 (docs/NATIVE_FUNCTIONS.md, local362).
constexpr unsigned FieldPost=44,FieldGovernorFirst=45,MaxPost=255,PersonFlags=0x160,
    FieldMeritRank=46,FieldMerit=47,FieldMeritTroops=48,FieldMeritArea=49,MeritRankMax=6,MeritBias=1000,MeritEncodedMax=13000,MeritBonusMax=3,
    FieldInner=50,InnerFields=12,InnerBias=20;
// v12 post values (PostSet): 0 지휘병사 (plain +0x34 u16), 1..4 통솔·무력·지력·정치 가산 (plain +0x38.. u8)
// local403 (user 2026-12-06 「관직탭에서 봉록도 수정할 수 있게」, 「봉록 그 무장이 매달 지급하는 월급 아니야?」): field 5 봉록 = plain +0x36 u8
// (no vector entry). It is the monthly salary: 2B6D90(officer) = +0x36 x 10 (1A4D1D4) less the facility effect 12 and trait 0x2E %,
// and the monthly pass 2DF350 pays it from the base gold (vt+0x90) officer by officer (gold - salary; an officer the gold no longer
// covers goes to the unpaid list). San14Library rules_people.md calls it a troop allotment; that reading is wrong (2DF350 compares
// it with the gold).
constexpr unsigned PostFields=6,PostFieldTroops=0,PostFieldSalary=5,PostTroopsMax=60000,PostStatMax=100,PostSalaryMax=255,PostTroops=0x34,PostSalary=0x36,PostStats=0x38,PostCodes=0x40;
inline uint32_t post_field_max(unsigned f) {return f==PostFieldTroops?PostTroopsMax:f==PostFieldSalary?PostSalaryMax:f<PostFields?PostStatMax:0;}
// v8 (user 2026-12-03 「능력치 통무지정매도 200상한 뚫는 모드 … 편집기에서도 200상한 뚫게해줘」): an op may hold 1..200 for the five
// abilities; the value written is clamped to the live cap. 120 = the editor's cap without the mod; 200 while the modpack stats200
// patch is in the image (the DLL reads the ability read clamp, the stats200 row `mov edx,200`, at session start and before a replay).
// The same cap at edit time and at replay keeps the verify expectations equal; growth room stays 0 above 100.
constexpr unsigned StatCapBase=120,StatCapWide=200;
inline unsigned &live_stat_cap() {static unsigned cap=StatCapBase;return cap;}
inline const PersonField *person_field(unsigned id) {
    static const PersonField table[]={
        {0,L"통솔",0xEC,1,1,StatCapWide},{1,L"무력",0xED,1,1,StatCapWide},{2,L"지력",0xEE,1,1,StatCapWide},{3,L"정치",0xEF,1,1,StatCapWide},{4,L"매력",0xF0,1,1,StatCapWide},
        {5,L"충성",0xE8,1,0,255},   // local407 (user 2026-12-06 「충성도 상한을 255까지 해줘」): the whole byte
        {6,L"상성",0xBE,1,0,149},
        {10,L"개성 1",0x118,2,0,MaxTrait},{11,L"개성 2",0x11A,2,0,MaxTrait},{12,L"개성 3",0x11C,2,0,MaxTrait},{13,L"개성 4",0x11E,2,0,MaxTrait},
        {14,L"개성 5",0x120,2,0,MaxTrait},{15,L"개성 6",0x122,2,0,MaxTrait},{16,L"개성 7",0x124,2,0,MaxTrait},{17,L"개성 8",0x126,2,0,MaxTrait},
        {18,L"개성 9",0x128,2,0,MaxTrait},
        {20,L"전법 1",0x130,1,0,MaxTactic},{21,L"전법 2",0x131,1,0,MaxTactic},{22,L"전법 3",0x132,1,0,MaxTactic},{23,L"전법 4",0x133,1,0,MaxTactic},
        {24,L"전법 5",0x134,1,0,MaxTactic},{25,L"전법 6",0x135,1,0,MaxTactic},{26,L"전법 7",0x136,1,0,MaxTactic},{27,L"전법 8",0x137,1,0,MaxTactic},
        {28,L"전법 9",0x138,1,0,MaxTactic},{29,L"전법 10",0x139,1,0,MaxTactic},
        {30,L"등장",0xAA,2,YearMin,YearMax},{31,L"생년",0xAC,2,YearMin,YearMax},{32,L"졸년",0xAE,2,YearMin,YearMax},
        {40,L"진형",0x12C,4,0,FormationMaskMax},{41,L"주의",0x14C,1,0,6},{42,L"정책",0x14D,1,0,MaxPolicy},{43,L"정책 Lv",0x182,2,1,10},
        {44,L"관직",0xE7,1,1,MaxPost},{45,L"태수 우선",PersonFlags,0,0,1},
        // local409 공로 (user 2026-12-06 「시작공로랑 공로랭크 … 수치강제말고 그냥 공로랭크랑 선택지만 고르게」):
        // +0x1BC u8 0..6 (없음..중진), +0x1BE s16 (-1000..12000; size 6 = stored as value + MeritBias 1000), +0x1C2/+0x1C3 u8 0..3 choices.
        {46,L"공로 랭크",off::PersonMeritRank,1,0,MeritRankMax},{47,L"시작 공로",off::PersonMerit,6,0,MeritEncodedMax},
        {48,L"지휘병사",off::PersonMeritTroops,1,0,MeritBonusMax},{49,L"담당지역",off::PersonMeritArea,1,0,MeritBonusMax},
        // local408 내면 (user 2026-12-06 「무장 의리 내면 야망 호전 건설 도 수정할 수 있어야해서」): the 12 s16 values -20..20 at +0x16A (the scenario
        // officer table's aptitude i16 x12 at +0x114, same order; San14Library structs.md, ai/unresolved.md). Size 5 = s16 kept as value + 20
        // in the op (0..40). Names confirmed (2026-12-06 origlib + SAN14CE_Editor + rulebase): 0 호전, 1 의리, 2 내정, 3~5 물자(상업·농업·병영),
        // 6 등용, 7 외교, 8 한조, 9 야망, 10 책략, 11 건설.
        {50,L"호전",0x16A,5,0,40},{51,L"의리",0x16C,5,0,40},{52,L"내정",0x16E,5,0,40},{53,L"상업",0x170,5,0,40},{54,L"농업",0x172,5,0,40},
        {55,L"병영",0x174,5,0,40},{56,L"등용",0x176,5,0,40},{57,L"외교",0x178,5,0,40},{58,L"한조",0x17A,5,0,40},{59,L"야망",0x17C,5,0,40},
        {60,L"책략",0x17E,5,0,40},{61,L"건설",0x180,5,0,40}};
    for(const PersonField &f:table)if(f.id==id)return &f;
    return nullptr;
}
inline unsigned person_field_max(const PersonField &f) {return f.id<FieldLoyalty?std::min<unsigned>(f.max,live_stat_cap()):f.max;}
// ---- edit set
// BaseOwner (v2, 2026-12-02 「거점 소유」): base a goes to force b (0 = no owner).
// NewForce (v4): officer a declares a new force with base b through the original 2DA030 (the DLL runs it; the model never applies it).
// PersonField (v4): officer a, field b (person_field), value c.
// v5 (user 2026-12-02/03; every officer id is a number):
//   NewForce c = colour (force +0x49, 0 = the original's own choice).
//   TraitDef: trait a, field b (TraitField), value c (two's complement). TraitName: trait a, pair b (0..2), c = two UTF-16 units (lo, hi).
//   TacticDef: tactic a, field b (TacticField), value c. PersonRelation: officer a, slot b (0..7 친애, 8..15 혐오), officer c (0 = empty).
//   PersonRevive: officer a (0 / 7 / 8 / 9) becomes 재야 in base b. RulerMove: the ruler of force a moves to base b of that force.
//   ForceExtinct: every officer of force a dies, the force is removed and its bases are left empty (이민족 없애기).
// v6 (user 2026-12-03):
//   BaseFieldSet: base a, field b (BaseField), value c (병사·부상병·사기·금·군량·내구).
//   PersonHomeSet: officer a (미등장 / 등장 대기 / 재야) appears in / stands in base b (등장 도시 +0xE2, 소재 +0xE4).
//   TreasureSet: treasure a, field b (TreasureField), value c. TreasureName: treasure a, pair b (0..2), c = two UTF-16 units.
//   TreasureOwner: treasure a goes to officer c (1..6000) or is hidden in area (c - TreasureHidden) (state 2, the original 325F80 shapes).
//   FormationDef: formation a (1..20), field b (FormationField), value c (common data, load level like TacticDef).
// v7 (user 2026-12-03 「지역이점 … 수치나 그런것은 물론 지역이점을 다른 지역이점으로 대체하는것도」):
//   GeoDef: geo advantage a (1..17), field b (GeoField), value c (common data, load level like TacticDef).
// v8 (user 2026-12-03 「그냥 특전 수치만 바꾸면돼」, 「성과 관문 주변거점등 인구와 치안 설정」, 「성의 규모 … 소규모 중규모 대규모 거대규모」):
//   PerkDef: trade perk cell a (PerkCell table), b = 0, value c (EXE .data constant, common data, load level like TacticDef).
//   AreaFieldSet: area a, field b (0 인구, 1 치안), value c (scenario data, kept by the save). 규모 is BaseFieldSet field 6 (cities only).
// v9 (user 2026-12-04 「세력색 / 관 최대 내구도 설정 / 세력 외교 설정」, 「기존에 있던 세력도 색깔을 바꾸고 싶은데」, 「RGB값 … 자유롭게」,
// 「소규모 중규모 대규모 거대규모 최대병사랑 최대금 군량」, 「지역별 … 건설 상한도」):
//   ForceSet: force a, field b (ForceField: 0 색 번호 +0x49), value c (scenario data; tail-joined, replayed in order).
//   ForceDiplo: force a, b = other force | field << 8 (0 우호도 0..200, 1 동맹 개월 0..48), value c; written on both sides (scenario data,
//     tail-joined). An alliance above 0 raises a 우호도 below 50 to 50 on both sides (user decision).
//   PaletteDef: colour slot a (0..59), b = 0, c = 0xRRGGBB: the original UI and map colour tables (EXE .data, common data, load level).
//   CapDef: class a (1..4 city size, 5 이민족 본거지, 6 관문), field b (CapField), value c: the cap function 269760's outputs (hook, load level).
//   AreaFieldSet field 2 건설 상한 (area +0x6E, 0..27) is common data (fixdata area table +0x3F): load level like PerkDef.
//   BaseFieldSet field 7 최대 내구 (gate +0x46, gates only, ≤ 9999).
enum class OpKind : uint8_t {Terrain=1,HexArea=2,AreaBase=3,PersonMove=4,PersonFree=5,PersonKill=6,ForceDisband=7,ForceAbsorb=8,CorpsMerge=9,BaseOwner=10,
    NewForce=11,PersonFieldSet=12,TraitDef=13,TraitName=14,TacticDef=15,PersonRelation=16,PersonRevive=17,RulerMove=18,ForceExtinct=19,
    BaseFieldSet=20,PersonHomeSet=21,TreasureSet=22,TreasureOwner=23,TreasureName=24,FormationDef=25,GeoDef=26,PerkDef=27,AreaFieldSet=28,
    ForceSet=29,ForceDiplo=30,PaletteDef=31,CapDef=32,CorpsNew=33,CorpsLeader=34,CorpsBase=35,GovernorSet=36,PostTrait=37,PostSet=38,TreasureTrait=39,
    AreaCreate=40,BaseCreate=41,BaseState=42,   // 지역·거점 추가: area_ext_model.h, base_create_model.h
    AreaMove=43,PlaceName=44,   // 중심 옮기기·이름 바꾸기 (place_edit_model.h)
    GateTurn=45,GateAngle=46,AreaKind=47,
    AreaLink=48,BaseVoid=49,BaseFound=50,BaseStand=51,AreaVoid=52,
    PersonCapture=53,   // baseid-89: officer a becomes a prisoner in base c
    CityProvince=54,   // baseid-104, 121: city a is in the 주 c (city +0xCE, common data)
    AreaNeutral=55,   // 2026-12-21: area a (a town, a port or plain land) starts with no owner (c 1) or with its city's force (c 0); keyed
    // te1221 round 1: how the terrain renderer draws cell a (c = San14MarkFlags: edge softness, place pad forced); keyed, drawing only.
    TerrainStyle=56,
    TerrainOption=57,   // te1221 round 1: map-wide drawing option a (1 = the automatic place pads off when c is 1); keyed, drawing only
    // te1221 round 2 (user 「진행해」 on 판정만 / 그림만): cell a is drawn as terrain c whatever its rule value (판정만: c = the original
    // terrain, the cell's value changed; 그림만: c = the painted terrain, the value kept); keyed, drawing only.
    TerrainLook=58,
    // te1221 round 2 (원작 지형 가져오기·붙이기): cell a takes the original relief and ground pattern of cell (c & 0xFFFF), raised by the
    // signed 16-bit (c >> 16) heightmap units (the pasted group's level at its new place); keyed, drawing only.
    TerrainCopy=59};
      // 지역 인접선 (place_edit_model.h, baseid-33): the same.   // 관문 돌리기·모델 각도 (place_edit_model.h, baseid-23): the same
constexpr int OpKindLast=59;
// v12 PostSet (user 2026-12-04 「관직 수치」): post a, field b (PostField*), value c. The post record (CPostData, 88 B, common data like the
// tactics) keeps 지휘병사 and 통솔·무력·지력·정치 in an encoded vector (+0x40/+0x48, 20 B): 93590 decodes entry 0 (u16, vt+0x58 key 13) for
// 지휘병사, 1EF620(post, i) entry i+1 (byte, vt+0x48 key 5) for the stats, i >= 4 (매력) is 0 with a vector; without one the plain
// +0x34 / +0x38+i. The DLL writes the plain value and searches the code until the original getter reads it back (as for 지역이점).
// v12 PostTrait (user 2026-12-05 「관직 효과」, 「개성은 시나리오 편집기에서 개성 리스트에서 부여할 수 있었으면해」): post a (1..MaxPost), b 0, gives
// trait c (0 = none; keyed by the post alone) to every officer who holds it, as if the trait sat in his first empty trait slot. No world bytes: the DLL keeps a
// post -> trait table and answers the original trait reads (232030 slot read, 2346A0 has-trait test) from it; load level like CapDef.
// ui1210-36 TreasureTrait (user 2026-12-10 「시나리오편집기에서 명품에 개성도 넣을 수 있게 일단 바꿔주고」): treasure a (1..MaxTreasure), b 0,
// trait c (0 = none), the same way as PostTrait: whoever holds the treasure (state 1, owner +0x4A) reads the trait in his next empty trait
// slot after the post trait. A DLL table (no world bytes), load level, keyed by the treasure.
// s66 (2026-12-16, refactor1214-41 「부장개성으로 주장개성을 교체하면 … 주장의 개성이 하나 더나오고 있어」): which stored-0 slot shows the k-th
// extra trait. The deputy mod (SAN14_Deputy.dll) empties and replaces slots 1-5 of a leader, so with it loaded and nine slots the extras
// take slots 6-9 first and 1-5 only when those are full; otherwise the order is 1.. as before. The set of extras is the same either way.
inline unsigned extra_first_slot(unsigned limit,bool deputy) {return deputy && limit>5?5u:0u;}
inline uint16_t extra_trait_at(const uint16_t *stored,unsigned limit,unsigned first,const uint16_t *extra,unsigned n,int slot) {
    unsigned k=0;
    for(unsigned i=0;i<limit && k<n;++i) {
        const unsigned j=(first+i)%limit;
        if(stored[j])continue;
        if(static_cast<int>(j)==slot)return extra[k];
        ++k;
    }
    return 0;
}
// PersonRelation slots (relation_offset below): 0..7 친애, 8..15 혐오, v11 16 부친, 17 모친, 18 배우자, 19 의형제.
constexpr unsigned RelFather=16,RelMother=17,RelSpouse=18,RelSworn=19,RelSlots=20;
constexpr unsigned MaxCorpsPerForce=8;   // v11 군단 편제: the original's yearly corps split B2D30 stops at 8 corps of a force
struct Op {OpKind kind;uint32_t a,b,c;};
inline bool creates_area(OpKind k) {return k==OpKind::AreaCreate;}
inline bool map_level(OpKind k) {return k==OpKind::Terrain || k==OpKind::HexArea || k==OpKind::AreaBase || creates_area(k) || k==OpKind::BaseCreate || k==OpKind::BaseState || k==OpKind::AreaMove || k==OpKind::AreaKind || k==OpKind::GateTurn || k==OpKind::GateAngle || k==OpKind::BaseStand || k==OpKind::AreaVoid;}
// Replayed in their place among the map ops (a centre move, a gate turn): always appended (EditSet::put).
// baseid-29: the ops that make a place too: an op after them may need the area, so it never takes the place of one before them.
inline bool frozen_op(OpKind k) {return k==OpKind::AreaMove || k==OpKind::GateTurn || k==OpKind::AreaCreate || k==OpKind::BaseCreate || k==OpKind::AreaKind || k==OpKind::BaseStand || k==OpKind::AreaVoid;}
// Keyed ops: one value per (kind, a, b); a later one replaces the earlier one in place (definitions and relations do not depend on order).
inline bool keyed(OpKind k) {return k==OpKind::TraitDef || k==OpKind::TraitName || k==OpKind::TacticDef || k==OpKind::PersonRelation ||
    k==OpKind::TreasureSet || k==OpKind::TreasureName || k==OpKind::FormationDef || k==OpKind::GeoDef || k==OpKind::PerkDef || k==OpKind::AreaFieldSet ||
    k==OpKind::PaletteDef || k==OpKind::CapDef || k==OpKind::PostTrait || k==OpKind::PostSet || k==OpKind::TreasureTrait || k==OpKind::PlaceName || k==OpKind::AreaLink || k==OpKind::CityProvince || k==OpKind::AreaNeutral ||
    k==OpKind::TerrainStyle || k==OpKind::TerrainOption || k==OpKind::TerrainLook || k==OpKind::TerrainCopy;}
// Tail-joined ops (v6): pressing + again on the same target replaces only the last op (other ops write the same fields, so an op is never
// moved before them: an emptied base keeps the order 「병사 5000 → 빈 성으로」 or the reverse). v9: the force colour and diplomacy ops
// too (NewForce / 멸망 / 흡수 clear the force record, so a later edit must replay after them).
inline bool tail_joined(OpKind k) {return k==OpKind::PersonFieldSet || k==OpKind::BaseFieldSet || k==OpKind::PersonHomeSet || k==OpKind::TreasureOwner ||
    k==OpKind::ForceSet || k==OpKind::ForceDiplo;}
// Treasure ops (v6) are applied before the original rebuild 331FE0 at a new game whatever their place (the rebuild makes the held-treasure
// list 321350 again; after it a direct write would leave that list stale), never in the deferred replay after a NewForce.
inline bool treasure_op(OpKind k) {return k==OpKind::TreasureSet || k==OpKind::TreasureName || k==OpKind::TreasureOwner;}
// ---- v6 field tables
// Base fields: 0 병사 +0x3C, 1 부상병 +0x40, 2 사기 +0x44 (u8), 3 금 +0x34, 4 군량 +0x38, 5 내구 (building +0x14, up to the cap +0x46),
// 6 규모 (v8, city +0xB8 u8 1..4 = 소·중·대·거대; the cap function 269760 reads it; the original event action 3AB400 writes the same byte).
// Gates (0xC0 bytes) have troops, wounded and morale only (structs.md 3.8); ranges are the original scenarios' maxima rounded up.
// v9: 7 최대 내구 = gate +0x46 (u16; 269760 returns it as the gate's durability cap and clamps to 9999), gates only. The 병사 / 금 / 군량
// ranges follow the v9 caps (CapDef up to 999,999 troops, 9,999,999 gold / food).
constexpr unsigned BaseFields=8,BaseFieldTroops=0,BaseFieldWounded=1,BaseFieldMorale=2,BaseFieldGold=3,BaseFieldFood=4,BaseFieldDurability=5,
    BaseFieldSize=6,BaseFieldGateCap=7,CitySizeMax=4,DurabilityCapMax=9999;
struct BaseField {const wchar_t *label;uint16_t offset;uint8_t size;uint32_t max;bool gate,city;};
inline const BaseField &base_field(unsigned f) {
    static const BaseField table[BaseFields+1]={{L"병사",0x3C,4,999999,true,true},{L"부상병",0x40,4,999999,true,true},{L"사기",0x44,1,100,true,true},
        {L"금",0x34,4,9999999,false,true},{L"군량",0x38,4,9999999,false,true},{L"내구",0x14,2,65535,true,true},{L"규모",0xB8,1,CitySizeMax,false,true},
        {L"최대 내구",0x46,2,DurabilityCapMax,true,false},{L"",0,0,0,false,false}};
    return table[f<BaseFields?f:BaseFields];
}
inline bool base_field_on(unsigned base,unsigned f) {return f<BaseFields && (city_number(base)?base_field(f).city:base_field(f).gate);}
// Treasure fields: 0 종류 +0x44 (1..26, never 12 옥새 / 13 동작), 1 능력 +0x45 (0 none, 1 통솔 .. 5 매력), 2 능력값 +0x46, 3 효과 +0x47
// (1 퇴각확실, 2 수명연장), 4 가치 +0x49, 5 견본 (c = a treasure of the same kind: its picture +0x51 and the unknown bytes +0x4E/+0x4F, one of
// which holds the scenario record's flag5, are copied; a new treasure in an empty slot takes them).
constexpr unsigned TreasureFields=6,TreasureFieldKind=0,TreasureFieldTemplate=5,TreasureHidden=0x10000,MaxTreasure=201,FirstSpareTreasure=152,
    SealTreasure=12,BronzeTreasure=13;
inline unsigned treasure_field_offset(unsigned f) {static const unsigned o[5]={0x44,0x45,0x46,0x47,0x49};return f<5?o[f]:0;}
// local404 (「명품은 그냥 10상한으로 하자」): 능력값 up to 10, the original's own clamp (231770 takes min(value, 10)).
inline uint32_t treasure_field_max(unsigned f) {static const uint32_t m[TreasureFields]={26,5,10,2,100,MaxTreasure};return f<TreasureFields?m[f]:0;}
// Formation fields: 0 기동 +0x7F, 1 공군 +0x83, 2 공성 +0x84, 3 파성 +0x85, 4 방어 +0x86. The getters 2B24D0 / 2B4AA0 / 2B4A10 / 2B4B30 /
// 2AC010 read the encoded vector (+0xA8, 8 u32) entry 0/3/4/5/6 when it is there and clamp to 1..max (max = the original cap). v7: the DLL
// raises the five caps to FormationCap (「진형 최대치 다 200으로」); an edit above the original cap is refused while that patch is not in.
constexpr unsigned FormationFields=5,FormationCap=200;
struct FormationField {const wchar_t *label;uint16_t offset;uint8_t entry;uint8_t max;};
inline const FormationField &formation_field(unsigned f) {
    static const FormationField table[FormationFields+1]={{L"기동",0x7F,0,30},{L"공군",0x83,3,45},{L"공성",0x84,4,70},{L"파성",0x85,5,60},{L"방어",0x86,6,40},{L"",0,0,0}};
    return table[f<FormationFields?f:FormationFields];
}
// v7 geo advantage objects (world +0x85990[18], 0xB8 bytes, index 0 = none; San14Library data_formats_game.md 3.35, structs.md): name
// +0x10 (6 characters), description +0x2C (51 characters), icon +0x94, 필요 도시 수 +0x95, kinds +0x96/+0x97, values +0x98/+0x99 (u8). The
// encoded vector +0xA0..+0xA8 (5 u32: entry 0 need key 3, 1/2 kinds key 5, 3/4 values key 7) is what the getters 93480 / 2AD340 /
// 2AD3E0 read when it is there. A 주 (world +0xDC80[23]) names its advantage by +0x30; a city names its 주 by +0xCE.
// Geo fields: 0 필요 도시 수, 1/2 효과 종류 1/2 (0..13), 3/4 효과 값 1/2, 5 모양 (c = the advantage whose original name and icon this one
// takes; 「다른 지역이점으로 바꾸기」 adds the source's effects as field ops; the 주 keeps its own 필요 도시 수).
constexpr unsigned GeoTable=0x85990,StateTable=0xDC80,StateGeo=0x30,CityState=0xCE,MaxGeo=17,MaxState=22;
constexpr unsigned GeoName=0x10,GeoNameChars=6,GeoDesc=0x2C,GeoDescChars=51,GeoIcon=0x94,GeoNeed=0x95,GeoKind=0x96,GeoValue=0x98,GeoCodes=0xA0;
constexpr unsigned GeoFields=6,GeoFieldNeed=0,GeoFieldLook=5,GeoNeedMax=10;
inline bool geo_value_ok(unsigned f,uint32_t c) {
    switch(f) {
    case 0:return c>=1 && c<=GeoNeedMax;
    case 1:case 2:return c<=13;
    case 3:case 4:return c<=255;
    case 5:return c>=1 && c<=MaxGeo;
    }
    return false;
}
// v8 area fields: 0 인구 +0x52 (u16, 0..60000; the original growth 304D70 and 징병 clamp to 0..60000), 1 치안 +0x54 (u8, 0..100).
// v9: 2 건설 상한 +0x6E (u8, 0..27; 2CC1E0 counts the area's class 2/3/4 facilities against it). Common data (fixdata area table +0x3F):
// written after every load of an edited game, the original put back for any other game (load_level).
constexpr unsigned AreaFields=7,AreaFieldPopulation=0,AreaFieldSecurity=1,AreaFieldBuildCap=2,PopulationMax=60000,SecurityMax=100,BuildCapMax=27,
    AreaBuildCap=0x6E,AreaFlags=0x38,AreaEdgeBit=0x40;
// v12 (user 2026-12-05 「지역 산출(수입량)」 → 「제안한 순서대로 진행」): the income inputs of an area, common data like 건설 상한 (fixdata
// area table +0x29/+0x2B/+0x2D → area +0x44 상업 기준 / +0x46 농업 기준 / +0x48 병영 기준, u16; San14Library structs.md 3.6,
// data_formats_game.md 3.6). Monthly gold = ... × 상업 기준, food ... × 농업 기준, recruits ... × 병영 기준 (rules_domestic.md 2, 3).
constexpr unsigned AreaFieldCommerce=3,AreaFieldFarm=4,AreaFieldBarracks=5,AreaFieldEdge=6,AreaBaseMax=9999,AreaCommerce=0x44,AreaFarm=0x46,AreaBarracks=0x48;
// baseid-98 (user 2026-12-19 「테두리 성은 포위점령 비트란게 있어서 포위점령이 안터진다면서? 그것도 우리 시나리오 편집기에서 설정」): 6 포위점령 예외 = area
// +0x38 bit 0x40, set for 65 areas by every scenario (San14Library rules_movement.md 10.1). Only 42C0F0 and 42D1D0 read it: such an area is never
// taken by 포위점령, and held by another force it is a way out for the areas next to it. Scenario data that the game never changes, so it is written
// again after every load like the common fields, but only its bit and without bytes to put back (the load reads +0x38 of the save).
struct AreaFieldInfo {unsigned offset,width,max;bool common;unsigned mask=0;};
inline AreaFieldInfo area_field_info(unsigned f) {
    switch(f) {
    case AreaFieldPopulation:return {off::AreaPopulation,2,PopulationMax,false};
    case AreaFieldSecurity:return {off::AreaSecurity,1,SecurityMax,false};
    case AreaFieldBuildCap:return {AreaBuildCap,1,BuildCapMax,true};
    case AreaFieldCommerce:return {AreaCommerce,2,AreaBaseMax,true};
    case AreaFieldFarm:return {AreaFarm,2,AreaBaseMax,true};
    case AreaFieldBarracks:return {AreaBarracks,2,AreaBaseMax,true};
    case AreaFieldEdge:return {AreaFlags,1,1,true,AreaEdgeBit};
    default:return {0,0,0,false};
    }
}
inline uint32_t area_field_max(unsigned f) {return area_field_info(f).max;}
// v9 force fields: 0 색 번호 (+0x49, 0..59; 2AF340 / 2AF560 read it, 0x3C 흰색 and 0x3D 중립 are not offered).
// v11 (user 2026-12-04 「군주 작위 (중랑장 황제 등등) 도 설정할 수 있으면」): 1 작위 +0x47 = the rank table (world +0x78490, fixdata 15): 1 황제 .. 8 주자사,
// 9 없음 (a new force gets 9, 2DA030), 10 천공장군 / 11 후작 / 12 제독 (국호 황건 / 제국 / 동맹). Scenario force 「title」 is this number
// (San14Library structs.md S20 resolved 2026-12-04).
constexpr unsigned ForceFields=2,ForceFieldColor=0,ForceFieldRank=1,ColorSlots=60,ColorSlotMax=59,RankMax=12;
// v9 diplomacy: 0 우호도 (+0x13 + other, 0..200; 2719C0 / 25A080 write both sides), 1 동맹 개월 (+0xEA + other, low 7 bits, 0..48; 2EE080
// writes both sides and keeps bit 7). 정전 has no original command, so it is not offered.
constexpr unsigned DiploFields=2,DiploFriend=0,DiploAlliance=1,FriendMax=200,AllianceMax=48,AllianceFriendMin=50;
inline uint32_t diplo_b(unsigned other,unsigned field) {return other|(field<<8);}
inline uint32_t diplo_max(unsigned field) {return field==DiploFriend?FriendMax:field==DiploAlliance?AllianceMax:0;}
// v9 caps (269760; San14Library rules_domestic.md): class 1..4 = city size (소·중·대·거대), 5 = 이민족 본거지 (234950), 6 = 관문 (troops only;
// a gate's durability cap is its own +0x46, BaseFieldGateCap). Fields 0 금, 1 군량, 2 병사, 3 내구 (≤ 9999). `original` = the EXE values
// (gold 50,000 × size, food 100,000 × size, troops 50,000 + {0, 20,000, 50,000, 100,000}, durability base 2,000 + (size − 1) × 1,000 before
// the force effect 0x20 and the 0x27 %; 본거지 250,000 / 500,000 / 300,000 / 9,999; gate troops 50,000 before the force effect 0x38).
constexpr unsigned CapClasses=6,CapClassTribe=5,CapClassGate=6,CapFields=4,CapGold=0,CapFood=1,CapTroops=2,CapDurability=3;
inline bool cap_cell_on(unsigned cls,unsigned f) {return cls>=1 && cls<=CapClasses && f<CapFields && (cls!=CapClassGate || f==CapTroops);}
inline uint32_t cap_original(unsigned cls,unsigned f) {
    if(!cap_cell_on(cls,f))return 0;
    if(cls==CapClassTribe) {static const uint32_t t[CapFields]={250000,500000,300000,9999};return t[f];}
    if(cls==CapClassGate)return 50000;
    static const uint32_t troops[CitySizeMax]={50000,70000,100000,150000};
    switch(f) {case CapGold:return 50000*cls;case CapFood:return 100000*cls;case CapTroops:return troops[cls-1];default:return 2000+(cls-1)*1000;}
}
inline uint32_t cap_min(unsigned f) {return f==CapDurability?100:1000;}
inline uint32_t cap_max(unsigned f) {return f==CapDurability?DurabilityCapMax:f==CapTroops?999999:9999999;}
// v8 trade perks (PK 교역 외국 기술, force +0x193 bits; San14Library structs.md 3.14): every value is one global i32 in the EXE .data
// that the game only reads (RIP-relative operands, 18 sites). The DLL reads the real originals from the image; `original` here is only
// the harness value. Ranges keep each formula sane: the three 레기온 sites clamp the tactic wait to 0..max themselves.
// v12 (user 2026-12-04 「수리비」): two more .data globals of the same kind after the ten 교역 cells - the repair cost per 순
// (1A4CA3C = 100 gold, read by 2E9640 (repair command) and 2DE770) and the repair amount factor (1A4CA48 = 2, 2B5F50:
// amount = clamp((정치 >= 20 ? 정치 : 20) + random) * factor, 40, 400) ...). Both only read (ghidra xref), like the perk cells.
constexpr unsigned PerkCells=12,PerkTradeCells=10,PerkRepairCost=10,PerkRepairFactor=11;
struct PerkCell {const wchar_t *tech,*country,*label,*unit;uint32_t original,lo,hi,step;};
inline const PerkCell &perk_cell(unsigned i) {
    static const PerkCell table[PerkCells+1]={
        {L"실리론",L"천축",L"개발치 배율",L"%",120,0,1000,1},{L"실리론",L"천축",L"개발치 가산",L"",2,0,100,1},
        {L"가루다진술",L"천축",L"학익진 기동 +",L"",2,0,100,1},{L"가루다진술",L"천축",L"학익진 공성 +",L"",3,0,100,1},
        {L"가루다진술",L"천축",L"학익진 파성 +",L"",5,0,100,1},
        {L"아미타바",L"귀상",L"혼란·저지·도발",L"%",120,0,1000,1},
        {L"전륜왕수송술",L"귀상",L"수송대 산지 이동",L"%",200,10,1000,1},
        {L"철갑기병",L"안식",L"전법 피해 배율",L"%",120,0,1000,1},
        {L"파도기병술",L"안식",L"추행진 방어 +",L"",20,0,200,1},
        {L"레기온",L"대진",L"전법 대기 감소",L"",4,0,100,1},
        {L"수리",L"",L"수리 비용(금)",L"",100,0,10000,1},{L"수리",L"",L"수리량 계수",L"배",2,0,20,1},
        {L"",L"",L"",L"",0,0,0,0}};
    return table[i<PerkCells?i:PerkCells];
}
// Trait fields: 0 조건1, 1 조건값1, 2 조건2, 3 조건값2, 4 자기 부대 포함, 5 효과1, 6 효과치1, 7 효과2, 8 효과치2.
// Tactic fields: 0/1 효과 종류 1/2, 2/3 범위 1/2, 4/5 위력 1(효과 1/2), 6/7 위력 2(효과 1/2), 8 진형 마스크.
constexpr unsigned TraitFields=9,TacticFields=9,TraitFieldSelf=4,TacticFieldMask=8;
// Common-data values (not in the scenario / save): the DLL writes them again on every load of an edited game and puts the original
// values back for any other game. Everything else of a trait is in the scenario / save copy and needs the new game only.
inline bool load_level(const Op &o) {
    return o.kind==OpKind::TacticDef || o.kind==OpKind::FormationDef || o.kind==OpKind::GeoDef || o.kind==OpKind::PerkDef ||
        (o.kind==OpKind::TraitDef && o.b==TraitFieldSelf) || o.kind==OpKind::PaletteDef || o.kind==OpKind::CapDef || o.kind==OpKind::PostTrait || o.kind==OpKind::PostSet || o.kind==OpKind::TreasureTrait ||
        (o.kind==OpKind::AreaFieldSet && area_field_info(o.b).common) || o.kind==OpKind::PlaceName || o.kind==OpKind::AreaLink || o.kind==OpKind::CityProvince;
}
inline const char *op_word(OpKind k) {
    switch(k) {
    case OpKind::Terrain:return "terrain";case OpKind::HexArea:return "hexarea";case OpKind::AreaBase:return "areabase";
    case OpKind::AreaCreate:return "areacreate";case OpKind::BaseCreate:return "basecreate";case OpKind::BaseState:return "basestate";
    case OpKind::AreaMove:return "areamove";case OpKind::PlaceName:return "placename";
    case OpKind::GateTurn:return "gateturn";case OpKind::GateAngle:return "gateangle";case OpKind::AreaKind:return "areakind";case OpKind::AreaLink:return "arealink";
    case OpKind::BaseVoid:return "basevoid";case OpKind::BaseFound:return "basefound";case OpKind::BaseStand:return "basestand";case OpKind::AreaVoid:return "areavoid";case OpKind::PersonCapture:return "personcapture";case OpKind::CityProvince:return "cityprovince";case OpKind::AreaNeutral:return "areaneutral";
    case OpKind::TerrainStyle:return "terrainstyle";case OpKind::TerrainOption:return "terrainoption";case OpKind::TerrainLook:return "terrainlook";case OpKind::TerrainCopy:return "terraincopy";
    case OpKind::PersonMove:return "personmove";case OpKind::PersonFree:return "personfree";case OpKind::PersonKill:return "personkill";
    case OpKind::ForceDisband:return "forcedisband";case OpKind::ForceAbsorb:return "forceabsorb";case OpKind::CorpsMerge:return "corpsmerge";
    case OpKind::BaseOwner:return "baseowner";case OpKind::NewForce:return "newforce";case OpKind::PersonFieldSet:return "personfield";
    case OpKind::TraitDef:return "traitdef";case OpKind::TraitName:return "traitname";case OpKind::TacticDef:return "tacticdef";
    case OpKind::PersonRelation:return "relation";case OpKind::PersonRevive:return "revive";case OpKind::RulerMove:return "rulermove";
    case OpKind::ForceExtinct:return "forceextinct";
    case OpKind::BaseFieldSet:return "basefield";case OpKind::PersonHomeSet:return "personhome";case OpKind::TreasureSet:return "treasure";
    case OpKind::TreasureOwner:return "treasureowner";case OpKind::TreasureName:return "treasurename";case OpKind::FormationDef:return "formation";
    case OpKind::GeoDef:return "geo";
    case OpKind::PerkDef:return "perk";case OpKind::AreaFieldSet:return "areafield";
    case OpKind::ForceSet:return "forceset";case OpKind::ForceDiplo:return "diplo";case OpKind::PaletteDef:return "palette";case OpKind::CapDef:return "cap";case OpKind::PostTrait:return "posttrait";case OpKind::PostSet:return "postset";case OpKind::TreasureTrait:return "treasuretrait";
    case OpKind::CorpsNew:return "corpsnew";case OpKind::CorpsLeader:return "corpsleader";case OpKind::CorpsBase:return "corpsbase";case OpKind::GovernorSet:return "governor";
    }
    return "";
}
// Map ops that address the same target replace each other (the last one wins): one terrain per cell, one area per cell, one home
// base per area. Structural ops (v2) are kept in the order they were made and replayed in that order (apply_structure), so the
// started game is the same as the edit screen showed: moving an officer into force A and then absorbing A is not the same as the
// reverse.
inline int op_family(OpKind k) {
    switch(k) {
    case OpKind::PersonMove:case OpKind::PersonFree:case OpKind::PersonKill:case OpKind::PersonCapture:return 4;
    case OpKind::ForceDisband:case OpKind::ForceAbsorb:return 7;
    default:return static_cast<int>(k);
    }
}
inline bool person_number_ok(uint32_t n) {return n>=1 && n<=MaxPersonNumber;}
inline int32_t as_signed(uint32_t v) {int32_t s;memcpy(&s,&v,4);return s;}
inline uint32_t as_word(int32_t v) {uint32_t u;memcpy(&u,&v,4);return u;}
// v10 (user 2026-12-04 「높이를 따로 지정할 수 있게」): a Terrain op's c = the cell's own height on top of what the edit gets by itself
// (heightmap units, signed; 0 = none; old files have 0). Drawn by Convenience's terrain renderer (terrain.marks).
constexpr int HeightMax=2000,HeightStep=10;   // v11 (user 2026-12-04 「높이 붓이 뭔가 50단위로 움직여서 좀그러네」): 10, Shift 100
inline int op_height(const Op &o) {return o.kind==OpKind::Terrain?as_signed(o.c):0;}
// Value ranges of the definition fields (the runtime widths: u8 condition / effect id / tactic bytes, i32 condition value, s16 values).
inline bool trait_value_ok(unsigned field,uint32_t c) {
    const int32_t v=as_signed(c);
    switch(field) {
    case 0:case 2:case 5:case 7:return v>=0 && v<=255;
    case 1:case 3:return true;
    case 4:return v==-1 || v==0 || v==12;
    case 6:case 8:return v>=-32768 && v<=32767;
    }
    return false;
}
inline bool tactic_value_ok(unsigned field,uint32_t c) {return field<TacticFieldMask?c<=255:(field==TacticFieldMask && (c&1u)==0 && c<(1u<<22));}
inline bool area_create_valid(const Op &o);
inline bool base_create_valid(const Op &o);
inline bool base_state_valid(const Op &o);
inline bool area_move_valid(const Op &o);
inline bool place_name_valid(const Op &o);
inline bool gate_turn_valid(const Op &o);
inline bool gate_angle_valid(const Op &o);
inline bool area_kind_valid(const Op &o);
inline bool area_link_valid(const Op &o);
inline bool base_void_valid(const Op &o);
inline bool base_found_valid(const Op &o);
inline bool base_stand_valid(const Op &o);
inline bool area_void_valid(const Op &o);
inline bool op_valid(const Op &o) {
    switch(o.kind) {
    case OpKind::AreaCreate:return area_create_valid(o);
    case OpKind::BaseCreate:return base_create_valid(o);
    case OpKind::BaseState:return base_state_valid(o);
    case OpKind::AreaMove:return area_move_valid(o);
    case OpKind::PlaceName:return place_name_valid(o);
    case OpKind::GateTurn:return gate_turn_valid(o);
    case OpKind::GateAngle:return gate_angle_valid(o);
    case OpKind::AreaKind:return area_kind_valid(o);
    case OpKind::AreaLink:return area_link_valid(o);
    case OpKind::BaseVoid:return base_void_valid(o);
    case OpKind::BaseFound:return base_found_valid(o);
    case OpKind::BaseStand:return base_stand_valid(o);
    case OpKind::AreaVoid:return area_void_valid(o);
    case OpKind::PersonCapture:return person_number_ok(o.a) && o.b<=MaxForce && land_base(o.c);   // b = the force he is of (0 = the one he serves)
    case OpKind::CityProvince:return city_number(o.a) && !(o.a>=FirstTribeCity && o.a<=LastTribeCity) && !o.b && o.c>=1 && o.c<=MaxState;   // the tribes' cities stay where they are
    case OpKind::Terrain:return o.a<HexCount && paintable_terrain(o.b) && as_signed(o.c)>=-HeightMax && as_signed(o.c)<=HeightMax;
    case OpKind::HexArea:return o.a<HexCount && o.b>=1 && o.b<=MaxArea;
    case OpKind::AreaNeutral:return o.a>=1 && o.a<=MaxArea && o.b==0 && o.c<=1;
    case OpKind::TerrainStyle:return o.a<HexCount && o.b==0 && o.c>=1 && o.c<=63 && (o.c&3u)!=3u && (o.c&48u)!=48u;   // 16 칸 안 평평, 32 울퉁불퉁
    case OpKind::TerrainOption:return o.a==TerrainOptionPadsOff && o.b==0 && o.c<=1;
    case OpKind::TerrainLook:return o.a<HexCount && o.b==0 && (repaintable_terrain(o.c) || o.c==25);
    case OpKind::TerrainCopy:return o.a<HexCount && o.b==0 && (o.c&0xFFFFu)<HexCount && (o.c&0xFFFFu)!=o.a;
    case OpKind::AreaBase:return o.a>=1 && o.a<=MaxArea && o.b>=1 && o.b<=LastCity && (o.b<FirstGate || o.b>MaxBase);   // local378: cities only (the rebuild 242340 clamps to 0..0x33)
    case OpKind::PersonMove:return person_number_ok(o.a) && o.b>=1 && o.b<=MaxForce && o.c<=LastCity;   // baseid-35: a new gate too, baseid-42: a new city
    case OpKind::PersonFree:case OpKind::PersonKill:return person_number_ok(o.a);
    case OpKind::ForceDisband:case OpKind::ForceExtinct:return o.a>=1 && o.a<=MaxForce;
    case OpKind::ForceAbsorb:return o.a>=1 && o.a<=MaxForce && o.b>=1 && o.b<=MaxForce && o.a!=o.b;
    case OpKind::CorpsMerge:return o.a>=1 && o.a<=MaxCorps;
    case OpKind::BaseOwner:return o.a>=1 && o.a<=LastCity && o.b<=MaxForce;
    case OpKind::NewForce:return person_number_ok(o.a) && o.b>=1 && o.b<=LastCity && o.c<=255;
    case OpKind::PersonFieldSet: {
        const PersonField *f=person_field(o.b);
        return person_number_ok(o.a) && f && o.c>=f->min && o.c<=f->max && (o.b!=FieldFormation || (o.c&1u)==0);
    }
    case OpKind::BaseFieldSet:return o.a>=1 && o.a<=LastCity && (o.a>MaxBase?o.b<BaseFields:base_field_on(o.a,o.b)) && o.c<=base_field(o.b).max &&
        (o.b!=BaseFieldSize || o.c>=1) && (o.b!=BaseFieldGateCap || o.c>=1);
    case OpKind::AreaFieldSet:return o.a>=1 && o.a<=MaxArea && o.b<AreaFields && o.c<=area_field_max(o.b);
    case OpKind::ForceSet:return o.a>=1 && o.a<=MaxForce && ((o.b==ForceFieldColor && o.c<=ColorSlotMax) || (o.b==ForceFieldRank && o.c>=1 && o.c<=RankMax));
    case OpKind::ForceDiplo: {
        const unsigned other=o.b&0xFFu,f=o.b>>8;
        return o.a>=1 && o.a<=MaxForce && other>=1 && other<=MaxForce && other!=o.a && f<DiploFields && o.c<=diplo_max(f);
    }
    case OpKind::PaletteDef:return o.a<=ColorSlotMax && o.b==0 && o.c<=0xFFFFFFu;
    case OpKind::CapDef:return cap_cell_on(o.a,o.b) && o.c>=cap_min(o.b) && o.c<=cap_max(o.b);
    case OpKind::PostTrait:return o.a>=1 && o.a<=MaxPost && o.b==0 && o.c<=MaxTrait;   // v12
    case OpKind::TreasureTrait:return o.a>=1 && o.a<=MaxTreasure && o.b==0 && o.c<=MaxTrait;   // ui1210-36
    case OpKind::PostSet:return o.a>=1 && o.a<=MaxPost && o.b<PostFields && o.c<=post_field_max(o.b);
    case OpKind::CorpsNew:return o.a>=1 && o.a<=MaxForce && person_number_ok(o.b) && o.c>=1 && o.c<=LastCity;
    case OpKind::CorpsLeader:return o.a>=1 && o.a<=MaxForce && o.b>=2 && o.b<=MaxCorpsPerForce && person_number_ok(o.c);
    case OpKind::CorpsBase:return o.a>=1 && o.a<=LastCity && o.b>=1 && o.b<=MaxCorpsPerForce;
    case OpKind::GovernorSet:return o.a>=1 && o.a<=LastCity && person_number_ok(o.b);
    case OpKind::PerkDef:return o.a<PerkCells && o.b==0 && o.c>=perk_cell(o.a).lo && o.c<=perk_cell(o.a).hi;
    case OpKind::PersonHomeSet:return person_number_ok(o.a) && o.b>=1 && o.b<=LastCity;
    case OpKind::TreasureSet:
        if(o.a<1 || o.a>MaxTreasure || o.b>=TreasureFields || o.c>treasure_field_max(o.b))return false;
        if(o.b==TreasureFieldKind)return o.c>=1 && o.c!=SealTreasure && o.c!=BronzeTreasure;
        return o.b!=TreasureFieldTemplate || (o.c>=1 && o.c!=o.a);
    case OpKind::TreasureOwner:return o.a>=1 && o.a<=MaxTreasure && (person_number_ok(o.c) || (o.c>TreasureHidden && o.c<=TreasureHidden+MaxArea));
    case OpKind::TreasureName:return o.a>=1 && o.a<=MaxTreasure && o.b<3;
    case OpKind::FormationDef:return o.a>=1 && o.a<=MaxFormation && o.b<FormationFields && o.c>=1 && o.c<=FormationCap;
    case OpKind::GeoDef:return o.a>=1 && o.a<=MaxGeo && o.b<GeoFields && geo_value_ok(o.b,o.c);
    case OpKind::TraitDef:return o.a>=1 && o.a<=MaxTrait && o.b<TraitFields && trait_value_ok(o.b,o.c);
    case OpKind::TraitName:return o.a>=1 && o.a<=MaxTrait && o.b<3;
    case OpKind::TacticDef:return o.a>=1 && o.a<=MaxTactic && o.b<TacticFields && tactic_value_ok(o.b,o.c);
    case OpKind::PersonRelation:return person_number_ok(o.a) && o.b<RelSlots && (o.c==0 || (person_number_ok(o.c) && (o.c!=o.a || o.b==RelSworn)));
    case OpKind::PersonRevive:return person_number_ok(o.a) && o.b>=1 && o.b<=LastCity;
    case OpKind::RulerMove:return o.a>=1 && o.a<=MaxForce && o.b>=1 && o.b<=LastCity;
    }
    return false;
}
struct EditSet {
    std::wstring name;
    int base=-1;   // scenario id the set was made on (world +0xDC1C); -1 unknown
    std::vector<Op> ops;
    std::wstring file;   // s68: save markers only - the scenario file (.s14scn) the game was started from; empty in older markers
    bool legacy_slots=false;   // v5: read from a version 1 file, officer ids are slot indexes (convert_legacy with a world)
    // A field edit replaces only the last op when that one is the same officer and field (pressing + several times); otherwise it is
    // appended, so it replays after the moves / releases made before it (those write 충성 too).
    // A centre move (AreaMove) or a gate turn (GateTurn) is replayed in its place among the map ops: it is always appended, and a later map op
    // replaces only an op made after the last one (one before it may have shaped it: the ground the place took, the cell a wall stands on).
    size_t frozen_map() const {size_t f=0;for(size_t i=0;i<ops.size();++i)if(frozen_op(ops[i].kind))f=i+1;return f;}
    bool put(const Op &o) {
        if(!op_valid(o))return false;
        if(frozen_op(o.kind)) {ops.push_back(o);return true;}
        if(map_level(o.kind))for(size_t i=frozen_map();i<ops.size();++i) {Op &e=ops[i];if(op_family(e.kind)==op_family(o.kind) && e.a==o.a) {e=o;return true;}}
        if(keyed(o.kind))if(Op *e=find_keyed(o.kind,o.a,o.b)) {*e=o;return true;}
        if(joins_tail(o)) {ops.back()=o;return true;}
        ops.push_back(o);return true;
    }
    // Same target as the last op: (kind, a, field b) for field edits, (kind, a) for 등장 도시 and 명품 주인 (b / c is the value there).
    bool joins_tail(const Op &o) const {
        if(!tail_joined(o.kind) || ops.empty() || ops.back().kind!=o.kind || ops.back().a!=o.a)return false;
        return o.kind==OpKind::PersonHomeSet || o.kind==OpKind::TreasureOwner || ops.back().b==o.b;
    }
    Op *find_keyed(OpKind k,uint32_t a,uint32_t b) {for(Op &e:ops)if(e.kind==k && e.a==a && e.b==b)return &e;return nullptr;}
    const Op *find_keyed(OpKind k,uint32_t a,uint32_t b) const {for(const Op &e:ops)if(e.kind==k && e.a==a && e.b==b)return &e;return nullptr;}
    bool remove_keyed(OpKind k,uint32_t a,uint32_t b) {
        for(size_t i=0;i<ops.size();++i)if(ops[i].kind==k && ops[i].a==a && ops[i].b==b) {ops.erase(ops.begin()+static_cast<long long>(i));return true;}
        return false;
    }
    // Map ops: the latest one (a cell may have one op before a centre move and one after); other ops: the first one.
    size_t find_at(OpKind family_of,uint32_t a) const {
        const bool latest=map_level(family_of);
        for(size_t k=0;k<ops.size();++k) {const size_t i=latest?ops.size()-1-k:k;if(op_family(ops[i].kind)==op_family(family_of) && ops[i].a==a)return i;}
        return ops.size();
    }
    bool remove(OpKind family_of,uint32_t a) {
        const size_t i=find_at(family_of,a);if(i>=ops.size())return false;
        ops.erase(ops.begin()+static_cast<long long>(i));return true;
    }
    const Op *find(OpKind family_of,uint32_t a) const {
        const size_t i=find_at(family_of,a);if(i<ops.size())return &ops[i];
        return nullptr;
    }
    unsigned count(bool map) const {unsigned n=0;for(const Op &e:ops)if(map_level(e.kind)==map)++n;return n;}
};
// ---- text form (UTF-8 lines): header, name, base, then one op per line "<word> a b c". Unknown lines are skipped and counted.
inline std::string utf8(const std::wstring &w) {
    std::string out;
    for(size_t i=0;i<w.size();++i) {
        uint32_t c=w[i];
        if(c>=0xD800 && c<0xDC00 && i+1<w.size()) {uint32_t d=w[i+1];if(d>=0xDC00 && d<0xE000){c=0x10000+((c-0xD800)<<10)+(d-0xDC00);++i;}}
        if(c<0x80)out+=static_cast<char>(c);
        else if(c<0x800) {out+=static_cast<char>(0xC0|(c>>6));out+=static_cast<char>(0x80|(c&63));}
        else if(c<0x10000) {out+=static_cast<char>(0xE0|(c>>12));out+=static_cast<char>(0x80|((c>>6)&63));out+=static_cast<char>(0x80|(c&63));}
        else {out+=static_cast<char>(0xF0|(c>>18));out+=static_cast<char>(0x80|((c>>12)&63));out+=static_cast<char>(0x80|((c>>6)&63));out+=static_cast<char>(0x80|(c&63));}
    }
    return out;
}
inline std::wstring widen(const std::string &s) {
    std::wstring out;
    for(size_t i=0;i<s.size();) {
        unsigned char c=static_cast<unsigned char>(s[i]);uint32_t v=0;size_t n=1;
        if(c<0x80)v=c;else if((c>>5)==6){v=c&31;n=2;}else if((c>>4)==14){v=c&15;n=3;}else if((c>>3)==30){v=c&7;n=4;}else {++i;continue;}
        if(i+n>s.size())break;
        for(size_t k=1;k<n;++k)v=(v<<6)|(static_cast<unsigned char>(s[i+k])&63);
        if(v>=0x10000) {v-=0x10000;out+=static_cast<wchar_t>(0xD800+(v>>10));out+=static_cast<wchar_t>(0xDC00+(v&1023));}
        else out+=static_cast<wchar_t>(v);
        i+=n;
    }
    return out;
}
// v5 writes version 2 (officer ids = numbers); version 1 files (officer ids = slot indexes) are still read and flagged legacy_slots.
constexpr const char *FileHeader="san14-scenario-edit 2",*FileHeaderV1="san14-scenario-edit 1";
// One op line "<word> a b c" (shared by the edit set and the scenario share file).
inline bool parse_op_line(const std::string &word,const std::string &rest,Op &o) {
    OpKind kind=OpKind::Terrain;bool known=false;
    for(int k=1;k<=OpKindLast;++k)if(word==op_word(static_cast<OpKind>(k))) {kind=static_cast<OpKind>(k);known=true;break;}
    if(!known)return false;
    unsigned long v[3]={0,0,0};const char *p=rest.c_str();
    for(int k=0;k<3 && *p;++k) {char *e=nullptr;v[k]=strtoul(p,&e,10);if(e==p)break;p=e;while(*p==' ')++p;}
    o=Op{kind,static_cast<uint32_t>(v[0]),static_cast<uint32_t>(v[1]),static_cast<uint32_t>(v[2])};
    if(o.kind==OpKind::TreasureSet && o.b==2 && o.c>10)o.c=10;   // local404: a 능력값 saved by local403 (up to 20) reads as 10
    return true;
}
inline std::string serialize(const EditSet &s) {
    std::string out=FileHeader;out+="\n";
    std::wstring name=s.name;for(wchar_t &c:name)if(c==L'\n' || c==L'\r')c=L' ';
    out+="name "+utf8(name)+"\n";
    out+="base "+std::to_string(s.base)+"\n";
    if(!s.file.empty() && s.file.find_first_of(L"\r\n")==std::wstring::npos)out+="file "+utf8(s.file)+"\n";   // s68: an older build skips the line
    for(const Op &o:s.ops)out+=std::string(op_word(o.kind))+" "+std::to_string(o.a)+" "+std::to_string(o.b)+" "+std::to_string(o.c)+"\n";
    return out;
}
inline bool parse(const std::string &text,EditSet &out,unsigned *skipped=nullptr) {
    out=EditSet();unsigned bad=0;size_t pos=0;bool header=false;
    while(pos<=text.size()) {
        size_t end=text.find('\n',pos);if(end==std::string::npos)end=text.size();
        std::string line=text.substr(pos,end-pos);pos=end+1;
        while(!line.empty() && (line.back()=='\r' || line.back()==' '))line.pop_back();
        if(line.size()>=3 && static_cast<unsigned char>(line[0])==0xEF && static_cast<unsigned char>(line[1])==0xBB && static_cast<unsigned char>(line[2])==0xBF)line.erase(0,3);
        if(line.empty()) {if(end==text.size())break;continue;}
        if(!header) {
            if(line==FileHeaderV1)out.legacy_slots=true;else if(line!=FileHeader)return false;
            header=true;continue;
        }
        size_t sp=line.find(' ');std::string word=line.substr(0,sp),rest=sp==std::string::npos?"":line.substr(sp+1);
        if(word=="name") {out.name=widen(rest);continue;}
        if(word=="base") {out.base=atoi(rest.c_str());continue;}
        if(word=="file") {out.file=widen(rest);continue;}
        Op o{};
        if(!parse_op_line(word,rest,o) || !out.put(o))++bad;
        if(end==text.size())break;
    }
    if(skipped)*skipped=bad;
    return header;
}
// ---- applying to the world (game memory, or the fixture's fake world)
struct World {
    uint8_t *root;
    bool (*valid)(uint8_t *);   // original object check (331780 shape: vtable +0x18); the fixture passes its own
    uint8_t *const *by_number=nullptr;   // v5: number -> person built from the slot table (load hooks, before the rebuild refills +0x158)
    bool kept=false;   // baseid-95: a save is being loaded, its own values stay (a gate taken in the game moved its area's home base +0x35)
};
template<class T> inline T &field(uint8_t *o,unsigned off) {return *reinterpret_cast<T *>(o+off);}
inline uint8_t *entry(const World &w,unsigned table,unsigned id) {
    if(!w.root)return nullptr;
    uint8_t *o=*reinterpret_cast<uint8_t **>(w.root+table+static_cast<size_t>(id)*8);
    return o && (!w.valid || w.valid(o))?o:nullptr;
}
inline uint8_t *hex_at(const World &w,unsigned hex) {return hex<HexCount?entry(w,off::HexTable,hex):nullptr;}
inline uint8_t *area_slot(const World &w,unsigned area) {return w.root && area<=MaxArea?*reinterpret_cast<uint8_t **>(w.root+off::AreaTable+static_cast<size_t>(area)*8):nullptr;}   // the object, in use or not
inline uint8_t *area_at(const World &w,unsigned area) {
    if(uint8_t *a=area_slot(w,area))if(new_city(field<uint8_t>(a,off::AreaInitBase)))return a;   // baseid-42: the game's own check knows the number only once the city stands
    return area<=MaxArea?entry(w,off::AreaTable,area):nullptr;
}
inline uint8_t *building_at(const World &w,unsigned id) {return id<=MaxBuilding?entry(w,off::BuildingTable,id):nullptr;}
// v5 officers: person_slot walks the slot table, person_num finds an officer by number (the id every game field holds).
inline uint8_t *person_slot(const World &w,unsigned slot) {return slot<=MaxPerson?entry(w,off::PersonTable,slot):nullptr;}
inline unsigned person_number(uint8_t *p) {return p?field<uint16_t>(p,off::PersonNumber):0;}
inline uint8_t *person_num(const World &w,unsigned n) {
    if(!person_number_ok(n) || !w.root)return nullptr;
    uint8_t *p=w.by_number?w.by_number[n]:entry(w,off::PersonNumbers,n);
    return p && (!w.valid || w.valid(p)) && person_number(p)==n?p:nullptr;
}
// Every officer with a number: f(number, object), slot order.
template<class F> inline void each_person(const World &w,F f) {
    for(unsigned s=0;s<=MaxPerson;++s)if(uint8_t *p=person_slot(w,s)) {const unsigned n=person_number(p);if(person_number_ok(n))f(n,p);}
}
// Number -> object from the slot table (MaxPersonNumber + 1 entries); returns the officers indexed.
inline unsigned build_number_index(const World &w,std::vector<uint8_t *> &out) {
    out.assign(MaxPersonNumber+1,nullptr);unsigned n=0;
    each_person(w,[&](unsigned id,uint8_t *p){if(!out[id]){out[id]=p;++n;}});
    return n;
}
// Slot -> number (v1 edit files stored slot indexes).
inline unsigned number_of_slot(const World &w,unsigned slot) {return person_number(person_slot(w,slot));}
inline uint8_t *force_at(const World &w,unsigned id) {return id<=MaxForce?entry(w,off::ForceTable,id):nullptr;}
inline uint8_t *corps_at(const World &w,unsigned id) {return id<=MaxCorps?entry(w,off::CorpsTable,id):nullptr;}
// A new gate (62..) that stands in the running game: its object, set by the DLL (native_base_create.inl); the game's tables do not hold it.
inline uint8_t *(*extra_base)(unsigned)=nullptr;
// Base 1..51 = city table index, 52..61 = gate whose +0x10 holds that number.
inline uint8_t *base_at(const World &w,unsigned base) {
    if(base>=1 && base<FirstGate)return entry(w,off::CityTable,base);
    // local378: gate +0x10 is the gate number 1..10 (= gate table index, table #0 is an empty gate); the base number is +0x10 + 0x33 (= +0x4E,
    // loader 23FD60; San14Library structs.md 3.8). local377 compared +0x10 with 52..61 and found no gate (local377 run: integrity rule 2 hit
    // exactly the 14 officers in gates, rule 4 counted 51 bases).
    if(base>=FirstGate && base<=MaxBase)for(unsigned i=0;i<11;++i) {uint8_t *g=entry(w,off::GateTable,i);if(g && field<uint8_t>(g,off::GateNumber)+(FirstGate-1)==base)return g;}
    if(new_city(base)) {uint8_t *c=extra_city(base);return field<uint8_t>(c,0x69)?nullptr:c;}   // +0x69: out of use (BaseDead)
    if(base>MaxBase && base<=255 && extra_base)return extra_base(base);
    return nullptr;
}
// The building of a base. A new city's does not stand yet while the structural ops of a new game run, but it takes their values.
inline uint8_t *base_building(const World &w,unsigned b) {
    return new_city(b) && w.root?*reinterpret_cast<uint8_t **>(w.root+off::BuildingTable+static_cast<size_t>(b)*8):building_at(w,b);
}
inline unsigned corps_force(const World &w,unsigned slot) {uint8_t *c=corps_at(w,slot);return c?field<uint8_t>(c,off::CorpsForce):0;}
// Main corps of a force: the live slot of that force with the smallest order (order 1 = 제1군단).
inline unsigned main_corps(const World &w,unsigned force) {
    unsigned best=0,order=256;
    for(unsigned s=1;s<=MaxCorps;++s) {
        uint8_t *c=corps_at(w,s);if(!c || field<uint8_t>(c,off::CorpsForce)!=force)continue;
        unsigned o=field<uint8_t>(c,off::CorpsOrder);if(o && o<order){order=o;best=s;}
    }
    return best;
}
inline bool force_alive(const World &w,unsigned force) {uint8_t *f=force_at(w,force);return f && field<uint16_t>(f,off::ForceRuler)!=0;}
inline unsigned person_force_of(const World &w,uint8_t *p) {
    if(!p)return 0;
    unsigned st=field<uint8_t>(p,off::PersonStatus);
    if(st<StRuler || st>StPlain)return 0;
    return corps_force(w,field<uint8_t>(p,off::PersonCorps));
}
inline unsigned person_force(const World &w,unsigned person) {return person_force_of(w,person_num(w,person));}
inline uint8_t *force_ruler(const World &w,unsigned force) {uint8_t *f=force_at(w,force);return f?person_num(w,field<uint16_t>(f,off::ForceRuler)):nullptr;}
struct Counts {unsigned applied=0,refused=0;};
struct Adjacency {uint16_t slot[8];uint8_t mask;};   // an area's neighbours (+0x56, +0x66), see compute_adjacency
// The home city of an area before the rebuild too: an original area's +0x35 is empty until 332DB0 copies +0x34 into it (an original town
// made a gate was refused at the new game for that, 2026-12-18).
inline unsigned area_city(const World &w,unsigned area) {
    uint8_t *a=area_at(w,area);if(!a)return 0;
    const unsigned first=field<uint8_t>(a,off::AreaInitBase);return first?first:field<uint8_t>(a,off::AreaHomeBase);
}
#include "area_ext_model.h"
#include "base_create_model.h"
// A wall cell of a new gate: base_create made it before the map ops, so the area op finds gate terrain there.
inline bool gate_wall_cell(unsigned area,unsigned terrain) {return area>=FirstFreeArea && terrain==TerrainGate;}
// Map level: terrain (hex +0x10), cell area (hex +0x12, area tile totals +0x76 follow) and area home base (area +0x35).
// `live` refuses cells that hold a facility or an army (the original keeps those on their terrain; same rule as 부동산 개발).
inline bool cell_occupied(const World &w,unsigned hex) {
    uint8_t *h=hex_at(w,hex);if(!h)return true;
    if(field<uint16_t>(h,off::HexFacility))return true;
    for(unsigned id=1;id<=500;++id) {uint8_t *a=entry(w,off::ArmyTable,id);if(a && field<uint16_t>(a,off::ArmyCell)==hex)return true;}
    return false;
}
// v6: the cell is the centre cell (+0x3A) of the area it belongs to.
inline bool area_center_cell(const World &w,unsigned hex) {
    uint8_t *h=hex_at(w,hex);if(!h)return false;
    uint8_t *a=area_at(w,field<uint16_t>(h,off::HexArea));
    return a && field<uint16_t>(a,off::AreaCenter)==hex;
}
#include "place_edit_model.h"   // after cell_occupied (a move checks the armies)
inline bool apply_map_op(const World &w,const Op &o,bool live) {
    if(!op_valid(o))return false;
    switch(o.kind) {
    case OpKind::Terrain: {
        uint8_t *h=hex_at(w,o.a);if(!h)return false;
        uint8_t &t=field<uint8_t>(h,off::HexTerrain);
        if(t==o.b)return true;
        if(!repaintable_terrain(t) || (live && cell_occupied(w,o.a)))return false;
        t=static_cast<uint8_t>(o.b);return true;
    }
    case OpKind::HexArea: {
        uint8_t *h=hex_at(w,o.a);if(!h)return false;
        uint16_t &a=field<uint16_t>(h,off::HexArea);
        if(a==o.b)return true;
        // te1221: a cell with no area may take one once it is passable ground (painted over 통행불가 / 험산 / 절벽 / 급류)
        const bool joins=!a && !impassable_terrain(field<uint8_t>(h,off::HexTerrain)) && paintable_terrain(field<uint8_t>(h,off::HexTerrain));
        if((!a && !joins) || !area_at(w,o.b) || (!paintable_terrain(field<uint8_t>(h,off::HexTerrain)) && !gate_wall_cell(o.b,field<uint8_t>(h,off::HexTerrain))) || field<uint16_t>(h,off::HexFacility))return false;
        if(area_center_cell(w,o.a))return false;   // v6: an area's centre cell never moves (the area would lose its anchor)
        if(uint8_t *from=area_at(w,a)) {uint16_t &n=field<uint16_t>(from,off::AreaTiles);if(n)--n;}
        ++field<uint16_t>(area_at(w,o.b),off::AreaTiles);
        a=static_cast<uint16_t>(o.b);return true;
    }
    case OpKind::AreaBase: {
        uint8_t *a=area_at(w,o.a);if(!a || !base_at(w,o.b))return false;
        if(!w.kept || !base_at(w,field<uint8_t>(a,off::AreaHomeBase)))field<uint8_t>(a,off::AreaHomeBase)=static_cast<uint8_t>(o.b);
        field<uint8_t>(a,off::AreaInitBase)=static_cast<uint8_t>(o.b);return true;
    }
    case OpKind::AreaCreate:return area_created(w,o) || area_place_cell(w,o);   // the DLL wrote its values before the other ops (area_prepare)
    case OpKind::BaseCreate:return base_maker?base_maker(w,o):base_created(w,o);   // the DLL's maker while a new game / load is applied
    case OpKind::AreaKind:return apply_area_kind(w,o);
    case OpKind::BaseState:return true;
    case OpKind::AreaMove:return apply_area_move(w,o,live);
    case OpKind::GateTurn:return apply_gate_turn(w,o,live);
    case OpKind::GateAngle:return apply_gate_angle(w,o);
    case OpKind::BaseStand:return apply_base_stand(w,o);
    case OpKind::AreaVoid:return apply_area_void(w,o);
    default:return false;
    }
}
// baseid-89: +0x165 the force a prisoner was taken from, +0x168 the months he has been one (2E3020).
constexpr unsigned PersonTakenFrom=0x165,PersonHeldMonths=0x168;
// baseid-95: duties by officer number. 시정 of a force (5 rows of 7 from +0x54), 지역 담당관 of an area, 모병 / 훈련 담당 of a city.
constexpr unsigned CouncilRows=5,CouncilSeats=7,CouncilAt=0x54,CouncilStep=0x1E,AreaOfficerAt=0x36,DraftOfficerAt=0xCA,DrillOfficerAt=0xCC;
// ---- structural ops (new game only, before the original rebuild). Same steps as the reference editor's faction plan
// (reference_mod/Editor_Source/san14ce/faction.py, evidence only), written on the runtime objects.
inline void clear_force_record(const World &w,unsigned force) {
    uint8_t *f=force_at(w,force);if(!f)return;
    field<uint16_t>(f,off::ForceRuler)=0;field<uint16_t>(f,off::ForceAdvisor)=0;
    field<uint8_t>(f,off::ForceRank)=static_cast<uint8_t>(EmptyRank);field<uint8_t>(f,off::ForceKingdom)=0;
    for(unsigned i=0;i<31;++i)field<uint16_t>(f,off::ForceBooks+i*2)=0;
    for(unsigned r=0;r<CouncilRows;++r)for(unsigned k=0;k<CouncilSeats;++k)field<uint16_t>(f,CouncilAt+r*CouncilStep+k*2)=0;
    for(unsigned j=1;j<=MaxForce;++j) {
        field<uint8_t>(f,off::ForceFriendBase+j)=static_cast<uint8_t>(j==force?SelfFavor:EmptyFavor);
        field<uint8_t>(f,off::ForceAllianceBase+j)=0;
    }
    for(unsigned j=1;j<=MaxForce;++j) {
        if(j==force)continue;uint8_t *o=force_at(w,j);if(!o)continue;
        field<uint8_t>(o,off::ForceFriendBase+force)=static_cast<uint8_t>(EmptyFavor);
        field<uint8_t>(o,off::ForceAllianceBase+force)=0;
    }
}
inline void clear_governor_of(const World &w,unsigned person) {
    for(unsigned b=1;b<=LastCity;b=next_base(b)) {uint8_t *o=base_at(w,b);if(o && field<uint16_t>(o,off::BaseGovernor)==person)field<uint16_t>(o,off::BaseGovernor)=0;}
}
// v6 「빈 성」 = the original empty city (user 2026-12-03): no troops, no wounded, morale 0; gold, food and durability stay.
inline void empty_base_values(uint8_t *base) {
    field<uint32_t>(base,off::BaseTroops)=0;field<uint32_t>(base,off::BaseWounded)=0;field<uint8_t>(base,off::BaseMorale)=0;
}
inline unsigned pass_treasures(const World &w,unsigned person,unsigned heir,bool fixed_only);   // below (명품)
inline bool remove_force(const World &w,unsigned force,unsigned target) {
    if(!force_alive(w,force) || (target && (target==force || !force_alive(w,target))))return false;
    const unsigned tslot=target?main_corps(w,target):0;
    if(target && !tslot)return false;
    // baseid-95: the seal and the bronze bird belong to a ruler: to the new one (2A44C0), or hidden where the court was
    pass_treasures(w,field<uint16_t>(force_at(w,force),off::ForceRuler),target?field<uint16_t>(force_at(w,target),off::ForceRuler):0u,true);
    bool mine[MaxCorps+1]={};
    for(unsigned s=1;s<=MaxCorps;++s)mine[s]=corps_force(w,s)==force;
    for(unsigned b=1;b<=LastCity;b=next_base(b)) {
        uint8_t *o=base_at(w,b);if(!o)continue;
        unsigned slot=field<uint8_t>(o,off::BaseCorps);if(slot>MaxCorps || !mine[slot])continue;
        field<uint8_t>(o,off::BaseCorps)=static_cast<uint8_t>(tslot);
        if(!target) {field<uint16_t>(o,off::BaseGovernor)=0;empty_base_values(o);}
        if(uint8_t *bd=base_building(w,b)) {
            field<uint8_t>(bd,off::BuildingOwner)=static_cast<uint8_t>(target);
            if(target)field<uint16_t>(bd,off::BuildingDurability)=field<uint16_t>(o,off::BaseDurabilityCap);
        }
    }
    for(unsigned a=1;a<=MaxArea;++a) {uint8_t *o=area_at(w,a);if(o && field<uint8_t>(o,off::AreaInitialForce)==force)field<uint8_t>(o,off::AreaInitialForce)=static_cast<uint8_t>(target);}
    for(unsigned id=FirstFacility;id<=MaxBuilding;++id) {uint8_t *o=building_at(w,id);if(o && field<uint8_t>(o,off::BuildingOwner)==force)field<uint8_t>(o,off::BuildingOwner)=static_cast<uint8_t>(target);}
    each_person(w,[&](unsigned,uint8_t *p) {
        unsigned slot=field<uint8_t>(p,off::PersonCorps),st=field<uint8_t>(p,off::PersonStatus);
        if(slot>MaxCorps || !mine[slot] || ((st<StRuler || st>StPlain) && st!=StCaptive))return;
        field<uint8_t>(p,off::PersonCorps)=static_cast<uint8_t>(tslot);
        if(st==StCaptive) {uint8_t &from=field<uint8_t>(p,PersonTakenFrom);if(from)from=static_cast<uint8_t>(target);return;}   // still held; settle_captives asks by whom
        if(target) {if(st==StRuler || st==StViceroy)field<uint8_t>(p,off::PersonStatus)=StPlain;field<uint8_t>(p,off::PersonPost)=static_cast<uint8_t>(FreePost);}   // baseid-90
        else {
            field<uint8_t>(p,off::PersonStatus)=StFree;field<uint8_t>(p,off::PersonPost)=static_cast<uint8_t>(FreePost);field<uint8_t>(p,off::PersonLoyalty)=0;
            uint16_t &loc=field<uint16_t>(p,off::PersonLocation);
            if(loc>=FirstUnitLocation && loc<FirstAreaLocation)loc=field<uint16_t>(p,off::PersonHome);
        }
    });
    for(unsigned s=1;s<=MaxCorps;++s)if(mine[s])if(uint8_t *c=corps_at(w,s)) {field<uint8_t>(c,off::CorpsForce)=0;field<uint8_t>(c,off::CorpsOrder)=0;field<uint16_t>(c,off::CorpsLeader)=0;}
    clear_force_record(w,force);
    return true;
}
inline bool merge_corps(const World &w,unsigned slot) {
    unsigned force=corps_force(w,slot);if(!force)return false;
    unsigned main=main_corps(w,force);if(!main || main==slot)return false;
    for(unsigned b=1;b<=LastCity;b=next_base(b)) {uint8_t *o=base_at(w,b);if(o && field<uint8_t>(o,off::BaseCorps)==slot)field<uint8_t>(o,off::BaseCorps)=static_cast<uint8_t>(main);}
    each_person(w,[&](unsigned,uint8_t *p) {
        if(field<uint8_t>(p,off::PersonCorps)!=slot)return;
        unsigned st=field<uint8_t>(p,off::PersonStatus);if((st<StRuler || st>StPlain) && st!=StCaptive)return;   // baseid-95: its captives too
        field<uint8_t>(p,off::PersonCorps)=static_cast<uint8_t>(main);
        if(st==StViceroy)field<uint8_t>(p,off::PersonStatus)=StPlain;
    });
    if(uint8_t *c=corps_at(w,slot)) {field<uint8_t>(c,off::CorpsForce)=0;field<uint8_t>(c,off::CorpsOrder)=0;field<uint16_t>(c,off::CorpsLeader)=0;}
    return true;
}
// ---- v11 군단 편제 (user 2026-12-04 「한 세력내에서 군단 편제도 할 수 있었으면 좋겠어 (1군단 = 군주 직할대, 2군단 군단장 2군단 보유성등 ..)」).
// Written at the scenario start like merge_corps (before the original rebuild 331FE0; after a NewForce in the deferred replay).
//   CorpsNew: force a, leader b (any 태수·일반 of a; one living elsewhere moves to c), first base c -> a dead corps slot (1..45: the original 2D9A50 skips 0, 46..50 and 51),
//     cleared as the original 228670 clears one (San14Library structs.md 3.10), then force a, the next free order 2..8, leader b (status 2 도독);
//     base c and its own serving officers (태수·일반 living there) go into it.
//   CorpsLeader: force a, order b (2..8; 제1군단 is the ruler's), officer c of that corps -> c leads it (status 2), the old leader becomes
//     태수 when he governs a base, else 일반. The new leader governs the base he lives in (leader_governs), as CorpsNew's leader does.
//   CorpsBase: base a -> the corps of order b of the base's own force, with its serving officers. A base where a ruler or corps leader lives
//     stays (a corps never loses its leader's base, so no corps is left without a base).
inline unsigned base_force(const World &w,unsigned base);   // below (the base's corps -> force)
inline unsigned corps_of_order(const World &w,unsigned force,unsigned order) {
    for(unsigned s=1;s<=MaxCorps;++s)if(uint8_t *c=corps_at(w,s))
        if(field<uint8_t>(c,off::CorpsForce)==force && field<uint8_t>(c,off::CorpsOrder)==order)return s;
    return 0;
}
inline unsigned corps_count(const World &w,unsigned force) {
    unsigned n=0;for(unsigned s=1;s<=MaxCorps;++s)if(corps_force(w,s)==force)++n;return n;
}
inline unsigned next_corps_order(const World &w,unsigned force) {
    for(unsigned o=2;o<=MaxCorpsPerForce;++o)if(!corps_of_order(w,force,o))return o;
    return 0;
}
// local391 (user 2026-12-05 「여전히 군단신설 누르면 도시가 다 회색」; log corps_new_open 0x20100 = no free slot): entry() returns only objects
// that pass the game's alive test (World::valid), so a dead corps record - the free one the original 2D9A50 takes (331780 alive test
// false) - was invisible. corps_raw reads the pointer without that test; a slot is free when its record is dead (or, without the test as in
// the fixtures, when no base and no serving officer uses it).
inline uint8_t *corps_raw(const World &w,unsigned id) {
    return w.root && id<=MaxCorps?*reinterpret_cast<uint8_t **>(w.root+off::CorpsTable+static_cast<size_t>(id)*8):nullptr;
}
inline unsigned free_corps_slot(const World &w) {
    bool used[46]={};
    for(unsigned b=1;b<=LastCity;b=next_base(b))if(uint8_t *o=base_at(w,b)) {const unsigned s=field<uint8_t>(o,off::BaseCorps);if(s<46)used[s]=true;}
    each_person(w,[&](unsigned,uint8_t *p) {const unsigned st=field<uint8_t>(p,off::PersonStatus),s=field<uint8_t>(p,off::PersonCorps);if(st>=StRuler && st<=StPlain && s<46)used[s]=true;});
    for(unsigned s=1;s<=45;++s) {
        uint8_t *c=corps_raw(w,s);if(!c || used[s])continue;
        if(!w.valid || !w.valid(c))return s;
    }
    return 0;
}
inline void clear_corps_record(uint8_t *c) {   // the original corps clear 228670 (size 0x2C)
    memset(c+0x10,0,0x1B);   // +0x10..+0x2A (the original leaves +0x2B)
    field<uint8_t>(c,0x17)=1;field<uint8_t>(c,0x1B)=0xFF;   // +0x14 dword 1<<24 (위임 1), +0x18 dword 0xFF<<24 (권한 0xFF)
    field<uint32_t>(c,0x1C)=0x7FFFFFFFu;field<uint16_t>(c,0x28)=0xFFFF;
}
inline bool base_holds_leader(const World &w,unsigned base) {   // a ruler or corps leader lives in the base
    bool held=false;
    each_person(w,[&](unsigned,uint8_t *p) {
        const unsigned st=field<uint8_t>(p,off::PersonStatus);
        if((st==StRuler || st==StViceroy) && field<uint16_t>(p,off::PersonHome)==base)held=true;
    });
    return held;
}
inline void move_base_corps(const World &w,unsigned base,unsigned slot) {
    uint8_t *o=base_at(w,base);if(!o)return;
    field<uint8_t>(o,off::BaseCorps)=static_cast<uint8_t>(slot);
    each_person(w,[&](unsigned,uint8_t *p) {
        const unsigned st=field<uint8_t>(p,off::PersonStatus);
        if((st==StGovernor || st==StPlain || st==StViceroy) && field<uint16_t>(p,off::PersonHome)==base)field<uint8_t>(p,off::PersonCorps)=static_cast<uint8_t>(slot);
    });
}
inline bool governs_a_base(const World &w,unsigned person) {
    for(unsigned b=1;b<=LastCity;b=next_base(b))if(uint8_t *o=base_at(w,b))if(field<uint16_t>(o,off::BaseGovernor)==person)return true;
    return false;
}
// A corps leader governs the base he lives in (the original governor order 255A10: 군주, then 도독) unless a ruler lives there; the governor he
// replaces becomes 일반 unless he governs another base.
inline void leader_governs(const World &w,unsigned leader,unsigned base) {
    uint8_t *o=base_at(w,base);if(!o)return;
    bool ruler=false;each_person(w,[&](unsigned,uint8_t *p){if(field<uint8_t>(p,off::PersonStatus)==StRuler && field<uint16_t>(p,off::PersonHome)==base)ruler=true;});
    if(ruler)return;
    const unsigned old=field<uint16_t>(o,off::BaseGovernor);
    field<uint16_t>(o,off::BaseGovernor)=static_cast<uint16_t>(leader);
    if(uint8_t *q=old && old!=leader?person_num(w,old):nullptr)
        if(field<uint8_t>(q,off::PersonStatus)==StGovernor && !governs_a_base(w,old))field<uint8_t>(q,off::PersonStatus)=StPlain;
}
// v11 local388 (user 2026-12-05 「새군단 누르면 군단장에다 회색만떠버려」): the base comes first (one where no ruler or corps leader lives),
// then any 태수·일반 of the force leads it; one living elsewhere moves there (home and location), and the base he governed takes another
// officer living there (【태수우선】 first) or none.
inline bool corps_base_ok(const World &w,unsigned force,unsigned base) {
    return force_alive(w,force) && base_at(w,base) && base_force(w,base)==force && !base_holds_leader(w,base) &&
        corps_count(w,force)<MaxCorpsPerForce && next_corps_order(w,force) && free_corps_slot(w);
}
inline bool corps_new_check(const World &w,unsigned force,unsigned leader,unsigned base) {
    uint8_t *p=person_num(w,leader);if(!p || !corps_base_ok(w,force,base))return false;
    const unsigned st=field<uint8_t>(p,off::PersonStatus);
    return (st==StGovernor || st==StPlain) && person_force_of(w,p)==force;
}
inline void repick_governor(const World &w,unsigned base,unsigned leaving) {
    uint8_t *o=base_at(w,base);if(!o || field<uint16_t>(o,off::BaseGovernor)!=leaving)return;
    unsigned pick=0;bool first=false;
    each_person(w,[&](unsigned n,uint8_t *q) {
        const unsigned st=field<uint8_t>(q,off::PersonStatus);
        if(n==leaving || (st!=StGovernor && st!=StPlain) || field<uint16_t>(q,off::PersonHome)!=base)return;
        const bool f=(field<uint8_t>(q,PersonFlags)&1u)!=0;
        if(!pick || (f && !first)) {pick=n;first=f;}
    });
    field<uint16_t>(o,off::BaseGovernor)=static_cast<uint16_t>(pick);
    if(uint8_t *q=person_num(w,pick))field<uint8_t>(q,off::PersonStatus)=StGovernor;
}
inline bool apply_corps_new(const World &w,const Op &o) {
    if(!op_valid(o) || !corps_new_check(w,o.a,o.b,o.c))return false;
    const unsigned slot=free_corps_slot(w),order=next_corps_order(w,o.a);
    {   // a leader living elsewhere moves to the new corps' base first
        uint8_t *p=person_num(w,o.b);uint16_t &home=field<uint16_t>(p,off::PersonHome);
        if(home!=o.c) {const unsigned old=home;repick_governor(w,old,o.b);home=static_cast<uint16_t>(o.c);field<uint16_t>(p,off::PersonLocation)=static_cast<uint16_t>(o.c);}
    }
    uint8_t *c=corps_raw(w,slot);if(!c)return false;clear_corps_record(c);
    field<uint8_t>(c,off::CorpsForce)=static_cast<uint8_t>(o.a);field<uint8_t>(c,off::CorpsOrder)=static_cast<uint8_t>(order);
    field<uint16_t>(c,off::CorpsLeader)=static_cast<uint16_t>(o.b);
    move_base_corps(w,o.c,slot);
    uint8_t *p=person_num(w,o.b);field<uint8_t>(p,off::PersonStatus)=StViceroy;field<uint8_t>(p,off::PersonCorps)=static_cast<uint8_t>(slot);
    leader_governs(w,o.b,o.c);
    return true;
}
inline bool apply_corps_leader(const World &w,const Op &o) {
    if(!op_valid(o))return false;
    const unsigned slot=corps_of_order(w,o.a,o.b);uint8_t *c=corps_at(w,slot),*p=person_num(w,o.c);
    if(!slot || !c || !p || field<uint8_t>(p,off::PersonCorps)!=slot)return false;
    const unsigned st=field<uint8_t>(p,off::PersonStatus);if(st!=StGovernor && st!=StPlain)return false;
    const unsigned old=field<uint16_t>(c,off::CorpsLeader);
    field<uint16_t>(c,off::CorpsLeader)=static_cast<uint16_t>(o.c);field<uint8_t>(p,off::PersonStatus)=StViceroy;
    leader_governs(w,o.c,field<uint16_t>(p,off::PersonHome));
    if(uint8_t *q=person_num(w,old))if(field<uint8_t>(q,off::PersonStatus)==StViceroy)field<uint8_t>(q,off::PersonStatus)=governs_a_base(w,old)?StGovernor:StPlain;
    return true;
}
inline bool apply_corps_base(const World &w,const Op &o) {
    if(!op_valid(o))return false;
    const unsigned force=base_force(w,o.a),slot=force?corps_of_order(w,force,o.b):0;
    uint8_t *base=base_at(w,o.a);
    if(!slot || !base || field<uint8_t>(base,off::BaseCorps)==slot || base_holds_leader(w,o.a))return false;
    move_base_corps(w,o.a,slot);
    return true;
}
// v11 태수: GovernorSet base a, officer b living there (태수·일반 of the base's force; never a base where a ruler or corps leader lives: they
// govern it) -> b governs it (status 3) with 【태수우선】 on, so the original's own re-selection (255A10 order) keeps him; the other officers
// of that base lose the bit, the old governor becomes 일반 unless he governs another base.
inline bool governor_set_check(const World &w,unsigned base,unsigned person) {
    uint8_t *o=base_at(w,base),*p=person_num(w,person);if(!o || !p)return false;
    const unsigned st=field<uint8_t>(p,off::PersonStatus),f=base_force(w,base);
    return f && (st==StGovernor || st==StPlain) && person_force_of(w,p)==f && field<uint16_t>(p,off::PersonHome)==base && !base_holds_leader(w,base);
}
inline bool apply_governor_set(const World &w,const Op &o) {
    if(!op_valid(o) || !governor_set_check(w,o.a,o.b))return false;
    uint8_t *base=base_at(w,o.a),*p=person_num(w,o.b);
    const unsigned old=field<uint16_t>(base,off::BaseGovernor);
    field<uint16_t>(base,off::BaseGovernor)=static_cast<uint16_t>(o.b);
    each_person(w,[&](unsigned n,uint8_t *q) {if(n!=o.b && field<uint16_t>(q,off::PersonHome)==o.a)field<uint8_t>(q,PersonFlags)&=static_cast<uint8_t>(~1u);});
    if(uint8_t *q=old && old!=o.b?person_num(w,old):nullptr)
        if(field<uint8_t>(q,off::PersonStatus)==StGovernor && !governs_a_base(w,old))field<uint8_t>(q,off::PersonStatus)=StPlain;
    field<uint8_t>(p,off::PersonStatus)=StGovernor;field<uint8_t>(p,PersonFlags)|=1u;
    return true;
}
// Post offered to an officer of the force (v11 「관직도 군주 작위따라서」): the post's 관작 +0x37 (1 황제 .. 9 없음) is at or below the ruler's
// rank and its 체계 +0x3D is 0. A 천공장군 / 후작 / 제독 force (rank 10..12) is offered the other systems' posts (which system belongs to
// which 국호 is not confirmed). Post records: world +0x784F8 (88 bytes, San14Library rules_people.md 8.3).
constexpr unsigned PostTable=0x784F8,RankTable=0x78490,PostRankReq=0x37,PostSystem=0x3D;
inline bool post_offered(const World &w,unsigned force,unsigned post) {
    uint8_t *e=post>=1 && post<=MaxPost?entry(w,PostTable,post):nullptr,*f=force_at(w,force);if(!e || !f)return false;
    const unsigned rank=field<uint8_t>(f,off::ForceRank),req=field<uint8_t>(e,PostRankReq),sys=field<uint8_t>(e,PostSystem);
    if(rank>=1 && rank<=9)return sys==0 && req>=rank;   // a lower number is a higher rank
    return sys!=0;
}
// Rulers and corps leaders never move, retire or die here: the force or corps would be left headless.
inline bool person_editable(const World &w,unsigned id) {
    uint8_t *p=person_num(w,id);if(!p)return false;
    unsigned st=field<uint8_t>(p,off::PersonStatus);
    return st==StGovernor || st==StPlain || st==StFree;
}
inline bool person_movable(const World &w,unsigned id) {   // a prisoner can be moved, freed or killed too
    uint8_t *p=person_num(w,id);return person_editable(w,id) || (p && field<uint8_t>(p,off::PersonStatus)==StCaptive);
}
// baseid-95: what the others keep of a dead officer (the end of 2979B0): nobody likes, dislikes or is married to him; of sworn siblings one alone is
// no sibling any more, and when he stood for the group the eldest left does.
inline void forget_dead(const World &w,unsigned dead) {
    const auto drop=[&](uint8_t *p,unsigned at) {
        uint16_t kept[8]={};unsigned n=0;bool found=false;
        for(unsigned k=0;k<8;++k) {const uint16_t v=field<uint16_t>(p,at+k*2);if(v==dead)found=true;else if(v)kept[n++]=v;}
        if(found)for(unsigned k=0;k<8;++k)field<uint16_t>(p,at+k*2)=kept[k];
    };
    uint8_t *gone=person_num(w,dead);if(!gone || !dead)return;
    const unsigned group=field<uint16_t>(gone,off::PersonSworn);std::vector<std::pair<unsigned,unsigned>> left;   // birth year, number
    each_person(w,[&](unsigned id,uint8_t *p) {
        if(id==dead)return;
        drop(p,off::PersonLikes);drop(p,off::PersonHates);
        if(field<uint16_t>(p,off::PersonSpouse)==dead)field<uint16_t>(p,off::PersonSpouse)=0;
        if(group && field<uint16_t>(p,off::PersonSworn)==group)left.push_back({field<uint16_t>(p,off::PersonBirth),id});
    });
    if(left.size()==1 || (left.size()>1 && group==dead)) {
        const unsigned head=left.size()==1?0u:std::min_element(left.begin(),left.end())->second;
        for(const auto &v:left)field<uint16_t>(person_num(w,v.second),off::PersonSworn)=static_cast<uint16_t>(head);
    }
}
// baseid-95: a dead officer as the scenarios have them: nowhere, in no corps, without a post.
inline void bury(const World &w,uint8_t *p) {
    forget_dead(w,person_number(p));
    field<uint8_t>(p,off::PersonStatus)=StDead;field<uint8_t>(p,off::PersonCorps)=0;field<uint8_t>(p,off::PersonPost)=static_cast<uint8_t>(FreePost);field<uint8_t>(p,off::PersonLoyalty)=0;
    field<uint16_t>(p,off::PersonHome)=0;field<uint16_t>(p,off::PersonLocation)=0;field<uint8_t>(p,PersonTakenFrom)=field<uint8_t>(p,PersonHeldMonths)=0;
}
inline bool apply_person(const World &w,const Op &o) {
    if(!person_movable(w,o.a))return false;
    uint8_t *p=person_num(w,o.a);
    if(field<uint8_t>(p,off::PersonStatus)==StCaptive && (o.kind==OpKind::PersonMove || o.kind==OpKind::PersonFree || o.kind==OpKind::PersonKill))
        field<uint8_t>(p,PersonTakenFrom)=field<uint8_t>(p,PersonHeldMonths)=0;
    const unsigned st=field<uint8_t>(p,off::PersonStatus);
    switch(o.kind) {
    case OpKind::PersonMove: {
        unsigned slot=main_corps(w,o.b);if(!slot || !force_alive(w,o.b))return false;
        unsigned home=o.c;
        uint8_t *b=home?base_at(w,home):nullptr;
        if(!b || corps_force(w,field<uint8_t>(b,off::BaseCorps))!=o.b) {
            uint8_t *ruler=force_ruler(w,o.b);
            home=ruler?field<uint16_t>(ruler,off::PersonHome):0;
            if(!land_base(home))return false;
        }
        if(st==StGovernor)clear_governor_of(w,o.a);
        // baseid-90 (user 2026-12-19 「무장들 관직 가진채로 세력바꾸면 관직 해제되어야겠지」): a post is the old force's
        if(st==StFree || st==StCaptive || corps_force(w,field<uint8_t>(p,off::PersonCorps))!=o.b)field<uint8_t>(p,off::PersonPost)=static_cast<uint8_t>(FreePost);
        if(b && home==o.c)slot=field<uint8_t>(b,off::BaseCorps);else if(uint8_t *h=base_at(w,home))slot=field<uint8_t>(h,off::BaseCorps);   // baseid-95: the corps of the base he comes to
        field<uint8_t>(p,off::PersonCorps)=static_cast<uint8_t>(slot);field<uint8_t>(p,off::PersonStatus)=StPlain;
        field<uint16_t>(p,off::PersonHome)=static_cast<uint16_t>(home);field<uint16_t>(p,off::PersonLocation)=static_cast<uint16_t>(home);
        field<uint8_t>(p,off::PersonLoyalty)=100;
        return true;
    }
    case OpKind::PersonFree:
    case OpKind::PersonKill: {
        if(o.kind==OpKind::PersonKill) {   // baseid-95: what he held goes to his ruler (a prisoner's to the one who holds him), as 2C00D0 does, else it is hidden there
            const unsigned f=st==StCaptive?base_force(w,field<uint16_t>(p,off::PersonHome)):person_force_of(w,p);
            pass_treasures(w,o.a,force_alive(w,f)?field<uint16_t>(force_at(w,f),off::ForceRuler):0u,false);
        }
        if(st==StGovernor)clear_governor_of(w,o.a);
        field<uint8_t>(p,off::PersonCorps)=0;field<uint8_t>(p,off::PersonPost)=static_cast<uint8_t>(FreePost);field<uint8_t>(p,off::PersonLoyalty)=0;
        field<uint8_t>(p,off::PersonStatus)=o.kind==OpKind::PersonKill?StDead:StFree;
        if(o.kind==OpKind::PersonKill) {bury(w,p);return true;}
        uint16_t &loc=field<uint16_t>(p,off::PersonLocation);
        if(loc>=FirstUnitLocation && loc<FirstAreaLocation)loc=field<uint16_t>(p,off::PersonHome);
        return true;
    }
    default:return false;
    }
}
// baseid-89 (user 2026-12-19 「세력1에서 세력2 도시로 가면 포로로 갈건지 세력2무장으로 갈건지 재야로 갈건지 선택해서」): what the original's 2E3020
// leaves of an officer taken by the holder of a base: no post, status 6, held there, his corps stays, the force he came from in +0x165 when it
// has more than one base left.
// baseid-91 (user 2026-12-19 「포로 선택하면 원소속세력을 선택하게하고 조조군(해당성세력) 이외 세력을 선택하게 해야해」): b = the force he is of, so 재야
// and an officer of the holder can be one too; he gets that force's first corps and 90 loyalty (100 could never be talked over, rules_people 4절).
inline bool apply_capture(const World &w,const Op &o) {
    uint8_t *p=person_movable(w,o.a)?person_num(w,o.a):nullptr,*b=base_at(w,o.c);if(!p || !b)return false;
    const unsigned st=field<uint8_t>(p,off::PersonStatus),by=corps_force(w,field<uint8_t>(b,off::BaseCorps)),was=corps_force(w,field<uint8_t>(p,off::PersonCorps)),from=o.b?o.b:was;
    if((!o.b && st!=StGovernor && st!=StPlain) || !by || !from || by==from || !force_alive(w,from))return false;
    if(st==StGovernor)clear_governor_of(w,o.a);
    if(from!=was) {const unsigned slot=main_corps(w,from);if(!slot)return false;field<uint8_t>(p,off::PersonCorps)=static_cast<uint8_t>(slot);field<uint8_t>(p,off::PersonLoyalty)=90;}
    unsigned bases=0;for(unsigned k=1;k<=LastCity;k=next_base(k))if(uint8_t *x=base_at(w,k))bases+=corps_force(w,field<uint8_t>(x,off::BaseCorps))==from;
    field<uint8_t>(p,off::PersonPost)=static_cast<uint8_t>(FreePost);field<uint8_t>(p,off::PersonStatus)=StCaptive;
    field<uint16_t>(p,off::PersonHome)=static_cast<uint16_t>(o.c);field<uint16_t>(p,off::PersonLocation)=static_cast<uint16_t>(o.c);
    field<uint8_t>(p,PersonHeldMonths)=0;field<uint8_t>(p,PersonTakenFrom)=static_cast<uint8_t>(bases>1?from:0u);
    return true;
}
// Base owner (v2): the base, its building and the areas that start under it go to `force` (0 = no owner). Refused when the base is
// the old force's last base or its ruler's home (disband or absorb the force instead), or when the new force has no corps.
// Officers of the old force who live or stand there move to their ruler's home base; a governor of the old force is cleared.
inline unsigned base_force(const World &w,unsigned base) {uint8_t *o=base_at(w,base);return o?corps_force(w,field<uint8_t>(o,off::BaseCorps)):0;}
// local379 (user 2026-12-03 「관문은 거점상세 누르면 관문이 속한 본성 병사가 편집되고」): the base a map click picks. A city or gate stands on
// 7 cells whose +0x1A holds its base number (<= 61, San14Library structs.md 칸 +0x1A); those cells pick that base (so a gate's own cells pick
// the gate), every other cell picks its area's home city as before (0 = none).
inline unsigned cell_base(const World &w,unsigned hex) {
    uint8_t *h=hex_at(w,hex);if(!h)return 0;
    const unsigned f=field<uint16_t>(h,off::HexFacility);
    if(f>=1 && f<=LastCity && base_at(w,f))return f;
    uint8_t *a=area_at(w,field<uint16_t>(h,off::HexArea));
    return a?field<uint8_t>(a,off::AreaHomeBase):0;
}
// v11 local388 (user 2026-12-05 「낙양을 빈성으로 만들었는데 관에 있는 무장들이 재야로 해제가 안되서 … 낙양 소속 관들이 해제됐음 좋겠어」): a city's
// gates = the gates whose building cell lies in an area of that city (map data: no area has a gate as its home base; 호뢰관·함곡관 stand
// in 낙양's areas, 동관 in 장안's). The panel moves them with the city when it empties or changes owner, as the original moves a base's
// list with it (2DA030 / 2D9A50).
inline std::vector<unsigned> city_gates(const World &w,unsigned city) {
    std::vector<unsigned> out;if(!city_number(city))return out;
    for(unsigned g=FirstGate;g<=MaxBase;++g) {
        uint8_t *bd=base_at(w,g)?building_at(w,g):nullptr;if(!bd)continue;
        uint8_t *h=hex_at(w,field<uint16_t>(bd,off::BuildingCell));if(!h)continue;
        uint8_t *a=area_at(w,field<uint16_t>(h,off::HexArea));
        if(a && area_city(w,field<uint16_t>(h,off::HexArea))==city)out.push_back(g);   // baseid-95: area_city, +0x35 is still empty at a new game
    }
    return out;
}
inline bool apply_base_owner_one(const World &w,unsigned base,unsigned force) {
    uint8_t *o=base_at(w,base);if(!o)return false;
    const unsigned old=base_force(w,base);
    if(old==force)return true;
    if(force && !force_alive(w,force))return false;
    const unsigned slot=force?main_corps(w,force):0;
    if(force && !slot)return false;
    unsigned ruler_home=0;
    if(old) {
        unsigned others=0;
        for(unsigned b=1;b<=LastCity;b=next_base(b))if(b!=base && base_force(w,b)==old)++others;
        uint8_t *ruler=force_alive(w,old)?force_ruler(w,old):nullptr;
        ruler_home=ruler?field<uint16_t>(ruler,off::PersonHome):0;
        if(!others || !ruler_home || ruler_home==base)return false;
        if(!force && base_holds_leader(w,base))return false;   // local391: a corps leader's base is not emptied (his corps would lose its seat)
        each_person(w,[&](unsigned id,uint8_t *p) {
            const unsigned st=field<uint8_t>(p,off::PersonStatus);
            if(st<StRuler || st>StPlain || corps_force(w,field<uint8_t>(p,off::PersonCorps))!=old)return;
            uint16_t &home=field<uint16_t>(p,off::PersonHome),&loc=field<uint16_t>(p,off::PersonLocation);
            if(!force && home==base) {   // local391 (user 「빈땅으로 만들면 태수도 해제되어야지. 그리고 무장들 재야처리」): 재야 at that base
                field<uint8_t>(p,off::PersonStatus)=StFree;field<uint8_t>(p,off::PersonCorps)=0;
                field<uint8_t>(p,off::PersonPost)=static_cast<uint8_t>(FreePost);field<uint8_t>(p,off::PersonLoyalty)=0;
                if(loc>=FirstUnitLocation && loc<FirstAreaLocation)loc=static_cast<uint16_t>(base);
                return;
            }
            if(home==base)home=static_cast<uint16_t>(ruler_home);
            if(loc==base)loc=static_cast<uint16_t>(ruler_home);
            if(st==StGovernor && field<uint16_t>(o,off::BaseGovernor)==id)field<uint8_t>(p,off::PersonStatus)=StPlain;
        });
    }
    field<uint8_t>(o,off::BaseCorps)=static_cast<uint8_t>(slot);
    field<uint16_t>(o,off::BaseGovernor)=0;
    if(!force)empty_base_values(o);
    if(uint8_t *bd=base_building(w,base)) {
        field<uint8_t>(bd,off::BuildingOwner)=static_cast<uint8_t>(force);
        if(force)field<uint16_t>(bd,off::BuildingDurability)=field<uint16_t>(o,off::BaseDurabilityCap);
    }
    for(unsigned a=1;a<=MaxArea;++a) {uint8_t *ar=area_at(w,a);if(ar && area_city(w,a)==base)field<uint8_t>(ar,off::AreaInitialForce)=static_cast<uint8_t>(force);}
    return true;
}
// Base owner of a city takes its gates of the same force with it (local391: in the model, so files saved before local388 replay the same;
// city_gates). Refused as a whole when the old force would keep no base.
inline bool apply_base_owner(const World &w,unsigned base,unsigned force) {
    const unsigned old=base_force(w,base);
    std::vector<unsigned> gates;
    if(old && old!=force && city_number(base))for(unsigned g:city_gates(w,base))if(base_force(w,g)==old && !base_holds_leader(w,g))gates.push_back(g);
    if(!gates.empty()) {
        unsigned rest=0;for(unsigned b=1;b<=LastCity;b=next_base(b))if(b!=base && base_force(w,b)==old && std::find(gates.begin(),gates.end(),b)==gates.end())++rest;
        if(!rest)return false;
    }
    if(!apply_base_owner_one(w,base,force))return false;
    for(unsigned g:gates)apply_base_owner_one(w,g,force);
    return true;
}
// local384 (user 2026-12-03 「편집기에서 다 하나씩 건드리고 새로 시작하고 몇턴 돌려봤으니까 또 틀린거 있는지」): the independence call
// 2DA030 moves the base's whole base list to the new force (2D9A50; San14Library rules_tribes.md 16절 (2)), and for 낙양 that list held
// the gates 53..55. Their governors, officers of the old force, stayed in gates the new force now owns (local383 run: integrity rule 2
// officer 89 in base 55, rule 5 governors 748 / 392 of bases 53 / 54). After the call every base that changed to the new force sends the
// old force's officers who live or stand there to their ruler's home base and loses an old-force governor, as 「주인 바꾸기」 does
// (apply_base_owner). `before` = base_force of every base before the call. Returns the officers moved.
inline unsigned rehome_after_new_force(const World &w,const std::vector<unsigned> &before,unsigned made) {
    unsigned moved=0;
    for(unsigned b=1;b<=LastCity && b<before.size();b=next_base(b)) {
        const unsigned old=before[b];
        uint8_t *o=base_at(w,b);
        if(!o || !old || old==made || base_force(w,b)!=made)continue;
        uint8_t *ruler=force_alive(w,old)?force_ruler(w,old):nullptr;
        const unsigned home=ruler?field<uint16_t>(ruler,off::PersonHome):0u;
        if(!land_base(home) || home==b || base_force(w,home)!=old)continue;   // nowhere to go
        each_person(w,[&](unsigned id,uint8_t *p) {
            const unsigned st=field<uint8_t>(p,off::PersonStatus);
            if(st<=StRuler || st>StPlain || person_force_of(w,p)!=old)return;
            uint16_t &h=field<uint16_t>(p,off::PersonHome),&loc=field<uint16_t>(p,off::PersonLocation);
            if(h!=b && loc!=b)return;
            if(field<uint16_t>(o,off::BaseGovernor)==id) {   // as apply_base_owner: only this base's governor is demoted
                field<uint16_t>(o,off::BaseGovernor)=0;if(st==StGovernor)field<uint8_t>(p,off::PersonStatus)=StPlain;}
            if(h==b)h=static_cast<uint16_t>(home);
            if(loc==b)loc=static_cast<uint16_t>(home);
            ++moved;
        });
    }
    return moved;
}
// 2026-12-21 무소속 (user 「거점이나 항구 영역을 재조정할 수 있는데 그때마다 세력 소속으로 색칠되는게 아쉽다 … 무소속세력으로 둘 수 있는
// 인터페이스」, proposal 8절, 「1~3단계와 무소속 함께」): areaneutral <area> 0 <1 무소속 | 0 성을 따라감>, keyed by the area. A 무소속 area's cells start
// with owner 0 (무주, as 63 % of a shipped save's cells; the area's owner is its centre cell's, 22E260), while its home city (+0x35) stays, as
// the original keeps it for an unowned area (186E60 puts +0x34 back there). Only a town, a port or plain land: a city's or gate's own area
// follows its base (「빈 땅으로」 is the base owner op). The area's scenario force byte (+0x6A) is not written: what the original new game
// reads from it is not known yet (PC check), and the cell owners are what the game plays with and saves.
inline bool area_can_be_neutral(const World &w,unsigned area) {
    uint8_t *a=area_at(w,area);if(!a)return false;
    uint8_t *c=hex_at(w,field<uint16_t>(a,off::AreaCenter));if(!c)return false;
    const unsigned t=field<uint8_t>(c,off::HexTerrain);
    return t!=TerrainCity && t!=TerrainGate;
}
inline std::vector<uint8_t> neutral_areas(const std::vector<Op> *ops) {   // [area] = 1 when the last areaneutral of the area says 무소속
    std::vector<uint8_t> out(MaxArea+1,0);
    if(ops)for(const Op &o:*ops)if(o.kind==OpKind::AreaNeutral && o.a>=1 && o.a<=MaxArea)out[o.a]=o.c?1u:0u;
    return out;
}
// Live preview only (the edit screen is never played): cell owner (hex +0x14) = force of the cell's area home base, the start state
// the original rebuild derives at a new game (0 for a 무소속 area of `ops`). Returns the cells changed.
inline unsigned recompute_owners(const World &w,const std::vector<Op> *ops=nullptr) {
    unsigned area_force[MaxArea+1]={};
    const std::vector<uint8_t> neutral=neutral_areas(ops);
    for(unsigned a=1;a<=MaxArea;++a)if(uint8_t *ar=area_at(w,a))area_force[a]=neutral[a] && area_can_be_neutral(w,a)?0u:base_force(w,field<uint8_t>(ar,off::AreaHomeBase));
    unsigned changed=0;
    for(unsigned h=0;h<HexCount;++h) {
        uint8_t *x=hex_at(w,h);if(!x)continue;
        const unsigned a=field<uint16_t>(x,off::HexArea);if(!a || a>MaxArea)continue;
        uint8_t &owner=field<uint8_t>(x,off::HexOwner);
        if(owner!=area_force[a]) {owner=static_cast<uint8_t>(area_force[a]);++changed;}
    }
    return changed;
}
// Officer field (v4). 충성 only for officers who serve a ruler (군주 / 재야 / 포로 have none). A changed ability keeps 성장여유 = 100 - ability
// when the officer had that relation before (the reference editor writes it so; another value is left as it is).
inline unsigned person_field_bias(const PersonField &f) {return f.size==5?InnerBias:f.size==6?MeritBias:0;}
inline unsigned read_person_field(uint8_t *p,const PersonField &f) {
    if(!f.size)return field<uint8_t>(p,f.offset)&1u;   // v11 bit field (태수 우선)
    if(f.size==5 || f.size==6) {const int v=field<int16_t>(p,f.offset)+static_cast<int>(person_field_bias(f));return static_cast<unsigned>(std::max(0,std::min(static_cast<int>(f.max),v)));}   // local408 내면, local409 시작 공로
    return f.size==4?field<uint32_t>(p,f.offset):f.size==2?field<uint16_t>(p,f.offset):field<uint8_t>(p,f.offset);
}
inline bool person_field_allowed(const World &w,unsigned person,unsigned id) {
    uint8_t *p=person_num(w,person);const PersonField *f=person_field(id);if(!p || !f)return false;
    const unsigned st=field<uint8_t>(p,off::PersonStatus);
    if(id==FieldPost || id==FieldGovernorFirst)return st==StViceroy || st==StGovernor || st==StPlain;   // v11: serving officers below the ruler
    if(id>=FieldMeritRank && id<=FieldMeritArea)return st>=StViceroy && st<=StDead;   // local409: non-ruler officers (ranks/merit kept across states)
    if(id>=FieldYear)return true;   // v5: years for every officer (a dead or not yet appeared one is revived after them)
    if(id==FieldLoyalty)return st==StViceroy || st==StGovernor || st==StPlain;
    return st>=StRuler && st<=StUnfound;
}
// local402 (user 2026-12-06 「주유 출진시킬려고하니까 팅겼어」): the sortie screen (7F8AA0) puts one item per usable land formation into
// its five formation slots (+0x268, then the ten tactic slots) without a bound, so a sixth land formation (진형 +0x7E != 2) writes past
// them (crash at 7E77E0, [item+0x178] garbage; 관도대전 편집 23 had officer 379 = 0xFFE, formations 1..11). A mask keeps its naval
// formations and at most five land formations (the lowest numbers first).
// local403 (「진형은 유효하지 않은 값은 빼줘」): formations 15..20 are no officer formations (15/16 「진형」 placeholders, 17/18/20 「수선」,
// 19 「수송」; San14Library fixdata formation table) - not offered, and stripped from a mask with the rest of the fit.
// local404 (user 2026-12-06 「주가 몽충 누선도 없애줘야되고」): officers carry only 1..10 and 14 in every original scenario (61,050 officer
// records of all scenarios, San14Library origlib: bits 11..13 and 15..20 never set, at most five land formations). The ships 11..13
// are no officer choice (water picks them); their definitions stay on the 진형 tab.
constexpr unsigned FormationSortieSlots=5,FormationWater=0x7E,FormationLearnMax=14,FormationOfficerBits=((1u<<11)-2u)|(1u<<14);   // bits 1..10, 14
inline bool formation_officer(unsigned k) {return k<32 && ((FormationOfficerBits>>k)&1u)!=0;}
inline uint8_t *formation_at(const World &w,unsigned id);
inline uint32_t formation_mask_fit(const World &w,uint32_t mask) {
    mask&=FormationOfficerBits;   // local404: bits 1..10 and 14
    unsigned land=0;
    for(unsigned k=1;k<=MaxFormation;++k) {
        const uint32_t bit=1u<<k;if(!(mask&bit))continue;
        const uint8_t *f=formation_at(w,k);
        if(f && f[FormationWater]==2)continue;
        if(land<FormationSortieSlots)++land;else mask&=~bit;
    }
    return mask;
}
// Every officer's mask at once (new game / load of any game: a save made before local402 may hold more); returns the officers changed.
template<class F> inline void each_person(const World &w,F f);
inline unsigned fit_all_formations(const World &w) {
    unsigned n=0;
    each_person(w,[&](unsigned,uint8_t *p) {
        uint32_t &mask=field<uint32_t>(p,0x12C);const uint32_t fit=formation_mask_fit(w,mask);
        if(fit!=mask) {mask=fit;++n;}
    });
    return n;
}
inline bool apply_person_field(const World &w,const Op &o) {
    if(!op_valid(o) || !person_field_allowed(w,o.a,o.b))return false;
    uint8_t *p=person_num(w,o.a);const PersonField &f=*person_field(o.b);
    const unsigned old=read_person_field(p,f);uint32_t v=std::min<uint32_t>(o.c,person_field_max(f));
    if(o.b==FieldFormation)v=formation_mask_fit(w,v);   // local402: at most five land formations
    if(!f.size) {uint8_t &bits=field<uint8_t>(p,f.offset);bits=static_cast<uint8_t>(v?(bits|1u):(bits&~1u));}
    else if(f.size==4)field<uint32_t>(p,f.offset)=v;
    else if(f.size==5 || f.size==6)field<int16_t>(p,f.offset)=static_cast<int16_t>(static_cast<int>(v)-static_cast<int>(person_field_bias(f)));   // local408 내면, local409 시작 공로
    else if(f.size==2)field<uint16_t>(p,f.offset)=static_cast<uint16_t>(v);else field<uint8_t>(p,f.offset)=static_cast<uint8_t>(v);
    // local409 follow-up: merit bonus routes (+0x1C2 지휘병사, +0x1C3 담당지역) are mutually exclusive; choosing 1..3 clears the other.
    if(o.b==FieldMeritTroops && v)field<uint8_t>(p,off::PersonMeritArea)=0;
    else if(o.b==FieldMeritArea && v)field<uint8_t>(p,off::PersonMeritTroops)=0;
    // baseid-99: a post has one holder in a force: given to a second officer (the panel, a preset), the first is without one.
    if(o.b==FieldPost && v && v!=FreePost)if(const unsigned mine=person_force_of(w,p))
        each_person(w,[&](unsigned n,uint8_t *q) {if(n!=o.a && field<uint8_t>(q,off::PersonPost)==v && person_force_of(w,q)==mine)field<uint8_t>(q,off::PersonPost)=static_cast<uint8_t>(FreePost);});
    if(o.b<FieldLoyalty) {
        uint8_t &room=field<uint8_t>(p,0xF2+o.b);
        if(room==(old<100?100-old:0))room=static_cast<uint8_t>(v<100?100-v:0);
    }
    return true;
}
// NewForce precondition (v4): the shape of the original independence event (SExecNewForce 3A30A0 -> 2DA030, rules_tribes.md section 16;
// the function itself checks nothing): a governor or plain officer of the force that holds the base, standing in it. Never the ruler's
// home base or the force's last base (the old force would be left without a seat).
// v5 second shape (「새 세력 만들기」, user 2026-12-02 결정 3): a 재야 officer standing in a base without owner (the panel first revives a
// dead / not yet appeared officer and empties an owned base, so 2DA030 always gets this shape or the original one).
inline bool new_force_allowed(const World &w,unsigned person,unsigned base) {
    uint8_t *p=person_num(w,person);if(!p || !base_at(w,base))return false;
    const unsigned st=field<uint8_t>(p,off::PersonStatus);
    if(st==StFree)return field<uint16_t>(p,off::PersonLocation)==base && base_force(w,base)==0;
    if(st!=StGovernor && st!=StPlain)return false;
    const unsigned f=person_force_of(w,p);
    if(!f || base_force(w,base)!=f || field<uint16_t>(p,off::PersonLocation)!=base)return false;
    uint8_t *ruler=force_ruler(w,f);
    if(!ruler || field<uint16_t>(ruler,off::PersonHome)==base)return false;
    for(unsigned b=1;b<=LastCity;b=next_base(b))if(b!=base && base_force(w,b)==f)return true;
    return false;
}
// ---- v5 officer ops
// Relation slot k: 친애 +0xC0+2k (k 0..7), 혐오 +0xD0+2(k-8) (k 8..15); u16 officer numbers, 0 = empty.
// v11 (user 2026-12-04 「무장들 의형제나 배우자 관계, 부/모 관계도 수정할 수 있으면 좋겠네」): 16 부친 +0xB4, 17 모친 +0xB6, 18 배우자 +0xBA,
// 19 의형제 +0xBC (the group's value = an officer number, the original data's 「그룹 대표」; the leader may hold his own number). 0 = none
// (scenario data: father 10000+n = an invented father, never written by the editor). Blood / spouse / sworn judgements read these
// fields live (2C5ED0, 2CAE70, 2CBF80; loyalty 26A270), San14Library rules_people.md 1-3. The panel writes a spouse on both sides.
inline unsigned relation_offset(unsigned slot) {
    static const unsigned family[4]={off::PersonFather,off::PersonMother,off::PersonSpouse,off::PersonSworn};
    return slot<8?off::PersonLikes+slot*2:slot<16?off::PersonHates+(slot-8)*2:family[(slot-16)&3];
}
inline bool apply_relation(const World &w,const Op &o) {
    if(!op_valid(o))return false;
    uint8_t *p=person_num(w,o.a);if(!p || (o.c && !person_num(w,o.c)))return false;
    if(o.b==RelSpouse) {   // baseid-95: two officers name each other in every scenario, and a preset or one line of the changes may hold one side only
        const unsigned at=relation_offset(RelSpouse);
        const auto part=[&](uint8_t *q,unsigned n) {if(uint8_t *mate=person_num(w,field<uint16_t>(q,at)))if(field<uint16_t>(mate,at)==n)field<uint16_t>(mate,at)=0;};
        part(p,o.a);
        if(uint8_t *q=o.c?person_num(w,o.c):nullptr) {part(q,o.c);field<uint16_t>(q,at)=static_cast<uint16_t>(o.a);}
    }
    field<uint16_t>(p,relation_offset(o.b))=static_cast<uint16_t>(o.c);
    return true;
}
// Revive (dead 9, not yet appeared 7, 8, unused 0): 재야 standing in and living at the base, no corps / post / loyalty. A 재야 officer is
// only moved to the base (the 「새 세력 만들기」 shape: a 재야 officer in the new force's base).
inline bool revivable(uint8_t *p) {const unsigned st=p?field<uint8_t>(p,off::PersonStatus):255u;return st==0 || st==StHidden || st==StUnfound || st==StDead;}
inline bool apply_revive(const World &w,const Op &o) {
    uint8_t *p=person_num(w,o.a);if(!p || !(revivable(p) || field<uint8_t>(p,off::PersonStatus)==StFree) || !base_at(w,o.b))return false;
    field<uint8_t>(p,off::PersonStatus)=StFree;field<uint8_t>(p,off::PersonCorps)=0;field<uint8_t>(p,off::PersonPost)=static_cast<uint8_t>(FreePost);
    field<uint8_t>(p,off::PersonLoyalty)=0;
    field<uint16_t>(p,off::PersonHome)=static_cast<uint16_t>(o.b);field<uint16_t>(p,off::PersonLocation)=static_cast<uint16_t>(o.b);
    return true;
}
// Ruler move: the ruler lives and stands in base b (a base of his force) and governs it; the governor there becomes a plain officer and the
// base joins the ruler's corps. Used before 「빈 성으로」 empties the ruler's old base.
inline bool apply_ruler_move(const World &w,unsigned force,unsigned base) {
    uint8_t *ruler=force_alive(w,force)?force_ruler(w,force):nullptr;uint8_t *b=base_at(w,base);
    if(!ruler || !b || base_force(w,base)!=force)return false;
    const unsigned number=person_number(ruler),old_gov=field<uint16_t>(b,off::BaseGovernor);
    if(old_gov && old_gov!=number)if(uint8_t *g=person_num(w,old_gov))if(field<uint8_t>(g,off::PersonStatus)==StGovernor)field<uint8_t>(g,off::PersonStatus)=StPlain;
    const unsigned old_home=field<uint16_t>(ruler,off::PersonHome);
    if(uint8_t *ob=old_home!=base?base_at(w,old_home):nullptr)if(field<uint16_t>(ob,off::BaseGovernor)==number)field<uint16_t>(ob,off::BaseGovernor)=0;
    field<uint16_t>(b,off::BaseGovernor)=static_cast<uint16_t>(number);
    field<uint8_t>(b,off::BaseCorps)=field<uint8_t>(ruler,off::PersonCorps);
    field<uint16_t>(ruler,off::PersonHome)=static_cast<uint16_t>(base);field<uint16_t>(ruler,off::PersonLocation)=static_cast<uint16_t>(base);
    return true;
}
// Force extinction (이민족 없애기): the members die after the force is removed (remove_force first frees them, so its base / building /
// relation clean-up is the tested one).
// Who is one of the tribe's own officers: the numbers 2AD480 gives, 4001.. six each, 4101.. twenty each. Anyone else a tribe took in lives on as a
// free officer (user 2026-12-18 「재야로 가거나 그래야지 이민족이 아니면」).
inline bool tribe_force_number(unsigned f) {return f>=FirstTribeForce && f<=LastTribeForce;}
inline unsigned tribe_of_officer(unsigned n) {return n>=4001 && n<4031?FirstTribeForce+(n-4001)/6:n>=4101 && n<4201?FirstTribeForce+(n-4101)/20:0u;}
inline bool apply_force_extinct(const World &w,unsigned force) {
    if(!force_alive(w,force))return false;
    std::vector<uint8_t *> members;
    each_person(w,[&](unsigned,uint8_t *p){if(person_force_of(w,p)==force && (!tribe_force_number(force) || tribe_of_officer(field<uint16_t>(p,off::PersonNumber))))members.push_back(p);});
    if(!remove_force(w,force,0))return false;
    for(uint8_t *p:members) {pass_treasures(w,person_number(p),0,false);bury(w,p);}
    return true;
}
// ---- v5 trait definitions (scenario / save copy, except 자기 부대 포함 = common data, see load_level)
inline uint8_t *trait_at(const World &w,unsigned id) {return id>=1 && id<=MaxTrait?entry(w,off::TraitTable,id):nullptr;}
inline uint8_t *tactic_at(const World &w,unsigned id) {return id>=1 && id<=MaxTactic?entry(w,off::TacticTable,id):nullptr;}
inline int32_t read_trait_field(uint8_t *t,unsigned f) {
    switch(f) {
    case 0:case 2:return field<uint8_t>(t,off::TraitCond+(f/2)*8);
    case 1:case 3:return field<int32_t>(t,off::TraitCond+4+(f/2)*8);
    case 4:return field<int16_t>(t,off::TraitSelf);
    case 5:case 7:return field<uint8_t>(t,off::TraitEffect+((f-5)/2)*4);
    case 6:case 8:return field<int16_t>(t,off::TraitEffect+2+((f-6)/2)*4);
    }
    return 0;
}
inline bool apply_trait_def(const World &w,const Op &o) {
    if(!op_valid(o))return false;
    uint8_t *t=trait_at(w,o.a);if(!t)return false;
    const int32_t v=as_signed(o.c);
    switch(o.b) {
    case 0:case 2:field<uint8_t>(t,off::TraitCond+(o.b/2)*8)=static_cast<uint8_t>(v);break;
    case 1:case 3:field<int32_t>(t,off::TraitCond+4+(o.b/2)*8)=v;break;
    case 4:field<int16_t>(t,off::TraitSelf)=static_cast<int16_t>(v);break;
    case 5:case 7:field<uint8_t>(t,off::TraitEffect+((o.b-5)/2)*4)=static_cast<uint8_t>(v);break;
    default:field<int16_t>(t,off::TraitEffect+2+((o.b-6)/2)*4)=static_cast<int16_t>(v);break;
    }
    return true;
}
inline std::wstring trait_name(const World &w,unsigned id) {
    std::wstring out;uint8_t *t=trait_at(w,id);if(!t)return out;
    for(unsigned i=0;i<=off::TraitNameChars;++i) {wchar_t c=static_cast<wchar_t>(field<uint16_t>(t,off::TraitName+i*2));if(!c)break;out+=c;}
    return out;
}
// Name ops: up to 5 characters in three pairs (the 6th unit stays 0, the scenario copy holds 6).
inline std::vector<Op> trait_name_ops(unsigned id,const std::wstring &name) {
    std::vector<Op> out;
    for(unsigned k=0;k<3;++k) {
        auto unit=[&](unsigned i)->uint32_t {return i<off::TraitNameChars && i<name.size()?static_cast<uint16_t>(name[i]):0u;};
        out.push_back(Op{OpKind::TraitName,id,k,unit(2*k)|(unit(2*k+1)<<16)});
    }
    return out;
}
inline bool apply_trait_name(const World &w,const Op &o) {
    if(!op_valid(o))return false;
    uint8_t *t=trait_at(w,o.a);if(!t)return false;
    const unsigned i=o.b*2;
    if(i<off::TraitNameChars)field<uint16_t>(t,off::TraitName+i*2)=static_cast<uint16_t>(o.c&0xFFFF);
    if(i+1<off::TraitNameChars)field<uint16_t>(t,off::TraitName+(i+1)*2)=static_cast<uint16_t>(o.c>>16);
    field<uint16_t>(t,off::TraitName+off::TraitNameChars*2)=0;
    return true;
}
// Plain tactic field (the DLL also writes the encoded copy and checks it with the original getters).
inline unsigned tactic_field_offset(unsigned f) {return f<TacticFieldMask?off::TacticKind+(f/2)*2+(f%2):off::TacticMask;}
inline uint32_t read_tactic_field(uint8_t *t,unsigned f) {return f<TacticFieldMask?field<uint8_t>(t,tactic_field_offset(f)):field<uint32_t>(t,off::TacticMask);}
inline bool apply_tactic_plain(const World &w,const Op &o) {
    if(!op_valid(o))return false;
    uint8_t *t=tactic_at(w,o.a);if(!t)return false;
    if(o.b<TacticFieldMask)field<uint8_t>(t,tactic_field_offset(o.b))=static_cast<uint8_t>(o.c);else field<uint32_t>(t,off::TacticMask)=o.c;
    return true;
}
// Encoded copy: vector entry (1 + field) for fields 0..7 (kind 1..2, range 3..4, power1 5..6, power2 7..8) with the key 241530 uses.
inline unsigned tactic_code_entry(unsigned f) {return f<TacticFieldMask?1+f:0;}
inline unsigned tactic_code_key(unsigned f) {static const unsigned keys[4]={7,1,3,5};return f<TacticFieldMask?keys[f/2]:0;}
// ---- v6 base values (거점 상세: 병사·부상병·사기·금·군량·내구)
inline uint32_t read_base_field(const World &w,unsigned base,unsigned f) {
    uint8_t *o=base_at(w,base);if(!o || !base_field_on(base,f))return 0;
    if(f==BaseFieldDurability) {uint8_t *bd=building_at(w,base);return bd?field<uint16_t>(bd,off::BuildingDurability):0;}
    const BaseField &bf=base_field(f);
    return bf.size==4?field<uint32_t>(o,bf.offset):bf.size==2?field<uint16_t>(o,bf.offset):field<uint8_t>(o,bf.offset);
}
inline uint32_t base_field_limit(const World &w,unsigned base,unsigned f) {   // 내구: the base's own cap
    if(f!=BaseFieldDurability)return base_field(f).max;
    uint8_t *o=base_at(w,base);return o?field<uint16_t>(o,off::BaseDurabilityCap):0;
}
inline bool apply_base_field(const World &w,const Op &o) {
    if(!op_valid(o))return false;
    uint8_t *b=base_at(w,o.a);if(!b || o.c>base_field_limit(w,o.a,o.b))return false;
    if(o.b==BaseFieldDurability) {uint8_t *bd=base_building(w,o.a);if(!bd)return false;field<uint16_t>(bd,off::BuildingDurability)=static_cast<uint16_t>(o.c);return true;}
    const BaseField &bf=base_field(o.b);
    if(o.b==BaseFieldGateCap) {   // v9: the gate's cap; a current durability above it comes down to it
        field<uint16_t>(b,bf.offset)=static_cast<uint16_t>(o.c);
        if(uint8_t *bd=base_building(w,o.a))if(field<uint16_t>(bd,off::BuildingDurability)>o.c)field<uint16_t>(bd,off::BuildingDurability)=static_cast<uint16_t>(o.c);
        return true;
    }
    if(bf.size==4)field<uint32_t>(b,bf.offset)=o.c;else field<uint8_t>(b,bf.offset)=static_cast<uint8_t>(o.c);
    return true;
}
// local383 (user 2026-12-03 「틀림1개도 수정해줘」): the independence call 2DA030 sets the base's values itself (병사 6000 -> 8520,
// 사기 = max(min(cap, the ruler's effective 통솔 / 10 + C), current); the effective 통솔 231770 counts held treasures). A new game applies
// the treasure ops before the rebuild, ahead of the deferred NewForce, so a treasure given after the new force on the edit screen raised
// that boost in the replay only (local381: base 15 사기 92 on screen, 93 after the replay). The live new force therefore writes every base
// value the call changed as a base-value op right after the NewForce op; those replay after the deferred new force and give the screen
// values. Edit files saved before this keep the replayed value until that base value is set once more.
struct BaseValues {uint32_t v[BaseFields]={};};
inline BaseValues read_base_values(const World &w,unsigned base) {
    BaseValues r;for(unsigned f=0;f<BaseFields;++f)r.v[f]=read_base_field(w,base,f);
    return r;
}
inline unsigned put_base_changes(EditSet &s,unsigned base,const BaseValues &before,const BaseValues &after) {
    unsigned n=0;
    for(unsigned f=0;f<BaseFields;++f)if(before.v[f]!=after.v[f] && s.put({OpKind::BaseFieldSet,base,f,after.v[f]}))++n;
    return n;
}
// ---- v8 area values (거점 상세 → 지역: 인구·치안)
inline uint32_t area_field_of(uint8_t *a,unsigned f) {   // a = the area object (or its copy)
    const AreaFieldInfo i=area_field_info(f);
    return i.mask?static_cast<uint32_t>((field<uint8_t>(a,i.offset)&i.mask)!=0):i.width==2?field<uint16_t>(a,i.offset):field<uint8_t>(a,i.offset);
}
inline uint32_t read_area_field(const World &w,unsigned area,unsigned f) {
    uint8_t *a=area_at(w,area);if(!a || !area || f>=AreaFields)return 0;
    return area_field_of(a,f);
}
inline bool apply_area_field(const World &w,const Op &o) {
    if(!op_valid(o))return false;
    uint8_t *a=area_at(w,o.a);if(!a)return false;
    const AreaFieldInfo i=area_field_info(o.b);
    if(i.mask) {uint8_t &v=field<uint8_t>(a,i.offset);v=static_cast<uint8_t>(o.c?v|i.mask:v&~i.mask);return true;}
    if(i.width==2)field<uint16_t>(a,i.offset)=static_cast<uint16_t>(o.c);
    else field<uint8_t>(a,i.offset)=static_cast<uint8_t>(o.c);
    return true;
}
// ---- baseid-84 (user 2026-12-19 「금궁량 오른쪽에다가 산출량 금군량 병사 인구수 이런것도 조절가능하게하조」): the values of all areas of a city as one number.
inline std::vector<unsigned> areas_of(const World &w,unsigned base) {
    std::vector<unsigned> v;if(base)for(unsigned a=1;a<=MaxArea;++a)if(uint8_t *o=area_at(w,a))if(field<uint8_t>(o,off::AreaHomeBase)==base)v.push_back(a);
    return v;
}
inline uint32_t area_sum(const World &w,unsigned base,unsigned f) {uint32_t s=0;for(unsigned a:areas_of(w,base))s+=read_area_field(w,a,f);return s;}
// A new total shared out: each area keeps its part of it (no values yet = equal parts), none goes over its own cap, and the parts add up to the total.
inline std::vector<uint32_t> share_total(const std::vector<uint32_t> &now,uint32_t total,uint32_t cap) {
    const size_t n=now.size();std::vector<uint32_t> out(n,0);if(!n)return out;
    uint64_t left=std::min<uint64_t>(total,static_cast<uint64_t>(cap)*n);
    std::vector<uint8_t> full(n,0);
    while(left) {
        uint64_t weight=0,free=0;for(size_t i=0;i<n;++i)if(!full[i]) {weight+=now[i];++free;}
        if(!free)break;
        const uint64_t round=left;uint64_t used=0;
        for(size_t i=0;i<n;++i)if(!full[i]) {
            uint64_t part=weight?round*now[i]/weight:round/free;
            if(out[i]+part>=cap) {part=cap-out[i];full[i]=1;}
            out[i]+=static_cast<uint32_t>(part);used+=part;
        }
        left-=used;
        if(used*2>=round)continue;
        for(int pass=0;pass<2 && left;++pass)for(size_t i=0;i<n && left;++i)if(out[i]<cap && (pass || now[i] || !weight)) {++out[i];--left;}   // what rounding left over
        if(!left)break;
        bool room=false;for(size_t i=0;i<n;++i) {full[i]=out[i]>=cap;room=room || !full[i];}
        if(!room)break;
        if(!used) {const uint64_t each=std::max<uint64_t>(1,left/n);for(size_t i=0;i<n && left;++i) {const uint64_t add=std::min<uint64_t>(std::min<uint64_t>(each,left),cap-out[i]);out[i]+=static_cast<uint32_t>(add);left-=add;}}
    }
    return out;
}
inline std::vector<Op> area_sum_ops(const World &w,unsigned base,unsigned f,uint32_t total) {
    const std::vector<unsigned> areas=areas_of(w,base);std::vector<uint32_t> now;for(unsigned a:areas)now.push_back(read_area_field(w,a,f));
    const std::vector<uint32_t> to=share_total(now,total,area_field_max(f));std::vector<Op> ops;
    for(size_t i=0;i<areas.size();++i)if(to[i]!=now[i])ops.push_back({OpKind::AreaFieldSet,areas[i],f,to[i]});
    return ops;
}
// Monthly gold (farm = false) / food of a city's own areas without an officer in charge, season, policy or sights: 2BF200 / 2BECD0 (rules_domestic.md 2).
inline unsigned month_income(const World &w,unsigned base,bool farm) {
    static const unsigned step[2][5]={{10,12,14,16,18},{10,13,16,18,20}},line[4]={100,300,600,1000};unsigned sum=0;
    for(unsigned a:areas_of(w,base)) {
        uint8_t *o=area_at(w,a);const unsigned grown=field<uint16_t>(o,farm?0x3Eu:0x3Cu);unsigned k=0;while(k<4 && grown>=line[k])++k;
        const double people=std::sqrt(static_cast<double>(read_area_field(w,a,AreaFieldPopulation)))*std::max(50u,read_area_field(w,a,AreaFieldSecurity))/100;
        sum+=static_cast<unsigned>(people+100*step[farm][k]*read_area_field(w,a,farm?AreaFieldFarm:AreaFieldCommerce)/1000)*(farm?30:65)/100;
    }
    return sum;
}
// ---- v9 force colour and diplomacy (scenario data)
inline uint32_t read_force_field(const World &w,unsigned force,unsigned f) {
    uint8_t *o=force_at(w,force);if(!o)return 0u;
    return f==ForceFieldColor?field<uint8_t>(o,off::ForceColor):f==ForceFieldRank?field<uint8_t>(o,off::ForceRank):0u;
}
inline bool apply_force_field(const World &w,const Op &o) {
    if(!op_valid(o))return false;
    uint8_t *f=force_at(w,o.a);if(!f)return false;
    field<uint8_t>(f,o.b==ForceFieldRank?off::ForceRank:off::ForceColor)=static_cast<uint8_t>(o.c);
    return true;
}
inline uint32_t read_diplo(const World &w,unsigned force,unsigned other,unsigned f) {
    uint8_t *o=force_at(w,force);if(!o || other<1 || other>MaxForce)return 0;
    return f==DiploFriend?field<uint8_t>(o,off::ForceFriendBase+other):field<uint8_t>(o,off::ForceAllianceBase+other)&0x7Fu;
}
inline bool apply_diplo(const World &w,const Op &o) {
    if(!op_valid(o))return false;
    const unsigned other=o.b&0xFFu,f=o.b>>8;
    uint8_t *x=force_at(w,o.a),*y=force_at(w,other);if(!x || !y)return false;
    auto both=[&](unsigned base,auto value) {
        for(uint8_t *s:{x,y}) {uint8_t &v=field<uint8_t>(s,base+(s==x?other:o.a));v=value(v);}
    };
    if(f==DiploFriend)both(off::ForceFriendBase,[&](uint8_t) {return static_cast<uint8_t>(o.c);});
    else {
        both(off::ForceAllianceBase,[&](uint8_t v) {return static_cast<uint8_t>((v&0x80u)|o.c);});
        if(o.c)both(off::ForceFriendBase,[&](uint8_t v) {return static_cast<uint8_t>(v<AllianceFriendMin?AllianceFriendMin:v);});
    }
    return true;
}
// v9 free colour (「RGB값? 뭐그런걸로 입력해서」): "255,0,0", "255 0 0", "#FF0000" or "FF0000" -> 0xRRGGBB.
inline bool parse_rgb(const std::wstring &t,uint32_t &rgb) {
    std::wstring s;for(wchar_t c:t)if(c!=L' ' || (!s.empty() && s.back()!=L' '))s+=c;
    while(!s.empty() && s.back()==L' ')s.pop_back();
    if(s.empty())return false;
    auto hex=[](wchar_t c)->int {return c>=L'0' && c<=L'9'?c-L'0':c>=L'a' && c<=L'f'?c-L'a'+10:c>=L'A' && c<=L'F'?c-L'A'+10:-1;};
    std::wstring h=s[0]==L'#'?s.substr(1):s;
    if(s[0]==L'#' || (h.size()==6 && h.find_first_of(L", ")==std::wstring::npos)) {
        if(h.size()!=6)return false;
        uint32_t v=0;for(wchar_t c:h) {const int d=hex(c);if(d<0)return false;v=v*16+static_cast<uint32_t>(d);}
        rgb=v;return true;
    }
    unsigned part[3]={},n=0;bool digit=false;
    for(wchar_t c:s) {
        if(c>=L'0' && c<=L'9') {if(n>=3)return false;part[n]=part[n]*10+static_cast<unsigned>(c-L'0');if(part[n]>255)return false;digit=true;}
        else if((c==L',' || c==L' ') && digit) {++n;digit=false;}
        else if(c==L' ')continue;
        else return false;
    }
    if(digit)++n;
    if(n!=3)return false;
    rgb=(part[0]<<16)|(part[1]<<8)|part[2];return true;
}
// The colour slot a force's new RGB goes to: its own slot while no other force record uses it; else a slot no force record uses (the
// original's new-force slots 38..45 last); else one no living force uses. ColorSlots = none.
constexpr unsigned NewForceSlotFirst=38,NewForceSlotLast=45;
inline unsigned pick_color_slot(const World &w,unsigned force) {
    auto used=[&](unsigned slot,bool alive_only) {
        for(unsigned f=1;f<=MaxForce;++f) {
            if(f==force)continue;uint8_t *o=force_at(w,f);
            if(o && (!alive_only || force_alive(w,f)) && field<uint8_t>(o,off::ForceColor)==slot)return true;
        }
        return false;
    };
    const unsigned cur=read_force_field(w,force,ForceFieldColor);
    if(cur<=ColorSlotMax && !used(cur,false))return cur;
    for(unsigned pass=0;pass<2;++pass)for(unsigned s=0;s<ColorSlots;++s) {
        const bool late=s>=NewForceSlotFirst && s<=NewForceSlotLast;
        if((pass==0)==late)continue;
        if(!used(s,false))return s;
    }
    for(unsigned s=0;s<ColorSlots;++s)if(!used(s,true))return s;
    return ColorSlots;
}
// ---- v6 등장 도시: an officer not serving anyone (미등장 0 / 7, 등장 대기 8, 재야 5) appears in / stands in base b.
inline bool home_editable(uint8_t *p) {const unsigned st=p?field<uint8_t>(p,off::PersonStatus):255u;return st==0 || st==StHidden || st==StUnfound || st==StFree;}
inline bool apply_person_home(const World &w,const Op &o) {
    if(!op_valid(o))return false;
    uint8_t *p=person_num(w,o.a);if(!home_editable(p) || !base_at(w,o.b))return false;
    field<uint16_t>(p,off::PersonHome)=static_cast<uint16_t>(o.b);field<uint16_t>(p,off::PersonLocation)=static_cast<uint16_t>(o.b);
    return true;
}
// ---- v6 treasures (명품)
inline uint8_t *treasure_at(const World &w,unsigned id) {return id>=1 && id<=MaxTreasure?entry(w,off::TreasureTable,id):nullptr;}
inline unsigned treasure_kind(uint8_t *t) {return t?field<uint8_t>(t,off::TreasureKind):0;}
inline bool treasure_fixed(uint8_t *t) {const unsigned k=treasure_kind(t);return k==SealTreasure || k==BronzeTreasure;}   // 옥새·동작
inline std::wstring treasure_name(const World &w,unsigned id) {
    std::wstring out;uint8_t *t=treasure_at(w,id);if(!t)return out;
    for(unsigned i=0;i<off::TreasureNameChars;++i) {wchar_t c=static_cast<wchar_t>(field<uint16_t>(t,off::TreasureName+i*2));if(!c)break;out+=c;}
    return out;
}
// In use: held (1) or hidden (2), or a spare slot (152..201) that got a kind (a new treasure). The original moves only those (325F80).
inline bool treasure_movable(const World &w,unsigned id) {
    uint8_t *t=treasure_at(w,id);if(!t || treasure_fixed(t) || !treasure_kind(t))return false;
    const unsigned st=field<uint8_t>(t,off::TreasureState);
    return st==1 || st==2 || (id>=FirstSpareTreasure && st==0);
}
inline uint32_t read_treasure_field(uint8_t *t,unsigned f) {return t && f<TreasureFieldTemplate?field<uint8_t>(t,treasure_field_offset(f)):0;}
inline bool apply_treasure_set(const World &w,const Op &o) {
    if(!op_valid(o))return false;
    uint8_t *t=treasure_at(w,o.a);if(!t || treasure_fixed(t))return false;
    if(o.b==TreasureFieldTemplate) {
        uint8_t *src=treasure_at(w,o.c);if(!src || !treasure_kind(src))return false;
        field<uint8_t>(t,0x48)=field<uint8_t>(src,0x48);field<uint8_t>(t,0x4E)=field<uint8_t>(src,0x4E);field<uint8_t>(t,0x4F)=field<uint8_t>(src,0x4F);
        field<uint8_t>(t,off::TreasurePicture)=field<uint8_t>(src,off::TreasurePicture);
        return true;
    }
    field<uint8_t>(t,treasure_field_offset(o.b))=static_cast<uint8_t>(o.c);
    return true;
}
inline bool apply_treasure_owner(const World &w,const Op &o) {
    if(!op_valid(o) || !treasure_movable(w,o.a))return false;
    uint8_t *t=treasure_at(w,o.a);
    if(person_number_ok(o.c)) {
        uint8_t *who=person_num(w,o.c);if(!who || field<uint8_t>(who,off::PersonStatus)==StDead)return false;   // baseid-95: the dead hold nothing
        field<uint16_t>(t,off::TreasureOwner)=static_cast<uint16_t>(o.c);field<uint16_t>(t,off::TreasureLocation)=0;field<uint8_t>(t,off::TreasureState)=1;
    } else {
        const unsigned area=o.c-TreasureHidden;if(!area_at(w,area))return false;
        field<uint16_t>(t,off::TreasureOwner)=0;field<uint16_t>(t,off::TreasureLocation)=static_cast<uint16_t>(area);field<uint8_t>(t,off::TreasureState)=2;
    }
    return true;
}
// local378: the panel's 주기 / 빼앗기 ops (treasure a, owner c = person number or TreasureHidden+area, b unused). One builder for the panel
// and the fixture, so the shape the panel sends is the shape op_valid accepts.
inline Op treasure_give_op(unsigned treasure,unsigned person) {return Op{OpKind::TreasureOwner,treasure,0,person};}
inline Op treasure_hide_op(unsigned treasure,unsigned area) {return Op{OpKind::TreasureOwner,treasure,0,TreasureHidden+area};}
// Name: 6 characters in three pairs, written to the name and its copy (the reference editor's memschema: the game shows both).
inline std::vector<Op> treasure_name_ops(unsigned id,const std::wstring &name) {
    std::vector<Op> out;
    for(unsigned k=0;k<3;++k) {
        auto unit=[&](unsigned i)->uint32_t {return i<off::TreasureNameChars && i<name.size()?static_cast<uint16_t>(name[i]):0u;};
        out.push_back(Op{OpKind::TreasureName,id,k,unit(2*k)|(unit(2*k+1)<<16)});
    }
    return out;
}
inline bool apply_treasure_name(const World &w,const Op &o) {
    if(!op_valid(o))return false;
    uint8_t *t=treasure_at(w,o.a);if(!t || treasure_fixed(t))return false;
    for(unsigned at:{off::TreasureName,off::TreasureNameCopy}) {
        field<uint16_t>(t,at+o.b*4)=static_cast<uint16_t>(o.c&0xFFFF);field<uint16_t>(t,at+o.b*4+2)=static_cast<uint16_t>(o.c>>16);
        field<uint16_t>(t,at+off::TreasureNameChars*2)=0;
    }
    return true;
}
// Area where a taken treasure is hidden: the area of the holder's base building cell (else the first area of that base).
inline unsigned treasure_hide_area(const World &w,unsigned person) {
    uint8_t *p=person_num(w,person);if(!p)return 0;
    unsigned base=field<uint16_t>(p,off::PersonLocation);if(!base_at(w,base))base=field<uint16_t>(p,off::PersonHome);
    if(uint8_t *bd=building_at(w,base))if(uint8_t *h=hex_at(w,field<uint16_t>(bd,off::BuildingCell)))if(area_at(w,field<uint16_t>(h,off::HexArea)))return field<uint16_t>(h,off::HexArea);
    for(unsigned a=1;a<=MaxArea;++a)if(area_at(w,a) && area_city(w,a)==base)return a;
    return 0;
}
// baseid-95: what `person` holds goes to `heir`, or is hidden in the area he stands in (heir 0). fixed_only: the seal and the bronze bird alone.
inline unsigned pass_treasures(const World &w,unsigned person,unsigned heir,bool fixed_only) {
    if(!person || heir==person)return 0;
    unsigned n=0,area=0;
    for(unsigned id=1;id<=MaxTreasure;++id) {
        uint8_t *t=treasure_at(w,id);
        if(!t || field<uint8_t>(t,off::TreasureState)!=1 || field<uint16_t>(t,off::TreasureOwner)!=person || (fixed_only && !treasure_fixed(t)))continue;
        if(!heir && !area && !(area=treasure_hide_area(w,person)))return n;
        field<uint16_t>(t,off::TreasureOwner)=static_cast<uint16_t>(heir);field<uint16_t>(t,off::TreasureLocation)=static_cast<uint16_t>(heir?0u:area);
        field<uint8_t>(t,off::TreasureState)=heir?1:2;++n;
    }
    return n;
}
// A free spare slot for a new treasure, from 201 downward (the original's 신명품 setup may take them from 152 upward).
inline unsigned free_treasure_slot(const World &w) {
    for(unsigned id=MaxTreasure;id>=FirstSpareTreasure;--id)if(uint8_t *t=treasure_at(w,id))if(!treasure_kind(t) && !field<uint8_t>(t,off::TreasureState))return id;
    return 0;
}
// ---- v6 formations (common data: the DLL writes the plain byte and the encoded vector entry, like tactics)
inline uint8_t *formation_at(const World &w,unsigned id) {return id>=1 && id<=MaxFormation?entry(w,off::FormationTable,id):nullptr;}
// ---- v7 geo advantages
inline uint8_t *geo_at(const World &w,unsigned id) {return id>=1 && id<=MaxGeo?entry(w,GeoTable,id):nullptr;}
inline uint8_t *state_at(const World &w,unsigned s) {return s<=MaxState?entry(w,StateTable,s):nullptr;}
inline std::wstring geo_name(const World &w,unsigned id) {
    std::wstring out;uint8_t *g=geo_at(w,id);if(!g)return out;
    for(unsigned i=0;i<GeoNameChars;++i) {const wchar_t c=static_cast<wchar_t>(field<uint16_t>(g,GeoName+i*2));if(!c)break;out+=c;}
    return out;
}
constexpr unsigned StateName=0x10,StateNameChars=6;
inline std::wstring state_name(const World &w,unsigned s) {
    std::wstring out;uint8_t *o=state_at(w,s);if(!o)return out;
    for(unsigned i=0;i<StateNameChars;++i) {const wchar_t c=static_cast<wchar_t>(field<uint16_t>(o,StateName+i*2));if(!c)break;out+=c;}
    return out;
}
inline unsigned state_of(const World &w,unsigned city) {uint8_t *c=city_number(city)?base_at(w,city):nullptr;return c?field<uint8_t>(c,CityState):0u;}
inline unsigned state_geo(const World &w,unsigned s) {uint8_t *o=state_at(w,s);return o?field<uint8_t>(o,StateGeo):0u;}
// The 주 that holds advantage `id` (one each in the original; the tribes' 주 hold none).
inline unsigned state_with(const World &w,unsigned id) {for(unsigned s=1;id && s<=MaxState;++s)if(state_geo(w,s)==id)return s;return 0;}
inline std::vector<unsigned> state_cities(const World &w,unsigned s) {std::vector<unsigned> out;for(unsigned b=1;b<=LastCity;b=next_city(b))if(base_at(w,b) && state_of(w,b)==s)out.push_back(b);return out;}
// Cities whose 주 holds advantage `id` (the most cities the 필요 도시 수 can ask for).
inline unsigned geo_city_count(const World &w,unsigned id) {
    unsigned n=0;
    for(unsigned b=1;b<=LastCity;b=next_city(b))if(uint8_t *c=base_at(w,b)) {
        uint8_t *s=state_at(w,field<uint8_t>(c,CityState));
        if(s && field<uint8_t>(s,StateGeo)==id)++n;
    }
    return n;
}
inline bool apply_formation_plain(const World &w,const Op &o) {
    if(!op_valid(o))return false;
    uint8_t *f=formation_at(w,o.a);if(!f)return false;
    field<uint8_t>(f,formation_field(o.b).offset)=static_cast<uint8_t>(o.c);
    return true;
}
#include "base_void_model.h"
// ---- baseid-105 (user 2026-12-19 「기주에 성이 4개가 되고 5개가 됐는데 그대로 2개점령하면 발동된다니」): the cities a 지역이점 asks for, in the share of the
// original map (2 of 2 -> 4 of 4, 2 of 3 -> 3 of 4). Worked out from the edits at every start, load and structure edit; a number the player chose stays.
struct GeoFit {unsigned was=0,now=0;};   // cities of the 주 that hold the advantage: on the original map, after the edits
inline unsigned geo_fit_need(unsigned need,unsigned was,unsigned now) {
    return !was || !now || was==now?need:std::max(1u,std::min({now,GeoNeedMax,(need*now+was-1)/was}));
}
// The bytes +0xCE of the cities are the original ones when this runs (a new city takes the 주 of the city whose land it is set up on).
inline std::vector<GeoFit> geo_fit(const World &w,const std::vector<Op> &ops) {
    std::vector<GeoFit> out(MaxGeo+1);std::vector<unsigned> geo(LastCity+1,0u);std::vector<uint8_t> up(LastCity+1,0);
    const auto count=[&](unsigned GeoFit::*at) {for(unsigned b=1;b<=LastCity;++b)if(up[b] && geo[b]<=MaxGeo)++(out[geo[b]].*at);};
    for(unsigned b=1;b<FirstGate;++b)if(uint8_t *c=base_slot(w,b))if(uint8_t *s=state_at(w,field<uint8_t>(c,CityState))) {geo[b]=field<uint8_t>(s,StateGeo);up[b]=1;}
    count(&GeoFit::was);
    for(const Op &o:ops) {
        if(o.kind==OpKind::BaseVoid && o.a<=LastCity && city_number(o.a))up[o.a]=0;
        if(o.kind==OpKind::BaseFound && o.a<=LastCity && o.b<=LastCity) {geo[o.a]=geo[o.b];up[o.a]=1;}
        if(o.kind==OpKind::CityProvince && o.a<=LastCity)geo[o.a]=state_geo(w,o.c);
    }
    count(&GeoFit::now);
    return out;
}
inline bool geo_need_chosen(const std::vector<Op> &ops,unsigned id) {for(const Op &o:ops)if(o.kind==OpKind::GeoDef && o.a==id && o.b==GeoFieldNeed)return true;return false;}
// ---- baseid-95 (user 2026-12-19 「모든기능 다 하나씩 원작 함수랑 비교해가면서」): what the original's own functions leave behind when an officer leaves,
// a base changes hands or a force ends, and the edits did not: an adviser who serves somebody else now, a base without a governor although
// officers live there, a prisoner nobody holds, a gate whose land still belongs to the old owner's city. Looked for in the whole world after
// every structural op (a world nobody edited has nothing to settle: all 50 scenarios, San14Headless/engine/edit_bridge.cpp).
struct Settled {unsigned duties=0,captives=0,gates=0,corps=0,seats=0;unsigned all() const {return duties+captives+gates+seats+corps;}};
inline unsigned served_force(const World &w,unsigned person) {return person_force_of(w,person_num(w,person));}
// A prisoner is held in a base of another live force (2E9980 otherwise: back to his ruler's city, or 재야 where he was when he has none left).
inline unsigned settle_captives(const World &w) {
    unsigned n=0;
    each_person(w,[&](unsigned,uint8_t *p) {
        if(field<uint8_t>(p,off::PersonStatus)!=StCaptive)return;
        uint16_t &home=field<uint16_t>(p,off::PersonHome),&loc=field<uint16_t>(p,off::PersonLocation);uint8_t &from=field<uint8_t>(p,PersonTakenFrom),&corps=field<uint8_t>(p,off::PersonCorps);
        if(loc>=FirstUnitLocation && loc<FirstAreaLocation && loc!=home)return;   // with a unit
        const unsigned by=base_force(w,home),mine=corps_force(w,corps);
        if(corps && !force_alive(w,mine)) {corps=0;++n;}
        if(from && !force_alive(w,from)) {from=0;++n;}
        if(by && force_alive(w,by) && by!=mine)return;
        ++n;from=0;field<uint8_t>(p,PersonHeldMonths)=0;
        uint8_t *ruler=force_alive(w,mine)?force_ruler(w,mine):nullptr;const unsigned to=ruler?field<uint16_t>(ruler,off::PersonHome):0u;
        if(uint8_t *seat=to?base_at(w,to):nullptr) {
            field<uint8_t>(p,off::PersonStatus)=StPlain;corps=field<uint8_t>(seat,off::BaseCorps);home=loc=static_cast<uint16_t>(to);
        } else {field<uint8_t>(p,off::PersonStatus)=StFree;corps=0;field<uint8_t>(p,off::PersonPost)=static_cast<uint8_t>(FreePost);field<uint8_t>(p,off::PersonLoyalty)=0;}
    });
    return n;
}
// 군사 and 시정 serve the force; 지역 담당관, 모병, 훈련 serve in the base the area / city belongs to (29DF00, 2EA250).
inline unsigned settle_duties(const World &w) {
    unsigned n=0;
    const auto drop=[&](uint16_t &who,bool stays) {if(who && !stays) {who=0;++n;}};
    for(unsigned f=1;f<=MaxForce;++f)if(uint8_t *o=force_alive(w,f)?force_at(w,f):nullptr) {
        uint16_t &adviser=field<uint16_t>(o,off::ForceAdvisor);drop(adviser,served_force(w,adviser)==f);
        for(unsigned r=0;r<CouncilRows;++r)for(unsigned k=0;k<CouncilSeats;++k) {uint16_t &who=field<uint16_t>(o,CouncilAt+r*CouncilStep+k*2);drop(who,served_force(w,who)==f);}
    }
    const auto stays=[&](unsigned who,unsigned base) {
        uint8_t *p=person_num(w,who);const unsigned f=person_force_of(w,p);return f && f==base_force(w,base) && field<uint16_t>(p,off::PersonHome)==base;};
    for(unsigned a=1;a<=MaxArea;++a)if(uint8_t *o=area_at(w,a)) {uint16_t &who=field<uint16_t>(o,AreaOfficerAt);if(who)drop(who,stays(who,area_city(w,a)));}
    for(unsigned b=1;b<=LastCity;b=next_city(b))if(uint8_t *o=base_at(w,b))for(unsigned at:{DraftOfficerAt,DrillOfficerAt}) {uint16_t &who=field<uint16_t>(o,at);if(who)drop(who,stays(who,b));}
    return n;
}
inline unsigned gate_area(const World &w,unsigned gate) {   // the area an original gate stands in
    uint8_t *bd=base_at(w,gate)?building_at(w,gate):nullptr,*h=bd?hex_at(w,field<uint16_t>(bd,off::BuildingCell)):nullptr;return h?field<uint16_t>(h,off::HexArea):0u;
}
// A gate with an owner stands on land of a city of that owner (26EEB0 takes the owner's nearest city when a gate changes hands).
inline unsigned settle_gates(const World &w) {
    unsigned n=0;
    for(unsigned g=FirstGate;g<=MaxBase;++g) {
        const unsigned f=base_force(w,g),area=f?gate_area(w,g):0u;uint8_t *a=area?area_at(w,area):nullptr;
        if(!a || base_force(w,area_city(w,area))==f)continue;
        unsigned best=0,dist=~0u;const unsigned at=field<uint16_t>(building_at(w,g),off::BuildingCell);
        for(unsigned b=1;b<=LastCity;b=next_city(b))if(uint8_t *c=base_at(w,b) && base_force(w,b)==f?building_at(w,b):nullptr) {
            const unsigned to=field<uint16_t>(c,off::BuildingCell);if(to>=HexCount)continue;
            const unsigned d=hex_distance(at,to);if(d<dist) {dist=d;best=b;}
        }
        if(!best)continue;   // a force that holds gates only
        field<uint8_t>(a,off::AreaInitBase)=field<uint8_t>(a,off::AreaHomeBase)=static_cast<uint8_t>(best);field<uint8_t>(a,off::AreaInitialForce)=static_cast<uint8_t>(f);++n;
    }
    return n;
}
// Every base where its officers are has one of them as governor, in the order the original fills an empty seat (284560 with 255A10): the ruler,
// a corps leader, 【태수 우선】, post (its 관작, else its number), the longest service under this ruler, loyalty, 통솔, number. One who is away does
// not count (233BE0). A new gate with officers too: the original fills that seat only at the first turn (2026-12-19, the engine's check of the test scenarios).
inline unsigned settle_seats(const World &w) {
    unsigned n=0;
    struct Pick {unsigned who=0,rank=9,post=0,since=0,loyal=0,lead=0;};
    std::vector<Pick> best(LastCity+1);std::vector<uint8_t> governs(MaxPersonNumber+1,0);
    for(unsigned b=1;b<=LastCity;++b)if(uint8_t *o=base_at(w,b)) {
        uint16_t &g=field<uint16_t>(o,off::BaseGovernor);if(!g)continue;
        uint8_t *p=person_num(w,g);const unsigned f=person_force_of(w,p);
        if(!f || f!=base_force(w,b) || field<uint16_t>(p,off::PersonHome)!=b) {g=0;++n;}else governs[g]=1;
    }
    each_person(w,[&](unsigned id,uint8_t *p) {
        const unsigned st=field<uint8_t>(p,off::PersonStatus),f=person_force_of(w,p),home=field<uint16_t>(p,off::PersonHome);uint8_t *o=f && home>=1 && home<=LastCity?base_at(w,home):nullptr;
        if(!o || field<uint16_t>(o,off::BaseGovernor) || base_force(w,home)!=f || field<uint16_t>(p,off::PersonLocation)!=home)return;
        Pick c;c.who=id;c.rank=st==StRuler?0u:st==StViceroy?1u:(field<uint8_t>(p,PersonFlags)&1u)?2u:3u;c.post=field<uint8_t>(p,off::PersonPost);
        if(uint8_t *e=entry(w,PostTable,c.post))if(field<uint8_t>(e,0x3D)&7u)c.post=field<uint8_t>(e,0x37);
        c.since=field<uint16_t>(p,0x166);c.loyal=field<uint8_t>(p,off::PersonLoyalty);c.lead=field<uint8_t>(p,0xEC);
        Pick &k=best[home];
        if(!k.who || std::make_tuple(c.rank,c.post,c.since,~c.loyal,~c.lead,c.who)<std::make_tuple(k.rank,k.post,k.since,~k.loyal,~k.lead,k.who))k=c;
    });
    for(unsigned b=1;b<=LastCity;++b)if(const unsigned who=best[b].who) {
        field<uint16_t>(base_at(w,b),off::BaseGovernor)=static_cast<uint16_t>(who);governs[who]=1;++n;
        uint8_t &st=field<uint8_t>(person_num(w,who),off::PersonStatus);if(st==StPlain)st=StGovernor;
    }
    each_person(w,[&](unsigned id,uint8_t *p) {uint8_t &st=field<uint8_t>(p,off::PersonStatus);if(st==StGovernor && !governs[id]) {st=StPlain;++n;}else if(st==StPlain && governs[id]) {st=StGovernor;++n;}});
    return n;
}
// An officer is of the corps his base is of; a corps without a base or an officer ends (2EB230 -> 294F60); a corps whose leader left takes the one
// 256830 puts first: the troops his post leads, post, 통솔, number.
inline unsigned settle_corps(const World &w) {
    unsigned n=0;
    const auto serves=[](unsigned st) {return st>=StRuler && st<=StPlain;};
    each_person(w,[&](unsigned,uint8_t *p) {
        if(!serves(field<uint8_t>(p,off::PersonStatus)))return;
        const unsigned home=field<uint16_t>(p,off::PersonHome),f=person_force_of(w,p);uint8_t *o=f && land_base(home)?base_at(w,home):nullptr;uint8_t &corps=field<uint8_t>(p,off::PersonCorps);
        if(o && base_force(w,home)==f && field<uint8_t>(o,off::BaseCorps)!=corps) {corps=field<uint8_t>(o,off::BaseCorps);++n;}
    });
    for(unsigned s=1;s<=MaxCorps;++s)if(uint8_t *c=corps_at(w,s)) {
        const unsigned f=field<uint8_t>(c,off::CorpsForce),order=field<uint8_t>(c,off::CorpsOrder),lead=field<uint16_t>(c,off::CorpsLeader);
        if(!f || !force_alive(w,f) || order<2)continue;
        unsigned bases=0,people=0,best=0;std::tuple<unsigned,unsigned,unsigned,unsigned> top{};bool leads=false;
        for(unsigned b=1;b<=LastCity;b=next_base(b))if(uint8_t *o=base_at(w,b))if(field<uint8_t>(o,off::BaseCorps)==s)++bases;
        each_person(w,[&](unsigned id,uint8_t *p) {
            if(field<uint8_t>(p,off::PersonCorps)!=s || !serves(field<uint8_t>(p,off::PersonStatus)))return;
            ++people;if(id==lead)leads=true;
            const unsigned post=field<uint8_t>(p,off::PersonPost);uint8_t *e=entry(w,PostTable,post);
            const auto k=std::make_tuple(~(e?static_cast<unsigned>(field<uint16_t>(e,PostTroops)):0u),post?post:999u,~static_cast<unsigned>(field<uint8_t>(p,0xEC)),id);
            if(!best || k<top) {best=id;top=k;}
        });
        if(!bases || !people) {
            if(!merge_corps(w,s))clear_corps_record(c);
            ++n;continue;
        }
        if(!leads) {field<uint16_t>(c,off::CorpsLeader)=static_cast<uint16_t>(best);++n;}
        const unsigned now=field<uint16_t>(c,off::CorpsLeader);uint8_t &st=field<uint8_t>(person_num(w,now),off::PersonStatus);
        if(st!=StViceroy && st!=StRuler) {st=StViceroy;leader_governs(w,now,field<uint16_t>(person_num(w,now),off::PersonHome));++n;}
    }
    each_person(w,[&](unsigned id,uint8_t *p) {
        uint8_t &st=field<uint8_t>(p,off::PersonStatus);if(st!=StViceroy)return;
        uint8_t *c=corps_at(w,field<uint8_t>(p,off::PersonCorps));if(!c || field<uint16_t>(c,off::CorpsLeader)!=id) {st=StPlain;++n;}
    });
    return n;
}
inline Settled settle_world(const World &w) {
    Settled s;s.captives=settle_captives(w);s.gates=settle_gates(w);s.corps=settle_corps(w);s.duties=settle_duties(w);s.seats=settle_seats(w);return s;
}
// The base whose owner, corps, governor or seat an op sets: a city or an original gate. A new gate goes with its home city.
inline unsigned ruled_base(const Op &o) {
    switch(o.kind) {
    case OpKind::BaseOwner:case OpKind::CorpsBase:case OpKind::GovernorSet:return o.a;
    case OpKind::NewForce:case OpKind::PersonHomeSet:case OpKind::RulerMove:return o.b;
    case OpKind::CorpsNew:return o.c;
    default:return 0;
    }
}
inline bool structural_op(OpKind k);   // below
inline bool apply_structure_one(const World &w,const Op &o);
inline bool apply_structure_op(const World &w,const Op &o) {
    if(!apply_structure_one(w,o))return false;
    if(structural_op(o.kind))settle_world(w);
    return true;
}
inline bool apply_structure_one(const World &w,const Op &o) {
    if(const unsigned b=ruled_base(o))if(!land_base(b))return false;
    switch(o.kind) {
    case OpKind::BaseVoid:return apply_base_void(w,o);
    case OpKind::BaseFound:return apply_base_found(w,o);
    case OpKind::PersonCapture:return apply_capture(w,o);
    case OpKind::ForceDisband:return remove_force(w,o.a,0);
    case OpKind::ForceAbsorb:return remove_force(w,o.a,o.b);
    case OpKind::ForceExtinct:return apply_force_extinct(w,o.a);
    case OpKind::BaseOwner:return apply_base_owner(w,o.a,o.b);
    case OpKind::CorpsMerge:return merge_corps(w,o.a);
    case OpKind::CorpsNew:return apply_corps_new(w,o);
    case OpKind::CorpsLeader:return apply_corps_leader(w,o);
    case OpKind::CorpsBase:return apply_corps_base(w,o);
    case OpKind::GovernorSet:return apply_governor_set(w,o);
    case OpKind::PersonMove:case OpKind::PersonFree:case OpKind::PersonKill:return apply_person(w,o);
    case OpKind::PersonFieldSet:return apply_person_field(w,o);
    case OpKind::PersonRelation:return apply_relation(w,o);
    case OpKind::PersonRevive:return apply_revive(w,o);
    case OpKind::RulerMove:return apply_ruler_move(w,o.a,o.b);
    case OpKind::TraitDef:return apply_trait_def(w,o);
    case OpKind::TraitName:return apply_trait_name(w,o);
    case OpKind::BaseFieldSet:return apply_base_field(w,o);
    case OpKind::AreaFieldSet:return apply_area_field(w,o);
    case OpKind::ForceSet:return apply_force_field(w,o);
    case OpKind::ForceDiplo:return apply_diplo(w,o);
    case OpKind::PersonHomeSet:return apply_person_home(w,o);
    case OpKind::TreasureSet:return apply_treasure_set(w,o);
    case OpKind::TreasureOwner:return apply_treasure_owner(w,o);
    case OpKind::TreasureName:return apply_treasure_name(w,o);
    case OpKind::TerrainStyle:case OpKind::TerrainOption:case OpKind::TerrainLook:case OpKind::TerrainCopy:return true;   // te1221: drawing only (the DLL sends them with the marks)
    case OpKind::AreaNeutral: {   // 2026-12-21: the area's cells now (the edit screen and the new game's replay; refresh_owners keeps it)
        if(!area_can_be_neutral(w,o.a))return false;
        uint8_t *a=area_at(w,o.a);const unsigned force=o.c?0u:base_force(w,field<uint8_t>(a,off::AreaHomeBase));
        for(unsigned h=0;h<HexCount;++h)if(uint8_t *x=hex_at(w,h))if(field<uint16_t>(x,off::HexArea)==o.a)field<uint8_t>(x,off::HexOwner)=static_cast<uint8_t>(force);
        return true;
    }
    default:return false;   // NewForce: the DLL (original 2DA030 on the game UI thread); TacticDef / FormationDef: the DLL (encoded copy)
    }
}
// Index of the first NewForce op (ops.size() when there is none). At a new game the ops before it are applied before the original rebuild;
// it and every op after it wait for the first player screen (the original call needs the built game; later ops may name the new force).
inline size_t first_deferred(const EditSet &s) {
    for(size_t i=0;i<s.ops.size();++i)if(s.ops[i].kind==OpKind::NewForce)return i;
    return s.ops.size();
}
// local379: the force an op ends (해산 / 흡수 / 멸망 of force a clear its record), 0 for every other op.
inline unsigned ends_force(const Op &o) {return (o.kind==OpKind::ForceDisband || o.kind==OpKind::ForceAbsorb || o.kind==OpKind::ForceExtinct)?o.a:0u;}
inline unsigned player_force(const World &w) {
    uint8_t *d=w.root?field<uint8_t *>(w.root,off::WorldData):nullptr;
    return d?field<uint8_t>(d,off::WorldPlayerForce):0u;
}
// local379 (user decision D, 2026-12-03): the 세력선택 screen shows the forces before the deferred ops run, so the player may have picked a
// force the edits end; such an op is skipped at the replay (the player keeps his force).
inline bool spares_player(const World &w,const Op &o) {const unsigned f=ends_force(o);return f && f==player_force(w);}
// baseid-35 (user 2026-12-18 「무장 넣는게 왜 편집기에서 안되는거야?」): officers in a new gate. At a new game the structural ops run before the gates
// stand, so an op that names a new gate puts the officer into the gate's home city first; people_to_gates brings him over when it stands.
inline bool new_gate_number(unsigned b) {return b>MaxBase && b<=LastNewGate && !new_city(b);}
inline unsigned gate_home_city(const World &w,const std::vector<Op> &ops,unsigned gate) {
    unsigned area=0;for(const Op &o:ops)if(o.kind==OpKind::BaseCreate && (o.a&0xFFu)==gate)area=o.c;
    unsigned city=area?area_city(w,area):0u;for(const Op &o:ops)if(area && o.kind==OpKind::AreaBase && o.a==area)city=o.b;
    return city;
}
// New game, the gates stand and belong to their cities: who was last put into a new gate, and is still where the ops left him, goes there.
inline unsigned people_to_gates(const World &w,const std::vector<Op> &ops) {
    std::vector<uint8_t> last(MaxPersonNumber+1,0);
    for(const Op &o:ops) {
        if(o.kind==OpKind::NewForce)break;   // the ops after it run later, when the gate stands
        if(o.a>MaxPersonNumber)continue;
        if(o.kind==OpKind::PersonMove)last[o.a]=static_cast<uint8_t>(new_gate_number(o.c)?o.c:0u);
        else if(o.kind==OpKind::PersonRevive)last[o.a]=static_cast<uint8_t>(new_gate_number(o.b)?o.b:0u);
        else if(o.kind==OpKind::PersonHomeSet)last[o.a]=0;
    }
    unsigned moved=0;
    for(unsigned n=1;n<=MaxPersonNumber;++n)if(last[n])if(uint8_t *p=person_num(w,n)) {
        uint8_t &st=field<uint8_t>(p,off::PersonStatus);const unsigned city=gate_home_city(w,ops,last[n]);
        if((st!=StPlain && st!=StFree && st!=StGovernor) || !base_at(w,last[n]) || field<uint16_t>(p,off::PersonLocation)!=city || field<uint16_t>(p,off::PersonHome)!=city)continue;
        if(st!=StFree && person_force_of(w,p)!=base_force(w,last[n]))continue;
        if(st==StGovernor)st=StPlain;   // he filled the empty seat of the city meanwhile: settle_world, which follows, gives both seats again
        field<uint16_t>(p,off::PersonHome)=last[n];field<uint16_t>(p,off::PersonLocation)=last[n];++moved;
    }
    return moved;
}
// Edit session: a new gate follows its home city to another force (or to none); its officers do what those of a city in that case do
// (apply_base_owner_one): to their ruler's home base, or 재야 where they are when nobody holds the gate.
inline unsigned settle_gate_people(const World &w,unsigned gate) {
    const unsigned f=base_force(w,gate);unsigned moved=0;
    each_person(w,[&](unsigned,uint8_t *p) {
        const unsigned st=field<uint8_t>(p,off::PersonStatus);
        uint16_t &home=field<uint16_t>(p,off::PersonHome),&loc=field<uint16_t>(p,off::PersonLocation);
        if(st<StRuler || st>StPlain || (home!=gate && loc!=gate))return;
        const unsigned mine=person_force_of(w,p);if(mine==f)return;
        uint8_t *ruler=f && force_alive(w,mine)?force_ruler(w,mine):nullptr;const unsigned to=ruler?field<uint16_t>(ruler,off::PersonHome):0u;
        if(to && to!=gate && base_at(w,to)) {if(home==gate)home=static_cast<uint16_t>(to);if(loc==gate)loc=static_cast<uint16_t>(to);}
        else {
            field<uint8_t>(p,off::PersonStatus)=StFree;field<uint8_t>(p,off::PersonCorps)=0;
            field<uint8_t>(p,off::PersonPost)=static_cast<uint8_t>(FreePost);field<uint8_t>(p,off::PersonLoyalty)=0;
        }
        ++moved;
    });
    return moved;
}
inline unsigned gate_people(const World &w,unsigned gate) {
    unsigned n=0;if(gate)each_person(w,[&](unsigned,uint8_t *p){n+=field<uint16_t>(p,off::PersonHome)==gate || field<uint16_t>(p,off::PersonLocation)==gate;});
    return n;
}
// Structural ops in the order they were made (the edit screen applied them live in that order) up to `end`, then the map.
inline Counts apply_structure(const World &w,const EditSet &s,size_t end=static_cast<size_t>(-1),std::vector<Op> *not_done=nullptr) {
    Counts c;
    const auto count=[&](bool ok,const Op &o) {if(ok)++c.applied;else {++c.refused;if(not_done)not_done->push_back(o);}};
    for(size_t i=0;i<s.ops.size();++i) {
        const Op &o=s.ops[i];
        if(i>=end && !treasure_op(o.kind))continue;       // v6: treasure ops never wait for the deferred replay
        if(map_level(o.kind) || load_level(o))continue;   // load_level: the DLL (fixdefs) after every load
        if(o.kind==OpKind::BaseFieldSet && !land_base(o.a))continue;   // a new gate's values: the DLL, when the gate stands
        if(o.kind==OpKind::PersonMove && new_gate_number(o.c) && !base_at(w,o.c)) {
            Op city=o;city.c=gate_home_city(w,s.ops,o.c);count(apply_structure_op(w,city),o);continue;}
        if(o.kind==OpKind::PersonRevive && new_gate_number(o.b) && !base_at(w,o.b)) {
            Op city=o;city.b=gate_home_city(w,s.ops,o.b);count(apply_structure_op(w,city),o);continue;}
        count(apply_structure_op(w,o),o);
    }
    return c;
}
inline Counts apply_map(const World &w,const EditSet &s,bool live) {
    Counts c;
    bool homes=false;
    for(const Op &o:s.ops)if(map_level(o.kind)) {if(apply_map_op(w,o,live))++c.applied;else ++c.refused;homes=homes || o.kind==OpKind::AreaBase;}
    if(homes && !live && !w.kept)settle_gates(w);   // baseid-95: the gate's owner says whose land it stands on
    return c;
}
// v5: a version 1 set names officers by slot index; with the world of the same scenario the slot table gives the number. Returns the ops
// changed. An op whose slot has no officer keeps its id (it is refused when applied).
inline unsigned convert_legacy(const World &w,EditSet &s) {
    if(!s.legacy_slots)return 0;
    unsigned changed=0;
    for(Op &o:s.ops) {
        if(o.kind!=OpKind::PersonMove && o.kind!=OpKind::PersonFree && o.kind!=OpKind::PersonKill && o.kind!=OpKind::NewForce && o.kind!=OpKind::PersonFieldSet)continue;
        const unsigned n=number_of_slot(w,o.a);
        if(person_number_ok(n) && n!=o.a) {o.a=n;++changed;}
    }
    s.legacy_slots=false;
    return changed;
}
// ---- s68 (refactor1214-46, user 2026-12-16 「편집이 같은 시나리오라면 동일하게 적용되면 좋겠는데」): a scenario's later edits reach the saves
// made from it. A save keeps the edit list it was made with (its marker); at a load that list is compared with the scenario file of now
// and only what differs is written. Followed: what an officer, a trait, a treasure IS. Left to the save: what the game goes on changing
// (allegiance, place, life, bases, forces, corps, soldiers, gold, loyalty, post, merit, diplomacy, population, treasure owners,
// relations) and the map (an army or a facility may stand on the cell). The common data (load_level) is written again from the whole
// new list at every load anyway, so there an edit that was taken out goes back to the original value too.
inline bool person_field_follows(unsigned f) {
    return f<FieldLoyalty || f==FieldAffinity || (f>=FieldTrait && f<FieldTrait+TraitSlots) || (f>=FieldTactic && f<FieldTactic+TacticSlots) ||
        f==FieldYear+1 || f==FieldYear+2 || f==FieldFormation || f==FieldPrinciple || f==FieldPolicy || f==FieldPolicyLevel ||
        (f>=FieldInner && f<FieldInner+InnerFields);
}
inline bool follows_save(const Op &o) {
    if(map_level(o.kind) || load_level(o))return false;
    return o.kind==OpKind::PersonFieldSet?person_field_follows(o.b):o.kind==OpKind::TraitDef || o.kind==OpKind::TraitName || o.kind==OpKind::TreasureSet || o.kind==OpKind::TreasureName;
}
// The value to write for an officer field the save already has an edit of (`old`): an ability keeps what it grew in the game (now + new -
// old), 진형 keeps the formations learned since (only the bits the edit changed), every other field is the new value.
inline uint32_t followed_value(const PersonField &f,uint32_t now,uint32_t old,uint32_t next) {
    if(f.id==FieldFormation)return (now&~(old&~next))|(next&~old);
    if(f.id>=FieldLoyalty)return next;
    const long long cap=person_field_max(f),v=static_cast<long long>(now)+std::min<long long>(next,cap)-std::min<long long>(old,cap);
    return static_cast<uint32_t>(std::max<long long>(f.min,std::min(v,cap)));
}
struct Followed {Counts officers,things;unsigned common=0;bool any() const {return officers.applied || officers.refused || things.applied || things.refused || common;}};
// `mark` = the save's list, changed to what the world holds afterwards (the next save's marker); `now` = the scenario file's list. A refused op
// (an officer who died, a treasure the save does not have) leaves the old entry, so the next load asks again.
inline Followed follow_scenario(const World &w,EditSet &mark,const EditSet &now) {
    Followed r;
    const auto key=[](const Op &o){return (static_cast<uint64_t>(o.kind)<<56)|(static_cast<uint64_t>(o.a)<<24)|o.b;};
    std::map<uint64_t,size_t> had,want;   // the last op of a target is its value (field edits are kept in order)
    for(size_t i=0;i<mark.ops.size();++i)if(follows_save(mark.ops[i]))had[key(mark.ops[i])]=i;
    for(size_t i=0;i<now.ops.size();++i)if(follows_save(now.ops[i]))want[key(now.ops[i])]=i;
    for(size_t i=0;i<now.ops.size();++i) {
        const Op &o=now.ops[i];if(!follows_save(o) || want[key(o)]!=i)continue;
        const auto old=had.find(key(o));
        if(old!=had.end() && mark.ops[old->second].c==o.c)continue;
        Op put=o;bool ok=true;
        if(o.kind==OpKind::PersonFieldSet) {
            uint8_t *p=person_num(w,o.a);const PersonField *f=person_field(o.b);ok=p && f;
            if(ok && old!=had.end())put.c=followed_value(*f,read_person_field(p,*f),mark.ops[old->second].c,o.c);
        } else if(o.kind==OpKind::TreasureSet || o.kind==OpKind::TreasureName)ok=treasure_kind(treasure_at(w,o.a))!=0;   // a treasure made after the save has no owner there
        ok=ok && apply_structure_op(w,put);
        Counts &c=o.kind==OpKind::PersonFieldSet?r.officers:r.things;
        if(!ok) {++c.refused;continue;}
        ++c.applied;
        if(old!=had.end())mark.ops[old->second]=o;else mark.ops.push_back(o);
    }
    std::vector<Op> before,after;
    for(const Op &o:mark.ops)if(load_level(o))before.push_back(o);
    for(const Op &o:now.ops)if(load_level(o))after.push_back(o);
    const auto has=[](const std::vector<Op> &v,const Op &o){for(const Op &e:v)if(e.kind==o.kind && e.a==o.a && e.b==o.b && e.c==o.c)return true;return false;};
    for(const Op &o:after)if(!has(before,o))++r.common;
    for(const Op &o:before)if(!has(after,o))++r.common;
    if(r.common) {
        mark.ops.erase(std::remove_if(mark.ops.begin(),mark.ops.end(),[](const Op &o){return load_level(o);}),mark.ops.end());
        mark.ops.insert(mark.ops.end(),after.begin(),after.end());
    }
    return r;
}
// The editor renames a scenario's file when its name changes, so the markers of its saves must name the new file. A marker from before the
// file line is told by the old name and the original scenario (`only` = no other entry has that name). Slot-id markers are left alone:
// serialize writes the number format.
inline bool marker_renamed(EditSet &mark,const std::wstring &from,const std::wstring &name,bool only,int base,const std::wstring &to) {
    if(mark.legacy_slots || mark.base!=base || to.empty() || (mark.file.empty()?!only || name.empty() || mark.name!=name:mark.file!=from))return false;
    mark.file=to;return true;
}
// 「빈 성으로」 (v5): 0 = can be emptied now, 1 = already empty, 2 = a tribe city held by its tribe (이민족 없애기 instead), 3 = the force's
// last base (멸망 instead), 4 = the ruler's home: `ruler_to` = the force's other base the ruler moves to first (his corps first).
enum EmptyCheck : unsigned {EmptyOk=0,EmptyAlready,EmptyTribe,EmptyLast,EmptyRulerHome};
inline unsigned empty_base_check(const World &w,unsigned base,unsigned &ruler_to) {
    ruler_to=0;
    const unsigned f=base_force(w,base);
    if(!f)return EmptyAlready;
    if(f>=FirstTribeForce && f<=LastTribeForce)return EmptyTribe;
    unsigned others=0,same_corps=0,any=0;
    uint8_t *ruler=force_ruler(w,f);
    const unsigned rcorps=ruler?field<uint8_t>(ruler,off::PersonCorps):0;
    for(unsigned b=1;b<=LastCity;b=next_base(b)) {
        if(b==base || base_force(w,b)!=f)continue;
        ++others;if(!any)any=b;
        if(!same_corps && field<uint8_t>(base_at(w,b),off::BaseCorps)==rcorps)same_corps=b;
    }
    if(!others)return EmptyLast;
    if(ruler && field<uint16_t>(ruler,off::PersonHome)==base) {ruler_to=same_corps?same_corps:any;return EmptyRulerHome;}
    return EmptyOk;
}
// 「새 세력 만들기」 base: no owner, or a base its force can lose (not its ruler's home, not its last base, not a tribe's city).
inline bool new_force_base_ok(const World &w,unsigned base) {
    if(!base_at(w,base))return false;
    unsigned to=0;const unsigned c=empty_base_check(w,base,to);
    return c==EmptyAlready || c==EmptyOk;
}
// ---- v5 searches over the world (the panel's 개성 검색 / 인연 검색, user 2026-12-03)
// Officers holding trait `trait` in any of the 9 slots.
inline std::vector<unsigned> trait_holders(const World &w,unsigned trait) {
    std::vector<unsigned> out;if(!trait)return out;
    each_person(w,[&](unsigned n,uint8_t *p){for(unsigned k=0;k<TraitSlots;++k)if(field<uint16_t>(p,off::PersonTraits+k*2)==trait){out.push_back(n);break;}});
    return out;
}
// Relation kinds of 인연 검색, in the order the panel lists them.
enum Bond : uint8_t {BondFather=0,BondMother,BondChild,BondSpouse,BondSibling,BondSworn,BondLikes,BondLikedBy,BondHates,BondHatedBy,BondClan,BondKinds};
inline const wchar_t *bond_word(unsigned k) {
    static const wchar_t *const words[BondKinds]={L"부친",L"모친",L"자녀",L"배우자",L"형제",L"의형제",L"친애",L"친애받음",L"혐오",L"혐오받음",L"일족"};
    return k<BondKinds?words[k]:L"";
}
struct BondRow {unsigned number;uint8_t kind;};
inline std::vector<BondRow> bonds_of(const World &w,unsigned number) {
    std::vector<BondRow> out;uint8_t *me=person_num(w,number);if(!me)return out;
    const unsigned father=field<uint16_t>(me,off::PersonFather),mother=field<uint16_t>(me,off::PersonMother),spouse=field<uint16_t>(me,off::PersonSpouse),
        sworn=field<uint16_t>(me,off::PersonSworn),clan=field<uint16_t>(me,off::PersonClan);
    auto in_list=[](uint8_t *p,unsigned at,unsigned who){for(unsigned k=0;k<8;++k)if(field<uint16_t>(p,at+k*2)==who)return true;return false;};
    std::vector<uint8_t> seen(BondKinds*(MaxPersonNumber+1)/8+1,0);
    auto add=[&](unsigned n,unsigned kind){const size_t bit=kind*(MaxPersonNumber+1)+n;if(seen[bit/8]&(1u<<(bit%8)))return;seen[bit/8]|=static_cast<uint8_t>(1u<<(bit%8));out.push_back({n,static_cast<uint8_t>(kind)});};
    if(person_num(w,father))add(father,BondFather);
    if(person_num(w,mother))add(mother,BondMother);
    if(person_num(w,spouse))add(spouse,BondSpouse);
    for(unsigned k=0;k<8;++k) {
        const unsigned l=field<uint16_t>(me,off::PersonLikes+k*2),h=field<uint16_t>(me,off::PersonHates+k*2);
        if(person_num(w,l))add(l,BondLikes);
        if(person_num(w,h))add(h,BondHates);
    }
    each_person(w,[&](unsigned n,uint8_t *p) {
        if(n==number)return;
        const unsigned pf=field<uint16_t>(p,off::PersonFather),pm=field<uint16_t>(p,off::PersonMother);
        if(pf==number || pm==number)add(n,BondChild);
        if(field<uint16_t>(p,off::PersonSpouse)==number)add(n,BondSpouse);
        if((father && pf==father) || (mother && pm==mother))add(n,BondSibling);
        if(sworn && field<uint16_t>(p,off::PersonSworn)==sworn)add(n,BondSworn);
        if(in_list(p,off::PersonLikes,number))add(n,BondLikedBy);
        if(in_list(p,off::PersonHates,number))add(n,BondHatedBy);
        if(clan && field<uint16_t>(p,off::PersonClan)==clan)add(n,BondClan);
    });
    return out;
}
// ---- v5 base hexes (거점 칸 = the cells whose area's home base is the base; user 2026-12-02 「거점 자체가 갖고 있는 칸」)
inline unsigned base_of_hex(const World &w,unsigned hex) {
    uint8_t *h=hex_at(w,hex);if(!h)return 0;
    uint8_t *a=area_at(w,field<uint16_t>(h,off::HexArea));
    return a?field<uint8_t>(a,off::AreaHomeBase):0;
}
inline void count_base_hexes(const World &w,unsigned counts[LastCity+1]) {
    for(unsigned b=0;b<=LastCity;++b)counts[b]=0;
    unsigned area_base[MaxArea+1]={};
    for(unsigned a=1;a<=MaxArea;++a)if(uint8_t *ar=area_at(w,a))area_base[a]=field<uint8_t>(ar,off::AreaHomeBase);
    for(unsigned h=0;h<HexCount;++h)if(uint8_t *x=hex_at(w,h)) {const unsigned a=field<uint16_t>(x,off::HexArea);if(a && a<=MaxArea && area_base[a]<=LastCity)++counts[area_base[a]];}
}
// A cell may change its area only where the map op allows it (paintable terrain, no facility; the live op also refuses armies).
inline bool hex_movable(const World &w,unsigned hex) {
    uint8_t *h=hex_at(w,hex);
    return h && field<uint16_t>(h,off::HexArea) && paintable_terrain(field<uint8_t>(h,off::HexTerrain)) && !field<uint16_t>(h,off::HexFacility);
}
// te1221 round 1: the area a cell with none joins when it is painted passable: the area most of its six neighbours hold (the first of
// equals), else the most common one two cells out; 0 when none is near.
inline unsigned nearest_area(const World &w,unsigned hex) {
    for(unsigned radius=1;radius<=2;++radius) {
        unsigned seen[19]={},counts[19]={},n=0,best=0,best_count=0;
        for(unsigned c:hex_disc(hex,radius)) {
            if(c==hex)continue;
            uint8_t *h=hex_at(w,c);if(!h)continue;
            const unsigned a=field<uint16_t>(h,off::HexArea);if(!a || !area_at(w,a))continue;
            unsigned i=0;while(i<n && seen[i]!=a)++i;
            if(i==n) {if(n>=19)continue;seen[n++]=a;}
            if(++counts[i]>best_count) {best_count=counts[i];best=a;}
        }
        if(best)return best;
    }
    return 0;
}
// Area of base `to` for cell `hex`: a neighbouring cell's area that belongs to `to` (planned changes first), else the `to` area whose centre
// cell is nearest (the brush may paint away from the border). 0 = `to` has no area.
inline unsigned area_for_base(const World &w,unsigned hex,unsigned to,const std::vector<std::pair<unsigned,unsigned>> *planned=nullptr) {
    unsigned n[6];const unsigned c=hex_neighbors(hex,n);
    for(unsigned k=0;k<c;++k) {
        if(planned)for(const auto &pl:*planned)if(pl.first==n[k])if(uint8_t *a=area_at(w,pl.second))if(field<uint8_t>(a,off::AreaHomeBase)==to)return pl.second;
        if(uint8_t *h=hex_at(w,n[k])) {const unsigned area=field<uint16_t>(h,off::HexArea);if(uint8_t *a=area_at(w,area))if(field<uint8_t>(a,off::AreaHomeBase)==to)return area;}
    }
    unsigned best=0,dist=~0u;
    for(unsigned a=1;a<=MaxArea;++a) {
        uint8_t *ar=area_at(w,a);if(!ar || field<uint8_t>(ar,off::AreaHomeBase)!=to)continue;
        const unsigned centre=field<uint16_t>(ar,off::AreaCenter);if(centre>=HexCount)continue;
        const unsigned d=hex_distance(hex,centre);if(d<dist){dist=d;best=a;}
    }
    return best;
}
// 「개수로 넘기기」: up to `count` cells of base `from` go to the neighbouring base `to`, one at a time: of the `from` cells that touch `to`
// (cells already given count as `to`), the one with the most `to` neighbours goes first (a smooth border that moves inward); a cell is
// skipped when it cannot move or when taking it would cut a remaining `from` cell off the base's own cell (its building cell). Returns
// HexArea ops in order (fewer than `count` when no cell can go).
inline std::vector<Op> plan_transfer(const World &w,unsigned from,unsigned to,unsigned count) {
    std::vector<Op> out;if(!from || !to || from==to || !count)return out;
    std::vector<uint8_t> mine(HexCount,0),theirs(HexCount,0);
    std::vector<unsigned> cells;
    for(unsigned h=0;h<HexCount;++h) {const unsigned b=base_of_hex(w,h);if(b==from){mine[h]=1;cells.push_back(h);}else if(b==to)theirs[h]=1;}
    if(cells.size()<2)return out;
    unsigned anchor=HexCount;
    if(uint8_t *bd=building_at(w,from)) {const unsigned cell=field<uint16_t>(bd,off::BuildingCell);if(cell<HexCount && mine[cell])anchor=cell;}
    if(anchor==HexCount)for(unsigned h:cells)if(!hex_movable(w,h)){anchor=h;break;}
    if(anchor==HexCount)anchor=cells.front();
    unsigned total=static_cast<unsigned>(cells.size());
    std::vector<std::pair<unsigned,unsigned>> planned;   // cell -> new area
    auto connected=[&](unsigned removed_cell)->bool {   // every remaining `from` cell still reaches the anchor without `removed_cell`
        std::vector<uint8_t> seen(HexCount,0);std::vector<unsigned> stack{anchor};seen[anchor]=1;unsigned reached=1;
        while(!stack.empty()) {
            unsigned h=stack.back();stack.pop_back();unsigned n[6];const unsigned c=hex_neighbors(h,n);
            for(unsigned k=0;k<c;++k)if(mine[n[k]] && !seen[n[k]] && n[k]!=removed_cell){seen[n[k]]=1;++reached;stack.push_back(n[k]);}
        }
        return reached==total-1;
    };
    while(out.size()<count) {
        std::vector<std::pair<unsigned,unsigned>> cand;   // (to-neighbours, cell)
        for(unsigned h:cells) {
            if(!mine[h] || h==anchor || !hex_movable(w,h))continue;
            unsigned n[6];const unsigned c=hex_neighbors(h,n);unsigned touch=0;
            for(unsigned k=0;k<c;++k)if(theirs[n[k]])++touch;
            if(touch)cand.push_back({touch,h});
        }
        std::sort(cand.begin(),cand.end(),[](const std::pair<unsigned,unsigned> &x,const std::pair<unsigned,unsigned> &y){return x.first!=y.first?x.first>y.first:x.second<y.second;});
        bool moved=false;
        for(const auto &c:cand) {
            if(!connected(c.second))continue;
            const unsigned area=area_for_base(w,c.second,to,&planned);if(!area)continue;
            planned.push_back({c.second,area});out.push_back(Op{OpKind::HexArea,c.second,area,0});
            mine[c.second]=0;theirs[c.second]=1;--total;moved=true;break;
        }
        if(!moved)break;
    }
    return out;
}
// ---- v6 지역 (area) editing (user 2026-12-03 「영역 도 다른 거점(부)에 넘겨줄 수 있는 기능」, 예: 어 109 진류 -> 언릉 115 허창)
inline std::wstring area_name(const World &w,unsigned area) {
    std::wstring out;uint8_t *a=area_at(w,area);if(!a)return out;
    for(unsigned i=0;i<9;++i) {wchar_t c=static_cast<wchar_t>(field<uint16_t>(a,off::AreaName+i*2));if(!c)break;out+=c;}
    return out;
}
inline void count_area_cells(const World &w,std::vector<unsigned> &out) {
    out.assign(MaxArea+1,0);
    for(unsigned h=0;h<HexCount;++h)if(uint8_t *x=hex_at(w,h)) {const unsigned a=field<uint16_t>(x,off::HexArea);if(a && a<=MaxArea)++out[a];}
}
// 「지역 칸 넘기기」: up to `count` cells of area `from` go to area `to`, from the shared border inward (the cells with the most `to`
// neighbours first); the centre cell of `from` never moves and every remaining `from` cell must still reach it. Returns HexArea ops in order.
inline std::vector<Op> plan_area_transfer(const World &w,unsigned from,unsigned to,unsigned count) {
    std::vector<Op> out;uint8_t *fa=area_at(w,from);
    if(!fa || !area_at(w,to) || from==to || !count)return out;
    std::vector<uint8_t> mine(HexCount,0),theirs(HexCount,0);std::vector<unsigned> cells;
    for(unsigned h=0;h<HexCount;++h)if(uint8_t *x=hex_at(w,h)) {const unsigned a=field<uint16_t>(x,off::HexArea);if(a==from){mine[h]=1;cells.push_back(h);}else if(a==to)theirs[h]=1;}
    const unsigned anchor=field<uint16_t>(fa,off::AreaCenter);
    if(anchor>=HexCount || !mine[anchor] || cells.size()<2)return out;
    unsigned total=static_cast<unsigned>(cells.size());
    auto connected=[&](unsigned removed)->bool {
        std::vector<uint8_t> seen(HexCount,0);std::vector<unsigned> stack{anchor};seen[anchor]=1;unsigned reached=1;
        while(!stack.empty()) {
            unsigned h=stack.back();stack.pop_back();unsigned n[6];const unsigned c=hex_neighbors(h,n);
            for(unsigned k=0;k<c;++k)if(mine[n[k]] && !seen[n[k]] && n[k]!=removed){seen[n[k]]=1;++reached;stack.push_back(n[k]);}
        }
        return reached==total-1;
    };
    while(out.size()<count) {
        std::vector<std::pair<unsigned,unsigned>> cand;
        for(unsigned h:cells) {
            if(!mine[h] || h==anchor || !hex_movable(w,h))continue;
            unsigned n[6];const unsigned c=hex_neighbors(h,n);unsigned touch=0;
            for(unsigned k=0;k<c;++k)if(theirs[n[k]])++touch;
            if(touch)cand.push_back({touch,h});
        }
        std::sort(cand.begin(),cand.end(),[](const std::pair<unsigned,unsigned> &x,const std::pair<unsigned,unsigned> &y){return x.first!=y.first?x.first>y.first:x.second<y.second;});
        bool moved=false;
        for(const auto &c:cand) {
            if(!connected(c.second))continue;
            out.push_back(Op{OpKind::HexArea,c.second,to,0});mine[c.second]=0;theirs[c.second]=1;--total;moved=true;break;
        }
        if(!moved)break;
    }
    return out;
}
// Area adjacency (area +0x56 u16[8], +0x66 mask: bit i = slot i counts for 인접 효과 268600). Common data, not in the scenario / save: the DLL
// writes it again after every load of a game whose cells moved between areas and puts the originals back for any other game.
// Only what the cell edits changed is applied to the original lists (an original neighbour that never touched by cells stays): a HexArea op
// keeps the cell's original area in c (0 = unknown, a v5 op: that cell counts as unchanged). A pair that touched before the edits and not
// after leaves its slot empty (bit set); a pair that touches only after takes the first empty slot (bit set), the longest shared border first;
// a kept neighbour keeps its slot and its mask bit. No empty slot left: the new neighbour is dropped (`dropped`).
inline unsigned compute_adjacency(const World &w,const EditSet &s,std::vector<Adjacency> &out,std::vector<uint8_t> &changed,unsigned *dropped=nullptr) {
    out.assign(MaxArea+1,Adjacency{});changed.assign(MaxArea+1,0);if(dropped)*dropped=0;
    std::vector<uint16_t> now_area(HexCount,0),old_area;
    for(unsigned h=0;h<HexCount;++h)if(uint8_t *x=hex_at(w,h))now_area[h]=field<uint16_t>(x,off::HexArea);
    old_area=now_area;
    std::vector<unsigned> edited;
    for(const Op &o:s.ops)if(o.kind==OpKind::HexArea && o.a<HexCount && o.c && o.c<=MaxArea && now_area[o.a]==o.b && o.c!=o.b) {old_area[o.a]=static_cast<uint16_t>(o.c);edited.push_back(o.a);}
        else if(o.kind==OpKind::AreaCreate) {const unsigned h=area_create_centre(o);if(h<HexCount && now_area[h]==o.a) {
            unsigned from=o.c;for(const Op &e:s.ops) {if(&e==&o)break;if(e.kind==OpKind::HexArea && e.a==h && e.c)from=e.c;}   // the cell had gone to the source by an edit
            old_area[h]=static_cast<uint16_t>(from);edited.push_back(h);
        }}
    if(edited.empty())return 0;
    // The areas whose border could have changed (the edited cells, then and now, and the cells beside them), one column each; then one walk over
    // the map counts the shared sides of their pairs then and now (baseid-71: was one walk per lost or gained pair).
    std::vector<uint16_t> column(MaxArea+1,0);std::vector<unsigned> areas(1,0);
    const auto take=[&](unsigned a){if(a && a<=MaxArea && !column[a]) {column[a]=static_cast<uint16_t>(areas.size());areas.push_back(a);}};
    for(unsigned h:edited) {
        take(now_area[h]);take(old_area[h]);unsigned n[6];const unsigned c=hex_neighbors(h,n);
        for(unsigned k=0;k<c;++k) {take(now_area[n[k]]);take(old_area[n[k]]);}
    }
    const size_t side=areas.size();
    std::vector<uint32_t> before(side*side,0),after(side*side,0);
    for(unsigned h=0;h<HexCount;++h) {
        const unsigned na=now_area[h]<=MaxArea?column[now_area[h]]:0u,oa=old_area[h]<=MaxArea?column[old_area[h]]:0u;
        if(!na && !oa)continue;
        unsigned n[6];const unsigned c=hex_neighbors(h,n);
        for(unsigned k=0;k<c;++k) {
            const unsigned nb=now_area[n[k]]<=MaxArea?column[now_area[n[k]]]:0u,ob=old_area[n[k]]<=MaxArea?column[old_area[n[k]]]:0u;
            if(na && nb && na!=nb)++after[na*side+nb];
            if(oa && ob && oa!=ob)++before[oa*side+ob];
        }
    }
    for(unsigned a=1;a<=MaxArea;++a)if(uint8_t *ar=area_at(w,a)) {
        for(unsigned i=0;i<8;++i)out[a].slot[i]=field<uint16_t>(ar,off::AreaAdjacent+i*2);
        out[a].mask=field<uint8_t>(ar,off::AreaAdjMask);
    }
    for(size_t x=1;x<side;++x)for(size_t y=1;y<side;++y) {   // lost
        if(!before[x*side+y] || after[x*side+y])continue;
        const unsigned a=areas[x],b=areas[y];
        for(unsigned i=0;i<8;++i)if(out[a].slot[i]==b) {out[a].slot[i]=0;out[a].mask=static_cast<uint8_t>(out[a].mask|(1u<<i));changed[a]=1;}
    }
    // The game also lists neighbours that share no side on the map: a removed area leaves every list (289 and 291 kept 287, 2026-12-19).
    for(const Op &o:s.ops)if(o.kind==OpKind::AreaVoid && o.a<=MaxArea && std::find(now_area.begin(),now_area.end(),o.a)==now_area.end())
        for(unsigned a=1;a<=MaxArea;++a)for(unsigned i=0;i<8;++i)if(out[a].slot[i] && (out[a].slot[i]==o.a || a==o.a)) {out[a].slot[i]=0;out[a].mask=static_cast<uint8_t>(out[a].mask|(1u<<i));changed[a]=1;}
    std::vector<std::pair<uint32_t,unsigned>> gained;
    for(size_t x=1;x<side;++x)for(size_t y=1;y<side;++y)if(after[x*side+y] && !before[x*side+y])gained.push_back({(areas[x]<<16)|areas[y],after[x*side+y]});
    std::sort(gained.begin(),gained.end(),[](const std::pair<uint32_t,unsigned> &x,const std::pair<uint32_t,unsigned> &y){return x.second!=y.second?x.second>y.second:x.first<y.first;});
    for(const auto &p:gained) {
        const unsigned a=p.first>>16,b=p.first&0xFFFF;
        if(!area_at(w,a))continue;
        bool have=false;for(unsigned i=0;i<8;++i)if(out[a].slot[i]==b)have=true;
        if(have)continue;
        bool put=false;
        for(unsigned i=0;i<8 && !put;++i)if(!out[a].slot[i]) {out[a].slot[i]=static_cast<uint16_t>(b);out[a].mask=static_cast<uint8_t>(out[a].mask|(1u<<i));changed[a]=1;put=true;}
        if(!put && dropped)++*dropped;
    }
    unsigned n=0;for(unsigned a=1;a<=MaxArea;++a)if(changed[a])++n;
    return n;
}
inline void write_adjacency(const World &w,unsigned area,const Adjacency &adj) {
    uint8_t *ar=area_at(w,area);if(!ar)return;
    for(unsigned i=0;i<8;++i)field<uint16_t>(ar,off::AreaAdjacent+i*2)=adj.slot[i];
    field<uint8_t>(ar,off::AreaAdjMask)=adj.mask;
}
// The lists after the cell edits, then the joined / cut pairs of the edits on top (baseid-33).
inline bool has_links(const EditSet &s) {for(const Op &o:s.ops)if(o.kind==OpKind::AreaLink)return true;return false;}
inline unsigned compute_links(const World &w,const EditSet &s,std::vector<Adjacency> &out,std::vector<uint8_t> &changed,unsigned *dropped=nullptr) {
    unsigned n=compute_adjacency(w,s,out,changed,dropped);
    if(!has_links(s))return n;
    if(!n)for(unsigned a=1;a<=MaxArea;++a)out[a]=read_adjacency(w,a);
    for(const Op &o:s.ops)if(o.kind==OpKind::AreaLink) {
        const unsigned x=o.a&0xFFFFu,y=o.a>>16;if(!area_at(w,x) || !area_at(w,y))continue;
        Adjacency p=out[x],q=out[y];
        if(!link_set(p,y,o.c!=0) || !link_set(q,x,o.c!=0)) {if(dropped)++*dropped;continue;}
        out[x]=p;out[y]=q;changed[x]=changed[y]=1;
    }
    n=0;for(unsigned a=1;a<=MaxArea;++a)n+=changed[a];
    return n;
}
inline bool moves_cells(const EditSet &s) {for(const Op &o:s.ops)if(o.kind==OpKind::HexArea || creates_area(o.kind))return true;return false;}
// ---- v5 어울림 붓 (natural brush, user 2026-12-02 결정 A): terrain pairs learnt from the current map; never makes a neighbour pair the
// map does not have; a gradient from the centre (고산 inside, 저산 outside); a random edge; towns, cities, gates and ports never change.
// v9 (user 2026-12-04 「어울림붓이 너무 … 헥스 중심이랄까? 좀더 테두리 타일하고도 어울리게」): the table also counts how often each
// neighbour pair occurs (count[a][b] = cells of a with a neighbour b), so the brush can prefer the transitions the map uses most.
struct PairTable {bool seen[32][32];uint32_t count[32][32];uint32_t total[32];};
inline void learn_pairs(const World &w,PairTable &t) {
    memset(&t,0,sizeof(t));
    for(unsigned h=0;h<HexCount;++h) {
        uint8_t *x=hex_at(w,h);if(!x)continue;const unsigned a=field<uint8_t>(x,off::HexTerrain)&31;
        unsigned n[6];const unsigned c=hex_neighbors(h,n);
        for(unsigned k=0;k<c;++k)if(uint8_t *y=hex_at(w,n[k])) {const unsigned b=field<uint8_t>(y,off::HexTerrain)&31;t.seen[a][b]=t.seen[b][a]=true;++t.count[a][b];++t.total[a];}
    }
}
inline double pair_freq(const PairTable &t,unsigned a,unsigned b) {a&=31;b&=31;return t.total[a]?static_cast<double>(t.count[a][b])/t.total[a]:0.0;}
struct NaturalKind {const wchar_t *name;uint8_t ids[3];uint8_t count;};   // ids outer -> inner
inline const NaturalKind *natural_kinds(unsigned &count) {
    static const NaturalKind kinds[]={{L"산",{8,9,10},3},{L"숲",{5,0,0},1},{L"밀림",{5,6,0},2},{L"습지",{4,0,0},1},{L"물",{12,13,14},3},
        {L"평지",{1,0,0},1},{L"모래",{3,0,0},1},{L"험지",{11,19,20},3}};
    count=static_cast<unsigned>(sizeof(kinds)/sizeof(kinds[0]));return kinds;
}
inline uint32_t brush_random(uint32_t &s) {s=s*1664525u+1013904223u;return s>>8;}
// v9 shape and blend (user 2026-12-04, confirmed G):
//  - outline: one random value per cell of the disc, averaged with its neighbours twice and stretched to 0..1 (blobs a few cells wide);
//    the ring distance is moved by that noise, so the edge wanders instead of following the hex rings, and the inner/outer layers
//    (고산 / 중산 / 저산) follow the same wandering distance;
//  - layers are placed outer first, then once more inner first, so an inner layer sits on its own outer layer (every neighbour pair is
//    checked when the later of the two cells changes: no pair the map lacks);
//  - a lone cell whose six neighbours all differ takes the layer most of them have (no speckles);
//  - outer ring: a cell just outside that touches the stamp may take the stamp's outer terrain or a soft terrain the map often puts next
//    to it (평지·모래·습지·숲·밀림·저산), when that fits its neighbours clearly better (learnt pair frequencies) and a roll allows;
//  - towns, cities, gates, ports and cells with a base number (+0x1A, the base's own cells) never change.
inline std::vector<Op> plan_natural(const World &w,const PairTable &pairs,unsigned centre,unsigned radius,unsigned kind,uint32_t seed) {
    std::vector<Op> out;unsigned kinds=0;const NaturalKind *k=natural_kinds(kinds);
    if(kind>=kinds || centre>=HexCount)return out;
    const NaturalKind &nk=k[kind];
    std::vector<unsigned> rings;const std::vector<unsigned> cells=hex_disc(centre,radius+2,&rings);
    const size_t n=cells.size();
    std::vector<size_t> order(n);for(size_t i=0;i<n;++i)order[i]=i;
    std::sort(order.begin(),order.end(),[&](size_t x,size_t y){return cells[x]<cells[y];});
    auto index_of=[&](unsigned h)->size_t {
        size_t lo=0,hi=n;
        while(lo<hi) {const size_t mid=(lo+hi)/2;if(cells[order[mid]]<h)lo=mid+1;else hi=mid;}
        return lo<n && cells[order[lo]]==h?order[lo]:n;
    };
    uint32_t rnd=seed^(centre*2654435761u);
    std::vector<double> noise(n);
    for(size_t i=0;i<n;++i)noise[i]=(brush_random(rnd)%1000)/1000.0;
    for(unsigned pass=0;pass<2;++pass) {
        std::vector<double> next(n);
        for(size_t i=0;i<n;++i) {
            double s=noise[i];unsigned c=1,nb[6];const unsigned m=hex_neighbors(cells[i],nb);
            for(unsigned j=0;j<m;++j) {const size_t x=index_of(nb[j]);if(x<n) {s+=noise[x];++c;}}
            next[i]=s/c;
        }
        noise.swap(next);
    }
    {double lo=1,hi=0;for(double v:noise) {lo=std::min(lo,v);hi=std::max(hi,v);}for(double &v:noise)v=hi>lo?(v-lo)/(hi-lo):0.5;}
    std::vector<unsigned> now(n),plan(n,0);   // plan 0 = unchanged
    for(size_t i=0;i<n;++i) {uint8_t *x=hex_at(w,cells[i]);now[i]=x?field<uint8_t>(x,off::HexTerrain):0;}
    auto terrain_at=[&](unsigned h)->unsigned {
        const size_t x=index_of(h);if(x<n)return plan[x]?plan[x]:now[x];
        uint8_t *c=hex_at(w,h);return c?field<uint8_t>(c,off::HexTerrain):0;
    };
    auto editable=[&](size_t i)->bool {uint8_t *x=hex_at(w,cells[i]);return x && paintable_terrain(now[i]) && field<uint16_t>(x,off::HexFacility)==0;};
    auto fits=[&](unsigned h,unsigned t)->bool {
        unsigned nb[6];const unsigned m=hex_neighbors(h,nb);
        for(unsigned j=0;j<m;++j)if(hex_at(w,nb[j]) && !pairs.seen[t&31][terrain_at(nb[j])&31])return false;
        return true;
    };
    auto set=[&](size_t i,unsigned t) {plan[i]=t==now[i]?0u:t;};
    // outline and layers
    const double amp=radius>=2?1.6:radius==1?0.8:0.0,edge=radius+0.5;
    std::vector<double> depth(n,-1.0);
    for(size_t i=0;i<n;++i) {
        if(rings[i]>radius+1)continue;
        const double e=rings[i]+(noise[i]-0.5)*amp;
        if(e<edge)depth[i]=std::min(1.0,(edge-e)/edge);
    }
    std::vector<size_t> inside;for(size_t i=0;i<n;++i)if(depth[i]>=0 && editable(i))inside.push_back(i);
    std::stable_sort(inside.begin(),inside.end(),[&](size_t x,size_t y){return depth[x]<depth[y];});   // outer first
    auto layer=[&](size_t i)->unsigned {unsigned idx=nk.count>1?static_cast<unsigned>(depth[i]*nk.count):0;return idx>=nk.count?nk.count-1:idx;};
    std::vector<uint8_t> placed(n,0);
    std::vector<int> level(n,-1);   // index in nk.ids of the placed layer
    for(size_t i:inside) {   // every cell first takes the outermost layer that fits
        for(unsigned j=0;j<=layer(i);++j)if(fits(cells[i],nk.ids[j])) {set(i,nk.ids[j]);placed[i]=1;level[i]=static_cast<int>(j);break;}
    }
    for(unsigned pass=0;pass<nk.count;++pass) {   // then one layer up per pass, inner first, while the neighbours allow it
        bool raised=false;
        for(auto it=inside.rbegin();it!=inside.rend();++it) {
            const size_t i=*it;
            if(!placed[i] || level[i]>=static_cast<int>(layer(i)))continue;
            const unsigned up=nk.ids[level[i]+1];
            if(fits(cells[i],up)) {set(i,up);++level[i];raised=true;}
        }
        if(!raised)break;
    }
    for(size_t i:inside) {   // speckles
        if(!placed[i])continue;
        const unsigned have=plan[i]?plan[i]:now[i];
        unsigned nb[6];const unsigned m=hex_neighbors(cells[i],nb);unsigned same=0,votes[3]={};
        for(unsigned j=0;j<m;++j) {
            const unsigned t=terrain_at(nb[j]);if(t==have)++same;
            for(unsigned q=0;q<nk.count;++q)if(t==nk.ids[q])++votes[q];
        }
        if(same || m<6)continue;
        unsigned best=0;for(unsigned q=1;q<nk.count;++q)if(votes[q]>votes[best])best=q;
        if(votes[best]>=3 && nk.ids[best]!=have && fits(cells[i],nk.ids[best]))set(i,nk.ids[best]);
    }
    // outer ring blend
    static const uint8_t soft[]={1,3,4,5,6,8};
    auto score=[&](unsigned h,unsigned t)->double {
        unsigned nb[6];const unsigned m=hex_neighbors(h,nb);double s=0;unsigned c=0;
        for(unsigned j=0;j<m;++j)if(hex_at(w,nb[j])) {s+=pair_freq(pairs,t,terrain_at(nb[j]));++c;}
        return c?s/c:0.0;
    };
    const unsigned outer=nk.ids[0];
    for(size_t i=0;i<n;++i) {
        if(depth[i]>=0 || !editable(i) || plan[i])continue;
        unsigned nb[6];const unsigned m=hex_neighbors(cells[i],nb);bool touches=false;
        for(unsigned j=0;j<m && !touches;++j) {const size_t x=index_of(nb[j]);touches=x<n && depth[x]>=0 && plan[x];}
        const unsigned roll=brush_random(rnd)%100;
        if(!touches || roll>=60)continue;
        std::vector<unsigned> cand{outer};
        for(uint8_t t:soft)if(t!=outer && pairs.count[outer&31][t]*8>=pairs.total[outer&31])cand.push_back(t);   // at least 1 in 8 neighbours
        const double base=score(cells[i],now[i]);
        unsigned best=0;double best_score=base*1.25+0.02;
        for(unsigned t:cand)if(t!=now[i] && paintable_terrain(t) && fits(cells[i],t)) {const double s=score(cells[i],t);if(s>best_score) {best_score=s;best=t;}}
        if(best)set(i,best);
    }
    for(size_t i=0;i<n;++i)if(plan[i])out.push_back(Op{OpKind::Terrain,cells[i],plan[i],0});
    return out;
}
// ---- v2 scenario share file (user 2026-12-02 「공유하기 편한형태」): one small UTF-8 text file per scenario in AI_TacticsMod\시나리오,
// no game data: name, intro, the original scenario it is built on (base), a check value of that original file, the edit ops.
// The list number (105..149) is not in the file: every PC gives its own (numbers.txt). Hand-editing name / intro in Notepad works.
constexpr const char *ScenarioHeader="san14-scenario 2",*ScenarioHeaderV1="san14-scenario 1";   // v5: 2 = officer numbers, 1 = slot indexes
constexpr unsigned FirstNumber=105,LastNumber=149;
constexpr unsigned NameChars=16,IntroChars=200;   // header +0x1A6 holds 17 UTF-16 units, +0x14 holds 201 (both with the closing 0)
// v6 (user 2026-12-03 「시나리오 설명·년도·사실/가상」): year 0 = the original's, fact -1 = the original's (1 사실, 0 가상). Only the scenario
// year changes; officers' years stay (user 「무장 등장연도는 안미는게 좋겠다」).
// local403 (user 2026-12-06 「시작화면에 저 초상화 뜨는것도 설정할 수 있나? 정보탭에서」): the three portraits of the scenario list are the
// header u16 face numbers at +0x1D7 / +0x1D9 / +0x1DB (officer +0xA6; 0xFFFF none; 관도대전 = 36 유비, 60 조조, 5 원소, measured on
// 0010_KO). faces[i] -1 = the original's.
constexpr unsigned HeaderFaces=3,HeaderFaceAt0=0x1D7,FaceNone=0xFFFF;
struct Scenario {std::wstring name,intro;int base=-1;uint64_t base_check=0;EditSet edits;unsigned year=0;int fact=-1;int faces[HeaderFaces]={-1,-1,-1};
    std::vector<std::pair<unsigned,unsigned>> rulers;};   // baseid-86: force number -> its ruler where the edits were made; there = the numbers must be fitted to this world
inline std::string escape_line(const std::wstring &w) {
    std::string out;
    for(char c:utf8(w)) {
        if(c=='\\')out+="\\\\";else if(c=='\n')out+="\\n";else if(c=='\r')continue;else out+=c;
    }
    return out;
}
inline std::wstring unescape_line(const std::string &s) {
    std::string out;
    for(size_t i=0;i<s.size();++i) {
        if(s[i]=='\\' && i+1<s.size()) {char n=s[++i];out+=n=='n'?'\n':n;}
        else out+=s[i];
    }
    return widen(out);
}
inline std::string serialize_scenario(const Scenario &s) {
    std::string out=ScenarioHeader;out+="\n";
    out+="name "+escape_line(s.name)+"\n";
    out+="intro "+escape_line(s.intro)+"\n";
    out+="base "+std::to_string(s.base)+"\n";
    char check[24];snprintf(check,sizeof(check),"%016llx",static_cast<unsigned long long>(s.base_check));
    out+=std::string("basecheck ")+check+"\n";
    if(s.year>=YearMin && s.year<=YearMax)out+="year "+std::to_string(s.year)+"\n";
    if(s.fact==0 || s.fact==1)out+="fact "+std::to_string(s.fact)+"\n";
    if(s.faces[0]>=0 || s.faces[1]>=0 || s.faces[2]>=0)out+="faces "+std::to_string(s.faces[0])+" "+std::to_string(s.faces[1])+" "+std::to_string(s.faces[2])+"\n";   // local403
    for(const auto &r:s.rulers)out+="ruler "+std::to_string(r.first)+" "+std::to_string(r.second)+"\n";
    for(const Op &o:s.edits.ops)out+=std::string(op_word(o.kind))+" "+std::to_string(o.a)+" "+std::to_string(o.b)+" "+std::to_string(o.c)+"\n";
    return out;
}
inline bool parse_scenario(const std::string &text,Scenario &out,unsigned *skipped=nullptr) {
    out=Scenario();unsigned bad=0;size_t pos=0;bool header=false;
    while(pos<text.size()) {
        size_t end=text.find('\n',pos);if(end==std::string::npos)end=text.size();
        std::string line=text.substr(pos,end-pos);pos=end+1;
        while(!line.empty() && (line.back()=='\r' || line.back()==' '))line.pop_back();
        if(line.size()>=3 && static_cast<unsigned char>(line[0])==0xEF && static_cast<unsigned char>(line[1])==0xBB && static_cast<unsigned char>(line[2])==0xBF)line.erase(0,3);
        if(line.empty() || line[0]=='#')continue;
        if(!header) {
            if(line==ScenarioHeaderV1)out.edits.legacy_slots=true;else if(line!=ScenarioHeader)return false;
            header=true;continue;
        }
        size_t sp=line.find(' ');std::string word=line.substr(0,sp),rest=sp==std::string::npos?"":line.substr(sp+1);
        if(word=="name") {out.name=unescape_line(rest);continue;}
        if(word=="intro") {out.intro=unescape_line(rest);continue;}
        if(word=="base") {out.base=atoi(rest.c_str());continue;}
        if(word=="basecheck") {out.base_check=strtoull(rest.c_str(),nullptr,16);continue;}
        if(word=="year") {const int y=atoi(rest.c_str());out.year=y>=static_cast<int>(YearMin) && y<=static_cast<int>(YearMax)?static_cast<unsigned>(y):0u;continue;}
        if(word=="fact") {const int f=atoi(rest.c_str());out.fact=f==0 || f==1?f:-1;continue;}
        if(word=="faces") {int v[HeaderFaces]={-1,-1,-1};const char *q=rest.c_str();char *e=nullptr;unsigned got=0;
            for(unsigned i=0;i<HeaderFaces;++i) {const long x=strtol(q,&e,10);if(e==q)break;v[i]=static_cast<int>(x);q=e;++got;}
            if(got==HeaderFaces)for(unsigned i=0;i<HeaderFaces;++i)out.faces[i]=v[i]>=0 && v[i]<=static_cast<int>(FaceNone)?v[i]:-1;continue;}   // local403
        if(word=="ruler") {char *e=nullptr;const unsigned long f=strtoul(rest.c_str(),&e,10),p=strtoul(e,nullptr,10);if(f && f<=MaxForce && person_number_ok(p))out.rulers.push_back({static_cast<unsigned>(f),static_cast<unsigned>(p)});continue;}
        Op o{};
        if(!parse_op_line(word,rest,o) || !out.edits.put(o))++bad;
    }
    out.edits.base=out.base;out.edits.name=out.name;
    if(skipped)*skipped=bad;
    return header && out.base>0 && out.base<static_cast<int>(FirstNumber);
}
// ---- baseid-86 프리셋 (user 2026-12-19 「프리셋 기능이 각각 있으면 좋을거같아. (편집한 사항만 다른시나에도 적용하는)」): the edits of some kinds, taken to
// another scenario. Officers, cities, areas, traits and tactics have the same numbers in every scenario; a force has not, so it is named by its
// ruler, and an officer who was moved goes to whoever holds that city there.
enum PresetKind:unsigned {PresetPeople=0,PresetBases,PresetGround,PresetPlaces,PresetData,PresetKinds};
// baseid-94 (user 2026-12-19 「프리셋 적용했더니 도겸군 지역이 원소군에 있고 뭐지..?」): whose land an area is (AreaBase) goes with the cities that were
// made or taken away; on its own it gave the land of a city that stayed a city to the next one.
inline bool builds_places(const std::vector<Op> &ops) {
    for(const Op &o:ops)if(o.kind==OpKind::AreaCreate || o.kind==OpKind::BaseCreate || o.kind==OpKind::BaseVoid || o.kind==OpKind::BaseFound || o.kind==OpKind::BaseStand || o.kind==OpKind::AreaVoid || o.kind==OpKind::AreaKind)return true;
    return false;
}
inline unsigned preset_kind(OpKind k,bool built=false) {   // built = builds_places of the whole list
    switch(k) {
    case OpKind::AreaBase:return built?PresetPlaces:PresetBases;
    case OpKind::PersonMove:case OpKind::PersonFree:case OpKind::PersonKill:case OpKind::PersonCapture:case OpKind::PersonRevive:case OpKind::PersonFieldSet:
    case OpKind::PersonRelation:case OpKind::PersonHomeSet:return PresetPeople;
    case OpKind::Terrain:return PresetGround;
    case OpKind::HexArea:case OpKind::AreaCreate:case OpKind::BaseCreate:case OpKind::BaseState:case OpKind::AreaMove:case OpKind::PlaceName:case OpKind::GateTurn:case OpKind::GateAngle:
    case OpKind::AreaKind:case OpKind::AreaLink:case OpKind::BaseVoid:case OpKind::BaseFound:case OpKind::BaseStand:case OpKind::AreaVoid:return PresetPlaces;
    case OpKind::TraitDef:case OpKind::TraitName:case OpKind::TacticDef:case OpKind::FormationDef:case OpKind::GeoDef:case OpKind::PerkDef:case OpKind::CapDef:case OpKind::PostTrait:
    case OpKind::PostSet:case OpKind::TreasureTrait:case OpKind::TreasureSet:case OpKind::TreasureName:case OpKind::TreasureOwner:case OpKind::PaletteDef:return PresetData;
    default:return PresetBases;
    }
}
inline std::vector<Op> preset_ops(const std::vector<Op> &ops,unsigned kinds) {const bool built=builds_places(ops);std::vector<Op> out;for(const Op &o:ops)if(kinds>>preset_kind(o.kind,built)&1u)out.push_back(o);return out;}
inline std::vector<std::pair<unsigned,unsigned>> force_rulers(const World &w) {
    std::vector<std::pair<unsigned,unsigned>> out;
    for(unsigned f=1;f<=MaxForce;++f)if(force_alive(w,f))if(const unsigned p=field<uint16_t>(force_at(w,f),off::ForceRuler))out.push_back({f,p});
    return out;
}
// The ops as this world needs them, in their order; what has no place here goes to `drops` with the reason. `whole` = the whole preset when `ops`
// is a part of it: a city, gate or area made by an op that is not taken is not here, whatever stands under that number now.
enum DropWhy:unsigned {DropForce=1,DropBase,DropCorps,DropPlace,DropRefused,DropLastCity,DropMap};   // DropLastCity: the op is the 해산 the fit put in
struct Drop {Op op;unsigned why;};
inline bool makes_base(const std::vector<Op> &ops,unsigned b) {
    for(const Op &o:ops)if(o.kind==OpKind::BaseCreate?(o.a&0xFFu)==b:o.a==b && (o.kind==OpKind::BaseFound || o.kind==OpKind::BaseStand))return true;   // BaseCreate: number, kind, wall in one
    return false;
}
inline bool makes_area(const std::vector<Op> &ops,unsigned a) {for(const Op &o:ops)if(o.a==a && o.kind==OpKind::AreaCreate)return true;return false;}
// baseid-99: a 전기제패 scenario has a part of the map only; what the places of the edits stand on is not there.
inline bool other_map(const World &w,const std::vector<Op> &ops) {
    const auto base=[&](unsigned b) {return b && !makes_base(ops,b) && !base_at(w,b);};const auto land=[&](unsigned a) {return a && !makes_area(ops,a) && !area_at(w,a);};
    for(const Op &o:ops)switch(o.kind) {
    case OpKind::BaseVoid:if(base(o.a) || base(o.b))return true;break;
    case OpKind::BaseFound:if(base(o.b) || land(place_area(o)))return true;break;
    case OpKind::AreaCreate:if(land(o.c))return true;break;
    case OpKind::AreaKind:case OpKind::AreaVoid:case OpKind::AreaMove:if(land(o.a))return true;break;
    default:break;
    }
    return false;
}
inline std::vector<Op> fit_ops(const World &w,const std::vector<Op> &ops,const std::vector<std::pair<unsigned,unsigned>> &rulers,std::vector<Drop> &drops,const std::vector<Op> *whole=nullptr) {
    if(other_map(w,ops)) {
        std::vector<Op> rest;std::vector<Drop> gone;
        for(const Op &o:ops) {const unsigned k=preset_kind(o.kind,true);if(k==PresetPlaces || k==PresetGround)gone.push_back(Drop{o,DropMap});else rest.push_back(o);}
        std::vector<Op> out=fit_ops(w,rest,rulers,drops,whole?whole:&ops);drops.insert(drops.end(),gone.begin(),gone.end());return out;
    }
    const std::vector<std::pair<unsigned,unsigned>> here=force_rulers(w);
    const auto to=[&](unsigned f)->unsigned {for(const auto &r:rulers)if(r.first==f) {for(const auto &h:here)if(h.second==r.second)return h.first;return 0;}return 0;};
    const auto stands=[&](unsigned b) {return b && b<=LastCity && (makes_base(ops,b) || (!(whole && makes_base(*whole,b)) && base_at(w,b)!=nullptr));};
    const auto land=[&](unsigned a) {return a && a<=MaxArea && (makes_area(ops,a) || (!(whole && makes_area(*whole,a)) && area_at(w,a)!=nullptr));};
    std::vector<unsigned> owner(LastCity+1,0u);for(unsigned b=1;b<=LastCity;b=next_base(b))owner[b]=base_force(w,b);
    // baseid-99: a city the edits take off the map and set up again has moved. Where it and the city that takes over are of two forces here (반동탁 → 군웅할거:
    // 소패), it moves with all it has; a force whose only city goes for good ends.
    const auto all_of=[&](unsigned f,unsigned now) {for(unsigned &x:owner)if(x==f)x=now;};
    const auto alone=[&](unsigned b) {unsigned n=0;for(unsigned c=1;c<=LastCity;c=next_city(c))n+=owner[c]==owner[b];return n<2;};
    const auto again=[&](size_t i,unsigned b) {for(size_t k=i+1;k<ops.size() && ops[k].kind!=OpKind::NewForce;++k)if(ops[k].kind==OpKind::BaseFound && ops[k].a==b)return true;return false;};
    std::vector<uint8_t> stays(LastCity+1,0);
    std::vector<Op> out;drops.clear();
    for(size_t at_op=0;at_op<ops.size();++at_op) {
        Op o=ops[at_op];const Op was_op=o;unsigned why=0;
        const auto force=[&](uint32_t &f) {f=to(f);if(!f)why=DropForce;};
        const auto base=[&](unsigned b) {if(!stands(b))why=DropBase;return !why;};
        switch(o.kind) {
        case OpKind::PersonMove: {   // to a city that is not here: he stays where he is (baseid-94; he was sent to his force's first city before)
            if(o.c && !base(o.c))break;
            const unsigned at=land_base(o.c)?o.c:o.c?gate_home_city(w,ops,o.c):0u,f=at<=LastCity && at?owner[at]:to(o.b);
            if(f)o.b=f;
            else if(at) {out.push_back(Op{OpKind::PersonFree,o.a,0,0});o=Op{OpKind::PersonRevive,o.a,at,0};}
            else why=DropForce;
            break;
        }
        case OpKind::PersonCapture:if(base(o.c) && o.b)force(o.b);break;
        case OpKind::PersonRevive:case OpKind::PersonHomeSet:base(o.b);break;
        case OpKind::GovernorSet:case OpKind::BaseFieldSet:case OpKind::CityProvince:base(o.a);break;
        case OpKind::AreaFieldSet:if(!land(o.a))why=DropBase;break;
        case OpKind::AreaBase:if(!land(o.a))why=DropBase;else base(o.b);break;
        case OpKind::BaseOwner:
            if(!base(o.a))break;
            if(o.b)force(o.b);
            if(!why) {const unsigned was=owner[o.a];owner[o.a]=o.b;if(city_number(o.a))for(unsigned g:city_gates(w,o.a))if(g<=LastCity && owner[g]==was)owner[g]=o.b;}
            break;
        case OpKind::RulerMove:if(base(o.b))force(o.a);break;
        case OpKind::ForceSet:force(o.a);break;
        case OpKind::ForceDisband:case OpKind::ForceExtinct:force(o.a);if(!why)all_of(o.a,0);break;
        case OpKind::ForceAbsorb:force(o.a);if(!why)force(o.b);if(!why)all_of(o.a,o.b);break;
        case OpKind::ForceDiplo: {uint32_t other=o.b&0xFFu;force(other);if(!why)force(o.a);o.b=(o.b&~0xFFu)|other;break;}
        case OpKind::CorpsMerge:case OpKind::CorpsNew:case OpKind::CorpsLeader:case OpKind::CorpsBase:why=DropCorps;break;
        case OpKind::NewForce:base(o.b);break;
        case OpKind::BaseVoid: {
            o.c&=~BaseStays;if(!op_valid(o))break;
            const unsigned f=owner[o.a];
            if(f && city_number(o.a)) {
                if((owner[o.b]!=f || alone(o.a)) && again(at_op,o.a)) {o.c|=BaseStays;stays[o.a]=1;break;}
                if(alone(o.a)) {const Op end{OpKind::ForceDisband,f,0,0};out.push_back(end);drops.push_back(Drop{end,DropLastCity});all_of(f,0);}
            }
            owner[o.a]=0;break;
        }
        case OpKind::BaseFound:
            o.c&=~BaseStays;if(!op_valid(o))break;
            if(stays[o.a]) {o.c|=BaseStays;stays[o.a]=0;}else owner[o.a]=owner[o.b];   // a new city is its heir's
            break;
        default:break;
        }
        if(!why && !op_valid(o))why=DropRefused;
        if(why)drops.push_back(Drop{was_op,why});else out.push_back(o);
    }
    return out;
}
// FNV-1a 64 of the original scenario file: a share file made on another game version is still listed, the DLL only logs it.
inline uint64_t file_check(const std::string &bytes) {
    uint64_t h=1469598103934665603ull;
    for(char c:bytes)h=(h^static_cast<unsigned char>(c))*1099511628211ull;
    return h;
}
// Scenario file (San14Library data_formats_game.md 2.1, measured on 0010_KO): u32 version 0x66, +0x04 "SN14SCEXVER0001", +0x14 intro
// (UTF-16LE), +0x1A6 name, +0x1CA category (1 normal), +0x1CE list number (the list 32F6A0 drops an entry whose number is not its
// index). The body after the 754-byte header stays byte-for-byte the original one: the event condition SCompareScenarioID (3BDA40)
// compares G+0x48, which the body (339CF0) carries, so the original scenario's events keep working.
// v6: +0x1C8 year (u16) and +0x1D3 사실/가상 (1 / 0) are header bytes too. The body is LWC-compressed, so its own name and dates are
// written on the runtime CWorldData at a new game instead (patch_world_data).
constexpr unsigned HeaderVersionAt=0,HeaderTagAt=4,HeaderIntroAt=0x14,HeaderNameAt=0x1A6,HeaderYearAt=0x1C8,HeaderCategoryAt=0x1CA,
    HeaderNumberAt=0x1CE,HeaderSize=0x1D3,HeaderFactAt=0x1D3;
inline bool scenario_header_ok(const std::string &b) {
    return b.size()>HeaderSize && static_cast<unsigned char>(b[HeaderVersionAt])==0x66 && !memcmp(b.data()+HeaderTagAt,"SN14SCEXVER0001",15);
}
inline std::wstring header_text(const std::string &b,unsigned at,unsigned chars) {
    std::wstring out;
    if(!scenario_header_ok(b))return out;
    for(unsigned i=0;i<chars;++i) {
        wchar_t c=static_cast<wchar_t>(static_cast<unsigned char>(b[at+2*i])|(static_cast<unsigned char>(b[at+2*i+1])<<8));
        if(!c)break;out+=c;
    }
    return out;
}
inline std::wstring header_name(const std::string &b) {return header_text(b,HeaderNameAt,NameChars);}
inline std::wstring header_intro(const std::string &b) {return header_text(b,HeaderIntroAt,IntroChars);}
inline unsigned header_number(const std::string &b) {return scenario_header_ok(b)?static_cast<unsigned char>(b[HeaderNumberAt]):0;}
inline void put_header_text(std::string &b,unsigned at,unsigned chars,const std::wstring &text) {
    for(unsigned i=0;i<=chars;++i) {
        wchar_t c=i<chars && i<text.size()?text[i]:0;
        if(c==L'\r')c=L' ';
        b[at+2*i]=static_cast<char>(c&0xFF);b[at+2*i+1]=static_cast<char>((c>>8)&0xFF);
    }
}
inline unsigned header_year(const std::string &b) {return scenario_header_ok(b)?static_cast<unsigned char>(b[HeaderYearAt])|(static_cast<unsigned char>(b[HeaderYearAt+1])<<8):0;}
inline int header_fact(const std::string &b) {return scenario_header_ok(b)?static_cast<unsigned char>(b[HeaderFactAt]):-1;}
inline unsigned header_face(const std::string &b,unsigned i) {
    if(!scenario_header_ok(b) || i>=HeaderFaces || b.size()<HeaderFaceAt0+2*HeaderFaces)return FaceNone;
    const unsigned at=HeaderFaceAt0+2*i;return static_cast<unsigned char>(b[at])|(static_cast<unsigned char>(b[at+1])<<8);
}
inline bool patch_scenario_header(std::string &b,unsigned number,const std::wstring &name,const std::wstring &intro,unsigned year=0,int fact=-1,const int *faces=nullptr) {
    if(!scenario_header_ok(b) || number<FirstNumber || number>LastNumber)return false;
    put_header_text(b,HeaderNameAt,NameChars,name);
    put_header_text(b,HeaderIntroAt,IntroChars,intro);
    b[HeaderCategoryAt]=1;
    b[HeaderNumberAt]=static_cast<char>(number);
    if(year>=YearMin && year<=YearMax) {b[HeaderYearAt]=static_cast<char>(year&0xFF);b[HeaderYearAt+1]=static_cast<char>(year>>8);}
    if(fact==0 || fact==1)b[HeaderFactAt]=static_cast<char>(fact);
    if(faces && b.size()>=HeaderFaceAt0+2*HeaderFaces)
        for(unsigned i=0;i<HeaderFaces;++i)if(faces[i]>=0) {const unsigned at=HeaderFaceAt0+2*i;b[at]=static_cast<char>(faces[i]&0xFF);b[at+1]=static_cast<char>((faces[i]>>8)&0xFF);}
    return true;
}
// Runtime CWorldData (world +0x871E8) right after the original read the body at a new game (339CF0; before the rebuild): its name (the
// 무장 설정 heading, up to 8 characters) and the start / current date years. The years change only when both still hold the original
// header year (any other value: the layout is not the one measured; nothing is written). Returns bit 0 name, bit 1 years.
inline unsigned patch_world_data(uint8_t *wd,const std::wstring &name,unsigned year,unsigned original_year) {
    if(!wd)return 0;
    unsigned done=0;
    if(!name.empty()) {
        for(unsigned i=0;i<=off::WorldNameChars;++i)field<uint16_t>(wd,off::WorldName+i*2)=static_cast<uint16_t>(i<off::WorldNameChars && i<name.size()?name[i]:0);
        done|=1;
    }
    if(year>=YearMin && year<=YearMax && original_year && year!=original_year &&
       field<uint16_t>(wd,off::WorldStartYear)==original_year && field<uint16_t>(wd,off::WorldNowYear)==original_year) {
        field<uint16_t>(wd,off::WorldStartYear)=static_cast<uint16_t>(year);field<uint16_t>(wd,off::WorldNowYear)=static_cast<uint16_t>(year);
        done|=2;
    }
    return done;
}
// List numbers: a scenario keeps the number it had (numbers.txt "<number> <file name>"), a new one takes the smallest free number.
// Returns the numbers in the order of `files`; 0 = no free number left.
inline std::vector<unsigned> assign_numbers(const std::vector<std::wstring> &files,const std::vector<std::pair<unsigned,std::wstring>> &previous) {
    std::vector<unsigned> out(files.size(),0);bool used[LastNumber+1]={};
    for(size_t i=0;i<files.size();++i)
        for(const auto &p:previous)if(p.second==files[i] && p.first>=FirstNumber && p.first<=LastNumber && !used[p.first]) {out[i]=p.first;used[p.first]=true;break;}
    for(size_t i=0;i<files.size();++i) {
        if(out[i])continue;
        for(unsigned n=FirstNumber;n<=LastNumber;++n)if(!used[n]) {out[i]=n;used[n]=true;break;}
    }
    return out;
}
// local385 (user 2026-12-04 「저장할때 시나리오 제목이랑 파일이름 싱크」): a saved entry's file follows its name. `file` already fits
// when it is <stem><ext> or <stem> (k)<ext> (the form a new file takes when another file has the name); ASCII letters compare without
// case, as Windows file names do.
inline bool file_fits_name(const std::wstring &file,const std::wstring &stem,const std::wstring &ext) {
    auto low=[](wchar_t c){return (c>=L'A' && c<=L'Z')?static_cast<wchar_t>(c+32):c;};
    auto same=[&](size_t at,const std::wstring &b){for(size_t i=0;i<b.size();++i)if(low(file[at+i])!=low(b[i]))return false;return true;};
    if(stem.empty() || file.size()<stem.size()+ext.size() || !same(0,stem) || !same(file.size()-ext.size(),ext))return false;
    const std::wstring mid=file.substr(stem.size(),file.size()-stem.size()-ext.size());
    if(mid.empty())return true;
    if(mid.size()<4 || mid.compare(0,2,L" (")!=0 || mid.back()!=L')')return false;
    for(size_t i=2;i+1<mid.size();++i)if(mid[i]<L'0' || mid[i]>L'9')return false;
    return true;
}
// The list number moves with a renamed file (its numbers.txt row); false = the old name had no row.
inline bool rename_number(std::vector<std::pair<unsigned,std::wstring>> &rows,const std::wstring &from,const std::wstring &to) {
    bool found=false;
    for(auto &r:rows)if(r.second==from) {r.second=to;found=true;}
    return found;
}
inline std::string serialize_numbers(const std::vector<std::pair<unsigned,std::wstring>> &rows) {
    std::string out="san14-scenario-numbers 1\n";
    for(const auto &r:rows)out+=std::to_string(r.first)+" "+utf8(r.second)+"\n";
    return out;
}
inline std::vector<std::pair<unsigned,std::wstring>> parse_numbers(const std::string &text) {
    std::vector<std::pair<unsigned,std::wstring>> out;size_t pos=0;bool header=false;
    while(pos<text.size()) {
        size_t end=text.find('\n',pos);if(end==std::string::npos)end=text.size();
        std::string line=text.substr(pos,end-pos);pos=end+1;
        while(!line.empty() && (line.back()=='\r' || line.back()==' '))line.pop_back();
        if(line.empty())continue;
        if(!header) {if(line!="san14-scenario-numbers 1")return {};header=true;continue;}
        size_t sp=line.find(' ');if(sp==std::string::npos)continue;
        unsigned n=static_cast<unsigned>(atoi(line.substr(0,sp).c_str()));
        if(n>=FirstNumber && n<=LastNumber)out.push_back({n,widen(line.substr(sp+1))});
    }
    return out;
}
// ---- v8 verification (dev builds only; user 2026-12-03 「코드로 정확히 검증할 수 있나?」, 「진행중 무결성 검사는 배포판에선 빼고 우리
// 개발판에서만 켜고 꺼서」). A probe is one game value an edit decides. When the editor saves, it writes the probes of its edit set with
// the values the edit screen shows (기대값 표); the started game reads the same probes again and counts the differences. Values the DLL
// reads through original getters (진형, 지역이점, 교역 특전) come from the reader the caller passes.
enum ProbeKind : uint8_t {PrTerrain=1,PrHexArea,PrAreaBase,PrBaseField,PrAreaField,PrPersonField,PrPersonStatus,PrPersonForce,PrPersonLocation,
    PrPersonHome,PrRelation,PrBaseOwner,PrForceRuler,PrRulerLocation,PrTreasureField,PrTreasureOwner,PrTreasureState,PrTreasureLocation,
    PrTreasureName,PrTraitField,PrTraitName,PrTacticField,PrFormation,PrGeo,PrPerk,PrForceField,PrDiplo,PrPalette,PrCap,
    PrPost,PrPostTrait,PrTreasureTrait,PrCityState};   // local403: 관직 수치 (field = PostField, read by the original getters) / 관직 개성 (the DLL table); ui1210-36 명품 개성
constexpr unsigned PrKindLast=PrCityState;
struct Probe {uint8_t kind,field;uint32_t target;};
inline bool operator<(const Probe &x,const Probe &y) {return x.kind!=y.kind?x.kind<y.kind:x.target!=y.target?x.target<y.target:x.field<y.field;}
inline bool operator==(const Probe &x,const Probe &y) {return x.kind==y.kind && x.field==y.field && x.target==y.target;}
struct Expect {Probe p;uint32_t v;};
constexpr uint32_t ProbeMissing=0xFFFFFFFFu;
inline bool structural_op(OpKind k) {
    switch(k) {
    case OpKind::PersonCapture:case OpKind::PersonMove:case OpKind::PersonFree:case OpKind::PersonKill:case OpKind::ForceDisband:case OpKind::ForceAbsorb:case OpKind::CorpsMerge:
    case OpKind::BaseOwner:case OpKind::NewForce:case OpKind::PersonRevive:case OpKind::RulerMove:case OpKind::ForceExtinct:
    case OpKind::CorpsNew:case OpKind::CorpsLeader:case OpKind::CorpsBase:case OpKind::GovernorSet:case OpKind::BaseVoid:case OpKind::BaseFound:return true;
    default:return false;
    }
}
inline std::vector<Probe> probes_of(const EditSet &s) {
    std::vector<Probe> out;bool structure=false;
    auto person=[&](uint32_t n) {out.push_back({PrPersonStatus,0,n});out.push_back({PrPersonForce,0,n});out.push_back({PrPersonLocation,0,n});};
    for(const Op &o:s.ops) {
        const uint8_t b=static_cast<uint8_t>(o.b);
        switch(o.kind) {
        case OpKind::Terrain:out.push_back({PrTerrain,0,o.a});break;
        case OpKind::HexArea:out.push_back({PrHexArea,0,o.a});break;
        case OpKind::AreaBase:out.push_back({PrAreaBase,0,o.a});break;
        case OpKind::BaseFieldSet:out.push_back({PrBaseField,b,o.a});break;
        case OpKind::AreaFieldSet:out.push_back({PrAreaField,b,o.a});break;
        case OpKind::PersonFieldSet:out.push_back({PrPersonField,b,o.a});break;
        case OpKind::PersonRelation:out.push_back({PrRelation,b,o.a});break;
        case OpKind::PersonHomeSet:out.push_back({PrPersonHome,0,o.a});person(o.a);break;
        case OpKind::PersonCapture:case OpKind::PersonMove:case OpKind::PersonFree:case OpKind::PersonKill:case OpKind::PersonRevive:case OpKind::NewForce:person(o.a);break;
        case OpKind::CorpsNew:person(o.b);break;
        case OpKind::CorpsLeader:person(o.c);break;
        case OpKind::GovernorSet:person(o.b);break;
        case OpKind::TreasureSet:if(o.b<TreasureFieldTemplate)out.push_back({PrTreasureField,b,o.a});break;
        case OpKind::TreasureOwner:out.push_back({PrTreasureOwner,0,o.a});out.push_back({PrTreasureState,0,o.a});out.push_back({PrTreasureLocation,0,o.a});break;
        case OpKind::TreasureName:out.push_back({PrTreasureName,b,o.a});break;
        case OpKind::TraitDef:out.push_back({PrTraitField,b,o.a});break;
        case OpKind::TraitName:out.push_back({PrTraitName,b,o.a});break;
        case OpKind::TacticDef:out.push_back({PrTacticField,b,o.a});break;
        case OpKind::FormationDef:out.push_back({PrFormation,b,o.a});break;
        case OpKind::GeoDef:out.push_back({PrGeo,b,o.a});break;
        case OpKind::PerkDef:out.push_back({PrPerk,0,o.a});break;
        case OpKind::ForceSet:out.push_back({PrForceField,b,o.a});break;
        case OpKind::ForceDiplo:out.push_back({PrDiplo,static_cast<uint8_t>(o.b>>8),o.a|((o.b&0xFFu)<<8)});break;
        case OpKind::PaletteDef:out.push_back({PrPalette,0,o.a});break;
        case OpKind::CapDef:out.push_back({PrCap,b,o.a});break;
        case OpKind::PostSet:out.push_back({PrPost,b,o.a});break;   // local403
        case OpKind::PostTrait:out.push_back({PrPostTrait,0,o.a});break;
        case OpKind::TreasureTrait:out.push_back({PrTreasureTrait,0,o.a});break;
        case OpKind::CityProvince:out.push_back({PrCityState,0,o.a});break;
        default:break;
        }
        if(structural_op(o.kind))structure=true;
    }
    if(structure) {   // the owner of every base and the ruler of every force (the scenario start fixes them; a structural edit may move any)
        for(uint32_t base=1;base<=MaxBase;++base)out.push_back({PrBaseOwner,0,base});
        for(uint32_t f=1;f<=MaxForce;++f) {out.push_back({PrForceRuler,0,f});out.push_back({PrRulerLocation,0,f});}
    }
    std::sort(out.begin(),out.end());out.erase(std::unique(out.begin(),out.end()),out.end());
    return out;
}
using ProbeReader=uint32_t (*)(const World &,const Probe &);
inline uint32_t probe_value(const World &w,const Probe &p,ProbeReader dll) {
    switch(p.kind) {
    case PrTerrain: {uint8_t *h=hex_at(w,p.target);return h?field<uint8_t>(h,off::HexTerrain):ProbeMissing;}
    case PrHexArea: {uint8_t *h=hex_at(w,p.target);return h?field<uint16_t>(h,off::HexArea):ProbeMissing;}
    case PrAreaBase: {uint8_t *a=area_at(w,p.target);return a?field<uint8_t>(a,off::AreaHomeBase):ProbeMissing;}
    case PrBaseField:return base_at(w,p.target)?read_base_field(w,p.target,p.field):ProbeMissing;
    case PrAreaField:return p.target && area_at(w,p.target)?read_area_field(w,p.target,p.field):ProbeMissing;
    case PrPersonField: {uint8_t *q=person_num(w,p.target);const PersonField *f=person_field(p.field);return q && f?read_person_field(q,*f):ProbeMissing;}
    case PrPersonStatus: {uint8_t *q=person_num(w,p.target);return q?field<uint8_t>(q,off::PersonStatus):ProbeMissing;}
    case PrPersonForce: {uint8_t *q=person_num(w,p.target);return q?person_force_of(w,q):ProbeMissing;}
    case PrPersonLocation: {uint8_t *q=person_num(w,p.target);return q?field<uint16_t>(q,off::PersonLocation):ProbeMissing;}
    case PrPersonHome: {uint8_t *q=person_num(w,p.target);return q?field<uint16_t>(q,off::PersonHome):ProbeMissing;}
    case PrRelation: {uint8_t *q=person_num(w,p.target);return q && p.field<RelSlots?field<uint16_t>(q,relation_offset(p.field)):ProbeMissing;}
    case PrBaseOwner:return base_at(w,p.target)?base_force(w,p.target):ProbeMissing;
    case PrForceRuler: {uint8_t *f=force_at(w,p.target);return f?field<uint16_t>(f,off::ForceRuler):ProbeMissing;}
    case PrRulerLocation: {uint8_t *r=force_ruler(w,p.target);return r?field<uint16_t>(r,off::PersonLocation):0u;}
    case PrTreasureField: {uint8_t *t=treasure_at(w,p.target);return t?read_treasure_field(t,p.field):ProbeMissing;}
    case PrTreasureOwner: {uint8_t *t=treasure_at(w,p.target);return t?field<uint16_t>(t,off::TreasureOwner):ProbeMissing;}
    case PrTreasureState: {uint8_t *t=treasure_at(w,p.target);return t?field<uint8_t>(t,off::TreasureState):ProbeMissing;}
    case PrTreasureLocation: {uint8_t *t=treasure_at(w,p.target);return t?field<uint16_t>(t,off::TreasureLocation):ProbeMissing;}
    case PrTreasureName: {uint8_t *t=treasure_at(w,p.target);return t && p.field<3?field<uint32_t>(t,off::TreasureName+p.field*4u):ProbeMissing;}
    case PrTraitField: {uint8_t *t=trait_at(w,p.target);return t && p.field<TraitFields?static_cast<uint32_t>(read_trait_field(t,p.field)):ProbeMissing;}
    case PrTraitName: {uint8_t *t=trait_at(w,p.target);return t && p.field<3?field<uint32_t>(t,off::TraitName+p.field*4u):ProbeMissing;}
    case PrTacticField: {uint8_t *t=tactic_at(w,p.target);return t && p.field<TacticFields?read_tactic_field(t,p.field):ProbeMissing;}
    case PrForceField:return force_at(w,p.target)?read_force_field(w,p.target,p.field):ProbeMissing;
    case PrCityState: {uint8_t *c=city_number(p.target)?base_at(w,p.target):nullptr;return c?field<uint8_t>(c,CityState):ProbeMissing;}
    case PrDiplo:return force_at(w,p.target&0xFFu)?read_diplo(w,p.target&0xFFu,p.target>>8,p.field):ProbeMissing;
    case PrFormation:case PrGeo:case PrPerk:case PrPalette:case PrCap:case PrPost:case PrPostTrait:case PrTreasureTrait:return dll?dll(w,p):ProbeMissing;   // local404: + 관직
    }
    return ProbeMissing;
}
// Values an op fixes by itself (map cells, common data): an edited save is compared with these, the rest of it has moved on with play.
inline bool op_fixed_value(const Op &o,Probe &p,uint32_t &v) {
    const uint8_t b=static_cast<uint8_t>(o.b);
    switch(o.kind) {
    case OpKind::Terrain:p={PrTerrain,0,o.a};v=o.b;return true;
    case OpKind::HexArea:p={PrHexArea,0,o.a};v=o.b;return true;
    case OpKind::AreaBase:p={PrAreaBase,0,o.a};v=o.b;return true;
    case OpKind::TacticDef:p={PrTacticField,b,o.a};v=o.c;return true;
    case OpKind::FormationDef:p={PrFormation,b,o.a};v=o.c;return true;
    case OpKind::GeoDef:if(o.b==GeoFieldLook)return false;p={PrGeo,b,o.a};v=o.c;return true;
    case OpKind::PerkDef:p={PrPerk,0,o.a};v=o.c;return true;
    case OpKind::TraitDef:if(o.b!=TraitFieldSelf)return false;p={PrTraitField,b,o.a};v=o.c;return true;
    case OpKind::PaletteDef:p={PrPalette,0,o.a};v=o.c;return true;
    case OpKind::CityProvince:p={PrCityState,0,o.a};v=o.c;return true;
    case OpKind::CapDef:p={PrCap,b,o.a};v=o.c;return true;
    case OpKind::PostSet:p={PrPost,b,o.a};v=o.c;return true;   // local403: common data, put back at every load
    case OpKind::PostTrait:p={PrPostTrait,0,o.a};v=o.c;return true;
    case OpKind::TreasureTrait:p={PrTreasureTrait,0,o.a};v=o.c;return true;
    case OpKind::AreaFieldSet:if(!area_field_info(o.b).common)return false;p={PrAreaField,b,o.a};v=o.c;return true;
    case OpKind::BaseFieldSet:if(o.b!=BaseFieldGateCap)return false;p={PrBaseField,b,o.a};v=o.c;return true;   // v9: put back at every load
    default:return false;
    }
}
inline void fixed_expect(const EditSet &s,std::vector<Expect> &out) {   // the last op of each probe wins
    std::vector<std::pair<Expect,size_t>> all;
    for(size_t i=0;i<s.ops.size();++i) {Probe p;uint32_t v;if(op_fixed_value(s.ops[i],p,v))all.push_back({Expect{p,v},i});}
    std::stable_sort(all.begin(),all.end(),[](const std::pair<Expect,size_t> &x,const std::pair<Expect,size_t> &y) {return x.first.p<y.first.p;});
    out.clear();
    for(size_t i=0;i<all.size();++i)if(i+1==all.size() || !(all[i+1].first.p==all[i].first.p))out.push_back(all[i].first);
}
constexpr const char *ExpectHeader="san14-scenario-verify 1";
inline std::string serialize_expect(const std::vector<Expect> &e) {
    std::string out=ExpectHeader;out+="\n";
    for(const Expect &x:e)out+=std::to_string(x.p.kind)+" "+std::to_string(x.p.field)+" "+std::to_string(x.p.target)+" "+std::to_string(x.v)+"\n";
    return out;
}
inline bool parse_expect(const std::string &text,std::vector<Expect> &out) {
    out.clear();size_t pos=0;bool header=false;
    while(pos<text.size()) {
        size_t end=text.find('\n',pos);if(end==std::string::npos)end=text.size();
        std::string line=text.substr(pos,end-pos);pos=end+1;
        while(!line.empty() && (line.back()=='\r' || line.back()==' '))line.pop_back();
        if(line.empty())continue;
        if(!header) {if(line!=ExpectHeader)return false;header=true;continue;}
        unsigned long n[4]={};const char *c=line.c_str();int got=0;
        for(;got<4;++got) {char *stop=nullptr;n[got]=strtoul(c,&stop,10);if(stop==c)break;c=stop;}
        if(got!=4 || n[0]<1 || n[0]>PrKindLast || n[1]>255)continue;
        out.push_back({Probe{static_cast<uint8_t>(n[0]),static_cast<uint8_t>(n[1]),static_cast<uint32_t>(n[2])},static_cast<uint32_t>(n[3])});
    }
    return header;
}
// Integrity rules (진행 중 무결성 검사): relations the original game assumes. Each rule counts what it checked and what broke it, with the
// first broken id and one detail value. Rule numbers are stable (log field): 0 칸 → 지역, 1 지역 → 소속 거점, 2 활동 무장의 소재 = 자기 세력
// 거점, 3 살아 있는 세력의 군주, 4 거점 주인 세력이 살아 있음, 5 태수의 소재·세력, 6 명품 주인·숨긴 지역, 7 값 범위 (인구·치안·규모),
// 8 거점 주인 = 거점 건물 주인 (local378), 9 게임 생존 판정 = 편집기 생존 판정, 죽은 세력의 건물 없음 (local378).
// local403 (user 2026-12-06 「내가 일일히 체크하기 어려운 정합성도 로그로 체크해줘야해」): 10 무장 진형 = 1..14번 비트, 땅 진형 5개 이하
// (출진 화면 칸 5개); 11 관직 개성이 원작 보유 판정(2346A0)에 보임 (DLL이 채움); 12 명품 능력값 1..10 (local404: 원작 상한 그대로).
constexpr unsigned IntegrityRules=13,IntegrityModelRules=11;
struct IntegrityRule {unsigned total=0,bad=0,first=0,detail=0;};
inline void integrity(const World &w,IntegrityRule out[IntegrityRules]) {
    for(unsigned r=0;r<IntegrityRules;++r)out[r]=IntegrityRule();
    auto hit=[&](unsigned r,unsigned id,unsigned d) {IntegrityRule &x=out[r];if(!x.bad++) {x.first=id;x.detail=d;}};
    std::vector<uint8_t> used(MaxArea+1,0);
    for(unsigned h=0;h<HexCount;++h)if(uint8_t *c=hex_at(w,h)) {
        ++out[0].total;const unsigned a=field<uint16_t>(c,off::HexArea);
        if(a>MaxArea || (a && !area_at(w,a)))hit(0,h,a);else used[a]=1;
    }
    for(unsigned a=1;a<=MaxArea;++a)if(used[a])if(uint8_t *ar=area_at(w,a)) {
        ++out[1].total;const unsigned base=field<uint8_t>(ar,off::AreaHomeBase);
        if(!land_base(base) || !base_at(w,base))hit(1,a,base);
    }
    each_person(w,[&](unsigned n,uint8_t *p) {   // in a unit or on the map (location > MaxBase): not a base, not checked
        const unsigned st=field<uint8_t>(p,off::PersonStatus);if(st<StRuler || st>StPlain)return;
        const unsigned loc=field<uint16_t>(p,off::PersonLocation);if(loc>MaxBase && !new_city(loc))return;
        ++out[2].total;
        if(!loc || !base_at(w,loc) || base_force(w,loc)!=person_force_of(w,p))hit(2,n,loc);
    });
    for(unsigned f=1;f<=MaxForce;++f)if(force_alive(w,f)) {
        ++out[3].total;uint8_t *r=force_ruler(w,f);
        if(!r || field<uint8_t>(r,off::PersonStatus)!=StRuler || person_force_of(w,r)!=f)hit(3,f,r?person_number(r):field<uint16_t>(force_at(w,f),off::ForceRuler));
    }
    for(unsigned base=1;base<=LastCity;base=next_base(base))if(base_at(w,base)) {
        ++out[4].total;const unsigned f=base_force(w,base);
        if(f && !force_alive(w,f))hit(4,base,f);
    }
    for(unsigned base=1;base<=LastCity;base=next_base(base))if(uint8_t *o=base_at(w,base)) {
        const unsigned g=field<uint16_t>(o,off::BaseGovernor);if(!g)continue;
        uint8_t *p=person_num(w,g);const unsigned loc=p?field<uint16_t>(p,off::PersonLocation):0u;
        if(p && loc>MaxBase && !new_city(loc))continue;   // out with a unit
        ++out[5].total;
        if(!p || loc!=base || person_force_of(w,p)!=base_force(w,base))hit(5,base,g);
    }
    for(unsigned t=1;t<=MaxTreasure;++t)if(uint8_t *o=treasure_at(w,t)) {
        const unsigned st=field<uint8_t>(o,off::TreasureState);
        if(st==1) {
            ++out[6].total;const unsigned owner=field<uint16_t>(o,off::TreasureOwner);uint8_t *p=person_num(w,owner);
            const unsigned ps=p?field<uint8_t>(p,off::PersonStatus):0u;
            // local378: hidden / not yet appeared holders are original data (local377 run, unedited session: 11 hits, first 제갈량 holding
            // treasure 10 in 삼고초려). Broken = no officer object or a dead one; detail carries the status.
            if(!p || ps==0 || ps==StDead)hit(6,t,owner|(ps<<16));
        } else if(st==2) {
            ++out[6].total;const unsigned a=field<uint16_t>(o,off::TreasureLocation);
            if(!a || !area_at(w,a))hit(6,t,0x10000u|a);
        }
    }
    for(unsigned a=1;a<=MaxArea;++a)if(used[a])if(area_at(w,a)) {
        ++out[7].total;
        const uint32_t pop=read_area_field(w,a,AreaFieldPopulation),sec=read_area_field(w,a,AreaFieldSecurity);
        if(pop>PopulationMax)hit(7,a,pop);else if(sec>SecurityMax)hit(7,a,0x10000u|sec);
    }
    for(unsigned base=1;base<=LastCity;base=next_city(base))if(base_at(w,base)) {
        ++out[7].total;const uint32_t size=read_base_field(w,base,BaseFieldSize);
        if(size<1 || size>CitySizeMax)hit(7,0x1000u+base,size);
    }
    // local378 rule 8: a base's owner (corps force) is its building's owner. local377 left gates 58..61 with an empty corps but building owner
    // 11 after 「흡수」 of force 11 (gates were not found then). detail = corps force | building owner << 8 | governor << 16.
    for(unsigned base=1;base<=LastCity;base=next_base(base))if(uint8_t *o=base_at(w,base)) {
        uint8_t *bd=building_at(w,base);if(!bd)continue;
        ++out[8].total;const unsigned bf=base_force(w,base),bo=field<uint8_t>(bd,off::BuildingOwner);
        if(bf!=bo)hit(8,base,(bf&0xFFu)|((bo&0xFFu)<<8)|(static_cast<unsigned>(field<uint16_t>(o,off::BaseGovernor))<<16));
    }
    // local378 rule 9: the game's own force check (331780 through World::valid) agrees with the editor's (ruler set), and a dead force owns no
    // building. detail = game alive | editor alive << 1 | buildings owned << 8.
    std::vector<unsigned> owned(MaxForce+1,0);
    for(unsigned id=1;id<=MaxBuilding;++id)if(uint8_t *bd=building_at(w,id)) {const unsigned o=field<uint8_t>(bd,off::BuildingOwner);if(o>=1 && o<=MaxForce)++owned[o];}
    for(unsigned f=1;f<=MaxForce;++f)if(uint8_t *fo=force_at(w,f)) {
        ++out[9].total;
        const bool mine=force_alive(w,f),game=w.valid?w.valid(fo):mine;
        if(game!=mine || (!mine && owned[f]))hit(9,f,(game?1u:0u)|(mine?2u:0u)|(std::min(owned[f],0xFFFFFFu)<<8));
    }
    each_person(w,[&](unsigned n,uint8_t *p) {   // local403 rule 10
        const uint32_t mask=field<uint32_t>(p,0x12C);if(!mask)return;
        ++out[10].total;
        if(formation_mask_fit(w,mask)!=mask)hit(10,n,mask);
    });
}
// Automatic name 「<original name> 편집 k」 (user choice): the smallest k not used yet, cut to the 16 characters the header holds.
inline std::wstring auto_name(const std::wstring &base_name,const std::vector<std::wstring> &taken) {
    for(unsigned k=1;k<1000;++k) {
        std::wstring tail=L" 편집 "+std::to_wstring(k);
        std::wstring head=base_name.size()+tail.size()>NameChars?base_name.substr(0,NameChars>tail.size()?NameChars-tail.size():0):base_name;
        std::wstring name=head+tail;bool used=false;
        for(const auto &t:taken)if(t==name){used=true;break;}
        if(!used)return name;
    }
    return base_name.substr(0,NameChars);
}
// v10 「새로 저장」 (user 2026-12-04 「새로운 슬롯으로 저장 … 지금 편집시나리오에서 fork 해서 새로운 시나리오」): the copy's name = the name
// without a trailing 「 <number>」, then the smallest number from 2 not taken (「반동탁연합 편집 1」 -> 「반동탁연합 편집 2」), 16 characters.
inline std::wstring fork_name(const std::wstring &name,const std::vector<std::wstring> &taken) {
    std::wstring stem=name;
    size_t end=stem.size();while(end && stem[end-1]>=L'0' && stem[end-1]<=L'9')--end;
    if(end<stem.size() && end>1 && stem[end-1]==L' ')stem.resize(end-1);
    for(unsigned k=2;k<1000;++k) {
        const std::wstring tail=L" "+std::to_wstring(k);
        const std::wstring head=stem.size()+tail.size()>NameChars?stem.substr(0,NameChars>tail.size()?NameChars-tail.size():0):stem;
        const std::wstring candidate=head+tail;bool used=false;
        for(const auto &t:taken)if(t==candidate){used=true;break;}
        if(!used)return candidate;
    }
    return stem.substr(0,NameChars);
}
#include "void_late_model.h"
}
