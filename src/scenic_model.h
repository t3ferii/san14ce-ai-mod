// 명승지 (map1224-85, user 2026-12-24 「보물이 탐색되는 지형이나멍승지같은거도 빼먹으면 안돼」). Included by scenario_editor_model.h inside namespace sedit, before op_valid.
//   scenic <1..100> 0 <cell>      where it stands          keyed, load level (common data: written after every load of an edited game, put back for any other)
//   scenic <1..100> 1 <1..8>      its model on the map
//   scenic <1..100> 2 <1..20>     the picture of its page
//   text   <1..100> 14 <name>     its name (and reading)
//   scenicfound <1..100> 0 <0 | 1>    known from the start      keyed, in the save: once, at the new game (written again it would hide what a player found)
//   bookplace <1..30> <0..4> <area | 0>   where a 전법서 can be found   the same
// The original (San14Library structs.md 명승, build 1a4a447d): CSceneryData, 0x78 bytes, pointers at world+0x85A90; an officer who explores finds the one whose
// cell lies in his area (2826B0), and a scenic whose cell has no area does not exist for the game (235DE0). Which were found is the scenario's, not ours.
constexpr unsigned ScenicTable=0x85A90,MaxScenic=100,ScenicNameAt=0x10,ScenicReading=0x36,ScenicNameUnits=19,ScenicCell=0x5C,ScenicLook=0x5E,ScenicState=0x5F,ScenicPicture=0x60,ScenicEnd=0x61,HexScenic=0x1E;
enum ScenicField:unsigned {ScenicFieldCell=0,ScenicFieldLook,ScenicFieldPicture,ScenicFields};
constexpr unsigned ScenicLooks=8,ScenicPictures=20,BookTable=0x79118,MaxHiddenBook=30,BookPlaces=5,BookArea=0x3E,BookThere=0x48;
inline bool scenic_value_ok(unsigned f,uint32_t v) {return f==ScenicFieldCell?v>0 && v<HexCount:f==ScenicFieldLook?v>=1 && v<=ScenicLooks:f==ScenicFieldPicture && v>=1 && v<=ScenicPictures;}
inline const wchar_t *scenic_look_name(unsigned k) {static const wchar_t *const t[ScenicLooks+1]={L"",L"절",L"큰 산",L"푸른 산",L"옛 관문",L"옛 성터",L"유적",L"누각",L"물가"};return t[k<=ScenicLooks?k:0];}   // by what the game uses each for
inline const wchar_t *scenic_picture_name(unsigned k) {
    static const wchar_t *const t[ScenicPictures+1]={L"",L"장성",L"태산",L"공묘",L"황학루",L"병마용",L"황산",L"도강언",L"황룡",L"석림",L"큰 폭포",L"산",L"폭포·계곡",L"협곡·강",L"호수·바다",L"절",L"누각·잔도",L"옛 성",L"유적",L"무덤",L"높은 대"};
    return t[k<=ScenicPictures?k:0];
}
