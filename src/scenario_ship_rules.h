// 수군 진형과 배 (ships1226, user 2026-12-26 「세력별로 수군육성 Lv1 Lv5 Lv10에 열리는걸 …」, 「특정 개성을 가진 무장들은 무조건 거북선으로」, 「원작 수군진형 + 추가한
// 수군진형 모아서 조절」, 「격류통과 여부도 체크해서」, 「세력군주가 죽고 교체되어도 그 세력 특성은 계승」). The numbers and the words of the ships; which ship stands where is in
// scenario_form_rules.h, what the edits do to a world in scenario_ship_model.h, the hooks in scenario_editor_ship_hooks.inl. Included by scenario_editor_model.h inside namespace sedit.
//   shipdef <ship> 0 <사거리 - 1: 0..2>, 1 <격류 0/1>  keyed, load level. Files of local749 have 0 / 1 = 1 / 2 cells
//   forceship <force> <stage 0..2> <ship>          keyed, load level: 수군육성 Lv1 / Lv5 / Lv10 of this force = what stands in the places 11 / 12 / 13
//   traitship <trait> 0 <ship, 0 = none>            keyed, load level: a troop led by an officer with the trait always has this ship
//   text <ship> 15 <name>, 16 <short name>, 17 <description>; text <force> 18 <what 수군육성 says for this force>
//   unitship <troop> 0 <ship>                       markers of saves of local749..756 only: read and dropped
//   unitship 0 0 1                                  markers of saves only: every troop of this save has the original's number of its stage (settle_ships)
//   forcereborn <force> 0 1                         markers of saves only: a new force got this number in the game, what the edits gave the old one has ended
// The original has 11 주가, 12 몽충, 13 누선 by the force's stage (+0x15E), 17 / 18 / 20 for a supply troop of stage 12 / 13 / 11, and two rows nobody uses, 15 and 16.
// The new ships are 15..18 in the files and the tables of the editor. No troop and no row of the original ever has one: a supply troop's 17 and 18 stay its own.
constexpr unsigned ShipFirst=11,ShipLast=18,FirstNewShip=15,NewShips=4,ShipStages=3,ShipKinds=7;
constexpr unsigned ShipFieldReach=0,ShipFieldRapid=1,ShipFields=2,ShipReachMost=2,ShipShortChars=2,ShipNameChars=6,ShipDescChars=40,NavyDescChars=45,NavyPolicy=39;
inline bool ship_number(uint32_t n) {return n>=ShipFirst && n<=ShipLast && n!=14;}
inline bool new_ship(uint32_t n) {return n>=FirstNewShip && n<FirstNewShip+NewShips;}
inline unsigned ship_at(unsigned i) {static const uint8_t n[ShipKinds]={11,12,13,15,16,17,18};return i<ShipKinds?n[i]:0u;}
// Effect 1 of a new trait (256..355) whose one work is its ship. The game takes a new trait without an effect 1 for one that is not there (235C10), so it gets
// number 58: no trait has it, nothing reads it, and its value 0 adds nothing where the effects are summed (26BBE0). The editor shows it as 「없음」. It was 40 until
// v18.8.7: 40 has no mark in column 1 of 89D800 (1A6A370), so the trait was missing from the window of a troop about to leave (7F9170) alone; a save may still hold it.
constexpr unsigned ShipOnlyEffect=58,ShipOnlyEffectOld=40;
inline bool ship_only_effect(unsigned e) {return e==ShipOnlyEffect || e==ShipOnlyEffectOld;}
struct NewShipRow {const wchar_t *name,*brief,*desc;uint8_t move,attack,siege,breaking,defense,reach;};   // reach: one less than the cells, as in ShipDef
inline const NewShipRow &new_ship_row(unsigned ship) {
    static const NewShipRow rows[NewShips]={
        {L"판옥선",L"판옥",L"높은 갑판에서 포를 쏘는 조선의 주력선. 튼튼하고 사거리가 가장 김",26,31,2,2,28,2},
        {L"거북선",L"거북",L"철갑 뚜껑을 덮은 돌격선. 원거리공격은 없지만 공군과 방어가 가장 높음",28,36,2,2,36,0},
        {L"안택선",L"안택",L"성루를 올린 일본의 대장선. 기동은 낮지만 공군이 높고 원거리공격 가능",22,34,2,2,30,1},
        {L"세키부네",L"세키",L"뱃머리가 뾰족한 일본의 빠른 배. 기동이 높지만 방어가 낮음",30,24,2,2,20,0}};
    return rows[new_ship(ship)?ship-FirstNewShip:0];
}
inline const wchar_t *ship_word(unsigned ship) {return ship==11?L"주가":ship==12?L"몽충":ship==13?L"누선":new_ship(ship)?new_ship_row(ship).name:L"";}
inline bool ship_rapid_at_first(unsigned ship) {return ship!=11;}   // the original: 12 and 13 (17 and 18 as supply ships); the new ones too
inline unsigned ship_stage(unsigned original) {return original==12 || original==17?1u:original==13 || original==18?2u:0u;}   // what +0x15E says
// ---- pictures and models
constexpr unsigned ShipMarkFirst=0x7000,ShipEdgeFirst=0x7010,ShipModelFirst=0x61,ShipModels=50,OriginalShipModel=9;   // 3D: 1A24000 has 97 rows (0..60h); each ship there 50 pieces
inline unsigned ship_mark(unsigned ship,bool edge) {return new_ship(ship)?(edge?ShipEdgeFirst:ShipMarkFirst)+ship-FirstNewShip:0u;}
inline bool mark_number(uint32_t n,unsigned &at,bool &edge) {
    edge=n>=ShipEdgeFirst;at=n-(edge?ShipEdgeFirst:ShipMarkFirst);return n>=ShipMarkFirst && at<NewShips;
}
// edui1228-6: the pictures of the player's formations, one number for each content (scenario_editor_ship_marks.inl): 7100h.. the 48 x 48 one, 7300h.. the one with the rim.
constexpr unsigned FormMarkFirst=0x7100,FormEdgeFirst=0x7300,FormMarks=256;
inline bool form_mark_number(uint32_t n,unsigned &at,bool &edge) {edge=n>=FormEdgeFirst;at=n-(edge?FormEdgeFirst:FormMarkFirst);return n>=FormMarkFirst && at<FormMarks;}
inline unsigned ship_model(unsigned ship) {return new_ship(ship)?ShipModelFirst+ship-FirstNewShip:0u;}
inline unsigned original_model(unsigned ship) {return ship==11?8u:ship==12?7u:ship==13?9u:0u;}   // 1C9F70
// The pieces of a grown pool 9: the first fifty are 누선, then fifty of each new ship. -1 = no new ship's.
inline int model_piece_ship(unsigned piece) {return piece<ShipModels || piece>=ShipModels*(NewShips+1)?-1:static_cast<int>(piece/ShipModels)-1;}
// What tools/motion/duelbind.py puts into the archives for them (its --check compares the numbers): the motion set and the model of each, all in bank 30.
constexpr uint32_t ShipSetsKtid=0x2082AD97u;constexpr unsigned ShipSetsRecord=20607,ShipBank=30;
inline const uint32_t *ship_sets() {static const uint32_t v[NewShips]={0xA5E378E9u,0xE03B3F9Cu,0xF8EA9D0Au,0x3938FE3Bu};return v;}
inline const uint32_t *ship_g1m() {static const uint32_t v[NewShips]={0x047043D5u,0x41A804A0u,0x5979A636u,0x98ABC507u};return v;}
// The bank that an index file (.rdb) names for a resource: the entry ends with 「offset@size#bank」 in hex. 0 = not there, or (record) another size.
inline unsigned rdb_bank_of(const uint8_t *d,size_t n,uint32_t ktid,unsigned record) {
    if(!d || n<16 || memcmp(d,"_DRK0000",8))return 0;
    const auto u32=[&](size_t at) {uint32_t v;memcpy(&v,d+at,4);return v;};
    for(size_t at=u32(8);at<n && n-at>=40 && !memcmp(d+at,"IDRK0000",8);) {
        const size_t size=u32(at+8);if(size<40 || size>n-at)return 0;
        if(u32(at+36)==ktid) {
            const size_t text=u32(at+16);if(!text || text>size-40)return 0;
            unsigned v[3]={0,0,0},k=0;
            for(size_t i=at+size-text;i<at+size && d[i];++i) {
                const unsigned c=d[i];if(c=='@' || c=='#') {if(++k>2)return 0;continue;}
                const unsigned h=c>='0' && c<='9'?c-'0':c>='a' && c<='f'?c-'a'+10u:c>='A' && c<='F'?c-'A'+10u:16u;if(h>15)return 0;
                v[k]=v[k]*16u+h;
            }
            return k==2 && (!record || v[1]==record)?v[2]:0u;
        }
        at+=(size+3)&~static_cast<size_t>(3);
    }
    return 0;
}
// ---- what 수군육성 (policy 39) says for a force with ships of its own
inline std::wstring navy_sentence(const std::wstring names[ShipStages]) {return L"Lv에 따라 함선개방(1:"+names[0]+L"，5:"+names[1]+L"，10:"+names[2]+L")";}
// ---- 계승. What an edit gives to a force goes by its number, and a new ruler keeps the number and the record (28F910 writes the ruler's number alone). Only a
// new force on a dead one's number (2DA030) is another force: it gets nothing of the old one's.
