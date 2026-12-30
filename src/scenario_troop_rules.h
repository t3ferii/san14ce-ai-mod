#pragma once
// 부대 모양 (troops1227, user 2026-12-27 「시나리오 에디터에서 새진형고르고 대체할 진형이나 개성에 골라서 모델링 고를 수 있으면 좋겠는데」). The numbers of the 32 models of land troops:
// which one a formation of the player's has is formbase <formation> 1 <shape> (scenario_form_rules.h), what draws them is scenario_editor_troop_hooks.inl, the pieces
// are filled in scenario_editor_ship_models.inl. Included by scenario_editor_model.h inside namespace sedit, after scenario_ship_rules.h.
// A shape is written into scenarios and saves by its number, 1..32: new ones only behind the last, never another order (tools/troops/troopbind.py UNITS is the same list,
// tools/motion/duelbind.py --check compares the two numbers of each row).
constexpr unsigned TroopShapes=32,TroopBank=31,TroopModelFirst=ShipModelFirst+NewShips,TroopModels=24;   // pieces of each shape: only troops on the screen hold one (1CCB30)
struct TroopShape {const wchar_t *name,*brief;uint8_t shoots;uint32_t set,g1m;};   // shoots: the model has its own arrow, rocket or shell, so the original's arrows are left out
inline const TroopShape &troop_row(unsigned shape) {
    static const TroopShape rows[TroopShapes]={
        {L"개마무사",L"고구려 철갑 기병 셋",0,0x0DFA3075u,0xAC690B49u},
        {L"백제 중기병",L"백제 중장 기병 셋",0,0x873DCDA4u,0x26AEF698u},
        {L"노당",L"신라 큰 쇠뇌 수레",1,0x56382DC7u,0xF7AB16FBu},
        {L"코끼리병",L"남만 전투 코끼리",0,0xF0A6160Bu,0x51352D37u},
        {L"검차",L"칼날을 세운 수레",0,0x64B36D26u,0xC520561Au},
        {L"몽골 궁기병",L"말 위에서 활을 쏘는 셋",1,0xAA541EBEu,0x0BC72582u},
        {L"화차",L"신기전을 쏘는 수레",1,0x939FF725u,0x320CCC19u},
        {L"대완구",L"포탄을 쏘는 큰 화포",1,0xB009B7D6u,0x119A8CEAu},
        {L"팽배수",L"방패와 칼을 든 셋",0,0x86E2550Eu,0x27716E32u},
        {L"승병",L"승려 군사 셋",0,19016447u /*01222AFF: in decimal, check_addresses reads hex*/,0xA0B111C3u},
        {L"의병",L"의병 셋",0,0x269B7092u,0x87084BAEu},
        {L"조총병",L"조총을 쏘는 일곱",1,0x88683151u,0x29FB0A6Du},
        {L"기마무사",L"등에 호로를 단 기병 셋",0,0xAD913ED2u,0x0C0205EEu},
        {L"절강병",L"명나라 남병 셋",0,0x53BE6076u,0xF22D5B4Au},
        {L"호표기",L"조조의 정예 기병 셋",0,0xF297231Fu,0x53041823u},
        {L"백마의종",L"공손찬의 백마 궁기병 셋",1,0xBC0F8D39u,0x1D9CB605u},
        {L"대극사",L"원소의 긴 극 보병 셋",0,0x667C01D5u,0xC7EF3AE9u},
        {L"함진영",L"고순의 중장 보병 셋",0,0xC77ED836u,0x66EDE30Au},
        {L"강족 낙타병",L"서량 강족의 낙타 기병 셋",0,0x29CEA81Du,0x885D9321u},
        {L"원융노병",L"제갈량의 연발 쇠뇌 수레",1,0x6FFAADFFu,0xCE6996C3u},
        {L"백이병",L"유비의 흰 깃 정예병 셋",0,0xF1499E91u,0x50DAA5ADu},
        {L"무당비군",L"촉의 남중 산악병 셋",0,0xDD261D17u,0x7CB5262Bu},
        {L"해번병",L"손오의 정예 보병 셋",0,0x4E2B33FBu,0xEFB808C7u},
        {L"등갑병",L"남만 등나무 갑옷 셋",0,0xE4B346B2u,0x45207D8Eu},
        {L"맹수 부대",L"목록대왕의 맹수와 군사 둘",0,0x9C68FFACu,0x3DFBC490u},
        {L"황건 역사",L"황건적의 힘센 군사 셋",0,0xA26550ACu,0x03F66B90u},
        {L"벽력거",L"관도의 투석 수레",1,0xA0BFA08Eu,19700658u /*012C9BB2*/},
        {L"목우유마",L"제갈량의 나무 소 수레",0,0x9C3A2CBDu,0x3DA91781u},
        {L"호랑이병",L"오환의 호랑이와 군사 둘",0,0x8B71D007u,0x2AE2EB3Bu},
        {L"조선 장군",L"붉은 갑옷에 월도를 든 기병 셋",0,0xE9202A57u,0x48B3116Bu},   // model1228: the riders of 조선
        {L"조선 기마 궁수",L"말 위에서 활을 쏘는 조선 기병 셋",1,0x9D7C718Bu,0x3CEF4AB7u},
        {L"홍의장군",L"붉은 옷을 입은 의병 기병 셋",0,0x26D07B77u,0x8743404Bu}};
    return rows[shape>=1 && shape<=TroopShapes?shape-1:0];
}
inline bool troop_shape(uint32_t n) {return n>=1 && n<=TroopShapes;}
inline unsigned troop_model(unsigned shape) {return troop_shape(shape)?TroopModelFirst+shape-1:0u;}
inline unsigned model_shape(unsigned model) {return model>=TroopModelFirst && model<TroopModelFirst+TroopShapes?model-TroopModelFirst+1:0u;}
// ---- the pieces of the grown pool 9: fifty 누선, fifty of each new ship, then TroopModels of each shape
constexpr unsigned ShipPlaces=ShipModels*(NewShips+1),TroopPlaces=TroopModels*TroopShapes;
inline unsigned piece_model(unsigned piece) {   // whose piece it is: a model id of ours, 9 for one of the original's
    if(const int k=model_piece_ship(piece);k>=0)return ShipModelFirst+static_cast<unsigned>(k);
    return piece>=ShipPlaces && piece<ShipPlaces+TroopPlaces?TroopModelFirst+(piece-ShipPlaces)/TroopModels:OriginalShipModel;
}
inline bool model_piece_fits(unsigned id,unsigned piece) {return piece_model(piece)==id;}   // may this free piece answer that id
// ---- what the display of a troop is told (1CB1A0 writes it at +60h): 0 stands, 1 walks, 2 fights. 3 = it falls, which the original asks for by itself.
constexpr unsigned DisplayState=0x740,DisplayAction=0x60,DisplayModel=0x834,DisplayHeight=0x14,DisplayPieces=0x818;
constexpr float WaterFloor=445.0f,LandFloor=420.0f;   // 1CDB90: the lowest a ship and a land troop may stand
inline bool shows_shape(uint32_t state,uint32_t model) {return state==1 && model_shape(model)!=0;}
