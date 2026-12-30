// Edit panel of SAN14_ScenarioEditor.dll, v4 (user 2026-12-02 「ui가 왜이렇게 허접해.. FRONTEND로 만들라니까」 -> 「추천대로 구현」, plus
// 「무장편집 무장개성편집등 그런게 내가 첨부했던 에디터수준으로」 and 「시나리오 저장할때 시나리오 이름도 바꿀 수 있으면」). Included by
// scenario_editor_dll.cpp. No original UI object is created: the panel is a GDI raster of this DLL copied into the back buffer.
//  - window procedure (Layout wndproc_subscribe, game window thread): hit-tests the published hot rectangles and queues events only.
//    While the panel is live every left click is consumed (panel or map: a castle click never opens the original menu), the right
//    button and the wheel only over the panel, Esc always, keys / characters / IME messages while the name field has the focus.
//  - edit frame (player-state update 44ED30, game UI thread, EditGuard held): the only code that touches the world, the edit set and
//    this model. It drains the events, paints strokes, hides the original strategy-screen parts and rasterizes the panel when it changed.
//  - Present (Layout overlay_subscribe, render thread): uploads the pixels to a texture of the back buffer format and copies it with
//    CopySubresourceRegion (no shaders; the unified overlay pattern).
// Heartbeat: the edit frame renews alive_until (300 ms) and the DirectInput block deadline (200 ms) while the player state is the top
// state; a dialog over the map, a fault or the session end lets both lapse, and the game gets its input back by itself.
// Tabs (v5, user 2026-12-02 / 12-03): 지형 (terrain boxes, 어울림 붓), 영역 (area brush, area -> base, 거점 칸 붓, 개수로 넘기기), 거점 (owner,
// 빈 성으로), 무장 (full officer list with filters, 개성 검색, 인연 검색 -> pages 능력·연도 / 개성·전법 / 관계 / 신분), 세력 (멸망 / 흡수 /
// 군단 통합 / 새 세력 만들기 / 이민족 없애기), 개성 / 전법 (definitions of this scenario). Every list has a Korean search box
// (scenario_editor_search.h). Officers are named by their number (+0x10), never by slot.
// v6 (user 2026-12-03): 영역 has an area list (영역 단위: brush, area -> base, area-to-area count transfer) next to the base tools (거점
// 단위); 거점 has 거점 상세 (병사·부상병·사기·금·군량·내구, 무장 넣기); 무장 gets 진형·정책 and 등장 도시; new tabs 명품, 진형 (stats), 정보
// (scenario intro / year / 사실·가상, controls). Trait / tactic values are shown in game words (scenario_editor_names.h). A brush shows a
// badge next to the cursor (second texture in Present).
namespace panel {
using sedit::rgb24;
// edui1227-14 (user 2026-12-27 「원톤이라서 눈에 안들어오는것도 있는거같은데」): one colour, one meaning (DESIGN 8-1). Dark = to read; Plate (ivory) = to press; Box (white,
// blue line below) = to write in; On (vermilion) = chosen now; Go (yellow) = the next step, one of a window; OffBg = cannot be pressed now. The first three
// lines are surfaces and inks on the dark ground, the others are the plates. tests/scenario_editor_panel_harness.cpp measures the contrast of every pair.
namespace tone {
constexpr uint32_t Paper=rgb24(0x18,0x1C,0x24),PaperLow=rgb24(0x13,0x17,0x1E),Gold=rgb24(0xB8,0x9A,0x5F),GoldDim=rgb24(0x4A,0x54,0x68),
    Title=rgb24(0xFF,0xE3,0xA3),Text=rgb24(0xF5,0xF2,0xEA),Muted=rgb24(0xB6,0xBD,0xCA),Accent=rgb24(0xFF,0xC2,0x4F),AccentHi=rgb24(0xFF,0xE3,0xA3),
    Field=rgb24(0x0F,0x12,0x18),Row=rgb24(0x23,0x29,0x35),RowSel=rgb24(0x36,0x40,0x52),Strip=rgb24(0x2B,0x32,0x40),Off=rgb24(0x98,0xA1,0xB0),Danger=rgb24(0xFF,0x9A,0x80),
    Plate=rgb24(0xF1,0xEA,0xD6),Plate2=rgb24(0xD8,0xCD,0xAE),PlateEdge=rgb24(0xFF,0xF9,0xE6),PlateHot=rgb24(0xFF,0xFA,0xF0),Ink=rgb24(0x2A,0x20,0x16),DangerInk=rgb24(0x9A,0x24,0x0C),White=rgb24(0xFF,0xFF,0xFF),
    On=rgb24(0xC5,0x46,0x1C),On2=rgb24(0x99,0x2D,0x0C),OnEdge=rgb24(0xFF,0xB4,0x88),OnInk=rgb24(0xFF,0xF4,0xDC),
    Go=rgb24(0xFF,0xCE,0x55),Go2=rgb24(0xF2,0xA5,0x1F),GoEdge=rgb24(0xFF,0xF1,0xB8),GoHot=rgb24(0xFF,0xE0,0x8A),GoInk=rgb24(0x2A,0x18,0x00),
    Box=rgb24(0xFF,0xFD,0xF6),BoxInk=rgb24(0x1B,0x17,0x12),BoxHint=rgb24(0x6B,0x65,0x57),Type=rgb24(0x4A,0x8F,0xE8),OffBg=rgb24(0x2A,0x2F,0x39),
    Trait=rgb24(0x0F,0x3F,0x4A),TraitEdge=rgb24(0x46,0xBC,0xC4),TraitInk=rgb24(0xDC,0xF8,0xF6),Tactic=rgb24(0x24,0x37,0x6B),TacticEdge=rgb24(0x7F,0xA2,0xF0),TacticInk=rgb24(0xE6,0xED,0xFF),
    Made=rgb24(0x1E,0x5A,0x38),MadeEdge=rgb24(0x86,0xDD,0x9A),MadeInk=rgb24(0xF2,0xFF,0xF4),Wall=rgb24(0x8F,0xB4,0xC4),
    KindPerson=rgb24(0xC9,0xB0,0xFF),KindCity=rgb24(0x9C,0xC9,0xDC),KindLand=rgb24(0x9E,0xD6,0x72),KindForce=rgb24(0xFF,0x9D,0xB5),KindItem=rgb24(0xFF,0xD9,0x7A),KindTrait=rgb24(0x5F,0xD0,0xD6);   // the kinds: a picture and a thin band (the mode buttons, the recent strip, the head of a card), never on the map
}
// v7: two tab rows; the body and the footer keep their v6 coordinates and are drawn BodyShift lower (gfx::oy).
constexpr int DesignW=480,DesignH=1080,RowH=32,BodyShift=40,BodyBottom=858,NoReveal=-99999;
enum Tab:int {TabTerrain=0,TabArea,TabBase,TabPerson,TabForce,TabTrait,TabTactic,TabTreasure,TabFormation,TabGeo,TabTrade,TabInfo,TabPost,TabPreset,TabChanges,TabPolicy,TabSearch,TabCount};   // baseid-86·87 the last three: the new screen only
      // local403 TabPost
enum Tool:int {ToolNone=0,ToolTerrain,ToolTerrainPick,ToolArea,ToolAreaPick,ToolAreaBase,ToolBaseOwner,ToolPersonBase,ToolPersonDest,
    ToolNatural,ToolBaseCells,ToolTransferFrom,ToolReviveBase,ToolCreateBase,ToolAreaTransfer,ToolBaseDetail,ToolHomeBase,
    ToolAreaMove,    // baseid-17 중심 옮기기
    ToolPlaceAdd,    // baseid-29 거점 추가
    ToolTribe,       // map1224-16 이민족 세우기
    ToolSearchPut,   // map1224-85 탐색: the land for the open 명승지 / 명품 / 전법서
    ToolAreaHome,ToolAreaLink,   // baseid-32 소속 성 / baseid-33 인접선: press the city / the other area on the map
    ToolShape,ToolPadPick,   // te1222: 끌기 붓 (m.shape = ground_edit::Brush) / te1221 거점 골라 평평하게 (press a place on the map)
    ToolPick,ToolPattern,ToolDetail,   // te1222: 칸 고르기 / 바닥 무늬 / 한 칸 자세히
    ToolCopyPick,ToolCopyPaste};   // te1221 round 2: 원작 지형 가져오기 (press the source) / 붙이기 (a clone brush)
// HName = every text field (arg = field << 8 | list): the window procedure keeps the text focus while a click lands on one.
enum Hot:unsigned {HNone=0,HName,HDelete,HTab,HSwatch,HRadius,HTool,HList,HRow,HScroll,HBack,HMinus,HPlus,HSlot,HAct,HUndo,HSave,HExit,
    HClear,HMode,HPage,HStatus,HForceStep,HRel,HKind,HMask,HSelf,HFact,HFormBit,HPrinciple,HForm,HCycle,HBar,HKey,HSort,
    HPick,HMeritRank,HMeritTroops,HMeritArea,HHover,
    HChip,HMore,HIssue,HHome,   // HChip: a number on the map (place << 8 | field)   HHome (baseid-115): a city in 소속 성 정하기, arg = its number
    HNumCell,HCell,HTView,HTSort,HTItem,HFace,HKindPick,
    HShape,HLike,HPattern,HSlide,HDial,HHandle,   // te1222 the terrain page: a shape, an original cell offered, a pattern, a slider, the direction dial, a handle of one cell
    HFaceCell,   // te1223: a portrait in the face board (arg = its number)
    HPhoto,   // audit1226-31: the picture under the golden frame
    HLocked,HLabel,HWall,HPenta,HYear,HRecent,HHomeCard,HFlag,HGuest,HFormMark,HFormPair,HFormPlace,HFormWho,HFormUse};   // edui1228: a picture, a pair of the 상성, the seat of an original, who gets it, a button of who uses it
    //   // HGuest (edui1227-34): an officer of another scenario (arg = his number there)   // HFlag: the flag of a force (arg), dragged onto a place
      // HRecent (edui1227): a tile of 최근 편집, HHomeCard: a card of the first screen
    //   // HLabel (edui1227): a mark that lies on the map and is no number: a 주, a line of 보물   // baseid-125 HLocked: a locked button or number (arg = why_texts)   // baseid-79 집중 편집 (arg of a cell = officer << 8 | column), HFace: a portrait of the open base
    //   // baseid-71: a number beside a name (arg = base << 8 | field), a 자료 page, a dead end gate
    // local409 HPick/HMerit*   // local408 HKey 숫자 단추, HSort 열 정렬
enum LookPart:unsigned {LookCutTactic=1,LookCutFace,LookCutShared,LookCutFile,LookLetterTactic,LookLetterShared,LookLetterFile,LookIcon};   // map1224-62; Shared: artmix1226
static_assert(LookIcon==8,"ActLookPartLast below: tools/editor_press_table.py reads numbers only");
enum ListId:unsigned {LForces=0,LBases,LPeople,LPicker,LDest,LForce2,LAreaBases,LTraits,LTactics,LRelPick,LNewRuler,LNewBase,LTraitPick,
    LAreas,LBaseDetail,LBaseOfficers,LPutPick,LTreasures,LTreasureOwner,LGeo,LGeoPick,LBaseAreas,LPolicyPick,LDiplo,LCorps,LCorpsPick,LPostPick,LPostFx,LPostFxPick,LFacePick,
    LTraitCondPick,LTraitPersonPick,LTacticKindPick,LTreasureTraitPick,LAreaNear,LTable,LCellPick,LFind,LChanges,LPresets,LPresetBase,LSiege,LReport,LCheck,LProvinceCity,LProvincePick,LBaseLinks,LCopyPick,LLookPick,LFound,LHeldItem,LItemTo,LPersonItem,LLandPick,LFaceGrid,LVoicePick,LForcePick,LKingdoms,LForceBases,LCouncil,LStudy,LPolicies,LBaseTactic,LSeatFrom,LSeatForce,LScenic,LHidden,LHideAll,LHiddenBook,LGivePick,LShelf,LShipPick,LOwnForms,LShapeGrid,LPicFiles,LPicMany,LFaces,LCardForce,LCardCity,LGuestFrom,LGuests,LFormList,LFormUses,LFormMatch,LFormBig,LFormMarks,LFormStart,LFormTo,ListCount};   // te1223: what a new one starts from, a tactic's icon, the face board
enum Act:unsigned {ActMove=1,ActFree,ActKill,ActNewForce,ActPickClear,ActPickClose,ActDestClose,ActDisband,ActAbsorb,ActCorps,ActModeCancel,
    ActRevive,ActRelClear,ActRelClose,ActMutual,ActBonds,ActBondsOther,ActBaseClear,ActCreate,ActCreateGo,ActSeat,ActSeatGo,ActRulerReset,ActCreateBaseReset,
    ActExtinct,ActTribesVoid,ActTribePage,ActTribe0,ActTribe4=ActTribe0+4,ActTribePlace,ActTribeBandits,ActTribeReset,ActTribeHostile,ActYearAll,ActYearStart,ActYearKeep,   // map1224-16
    ActNewTrait,ActDefBack,ActReroll,ActBaseTactic,ActTraitFlag0,ActTraitFlag4=ActTraitFlag0+4,   // map1224-50
    ActAreaBasePick,ActAreaBaseClose,ActBaseBack,ActPut,ActPutClose,ActTreasureNew,ActTreasureGive,ActTreasureTake,ActTreasureBack,
    ActTreasureOwnerClose,ActTreasureTemplate,ActHome,ActGeoBack,ActGeoPick,ActGeoPickClose,ActGeoReset,ActFormationReset,
    ActTradeReset,ActSize1,ActSize2,ActSize3,ActSize4,ActAreaCopy,ActSide,ActPutGo,ActPutClear,ActPolicyPick,ActPolicyClose,   // v8
    ActForceColor,ActColorApply,ActColorReset,ActCapsReset,   // v9
    ActCorpsNew,ActCorpsLeader,ActCorpsAddBase,ActCorpsMerge,ActCorpsPickClose,   // v11 군단 편제
    ActPostPick,ActPostClose,ActGovFirst,ActGovernor,   // v11 관직·태수
    ActPostFx,ActPostFxClose,ActPostFxBack,ActPostFxTrait,ActTreasureTrait,
    ActFace1,ActFace2,ActFace3,ActFaceBack,   // local403 list portraits
    ActDock,ActUndock,ActDragClear,ActPutMode,ActFilterReset,   // local405, local406, local407   // v12 관직 효과
    ActTraitPickClose,ActTacticPickClose,   // local409
    ActGateLeft,ActGateRight,   // baseid-23 관문 돌리기
    ActPlacePage,ActPlaceClose,ActPlaceTown,ActPlaceGate,ActPlacePort,ActKindTown,ActKindGate,ActKindPort,ActKindCity,
    ActMenuMove,ActMenuKinds,ActMenuValues,ActMenuBack,ActMenuHome,ActMenuLink,ActMenuOwner,ActMenuPeople,ActMenuRemove,ActMenuPick,ActMenuPlace,
    ActMenuTown,ActMenuGate,ActMenuPort,ActPlaceCity,ActMenuCity,
    ActMore,ActDataClose,ActPeopleBases,ActPeopleAll,ActChips,ActOwnerPick,ActOwnerClose,ActAreaNone,ActAreaGrow,ActAreaCut,   // baseid-71 the new screen
    ActGroundTile,ActGroundNatural,ActGroundHeight,ActIssues,ActIssuesClose,ActIssuesSave,ActMenuGrow,ActMenuPaint,
    ActPlacesFull,ActPlacesCaps,ActTable,ActTableTrait,ActTableForce,ActTableBase,ActTableAll,ActTableNone,ActTableOnly,ActTableEdit,ActTableFilters,ActTableMap,ActPickBack,   // baseid-79 집중 편집
    ActTableTraitFilter,ActTableTraitOff,ActTableBaseOff,ActTableAllFilters,ActBulkSet,ActBulkAdd,ActBulkSub,ActBulkTraitIn,ActBulkTraitOut,ActBulkTraitsClear,ActBulkTraitsOrder,ActTraitsOrder,
    ActBulkTacticIn,ActBulkTacticOut,ActBulkTacticsClear,ActBulkBase,ActBulkPost,ActBulkFree,ActBulkKill,ActBulkPrinciple,ActBulkPolicy,
    ActAsMember,ActAsCaptive,ActAsFree,ActKindOfficers,ActKindTraits,ActKindItems,ActKindTactics,ActKindScenic,ActKindBooks,ActKindPlaces,ActFind,ActPresetSave,ActPresetHere,ActPresetOther,ActPresetBack,ActPresetDelete,ActChangeBack,ActChangeRedo,ActChangeGo,
    ActSiege,ActSiegeClose,ActSiegeOn,ActSiegeOff,ActSiegeCityOn,ActSiegeCityOff,ActSiegeText,ActSiegeList,ActSiegeReset,ActSiegeBase,ActReportClose,ActReportIn,ActReportOut,ActCapture,ActProvince,ActProvinceClose,ActBulkCapture,
    ActHomes,ActNames,ActCheckClose,ActHomeKeep,ActHomesNear,ActHomesKeep,ActNamesNumber,
    ActAreaNeutral,ActPlaceNeutral,ActCityNeutral,ActGateFree,ActBaseLinks,ActBaseLinksClose,ActNearGo,ActNearPage,ActNearMarch,ActNearTake,ActNearEdit,
    // te1222 모양 다듬기 (scenario_editor_ground_page.inl): the five drag brushes in the order of ground_edit::Brush
    ActBrushFlatten,ActBrushRaise,ActBrushLower,ActBrushHeight,ActBrushSmooth,ActShapeTab0,ActShapeTab1,ActShapeTab2,
    ActPickCells,ActUnpick,ActKeepForm,ActEqualForm,ActFirstForm,ActSettle,ActCellShape,ActGroundCell,ActCopyFit,ActPatternCell,ActPatternSixth,ActPatternBrush,
    ActPadsTurn,ActPadPick,   // te1221 성 터 켬/끔, 거점 골라 평평하게
    ActLookRules,ActLookPicture,ActGroundCopy,ActCopyPickTool,ActCopyPasteTool,
    // te1223 scenario_editor_people_pages.inl (a range: + TextKind, + colour, + 계통, + which faces)
    ActNewTactic,ActTacticsAll,ActTacticsOriginal,ActTacticsMade,ActTacticBaseToo,ActNewPerson,ActEasy,ActFull,ActCopyOnto,ActCopyClose,ActLookPick,ActLookClose,ActLookPart0,ActLookPartLast=ActLookPart0+8,ActCutOwn,ActLetterName,ActLetterOwn,ActArtFolder,ActSiegeTactic,ActFieldTactic,ActAbility1,ActAbility2,
    ActIdFace,ActIdVoice,ActFaceGrid,ActFaceGridClose,ActMale,ActFemale,ActDeath0,ActDeath1,ActHear,ActHearOwn,ActDropThing,ActVoiceList,ActOwnList,ActVoiceClose,ActVoiceKind0,ActVoiceKindLast=ActVoiceKind0+2,ActAllForms,
    ActTextOff,ActTextLast=ActTextOff+18,ActColor0,ActColorLast=ActColor0+3,ActFamily0,ActFamilyLast=ActFamily0+8,ActFaceKind0,ActFaceKindLast=ActFaceKind0+5,ActShelfFrom,
    // map1224-20..23 scenario_editor_force_page.inl
    ActForceAll,ActForceAllLast=ActForceAll+2,ActPolicies,ActKingdoms,ActKingdomPick,ActKingdomNew,ActFlagRuler,ActForceLeaders,ActForceSupply,ActForceDiplo,ActForceCouncil,ActForceStudy,
    ActRulerPick,ActAdvisorPick,ActStudyPlans,ActStudyBooks,ActPolicyNew,ActPolicyGive,ActPolicyTrait,ActSupply0,ActSupplyLast=ActSupply0+14,ActPolicyRow0,ActPolicyRowLast=ActPolicyRow0+4,
    ActPolicyFx0,ActPolicyFxLast=ActPolicyFx0+7,ActPolicyLevels0,ActPolicyLevelsLast=ActPolicyLevels0+7,ActWays,ActCouncilPlain,ActWay0,ActWayLast=ActWay0+5,
    // map1224-85 scenario_editor_scenery.inl
    ActSearch0,ActSearchLast=ActSearch0+2,ActSearchBack,ActSearchRescue,ActFoundPut,ActFoundSee,ActFoundReset,ActScenicHidden,ActScenicFound,ActScenicOut,ActScenicLook0,ActScenicLookLast=ActScenicLook0+7,
    ActScenicPicture0,ActScenicPictureLast=ActScenicPicture0+19,ActHideAll,ActHideGive,ActHideEdit,ActBookPut0,ActBookPutLast=ActBookPut0+4,ActBookSee0,ActBookSeeLast=ActBookSee0+4,ActBookClear0,ActBookClearLast=ActBookClear0+4,ActFortuneOff,ActFortuneOn,
    // map1225-4 scenario_editor_make.inl
    ActMakeTrait,ActMakeTactic,ActMakeOwn,ActMakeAll,ActMakeDone,ActMakeCancel,ActGive,ActGiveClose,ActGiveAll,ActGiveHeld,ActGiveSlot0,ActGiveSlotLast=ActGiveSlot0+9,
    ActSearchAll,ActHideHere,ActPutHereStop,ActGiveItem,ActGiveItemClose,ActMenuHide,ActMenuScenic,ActMenuBook,ActMenuFound,ActTreasureMap,ActLandPick,ActLandStop,ActItemLand,ActTableHidden,ActBookLand0,ActBookLandLast=ActBookLand0+4,
    // ships1226 scenario_editor_ship_page.inl: a ship of the table (+ its place), a step of 수군육성
    ActFormLand,ActFormSea,ActShipReach0,ActShipReachLast=ActShipReach0+6,ActShipRapid0,ActShipRapidLast=ActShipRapid0+6,ActShipForces,ActShipTraits,
    ActForceShips,ActForceShip0,ActForceShipLast=ActForceShip0+2,ActForceShipPlain,ActTraitShip,ActSortie0,ActSortieLast=ActSortie0+2,   // ActSortie: 출진 화면에 보일 개성 (scenario_editor_people_pages.inl sortie_wall)
    ActFormNew,ActFormDrop,ActFormReach,ActFormLandGo,ActLandForces,ActLandTraits,ActForceForms,ActForceForm0,ActForceFormLast=ActForceForm0+10,ActForceFormPlain,ActTraitForms,ActFormShape,ActFormShapeBack,ActShape0,ActShapeLast=ActShape0+32,
    ActMatch,ActMatchBack,ActMatchHits,ActMatchTakes,ActMatchPlain,ActMatchPlainAll,   // traits1227-2 진형 상성
    ActMatchFace,ActFaceTool0,ActFaceToolLast=ActFaceTool0+3,ActFaceMirror,ActFacePlain,ActFaceTable,ActFaceTableAll,ActFacePlainAll,ActFaceCell0,ActFaceCellLast=ActFaceCell0+35,   // facing1228 앞·옆·뒤: the tool, both sides alike, the original's or the recommended values, a cell around the troop
    // audit1226-31 scenario_editor_picture_page.inl; From0: our folder, + 1 the one of the browser
    ActPicNew,ActPicPaste,ActPicCancel,ActPicOther,ActPicFrom0,ActPicFromLast=ActPicFrom0+1,ActPicLarger,ActPicSmaller,ActPicAuto,ActPicKey,ActPicSky,ActPicPlain,ActPicDone,ActPicMany,ActPicAll,ActPicTidy,
    ActPicSize0,ActPicSizeLast=ActPicSize0+3,ActPicAgain0,ActPicAgainLast=ActPicAgain0+3,ActPicUndo,ActPicBig0,ActPicBigLast=ActPicBig0+9,ActPicBreath,ActPicBreathOn,ActPicBreathOff,ActPicBreathFirst,ActPicBreathTint,ActPicBreathLast=ActPicBreathTint,
    // edui1227: the numbers beside the names (view::Nums), the buttons of an open city
    ActNumsOff,ActNumsHave,ActNumsYield,ActPlatePeople,ActPlateLand,ActWallFull,ActWallBySize,ActPlateOpen,ActPlateSiege,
    // edui1227-1 scenario_editor_person_card.inl
    ActGoBack,ActCardFace,ActCardForce,ActCardBase,ActCardPickClose,ActMadeClose,ActMakeForce,ActMakeCity,ActMakePerson,ActListView,ActListConditions,
    ActGuests,ActGuestFrom,ActGuestAll,ActGuestNone,ActGuestGo,ActGuestView0,ActGuestViewLast=ActGuestView0+2,ActFirst,
    // edui1228 scenario_editor_form_screen.inl
    ActFormStart,ActFormOverClose,ActFormMark,ActFormFiles,ActFormReachTo0,ActFormReachToLast=ActFormReachTo0+2,ActFormNameBack,ActFormRapid,ActFormBig,ActFormBigTold,ActFormBigShips,ActFormBigLeft,ActFormBigRight,ActFormBigTurn,ActFormPairPlain,ActFormGiveTrait,ActFormGiveForce,ActFormGiveNew,ActFormGiveDo};   // edui1227-34 scenario_editor_guest_page.inl
      // gamecheck1227-14: the three together, the large, the middle, the small one: which of them is fitted; 「다시 맞추기」 of the face he has   // map1225-6 보물 on the map
static_assert(sedit::TroopShapes==32,"ActShapeLast above: tools/editor_press_table.py reads numbers only");
enum SearchKind:unsigned {SkScenic=0,SkItem,SkBook,SearchKinds,SkHeld=SearchKinds,SkMore};   // SkHeld, SkMore (map1225-6): lines of a mark on the map, what the officers of a base have, and the rest of a full mark
   // te1221 round 2: 판정만 / 그림만, the 원작 지형 복사 page
    // baseid-29 거점 추가·종류 바꾸기
enum TextField:unsigned {TfNone=0,TfName,TfSearch,TfTrait,TfIntro,TfTreasure,TfColor,TfNum,TfPlace,TfPreset,TfText,TfFlag,TfDraft,TfFormFrom};   // te1223 TfText: a text of the scenario (HName list = sedit::TextKind)   // baseid-18 TfPlace: the chosen area's name   // v12 TfNum: a number box (HName arg = TfNum << 24 | stepper)
enum EventKind:unsigned {EvPress=1,EvRelease,EvWheel,EvKey,EvChar,EvMapPress,EvNameCommit,EvNameCancel,EvLeave,EvMapMenu};   // EvMapMenu (baseid-32): the right button was clicked on the map (id, arg = the place in back buffer pixels)
struct HotRect {int x0,y0,x1,y1;unsigned id,arg,about=0;};   // about (baseid-125): what the drawn spot shows and so what a press on it changes (AboutKind)
struct Event {unsigned kind,id,arg;int value;bool shift;DWORD thread;unsigned about=0;};
// baseid-125 (user 2026-12-19 「실제 UI와 연결된 함수들의 정합성을 꼼꼼하게 살펴줘 이런 짜치는 포인트가 없어야해」): the right-click numbers showed one city and
// changed another, because a press carried the field only and the handler asked the selection for the city. Now every drawn spot carries its thing,
// the handlers get it handed over, and nothing that writes a number reads the selection. docs/SCENARIO_EDITOR_WIRING.md has the whole table.
enum AboutKind:unsigned {AbNone=0,AbBase,AbArea,AbPerson,AbForce,AbTrait,AbTactic,AbTreasure,AbFormation,AbGeo,AbPost,AbDiplo,AbProvince,AbState,AbPolicy,AbEffect,AbKingdom,AbWay,AbScenic,AbBook};   // AbDiplo = the force | the other force << 8; AbState = the scenario itself or a page of the editor (a number kept with it)
constexpr unsigned about_of(AboutKind kind,unsigned id) {return static_cast<unsigned>(kind)<<24|(id&0xFFFFFFu);}
static unsigned about_now;   // of the page being drawn
struct About {   // in a drawing function: everything drawn until the end of the block is about this thing
    unsigned was;
    About(AboutKind kind,unsigned id):was(about_now) {about_now=about_of(kind,id);}
    ~About() {about_now=was;}
    About(const About &)=delete;About &operator=(const About &)=delete;
};
static unsigned targets_lost;   // presses whose thing was not the kind their handler changes (the harness wants 0)
static unsigned target(unsigned about,AboutKind kind) {   // the thing's number, 0 = the spot does not carry one
    if(about>>24==static_cast<unsigned>(kind) && (about&0xFFFFFFu))return about&0xFFFFFFu;
    ++targets_lost;editor_log("scenario_editor_target_lost",about,kind);return 0;
}
// ---- shared by the three threads (lock)
static SRWLOCK lock=SRWLOCK_INIT;
static std::vector<HotRect> hots;           // panel-relative back buffer pixels: edit frame writes, window procedure reads
static std::vector<Event> events;           // window procedure writes, edit frame drains
static std::vector<uint32_t> pixels;        // edit frame writes, Present reads
static int pix_x,pix_y,pix_w,pix_h;         // panel rectangle in back buffer pixels
static unsigned pix_rev,raster_serial;      // 0 = nothing to show; the serial never restarts (a new session never reuses an old texture)
static int buffer_w,buffer_h;               // Present writes
static std::wstring ime_comp;               // window procedure writes (composition being typed)
static volatile LONG64 alive_until,hover_key;
static volatile LONG arrows_on;   // baseid-85: the up and down keys go through the lists of 개성 and 명품
static volatile LONG shown,over_panel,text_focus,ime_detach_pending,present_fault,key_chars,wm_chars,ime_results;
// v6 brush badge (「붓을 선택했을때 시각적 효과가 부족해서」): a small raster drawn next to the cursor while a map tool is active and the cursor
// is on the map. The edit frame writes the pixels (badge_rev 0 = none), the window procedure the cursor position in back buffer pixels.
static std::vector<uint32_t> badge_pixels;
static int badge_w,badge_h;
static unsigned badge_rev,badge_serial;
static volatile LONG cursor_bx=-1,cursor_by=-1;
static volatile LONG badge_held;   // edui1227: something is in the hand, the words beside the cursor stand over the panels too
// baseid-32 map menu (user 2026-12-18 「지도에서 거점 좌클릭 누르고 우클릭으로 메뉴또 줬으면 좋겠어 … 이렇게 실시간 지도랑 소통하면서 바꿀 수 있는것들」): a small raster
// beside the pressed cell with its own hot rectangles; shared like the panel's (menu_rev 0 = none).
static std::vector<uint32_t> menu_pixels;static std::vector<HotRect> menu_hots;
static int menu_x,menu_y,menu_w,menu_h;
static unsigned menu_rev,menu_serial;
// baseid-71 the new screen: small pictures around the map (scenario_editor_screen.inl), shared like the menu (rev 0 = none). over_surface = the one
// under the cursor (-1 none; OverChip = a number beside a name).
enum SurfaceId:unsigned {SurfTable=0,SurfForm,SurfFormFace,SurfFormSide,SurfFormOver,SurfFormBig,SurfFaces,SurfLogo,SurfBar,SurfRecent,SurfNums,SurfMore,SurfGuide,SurfSave,SurfHome,SurfIssues,SurfHits,SurfMoreList,SurfPad,SurfAsk,SurfFit,SurfFitPic,SurfFitRow0,SurfFitRowLast=SurfFitRow0+2,SurfFitBar,SurfFitBig,SurfCount};   // SurfFit..: 「얼굴 맞추기」 over the whole screen (scenario_editor_face_view.inl)
struct Surface {std::vector<uint32_t> px;std::vector<HotRect> hots;int x=0,y=0,w=0,h=0;unsigned rev=0;};
static Surface surfaces[SurfCount];static unsigned surface_serial;
constexpr LONG OverChip=64;
static volatile LONG over_surface=-1,over_chip;   // over_chip: the key of the picture on the map under the cursor (over_surface = OverChip)
static bool new_ui=true;   // false = the old panel (the panel harness draws both)
static volatile LONG over_menu;
static volatile LONG panel_off;   // edui1227: the first screen is on, the panel at the side is not there
static bool live() {return InterlockedCompareExchange(&shown,0,0) && static_cast<ULONGLONG>(InterlockedCompareExchange64(&alive_until,0,0))>now_ms();}
// ---- model (edit frame only)
struct Make {unsigned kind=0,field=0,id=0,was=0,serial=0;int tab=0,person=-1;bool made=false,table=false;std::vector<unsigned> who;};   // map1225-4: kind AbTrait / AbTactic (0 = nothing is being made), the slot, the thing, what 자료 showed
enum FormOver:unsigned {OvNone=0,OvStart,OvMark,OvFiles,OvShape,OvGive,OvWho,OvAll};   // edui1228: what stands over the right side of the page of formations
struct Model {
    int tab=TabTerrain;Tool tool=ToolNone;unsigned terrain=1,radius=0,area=0,area_base=0;int owner_force=-1;
    int person=-1;unsigned picker=0;bool dest=false,revive=false;   // person = officer number (v5)
    int force_a=0,force_mode=0;ULONGLONG delete_armed=0,exit_armed=0,extinct_armed=0,tribes_armed=0,tribe_armed=0;unsigned tribe_armed_for=0,extinct_for=0;
    unsigned text_field=TfNone,text_list=0;std::wstring text;size_t caret=0;
    // v5
    bool natural_mode=false,natural_last=false,mutual=false;unsigned natural=0,natural_radius=3,natural_hex=0,transfer=10;uint32_t seed=1;
    size_t natural_undo=0;unsigned natural_dirty=0;
    unsigned pfilter=1,pbase=0,plist_mode=0,trait_find=0,bond_of=0,page=0;int pforce=-1,rel_slot=-1;
    unsigned new_ruler=0,new_base=0,new_color=0,trait=0,tactic=0,seat_from=0,seat_ruler=0;
    // v6
    unsigned area_mode=0,base_mode=0,base_detail=0,treasure=0,formation=1,stroke_cells=0;
    bool siege_page=false,siege_list=false;   // baseid-98
    bool near_page=false;                     // te1222-32
    bool near_edit=false;                     // siegepath1224-9 이웃 고치기 on that page
    bool near_take=false;                     // te1222-50 거점 점령 on that page, not 진군로
    unsigned near_sect=0,near_area=0;         // the open list there (0 the original's, a city = the detachments against it, NearShut none) and the place chosen in it
    unsigned near_way=0;                      // te1222-41 the one way of that bundle, 1 the first; 0 = all of them
    unsigned near_goal=0;                     // te1222-37 the 진군로 that is chosen there: the city or gate it goes to
    unsigned check_page=0;   // baseid-115·116 확인할 것: 1 소속 성 정하기, 2 같은 이름
    bool hold=false;   // baseid-91 포로: the list of forces on the 신분 page is open
    bool p_report=false,p_report_out=false;   // baseid-94 적용 결과
    bool place_page=false;unsigned place_kind=15,place_radius=2,place_home=0;
    bool place_neutral=false;   // 2026-12-21 무소속: a new town or port is made with no owner (areaneutral after the place)
    unsigned look=0;   // te1221 round 2: 0 both, 1 판정만, 2 그림만
    // te1222 the terrain page: which of the four, the tab of 모양, the drag brush, its 한 번에 and 높이 (over the water), the cell and handle of 한 칸, the pattern
    unsigned ground=0,shape_tab=0,shape=0,detail=sedit::HexCount,handle=6,pattern=0,pattern_how=0;int brush_step=100,brush_level=350,pick_how=0,slide_from=0;
    unsigned slide=0;double slide_y=0;   // what the pressed mouse moves: a slider + 1, SlideDial, SlideTurn (the arrow on the map), SlideHandle
    bool copy_fit=false,turning=false,pattern_on=false;terrain_shape::Point pattern_at{0,0},pattern_last{0,0};std::vector<unsigned> shape_like;
    // baseid-32 map menu: page 0 the place (or the ground), 1 종류, 2 수치; tool_once: 중심 옮기기 from the menu ends with the move;
    // owner_target: the next force pressed in the 거점 list becomes this base's owner
    bool menu_on=false,menu_ground=false,tool_once=false;unsigned menu_hex=0,menu_area=0,menu_page=0,owner_target=0;int menu_bx=0,menu_by=0;   // baseid-29: 거점 추가 page; home 0 = the city of the area the cells come from
    unsigned tactic_kind=0;bool tactic_base_too=false;   // traits1227-9: which tactics the lists show (all, the original's, the made ones); 「거점에서도 쓰기」
    unsigned base_tactic=0;   // map1224-50: the base whose 전법 list is open
    bool area_base_pick=false,put_pick=false,treasure_give=false,home_pick=false,treasure_trait=false;   // ui1210-36: + the 명품 개성 picker
    // v7
    bool match_open=false,match_takes=false,match_face=false,face_mirror=true;unsigned match_with=0,face_tool=0;
    unsigned form_over=0,form_of=0;bool form_big=false,form_told=false,form_sea=false;int form_col=0;unsigned pair_a=0,pair_d=0,form_give=0,form_place=0,form_to=0;   // edui1228 진형 (scenario_editor_form_screen.inl): the page that lies over the right half, the large 상성 table, its filters, its first column   // traits1227-2: the 상성 page of m.formation, seen from the one who is hit, the formation it is about
    unsigned geo=0;bool geo_pick=false;unsigned province_city=0;   // province_city: the city whose 주 is being chosen (baseid-104)
   
    // v8 거점 상세 lower part (0 무장, 1 지역) and the chosen area
    unsigned base_lower=0,base_area=0;
    // map1224-5 (user 2026-12-24 「본성의 주변거점도 산출량이라는 값이 없는건가? … 조절 할 수 있으면 조절할 수 있게」): the city's numbers are its own area's (0) or the
    // sum of all its areas (1); the area card shows the neighbours (0) or what the area brings in (1)
    unsigned yield_all=0,area_tab=0;
    // v8 (user 2026-12-03 「여러명 선택해서 한번에 넣을 수 있게」「정책도 리스트 하나 띄워서」): officers chosen in the 무장 넣기 list
    // (kept while the search text changes) and the policy list of the 진형·정책 page
    std::vector<unsigned> put_sel;bool policy_pick=false;
    // v9 세력 색·외교 (force_mode 4): the other force of the diplomacy steppers, the RGB text and when it was last applied
    unsigned diplo_other=0;std::wstring color_text;ULONGLONG color_applied_at=0;
    // v11 군단 편제 (force_mode 2): the chosen corps slot and the open picker (1 new corps leader, 2 new leader, 3 base to put in)
    unsigned corps_sel=0,corps_pick=0,corps_new_base=0;   // local388: 4 = the leader of a new corps at corps_new_base
    bool post_pick=false;   // v11 관직 list of the 신분 page
    bool post_fx=false,post_fx_trait=false;unsigned post_fx_post=0;
    unsigned num_open=0,num_open_about=0;   // edui1227: the number + 1 that shows its − and +
    unsigned num_arg=0,num_about=0,text_about=0;   // v12 the stepper whose number box is being typed in, and (baseid-125) what it and the text box are about
    unsigned face_slot=0;   // local403: the list portrait (1..3) whose officer is being chosen on the 정보 tab
    unsigned form_shape=0;   // troops1227: the formation whose 부대 모양 is being chosen
    int trait_pick_field=-1,tactic_pick_field=-1;   // local409: open picker field in TabTrait / TabTactic (-1 = none)
    // local405 (user 2026-12-06 「무장탭은 지금 UI 옆에 가로로 한개 띄워서 … 최소화 시키면 지금과 같은 모양」, 「여러개 선택해서 성으로 드래그하면
    // 그 성이나 관문에 넣을 수 있었으면」, 「성을 클릭하면 이제 거점상세도 나오고 무장탭도 열리는거지」): dock = the 무장 tab drawn as a second
    // panel beside the main one (the main panel then shows any other tab); drag_sel = officers chosen with Shift+click in the officer
    // list; drag_on / drag_person = a row pressed and not released yet (released over the map = put the chosen officers there).
    // local406 (user 2026-12-06 「그냥 무장탭 자체를 지금처럼 따로 만들어주고 메인 UI에서 무장탭을 빼자」, 「무장넣기 버튼 만들어서 무장넣기 버튼 누르면
    // 쉬프트 안눌러도 여러명 선택되고」): the 무장 panel always stands beside the main one (dock = shown; 접기 hides it, the header's
    // 「무장 ▶」 shows it again); put_mode = 「무장 넣기」: a plain click chooses / unchooses, dragging puts the chosen ones into a base.
    // local407 (user 2026-12-06 「통솔,무력,지력,정치,매력 각각 스탯별로 하한 상한 정해서 검색하기」, 「상성 기준값 넣고 +- 몇으로 검색」): the 무장
    // list keeps officers whose five stats lie in [stat_lo, stat_hi] and, with compat_base >= 0, whose 상성 is within compat_range of it
    // (상성 is a ring 0..149). bar_drag = list + 1 whose scroll bar follows the mouse.
    // stat_on: the stat is a condition (× takes it out); filter_or: any condition passes (else all must).
    // local408 (「이름 신분 통솔 무력 지력 매력 거기 무장 정렬기준을 오름차순 내림차순으로」): psort 0 이름, 1 신분, 2..6 통무지정매.
    unsigned psort=0;bool pdesc=false;
    int stat_lo[5]={0,0,0,0,0},stat_hi[5]={200,200,200,200,200},compat_base=-1,compat_range=10;unsigned bar_drag=0;bool stat_on[5]={},filter_or=false;
    bool dock=true,put_mode=false,drag_on=false,drag_shift=false,drag_put=false;bool home=false,hits=false;unsigned drag_from=0;int prev_tab=TabBase;unsigned drag_person=0;std::vector<unsigned> drag_sel;
    // baseid-71 the new screen: 전체 무장 page, 자료 list open, the mode 닫기 goes back to, 떼어내기, a stroke that grows / cuts the area, the 높이 page,
    // numbers beside the names (chip_edit = base << 8 | field, plus 1: being typed), the bases chosen for one value, 막다른 관문 list
    unsigned place_sel=0;   // edui1227: the town or port whose card is open on the 무장 page (base_detail = 0 then)
    bool people_all=false,more_on=false,cut=false,grow_stroke=false,issues_on=false,issues_save=false,issues_new=false;
    unsigned year_ask=0;   // map1224-18: the shown start year that waits for an answer in the middle of the screen
    unsigned search=0,scenic=0,hide=0,sbook=0,sbook_at=0;bool hide_all=false;
    // map1225-6 보물: all kinds at once; the base whose officers can take the open treasure (hide_to) or whose treasures are shown (held_at), the area whose things are listed,
    // the cell + 1 a chosen thing goes to (put_here), the officer whose treasures are chosen; carry: a mark or a row pressed and not let go yet (hot, arg: which one)
    bool search_all=true;unsigned hide_to=0,held_at=0,found_area=0,put_here=0,item_pick=0;struct Carry {bool on=false;unsigned kind=0,id=0,at=0,hot=0,arg=0;int value=0;} carry;
    struct Grab {unsigned kind=0,id=0,from=0,hot=0,arg=0,about=0;} grab;   // edui1227 (scenario_editor_drag.inl): a flag, a 개성, a 전법 or a 명품 of the card in the hand; from: whose it is
    unsigned land=0,land_at=0;bool t_hidden=false;   // the land chosen by its name: the kind + 1 and which of the five places; 명품 of 집중 편집: only what is hidden   // map1224-85 탐색: the kind, the open 명승지 / 명품 / 전법서 (and which of its five places), the list of what could be hidden too
    int back_tab=TabBase;unsigned chip_edit=0;std::vector<unsigned> chip_sel;
    // baseid-79 집중 편집 (scenario_editor_table.inl): the page is on, 능력/개성/전법/성향 columns, the sorted column, the chosen officers (t_on by number), the
    // row a Shift press counts from, a press that drags over rows (row + 1), the list open in the panel (a person field or PickWhat), the cell
    // being typed in (officer << 8 | column, plus 1), the number for several officers
    bool table=false,t_desc=false,t_only=false,t_filters=false,t_drag_off=false,link_drag=false;ULONGLONG kill_armed=0;unsigned kill_for=0;   // kill_for: the choice the question was asked for (t_sel_serial)

    unsigned t_view=0,t_sort=~0u,t_count=0,t_anchor=0,t_drag=0,t_field=0,t_cell=0,t_trait=0,t_base=0,t_item=0,t_sel_serial=0,t_kind=0,put_as=0,p_kinds=(1u<<sedit::PresetKinds)-1,c_kind=0;uint64_t c_sel=0;std::wstring p_name,p_file;bool p_other=false;ULONGLONG p_armed=0;int t_amount=5;std::vector<uint8_t> t_on;
    unsigned t_show=0,t_place=0;long long t_put=10000;   // edui1227 성·관문·항구 (scenario_editor_places_table.inl): the kind that is shown, the number for several places and its value
    // v12 관직 효과 page of the 개성 tab: the post whose trait is being chosen
    // te1223: 「자세히」, the list a new trait / tactic / officer starts from (CopyWhat), the icon list of a tactic, 인물 (0 이름·얼굴, 1 목소리·열전), the face board
    // map1224-20..23 (scenario_editor_force_page.inl): one force is open, the kinds shown in the list, the open picker of a page, the page 「뒤로」 goes to
    // edui1227-1 (scenario_editor_person_card.inl): the list open on the card (CardPick), the officer just made, and what is chosen for one who is not made yet
    unsigned see=0;int see_force=-1;unsigned card_pick=0,made=0,mk_from=0,mk_force=0,mk_city=0;bool mk_chosen=false;std::wstring mk_name[3];
    bool force_open=false,study_books=false;unsigned force_kind=0,force_pick=0,kingdom=0,policy=0,policy_fx=0,book=0,way=1;int force_back=0;bool policy_list=false;
    bool full_page=false,look_pick=false,face_pick=false;unsigned look_part=0,pic=0;bool shelf_open=false;std::wstring shelf_from;unsigned copy_pick=0,id_page=0,face_kind=0,drop_for=0,voice_pick=0,voice_kind=0;ULONGLONG drop_armed=0;
    // map1225-4 (scenario_editor_make.inl): what is being made for whom; give = the thing (AboutKind) whose list of officers is open, give_full = the officer without an empty slot
    Make make;unsigned give=0,give_full=0;bool give_held=false;
};
enum CopyWhat:unsigned {CopyNone=0,CopyNewTrait,CopyOntoTrait,CopyNewTactic,CopyOntoTactic,CopyNewPerson,CopyGuests};
static Model m;
constexpr unsigned SlideDial=100,SlideTurn=101,SlideHandle=102,SlidePhoto=103,SlideWall=104,SlidePenta=105,SlideYears=106,SlideArg=0x310;static double dial_x,dial_y;   // te1222
// v8 (「시나리오 UI를 좌 우로 옮길 수 있는 버튼 … 맵 끝에 붙은 지형도 수정」): the panel stands at the right edge while true. Kept for the
// whole game process (a new session opens on the side the last one used).
static bool panel_right;
static int scroll[ListCount],reveal[ListCount];
static std::wstring search[ListCount];      // search text of each list (live while its field has the focus)
static std::vector<int> row_values[ListCount];
static unsigned rev=1,map_rev=0,people_epoch=0;   // people_epoch: reset() makes the cached officer rows stale
static bool broken,started,map_down,want_exit,services_tried,services_ok,have_raster;
static ULONGLONG started_at;
static unsigned last_hex=sedit::HexCount;
static std::wstring base_title;
static unsigned hover_logs,press_logs,hide_logs,raster_logs;
static uint32_t last_raw=~0u,last_filtered=~0u;
// Original strategy-screen parts hidden while the panel stands: the left menu CUserStrategyLayout (player state +0x478) and the members of
// CGameLayout (CGameState +0x480) that the original game-UI toggle 453370 switches with vt+0xC8 (= 876580 on UI objects): +0x178 ruler
// panel (portrait, 명령서, 진행), +0x180, +0x188, +0x190 기록 창, +0x1D0 / +0x1D8 창 전환 버튼, +0x1E0 조언 창, +0x1F0, and +0x198 = the map
// terrain info box (layout 00_82_12_sum_chikei, 4452B0), which the toggle switches with 923C60(obj, 1 = suppressed: +0x184). Their owners
// keep using the objects every frame, so they are only hidden, never freed; the original may show one again, so this runs every frame.
// Only a fault shows them again (after the leave they are freed with the game state).
struct Part {Obj obj=nullptr;bool hidden=false;};
constexpr unsigned PartCount=10,TerrainBox=9;
static Part parts[PartCount];
// Signature of everything the raster shows: no padding (8-byte members first), compared with memcmp.
struct Sig {uint64_t hover;ULONGLONG message;unsigned rev,hex,dirty,undo,ops,comp,flags,focus;int bw,bh;unsigned map_rev,zero;};   // local406 map_rev: brush strokes; zero keeps 64 bytes without padding
static_assert(sizeof(Sig)==64,"Sig has no padding");
static Sig last_sig;
// local471: while a text field has the focus the game gets no key (Layout's keyboard block, one state shared with Convenience; it moved
// the old v6 held-key hook 3F6704 out of this DLL). Called every frame and when the panel or the session ends.
static void sync_key_block(bool on) {
    static bool last=false;
    if(on==last || !layout || layout->size<offsetof(San14LayoutApiV1,input_block)+sizeof(void *) || !layout->input_block)return;
    last=on;layout->input_block("editor",on?1:0);
}
static void drop_focus() {if(InterlockedExchange(&text_focus,0))InterlockedExchange(&ime_detach_pending,1);m.text_field=TfNone;}
static void hide_screen();   // scenario_editor_screen.inl
static void reset() {
    hide_screen();InterlockedExchange(&over_surface,-1);
    m=Model();ground_edit::unpick();
    for(unsigned i=0;i<ListCount;++i) {scroll[i]=0;reveal[i]=NoReveal;row_values[i].clear();search[i].clear();}
    rev=1;++people_epoch;broken=started=map_down=want_exit=have_raster=false;started_at=0;last_hex=sedit::HexCount;base_title.clear();
    hover_logs=press_logs=hide_logs=raster_logs=0;last_raw=last_filtered=~0u;
    for(Part &p:parts)p=Part();
    last_sig=Sig{};
    AcquireSRWLockExclusive(&lock);hots.clear();events.clear();pixels.clear();pix_rev=0;ime_comp.clear();badge_pixels.clear();badge_rev=0;ReleaseSRWLockExclusive(&lock);
    AcquireSRWLockExclusive(&lock);menu_rev=0;menu_hots.clear();ReleaseSRWLockExclusive(&lock);
    InterlockedExchange(&over_menu,0);
    InterlockedExchange(&shown,0);InterlockedExchange64(&alive_until,0);InterlockedExchange64(&hover_key,0);InterlockedExchange(&over_panel,0);
    drop_focus();
}
static bool lines_ours;   // baseid-33: the neighbour lines (key 4) are on because 인접선 needs them
static void release(void *next) {   // player-state leave, before the original leave (the hidden parts are freed with the screen)
    (void)next;
    if(lines_ours) {lines_ours=false;link_lines(0);}
    if(map_down)end_stroke();
    reset();
    InterlockedExchange(&mouse_filter::wheel_block,0);InterlockedExchange(&mouse_filter::key_block,0);
}
// ---- names
static std::wstring wide_name(const uint8_t *p,unsigned max_chars) {
    std::wstring s;const wchar_t *w=reinterpret_cast<const wchar_t *>(p);
    for(unsigned i=0;i<max_chars && w[i];++i)s+=w[i];
    return s;
}
static std::wstring person_name_of(const uint8_t *p) {
    if(!p)return L"?";
    return wide_name(p+sedit::off::PersonSurname,7)+wide_name(p+sedit::off::PersonGiven,7);
}
static std::wstring person_name(const sedit::World &w,unsigned number) {return person_name_of(sedit::person_num(w,number));}
// baseid-46: a city its tribe holds goes with every officer of the tribe, so the button asks for a second press.
static bool tribe_sure(const sedit::World &w,unsigned area,ULONGLONG now) {
    const unsigned b=area_place_base(w,area);
    if(!sedit::tribe_city(b) || !sedit::tribe_force_number(sedit::base_force(w,b)))return true;
    if(now<m.tribe_armed && m.tribe_armed_for==area) {m.tribe_armed=0;return true;}
    m.tribe_armed=now+4000;m.tribe_armed_for=area;
    session::say(L"한 번 더 누르면 이 이민족의 무장이 모두 사망하고 이민족 성이 없어집니다. 이민족이 아닌 무장은 재야가 됩니다.");
    return false;
}
// edui1228-30: the last city of a force goes with the force, on the second press.
static std::wstring force_name(const sedit::World &w,unsigned f);
static bool falls_with(const sedit::World &w,unsigned b) {const unsigned f=b && sedit::city_number(b)?sedit::base_force(w,b):0u;return f && !(sedit::tribe_city(b) && sedit::tribe_force_number(f)) && sedit::cities_of(w,f)<2;}
static bool fall_sure(const sedit::World &w,unsigned area,ULONGLONG now) {
    const unsigned b=area_place_base(w,area);if(!falls_with(w,b))return true;
    if(now<m.tribe_armed && m.tribe_armed_for==area) {m.tribe_armed=0;return true;}
    m.tribe_armed=now+4000;m.tribe_armed_for=area;
    session::say(L"「"+force_name(w,sedit::base_force(w,b))+L"」의 마지막 성입니다. 한 번 더 누르면 세력이 멸망하고 성이 없어집니다. 무장은 재야가 됩니다.");
    return false;
}
static std::wstring hidden_news(const sedit::World &w,unsigned area) {   // before a removal: what is hidden there goes to the ground that takes it
    unsigned n=0;for(unsigned t=1;t<=sedit::MaxTreasure;++t)if(uint8_t *o=sedit::treasure_at(w,t))n+=sedit::field<uint8_t>(o,sedit::off::TreasureState)==2 && sedit::field<uint16_t>(o,sedit::off::TreasureLocation)==area;
    return n?L" 숨은 명품 "+std::to_wstring(n)+L"개는 이웃 땅으로 옮겼습니다.":L"";
}
static bool tribe_force(int f) {return f>=static_cast<int>(sedit::FirstTribeForce) && f<=static_cast<int>(sedit::LastTribeForce);}
static std::wstring base_name(const sedit::World &w,unsigned b) {
    uint8_t *o=sedit::base_at(w,b);
    return o?wide_name(o+sedit::off::BaseName,sedit::city_number(b)?4:8):std::wstring(L"거점 ")+std::to_wstring(b);
}
static std::wstring force_name(const sedit::World &w,unsigned f) {
    if(!f)return L"공백";
    if(!sedit::force_alive(w,f))return L"세력 "+std::to_wstring(f);
    uint8_t *ruler=sedit::force_ruler(w,f);   // v5: by officer number (a slot index gave 「?군」 for tribes and 100 others)
    if(!ruler)return L"세력 "+std::to_wstring(f);
    return person_name_of(ruler)+(tribe_force(static_cast<int>(f))?L"":L"군");
}
// 개성 / 전법 names: inline UTF-16 at +0x10 of the data objects (world +0x7DD18 / +0x774D0, 8 bytes per id).
static std::wstring table_name(const sedit::World &w,unsigned table,unsigned id,unsigned max_id) {
    if(!id || id>max_id)return L"";
    uint8_t *o=sedit::entry(w,table,id);if(!o)return L"";
    const wchar_t *n=reinterpret_cast<const wchar_t *>(o+0x10);
    size_t len=0;while(len<24 && n[len])++len;
    return std::wstring(n,len);
}
static std::wstring slot_name(const sedit::World &w,unsigned field,unsigned value) {
    if(!value)return L"";
    std::wstring n=field>=sedit::FieldTactic?table_name(w,sedit::off::TacticTable,value,sedit::last_tactic()):table_name(w,sedit::off::TraitTable,value,sedit::last_trait());
    return n.empty()?L"#"+std::to_wstring(value):n;
}
static const wchar_t *status_word(unsigned st) {
    static const wchar_t *const words[10]={L"없음",L"군주",L"도독",L"태수",L"일반",L"재야",L"포로",L"미등장",L"등장 대기",L"사망"};   // v6: 8 = 등장 대기
    return st<10?words[st]:L"";
}
static std::wstring shown_name() {
    if(session::name_edited)return session::edit_name;
    return session::title.empty()?base_title:session::title;
}
static std::wstring height_text(int v) {return v>0?L"+"+std::to_wstring(v):std::to_wstring(v);}   // v10
static std::wstring hover_text(const sedit::World &w,unsigned hex) {
    uint8_t *h=sedit::hex_at(w,hex);if(!h)return L"";
    const unsigned area=sedit::field<uint16_t>(h,sedit::off::HexArea),home=base_pick(hex);   // local379: what a base click picks
    std::wstring s=L"칸 "+std::to_wstring(hex%sedit::MapSide)+L","+std::to_wstring(hex/sedit::MapSide)+L"   "+sedit::terrain_info(sedit::field<uint8_t>(h,sedit::off::HexTerrain)).name;
    if(const int ht=cell_height(hex))s+=L" "+height_text(ht);   // v10: the cell's own height
    if(area)s+=L"   영역 "+std::to_wstring(area);
    if(home)s+=L"   "+base_name(w,home)+L" ("+force_name(w,sedit::base_force(w,home))+L")";
    return s;
}
// ---- IME (window procedure thread only). The game window may run without an input context; the name field associates the default one
// while it has the focus and gives the window its own association back afterwards.
namespace ime {
using GetFn=HIMC(WINAPI *)(HWND);using ReleaseFn=BOOL(WINAPI *)(HWND,HIMC);using StringFn=LONG(WINAPI *)(HIMC,DWORD,LPVOID,DWORD);
using AssocFn=HIMC(WINAPI *)(HWND,HIMC);using AssocExFn=BOOL(WINAPI *)(HWND,HIMC,DWORD);
static GetFn get;static ReleaseFn put;static StringFn string;static AssocFn assoc;static AssocExFn assoc_ex;
static bool tried,ready,attached;
static HIMC prior;
static HWND window;
static bool load() {
    if(tried)return ready;
    tried=true;
    HMODULE dll=GetModuleHandleW(L"imm32.dll");
    if(!dll)dll=LoadLibraryExW(L"imm32.dll",nullptr,LOAD_LIBRARY_SEARCH_SYSTEM32);
    if(dll) {
        get=reinterpret_cast<GetFn>(GetProcAddress(dll,"ImmGetContext"));put=reinterpret_cast<ReleaseFn>(GetProcAddress(dll,"ImmReleaseContext"));
        string=reinterpret_cast<StringFn>(GetProcAddress(dll,"ImmGetCompositionStringW"));assoc=reinterpret_cast<AssocFn>(GetProcAddress(dll,"ImmAssociateContext"));
        assoc_ex=reinterpret_cast<AssocExFn>(GetProcAddress(dll,"ImmAssociateContextEx"));
    }
    ready=get && put && string && assoc && assoc_ex;
    return ready;
}
static void attach(HWND hwnd) {
    if(attached || !load())return;
    prior=assoc(hwnd,nullptr);assoc_ex(hwnd,nullptr,IACE_DEFAULT);
    window=hwnd;attached=true;
}
static void detach() {
    if(!attached)return;
    assoc(window,prior);attached=false;prior=nullptr;
}
static std::wstring read(HWND hwnd,DWORD kind) {
    std::wstring s;
    if(!ready)return s;
    HIMC c=get(hwnd);if(!c)return s;
    const LONG bytes=string(c,kind,nullptr,0);
    if(bytes>0 && bytes<512) {s.resize(static_cast<size_t>(bytes)/2);string(c,kind,&s[0],static_cast<DWORD>(bytes));}
    put(hwnd,c);
    return s;
}
}
static bool chip_at(int bx,int by,HotRect &spot,unsigned &key);   // scenario_editor_overlay.inl; the caller holds the lock
// ---- window procedure (game window thread): hit test, events, focus
struct Hit {bool in;unsigned id,arg;bool menu=false;LONG surface=-1;unsigned about=0;};
static wchar_t expect_char;
// audit1226-31: Ctrl+V is the press on 「붙여넣기」, so it does something where that button (or the one that leads to it) stands and nowhere else.
static bool paste_spot(unsigned &about) {
    bool found=false;const auto look=[&](const std::vector<HotRect> &v) {for(const HotRect &r:v)if(!found && r.id==HAct && (r.arg==ActPicPaste || r.arg==ActPicNew || r.arg==ActPicOther)) {about=r.about;found=true;}};
    AcquireSRWLockShared(&lock);if(pix_rev && !panel_off)look(hots);for(const Surface &f:surfaces)if(f.rev)look(f.hots);ReleaseSRWLockShared(&lock);return found;
}
static Hit hit_test(POINT c,const RECT &rc) {
    Hit h{false,HNone,0,false};
    AcquireSRWLockShared(&lock);
    if(pix_rev && pix_w>0 && pix_h>0 && rc.right>0 && rc.bottom>0 && buffer_w>0 && buffer_h>0) {
        const int bx=MulDiv(c.x,buffer_w,rc.right),by=MulDiv(c.y,buffer_h,rc.bottom);
        InterlockedExchange(&cursor_bx,bx);InterlockedExchange(&cursor_by,by);
        if(menu_rev && bx>=menu_x && by>=menu_y && bx<menu_x+menu_w && by<menu_y+menu_h) {   // baseid-32: the map menu lies over everything
            h.in=true;
            for(size_t i=menu_hots.size();i-->0;) {
                const HotRect &r=menu_hots[i];
                if(bx-menu_x>=r.x0 && bx-menu_x<r.x1 && by-menu_y>=r.y0 && by-menu_y<r.y1) {h.id=r.id;h.arg=r.arg;h.about=r.about;break;}
            }
            ReleaseSRWLockShared(&lock);
            return Hit{true,h.id,h.arg,true,-1,h.about};
        }
        for(size_t k=SurfCount;k-->0;) {   // baseid-71: the later ones lie above
            const Surface &f=surfaces[k];if(!f.rev || bx<f.x || by<f.y || bx>=f.x+f.w || by>=f.y+f.h)continue;
            h.in=true;h.surface=static_cast<LONG>(k);
            for(size_t i=f.hots.size();i-->0;) {
                const HotRect &r=f.hots[i];
                if(bx-f.x>=r.x0 && bx-f.x<r.x1 && by-f.y>=r.y0 && by-f.y<r.y1) {h.id=r.id;h.arg=r.arg;h.about=r.about;break;}
            }
            ReleaseSRWLockShared(&lock);
            return h;
        }
        const int rx=bx-pix_x,ry=by-pix_y;
        if(rx>=0 && ry>=0 && rx<pix_w && ry<pix_h && !panel_off) {
            h.in=true;
            for(size_t i=hots.size();i-->0;) {
                const HotRect &r=hots[i];
                if(rx>=r.x0 && rx<r.x1 && ry>=r.y0 && ry<r.y1) {h.id=r.id;h.arg=r.arg;h.about=r.about;break;}
            }
        }
        else {HotRect r{0,0,0,0,HNone,0};unsigned key=0;if(chip_at(bx,by,r,key)) {h.in=true;h.surface=OverChip;h.id=r.id;h.arg=r.arg;h.about=r.about;InterlockedExchange(&over_chip,static_cast<LONG>(key));}}   // baseid-71: something that lies on the map
    }
    ReleaseSRWLockShared(&lock);
    return h;
}
static void push(unsigned kind,unsigned id=0,unsigned arg=0,int value=0,bool shift=false,unsigned about=0) {
    AcquireSRWLockExclusive(&lock);
    if(events.size()<96)events.push_back(Event{kind,id,arg,value,shift,GetCurrentThreadId(),about});
    ReleaseSRWLockExclusive(&lock);
}
static void set_comp(const std::wstring &text) {AcquireSRWLockExclusive(&lock);ime_comp=text;ReleaseSRWLockExclusive(&lock);}
static void focus_on(HWND hwnd) {ime::attach(hwnd);expect_char=0;InterlockedExchange(&text_focus,1);set_comp(L"");}
static void focus_off() {ime::detach();InterlockedExchange(&text_focus,0);set_comp(L"");}
static wchar_t translate_key(WPARAM vk,LPARAM lp) {   // the game's message loop may not translate keys: the editor makes the character itself
    BYTE keys[256];if(!GetKeyboardState(keys))return 0;
    wchar_t out[4]={};
    const int n=ToUnicode(static_cast<UINT>(vk),static_cast<UINT>((lp>>16)&255),keys,out,4,4);   // flag 4: the keyboard state stays as it is
    return n==1 && out[0]>=32 && out[0]!=127?out[0]:0;
}
static int window_inner(HWND hwnd,unsigned message,WPARAM wp,LPARAM lp) {
    switch(message) {
    case WM_MOUSEMOVE:case WM_LBUTTONDOWN:case WM_LBUTTONDBLCLK:case WM_LBUTTONUP:
    case WM_RBUTTONDOWN:case WM_RBUTTONDBLCLK:case WM_RBUTTONUP:case WM_MOUSEWHEEL: {
        POINT c{static_cast<short>(LOWORD(lp)),static_cast<short>(HIWORD(lp))};
        if(message==WM_MOUSEWHEEL)ScreenToClient(hwnd,&c);
        RECT rc{};GetClientRect(hwnd,&rc);
        const Hit h=hit_test(c,rc);
        InterlockedExchange(&over_panel,h.in?1:0);InterlockedExchange(&over_menu,h.menu?1:0);
        InterlockedExchange(&over_surface,h.surface);
        // baseid-32: a right click on the map (pressed and let go at one place) asks for the menu. The game does not see that button (mouse_filter)
        // until the cursor is dragged: a drag stays the game's.
        static POINT right_from;static bool right_down;
        if(message==WM_RBUTTONDOWN || message==WM_RBUTTONDBLCLK) {right_from=c;right_down=!h.in;InterlockedExchange(&mouse_filter::right_pass,0);return 1;}
        if(message==WM_MOUSEMOVE && right_down) {
            if(!(wp&MK_RBUTTON)) {right_down=false;InterlockedExchange(&mouse_filter::right_pass,0);}
            else if(std::abs(c.x-right_from.x)+std::abs(c.y-right_from.y)>8)InterlockedExchange(&mouse_filter::right_pass,1);
        }
        if(message==WM_RBUTTONUP) {
            const bool click=right_down && !h.in && !InterlockedExchange(&mouse_filter::right_pass,0);right_down=false;
            if(click) {
                if(InterlockedCompareExchange(&text_focus,0,0)) {focus_off();push(EvNameCommit);}
                push(EvMapMenu,static_cast<unsigned>(InterlockedCompareExchange(&cursor_bx,0,0)),static_cast<unsigned>(InterlockedCompareExchange(&cursor_by,0,0)));
            }
            return 1;
        }
        if(message==WM_MOUSEMOVE) {
            const LONG64 key=h.in?static_cast<LONG64>((static_cast<uint64_t>(h.id)<<32)|h.arg):0;
            InterlockedExchange64(&hover_key,key);
            return 0;   // the game keeps the cursor (its map cell under the cursor)
        }
        if(message==WM_LBUTTONDOWN || message==WM_LBUTTONDBLCLK) {
            if(InterlockedCompareExchange(&text_focus,0,0) && !(h.in && (h.id==HName || h.id==HKey || h.id==HChip || h.id==HNumCell))) {focus_off();push(EvNameCommit);}   // local408 HKey: the number pad
            if(h.in) {
                const bool shift=key_down(VK_SHIFT);
                if((h.id==HName || ((h.id==HChip || (h.id==HNumCell && !key_down(VK_CONTROL))) && !shift)) && !InterlockedCompareExchange(&text_focus,0,0))focus_on(hwnd);
                push(EvPress,h.id,h.arg,h.menu?1:h.surface<0?0:2+static_cast<int>(h.surface),shift,h.about);   // value: 0 the panel, 1 the map menu, 2 + surface
            } else push(EvMapPress);
            return 1;
        }
        if(message==WM_LBUTTONUP) {push(EvRelease,h.id,h.arg,h.in && h.surface!=OverChip?1:0,false,h.about);return 1;}   // local405: value = released over the panel (a dragged officer row)
        if(message==WM_MOUSEWHEEL) {
            if(!h.in)return 0;   // over the map the wheel stays with the original camera
            push(EvWheel,h.id,h.arg,static_cast<int>(GET_WHEEL_DELTA_WPARAM(wp)),key_down(VK_SHIFT),h.about);
            return 1;
        }
        return h.in?1:0;   // right button: the panel keeps it, the map gives it to the game
    }
    case WM_KEYDOWN:case WM_KEYUP: {
        const bool focus=InterlockedCompareExchange(&text_focus,0,0)!=0;
        if(wp==VK_ESCAPE) {
            if(message==WM_KEYDOWN && !(lp&(1<<30))) {
                if(focus) {focus_off();push(EvNameCancel);} else push(EvKey,VK_ESCAPE);
            }
            return 1;
        }
        if(!focus && new_ui && wp=='F' && message==WM_KEYDOWN && !(lp&(1<<30)) && key_down(VK_CONTROL)) {focus_on(hwnd);push(EvKey,'F');return 1;}   // baseid-87 Ctrl+F = 찾기
        if(!focus && new_ui && wp=='Z' && message==WM_KEYDOWN && !(lp&(1<<30)) && key_down(VK_CONTROL)) {push(EvKey,'Z');return 1;}   // baseid-78 Ctrl+Z = 되돌리기
        if(!focus && new_ui && wp=='V' && message==WM_KEYDOWN && !(lp&(1<<30)) && key_down(VK_CONTROL)) {unsigned about=0;if(paste_spot(about)) {push(EvPress,HAct,ActPicPaste,0,false,about);return 1;}}   // audit1226-31 Ctrl+V = 붙여넣기
        if(!focus && (wp==VK_UP || wp==VK_DOWN) && InterlockedCompareExchange(&arrows_on,0,0)) {if(message==WM_KEYDOWN)push(EvKey,static_cast<unsigned>(wp));return 1;}   // baseid-85
        if(focus && message==WM_KEYDOWN && (wp==VK_TAB || wp==VK_UP || wp==VK_DOWN)) {push(EvKey,static_cast<unsigned>(wp),0,0,key_down(VK_SHIFT));return 1;}   // baseid-79: the next cell
        if(!focus)return 0;
        if(message==WM_KEYDOWN) {
            if(wp==VK_RETURN) {focus_off();push(EvNameCommit,VK_RETURN);return 1;}
            if(wp==VK_BACK || wp==VK_DELETE || wp==VK_LEFT || wp==VK_RIGHT || wp==VK_HOME || wp==VK_END) {push(EvKey,static_cast<unsigned>(wp));return 1;}
            if(wp!=VK_PROCESSKEY)if(const wchar_t ch=translate_key(wp,lp)) {push(EvChar,ch);expect_char=ch;InterlockedIncrement(&key_chars);}
        }
        return 1;
    }
    case WM_CHAR: {
        if(!InterlockedCompareExchange(&text_focus,0,0))return 0;
        const wchar_t ch=static_cast<wchar_t>(wp);
        if(ch==expect_char) {expect_char=0;return 1;}   // already made from its key
        if(ch>=32 && ch!=127) {push(EvChar,ch);InterlockedIncrement(&wm_chars);}
        return 1;
    }
    case WM_IME_STARTCOMPOSITION:case WM_IME_ENDCOMPOSITION:case WM_IME_COMPOSITION:case WM_IME_CHAR:
        if(!InterlockedCompareExchange(&text_focus,0,0))return 0;
        if(message==WM_IME_COMPOSITION) {
            if(lp&GCS_RESULTSTR) {for(wchar_t ch:ime::read(hwnd,GCS_RESULTSTR))if(ch>=32)push(EvChar,ch);InterlockedIncrement(&ime_results);set_comp(L"");}
            if(lp&GCS_COMPSTR)set_comp(ime::read(hwnd,GCS_COMPSTR));
        } else if(message==WM_IME_ENDCOMPOSITION)set_comp(L"");
        return 1;   // the panel draws the composition itself (no default composition window)
    case WM_KILLFOCUS:case WM_CAPTURECHANGED:push(EvLeave);return 0;
    case WM_ACTIVATEAPP:if(!wp)push(EvLeave);return 0;
    default:return 0;
    }
}
static int window_seh(HWND hwnd,unsigned message,WPARAM wp,LPARAM lp) {
    __try {return window_inner(hwnd,message,wp,lp);}
    __except(EXCEPTION_EXECUTE_HANDLER) {InterlockedExchange(&present_fault,2);return 0;}
}
static int __cdecl window_proc(void *window,unsigned message,uintptr_t wp,intptr_t lp,void *) {
    HWND hwnd=static_cast<HWND>(window);
    if(InterlockedExchange(&ime_detach_pending,0))focus_off();
    if(!live()) {if(ime::attached)focus_off();return 0;}
    return window_seh(hwnd,message,static_cast<WPARAM>(wp),static_cast<LPARAM>(lp));
}
// ---- Present (render thread): texture upload when the pixels changed, then one region copy into the back buffer
namespace present_side {
static ID3D11Device *device;
static ID3D11DeviceContext *context;
static ID3D11Texture2D *texture;
static unsigned tex_w,tex_h,tex_rev;
static int tex_x,tex_y;
static DXGI_FORMAT tex_format=DXGI_FORMAT_UNKNOWN;
static bool bound,bind_logged,format_logged;
static std::vector<uint32_t> upload;
// v6 badge texture
static ID3D11Texture2D *btex;
static unsigned btex_w,btex_h,btex_rev;
static DXGI_FORMAT btex_format=DXGI_FORMAT_UNKNOWN;
static std::vector<uint32_t> bupload;
static ID3D11Texture2D *mtex;   // baseid-32 map menu
static unsigned mtex_w,mtex_h,mtex_rev;
static DXGI_FORMAT mtex_format=DXGI_FORMAT_UNKNOWN;
static std::vector<uint32_t> mupload;
struct SurfaceTexture {ID3D11Texture2D *t=nullptr;unsigned w=0,h=0,rev=0;DXGI_FORMAT f=DXGI_FORMAT_UNKNOWN;};   // baseid-71
static SurfaceTexture stex[SurfCount];
// Upload BGRA pixels into a texture of the back buffer format (created again when the size or format changes).
static bool upload_texture(ID3D11Texture2D *&t,unsigned &tw,unsigned &th,DXGI_FORMAT &tf,int w,int h,DXGI_FORMAT format,std::vector<uint32_t> &px,bool rgba) {
    if(!t || tw!=static_cast<unsigned>(w) || th!=static_cast<unsigned>(h) || tf!=format) {
        if(t) {t->Release();t=nullptr;}
        D3D11_TEXTURE2D_DESC td{};td.Width=static_cast<UINT>(w);td.Height=static_cast<UINT>(h);td.MipLevels=1;td.ArraySize=1;
        td.Format=format;td.SampleDesc.Count=1;td.Usage=D3D11_USAGE_DEFAULT;
        if(FAILED(device->CreateTexture2D(&td,nullptr,&t)))t=nullptr;
        tw=td.Width;th=td.Height;tf=td.Format;
    }
    if(!t)return false;
    if(rgba)for(uint32_t &p:px)p=(p&((255u<<24)|(255u<<8)))|((p&255u)<<16)|((p>>16)&255u);   // BGRA -> RGBA
    context->UpdateSubresource(t,0,nullptr,px.data(),static_cast<UINT>(w)*4,0);
    return true;
}
static void blit(ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC &bd,ID3D11Texture2D *t,unsigned tw,unsigned th,int tx,int ty) {
    const int bw=static_cast<int>(bd.Width),bh=static_cast<int>(bd.Height);
    const int left=std::max(0,-tx),top=std::max(0,-ty);
    const int right=std::min(static_cast<int>(tw),bw-tx),bottom=std::min(static_cast<int>(th),bh-ty);
    if(right<=left || bottom<=top)return;
    D3D11_BOX box{static_cast<UINT>(left),static_cast<UINT>(top),0,static_cast<UINT>(right),static_cast<UINT>(bottom),1};
    context->CopySubresourceRegion(back,0,static_cast<UINT>(tx+left),static_cast<UINT>(ty+top),0,t,0,&box);
}
}
#include "scenario_editor_overlay.inl"
// Everything the editor shows, onto the back buffer (present_side::device / context are its device's).
static void present_draw(ID3D11Texture2D *back,const D3D11_TEXTURE2D_DESC &bd,bool rgba) {
    using namespace present_side;
    if(!context || !live())return;
    int x=0,y=0,w=0,h=0;unsigned now_rev=0;bool fresh=false;
    AcquireSRWLockShared(&lock);
    x=pix_x;y=pix_y;w=pix_w;h=pix_h;now_rev=pix_rev;
    if(now_rev && (now_rev!=tex_rev || !texture || tex_format!=bd.Format) && w>0 && h>0 && pixels.size()==static_cast<size_t>(w)*static_cast<size_t>(h)) {
        upload=pixels;fresh=true;
    }
    ReleaseSRWLockShared(&lock);
    if(!now_rev) return;
    if(new_ui)map_draw::draw(back,bd,rgba);   // baseid-71: borders on the ground and numbers beside the names, under the panels
    if(fresh && upload_texture(texture,tex_w,tex_h,tex_format,w,h,bd.Format,upload,rgba)) {tex_rev=now_rev;tex_x=x;tex_y=y;}
    if(texture && tex_rev && !panel_off)blit(back,bd,texture,tex_w,tex_h,tex_x,tex_y);
    for(unsigned k=0;k<SurfCount;++k) {   // baseid-71
        SurfaceTexture &s=stex[k];int sx=0,sy=0,sw=0,sh=0;unsigned srev=0;bool snew=false;
        AcquireSRWLockShared(&lock);
        const Surface &f=surfaces[k];srev=f.rev;sx=f.x;sy=f.y;sw=f.w;sh=f.h;
        if(srev && (srev!=s.rev || !s.t || s.f!=bd.Format) && sw>0 && sh>0 && f.px.size()==static_cast<size_t>(sw)*static_cast<size_t>(sh)) {mupload=f.px;snew=true;}
        ReleaseSRWLockShared(&lock);
        if(snew && upload_texture(s.t,s.w,s.h,s.f,sw,sh,bd.Format,mupload,rgba))s.rev=srev;
        if(srev && s.t && s.rev==srev)blit(back,bd,s.t,s.w,s.h,sx,sy);
    }
    // v6 brush badge: lower right of the cursor, map side only
    int bw=0,bh=0;unsigned brev=0;bool bfresh=false;
    AcquireSRWLockShared(&lock);
    brev=badge_rev;bw=badge_w;bh=badge_h;
    if(brev && (brev!=btex_rev || !btex || btex_format!=bd.Format) && bw>0 && bh>0 && badge_pixels.size()==static_cast<size_t>(bw)*static_cast<size_t>(bh)) {
        bupload=badge_pixels;bfresh=true;
    }
    ReleaseSRWLockShared(&lock);
    if(bfresh && upload_texture(btex,btex_w,btex_h,btex_format,bw,bh,bd.Format,bupload,rgba))btex_rev=brev;
    const LONG cx=InterlockedCompareExchange(&cursor_bx,0,0),cy=InterlockedCompareExchange(&cursor_by,0,0);
    if(brev && btex && btex_rev==brev && cx>=0 && cy>=0 && (!InterlockedCompareExchange(&over_panel,0,0) || InterlockedCompareExchange(&badge_held,0,0))) {
        const int gap=static_cast<int>(bd.Height)/45,W=static_cast<int>(bd.Width),H=static_cast<int>(bd.Height);   // 24 px at 1080
        blit(back,bd,btex,btex_w,btex_h,std::max(0,std::min(static_cast<int>(cx)+gap,W-static_cast<int>(btex_w))),cy+gap+static_cast<int>(btex_h)>H?cy-gap-static_cast<int>(btex_h):cy+gap);
    }
    int mx=0,my=0,mw=0,mh=0;unsigned mrev=0;bool mfresh=false;   // baseid-32
    AcquireSRWLockShared(&lock);
    mrev=menu_rev;mx=menu_x;my=menu_y;mw=menu_w;mh=menu_h;
    if(mrev && (mrev!=mtex_rev || !mtex || mtex_format!=bd.Format) && mw>0 && mh>0 && menu_pixels.size()==static_cast<size_t>(mw)*static_cast<size_t>(mh)) {mupload=menu_pixels;mfresh=true;}
    ReleaseSRWLockShared(&lock);
    if(mfresh && upload_texture(mtex,mtex_w,mtex_h,mtex_format,mw,mh,bd.Format,mupload,rgba))mtex_rev=mrev;
    if(mrev && mtex && mtex_rev==mrev)blit(back,bd,mtex,mtex_w,mtex_h,mx,my);
}
static void present_inner(void *swap_chain) {
    using namespace present_side;
    IDXGISwapChain *chain=static_cast<IDXGISwapChain *>(swap_chain);
    DXGI_SWAP_CHAIN_DESC sd{};
    if(FAILED(chain->GetDesc(&sd)) || !sd.OutputWindow)return;
    DWORD pid=0;GetWindowThreadProcessId(sd.OutputWindow,&pid);if(pid!=GetCurrentProcessId())return;
    ID3D11Texture2D *back=nullptr;
    if(FAILED(chain->GetBuffer(0,__uuidof(ID3D11Texture2D),reinterpret_cast<void **>(&back))) || !back)return;
    D3D11_TEXTURE2D_DESC bd{};back->GetDesc(&bd);
    AcquireSRWLockExclusive(&lock);buffer_w=static_cast<int>(bd.Width);buffer_h=static_cast<int>(bd.Height);ReleaseSRWLockExclusive(&lock);
    if(!bound) {
        bound=layout->wndproc_bind(sd.OutputWindow)!=0;
        if(!bind_logged) {bind_logged=true;editor_log("scenario_editor_wndproc_bind",bound?1u:0u,0);}
        if(!bound) {InterlockedExchange(&present_fault,4);back->Release();return;}   // no window procedure: the panel could not take a click
    }
    const bool rgba=bd.Format==DXGI_FORMAT_R8G8B8A8_UNORM || bd.Format==DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    const bool bgra=bd.Format==DXGI_FORMAT_B8G8R8A8_UNORM || bd.Format==DXGI_FORMAT_B8G8R8A8_UNORM_SRGB ||
        bd.Format==DXGI_FORMAT_B8G8R8X8_UNORM || bd.Format==DXGI_FORMAT_B8G8R8X8_UNORM_SRGB;
    if((!rgba && !bgra) || bd.SampleDesc.Count!=1) {
        if(!format_logged) {format_logged=true;editor_log("scenario_editor_present_format",static_cast<unsigned>(bd.Format),bd.SampleDesc.Count);}
        InterlockedExchange(&present_fault,3);   // nothing can be drawn: the session must not keep the input
        back->Release();return;
    }
    ID3D11Device *current=nullptr;back->GetDevice(&current);
    if(!current) {back->Release();return;}
    if(device!=current) {
        if(texture) {texture->Release();texture=nullptr;}
        if(btex) {btex->Release();btex=nullptr;}
        if(mtex) {mtex->Release();mtex=nullptr;}
        mtex_rev=0;
        for(SurfaceTexture &s:stex) {if(s.t)s.t->Release();s=SurfaceTexture();}
        map_draw::release_all();
        btex_rev=0;
        if(context) {context->Release();context=nullptr;}
        if(device)device->Release();
        device=current;device->GetImmediateContext(&context);tex_rev=0;
    } else current->Release();
    present_draw(back,bd,rgba);
    back->Release();
}
static void __cdecl present(void *swap_chain,void *) {
    if(!InterlockedCompareExchange(&shown,0,0))return;
    __try {present_inner(swap_chain);}
    __except(EXCEPTION_EXECUTE_HANDLER) {InterlockedExchange(&present_fault,1);}
}
// ---- raster (edit frame): GDI into a top-down 32-bit DIB, design size 480 x 1080 scaled by min(W / 1920, H / 1080)
#ifndef SEDIT_HARNESS
static std::vector<std::wstring> font_dirs() {
    const std::wstring root=game_folder();
    return {root+L"\\AI_TacticsMod\\fonts\\",root+L"\\AI_TacticsMod\\distribution\\fonts\\"};
}
#endif
namespace gfx {
static HDC dc;
static HBITMAP bitmap;
static HGDIOBJ first_bitmap;
static uint32_t *bits;
static int width,height;
enum Face:unsigned {FTitle=0,FHead,FBody,FSmall,FNum,FTiny,FaceCount};
static HFONT faces[FaceCount];
static double face_scale,s=1,oy=0;   // oy: design offset added to every y (BodyShift while the body and the footer are drawn)
static double ox=0;   // local405: design offset added to every x position (DesignW while the docked 무장 panel is drawn)
static int X(double v) {return static_cast<int>(v*s+0.5);}
static int XP(double v) {return X(v+ox);}   // a position (X alone is a length)
static int Y(double v) {return X(v+oy);}
// v7 글꼴 (user 2026-12-03 「글꼴은 그 구글에 noto sans kr 있지 않나? 그걸로해주고 (모드에 포함되어서 배포될때 설치할수있어야함)」): Noto Sans KR
// Regular / Bold (SIL OFL 1.1) shipped in AI_TacticsMod\fonts (release package) or AI_TacticsMod\distribution\fonts (local install), added
// for this process only (FR_PRIVATE: nothing is installed into Windows). The realized face is read back; 맑은 고딕 when it is not Noto.
static const wchar_t *const Noto=L"Noto Sans KR";
static const wchar_t *face_name=Noto;
static bool fonts_tried;
static void load_fonts() {
    if(fonts_tried)return;
    fonts_tried=true;
    static const wchar_t *const files[2]={L"NotoSansKR-Regular.ttf",L"NotoSansKR-Bold.ttf"};
    const std::vector<std::wstring> dirs=font_dirs();
    for(unsigned d=0;d<dirs.size();++d) {
        unsigned found=0,added=0;
        for(const wchar_t *f:files) {
            const std::wstring path=dirs[d]+f;
            if(GetFileAttributesW(path.c_str())==INVALID_FILE_ATTRIBUTES)continue;
            ++found;
            if(AddFontResourceExW(path.c_str(),FR_PRIVATE,nullptr)>0)++added;
        }
        if(found) {editor_log("scenario_editor_font_load",d+1,found|(added<<8));return;}
    }
    editor_log("scenario_editor_font_load",0,0);
}
// v7 글자 칸 규칙 (user 2026-12-03 「UI전반적으로 한글이 너무 꽉끼어」, 「해상도 문제는 아니고 UI자체 문제야」, 「너가 시각적으로 잘 맞게 컨펌해봐」):
// a one-line text keeps its measured width inside its box and font size + 6 inside the box height, a button label keeps 8 on each side,
// a paragraph fits its box. A line that is too wide steps down one face at a time before the ellipsis (no 「지…」). Every miss is counted;
// the harness (tests/scenario_editor_panel_harness.cpp) lists them for each panel state.
enum Miss:unsigned {MissWidth=1,MissHeight,MissPad,MissPara,MissBottom};
struct FitMiss {unsigned kind,face;std::wstring text;int box_w,box_h,need_w,need_h;};
static unsigned fit_misses;
#ifdef SEDIT_HARNESS
static std::vector<FitMiss> fit_log;
static std::wstring seen_chars;   // every character drawn (glyph coverage check)
static void seen(const std::wstring &t) {for(wchar_t c:t)if(seen_chars.find(c)==std::wstring::npos)seen_chars+=c;}
#else
static void seen(const std::wstring &) {}
#endif
static void miss(unsigned kind,unsigned face,const std::wstring &t,int bw,int bh,int nw,int nh) {
    ++fit_misses;
#ifdef SEDIT_HARNESS
    fit_log.push_back(FitMiss{kind,face,t,bw,bh,nw,nh});
#else
    (void)kind;(void)face;(void)t;(void)bw;(void)bh;(void)nw;(void)nh;
#endif
}
// v7: the body ends above the cell strip (design 864 with the body shift); anything drawn lower while `bottom` is set is a miss.
static double bottom=0;
static void check_bottom(double y,double h,const std::wstring &t) {if(bottom>0 && y+h>bottom+0.5)miss(MissBottom,0,t,0,static_cast<int>(bottom),0,static_cast<int>(y+h));}
static int line() {return std::max(1,static_cast<int>(s+0.5));}
static COLORREF cr(uint32_t c) {return RGB((c>>16)&255,(c>>8)&255,c&255);}
static uint32_t mix(uint32_t a,uint32_t b,unsigned k) {   // k 0..255 from a to b
    uint32_t out=0;
    for(unsigned sh=0;sh<24;sh+=8)out|=((((a>>sh)&255)*(255-k)+((b>>sh)&255)*k)/255)<<sh;
    return out;
}
// hookret1225-9: Windows lays a paragraph out anew each time its size is asked for (1.65 ms), and a page asks for the same few hundred at every
// drawing: 50 of the 56 s of the old panel's pages in the panel harness. A size stays right as long as the faces stay, so drop_faces() forgets them.
static std::unordered_map<std::wstring,SIZE> sizes_kept;static std::wstring size_key;
template<class Ask> static SIZE kept_size(const std::wstring &t,unsigned face,int across,int down,Ask ask) {   // across -1: a single line
    size_key.assign(t);size_key+=static_cast<wchar_t>(1+face);
    for(const int v:{across,down}) {size_key+=static_cast<wchar_t>(v&0xFFFF);size_key+=static_cast<wchar_t>((v>>16)&0xFFFF);}
    if(const auto it=sizes_kept.find(size_key);it!=sizes_kept.end())return it->second;
    if(sizes_kept.size()>=8192)sizes_kept.clear();
    return sizes_kept[size_key]=ask();
}
static void drop_faces() {
    sizes_kept.clear();
    if(dc)SelectObject(dc,GetStockObject(SYSTEM_FONT));
    for(HFONT &f:faces)if(f) {DeleteObject(f);f=nullptr;}
    face_scale=0;
}
static bool ensure(int w,int h) {
    if(dc && bits && width==w && height==h)return true;
    if(!dc) {dc=CreateCompatibleDC(nullptr);if(!dc)return false;SetBkMode(dc,TRANSPARENT);}
    if(bitmap) {SelectObject(dc,first_bitmap);DeleteObject(bitmap);bitmap=nullptr;bits=nullptr;}
    BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(bi.bmiHeader);bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;
    bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    void *p=nullptr;
    bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&p,nullptr,0);
    if(!bitmap || !p) {if(bitmap)DeleteObject(bitmap);bitmap=nullptr;return false;}
    HGDIOBJ prev=SelectObject(dc,bitmap);if(!first_bitmap)first_bitmap=prev;
    bits=static_cast<uint32_t *>(p);width=w;height=h;
    return true;
}
// Face sizes in design pixels (em height): title, head (bold), body, small, number (bold), tiny.
static const int face_px[FaceCount]={26,18,16,14,16,12};
static const int face_weight[FaceCount]={700,700,400,400,700,400};
static const unsigned smaller[FaceCount]={FHead,FBody,FSmall,FTiny,FSmall,FaceCount};
static unsigned face_logs;
static void create_faces() {
    for(unsigned i=0;i<FaceCount;++i)
        faces[i]=CreateFontW(-X(face_px[i]),0,0,0,face_weight[i],0,0,0,DEFAULT_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH|FF_SWISS,face_name);
}
static void make_faces() {
    if(face_scale==s && faces[0])return;
    drop_faces();
    load_fonts();
    create_faces();
    wchar_t got[LF_FACESIZE]{};
    if(faces[FBody]) {SelectObject(dc,faces[FBody]);GetTextFaceW(dc,LF_FACESIZE,got);}
    const bool noto=wcscmp(got,Noto)==0;
    if(!noto && face_name==Noto) {drop_faces();face_name=L"맑은 고딕";create_faces();}
    if(face_logs<2) {++face_logs;editor_log("scenario_editor_font_face",noto?1u:2u,static_cast<unsigned>(X(face_px[FBody])));}
    face_scale=s;
}
// ---- baseid-88 (user 2026-12-19 「시나리오 편집기 처음 시작할때 렉 엄청 걸리는건 개선 못하는거지?」): the first panel took 6.5 s in one frame, all of
// it GDI making each letter of each size for the first time. Windows keeps the letters for the whole process, so another thread makes them
// while the scenario loads: the 2,350 syllables of KS X 1001, Latin and the signs, in the six faces of this window size.
namespace warm {
static volatile LONG state;   // 0 not yet, 1 running, 2 done
static double scale;static HDC canvas;static HBITMAP sheet;static HFONT kept[FaceCount];   // kept: the letters go with the last font of that size
static std::wstring letters() {
    std::wstring t;
    for(wchar_t c=33;c<127;++c)t+=c;
    t+=L"·「」…→←▲▼◀▶×−±「」、。　";
    for(unsigned a=0xB0;a<=0xC8;++a)for(unsigned b=0xA1;b<=0xFE;++b) {const char two[2]={static_cast<char>(a),static_cast<char>(b)};wchar_t c=0;if(MultiByteToWideChar(949,0,two,2,&c,1)==1 && c>=0xAC00)t+=c;}
    return t;
}
static unsigned draw() {   // ms
    const ULONGLONG from=now_ms();
    canvas=CreateCompatibleDC(nullptr);if(!canvas)return 0;
    BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(bi.bmiHeader);bi.bmiHeader.biWidth=2048;bi.bmiHeader.biHeight=-96;bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;
    void *bits_at=nullptr;sheet=CreateDIBSection(canvas,&bi,DIB_RGB_COLORS,&bits_at,nullptr,0);if(!sheet)return 0;
    SelectObject(canvas,sheet);SetBkMode(canvas,TRANSPARENT);
    const std::wstring t=letters();
    static const unsigned order[FaceCount]={FSmall,FBody,FTiny,FNum,FHead,FTitle};
    for(unsigned f:order) {
        kept[f]=CreateFontW(-static_cast<int>(face_px[f]*scale+0.5),0,0,0,face_weight[f],0,0,0,DEFAULT_CHARSET,OUT_TT_PRECIS,CLIP_DEFAULT_PRECIS,ANTIALIASED_QUALITY,DEFAULT_PITCH|FF_SWISS,Noto);
        if(!kept[f])continue;
        SelectObject(canvas,kept[f]);
        for(size_t i=0;i<t.size();i+=24) {const std::wstring part=t.substr(i,24);SIZE z{};GetTextExtentPoint32W(canvas,part.c_str(),static_cast<int>(part.size()),&z);TextOutW(canvas,0,0,part.c_str(),static_cast<int>(part.size()));}
        GdiFlush();
    }
    return static_cast<unsigned>(now_ms()-from);
}
static DWORD WINAPI run(void *) {
    SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
    const unsigned ms=draw();InterlockedExchange(&state,2);
    editor_log("scenario_editor_letters",ms,static_cast<unsigned>(scale*1000));return 0;
}
static void start() {   // the editor was asked for: the window in front is the game's
    if(InterlockedCompareExchange(&state,1,0))return;
    RECT r{};DWORD pid=0;HWND h=GetForegroundWindow();if(h)GetWindowThreadProcessId(h,&pid);
    if(!h || pid!=GetCurrentProcessId() || !GetClientRect(h,&r) || r.right<640 || r.bottom<360) {InterlockedExchange(&state,0);return;}
    scale=std::min(r.right/1920.0,r.bottom/1080.0);load_fonts();
    HANDLE t=CreateThread(nullptr,0,run,nullptr,0,nullptr);if(t)CloseHandle(t);else InterlockedExchange(&state,0);
}
}
static int px_of(unsigned face) {return X(face_px[face<FaceCount?face:FBody]);}
static void fill_dev(int x0,int y0,int x1,int y1,uint32_t c) {
    x0=std::max(x0,0);y0=std::max(y0,0);x1=std::min(x1,width);y1=std::min(y1,height);
    for(int y=y0;y<y1;++y) {uint32_t *row=bits+static_cast<size_t>(y)*static_cast<size_t>(width);for(int x=x0;x<x1;++x)row[x]=c;}
}
static void fill(double x,double y,double w,double h,uint32_t c) {check_bottom(y,h,L"(상자)");fill_dev(XP(x),Y(y),XP(x+w),Y(y+h),c);}
static void frame(double x,double y,double w,double h,uint32_t c,int t=1) {
    const int x0=XP(x),y0=Y(y),x1=XP(x+w),y1=Y(y+h),d=line()*t;
    fill_dev(x0,y0,x1,y0+d,c);fill_dev(x0,y1-d,x1,y1,c);fill_dev(x0,y0,x0+d,y1,c);fill_dev(x1-d,y0,x1,y1,c);
}
static void shade(double x,double y,double w,double h,uint32_t top,uint32_t low) {   // edui1227: a plate, lighter at its top
    check_bottom(y,h,L"(상자)");const int x0=XP(x),x1=XP(x+w),y0=Y(y),y1=Y(y+h);
    for(int at=y0;at<y1;++at)fill_dev(x0,at,x1,at+1,mix(top,low,y1-y0>1?static_cast<unsigned>((at-y0)*255/(y1-y0-1)):0u));
}
static void plate(double x,double y,double w,double h,uint32_t top,uint32_t low,uint32_t edge,int t=1) {shade(x,y,w,h,top,low);frame(x,y,w,h,edge,t);}
static void background() {
    for(int y=0;y<height;++y) {
        const unsigned k=height>1?static_cast<unsigned>(y*255/(height-1)):0u;
        fill_dev(0,y,width,y+1,mix(tone::Paper,tone::PaperLow,k));
    }
}
static void diamond(double cx,double cy,double r,uint32_t c) {
    const int R=X(r),x=XP(cx),y=Y(cy);
    for(int dy=-R;dy<=R;++dy) {const int half=R-std::abs(dy);fill_dev(x-half,y+dy,x+half+1,y+dy+1,c);}
}
static int text_width(const std::wstring &t,unsigned face) {
    if(t.empty())return 0;
    return kept_size(t,face,-1,0,[&] {SelectObject(dc,faces[face]);SIZE z{};GetTextExtentPoint32W(dc,t.c_str(),static_cast<int>(t.size()),&z);return z;}).cx;
}
static void text(double x,double y,double w,double h,const std::wstring &as,unsigned face,uint32_t c,UINT align=DT_LEFT) {
    if(as.empty())return;
    const std::wstring t=josa(as);
    seen(t);check_bottom(y,h,t);
    RECT r{XP(x),Y(y),XP(x+w),Y(y+h)};
    const int bw=r.right-r.left,bh=r.bottom-r.top;
    if(px_of(face)+X(6)>bh)miss(MissHeight,face,t,bw,bh,0,px_of(face)+X(6));
    unsigned f=face;int tw=text_width(t,f);
    if(tw>bw) {
        miss(MissWidth,face,t,bw,bh,tw,0);
        while(tw>bw && smaller[f]<FaceCount) {f=smaller[f];tw=text_width(t,f);}
    }
    SelectObject(dc,faces[f]);SetTextColor(dc,cr(c));
    // edui1228-33: with DT_END_ELLIPSIS Windows takes 1.2 to 5 times as long even for words that have room (short Korean: 0.3 ms against 0.06), and draws the same
    DrawTextW(dc,t.c_str(),static_cast<int>(t.size()),&r,align|DT_VCENTER|DT_SINGLELINE|(tw>bw?DT_END_ELLIPSIS:0u)|DT_NOPREFIX);
}
static constexpr UINT ParaFlags=DT_LEFT|DT_TOP|DT_WORDBREAK|DT_EDITCONTROL|DT_NOPREFIX;
static SIZE para_size(const std::wstring &t,unsigned face,int across,int down) {   // what the text takes in a box of this size
    return kept_size(t,face,across,down,[&] {
        SelectObject(dc,faces[face]);RECT need{0,0,across,down};DrawTextW(dc,t.c_str(),static_cast<int>(t.size()),&need,ParaFlags|DT_CALCRECT);
        return SIZE{need.right,need.bottom};
    });
}
static void para(double x,double y,double w,double h,const std::wstring &as,unsigned face,uint32_t c) {
    if(as.empty())return;
    const std::wstring t=josa(as);
    seen(t);check_bottom(y,h,t);
    RECT r{XP(x),Y(y),XP(x+w),Y(y+h)};
    const int bw=r.right-r.left,bh=r.bottom-r.top;const SIZE need=para_size(t,face,bw,bh);
    if(need.cy>bh || need.cx>bw)miss(MissPara,face,t,bw,bh,need.cx,need.cy);
    SelectObject(dc,faces[face]);SetTextColor(dc,cr(c));
    DrawTextW(dc,t.c_str(),static_cast<int>(t.size()),&r,ParaFlags);
}
// Height a paragraph needs at width w (design units), for layouts that stack text.
static double para_height(double w,const std::wstring &t,unsigned face) {
    return t.empty() || s<=0?0:para_size(t,face,X(w),0).cy/s;
}
}
// ---- widgets (compose only): each draws and publishes its hot rectangle
static std::vector<HotRect> fresh;
static uint64_t hover_now;
static std::wstring comp_now;
static void hot(double x,double y,double w,double h,unsigned id,unsigned arg) {fresh.push_back({gfx::XP(x),gfx::Y(y),gfx::XP(x+w),gfx::Y(y+h),id,arg,about_now});}
// baseid-125: a locked button or number answers a press with the reason (it took no press and said nothing before).
static std::vector<std::wstring> why_texts;
static const wchar_t *lock_why;   // the reason of what is drawn next when it is locked; nullptr = the general one
struct Why {const wchar_t *was;explicit Why(const wchar_t *t):was(lock_why) {lock_why=t;} ~Why() {lock_why=was;} Why(const Why &)=delete;Why &operator=(const Why &)=delete;};
static void locked(double x,double y,double w,double h,const wchar_t *reason=nullptr) {
    const std::wstring t=reason?reason:lock_why?lock_why:L"지금은 누를 수 없는 단추입니다.";
    size_t i=0;while(i<why_texts.size() && why_texts[i]!=t)++i;
    if(i==why_texts.size())why_texts.push_back(t);
    hot(x,y,w,h,HLocked,static_cast<unsigned>(i));
}
static bool hovering(unsigned id,unsigned arg) {return hover_now==((static_cast<uint64_t>(id)<<32)|arg);}
enum Style:unsigned {SPlain=0,SPrimary,SDanger,STrait,STactic,SAdd};   // edui1227: STrait, STactic = the name of a 개성 / 전법; SAdd = an empty place to put one in
// v7: a label that lacks 8 on each side at the body face uses the small face (pass FSmall for a whole row of such buttons so the
// row keeps one size); a single symbol (− + ◀ ▶ ×) needs no side padding.
#ifdef SEDIT_HARNESS
static std::vector<uint64_t> harness_chosen;   // spots drawn as the one chosen now: pressing it again may change nothing (tests/scenario_editor_press_checks.inl)
static void chosen_spot(unsigned id,unsigned arg) {harness_chosen.push_back(static_cast<uint64_t>(id)<<32|arg);}
static unsigned harness_go;   // yellow plates of the picture being drawn: one of a window (edui1227)
static void go_drawn() {++harness_go;}
#else
static void chosen_spot(unsigned,unsigned) {}
static void go_drawn() {}
#endif
constexpr double GridL=24,GridW=432,GridGap=8;   // edui1227-30: everything that is pressed stands on one grid (scenario_editor_cards.inl)
static double grid_w(unsigned n) {return (GridW-(n-1)*GridGap)/n;}
static double grid_x(unsigned n,unsigned i) {return GridL+i*(grid_w(n)+GridGap);}
static void button(double x,double y,double w,double h,const std::wstring &label,unsigned id,unsigned arg,bool enabled=true,bool selected=false,unsigned style=SPlain,unsigned face=gfx::FBody) {
    using namespace gfx;
    const bool hv=enabled && hovering(id,arg);
    uint32_t ink=style==SDanger?tone::DangerInk:tone::Ink;
    if(!enabled) {fill(x,y,w,h,tone::OffBg);frame(x,y,w,h,tone::GoldDim);ink=tone::Off;}
    else if(style==SPrimary) {if(hv) {fill(x,y,w,h,tone::GoHot);frame(x,y,w,h,tone::White,2);}else plate(x,y,w,h,tone::Go,tone::Go2,tone::GoEdge);ink=tone::GoInk;if(face==FBody)face=FNum;go_drawn();}
    else if(selected) {plate(x,y,w,h,tone::On,tone::On2,hv?tone::White:tone::OnEdge);ink=tone::OnInk;fill(x+6,y+h-4,w-12,2,tone::OnEdge);}
    else if(style==STrait || style==STactic) {const bool t=style==STrait;fill(x,y,w,h,t?tone::Trait:tone::Tactic);frame(x,y,w,h,hv?tone::White:t?tone::TraitEdge:tone::TacticEdge,hv?2:1);ink=t?tone::TraitInk:tone::TacticInk;}
    else if(style==SAdd) {fill(x,y,w,h,hv?tone::RowSel:tone::Paper);frame(x,y,w,h,hv?tone::White:tone::Muted,hv?2:1);ink=tone::Text;}
    else if(hv) {fill(x,y,w,h,tone::PlateHot);frame(x,y,w,h,tone::White,2);}
    else plate(x,y,w,h,tone::Plate,tone::Plate2,tone::PlateEdge);
    if(label.size()>1) {
        int tw=text_width(label,face);
        if(tw+X(16)>X(w) && face==FBody) {face=FSmall;tw=text_width(label,face);}
        if(tw+X(16)>X(w) && tw<=X(w-8))miss(MissPad,face,label,X(w),X(h),tw+X(16),0);   // wider ones are counted (and shrunk) by text()
    }
    text(x+4,y,w-8,h,label,face,ink,DT_CENTER);
    if(enabled)hot(x,y,w,h,id,arg);
    else locked(x,y,w,h);
    if(selected)chosen_spot(id,arg);
}
static void label(double x,double y,double w,const std::wstring &t,uint32_t c=tone::Muted) {gfx::text(x,y,w,22,t,gfx::FSmall,c);}
struct Row {std::wstring text,right,key,mark;uint32_t tint=0;int value=0;unsigned order=0,number=0;bool selected=false,dim=false,stats=false,cycle=false,head=false;uint8_t stat[5]={};bool fresh=false;uint32_t band=0;};   // fresh (edui1227): made in this sitting, band: the colour of its kind   // local407 cycle: the right column is the 신분 단추   // key: search text (default text); number: #n
static double cycle_rect[2];
struct Bar {double ty,th,thumb;int count,visible;bool on;int surf=-1;};   // surf: the picture beside the map it stands in, -1 = the panel (edui1228)
static int surface_drawn=-1;   // local407: a list's scroll track as drawn (panel design units)
static Bar bars[ListCount];
static void scroll_bar(unsigned lid,double x,double y,double h,int top,int count,int visible) {   // the game's own golden thumb on every list; x = the track, 6 wide
    using namespace gfx;const double thumb=std::min(h,std::max(28.0,h*visible/std::max(1,count))),pos=y+(h-thumb)*top/std::max(1,count-visible);
    fill(x,y,6,h,tone::Strip);fill(x-1,pos,8,thumb,tone::Gold);frame(x-1,pos,8,thumb,tone::Title);
    // local407 (「스크롤을 마우스로 클릭해서 옮길 수 있게해줘」): the whole track takes the press; the thumb then follows the mouse (bar_follow)
    hot(x-6,y,18,h,HBar,lid);bars[lid]=Bar{y+oy,h,thumb,count,visible,true,surface_drawn};
}
static uint32_t stat_tone(unsigned v) {return v>=90?tone::AccentHi:v>=70?tone::Text:tone::Muted;}
static void list_box(unsigned lid,double x,double y,double w,double h,const std::vector<Row> &rows,const wchar_t *empty=nullptr) {
    using namespace gfx;
    fill(x,y,w,h,tone::Field);frame(x,y,w,h,tone::GoldDim);
    hot(x,y,w,h,HList,lid);
    std::vector<int> &values=row_values[lid];values.clear();
    for(const Row &r:rows)values.push_back(r.value);
    const int visible=std::max(1,static_cast<int>((h-4)/RowH)),count=static_cast<int>(rows.size());
    int &top=scroll[lid];
    if(reveal[lid]!=NoReveal) {
        for(int i=0;i<count;++i)if(rows[static_cast<size_t>(i)].value==reveal[lid]) {if(i<top)top=i;else if(i>=top+visible)top=i-visible+1;break;}
        reveal[lid]=NoReveal;
    }
    top=std::max(0,std::min(top,count-visible));
    if(!count) {if(empty)para(x+14,y+12,w-28,h-24,empty,FSmall,tone::Muted);return;}
    const bool bar=count>visible;
    const double rw=w-4-(bar?12:0);
    for(int i=0;i<visible && top+i<count;++i) {
        const Row &r=rows[static_cast<size_t>(top+i)];
        const double ry=y+2+i*RowH;
        const unsigned arg=(lid<<16)|static_cast<unsigned>(top+i);
        const bool hv=hovering(HRow,arg);
        if(r.selected) {chosen_spot(HRow,arg);shade(x+2,ry,rw,RowH,tone::On,tone::On2);fill(x+2,ry,5,RowH,tone::OnEdge);}
        else if(hv)fill(x+2,ry,rw,RowH,tone::RowSel);
        else if(r.fresh)fill(x+2,ry,rw,RowH,tone::Made);
        if(r.head && !r.selected && !hv)fill(x+2,ry,rw,RowH,tone::Strip);   // te1222-41: the head of a bundle
        const uint32_t ink=r.selected?tone::OnInk:r.dim?tone::Off:r.head?tone::Title:tone::Text,soft=r.selected?tone::OnInk:tone::Muted;
        double edge=x+2+rw-8;
        if(r.stats)for(int k=4;k>=0;--k) {text(edge-32,ry,32,RowH,std::to_wstring(r.stat[k]),FSmall,r.selected?tone::OnInk:r.dim?tone::Off:stat_tone(r.stat[k]),DT_RIGHT);edge-=35;}
        if(!r.right.empty()) {   // v7: the right column takes what its text needs, up to 60 % of the row (the name keeps the rest)
            const double need=text_width(r.right,FSmall)/s+4,room=r.stats?72.0:(edge-(x+14))*0.6;
            const double rwid=std::min(room,std::max(r.stats?40.0:60.0,need));
            if(r.cycle) {   // local407: a box that turns the 신분 over (일반 → 재야 → 사망 → 일반)
                const bool chv=hovering(HCycle,arg);
                if(chv) {fill(edge-rwid-2,ry+4,rwid+4,RowH-8,tone::PlateHot);frame(edge-rwid-2,ry+4,rwid+4,RowH-8,tone::White,2);}
                else plate(edge-rwid-2,ry+4,rwid+4,RowH-8,tone::Plate,tone::Plate2,tone::PlateEdge);
                text(edge-rwid,ry,rwid,RowH,r.right,FSmall,tone::Ink,DT_CENTER);
            } else text(edge-rwid,ry,rwid,RowH,r.right,FSmall,r.selected?soft:r.dim?tone::Off:soft,DT_RIGHT);
            if(r.cycle)cycle_rect[0]=edge-rwid-2,cycle_rect[1]=rwid+4;
            edge-=rwid+8;
        }
        if(r.band && !r.selected)fill(x+2,ry,4,RowH-1,r.band);
        const double lead=r.mark.empty()?14.0:44.0;   // map1224-20: the flag of a force
        if(!r.mark.empty()) {const uint32_t c=r.tint;fill(x+10,ry+4,26,RowH-8,c);frame(x+10,ry+4,26,RowH-8,tone::GoldDim);
            text(x+10,ry+4,26,RowH-8,r.mark,FSmall,((c>>16&255u)*3+(c>>8&255u)*6+(c&255u))/10>150?rgb24(0x20,0x18,0x10):rgb24(0xFF,0xFF,0xFF),DT_CENTER);}
        text(x+lead,ry,edge-(x+lead),RowH,r.text,text_width(r.text,FBody)>X(edge-(x+lead))-2?FSmall:FBody,ink);   // model1228: 「여섯글자이름 · 조선 기마 궁수」
        hot(x+2,ry,rw,RowH,HRow,arg);
        if(r.cycle && !r.right.empty())hot(cycle_rect[0],ry+4,cycle_rect[1],RowH-8,HCycle,arg);
    }
    if(bar)scroll_bar(lid,x+w-11,y+4,h-8,top,count,visible);
}
// ---- v5 text fields (edit frame): the scenario name, every list's search box, the trait name. The window procedure owns the focus and
// the IME; the edit frame owns the text.
static double list_low;   // edui1227: where the lists of a page end on the officer's card; 0 = where the old panel has them
static double list_high(double y,double was) {return list_low>0?std::max(80.0,list_low-y):was;}
constexpr unsigned CardMain=1;   // m.page of the row that is open first on the card
static bool owned_text(unsigned field) {return field==TfTrait || field==TfTreasure || field==TfColor || field==TfPlace || field==TfText || field==TfFlag;}   // a text of one thing (baseid-125: the press says which)
static bool editing_field(unsigned field,unsigned list,unsigned about=about_now) {return m.text_field==field && ((field!=TfSearch && field!=TfText && field!=TfDraft) || m.text_list==list) && (!owned_text(field) || m.text_about==about);}
static std::wstring query_of(unsigned lid) {return editing_field(TfSearch,lid)?m.text+comp_now:search[lid];}
static void white_box(double x,double y,double w,double h,bool lit) {   // edui1227: what is written in: white with a blue line, a blue rim while it is written in or pointed at
    using namespace gfx;
    fill(x,y,w,h,lit?tone::White:tone::Box);fill(x,y+h-3,w,3,tone::Type);if(lit)frame(x,y,w,h,tone::Type,2);
}
static void text_box(double x,double y,double w,double h,unsigned field,unsigned list,const std::wstring &value,const std::wstring &placeholder,double reserve=8) {
    using namespace gfx;
    const unsigned arg=(field<<8)|list;
    const bool editing=editing_field(field,list);
    white_box(x,y,w,h,editing || hovering(HName,arg));
    if(editing) {
        int cx=XP(x+10);const int y0=Y(y),y1=Y(y+h),limit=XP(x+w-reserve);
        auto run=[&](const std::wstring &t,uint32_t c,bool underline) {
            if(t.empty())return;
            RECT r{cx,y0,limit,y1};
            SelectObject(dc,faces[FBody]);SetTextColor(dc,cr(c));
            DrawTextW(dc,t.c_str(),static_cast<int>(t.size()),&r,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
            const int tw=text_width(t,FBody);
            if(underline)fill_dev(cx,y1-X(8),std::min(cx+tw,limit),y1-X(8)+line(),c);
            cx+=tw;
        };
        const size_t caret_at=std::min(m.caret,m.text.size());
        run(m.text.substr(0,caret_at),tone::BoxInk,false);
        run(comp_now,tone::On2,true);
        const int caret=std::min(cx,limit);
        run(m.text.substr(caret_at),tone::BoxInk,false);
        fill_dev(caret,y0+X(5),caret+line()*2,y1-X(6),tone::On2);
    } else if(value.empty())text(x+10,y,w-20,h,placeholder,FSmall,tone::BoxHint);
    else text(x+10,y,w-20,h,value,FBody,tone::BoxInk);
    if(!session::blocked)hot(x,y,w,h,HName,arg);
}
static void search_box(unsigned lid,double x,double y,double w) {
    const bool has=!search[lid].empty() || editing_field(TfSearch,lid);
    text_box(x,y,has?w-36:w,30,TfSearch,lid,search[lid],L"찾기: 이름·초성·영문 자판·#번호");
    if(has)button(x+w-32,y,32,30,L"×",HClear,lid);
}
// Rows that match the list's search, best first (scenario_editor_search.h: exact, prefix, 초성, middle, gaps, one-jamo typo, #number).
static bool filter_rows(unsigned lid,std::vector<Row> &rows) {
    const ksearch::Query q=ksearch::prepare(query_of(lid));
    if(q.empty)return false;
    std::vector<std::pair<int,size_t>> keep;
    for(size_t i=0;i<rows.size();++i) {const int s=ksearch::score(q,rows[i].key.empty()?rows[i].text:rows[i].key,rows[i].number);if(s>=0)keep.push_back({s,i});}
    std::stable_sort(keep.begin(),keep.end(),[](const std::pair<int,size_t> &a,const std::pair<int,size_t> &b){return a.first<b.first;});
    std::vector<Row> out;out.reserve(keep.size());
    for(const auto &k:keep)out.push_back(std::move(rows[k.second]));
    rows.swap(out);
    return true;
}
static void sort_or_filter(unsigned lid,std::vector<Row> &rows) {
    if(!filter_rows(lid,rows))std::stable_sort(rows.begin(),rows.end(),[](const Row &a,const Row &b){return a.order<b.order;});
}
// ---- v5 helpers
static unsigned start_year;      // the scenario's start year (header +0x1C8; 0 = unknown): a revive moves 졸년 after it
static ULONGLONG compose_now;
static const wchar_t *const filter_names[6]={L"전체",L"현역",L"재야",L"포로",L"미등장",L"사망"};
static bool status_pass(unsigned st,unsigned filter) {
    switch(filter) {
    case 1:return st>=sedit::StRuler && st<=sedit::StPlain;
    case 2:return st==sedit::StFree;
    case 3:return st==sedit::StCaptive;
    case 4:return st==0 || st==sedit::StHidden || st==sedit::StUnfound;
    case 5:return st==sedit::StDead;
    default:return true;
    }
}
// local407 「군주랑 도독 제외하고는 무장들 리스트에서 현재 신분 네모칸으로 버튼식으로해서 누르면 로테이션식으로 바로바로 신분 바꾸면」
static bool cycle_allowed(uint8_t *p) {
    const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);
    return st!=sedit::StRuler && st!=sedit::StViceroy && st!=sedit::StCaptive;
}
// baseid-91: the force a prisoner was taken from (he serves none), else the one he serves
static unsigned shown_force(const sedit::World &w,uint8_t *p) {
    if(sedit::field<uint8_t>(p,sedit::off::PersonStatus)==sedit::StCaptive)return sedit::corps_force(w,sedit::field<uint8_t>(p,sedit::off::PersonCorps));
    return sedit::person_force_of(w,p);
}
static Row officer_row(uint8_t *p,unsigned n) {
    const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);
    Row r;r.text=person_name_of(p);r.number=n;r.value=static_cast<int>(n);r.order=st?st:10;r.right=status_word(st);r.stats=true;
    r.dim=st==0 || st>=sedit::StCaptive;
    for(unsigned k=0;k<5;++k)r.stat[k]=p[0xEC+k];
    return r;
}
static std::wstring force_filter_name(const sedit::World &w,int f) {return f<0?std::wstring(L"모든 세력"):f==0?std::wstring(L"무소속"):force_name(w,static_cast<unsigned>(f));}
static int step_force_filter(const sedit::World &w,int cur,int dir) {
    std::vector<int> c{-1,0};
    for(unsigned f=1;f<=sedit::MaxForce;++f)if(sedit::force_alive(w,f))c.push_back(static_cast<int>(f));
    size_t i=0;for(size_t k=0;k<c.size();++k)if(c[k]==cur)i=k;
    i=dir>0?(i+1)%c.size():(i+c.size()-1)%c.size();
    return c[i];
}
static unsigned bases_of(const sedit::World &w,unsigned f) {unsigned n=0;for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))if(sedit::base_force(w,b)==f)++n;return n;}
static Row force_row(const sedit::World &w,unsigned f) {
    Row r;r.text=force_name(w,f);r.number=f;r.value=static_cast<int>(f);
    r.right=std::wstring(tribe_force(static_cast<int>(f))?L"이민족  ":L"")+L"거점 "+std::to_wstring(bases_of(w,f))+L"곳";
    return r;
}
// Cells per base (거점 칸 counts), recounted after an edit or every 2 s.
static unsigned cell_counts[sedit::LastCity+1];
static unsigned counts_key=~0u;static ULONGLONG counts_at;
static void refresh_counts(const sedit::World &w) {
    const unsigned key=static_cast<unsigned>(edit::current.ops.size()*131u+edit::undo.size()*7u)+edit::dirty;
    if(key==counts_key && compose_now-counts_at<2000)return;
    sedit::count_base_hexes(w,cell_counts);counts_key=key;counts_at=compose_now;
}
// v12 (user 2026-12-06 「숫자 입력하는 모든칸에 숫자 입력 받을 수 있게 칸같은거 띄워줄 수 있나?」): a click on the number of a stepper
// opens a text entry there; Enter (or a click elsewhere) sends the typed number through the same handler as − / + (step), which then
// takes num_target instead of its own step (pick), so undo, ops and refusals stay one path. num_meta = the range drawn this frame.
struct NumMeta {long long v,lo,hi;};
static std::map<uint64_t,NumMeta> num_meta;   // by the thing and the field (two pages may show one field of two things)
constexpr uint64_t num_key(unsigned about,unsigned arg) {return static_cast<uint64_t>(about)<<32|arg;}
static bool num_active;static long long num_target;
struct PadAt {double x,y,w,ox,oy;bool on;};   // local408: where the number box being typed stands (the number pad goes next to it)
static PadAt pad_at;
template<class T> static T pick(T x) {return num_active?static_cast<T>(num_target):x;}
// edui1227 (DESIGN 4: 「숫자는 누른 것만 −, +가 나온다」): the number pressed last has its − and + until something else is pressed; the others are a white box alone.
// 66 of the 80 spots of an officer's page were the three of its 22 numbers.
#ifdef SEDIT_HARNESS
static bool harness_open;   // every number with its - and +: the press check presses them all
#else
constexpr bool harness_open=false;
#endif
static bool num_open(unsigned arg) {return !new_ui || harness_open || (m.num_open==arg+1 && m.num_open_about==about_now);}
static void step_pair(double x,double y,double box,unsigned arg,bool down,bool up,bool enabled) {   // around a box that begins at x + 34
    const wchar_t *const was=lock_why;
    {const Why why(enabled?L"이미 가장 작은 값입니다.":was);button(x,y,30,28,L"−",HMinus,arg,enabled && down);}
    {const Why why(enabled?L"이미 가장 큰 값입니다.":was);button(x+38+box,y,30,28,L"+",HPlus,arg,enabled && up);}
}
static void num_box(double x,double y,double w,unsigned arg,long long v,long long lo,long long hi,bool enabled,const std::wstring &face,unsigned face_font,bool typed=true) {
    using namespace gfx;
    const bool editing=m.text_field==TfNum && m.num_arg==arg && m.num_about==about_now,writes=enabled && typed && !face.empty();
    if(!enabled) {fill(x,y,w,28,tone::OffBg);frame(x,y,w,28,tone::GoldDim);}
    else if(writes || editing)white_box(x,y,w,28,editing || num_open(arg) || hovering(HName,(static_cast<unsigned>(TfNum)<<24)|arg));
    else fill(x,y,w,28,tone::Field);
    if(editing) {
        const std::wstring t=m.text+comp_now;
        if(t.empty())text(x,y,w,28,std::to_wstring(v)+L"|",FNum,tone::BoxHint,DT_CENTER);   // local408: the old value, dim, until a digit comes
        else text(x,y,w,28,t+L"|",FNum,tone::BoxInk,DT_CENTER);
        pad_at={x,y,w,ox,oy,true};
    } else text(x,y,w,28,face,face_font,!enabled?tone::Off:writes?tone::BoxInk:tone::Text,DT_CENTER);
    if(enabled && typed && !face.empty()) {num_meta[num_key(about_now,arg)]=NumMeta{v,lo,hi};if(!session::blocked)hot(x,y,w,28,HName,(static_cast<unsigned>(TfNum)<<24)|arg);}
    else if(!enabled)locked(x,y,w,28);
}
static std::wstring grouped(unsigned long long v);
static void num_stepper(double x,double y,const std::wstring &lbl,long long v,long long lo,long long hi,unsigned arg,bool enabled=true,double lw=52,const std::wstring &face_text=L"",bool typed_face=false) {
    using namespace gfx;
    if(new_ui && lw>0 && lw<78 && (x==24 || x==244))lw=78;   // edui1227-30: the boxes of the two columns stand under each other whatever the words before them
    text(x,y,lw,28,lbl,FSmall,enabled?tone::Muted:tone::Off);
    const bool writes=face_text.empty() || typed_face,open=!writes || num_open(arg);
    if(open)step_pair(x+lw+4,y,62,arg,v>lo,v<hi,enabled);
    if(writes)num_box(open?x+lw+38:x+lw+4,y,open?62:130,arg,v,lo,hi,enabled,!face_text.empty()?face_text:v>999 && !open?grouped(static_cast<unsigned long long>(v)):std::to_wstring(v),FNum);   // typed_face: 시작 연도 「190년」
    else {fill(x+lw+38,y,62,28,enabled?tone::Field:tone::OffBg);text(x+lw+38,y,62,28,face_text,FNum,enabled?tone::Text:tone::Off,DT_CENTER);}   // a named value (작위)
}
// ---- v6 helpers
// A stepper whose value is a name (종류·능력·효과·정책): label, −, the name in a wide box, +. Width = lw + bw + 72.
static void name_stepper(double x,double y,double lw,double bw,const std::wstring &lbl,const std::wstring &face,unsigned arg,bool can_down,bool can_up,bool enabled=true,unsigned pick_hot=0,unsigned pick_arg=0) {
    using namespace gfx;
    text(x,y,lw,28,lbl,FSmall,enabled?tone::Muted:tone::Off);
    {const Why why(enabled?L"이쪽으로는 더 고를 것이 없습니다.":lock_why);button(x+lw+4,y,30,28,L"−",HMinus,arg,enabled && can_down);}
    const bool pickable=enabled && pick_hot!=0,hv=pickable && hovering(pick_hot,pick_arg);
    if(!pickable)fill(x+lw+38,y,bw,28,enabled?tone::Field:tone::OffBg);
    else if(hv) {fill(x+lw+38,y,bw,28,tone::PlateHot);frame(x+lw+38,y,bw,28,tone::White,2);}
    else plate(x+lw+38,y,bw,28,tone::Plate,tone::Plate2,tone::PlateEdge);
    text(x+lw+42,y,bw-8,28,face,FSmall,!enabled?tone::Off:pickable?tone::Ink:tone::Text,DT_CENTER);
    if(pickable)hot(x+lw+38,y,bw,28,pick_hot,pick_arg);
    {const Why why(enabled?L"이쪽으로는 더 고를 것이 없습니다.":lock_why);button(x+lw+42+bw,y,30,28,L"+",HPlus,arg,enabled && can_up);}
}
// v12: a name_stepper whose face stands for a number (상한, 값, 위력): the face box takes typed numbers like num_box.
static void value_stepper(double x,double y,double lw,double bw,const std::wstring &lbl,const std::wstring &face,unsigned arg,long long v,long long lo,long long hi,bool enabled=true) {
    using namespace gfx;
    text(x,y,lw,28,lbl,FSmall,enabled?tone::Muted:tone::Off);
    const bool open=num_open(arg);
    if(open)step_pair(x+lw+4,y,bw,arg,v>lo,v<hi,enabled);
    num_box(open?x+lw+38:x+lw+4,y,open?bw:bw+68,arg,v,lo,hi,enabled,face,FSmall);
}
static void sub_modes(const wchar_t *a,const wchar_t *b,unsigned first_arg,unsigned current) {
    button(24,194,212,34,a,HMode,first_arg,true,current==0);
    button(244,194,212,34,b,HMode,first_arg+1,true,current==1);
}
static std::vector<unsigned> area_cells;   // cells per area, recounted after an edit or every 2 s
static unsigned area_counts_key=~0u;static ULONGLONG area_counts_at;
static void refresh_area_counts(const sedit::World &w) {
    const unsigned key=static_cast<unsigned>(edit::current.ops.size()*131u+edit::undo.size()*7u)+edit::dirty;
    if(key==area_counts_key && compose_now-area_counts_at<2000 && !area_cells.empty())return;
    sedit::count_area_cells(w,area_cells);area_counts_key=key;area_counts_at=compose_now;
}
static unsigned area_cell_count(unsigned a) {return a<area_cells.size()?area_cells[a]:0u;}
static std::wstring area_label(const sedit::World &w,unsigned a) {
    const std::wstring n=sedit::area_name(w,a);
    return n.empty()?L"영역 "+std::to_wstring(a):n;
}
static unsigned area_home_base(const sedit::World &w,unsigned a) {uint8_t *ar=sedit::area_at(w,a);return ar?sedit::field<uint8_t>(ar,sedit::off::AreaHomeBase):0u;}
static std::wstring treasure_label(const sedit::World &w,unsigned id) {
    const std::wstring n=sedit::treasure_name(w,id);
    return n.empty()?L"명품 "+std::to_wstring(id):n;
}
static std::wstring treasure_where(const sedit::World &w,uint8_t *t) {
    if(!t)return L"";
    const unsigned st=sedit::field<uint8_t>(t,sedit::off::TreasureState);
    if(st==1)return L"주인 "+person_name(w,sedit::field<uint16_t>(t,sedit::off::TreasureOwner));
    if(st==2)return L"숨김 "+area_label(w,sedit::field<uint16_t>(t,sedit::off::TreasureLocation));
    static const wchar_t *const words[7]={L"나오지 않음",L"",L"",L"가진 이 없음",L"교역국이 가짐",L"나중에 나옴",L"아직 짓지 않은 시문"};
    return st<7?words[st]:L"상태 "+std::to_wstring(st);
}
static std::wstring treasure_kind_name(unsigned k) {
    if(!k)return L"종류 없음";
    const wchar_t *n=sedit::names::treasure_kind(k);
    return n?std::wstring(n):L"종류 "+std::to_wstring(k);
}
static std::wstring formation_label(unsigned k) {   // edui1228-14: the name of this scenario
    if(sedit::land_place(k) || sedit::water_place(k)) {const std::wstring s=sedit::ship_text_now(game_world(),k,sedit::TextShipName);if(!s.empty())return s;}
    const wchar_t *n=sedit::names::formation(k);
    return n?std::wstring(n):std::to_wstring(k);
}
static bool policy_there(const sedit::World &w,unsigned id);
static bool policy_named(const sedit::World &w,unsigned id) {return id && id<=sedit::MaxPolicy && policy_there(w,id);}   // map1224-22: not the empty places
// A box with colour strips (one per terrain, outer -> inner) and a Korean name: the terrain palette and the 어울림 붓 kinds.
static void terrain_box(double x,double y,double w,const std::wstring &name,const unsigned *ids,unsigned n,bool sel,unsigned hot_id,unsigned arg) {
    using namespace gfx;
    const bool hv=hovering(hot_id,arg);
    fill(x,y,w,34,sel?tone::RowSel:(hv?tone::Row:tone::Field));
    const double sw=n>1?6:10;
    for(unsigned k=0;k<n;++k)fill(x+4+k*(sw+1),y+4,sw,26,sedit::terrain_info(ids[k]).rgb);
    frame(x,y,w,34,sel?tone::AccentHi:(hv?tone::Gold:tone::GoldDim),sel?2:1);
    const double tx=x+8+n*(sw+1);
    text(tx,y,x+w-tx-4,34,name,FSmall,sel?tone::AccentHi:tone::Text);
    hot(x,y,w,34,hot_id,arg);if(sel)chosen_spot(hot_id,arg);
}
// Names of other definitions with the same value in field f (개성 / 전법 화면: 같은 종류를 쓰는 원작 항목).
static std::wstring same_kind(const sedit::World &w,bool tactic,unsigned f,unsigned value,unsigned self) {
    if(!value)return L"없음 (0)";
    std::wstring s;unsigned listed=0,total=0;
    const unsigned max=tactic?sedit::MaxTactic:sedit::last_trait();
    for(unsigned id=1;id<=max;++id) {
        if(id==self)continue;
        uint8_t *o=tactic?sedit::tactic_at(w,id):sedit::trait_at(w,id);if(!o)continue;
        const unsigned v=tactic?sedit::read_tactic_field(o,f):static_cast<unsigned>(sedit::read_trait_field(o,f));
        if(v!=value)continue;
        const std::wstring n=table_name(w,tactic?sedit::off::TacticTable:sedit::off::TraitTable,id,max);
        if(n.empty())continue;
        ++total;
        if(listed<4) {s+=(listed?L", ":L"")+n;++listed;}
    }
    if(!total)return L"같은 값을 쓰는 원작 항목이 없습니다";
    if(total>listed)s+=L" 외 "+std::to_wstring(total-listed);
    return s;
}
static unsigned free_trait_id(const sedit::World &w) {return sedit::free_new_trait(w);}   // te1223: from the end, away from the player's own traits
// te1223 scenario_editor_people_pages.inl
static bool tactic_passes(unsigned id);static double tactic_filter(double y);static const wchar_t *family_word(unsigned f);
static const wchar_t *color_word(unsigned c);static bool copy_page(const sedit::World &w,AboutKind kind);static bool look_page(const sedit::World &w);static bool body_face_grid(const sedit::World &w,uint8_t *p);static bool body_voice_list(const sedit::World &w,uint8_t *p);static void pick_tactic_kind(unsigned id,unsigned slot,unsigned kind);static void fit_text(double x,double y,double w,double h,std::wstring t,unsigned face,uint32_t c,UINT align);static void body_person_identity(const sedit::World &w,uint8_t *p);
static double screen_height();
static const wchar_t *sortie_word(unsigned k) {static const wchar_t *const t[sedit::SortieShows]={L"원작대로",L"항상 보이기",L"숨기기"};return k<sedit::SortieShows?t[k]:L"";}
static bool wall_open();static void sortie_wall(const sedit::World &w,uint8_t *t,double y);static bool sortie_act(unsigned code,unsigned about);static void eye_mark(double x,double y,double size,uint32_t c,bool open);   // edui1227 8-4
static void trait_head(const sedit::World &w,uint8_t *t);static void trait_words_box(uint8_t *t);static void trait_easy(const sedit::World &w,uint8_t *t);
static void tactic_head(const sedit::World &w);static void tactic_easy(const sedit::World &w,uint8_t *t);static void tactic_rest(const sedit::World &w,uint8_t *t);
static std::vector<sedit::Op> trait_ops(const sedit::World &w,unsigned id,unsigned f,int32_t v);static std::vector<Piece> tactic_pieces(const sedit::World &w,unsigned id);
static std::wstring shown_text(unsigned kind,unsigned a);static void text_done(unsigned kind,unsigned a,const std::wstring &t);static bool text_starts(unsigned kind,unsigned about);
static void go_search(unsigned kind,unsigned id);static std::wstring scenic_land(const sedit::World &w,unsigned cell);static bool search_act(unsigned code,unsigned about);static bool search_row(unsigned lid,int value);static void search_put(const sedit::World &w,unsigned hex);   // scenario_editor_scenery.inl
static double make_rows(const sedit::World &w,bool tactic,unsigned now,double y);static void back_button(bool list_open);static bool give_page(const sedit::World &w,AboutKind kind,unsigned id);   // scenario_editor_make.inl
static void words_box(double y,double h,const std::wstring &head,const std::wstring &body);static std::wstring trait_words(const sedit::World &w,unsigned id);static std::wstring tactic_words(const sedit::World &w,unsigned id);
static bool written_by_hand(unsigned kind,unsigned a);static void text_head(double y,const std::wstring &t,unsigned kind,unsigned a,const wchar_t *undo_word);static void long_box(double y,double h,unsigned kind,const std::wstring &value,const std::wstring &hint,double x=24,double wide=432);
static bool people_list_pressed(unsigned lid,int value,unsigned about);static bool people_press(const Event &e,ULONGLONG now);static bool people_escape();static bool fit_view_on();
// ---- body of each tab
static void radius_row(double y) {
    label(24,y+7,80,L"붓 크기");
    static const wchar_t *const names[3]={L"1칸",L"7칸",L"19칸"};
    for(unsigned k=0;k<3;++k)button(108+k*(332.0/3+8),y,332.0/3,34,names[k],HRadius,k,true,m.radius==k);
}
static void body_natural() {
    using namespace gfx;
    label(24,236,432,L"땅 종류 (가운데가 짙고 가장자리가 엷습니다)");
    unsigned kinds=0;const sedit::NaturalKind *nk=sedit::natural_kinds(kinds);
    for(unsigned k=0;k<kinds;++k) {
        const unsigned ids[3]={nk[k].ids[0],nk[k].ids[1],nk[k].ids[2]};
        terrain_box(grid_x(4,k%4),260+(k/4)*40.0,grid_w(4),nk[k].name,ids,nk[k].count,m.natural==k && m.tool==ToolNatural,HKind,k);
    }
    const double y=260+((kinds+3)/4)*40.0+10;
    num_stepper(24,y,L"크기",m.natural_radius,1,6,0x302,true,52,std::to_wstring(m.natural_radius)+L"겹");
    text(246,y,210,28,L"지름 "+std::to_wstring(m.natural_radius*2+1)+L"칸",FSmall,tone::Muted);
    {const Why why(L"다시 굴릴 붓 자국이 없습니다. 어울림 땅을 칠한 바로 다음에만 됩니다.");button(24,y+40,212,34,L"다시 굴리기",HAct,ActReroll,m.natural_last);}
    {const Why why(L"지금 들고 있는 도구가 없습니다.");button(244,y+40,212,34,L"멈춤",HTool,ToolNone,m.tool!=ToolNone);}
    std::wstring hint;
    if(m.tool==ToolNatural && m.natural<kinds)hint=std::wstring(L"지도에서 칸을 누르면 「")+nk[m.natural].name+L"」 땅을 그 둘레에 놓습니다. 마음에 들지 않으면 「다시 굴리기」를 누르세요.";
    else hint=L"땅 종류를 고른 뒤 지도를 누르세요.";
    hint+=L" 원래 지도에 있는 이웃 짝만 만듭니다. 윤곽은 원이 아니라 구불구불하고, 바깥 한 줄은 둘레 땅과 자주 붙는 땅으로 섞입니다. "
        L"마을·도시·관문·항구와 거점·시설·부대 칸은 그대로 둡니다.";   // v9
    para(24,y+86,432,852-(y+86),hint,FSmall,tone::Muted);
}
static void body_terrain() {
    using namespace gfx;
    button(24,194,212,34,L"칸 붓",HMode,0,true,!m.natural_mode);
    button(244,194,212,34,L"어울림 붓",HMode,1,true,m.natural_mode);
    if(m.natural_mode) {body_natural();return;}
    unsigned count=0;const sedit::BrushGroup *groups=sedit::brush_groups(count);
    unsigned i=0;
    for(unsigned g=0;g<count;++g)for(unsigned k=0;k<3;++k) {
        const unsigned id=groups[g].ids[k];if(!id)continue;
        terrain_box(24+(i%4)*109.0,240+(i/4)*40.0,103,sedit::terrain_info(id).name,&id,1,m.terrain==id && m.tool==ToolTerrain,HSwatch,id);
        ++i;
    }
    const double y=240+((i+3)/4)*40.0+10;
    radius_row(y);
    button(24,y+46,160,34,L"스포이트",HTool,ToolTerrainPick,true,m.tool==ToolTerrainPick);
    {const Why why(L"지금 들고 있는 도구가 없습니다.");button(192,y+46,120,34,L"멈춤",HTool,ToolNone,m.tool!=ToolNone);}
    std::wstring hint;
    if(m.tool==ToolTerrainPick)hint=L"지도에서 칸을 누르면 그 칸의 지형을 붓으로 집습니다.";
    else if(m.tool==ToolTerrain)hint=std::wstring(L"「")+sedit::terrain_info(m.terrain).name+L"」 붓: 지도를 누른 채 끌어 칠합니다. 마을·도시·관문·항구와 시설·부대가 있는 칸은 그대로 둡니다.";
    else hint=L"지형을 고른 뒤 지도를 누른 채 끌어 칠합니다. 땅 그림도 함께 바뀝니다.";
    para(24,y+90,432,852-(y+90),hint,FSmall,tone::Muted);
}
// v6 영역 단위 (「영역 도 다른 거점(부)에 넘겨줄 수있는 기능」, 「여타일 자체를 연릉쪽에 붙일 수 있냐」): the chosen area receives cells (brush,
// 개수로 넘겨받기 from a neighbouring area) or goes to another base as a whole.
static void base_rows(const sedit::World &w,std::vector<Row> &rows,unsigned selected) {
    for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b)) {
        if(!sedit::base_at(w,b))continue;
        Row r;r.text=base_name(w,b);r.number=b;r.value=static_cast<int>(b);r.order=b;r.selected=selected==b;
        r.right=force_name(w,sedit::base_force(w,b))+L"  칸 "+std::to_wstring(cell_counts[b]);
        rows.push_back(r);
    }
}
static const wchar_t *place_kind_name(unsigned kind) {return kind==sedit::TerrainGate?L"관문":kind==sedit::TerrainPort?L"항구":kind==sedit::TerrainCity?L"성":L"마을";}
// baseid-115: what an edit left to the player (the list itself: check_places, scenario_editor_screen.inl)
static std::wstring homes_news(const sedit::World &w) {
    const size_t n=sedit::home_doubts(w,edit::current.ops).size();
    return n?L" 소속 성을 정할 지역이 "+std::to_wstring(n)+L"곳 있습니다. 「확인할 것」을 누르세요.":std::wstring();
}
static std::wstring city_made_text(const sedit::World &w,unsigned area) {   // baseid-44
    const unsigned b=area_home_base(w,area);
    unsigned with=0;for(unsigned a=1;a<=sedit::MaxArea;++a)with+=a!=area && sedit::area_at(w,a) && area_home_base(w,a)==b;   // baseid-114
    if(new_ui)return L"「"+base_name(w,b)+L"」 성을 세웠습니다. 주인: "+force_name(w,sedit::base_force(w,b))+L"."+(with?L" 이웃한 지역 "+std::to_wstring(with)+L"곳이 이 성에 딸립니다.":std::wstring())+homes_news(w)+fixdefs::geo_news(w,edit::current);
    return L"「"+base_name(w,b)+L"」 성을 세웠습니다. 주인: "+force_name(w,sedit::base_force(w,b))+L". 우클릭하면 이름·수치·무장·주인을 바꿀 수 있습니다."+fixdefs::geo_news(w,edit::current);
}
// baseid-29 거점 추가·종류 바꾸기 (user 2026-12-18 「관문이나 거점 추가할때 그 관문이나 거점이 어느 본성에 소속되게 할지 그런것도 정해야할거같아」)
static void body_place(const sedit::World &w) {
    using namespace gfx;
    const About about(AbArea,m.area);   // 종류 바꾸기; a new place is for the pressed ground
    text(24,236,340,30,L"거점 추가 · 종류 바꾸기",FHead,tone::Title);
    button(376,236,80,30,L"닫기",HAct,ActPlaceClose);
    unsigned gates=0,areas=0,cities=0;
    for(const sedit::Op &o:edit::current.ops) {gates+=o.kind==sedit::OpKind::BaseCreate;areas+=o.kind==sedit::OpKind::AreaCreate;}
    for(unsigned b=sedit::FirstNewBase;b<=sedit::LastCity;++b)cities+=sedit::new_city(b) && sedit::base_at(w,b);
    const unsigned numbers=sedit::LastCity-sedit::FirstNewBase+1;   // gates and cities share them
    text(24,274,432,24,L"새 영역 "+std::to_wstring(areas)+L"/"+std::to_wstring(sedit::LastFreeArea-sedit::FirstFreeArea+1)+L"  ·  새 관문 "+std::to_wstring(gates)+L"/"+std::to_wstring(sedit::NewGateMax)+
        L"  ·  새 성 "+std::to_wstring(cities)+L"/"+std::to_wstring(numbers-std::min(numbers,gates)),FSmall,tone::AccentHi);
    const bool on=m.tool==ToolPlaceAdd;
    button(24,300,102,34,L"마을",HAct,ActPlaceTown,true,on && m.place_kind==sedit::TerrainTown);
    button(134,300,102,34,L"관문",HAct,ActPlaceGate,true,on && m.place_kind==sedit::TerrainGate);
    button(244,300,102,34,L"항구",HAct,ActPlacePort,true,on && m.place_kind==sedit::TerrainPort);
    button(354,300,102,34,L"성",HAct,ActPlaceCity,true,on && m.place_kind==sedit::TerrainCity);   // baseid-44
    num_stepper(24,345,L"영역 크기 (중심에서 칸)",m.place_radius,1,3,0x306,true,180);
    std::wstring hint=L"마을·관문·항구·성 단추를 고른 뒤 지도에서 중심이 될 칸을 누르세요.";
    if(on && m.place_kind==sedit::TerrainGate)hint=L"관문이 설 칸을 누르세요. 관문이 바로 섭니다. 지도에서 관문을 우클릭하면 돌리기·수치·지우기가 나옵니다.";
    else if(on && m.place_kind==sedit::TerrainPort)hint=L"강이나 바다 근처를 누르세요. 4칸 안에서 가장 가까운 물가에 항구가 섭니다.";
    else if(on && m.place_kind==sedit::TerrainCity)hint=L"성이 설 칸을 누르세요. 둘레 여섯 칸이 빈 땅이어야 합니다. 소속 성의 세력이 새 성의 주인이 됩니다.";
    else if(on)hint=L"마을이 설 칸을 누르세요. 둘레 칸이 새 영역이 됩니다.";
    para(24,384,432,48,hint,FSmall,tone::Muted);
    const unsigned now=m.area?sedit::area_kind_now(w,m.area):0u;
    const bool can=now!=0;   // baseid-38: a city and an original gate too
    text(24,438,432,24,now?L"고른 영역 「"+area_label(w,m.area)+L"」 — 지금 "+place_kind_name(now)+(now==sedit::TerrainCity?L" (무장은 이웃 성으로)":L""):std::wstring(new_ui?L"있는 거점의 종류는 영역 화면에서 그 거점을 누르면 바꿉니다.":L"종류를 바꿀 영역을 「지도에서 집기」나 목록으로 먼저 고르세요."),FSmall,now?tone::AccentHi:tone::Muted);
    {const Why why(L"거점이 없는 영역이거나, 이미 이 종류입니다.");button(24,464,102,34,L"마을로",HAct,ActKindTown,can && now!=sedit::TerrainTown);}
    {const Why why(L"거점이 없는 영역이거나, 이미 이 종류입니다.");button(134,464,102,34,L"관문으로",HAct,ActKindGate,can && now!=sedit::TerrainGate);}
    {const Why why(L"거점이 없는 영역이거나, 이미 이 종류입니다.");button(244,464,102,34,L"항구로",HAct,ActKindPort,can && now!=sedit::TerrainPort);}
    {const Why why(L"거점이 없는 영역이거나, 이미 이 종류입니다.");button(354,464,102,34,L"성으로",HAct,ActKindCity,can && now!=sedit::TerrainCity);}
    // 2026-12-21 무소속 (user 「무소속을 새 거점을 세울 때 바로 고르는 단추」 → 「이것도 같이해줘」): a town or a port can be made with no owner;
    // the 소속 성 below still holds it (its home city), only the force colour stays off. A city or a gate needs a force.
    const bool neutral_ok=m.place_kind==sedit::TerrainTown || m.place_kind==sedit::TerrainPort || m.place_kind==sedit::TerrainGate,neutral=neutral_ok && m.place_neutral;
    text(24,508,300,24,L"소속 성: "+(m.place_home?L"「"+base_name(w,m.place_home)+L"」":std::wstring(L"누른 칸이 속한 성"))+(neutral?L"  ·  주인 없음":L""),FSmall,tone::AccentHi);
    {const Why why(L"성은 주인 세력이 있어야 합니다. 마을·관문·항구를 고르면 쓸 수 있습니다.");
     button(330,502,126,30,neutral?L"주인 없이 세움":L"주인 없이 세우기",HAct,ActPlaceNeutral,neutral_ok,neutral,SPlain,FSmall);}
    search_box(LAreaBases,24,534,432);
    std::vector<Row> rows;
    {Row r;r.text=L"누른 칸이 속한 성";r.number=0;r.value=0;r.order=0;r.selected=!m.place_home;rows.push_back(r);}
    for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_city(b)) {
        if(!sedit::base_at(w,b))continue;
        Row r;r.text=base_name(w,b);r.number=b;r.value=static_cast<int>(b);r.order=b;r.selected=m.place_home==b;r.right=force_name(w,sedit::base_force(w,b));
        rows.push_back(r);
    }
    sort_or_filter(LAreaBases,rows);
    list_box(LAreaBases,24,568,432,284,rows,L"맞는 성이 없습니다.");
}
static void body_area_units(const sedit::World &w) {
    using namespace gfx;
    refresh_area_counts(w);
    if(m.area && !sedit::area_at(w,m.area))m.area=0;   // a new area that was undone
    if(m.place_page) {body_place(w);return;}
    if(m.area_base_pick && m.area) {
        const About about(AbArea,m.area);   // found by the press check: the rows carried nothing and every one was refused
        text(24,236,340,30,L"「"+area_label(w,m.area)+L"」을 붙일 거점",FHead,tone::Title);
        button(376,236,80,30,L"닫기",HAct,ActAreaBaseClose);
        std::vector<Row> rows;base_rows(w,rows,area_home_base(w,m.area));
        search_box(LAreaBases,24,274,432);
        sort_or_filter(LAreaBases,rows);
        list_box(LAreaBases,24,308,432,544,rows,L"맞는 거점이 없습니다.");
        return;
    }
    std::wstring head=L"고른 영역이 없습니다. 아래 목록이나 「지도에서 집기」로 고르세요.";
    if(m.area) {
        const unsigned home=area_home_base(w,m.area);
        head=L"「"+area_label(w,m.area)+L"」 #"+std::to_wstring(m.area)+(home?L"  ·  "+base_name(w,home):std::wstring())+L"  ·  칸 "+std::to_wstring(area_cell_count(m.area));
    }
    text(24,236,432,26,head,FSmall,m.area?tone::AccentHi:tone::Muted);
    button(24,266,136,34,L"지도에서 집기",HTool,ToolAreaPick,true,m.tool==ToolAreaPick);
    {const Why why(L"먼저 영역을 고르세요.");button(168,266,136,34,L"영역 칠하기",HTool,ToolArea,m.area!=0,m.tool==ToolArea);}
    {const Why why(L"지금 들고 있는 도구가 없습니다.");button(312,266,144,34,L"멈춤",HTool,ToolNone,m.tool!=ToolNone);}
    radius_row(308);
    {const Why why(L"먼저 영역을 고르세요.");button(24,350,212,34,L"개수로 넘겨받기",HTool,ToolAreaTransfer,m.area!=0,m.tool==ToolAreaTransfer);}
    num_stepper(244,353,L"칸 수",m.transfer,1,500,0x301,true,40);
    {const Why why(L"먼저 영역을 고르세요.");button(24,392,212,34,L"다른 거점에 붙이기",HAct,ActAreaBasePick,m.area!=0);}
    constexpr double hint_y=560,hint_h=64,list_y=630;
    button(24,518,432,34,L"거점 추가 · 종류 바꾸기 (마을·관문·항구·성)",HAct,ActPlacePage);   // baseid-29
    // baseid-17·18: the centre within the area's border, and the name (a city / gate: the base's too)
    {const Why why(L"먼저 영역을 고르세요.");button(244,392,212,34,L"중심 옮기기",HTool,ToolAreaMove,m.area!=0,m.tool==ToolAreaMove);}
    text(24,436,72,30,L"이름",FSmall,m.area?tone::AccentHi:tone::Muted);
    if(m.area)text_box(104,434,352,34,TfPlace,0,place_shown_name(w,m.area),L"이름 ("+std::to_wstring(place_name_limit(m.area))+L"자)");
    // baseid-23: a gate turns by sixths (walls and model), the angle box turns the model only
    const bool gate=m.area && sedit::gate_centre(w,m.area);
    {const Why why(L"관문이 있는 영역에서만 됩니다.");button(24,476,102,34,L"왼쪽 60°",HAct,ActGateLeft,gate);}
    {const Why why(L"관문이 있는 영역에서만 됩니다.");button(136,476,104,34,L"오른쪽 60°",HAct,ActGateRight,gate);}
    {const Why why(L"관문이 있는 영역에서만 됩니다.");num_stepper(248,479,L"각도",gate?sedit::gate_angle(w,m.area):0,0,359,0x305,gate,36);}
    const std::wstring to=m.area?L"「"+area_label(w,m.area)+L"」":std::wstring(L"고른 영역");
    std::wstring hint;
    if(m.tool==ToolArea)hint=L"지도를 누른 채 끌면 칸이 "+to+L" 영역이 됩니다. 영역의 중심 칸과 거점·시설·부대 칸은 그대로 둡니다.";
    else if(m.tool==ToolAreaTransfer)hint=L"이웃 영역의 칸을 누르면 그 영역의 칸을 위 개수만큼 경계부터 "+to+L"로 넘깁니다. 넘겨 주는 영역의 중심 칸은 남고, 남은 칸은 끊기지 않습니다.";
    else if(m.tool==ToolAreaPick)hint=L"지도에서 칸을 누르면 그 칸의 영역을 고릅니다.";
    else if(m.tool==ToolAreaLink)hint=L"다른 영역을 누르면 "+to+L"과 인접선으로 이어지고, 이미 이어진 영역을 누르면 끊깁니다. Esc로 끝냅니다.";
    else if(m.tool==ToolAreaHome)hint=L"지도에서 "+to+L"이 속할 성의 영토를 누르세요.";
    else if(m.tool==ToolAreaMove)hint=L"이 영역 안의 칸을 누르면 중심(마을·성·관문·항구)이 모델·깃발과 함께 그 칸으로 옮겨집니다.";
    else hint=L"영역 칠하기: 칸 하나씩. 개수로 넘겨받기: 이웃 영역에서 칸 수만큼. 다른 거점에 붙이기: 영역 통째로. 지도를 우클릭하면 그 자리의 메뉴가 나옵니다.";
    para(24,hint_y,432,hint_h,hint,FSmall,tone::Muted);
    search_box(LAreas,24,list_y,432);
    std::vector<Row> rows;
    for(unsigned a=1;a<=sedit::MaxArea;++a) {
        if(!sedit::area_at(w,a))continue;
        const unsigned n=area_cell_count(a);const std::wstring name=sedit::area_name(w,a);
        if(!n && name.empty())continue;
        const unsigned home=area_home_base(w,a);
        Row r;r.text=area_label(w,a);r.number=a;r.value=static_cast<int>(a);r.order=a;r.selected=m.area==a;r.dim=!n;
        r.right=(home?base_name(w,home):std::wstring(L"거점 없음"))+L"  칸 "+std::to_wstring(n);
        r.key=r.text+L" "+(home?base_name(w,home):std::wstring());
        rows.push_back(r);
    }
    sort_or_filter(LAreas,rows);
    list_box(LAreas,24,list_y+34,432,852-(list_y+34),rows,L"맞는 영역이 없습니다.");
}
static void body_area_bases(const sedit::World &w) {   // 거점 단위 (v5 tools)
    using namespace gfx;
    radius_row(236);
    const bool has=m.area_base!=0;
    text(24,278,432,22,has?L"받을 거점: 「"+base_name(w,m.area_base)+L"」 (칸 "+std::to_wstring(cell_counts[m.area_base])+L"개)":std::wstring(L"아래 목록에서 받을 거점을 먼저 고르세요."),FSmall,has?tone::AccentHi:tone::Muted);
    {const Why why(L"먼저 아래 목록에서 거점을 고르세요.");button(24,304,136,34,L"영역 붙이기",HTool,ToolAreaBase,has,m.tool==ToolAreaBase);}
    {const Why why(L"먼저 아래 목록에서 거점을 고르세요.");button(168,304,136,34,L"거점 칸 붓",HTool,ToolBaseCells,has,m.tool==ToolBaseCells);}
    {const Why why(L"먼저 아래 목록에서 거점을 고르세요.");button(312,304,144,34,L"개수로 넘기기",HTool,ToolTransferFrom,has,m.tool==ToolTransferFrom);}
    num_stepper(24,346,L"넘길 칸",m.transfer,1,500,0x301,true,60);
    std::wstring hint;
    const std::wstring to=has?L"「"+base_name(w,m.area_base)+L"」":std::wstring(L"고른 거점");
    if(m.tool==ToolAreaBase)hint=L"지도에서 영역을 누르면 그 영역 전체가 "+to+L"에 붙습니다.";
    else if(m.tool==ToolBaseCells)hint=L"지도를 누른 채 끌면 칸이 "+to+L"에 붙습니다 (붓 크기 적용, 시설 칸·영역 중심 칸 제외).";
    else if(m.tool==ToolTransferFrom)hint=L"이웃 거점의 영토를 누르면 그 거점의 칸을 위 개수만큼 경계부터 "+to+L"로 넘깁니다. 넘겨 주는 거점은 끊기지 않습니다.";
    else hint=L"영역 붙이기: 영역 통째로. 거점 칸 붓: 칸 하나씩. 개수로 넘기기: 이웃 거점에서 칸 수만큼.";
    para(24,380,432,46,hint,FSmall,tone::Muted);
    search_box(LAreaBases,24,430,432);
    std::vector<Row> rows;base_rows(w,rows,m.area_base);
    sort_or_filter(LAreaBases,rows);
    list_box(LAreaBases,24,464,432,388,rows,L"맞는 거점이 없습니다.");
}
static void body_area(const sedit::World &w) {
    const About about(AbArea,m.area);
    sub_modes(L"영역 단위",L"거점 단위",20,m.area_mode);
    if(m.area_mode==0)body_area_units(w);else body_area_bases(w);
}
// v6 거점 상세 (「신세력만들고 빈성을 줬는데 병사랑 사기 설정하는게 없네? 무장은 또 어떻게 성에 넣을 수있지?」): the base's values and its officers;
// 무장 넣기 puts any officer there (a dead / not yet appeared one is revived first).
// v8 (user 2026-12-03 「여러명 선택해서 한번에 넣을 수 있게 어떤 확인버튼」): a row press marks / unmarks the officer, the marks stay while
// the search text changes, and 「N명 넣기」 puts them all as ONE undo step.
static bool put_refused(uint8_t *p) {
    const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);
    if(new_ui)return st==sedit::StRuler || st==sedit::StViceroy;   // baseid-89: a prisoner can be moved again
    return st==sedit::StRuler || st==sedit::StViceroy || st==sedit::StCaptive;
}
static bool put_chosen(unsigned n) {return std::find(m.put_sel.begin(),m.put_sel.end(),n)!=m.put_sel.end();}
constexpr double BaseMore=94;   // baseid-84: the city's page is that much higher than the old one
static double base_more() {return new_ui?BaseMore:0;}
static unsigned put_as_now() {   // 0 the holder's, 1 포로, 2 재야
    return m.put_as;
}
// baseid-89, 126 (user 2026-12-19 「거점이동에서는 사람은 지금처럼 생각하기 힘들어」): what the officers become where they are sent. 포로로 keeps the force they
// serve and never asks for one; the 신분 page is where another 원소속 is chosen.
static double put_as_height() {return 60;}
static void put_as_row(double y) {
    using namespace gfx;
    text(24,y,126,30,L"보낸 뒤 신분",FSmall,tone::Muted);
    static const wchar_t *const names[3]={L"그 세력 무장으로",L"포로로",L"재야로"},*const says[3]={L"고른 성을 가진 세력을 섬깁니다. 주인 없는 성이면 재야가 됩니다.",
        L"지금 세력을 그대로 둔 채, 고른 성을 가진 세력의 포로가 됩니다.",L"세력을 떠나 고른 성의 재야가 됩니다."};
    button(152,y,128,30,names[0],HAct,ActAsMember,true,m.put_as==0,SPlain,FSmall);button(288,y,80,30,names[1],HAct,ActAsCaptive,true,m.put_as==1,SPlain,FSmall);
    button(376,y,80,30,names[2],HAct,ActAsFree,true,m.put_as==2,SPlain,FSmall);
    text(24,y+33,432,22,says[std::min(m.put_as,2u)],FTiny,tone::Accent);
}
static unsigned jail_of(const sedit::World &w,unsigned b) {const unsigned at=sedit::land_base(b)?b:sedit::gate_home_city(w,edit::current.ops,b);return sedit::land_base(at) && sedit::base_at(w,at)?at:0u;}   // a gate keeps no prisoners
// Why officer n cannot be sent to b as `as` (nullptr = he can).
static const wchar_t *send_refused(const sedit::World &w,uint8_t *p,unsigned b,unsigned as) {
    if(put_refused(p))return L"군주·도독은 옮길 수 없습니다.";
    if(as!=1)return nullptr;
    const unsigned f=shown_force(w,p),at=jail_of(w,b),by=at?sedit::base_force(w,at):0u;
    if(sedit::revivable(p) || !f)return L"섬기는 세력이 없는 무장은 포로로 보낼 수 없습니다. 「신분」의 「포로로」에서 원래 세력을 고르세요.";
    if(!by)return L"주인이 없는 성에는 포로를 둘 수 없습니다.";
    return by==f?L"자기 세력의 성에는 포로로 둘 수 없습니다. 다른 세력의 성을 고르세요.":nullptr;
}
// the forces a prisoner can be of: all but the one that holds him
static std::vector<Row> from_rows(const sedit::World &w,unsigned holder,unsigned now) {
    std::vector<Row> rows;
    for(unsigned f=1;f<=sedit::MaxForce;++f)if(f!=holder && sedit::force_alive(w,f) && sedit::main_corps(w,f)) {
        uint8_t *q=sedit::force_ruler(w,f);Row r;r.text=force_name(w,f);r.right=q?L"군주 "+person_name_of(q):std::wstring();r.number=f;r.value=static_cast<int>(f);r.order=f;r.selected=f==now;rows.push_back(r);}
    return rows;
}
static unsigned held_base(const sedit::World &w,uint8_t *p) {   // the city that keeps him when he becomes a prisoner where he is
    unsigned at=sedit::field<uint16_t>(p,sedit::off::PersonLocation);if(!at || at>sedit::LastCity || !sedit::base_at(w,at))at=sedit::field<uint16_t>(p,sedit::off::PersonHome);
    if(!at || at>sedit::LastCity || !sedit::base_at(w,at))return 0;
    if(!sedit::land_base(at))at=sedit::gate_home_city(w,edit::current.ops,at);
    return sedit::land_base(at) && sedit::base_at(w,at)?at:0;
}
// map1224-50, 55 거점 전법 (user 2026-12-24 「한정된 목록이긴해. … 모든 전법을 대상으로 편집할 수 있어야겠지」): the tactic a city or a gate strikes back with. The
// original scenarios give their bases only these eight; they stand first, every other tactic follows.
static bool base_tactic_original(unsigned t) {return t==4 || t==6 || t==10 || t==11 || t==14 || t==15 || t==17 || t==18;}
static void body_base_tactic(const sedit::World &w,unsigned b) {
    using namespace gfx;
    text(24,236,340,30,L"「"+base_name(w,b)+L"」의 전법",FHead,tone::Title);button(376,236,80,30,L"닫기",HAct,ActBaseTactic);
    para(24,266,432,34,sedit::tactic_room.last?L"성·관문이 쓰는 전법입니다. 위의 여덟 개는 원작 거점이 쓰는 전법입니다. 새 전법은 만들 때 「거점에서도 쓰기」를 켠 것만 나옵니다(게임의 거점 칸에 원작 번호만 들어갑니다).":L"성·관문이 쓰는 전법입니다. 위의 여덟 개는 원작 거점이 쓰는 전법입니다.",FTiny,tone::Muted);
    const unsigned now=sedit::read_base_field(w,b,sedit::BaseFieldTactic);std::vector<Row> rows;
    {Row r;r.text=L"없음";r.head=true;r.value=0;r.selected=!now;rows.push_back(r);}
    for(unsigned pass=0;pass<2;++pass)for(unsigned t=1;t<=sedit::MaxTactic;++t) {
        if(base_tactic_original(t)!=(pass==0))continue;
        const std::wstring name=sedit::tactic_name(w,t);if(name.empty())continue;
        Row r;r.text=name;r.number=t;r.value=static_cast<int>(t);r.order=pass*1000+t;r.selected=t==now;if(!pass)r.right=L"원작 거점";rows.push_back(r);
    }
    search_box(LBaseTactic,24,302,432);filter_rows(LBaseTactic,rows);list_box(LBaseTactic,24,338,432,514+base_more(),rows,L"맞는 전법이 없습니다.");
}
static void body_put_pick(const sedit::World &w,unsigned b) {
    using namespace gfx;const double more=base_more();
    text(24,236,340,30,L"「"+base_name(w,b)+L"」에 넣을 무장",FHead,tone::Title);
    button(376,236,80,30,L"닫기",HAct,ActPutClose);
    para(24,268,432,64,base_more()>0?L"무장을 끌어 지도의 성·관문에 놓으면 바로 들어갑니다. 목록은 열려 있어 이어서 넣을 수 있습니다. 여러 명은 눌러서 고른 뒤 함께 끌거나 아래 단추를 누르세요. "
        L"군주·도독(흐린 줄)은 넣을 수 없습니다.":L"무장을 눌러 고르고, 다시 누르면 뺍니다. 검색어를 바꿔도 고른 무장은 남습니다. 사망·미등장 무장은 되살려 넣습니다. "
        L"군주·도독·포로(흐린 줄)는 넣을 수 없습니다.",FSmall,tone::Muted);
    std::vector<Row> rows;
    sedit::each_person(w,[&](unsigned n,uint8_t *p) {
        const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);
        if(st>=sedit::StRuler && st<=sedit::StPlain && sedit::field<uint16_t>(p,sedit::off::PersonLocation)==b)return;   // already there
        Row r=officer_row(p,n);
        if(put_refused(p))r.dim=true;else r.selected=put_chosen(n);
        if(new_ui && send_refused(w,p,b,m.put_as))r.dim=true;
        if(const unsigned f=sedit::person_force_of(w,p))r.right=force_name(w,f);
        rows.push_back(r);
    });
    m.put_sel.erase(std::remove_if(m.put_sel.begin(),m.put_sel.end(),[&](unsigned n) {
        uint8_t *p=sedit::person_num(w,n);return !p || put_refused(p);}),m.put_sel.end());
    double gone=0;
    if(new_ui) {gone=put_as_height();put_as_row(336);}
    search_box(LPutPick,24,336+gone,432);
    sort_or_filter(LPutPick,rows);
    list_box(LPutPick,24,370+gone,432,412+more-gone,rows,L"맞는 무장이 없습니다.");
    const size_t k=m.put_sel.size();
    std::wstring chosen=k?L"고른 무장 "+std::to_wstring(k)+L"명: ":std::wstring(L"고른 무장이 없습니다.");
    for(size_t i=0;i<k && i<4;++i)chosen+=(i?L", ":L"")+person_name(w,m.put_sel[i]);
    if(k>4)chosen+=L" 외 "+std::to_wstring(k-4)+L"명";
    text(24,788+more,432,24,chosen,FSmall,k?tone::Text:tone::Muted);
    {const Why why(L"먼저 목록에서 넣을 무장을 고르세요.");button(24,818+more,254,34,k?std::to_wstring(k)+L"명 넣기":std::wstring(L"넣을 무장을 고르세요"),HAct,ActPutGo,k>0,false,SPrimary);}
    {const Why why(L"고른 무장이 없습니다.");button(286,818+more,170,34,L"고른 것 모두 빼기",HAct,ActPutClear,k>0);}
}
static unsigned base_area_of(const sedit::World &w,unsigned b);   // scenario_editor_screen.inl
static std::wstring grouped(unsigned long long v);
static void body_base_detail(const sedit::World &w) {
    using namespace gfx;
    if(m.base_detail && !sedit::base_at(w,m.base_detail))m.base_detail=0;
    if(!m.base_detail) {
        label(24,236,432,L"거점을 고르세요 (지도에서 거점 영토를 눌러도 됩니다).");
        std::vector<Row> rows;
        for(unsigned b=1;b<=sedit::LastCity;++b) {   // baseid-32: the new gates too
            if(!sedit::base_at(w,b))continue;
            Row r;r.text=base_name(w,b);r.number=b;r.value=static_cast<int>(b);r.order=b;
            r.right=force_name(w,sedit::base_force(w,b))+L"  병사 "+std::to_wstring(sedit::read_base_field(w,b,sedit::BaseFieldTroops));
            rows.push_back(r);
        }
        search_box(LBaseDetail,24,260,432);
        sort_or_filter(LBaseDetail,rows);
        list_box(LBaseDetail,24,294,432,558+base_more(),rows,L"맞는 거점이 없습니다.");
        return;
    }
    const unsigned b=m.base_detail;const About about(AbBase,b);
    if(m.put_pick) {body_put_pick(w,b);return;}
    if(m.base_tactic==b) {body_base_tactic(w,b);return;}
    button(24,236,72,30,L"목록",HAct,ActBaseBack);
    text(108,236,230,30,base_name(w,b),FHead,tone::Title);
    const unsigned owner=sedit::base_force(w,b);
    if(new_ui) {const Why why(L"이 거점의 주인은 바꿀 수 없습니다.");button(grid_x(3,2),236,grid_w(3),30,owner?force_name(w,owner)+L" ▼":std::wstring(sedit::city_number(b)?L"빈 성 ▼":L"주인 없음 ▼"),HAct,ActOwnerPick,sedit::land_base(b),false,SPlain,FSmall);}   // baseid-71: the owner is changed here
    if(new_ui && sedit::city_number(b)) {const unsigned st=sedit::state_of(w,b);const Why why(L"이민족의 성은 다른 주로 옮길 수 없습니다.");
        button(188,236,122,30,L"주: "+(st?sedit::state_name(w,st):std::wstring(L"없음")),HAct,ActProvince,!sedit::tribe_city(b),false,SPlain,FSmall);}   // baseid-104
    if(!new_ui)
    text(338,236,118,30,owner?force_name(w,owner):std::wstring(L"빈 성"),FSmall,tone::Muted,DT_RIGHT);
    const bool gate=!sedit::city_number(b);
    for(unsigned f=0;f<=sedit::BaseFieldDurability;++f) {
        const sedit::BaseField &bf=sedit::base_field(f);
        const bool enabled=(!gate || bf.gate) && (f!=sedit::BaseFieldDurability || sedit::building_at(w,b));
        const uint32_t hi=sedit::base_field_limit(w,b,f);
        {const Why why(f==sedit::BaseFieldDurability?L"이 거점에는 내구를 가진 건물이 없습니다.":L"관문에는 이 값이 없습니다.");num_stepper(24+(f%2)*220.0,276+(f/2)*36.0,bf.label,sedit::read_base_field(w,b,f),0,hi,0x400+f,enabled && hi>0,48);}
    }
    if(gate) {   // v9 최대 내구 (「관 최대 내구도 설정」, gate +0x46, up to 9,999)
        num_stepper(24,382,L"최대 내구",sedit::read_base_field(w,b,sedit::BaseFieldGateCap),100,sedit::DurabilityCapMax,0x400+sedit::BaseFieldGateCap,true,64);
        para(24,414,432,54,L"관문은 금·군량이 없습니다. 한 번 누르면 병사·부상병 1,000 (Shift 10,000), 사기 1, 내구 100 (Shift 1,000). "
            L"최대 내구를 낮추면 지금 내구도 따라 내려갑니다.",FTiny,tone::Muted);
    } else {   // v8 규모 (「성의 규모또한 소규모 중규모 대규모 거대규모 설정가능」)
        const unsigned size=sedit::read_base_field(w,b,sedit::BaseFieldSize);
        static const wchar_t *const sizes[sedit::CitySizeMax]={L"소규모",L"중규모",L"대규모",L"거대"};
        if(new_ui) {   // baseid-84: what the city brings in, without opening its areas
            static const unsigned sums[4]={sedit::AreaFieldCommerce,sedit::AreaFieldFarm,sedit::AreaFieldBarracks,sedit::AreaFieldPopulation};
            const unsigned home=base_area_of(w,b);const std::vector<unsigned> all=sedit::areas_of(w,b);
            if(m.yield_all) {const Why why(L"이 성에 딸린 지역이 없습니다.");   // the total, shared out over the areas as they share it now
            for(unsigned k=0;k<4;++k)num_stepper(24+(k%2)*220.0,384+(k/2)*36.0,k==3?L"인구 합":k==2?L"병사 합":k?L"군량 합":L"금 합",sedit::area_sum(w,b,sums[k]),0,static_cast<long long>(sedit::area_field_max(sums[k]))*static_cast<long long>(all.size()),0x430+sums[k],!all.empty(),66);}
            else {const About city(AbArea,home);const Why why(L"이 성이 선 지역을 찾지 못했습니다.");
            for(unsigned k=0;k<4;++k)num_stepper(24+(k%2)*220.0,384+(k/2)*36.0,k==3?L"본성 인구":k==2?L"병사 산출":k?L"군량 산출":L"금 산출",home?sedit::read_area_field(w,home,sums[k]):0,0,sedit::area_field_max(sums[k]),0x420+sums[k],home!=0,66);}
            text(24,514,432,20,L"딸린 지역까지 "+std::to_wstring(all.size())+L"곳 합계: 인구 "+grouped(sedit::area_sum(w,b,sedit::AreaFieldPopulation))+L" · 금 "+grouped(sedit::area_sum(w,b,sedit::AreaFieldCommerce))+
                L" · 군량 "+grouped(sedit::area_sum(w,b,sedit::AreaFieldFarm))+L" · 병사 "+grouped(sedit::area_sum(w,b,sedit::AreaFieldBarracks)),FTiny,tone::Muted);
            text(24,536,432,22,L"한 달 수입 약 금 "+std::to_wstring(sedit::month_income(w,b,false))+L" · 군량 "+std::to_wstring(sedit::month_income(w,b,true))+L" (모든 지역, 담당 무장이 없을 때)",FTiny,tone::Accent);
        }
        const double up=base_more()>0?74:0;
        text(24,382+up,52,28,L"규모",FSmall,tone::Muted);
        for(unsigned k=0;k<sedit::CitySizeMax;++k)button(80+k*94.0,382+up,90,28,sizes[k],HAct,ActSize1+k,true,size==k+1);
        if(up>0) {button(24,488,212,24,L"본성만",HMode,50,true,m.yield_all==0,SPlain,FSmall);button(244,488,212,24,L"딸린 마을·항구까지",HMode,51,true,m.yield_all==1,SPlain,FSmall);}
        else para(24,412,432,56,L"한 번 누르면 병사·부상병·금·군량 1,000 (Shift 10,000), 사기 1 (Shift 10), 내구 100이 바뀝니다. 규모는 병력·금·군량 상한을 정합니다. "
            L"원작은 매월 1일 중심 지역 치안 90 이상·개발 합 6/9/12이면 한 단계 키웁니다",FTiny,tone::Muted);
    }
    // map1224-50: 거점 전법, and the largest 내구 of a city (a gate has it above)
    {const unsigned tactic=sedit::read_base_field(w,b,sedit::BaseFieldTactic);const double at=gate?382:470+base_more();
     text(244,at,38,28,L"전법",FSmall,tone::Muted);button(286,at,170,28,(tactic?slot_name(w,sedit::FieldTactic,tactic):std::wstring(L"없음"))+L" ▼",HAct,ActBaseTactic,true,false,SPlain,FSmall);
     if(!gate) {const Why why(L"게임의 상한 계산에 연결하지 못해 바꿀 수 없습니다.");
         num_stepper(24,at,L"최대 내구",sedit::read_base_field(w,b,sedit::BaseFieldGateCap),100,sedit::DurabilityCapMax,0x400+sedit::BaseFieldGateCap,!limits::refused(),64);}}
    const double down=gate?0:base_more()+36,rest=base_more()-down;   // the part below moves down in a city, and its lists end at the same place
    fill(24,470+down,432,1,tone::GoldDim);
    // v8 (「성과 관문 주변거점등 인구와 치안 설정」): 인구·치안 belong to the areas (지역) of the base; the lower part shows its officers or its areas.
    std::vector<Row> officers;
    sedit::each_person(w,[&](unsigned n,uint8_t *p) {
        const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);
        if(st<sedit::StRuler || st>sedit::StCaptive || sedit::field<uint16_t>(p,sedit::off::PersonLocation)!=b)return;
        Row r=officer_row(p,n);r.cycle=cycle_allowed(p);   // local407 신분 단추
        if(new_ui)r.selected=std::find(m.drag_sel.begin(),m.drag_sel.end(),n)!=m.drag_sel.end();
        officers.push_back(r);
    });
    std::vector<unsigned> areas;unsigned long long people=0;
    for(unsigned a=1;a<=sedit::MaxArea;++a)if(uint8_t *ar=sedit::area_at(w,a))if(sedit::field<uint8_t>(ar,sedit::off::AreaHomeBase)==b) {
        areas.push_back(a);people+=sedit::read_area_field(w,a,sedit::AreaFieldPopulation);
    }
    if(std::find(areas.begin(),areas.end(),m.base_area)==areas.end())m.base_area=areas.empty()?0u:areas[0];
    button(24,476+down,212,30,L"무장 "+std::to_wstring(officers.size())+L"명",HMode,24,true,m.base_lower==0);
    button(244,476+down,212,30,L"지역 "+std::to_wstring(areas.size())+L"개 (인구·치안)",HMode,25,true,m.base_lower==1);
    if(m.base_lower==0) {
        if(new_ui)text(24,510+down,286,30,m.drag_sel.empty()?std::wstring(L"끌어서 지도의 다른 성에 놓기"):std::to_wstring(m.drag_sel.size())+L"명 고름. 지도의 성에 끌어 놓기",FSmall,tone::Muted);
        else
        text(24,510+down,280,30,L"누르면 무장을 엽니다.",FSmall,tone::Muted);
        button(grid_x(3,2),510+down,grid_w(3),30,L"무장 넣기",HAct,ActPut);
        sort_or_filter(LBaseOfficers,officers);
        list_box(LBaseOfficers,24,546+down,432,306+rest,officers,L"이 거점에 있는 무장이 없습니다. 「무장 넣기」로 넣으세요.");
        return;
    }
    const bool sel=m.base_area!=0;
    const About ground(AbArea,m.base_area);const Why no_area(L"이 거점에 속한 지역이 없습니다.");
    num_stepper(24,510+down,L"인구",sel?sedit::read_area_field(w,m.base_area,sedit::AreaFieldPopulation):0,0,sedit::PopulationMax,0x420,sel,36);
    num_stepper(244,510+down,L"치안",sel?sedit::read_area_field(w,m.base_area,sedit::AreaFieldSecurity):0,0,sedit::SecurityMax,0x421,sel,36);
    // v9 건설 상한 (「지역별 … 건설 상한도 조절」, area +0x6E): common data like the perks, written after every load of this scenario
    num_stepper(24,546+down,L"건설 상한",sel?sedit::read_area_field(w,m.base_area,sedit::AreaFieldBuildCap):0,0,sedit::BuildCapMax,0x422,sel,64);
    // v12 (「지역 산출(수입량)」): 상업·농업·병영 기준 = the inputs of the monthly gold, food and recruits of the area (common data like 건설 상한)
    num_stepper(244,546+down,L"상업 기준",sel?sedit::read_area_field(w,m.base_area,sedit::AreaFieldCommerce):0,0,sedit::AreaBaseMax,0x423,sel,64);
    num_stepper(24,582+down,L"농업 기준",sel?sedit::read_area_field(w,m.base_area,sedit::AreaFieldFarm):0,0,sedit::AreaBaseMax,0x424,sel,64);
    num_stepper(244,582+down,L"병영 기준",sel?sedit::read_area_field(w,m.base_area,sedit::AreaFieldBarracks):0,0,sedit::AreaBaseMax,0x425,sel,64);
    if(new_ui) {
        {const Why why(L"이 거점에는 같은 값을 줄 다른 지역이 없습니다.");button(24,618+down,212,30,L"모든 지역에 같은 값",HAct,ActAreaCopy,sel && areas.size()>1);}
        {const Why why(L"이 거점에 속한 지역이 없습니다.");button(244,618+down,212,30,L"포위점령 설정",HAct,ActSiegeBase,sel);}   // baseid-98
    } else
    {const Why why(L"이 거점에는 같은 값을 줄 다른 지역이 없습니다.");button(24,618+down,432,30,L"모든 지역에 같은 값",HAct,ActAreaCopy,sel && areas.size()>1);}
    text(24,652+down,432,22,L"인구 합 "+std::to_wstring(people)+L"  ·  기준값: 상업→금, 농업→군량, 병영→징병",FTiny,tone::Muted);
    std::vector<Row> rows;
    for(unsigned a:areas) {
        Row r;r.text=area_label(w,a);r.value=static_cast<int>(a);r.order=a;r.selected=a==m.base_area;
        r.right=L"인구 "+std::to_wstring(sedit::read_area_field(w,a,sedit::AreaFieldPopulation))+L"  치안 "+std::to_wstring(sedit::read_area_field(w,a,sedit::AreaFieldSecurity))+
            L"  건설 "+std::to_wstring(sedit::read_area_field(w,a,sedit::AreaFieldBuildCap));
        if(new_ui && sedit::read_area_field(w,a,sedit::AreaFieldEdge))r.right+=L"  포위 예외";
        rows.push_back(r);
    }
    sort_or_filter(LBaseAreas,rows);
    list_box(LBaseAreas,24,678+down,432,174+rest,rows,L"이 거점에 속한 지역이 없습니다.");
}
// v9 규모별 상한 (user 2026-12-04 「소규모 중규모 대규모 거대규모 최대병사랑 최대금 군량」): the cap function 269760 hooked by the DLL (limits).
static std::wstring grouped(unsigned long long v) {
    std::wstring s=std::to_wstring(v);
    for(int i=static_cast<int>(s.size())-3;i>0;i-=3)s.insert(static_cast<size_t>(i),1,L',');
    return s;
}
static void body_caps() {
    using namespace gfx;
    // baseid-122 (「규모별 상한은 연결이 안됐다고 떠」): the cap hooks go in at the first change (s68), but the page opened the numbers only when they
    // stood already, so no change could ever be made. The page itself asks for them: shown = wanted, and every way into the page is this one.
    limits::install();
    const Why closed(limits::refused()?L"게임의 상한 계산에 연결하지 못했습니다. 다른 모드가 같은 자리를 쓰고 있으면 바꿀 수 없습니다.":L"게임 자료에서 이 값의 기준을 찾지 못해 바꿀 수 없습니다.");
    static const wchar_t *const classes[sedit::CapClasses+1]={L"",L"소규모",L"중규모",L"대규모",L"거대",L"이민족 본거지",L"관문"};
    static const wchar_t *const fields[sedit::CapFields]={L"금",L"군량",L"병사",L"내구"};
    const About about(AbState,2);
    label(24,236,432,L"규모별 상한 (이 시나리오와 그 세이브에서만, 모든 세력)");
    double y=262;
    for(unsigned cls=1;cls<=sedit::CapClasses;++cls) {
        std::wstring orig=L"원래";
        for(unsigned f=0;f<sedit::CapFields;++f)if(sedit::cap_cell_on(cls,f))orig+=std::wstring(L"  ")+fields[f]+L" "+grouped(sedit::cap_original(cls,f));
        text(24,y,120,22,classes[cls],FSmall,tone::AccentHi);
        text(130,y,326,22,orig,FTiny,tone::Muted,DT_RIGHT);
        y+=24;
        unsigned k=0;
        for(unsigned f=0;f<sedit::CapFields;++f) {
            if(!sedit::cap_cell_on(cls,f))continue;
            const bool on=limits::cell_ok(cls,f);const uint32_t v=limits::read(cls,f);
            const bool edited=v!=sedit::cap_original(cls,f);
            value_stepper(24+(k%2)*220.0,y+(k/2)*32.0,40,100,std::wstring(fields[f])+(edited?L"*":L""),grouped(v),0xA00+cls*4+f,v,sedit::cap_min(f),sedit::cap_max(f),on);
            ++k;
        }
        y+=((k+1)/2)*32.0+4;
    }
    bool any=false;for(unsigned cls=1;cls<=sedit::CapClasses;++cls)for(unsigned f=0;f<sedit::CapFields;++f)if(sedit::cap_cell_on(cls,f) && limits::read(cls,f)!=sedit::cap_original(cls,f))any=true;
    {const Why why(L"모든 값이 이미 원작 상한입니다.");button(24,788,160,30,L"모두 원래대로",HAct,ActCapsReset,any && limits::hooked());}
    const std::wstring state=!limits::hooked()?L"게임의 상한 계산에 연결하지 못했습니다. 다른 모드가 같은 자리를 쓰면 바꿀 수 없습니다.":
        !limits::constants()?L"성 내구·관문 병사는 원작 상수를 찾지 못해 잠갔습니다.":L"* = 바꾼 값";
    text(192,788,264,30,state,FTiny,limits::hooked() && limits::constants()?tone::Muted:tone::Danger);
    para(24,820,432,36,L"한 번 누르면 1,000 (Shift 10,000), 내구 100 (Shift 1,000). 내구는 세력 효과·환경 % 전 기본값. 이민족 본거지는 규모와 상관없이 이 값.",FTiny,tone::Muted);
}
static void body_base(const sedit::World &w) {
    button(grid_x(3,0),194,grid_w(3),34,L"주인 바꾸기",HMode,22,true,m.base_mode==0);   // v9: three modes
    button(grid_x(3,1),194,grid_w(3),34,L"거점 상세",HMode,23,true,m.base_mode==1);
    button(grid_x(3,2),194,grid_w(3),34,L"규모별 상한",HMode,26,true,m.base_mode==2);
    if(m.base_mode==1) {body_base_detail(w);return;}
    if(m.base_mode==2) {body_caps();return;}
    if(m.owner_target)label(24,236,432,L"「"+base_name(w,m.owner_target)+L"」의 새 주인 세력을 누르세요 (「공백」 = 빈 성)",tone::AccentHi);   // baseid-32
    else label(24,236,432,L"1. 새 주인 세력 (「공백」 = 빈 성으로: 병사·부상병·사기 0)");
    std::vector<Row> forces;
    {Row r;r.text=L"공백 (빈 성으로)";r.key=L"공백 빈성";r.value=0;r.selected=m.owner_force==0;forces.push_back(r);}
    for(unsigned f=1;f<=sedit::MaxForce;++f) {
        if(!sedit::force_alive(w,f))continue;
        Row r=force_row(w,f);r.order=f;r.selected=m.owner_force==static_cast<int>(f);
        forces.push_back(r);
    }
    search_box(LForces,24,260,432);
    filter_rows(LForces,forces);
    list_box(LForces,24,294,432,208,forces);
    label(24,512,432,m.owner_force<0?L"2. 넘길 거점 (먼저 세력을 고르세요)":L"2. 넘길 거점 (지도에서 거점 영토를 눌러도 됩니다)");
    std::vector<Row> bases;
    for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b)) {
        if(!sedit::base_at(w,b))continue;
        const unsigned f=sedit::base_force(w,b);
        Row r;r.text=base_name(w,b);r.right=force_name(w,f);r.number=b;r.value=static_cast<int>(b);r.order=b;
        r.dim=m.owner_force>=0 && f==static_cast<unsigned>(m.owner_force);
        bases.push_back(r);
    }
    search_box(LBases,24,536,432);
    filter_rows(LBases,bases);
    list_box(LBases,24,570,432,282,bases);
}
static void stepper(unsigned id,double x,double y,const sedit::World &w,uint8_t *p,bool bar) {
    using namespace gfx;
    const sedit::PersonField *f=sedit::person_field(id);if(!f)return;
    const bool allowed=sedit::person_field_allowed(w,static_cast<unsigned>(m.person),id);
    const unsigned v=sedit::read_person_field(p,*f);
    const bool grid=new_ui && !bar && (x==24 || x==244);const double lw=grid?78:52;   // edui1227-30: the same two columns as num_stepper
    text(x,y,lw,28,f->label,FSmall,allowed?tone::Muted:tone::Off);
    if(id>=sedit::FieldInner && id<sedit::FieldInner+sedit::InnerFields)hot(x,y,lw+2,28,HHover,id);
    const Why no(id==sedit::FieldLoyalty?L"충성은 세력을 섬기는 무장만 가집니다 (군주·재야·포로 등은 없음).":id==sedit::FieldMerit?L"군주는 공로가 없습니다.":L"아직 나오지 않은 무장이거나 사망한 무장입니다. 먼저 「신분」에서 되살리세요.");
    const unsigned top=sedit::person_field_max(*f);const bool open=num_open(id);
    const long long bias=sedit::person_field_bias(*f),sv=static_cast<long long>(v)-bias;   // local408 내면 (-20..20)
    std::wstring face=allowed?std::to_wstring(sv):std::wstring(L"없음");
    if(allowed && id==sedit::FieldJoined && !v)face=L"없음";
    if(allowed && f->size==5 && (sv%10)==0)face+=L" ("+std::to_wstring((sv+30)/10)+L")";
    const double box_w=grid?62.0:f->size==5?64.0:50.0,at=x+lw+4;
    if(open)step_pair(at,y,box_w,id,v>f->min,v<top,allowed);
    num_box(open?at+34:grid?at:x+66,y,open?box_w:grid?130.0:box_w+48,id,sv,static_cast<long long>(f->min)-bias,static_cast<long long>(top)-bias,allowed,face,allowed?(f->size==5?FSmall:FNum):FTiny,allowed);   // v12
    if(bar) {   // the end of the bar is always 200, the mark stays at 100 (edui1227-33 「120이 상한처럼 보이면 안돼」)
        const double bx=210,bw=246,scale=sedit::StatCapWide;
        fill(bx,y+10,bw,8,tone::Field);
        fill(bx,y+10,bw*std::min<double>(v,scale)/scale,8,v>=90?tone::Accent:tone::Wall);
        fill(bx+bw*100/scale,y+6,1,16,tone::Muted);
    }
}
static uint32_t trait_ink(unsigned color) {return color==3?0xFFFFB938u:color==1?0xFF4FA3FFu:color==2?0xFFFF5A4Au:0u;}   // the band of a 개성: 황금, 청, 적
static void slot(double x,double y,double w,unsigned id,const sedit::World &w_,uint8_t *p,bool allowed) {
    using namespace gfx;
    const sedit::PersonField *f=sedit::person_field(id);if(!f)return;
    const unsigned v=sedit::read_person_field(p,*f);
    const bool sel=m.picker==id,hv=allowed && hovering(HSlot,id);
    const bool trait=id>=sedit::FieldTrait && id<sedit::FieldTrait+9,tactic=id>=sedit::FieldTactic && id<sedit::FieldTactic+10;
    if(sel)plate(x,y,w,30,tone::On,tone::On2,tone::OnEdge);
    else if(!v || !(trait || tactic)) {fill(x,y,w,30,hv?tone::RowSel:tone::Row);frame(x,y,w,30,hv?tone::White:tone::GoldDim,hv?2:1);}
    else {fill(x,y,w,30,trait?tone::Trait:tone::Tactic);frame(x,y,w,30,hv?tone::White:trait?tone::TraitEdge:tone::TacticEdge,hv?2:1);}
    if(trait && v)if(uint8_t *t=sedit::trait_at(w_,v)) {const int32_t c=sedit::read_trait_field(t,sedit::TraitFieldColor);if(const uint32_t ink=trait_ink(static_cast<unsigned>(c)))fill(x,y,5,30,ink);}   // edui1227-32: the order of the slots is that of these colours
    const bool eye=new_ui && trait && v && w>=120;if(eye)eye_mark(x+w-24,y+6,18,sel?tone::OnInk:tone::TraitInk,sortie::shown(w_,v));   // edui1227 8-4: named in the window of a troop about to leave, or not
    text(x+(trait?12:8),y,w-(trait?18:14)-(eye?18:0),30,v?slot_name(w_,id,v):std::wstring(L"비어 있음"),FSmall,sel?tone::OnInk:!v?tone::Off:trait?tone::TraitInk:tactic?tone::TacticInk:tone::Text);
    if(allowed)hot(x,y,w,30,HSlot,id);else locked(x,y,w,30,L"아직 나오지 않은 무장이거나 사망한 무장입니다. 먼저 「신분」에서 되살리세요.");
}
static void column_heads(double y,size_t rows,double list_h) {
    using namespace gfx;
    static const wchar_t *const heads[5]={L"통",L"무",L"지",L"정",L"매"};
    const bool bar=static_cast<int>(rows)>static_cast<int>((list_h-4)/RowH);
    const double edge=24+2+(432-4-(bar?12:0))-8;   // list_box columns: right edge = inner width - scroll bar - 8, 35 apart
    for(unsigned k=0;k<5;++k)text(edge-35.0*(4-k)-32,y,32,22,heads[k],FTiny,tone::Muted,DT_RIGHT);
}
// local408 (「이름 신분 통솔 무력 지력 매력 거기 무장 정렬기준을 오름차순 내림차순으로 하게 해줘. 신분 바꿀때마다 무장들이 사라져서」): the officer
// list sorts by the chosen column (press again = the other direction); ties by the officer number. 이름 first, so a 신분 change keeps
// the row where it is.
static void sort_people(std::vector<Row> &rows) {
    const unsigned k=m.psort;const bool desc=m.pdesc;
    std::stable_sort(rows.begin(),rows.end(),[k,desc](const Row &a,const Row &b) {
        int c=k==0?a.text.compare(b.text):k==1?static_cast<int>(a.order)-static_cast<int>(b.order):k<7?static_cast<int>(a.stat[k-2])-static_cast<int>(b.stat[k-2]):0;
        if(!c)return a.number<b.number;
        return desc?c>0:c<0;
    });
}
static void people_heads(double y,size_t rows,double list_h,const std::wstring &head) {
    using namespace gfx;
    const bool bar=static_cast<int>(rows)>static_cast<int>((list_h-4)/RowH);
    const double edge=24+2+(432-4-(bar?12:0))-8;
    auto mark=[](unsigned k) {return m.psort==k?std::wstring(m.pdesc?L"▼":L"▲"):std::wstring();};
    auto head_at=[&](double x,double w,const std::wstring &t,unsigned k,UINT align) {
        const bool on=m.psort==k,hv=hovering(HSort,k);
        text(x,y,w,22,t,FTiny,on?tone::AccentHi:(hv?tone::Text:tone::Muted),align);
        hot(x,y,w,22,HSort,k);
    };
    head_at(24,170,L"이름"+mark(0)+L"   "+head,0,DT_LEFT);
    head_at(edge-175-56,56,L"신분"+mark(1),1,DT_RIGHT);
    static const wchar_t *const heads[5]={L"통",L"무",L"지",L"정",L"매"};
    for(unsigned k=0;k<5;++k)head_at(edge-35.0*(4-k)-34,34,heads[k]+mark(2+k),2+k,DT_RIGHT);
}
// The stat / 상성 filter below the 무장 list (the docked panel has the room): typed boxes, arg 0xD00 + k*2 (+1 = 상한), 0xD0A 상성 기준,
// 0xD0B 상성 범위.
// local407 (「and나 or로 설정할 수 있으면 좋겠네 또는 X로 검색조건에서 빼는것도」): the conditions in use (stat_on, 상성 기준 >= 0) all pass (그리고)
// or any one passes (또는); none in use = everyone.
static bool filter_pass(uint8_t *p) {
    unsigned used=0,passed=0;
    for(unsigned k=0;k<5;++k)if(m.stat_on[k]) {++used;if(p[0xEC+k]>=m.stat_lo[k] && p[0xEC+k]<=m.stat_hi[k])++passed;}
    if(m.compat_base>=0) {
        ++used;const int c=p[0xBE],dd=std::abs(c-m.compat_base),ring=std::min(dd,150-dd);
        if(c<=149 && ring<=m.compat_range)++passed;
    }
    return !used || (m.filter_or?passed>0:passed==used);
}
static void people_filters() {
    using namespace gfx;
    const double keep=bottom;bottom=0;
    fill(24,864,432,1,tone::GoldDim);
    text(24,870,300,26,L"능력·상성으로 거르기",FSmall,tone::Title);
    button(232,868,68,28,L"그리고",HMode,46,true,!m.filter_or,SPlain,FSmall);
    button(304,868,68,28,L"또는",HMode,47,true,m.filter_or,SPlain,FSmall);
    {const Why why(L"걸어 둔 조건이 없습니다.");bool any=m.filter_or || m.compat_base>=0 || m.compat_range!=10;for(unsigned k=0;k<5;++k)any=any || m.stat_on[k] || m.stat_lo[k] || m.stat_hi[k]!=200;
     button(376,868,80,28,L"초기화",HAct,ActFilterReset,any,false,SPlain,FSmall);}
    static const wchar_t *const names[5]={L"통솔",L"무력",L"지력",L"정치",L"매력"};
    for(unsigned k=0;k<5;++k) {
        const double x=24+(k%3)*148.0,y=904+(k/3)*36.0;const bool on=m.stat_on[k];
        text(x,y,30,28,names[k],FSmall,on?tone::Text:tone::Off);
        num_box(x+28,y,36,0xD00+k*2,m.stat_lo[k],0,200,true,on?std::to_wstring(m.stat_lo[k]):std::wstring(L"—"),FSmall);
        text(x+60,y,16,28,L"~",FSmall,tone::Muted,DT_CENTER);
        num_box(x+72,y,36,0xD01+k*2,m.stat_hi[k],0,200,true,on?std::to_wstring(m.stat_hi[k]):std::wstring(L"—"),FSmall);
        button(x+112,y,24,28,on?L"×":L"+",HMode,40+k,true,false,SPlain,FSmall);   // × = 조건에서 빼기, + = 넣기
    }
    const double y=976;
    text(24,y,64,28,L"상성 기준",FSmall,tone::Muted);
    num_box(92,y,56,0xD0A,m.compat_base,-1,149,true,m.compat_base<0?std::wstring(L"끔"):std::to_wstring(m.compat_base),FSmall);
    text(152,y,20,28,L"±",FSmall,tone::Muted,DT_CENTER);
    num_box(176,y,48,0xD0B,m.compat_range,0,75,true,std::to_wstring(m.compat_range),FSmall);
    button(228,y,24,28,m.compat_base>=0?L"×":L"+",HMode,45,true,false,SPlain,FSmall);
    para(256,y-2,200,64,L"칸을 눌러 숫자를 넣으면 그 조건을 씁니다. ×는 조건에서 뺍니다. 상성은 0~149가 고리로 이어집니다.",FTiny,tone::Muted);
    bottom=keep;
}
static void body_person_list(const sedit::World &w) {
    using namespace gfx;
    if(copy_page(w,AbPerson))return;   // te1223
    static const wchar_t *const modes[3]={L"무장 목록",L"개성 검색",L"인연 검색"};
    for(unsigned k=0;k<3;++k)button(24+k*87.0,194,84,32,modes[k],HMode,10+k,true,m.plist_mode==k,SPlain,FSmall);
    {const Why why(L"게임의 무장 함수에 연결하지 못했거나 빈자리가 없어 새 무장을 만들 수 없습니다.");button(372,194,84,32,L"새 무장",HAct,ActNewPerson,people::officers_on && sedit::free_new_person(w)!=0,false,SPlain,FSmall);}
    button(285,194,84,32,L"무장 넣기",HAct,ActPutMode,true,m.put_mode,SPlain,FSmall);   // local406
    std::vector<Row> rows;
    if(m.plist_mode==1 && !m.trait_find) {   // 개성 검색, step 1: the trait
        std::vector<unsigned> held(sedit::LastTrait+1,0);
        sedit::each_person(w,[&](unsigned,uint8_t *p) {
            for(const uint32_t t:sedit::trait_row(p))if(t && t<=sedit::LastTrait)++held[t];
        });
        for(unsigned t=1;t<=sedit::last_trait();++t) {
            const std::wstring n=table_name(w,sedit::off::TraitTable,t,sedit::last_trait());if(n.empty())continue;
            Row r;r.text=n;r.number=t;r.value=static_cast<int>(t);r.order=t;r.right=std::to_wstring(held[t])+L"명";r.dim=!held[t];
            rows.push_back(r);
        }
        label(24,234,432,L"찾을 개성을 고르세요. 오른쪽 수는 그 개성을 가진 무장 수입니다.");
        search_box(LTraitPick,24,258,432);
        filter_rows(LTraitPick,rows);
        list_box(LTraitPick,24,292,432,560,rows,L"맞는 개성이 없습니다.");
        return;
    }
    if(m.plist_mode==2 && m.bond_of) {   // 인연 검색, step 2: everyone linked to the officer
        text(24,232,300,30,L"「"+person_name(w,m.bond_of)+L"」의 인연",FHead,tone::Title);
        button(336,232,120,30,L"다른 무장",HAct,ActBondsOther);
        for(const sedit::BondRow &b:sedit::bonds_of(w,m.bond_of)) {
            uint8_t *p=sedit::person_num(w,b.number);if(!p)continue;
            Row r=officer_row(p,b.number);r.right=sedit::bond_word(b.kind);r.key=r.text+r.right;r.order=b.kind;r.stats=false;
            rows.push_back(r);
        }
        search_box(LPeople,24,270,432);
        sort_or_filter(LPeople,rows);
        text(24,304,432,22,L"이어진 무장 "+std::to_wstring(rows.size())+L"명. 누르면 그 무장을 엽니다.",FSmall,tone::Muted);
        list_box(LPeople,24,328,432,524,rows,L"이어진 무장이 없습니다.");
        return;
    }
    for(unsigned k=0;k<6;++k)button(24+k*72.0,232,68,30,filter_names[k],HStatus,k,true,m.pfilter==k);
    // local407 (「따로 무장탭은 거점필터 지워줘」): no base filter here (거점 상세 lists a base's officers)
    button(24,270,30,30,L"◀",HForceStep,0);
    fill(58,270,364,30,tone::Field);text(58,270,364,30,force_filter_name(w,m.pforce),FSmall,tone::Text,DT_CENTER);
    button(426,270,30,30,L"▶",HForceStep,1);
    search_box(LPeople,24,308,432);
    // local406: the rows (about 1,850 officers: names, filters, sort) cost about 20 ms a draw; they are built again only when what they
    // show can change (filters, search text, chosen officers, any edit or undo, another world).
    static std::vector<Row> cached;static std::wstring cached_key;
    std::wstring key=std::to_wstring(reinterpret_cast<uintptr_t>(w.root))+L"|"+std::to_wstring(m.pfilter)+L"|"+std::to_wstring(m.pforce)+L"|"+std::to_wstring(m.pbase)
        +L"|"+std::to_wstring(m.plist_mode)+L"|"+std::to_wstring(m.trait_find)+L"|"+std::to_wstring(edit::dirty)+L"|"+std::to_wstring(edit::undo.size())
        +L"|"+std::to_wstring(edit::current.ops.size())+L"|"+std::to_wstring(people_epoch)+L"|"+query_of(LPeople)+L"|";
    for(unsigned k=0;k<5;++k)key+=std::to_wstring(m.stat_on[k])+std::to_wstring(m.stat_lo[k])+L"-"+std::to_wstring(m.stat_hi[k])+L",";
    key+=m.filter_or?L"or":L"and";
    key+=L"s"+std::to_wstring(m.psort)+(m.pdesc?L"d":L"a");
    key+=std::to_wstring(m.compat_base)+L"~"+std::to_wstring(m.compat_range)+L"|";
    for(unsigned n:m.drag_sel)key+=std::to_wstring(n)+L",";
    if(key==cached_key)rows=cached;
    else {
    std::vector<uint8_t> holder;
    if(m.plist_mode==1) {holder.assign(sedit::MaxPersonNumber+1,0);for(unsigned n:sedit::trait_holders(w,m.trait_find))holder[n]=1;}
    sedit::each_person(w,[&](unsigned n,uint8_t *p) {
        const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);
        if(!status_pass(st,m.pfilter))return;
        if(m.pforce>=0 && sedit::person_force_of(w,p)!=static_cast<unsigned>(m.pforce))return;
        if(m.plist_mode==1 && !holder[n])return;
        if(!filter_pass(p))return;   // local407 능력·상성
        Row r=officer_row(p,n);r.cycle=cycle_allowed(p);
        if(std::find(m.drag_sel.begin(),m.drag_sel.end(),n)!=m.drag_sel.end())r.selected=true;   // local405 Shift+클릭으로 고른 무장
        rows.push_back(r);
    });
    if(!filter_rows(LPeople,rows))sort_people(rows);   // local408: the chosen column order
    cached=rows;cached_key=key;
    }
    std::wstring head;
    if(m.plist_mode==1)head=L"「"+table_name(w,sedit::off::TraitTable,m.trait_find,sedit::last_trait())+L"」 "+std::to_wstring(rows.size())+L"명";
    else if(m.plist_mode==2)head=L"인연을 볼 무장 고르기 ("+std::to_wstring(rows.size())+L"명)";
    else head=L"무장 "+std::to_wstring(rows.size())+L"명";
    if(m.put_mode && m.plist_mode==0)head+=m.drag_sel.empty()?std::wstring(L" · 넣을 무장을 누르세요"):L" · 고름 "+std::to_wstring(m.drag_sel.size())+L"명";
    else if(!m.drag_sel.empty() && m.plist_mode==0)head+=L" · 고름 "+std::to_wstring(m.drag_sel.size())+L"명";   // local405
    if(m.plist_mode==0)people_heads(342,rows.size(),486,head);
    else {text(24,342,240,22,head,FSmall,tone::Muted);column_heads(342,rows.size(),486);}
    list_box(LPeople,24,366,432,486,rows,L"조건에 맞는 무장이 없습니다. 거르기를 바꿔 보세요.");
    people_filters();
}
static void rel_box(double x,double y,double w,unsigned k,const sedit::World &w_,uint8_t *p) {
    using namespace gfx;
    const unsigned v=sedit::field<uint16_t>(p,sedit::relation_offset(k));
    const bool sel=m.rel_slot==static_cast<int>(k),hv=hovering(HRel,k);
    fill(x,y,w,30,sel?tone::RowSel:(hv?tone::Row:tone::Field));
    frame(x,y,w,30,sel?tone::Accent:(hv?tone::Gold:tone::GoldDim));
    std::wstring t=v?person_name(w_,v):std::wstring(L"비어 있음");
    if(v && k==sedit::RelSworn)t=L"「"+person_name(w_,v)+L"」 무리";   // v11: the group's value names its leader
    if(v>sedit::MaxPersonNumber)t=L"가공 인물";                          // scenario data: father 10000+n
    if(new_ui && k>=sedit::RelFather && k<sedit::RelSlots) {   // edui1227: which of the four it is
        static const wchar_t *const family[4]={L"부친",L"모친",L"배우자",L"의형제"};text(x+8,y,52,30,family[(k-sedit::RelFather)&3u],FSmall,tone::Muted);text(x+62,y,w-68,30,t,FSmall,v?(sel?tone::AccentHi:tone::Text):tone::Off);
    } else text(x+8,y,w-14,30,t,FSmall,v?(sel?tone::AccentHi:tone::Text):tone::Off);
    hot(x,y,w,30,HRel,k);
}
static bool item_pick_page(const sedit::World &w,uint8_t *p);static void person_items(const sedit::World &w,uint8_t *p,double y);   // scenario_editor_scenery.inl
static void detail_slots(const sedit::World &w,uint8_t *p) {
    using namespace gfx;
    if(item_pick_page(w,p))return;   // map1225-6
    if(m.picker) {
        const sedit::PersonField *pf=sedit::person_field(m.picker);
        const unsigned current=pf?sedit::read_person_field(p,*pf):0;
        text(24,284,260,30,std::wstring(pf?pf->label:L"")+L" 고르기",FHead,tone::Title);
        {const Why why(L"이미 비어 있는 칸입니다.");button(292,284,76,30,L"비우기",HAct,ActPickClear,current!=0);}
        button(376,284,80,30,L"닫기",HAct,ActPickClose);
        const bool tactic=m.picker>=sedit::FieldTactic;
        const unsigned first=tactic?sedit::FieldTactic:sedit::FieldTrait,slots=tactic?sedit::TacticSlots:sedit::TraitSlots,max=tactic?sedit::last_tactic():sedit::last_trait();
        std::vector<Row> rows;
        for(unsigned v=1;v<=max;v=tactic?sedit::next_tactic(v):v+1) {
            const std::wstring n=table_name(w,tactic?sedit::off::TacticTable:sedit::off::TraitTable,v,max);
            if(n.empty() || (tactic && !tactic_passes(v)))continue;
            bool used=false;
            for(unsigned k=0;k<slots;++k)if(first+k!=m.picker)if(const sedit::PersonField *o=sedit::person_field(first+k))if(sedit::read_person_field(p,*o)==v)used=true;
            Row r;r.text=n;r.right=used?std::wstring(L"다른 칸에 있음"):tactic && sedit::our_tactic(v)?std::wstring(L"새 전법"):std::to_wstring(v);r.number=v;r.value=static_cast<int>(v);r.selected=v==current;r.dim=used;
            rows.push_back(r);
        }
        double y=make_rows(w,tactic,current,322);if(tactic)y=tactic_filter(y);   // map1225-4
        search_box(LPicker,24,y,432);
        filter_rows(LPicker,rows);
        const double words_y=list_low>0?list_low-108:784;list_box(LPicker,24,y+34,432,words_y-8-(y+34),rows,L"맞는 항목이 없습니다.");
        unsigned show=current;
        if(static_cast<unsigned>(hover_now>>32)==HRow && (static_cast<unsigned>(hover_now)>>16)==LPicker) {const size_t i=static_cast<unsigned>(hover_now)&65535u;if(i<row_values[LPicker].size())show=static_cast<unsigned>(row_values[LPicker][i]);}
        const std::wstring words=show?tactic?tactic_words(w,show):trait_words(w,show):std::wstring();
        words_box(words_y,108,show?slot_name(w,m.picker,show):std::wstring(L"설명"),show?words.empty()?std::wstring(L"효과가 없습니다."):words:std::wstring(L"목록에 마우스를 올리면 무슨 효과인지 보입니다. 누르면 바로 들어갑니다."));
        return;
    }
    const bool fields=sedit::person_field_allowed(w,static_cast<unsigned>(m.person),sedit::FieldTrait);
    label(24,284,120,L"개성");
    label(160,284,296,L"칸을 누르면 목록에서 고릅니다.");
    for(unsigned k=0;k<sedit::TraitSlots;++k)slot(24+(k%3)*146.0,308+(k/3)*36.0,140,sedit::FieldTrait+k,w,p,fields);
    label(24,420,120,L"전법");
    for(unsigned k=0;k<sedit::TacticSlots;++k)slot(24+(k%5)*87.0,444+(k/5)*36.0,81,sedit::FieldTactic+k,w,p,fields);
    person_items(w,p,528);
    para(24,656,432,120,fields?L"칸을 누르면 목록이 열립니다. 목록 맨 위에서 새 개성이나 새 전법을 만들면 이 무장에게 바로 들어갑니다. 이미 있는 것을 이 무장만 다르게 고칠 수도 있습니다."
        :L"사망·미등장 무장의 개성·전법은 「신분」에서 되살린 뒤 고칩니다.",FSmall,tone::Muted);
}
static void detail_relations(const sedit::World &w,uint8_t *p) {
    using namespace gfx;
    const unsigned me=static_cast<unsigned>(m.person);
    if(m.rel_slot>=0) {
        const unsigned k=static_cast<unsigned>(m.rel_slot),cur=sedit::field<uint16_t>(p,sedit::relation_offset(k));
        static const wchar_t *const family[4]={L"부친",L"모친",L"배우자",L"의형제"};
        text(24,284,260,30,(k<16?std::wstring(k<8?L"친애 ":L"혐오 ")+std::to_wstring(k%8+1):std::wstring(family[(k-16)&3]))+L" 고르기",FHead,tone::Title);
        {const Why why(L"이미 비어 있는 칸입니다.");button(292,284,76,30,L"비우기",HAct,ActRelClear,cur!=0);}
        button(376,284,80,30,L"닫기",HAct,ActRelClose);
        const unsigned list_at=k<8?sedit::off::PersonLikes:sedit::off::PersonHates;
        std::vector<Row> rows;
        sedit::each_person(w,[&](unsigned n,uint8_t *o) {
            if(n==me || !sedit::field<uint8_t>(o,sedit::off::PersonStatus))return;
            Row r=officer_row(o,n);r.selected=n==cur;r.order=n;
            if(k<16)for(unsigned j=0;j<8;++j)if(list_at+j*2!=sedit::relation_offset(k) && sedit::field<uint16_t>(p,list_at+j*2)==n) {r.dim=true;r.right=L"이미 있음";}
            rows.push_back(r);
        });
        search_box(LRelPick,24,322,432);
        filter_rows(LRelPick,rows);
        list_box(LRelPick,24,356,432,list_high(356,496),rows,L"맞는 무장이 없습니다.");
        return;
    }
    label(24,284,300,L"친애 (아끼는 무장)");
    button(336,280,120,30,m.mutual?L"서로: 켬":L"서로: 끔",HAct,ActMutual,true,m.mutual);
    for(unsigned k=0;k<8;++k)rel_box(24+(k%2)*219.0,308+(k/2)*34.0,213,k,w,p);
    label(24,448,300,L"혐오 (싫어하는 무장)");
    for(unsigned k=8;k<16;++k)rel_box(24+((k-8)%2)*219.0,472+((k-8)/2)*34.0,213,k,w,p);
    // v11 (user 2026-12-04 「의형제나 배우자 관계, 부/모 관계도 수정」): 부친·모친 / 배우자·의형제
    label(24,612,300,L"가족·의형제");
    for(unsigned k=sedit::RelFather;k<sedit::RelSlots;++k)rel_box(24+((k-16)%2)*219.0,636+((k-16)/2)*34.0,213,k,w,p);
    button(24,712,212,34,L"인연 보기",HAct,ActBonds);
    para(24,754,432,98,L"칸을 누르면 무장을 고릅니다. 「서로」는 친애·혐오에만 씁니다. 배우자는 늘 양쪽에 씁니다. 의형제는 고른 무장의 무리에 들어갑니다. "
        L"「인연 보기」는 이어진 무장을 모두 보여 줍니다.",FSmall,tone::Muted);
}
// v11 rank names (the rank table world +0x78490, 1 황제 .. 12 제독)
static std::wstring rank_title(const sedit::World &w,unsigned rank) {
    const std::wstring n=table_name(w,sedit::RankTable,rank,sedit::RankMax);
    return n.empty()?L"작위 "+std::to_wstring(rank):n;
}
static std::wstring rank_name(const sedit::World &w,unsigned force) {return rank_title(w,sedit::read_force_field(w,force,sedit::ForceFieldRank));}
static void detail_status(const sedit::World &w,uint8_t *p,unsigned st,unsigned loc) {
    using namespace gfx;
    const unsigned id=static_cast<unsigned>(m.person);
    const bool independent=sedit::new_force_allowed(w,id,loc),dead=sedit::revivable(p),home=sedit::home_editable(p);   // v6 등장 도시 (미등장·등장 대기·재야)
    const bool editable=sedit::person_movable(w,id);   // baseid-91: a prisoner too
    const unsigned jail=editable?held_base(w,p):0u,holder=jail?sedit::base_force(w,jail):0u;
    if(list_low<=0) {   // edui1227: the card has these on its own row
    {const Why why(L"군주·도독과 미등장·사망 무장은 옮길 수 없습니다.");button(24,284,102,34,L"이동",HAct,ActMove,editable,m.dest);}{const Why why(L"이미 재야이거나, 재야로 돌릴 수 없는 무장입니다 (군주·도독·미등장·사망).");button(134,284,102,34,L"재야로",HAct,ActFree,editable && st!=sedit::StFree);}
    {const Why why(L"주인이 있는 성에 있는 무장만 포로로 만들 수 있습니다 (군주·도독·미등장·사망 무장은 안 됩니다).");button(244,284,102,34,L"포로로",HAct,ActCapture,holder!=0,m.hold);}{const Why why(L"군주·도독과 미등장·사망 무장은 사망 처리할 수 없습니다.");button(354,284,102,34,L"사망",HAct,ActKill,editable,false,SDanger);}
    {const Why why(L"재야이거나 미등장·사망인 무장만 됩니다.");button(24,326,138,34,dead?L"되살리기":L"재야 거점 옮기기",HAct,ActRevive,dead || st==sedit::StFree,m.revive,SPlain,FSmall);}
    {const Why why(L"미등장·등장 대기·재야 무장만 등장 도시를 바꿀 수 있습니다.");button(171,326,138,34,L"등장 도시 바꾸기",HAct,ActHome,home,m.home_pick,SPlain,FSmall);}{const Why why(L"빈 성에 있는 재야이거나, 군주가 없는 거점에 있고 그 세력에 다른 거점이 남는 무장만 독립합니다. 다른 무장은 세력 화면의 「새 세력 만들기」를 쓰세요.");button(318,326,138,34,L"신세력",HAct,ActNewForce,independent,false,SPlain,FSmall);}
    }
    if(m.hold && !holder)m.hold=false;
    if(m.hold) {
        text(24,372,340,30,L"원소속 세력 고르기",FHead,tone::Title);button(376,372,80,30,L"닫기",HAct,ActDestClose);
        para(24,402,432,44,L"「"+base_name(w,jail)+L"」에 잡힌 포로가 됩니다. 이 성을 가진 「"+force_name(w,holder)+L"」은 고를 수 없습니다.",FSmall,tone::Muted);
        std::vector<Row> rows=from_rows(w,holder,st==sedit::StCaptive?shown_force(w,p):0u);
        search_box(LDest,24,452,432);filter_rows(LDest,rows);list_box(LDest,24,486,432,list_high(486,366),rows,L"고를 수 있는 세력이 없습니다.");
        return;
    }
    if(m.dest || m.revive || m.home_pick) {
        const unsigned now_home=sedit::field<uint16_t>(p,sedit::off::PersonHome);
        text(24,372,340,30,m.home_pick?L"등장 도시 (지금 「"+base_name(w,now_home)+L"」)":m.revive?(dead?L"되살릴 거점 (재야로 둡니다)":L"재야로 머물 거점"):L"옮길 거점",FHead,tone::Title);
        button(376,372,80,30,L"닫기",HAct,ActDestClose);
        std::vector<Row> rows;
        for(unsigned b=1;b<=sedit::LastCity;++b) {
            if(!sedit::base_at(w,b) || (m.home_pick && !sedit::land_base(b)) || (m.dest && b==loc))continue;
            const unsigned owner=sedit::base_force(w,b);if(m.dest && !owner)continue;
            Row r;r.text=base_name(w,b);r.right=force_name(w,owner);r.number=b;r.value=static_cast<int>(b);r.order=b;r.selected=m.home_pick && b==now_home;
            rows.push_back(r);
        }
        search_box(LDest,24,408,432);
        filter_rows(LDest,rows);
        list_box(LDest,24,442,432,list_high(442,410),rows,L"고를 수 있는 거점이 없습니다 (지도에서 눌러도 됩니다).");
        return;
    }
    // v11 (user 2026-12-04 「무장들 거점 태수 우선 설정이나 무장들 관직도 군주 작위따라서 부여할 수 있으면 좋겠어」)
    const unsigned force=sedit::person_force_of(w,p),post=sedit::field<uint8_t>(p,sedit::off::PersonPost),home_base=sedit::field<uint16_t>(p,sedit::off::PersonHome);
    const bool serving=sedit::person_field_allowed(w,id,sedit::FieldPost);
    if(m.post_pick && serving) {
        text(24,372,340,30,L"관직 고르기 (군주 작위 「"+rank_name(w,force)+L"」)",FHead,tone::Title);
        button(376,372,80,30,L"닫기",HAct,ActPostClose);
        std::vector<Row> rows;
        for(unsigned k=1;k<=sedit::MaxPost;++k)if(sedit::post_offered(w,force,k)) {
            const std::wstring n=table_name(w,sedit::PostTable,k,sedit::MaxPost);if(n.empty())continue;
            uint8_t *e=sedit::entry(w,sedit::PostTable,k);
            Row r;r.text=n;r.right=e?rank_title(w,sedit::field<uint8_t>(e,sedit::PostRankReq))+L" 이상":L"";r.number=k;r.value=static_cast<int>(k);r.order=k;r.selected=k==post;
            rows.push_back(r);
        }
        search_box(LPostPick,24,408,432);
        filter_rows(LPostPick,rows);
        list_box(LPostPick,24,442,432,list_high(442,410),rows,L"이 작위로 줄 수 있는 관직이 없습니다.");
        return;
    }
    label(24,372,60,L"관직");
    {const Why why(L"관직은 세력을 섬기는 무장만 가집니다 (군주·재야·포로 등은 없음).");button(84,368,152,30,serving?(post?table_name(w,sedit::PostTable,post,sedit::MaxPost):std::wstring(L"없음")):std::wstring(L"-"),HAct,ActPostPick,serving);}
    const sedit::PersonField *gf=sedit::person_field(sedit::FieldGovernorFirst);
    const bool first=gf && serving && sedit::read_person_field(p,*gf);
    {const Why why(L"세력을 섬기는 무장만 정할 수 있습니다 (군주·재야·포로 등은 없음).");button(244,368,100,30,first?L"태수 우선: 켬":L"태수 우선: 끔",HAct,ActGovFirst,serving,first);}
    {const Why why(L"사는 거점의 세력을 섬기는 무장만 됩니다. 군주·군단장이 사는 거점에는 태수를 둘 수 없습니다.");button(352,368,104,30,L"이 거점 태수로",HAct,ActGovernor,sedit::governor_set_check(w,home_base,id));}
    // local409 공로·랭크·지휘병사/담당지역 선택지 (free choice, no forced troop/area threshold lock)
    const bool merit_ok=sedit::person_field_allowed(w,id,sedit::FieldMerit);
    const sedit::PersonField *fm=sedit::person_field(sedit::FieldMerit),*fmr=sedit::person_field(sedit::FieldMeritRank),
        *fmt=sedit::person_field(sedit::FieldMeritTroops),*fma=sedit::person_field(sedit::FieldMeritArea);
    const int merit=fm?static_cast<int>(sedit::read_person_field(p,*fm))-static_cast<int>(sedit::MeritBias):0;
    const unsigned mrank=fmr?sedit::read_person_field(p,*fmr):0,mtroops=fmt?sedit::read_person_field(p,*fmt):0,marea=fma?sedit::read_person_field(p,*fma):0;
    label(24,406,432,L"공로 (군주 제외 · 수치/랭크/선택지를 따로 고릅니다)");
    {const Why why(L"군주와 아직 나오지 않은 무장은 공로가 없습니다.");num_stepper(24,432,L"시작 공로",merit,-1000,12000,sedit::FieldMerit,merit_ok,68,merit_ok?std::to_wstring(merit):std::wstring(L"없음"),merit_ok);}
    text(262,432,194,28,L"보통 100 · Shift: 1000씩",FTiny,tone::Muted,DT_RIGHT);
    label(24,466,432,L"공로 랭크");
    for(unsigned k=0;k<7;++k){const Why why(L"군주와 아직 나오지 않은 무장은 공로가 없습니다.");button(24+k*62.0,490,58,30,k?std::wstring(sedit::names::merit_rank(k)):std::wstring(L"없음"),HMeritRank,k,merit_ok,merit_ok && mrank==k,SPlain,FSmall);}
    static const wchar_t *const bonus_names[4]={L"없음",L"선택 1",L"선택 2",L"선택 3"};
    text(24,528,76,28,L"지휘병사",FSmall,merit_ok?tone::Muted:tone::Off);
    for(unsigned k=0;k<4;++k){const Why why(L"군주와 아직 나오지 않은 무장은 공로가 없습니다.");button(104+k*89.0,528,84,28,bonus_names[k],HMeritTroops,k,merit_ok,merit_ok && mtroops==k,SPlain,FSmall);}
    text(24,562,76,28,L"담당지역",FSmall,merit_ok?tone::Muted:tone::Off);
    for(unsigned k=0;k<4;++k){const Why why(L"군주와 아직 나오지 않은 무장은 공로가 없습니다.");button(104+k*89.0,562,84,28,bonus_names[k],HMeritArea,k,merit_ok,merit_ok && marea==k,SPlain,FSmall);}
    std::wstring hint;
    if(serving)hint=L"관직은 군주 작위로 줄 수 있는 것만 보입니다. 태수 우선을 켠 무장은 원작이 태수를 다시 고를 때 먼저 태수가 됩니다. 「이 거점 태수로」는 사는 거점의 태수로 바로 정합니다. 컴퓨터 세력 도시는 게임성 「태수우선을 통솔 상위 장수에게」가 켜져 있으면 날마다 다시 정해집니다.\n";
    if(home)hint+=L"등장 도시: 「"+base_name(w,sedit::field<uint16_t>(p,sedit::off::PersonHome))+L"」 (미등장·등장 대기 무장은 이 도시에 나타나고, 재야 무장은 이 도시에 머뭅니다).\n";
    if(!editable)hint+=L"군주·도독과 미등장·사망 무장은 이동·재야·포로·사망을 할 수 없습니다.";
    else if(st==sedit::StCaptive)hint+=(shown_force(w,p)?L"「"+force_name(w,shown_force(w,p))+L"」에서 잡혀 온 포로입니다.":std::wstring(L"원소속 세력이 없는 포로입니다."))+L" 「포로로」를 다시 누르면 원소속 세력을 바꿉니다. 「이동」은 고른 거점 세력의 무장으로 만듭니다.";
    else hint+=holder?L"이동: 다른 세력 거점으로도 옮깁니다. 포로로: 원소속 세력을 고르면 지금 있는 성의 포로가 됩니다.":L"이동: 다른 세력 거점으로도 옮깁니다. 주인 없는 성에서는 포로로 만들 수 없습니다.";
    hint+=dead?L" 되살리기: 고른 거점에 재야로 둡니다. 졸년이 시나리오 시작 연도보다 이르면 시작 연도 + 30년으로, 등장 연도가 늦으면 시작 연도로 함께 고칩니다.":L"";
    hint+=independent?L" 신세력: 이 무장이 지금 거점을 들고 독립합니다. 되돌리기 기록이 지워집니다.":L" 다른 무장·거점으로 세력을 세우려면 세력 탭의 「새 세력 만들기」를 쓰세요.";
    para(24,600,432,252,hint,FSmall,tone::Muted);
}
// v6 진형·정책 (「무장의 진형도 수정할 수 있어야해」, 「무장의 시정이나 이런것도」): formation bits +0x12C, 주의 +0x14C, 정책 +0x14D, 정책 Lv +0x182.
static void detail_policy(const sedit::World &w,uint8_t *p) {
    using namespace gfx;
    const sedit::PersonField *fm=sedit::person_field(sedit::FieldFormation),*fp=sedit::person_field(sedit::FieldPrinciple),*fo=sedit::person_field(sedit::FieldPolicy);
    if(!fm || !fp || !fo)return;
    const unsigned pol=sedit::read_person_field(p,*fo);
    if(m.policy_pick) {   // v8 (user 2026-12-03 「정책도 리스트 하나 띄워서 리스트 보면서 선택할 수 있게」): named policies, a press sets it
        text(24,284,340,30,L"정책 고르기",FHead,tone::Title);
        button(376,284,80,30,L"닫기",HAct,ActPolicyClose);
        label(24,318,432,L"이름이 있는 정책만 보입니다. 누르면 바로 바뀝니다 (되돌리기 가능).");
        std::vector<Row> rows;
        {Row r;r.text=L"없음";r.value=0;r.order=0;r.selected=pol==0;rows.push_back(r);}
        for(unsigned k=1;k<=sedit::MaxPolicy;++k)if(policy_named(w,k)) {
            Row r;r.text=sedit::names::policy_name(w,k);r.value=static_cast<int>(k);r.order=k;r.number=k;r.selected=pol==k;rows.push_back(r);}
        search_box(LPolicyPick,24,344,432);
        sort_or_filter(LPolicyPick,rows);
        list_box(LPolicyPick,24,378,432,list_high(378,474),rows,L"맞는 정책이 없습니다.");
        return;
    }
    const uint32_t mask=sedit::read_person_field(p,*fm);
    label(24,284,432,L"쓸 수 있는 진형 (눌러서 켜고 끕니다)");
    {unsigned i=0;for(unsigned k=1;k<=sedit::FormationLearnMax;++k)if(sedit::formation_officer(k)) {   // local404: 1..10, 14
        button(24+(i%4)*109.0,308+(i/4)*34.0,105,30,formation_label(k),HFormBit,k,true,((mask>>k)&1u)!=0);++i;}}
    label(24,484,432,L"주의");
    const unsigned pr=sedit::read_person_field(p,*fp);
    for(unsigned k=0;k<7;++k) {const wchar_t *n=sedit::names::principle(k);button(24+(k%4)*109.0,508+(k/4)*34.0,105,30,n?std::wstring(n):std::to_wstring(k),HPrinciple,k,true,pr==k);}
    name_stepper(24,584,52,180,L"정책",pol?sedit::names::policy_name(w,pol):std::wstring(L"없음"),0x700,pol>0,pol<sedit::MaxPolicy);
    button(338,584,118,28,L"목록에서 고르기",HAct,ActPolicyPick,true,false,SPlain,FSmall);
    stepper(sedit::FieldPolicyLevel,24,620,w,p,false);
    para(24,660,432,192,L"진형: 이 무장이 이끄는 부대가 고를 수 있는 진형입니다. 주의·정책·정책 Lv는 원작 무장 데이터의 같은 칸입니다. "
        L"정책은 「목록에서 고르기」로 이름을 보며 고릅니다 (−/+는 이름이 있는 정책을 차례로 넘깁니다). 사망·미등장 무장도 고칠 수 있습니다.",FSmall,tone::Muted);
}
static void close_person() {m.person=-1;m.picker=0;m.item_pick=0;m.card_pick=0;m.made=0;m.dest=m.revive=m.home_pick=m.hold=m.policy_pick=m.post_pick=m.face_pick=false;m.voice_pick=0;m.rel_slot=-1;}   // local406: the main tab keeps its tool
static const wchar_t *const inner_descs[sedit::InnerFields]={
    L"군주가 높을수록 개전·공세에 적극적이며, 군사 정책(호전·야망 중 큰 값) 선택에도 쓰입니다.",
    L"높을수록 세력을 잘 배신하지 않으며, 충성 하락 판정과 세력 전력 보정식에 반영됩니다.",
    L"높을수록 내정 정책(호적정비·지역진흥) 선택과 지역 담당관·등용 평가에 반영됩니다.",
    L"물자 성향(금). 높을수록 지역 개발에서 상업(금) 분야를 우선하는 가중치로 쓰입니다.",
    L"물자 성향(군량). 높을수록 지역 개발에서 농업(군량) 분야를 우선하는 가중치로 쓰입니다.",
    L"물자 성향(병사). 높을수록 지역 개발에서 병영(모병) 분야를 우선하는 가중치로 쓰입니다.",
    L"등용·이탈 계열 성향. 등용 가능 판정, 지역 담당관·이탈 및 처형 임계(내정+등용)에 쓰입니다.",
    L"높을수록 외교 판단과 포로 처분 생존 확률(외교+80, 60~100%) 계산에 쓰입니다.",
    L"후한 황실 중시 성향. 높을수록 황실 관련 선택과 군주 이탈 판정에 반영됩니다.",
    L"높을수록 세력 확대 범위가 커지고(+20 이상 행동방침 0), 군사 정책·충성 하락 판정에도 쓰입니다.",
    L"높을수록 책략 정책(화계·종횡·용간) 선택과 군단의 공격 검토·계략 실행 빈도에 쓰입니다.",
    L"높을수록 부대가 건설 커맨드를 실행하는 빈도와 정령철저 등 정책 선택에 반영됩니다."};
static int inner_hover() {   // which 내면 the cursor is on, -1 = none
    const unsigned hid=static_cast<unsigned>(hover_now>>32),harg=static_cast<unsigned>(hover_now&0xFFFFFFFFu);unsigned hf=~0u;
    if(hid==HHover || hid==HMinus || hid==HPlus)hf=harg;
    else if(hid==HName && (harg>>24)==TfNum)hf=harg&0xFFFFFFu;
    return hf>=sedit::FieldInner && hf<sedit::FieldInner+sedit::InnerFields?static_cast<int>(hf-sedit::FieldInner):-1;
}
static bool inner_words(uint8_t *p,double y,double h) {
    using namespace gfx;const int hk=inner_hover();if(hk<0)return false;
    const sedit::PersonField *hf=sedit::person_field(sedit::FieldInner+static_cast<unsigned>(hk));if(!hf)return false;
    const int sv=static_cast<int>(sedit::read_person_field(p,*hf))-static_cast<int>(sedit::InnerBias);
    std::wstring hdr=std::wstring(L"내면 · ")+hf->label+L"   (현재 "+std::to_wstring(sv);if((sv%10)==0)hdr+=L", 원작 "+std::to_wstring((sv+30)/10)+L"단계";
    fill(24,y,432,h,tone::Field);frame(24,y,432,h,tone::Accent);text(34,y+4,412,24,hdr+L")",FSmall,tone::Title);para(34,y+30,412,h-34,inner_descs[hk],FSmall,tone::Text);return true;
}
static void body_person_detail(const sedit::World &w) {
    using namespace gfx;
    const About about(AbPerson,static_cast<unsigned>(m.person));
    const unsigned id=static_cast<unsigned>(m.person);
    uint8_t *p=sedit::person_num(w,id);
    if(!p) {close_person();body_person_list(w);return;}
    if(m.page==5 && (body_face_grid(w,p) || body_voice_list(w,p)))return;   // te1223
    const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus),loc=sedit::field<uint16_t>(p,sedit::off::PersonLocation);
    button(24,200,72,32,L"목록",HBack,0);
    static const wchar_t *const hints[3]={L"성",L"이름",L"자"};static const double at_x[3]={108,196,304},wide[3]={84,104,84};   // user 2026-12-23 「목록 옆에 조의 -> 여기서 바로 수정시키면 안돼?」
    for(unsigned k=0;k<3;++k)text_box(at_x[k],190,wide[k],28,TfText,sedit::TextSurname+k,sedit::person_text(p,sedit::TextSurname+k),hints[k]);
    text(396,194,60,28,L"#"+std::to_wstring(id),FTiny,tone::Muted,DT_RIGHT);
    const unsigned f=shown_force(w,p);
    std::wstring sub=std::wstring(status_word(st))+L"   "+(f?(st==sedit::StCaptive?L"원소속 ":L"")+force_name(w,f):std::wstring(L"무소속"));
    if(loc>=1 && loc<=sedit::LastCity && sedit::base_at(w,loc))sub+=L"   "+base_name(w,loc);
    text(108,219,348,22,sub,FSmall,tone::Muted);
    static const wchar_t *const pages[6]={L"능력·연도",L"개성·전법·명품",L"관계",L"신분",L"진형·정책",L"얼굴·음성"};
    // map1223-55: the two short names give the four long ones the room 「진형·정책」 needs at 2560x1600
    static const double page_at[6]={100.6,177.2,279.8,330.9,382,24},page_wide[6]={74,100,48.5,48.5,74,74};
    for(unsigned k=0;k<6;++k)button(page_at[k],242,page_wide[k],32,pages[k],HPage,k,true,m.page==k,SPlain,FTiny);
    switch(m.page) {
    case 5:body_person_identity(w,p);break;   // te1223
    case 0: {
        for(unsigned k=0;k<5;++k)stepper(sedit::FieldStat+k,24,284+k*32.0,w,p,true);
        stepper(sedit::FieldLoyalty,24,448,w,p,false);
        stepper(sedit::FieldAffinity,236,448,w,p,false);
        label(24,486,432,start_year?L"연도 (시나리오 시작 "+std::to_wstring((session::year?session::year:start_year)+sedit::shown_add_now())+L"년)":std::wstring(L"연도"));
        stepper(sedit::FieldYear,24,510,w,p,false);
        stepper(sedit::FieldYear+1,236,510,w,p,false);
        stepper(sedit::FieldYear+2,24,544,w,p,false);stepper(sedit::FieldJoined,236,544,w,p,false);
        label(24,584,432,L"내면 (−20~20 · 괄호 안은 원작 1~5단계)");
        for(unsigned k=0;k<sedit::InnerFields;++k)stepper(sedit::FieldInner+k,k%2?236.0:24.0,608+(k/2)*32.0,w,p,false);   // local408
        if(!inner_words(p,806,92))
            para(24,806,432,92,L"값은 Shift를 누르면 10씩(내면은 보통 10·Shift로 1씩) 바뀝니다. 능력 상한은 지금 "+std::to_wstring(sedit::live_stat_cap())+
                (sedit::live_stat_cap()>sedit::StatCapBase?L"입니다.":L"입니다. 이 모드에서는 200까지 쓸 수 있습니다. 모드를 다시 설치해 보세요.")+
                L" 내면 항목에 마우스를 올리면 설명이 보입니다.",FSmall,tone::Muted);
        break;
    }
    case 1:detail_slots(w,p);break;
    case 2:detail_relations(w,p);break;
    case 3:detail_status(w,p,st,loc);break;
    default:detail_policy(w,p);break;
    }
}
static void body_create(const sedit::World &w) {   // 「새 세력 만들기」 (v5): ruler -> base -> colour
    using namespace gfx;
    text(24,194,340,30,L"새 세력 만들기",FHead,tone::Title);
    button(376,194,80,30,L"취소",HAct,ActModeCancel);
    std::vector<Row> rows;
    if(!m.new_ruler) {
        label(24,232,432,L"1. 군주가 될 무장 (사망·미등장도 됩니다. 군주·도독·포로는 안 됩니다)");
        sedit::each_person(w,[&](unsigned n,uint8_t *p) {
            const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);
            if(st==sedit::StRuler || st==sedit::StViceroy || st==sedit::StCaptive)return;
            Row r=officer_row(p,n);r.order=n;
            if(const unsigned f=sedit::person_force_of(w,p))r.right=force_name(w,f);
            rows.push_back(r);
        });
        search_box(LNewRuler,24,256,432);
        filter_rows(LNewRuler,rows);
        list_box(LNewRuler,24,290,432,562,rows,L"맞는 무장이 없습니다.");
        return;
    }
    uint8_t *ruler=sedit::person_num(w,m.new_ruler);
    fill(24,232,432,32,tone::Row);
    text(34,232,320,32,L"군주: "+person_name_of(ruler)+L" ("+status_word(ruler?sedit::field<uint8_t>(ruler,sedit::off::PersonStatus):0u)+L")",FBody,tone::AccentHi);
    button(376,234,80,28,L"바꾸기",HAct,ActRulerReset);
    if(!m.new_base) {
        label(24,272,432,L"2. 거점 (빈 성 또는 군주 거점·마지막 거점이 아닌 거점. 지도에서 눌러도 됩니다)");
        for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b)) {
            if(!sedit::new_force_base_ok(w,b))continue;
            const unsigned owner=sedit::base_force(w,b);
            Row r;r.text=base_name(w,b);r.right=owner?force_name(w,owner):std::wstring(L"빈 성");r.number=b;r.value=static_cast<int>(b);r.order=owner?1:0;
            rows.push_back(r);
        }
        search_box(LNewBase,24,296,432);
        sort_or_filter(LNewBase,rows);
        list_box(LNewBase,24,330,432,522,rows,L"쓸 수 있는 거점이 없습니다.");
        return;
    }
    fill(24,272,432,32,tone::Row);
    const unsigned owner=sedit::base_force(w,m.new_base);
    text(34,272,320,32,L"거점: "+base_name(w,m.new_base)+L" ("+(owner?force_name(w,owner):std::wstring(L"빈 성"))+L")",FBody,tone::AccentHi);
    button(376,274,80,28,L"바꾸기",HAct,ActCreateBaseReset);
    std::wstring used;
    if(m.new_color)for(unsigned f=1;f<=sedit::MaxForce;++f)if(uint8_t *fo=sedit::force_alive(w,f)?sedit::force_at(w,f):nullptr)
        if(sedit::field<uint8_t>(fo,sedit::off::ForceColor)==m.new_color) {used=L"「"+force_name(w,f)+L"」과 같은 색";break;}
    num_stepper(24,316,L"3. 색",m.new_color,0,60,0x300,true,52,m.new_color?std::to_wstring(m.new_color):std::wstring(L"자동"));
    text(246,316,210,28,used,FSmall,tone::Muted);
    button(24,360,432,44,L"이 무장으로 새 세력 만들기",HAct,ActCreateGo,true,false,SPrimary);
    std::wstring hint=L"만드는 순서: ";
    const unsigned st=ruler?sedit::field<uint8_t>(ruler,sedit::off::PersonStatus):0u;
    if(sedit::new_force_allowed(w,m.new_ruler,m.new_base))hint+=L"이 무장이 지금 거점을 들고 독립합니다.";
    else {
        if(st==sedit::StGovernor || st==sedit::StPlain)hint+=L"무장을 재야로 돌립니다. ";
        if(owner)hint+=L"거점을 빈 성으로 만듭니다. ";
        if(ruler && sedit::revivable(ruler))hint+=L"무장을 되살립니다 (졸년·등장 연도를 시작 연도에 맞춤). ";
        hint+=L"무장을 거점의 재야로 둔 뒤 원작 독립 함수로 세력을 세웁니다.";
    }
    hint+=L" 만들고 나면 되돌리기 기록이 지워집니다 (금·병량·병사가 함께 움직이기 때문).";
    para(24,416,432,436,hint,FSmall,tone::Muted);
}
// v9 색·외교 (user 2026-12-04 「기존에 있던 세력도 색깔을 바꾸고 싶은데」「세력색은 내가 그 RGB값? … 자유롭게」「세력 외교 설정」): the force's
// colour slot (+0x49, 0..59 of the original colour tables), a free RGB for that slot (palette, both tables) and both-side 우호도 / 동맹.
static std::wstring rgb_text(uint32_t rgb) {return std::to_wstring(rgb>>16)+L","+std::to_wstring((rgb>>8)&255u)+L","+std::to_wstring(rgb&255u);}
static void body_color(const sedit::World &w) {
    using namespace gfx;
    const About about(AbForce,static_cast<unsigned>(m.force_a));
    const unsigned f=static_cast<unsigned>(m.force_a);
    if(!f || !sedit::force_alive(w,f)) {m.force_mode=0;return;}
    text(24,194,340,30,L"「"+force_name(w,f)+L"」 색·외교",FHead,tone::Title);
    button(376,194,80,30,L"닫기",HAct,ActModeCancel);
    const bool pal=palette::available();
    const unsigned slot=sedit::read_force_field(w,f,sedit::ForceFieldColor);
    std::wstring same;
    for(unsigned o=1;o<=sedit::MaxForce;++o)if(o!=f && sedit::force_alive(w,o) && sedit::read_force_field(w,o,sedit::ForceFieldColor)==slot) {same=force_name(w,o);break;}
    label(24,236,432,L"색 (이 시나리오와 그 세이브에만)");
    num_stepper(24,262,L"색 번호",slot,0,sedit::ColorSlotMax,0xB00,true,60);
    if(pal) {
        const uint32_t rgb=palette::read(slot);
        fill(232,262,40,28,rgb);frame(232,262,40,28,tone::Gold);
        text(280,262,176,28,L"RGB "+rgb_text(rgb),FSmall,tone::Text);
    } else text(232,262,224,28,L"색표를 찾지 못해 번호만 바꿉니다.",FSmall,tone::Danger);
    text_box(24,298,200,30,TfColor,0,m.color_text,L"예: 255,0,0 / #FF0000");
    {const Why why(L"색표를 찾지 못해 색 번호만 바꿀 수 있습니다.");button(232,298,108,30,L"이 색으로",HAct,ActColorApply,pal);}
    {const Why why(L"이미 원작 색입니다.");button(348,298,108,30,L"원래 색",HAct,ActColorReset,pal && slot<sedit::ColorSlots && palette::read(slot)!=palette::original(slot));}
    para(24,334,432,40,(same.empty()?std::wstring(L"RGB를 넣으면 이 색 번호의 색을 바꿉니다."):L"「"+same+L"」도 이 색 번호를 씁니다. RGB를 넣으면 빈 번호로 옮겨 이 세력만 바꿉니다.")+
        L" 「원래 색」은 이 번호의 원작 색으로 돌립니다.",FTiny,tone::Muted);
    fill(24,378,432,1,tone::GoldDim);
    label(24,386,432,L"외교 (두 세력에 같은 값을 씁니다)");
    if(m.diplo_other && (m.diplo_other==f || !sedit::force_alive(w,m.diplo_other)))m.diplo_other=0;
    const unsigned o=m.diplo_other;
    {const About both(AbDiplo,f|o<<8);const Why why(L"먼저 아래 목록에서 상대 세력을 고르세요.");
    num_stepper(24,412,L"우호도",o?sedit::read_diplo(w,f,o,sedit::DiploFriend):0,0,sedit::FriendMax,0xB10,o!=0,48);
    num_stepper(244,412,L"동맹",o?sedit::read_diplo(w,f,o,sedit::DiploAlliance):0,0,sedit::AllianceMax,0xB11,o!=0,48);}
    text(24,444,432,24,o?L"「"+force_name(w,o)+L"」과의 관계. 동맹 = 남은 개월, 맺으면 우호도 50 이상.":L"아래 목록에서 상대 세력을 고르세요.",FTiny,tone::Muted);
    std::vector<Row> rows;
    for(unsigned x=1;x<=sedit::MaxForce;++x) {
        if(x==f || !sedit::force_alive(w,x))continue;
        Row r=force_row(w,x);r.order=x;r.selected=o==x;
        const unsigned al=sedit::read_diplo(w,f,x,sedit::DiploAlliance);
        r.right=L"우호 "+std::to_wstring(sedit::read_diplo(w,f,x,sedit::DiploFriend))+(al?L"  동맹 "+std::to_wstring(al)+L"개월":std::wstring());
        rows.push_back(r);
    }
    search_box(LDiplo,24,472,432);
    filter_rows(LDiplo,rows);
    list_box(LDiplo,24,506,432,346,rows,L"다른 세력이 없습니다.");
}
// ---- v11 군단 편제 (force_mode 2; user 2026-12-04 「한 세력내에서 군단 편제도 할 수 있었으면 좋겠어 (1군단 = 군주 직할대, 2군단 군단장
// 2군단 보유성등 ..)」): the force's corps, the bases of the chosen one, 새 군단 / 군단장 바꾸기 / 거점 넣기 / 제1군단에 합치기.
static std::wstring corps_title(const sedit::World &w,unsigned slot) {
    uint8_t *c=sedit::corps_at(w,slot);if(!c)return L"";
    const unsigned order=sedit::field<uint8_t>(c,sedit::off::CorpsOrder);
    return L"제"+std::to_wstring(order)+L"군단"+(order==1?L" (직할)":L"");
}
static std::vector<unsigned> corps_bases(const sedit::World &w,unsigned slot) {
    std::vector<unsigned> out;
    for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b))if(uint8_t *o=sedit::base_at(w,b))if(slot && sedit::field<uint8_t>(o,sedit::off::BaseCorps)==slot)out.push_back(b);
    return out;
}
static void body_corps(const sedit::World &w) {
    using namespace gfx;
    const About about(AbForce,static_cast<unsigned>(m.force_a));
    const unsigned force=static_cast<unsigned>(m.force_a),main=sedit::main_corps(w,force);
    if(!m.corps_sel || sedit::corps_force(w,m.corps_sel)!=force)m.corps_sel=main;
    const unsigned sel=m.corps_sel;
    if(m.corps_pick) {
        static const wchar_t *const titles[5]={L"",L"새 군단의 거점 고르기",L"새 군단장 고르기",L"이 군단에 넣을 거점 고르기",L"새 군단의 군단장 고르기"};
        text(24,194,340,30,m.corps_pick<5?titles[m.corps_pick]:L"",FHead,tone::Title);
        button(376,194,80,30,L"취소",HAct,ActCorpsPickClose);
        std::vector<Row> rows;
        if(m.corps_pick==1) {   // local388: the new corps' base first
            const bool room=sedit::corps_count(w,force)<sedit::MaxCorpsPerForce && sedit::next_corps_order(w,force) && sedit::free_corps_slot(w);
            for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b)) {
                uint8_t *o=sedit::base_at(w,b);if(!o || sedit::base_force(w,b)!=force)continue;
                Row r;r.text=base_name(w,b);r.right=corps_title(w,sedit::field<uint8_t>(o,sedit::off::BaseCorps));r.number=b;r.value=static_cast<int>(b);r.order=b;r.key=r.text;
                if(sedit::base_holds_leader(w,b)) {r.dim=true;r.right=L"군주·군단장이 있음";}
                else if(!room) {r.dim=true;r.right=L"군단 8개 또는 빈 군단 칸 없음";}
                rows.push_back(r);
            }
        } else if(m.corps_pick==3) {
            for(unsigned b=1;b<=sedit::LastCity;b=sedit::next_base(b)) {
                uint8_t *o=sedit::base_at(w,b);if(!o || sedit::base_force(w,b)!=force)continue;
                const unsigned cs=sedit::field<uint8_t>(o,sedit::off::BaseCorps);if(cs==sel)continue;
                Row r;r.text=base_name(w,b);r.right=corps_title(w,cs);r.number=b;r.value=static_cast<int>(b);r.order=b;r.key=r.text;
                if(sedit::base_holds_leader(w,b)) {r.dim=true;r.right=L"군주·군단장이 있음";}
                rows.push_back(r);
            }
        } else {
            sedit::each_person(w,[&](unsigned n,uint8_t *p) {
                const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);
                if(st!=sedit::StGovernor && st!=sedit::StPlain)return;
                if(m.corps_pick==2?sedit::field<uint8_t>(p,sedit::off::PersonCorps)!=sel:sedit::person_force_of(w,p)!=force)return;
                const unsigned home=sedit::field<uint16_t>(p,sedit::off::PersonHome);
                Row r=officer_row(p,n);r.order=n;r.right=base_name(w,home);
                if(m.corps_pick==4 && home!=m.corps_new_base)r.right=base_name(w,home)+L" → "+base_name(w,m.corps_new_base);
                rows.push_back(r);
            });
        }
        search_box(LCorpsPick,24,232,432);
        filter_rows(LCorpsPick,rows);
        list_box(LCorpsPick,24,266,432,586,rows,L"고를 수 있는 항목이 없습니다.");
        return;
    }
    text(24,194,340,30,L"「"+force_name(w,force)+L"」 군단 편제",FHead,tone::Title);
    button(376,194,80,30,L"닫기",HAct,ActModeCancel);
    std::vector<Row> rows;
    for(unsigned cs=1;cs<=sedit::MaxCorps;++cs) {
        uint8_t *c=sedit::corps_at(w,cs);if(!c || sedit::field<uint8_t>(c,sedit::off::CorpsForce)!=force)continue;
        Row r;r.text=corps_title(w,cs);
        r.right=person_name(w,sedit::field<uint16_t>(c,sedit::off::CorpsLeader))+L" · 거점 "+std::to_wstring(corps_bases(w,cs).size());
        r.number=cs;r.value=static_cast<int>(cs);r.order=sedit::field<uint8_t>(c,sedit::off::CorpsOrder);r.selected=cs==sel;r.key=r.text;
        rows.push_back(r);
    }
    std::stable_sort(rows.begin(),rows.end(),[](const Row &a,const Row &b){return a.order<b.order;});   // local392: order 1 first (user 2026-12-05)
    list_box(LCorps,24,232,432,236,rows,L"군단이 없습니다.");
    const bool other=sel && sel!=main;
    {const Why why(L"한 세력의 군단은 8개까지입니다.");button(grid_x(3,0),478,grid_w(3),34,L"새 군단",HAct,ActCorpsNew,sedit::corps_count(w,force)<sedit::MaxCorpsPerForce);}
    {const Why why(L"제1군단은 군주가 맡습니다. 목록에서 다른 군단을 고르세요.");button(grid_x(3,1),478,grid_w(3),34,L"군단장 바꾸기",HAct,ActCorpsLeader,other);}
    {const Why why(L"먼저 목록에서 군단을 고르세요.");button(grid_x(3,2),478,grid_w(3),34,L"거점 넣기",HAct,ActCorpsAddBase,sel!=0);}
    std::wstring names;
    for(unsigned b:corps_bases(w,sel)) {if(!names.empty())names+=L", ";names+=base_name(w,b);}
    label(24,524,432,corps_title(w,sel)+L" 거점");
    para(24,548,432,90,names.empty()?std::wstring(L"없음"):names,FSmall,tone::Text);
    {const Why why(L"이미 제1군단입니다. 목록에서 다른 군단을 고르세요.");button(24,646,212,34,L"제1군단에 합치기",HAct,ActCorpsMerge,other);}
    para(24,692,432,160,L"제1군단은 군주 직할입니다. 새 군단: 고른 무장이 군단장(도독)이 되고 그 무장이 사는 거점이 새 군단으로 갑니다. "
        L"거점 넣기: 다른 군단의 거점을 이 군단으로 옮깁니다. 군주·군단장이 사는 거점은 옮기지 않습니다. 세력당 군단은 8개까지입니다.",FSmall,tone::Muted);
}
// ---- map1224-16 이민족 세우기·규칙 (force_mode 5, the tribe = force_a). Every tribe has its own numbers; who may take its city is the original's rule.
constexpr unsigned TribeArg=0xD80;
static unsigned tribe_land(const sedit::World &w,unsigned f) {
    uint8_t *b=sedit::building_at(w,sedit::tribe_home_city(f)),*h=b?sedit::hex_at(w,sedit::field<uint16_t>(b,sedit::off::BuildingCell)):nullptr;return h?sedit::field<uint16_t>(h,sedit::off::HexArea):0u;
}
static std::wstring grouped(uint32_t v) {std::wstring t=std::to_wstring(v);for(int i=static_cast<int>(t.size())-3;i>0;i-=3)t.insert(static_cast<size_t>(i),1,L',');return t;}
// The tribe comes out only against forces it likes less than 50 (2607E0, 141A4AE80), so a band of robbers starts at 0 with everyone.
static std::vector<sedit::Op> tribe_friends(const sedit::World &w,unsigned force) {
    std::vector<sedit::Op> ops;
    for(unsigned f=1;f<=sedit::MaxForce;++f)if(!tribe_force(f) && sedit::force_alive(w,f) && (sedit::read_diplo(w,force,f,sedit::DiploFriend) || sedit::read_diplo(w,f,force,sedit::DiploFriend)))
        ops.push_back(sedit::Op{sedit::OpKind::ForceDiplo,force,sedit::diplo_b(f,sedit::DiploFriend),0});
    return ops;
}
static void body_tribe(const sedit::World &w) {
    using namespace gfx;
    const unsigned f=static_cast<unsigned>(m.force_a);
    text(24,194,340,30,L"이민족 세우기·규칙",FHead,tone::Title);button(376,194,80,30,L"뒤로",HAct,ActModeCancel);
    static const wchar_t *const known[5]={L"오환",L"선비",L"강",L"산월",L"남만"};
    for(unsigned k=0;k<5;++k) {
        const unsigned t=sedit::TribeForceFirst+k;const bool alive=sedit::force_alive(w,t);const std::wstring n=alive?force_name(w,t):std::wstring(known[k]);
        const Why why(L"이 이민족은 이 시나리오에서 지워졌습니다. 되돌리기로 되살린 뒤에 고칠 수 있습니다.");
        button(24+k*87.0,234,84,34,n,HAct,ActTribe0+k,alive,f==t,SPlain,FSmall);
    }
    if(!sedit::tribe_force_id(f) || !sedit::force_alive(w,f)) {para(24,284,432,60,L"위에서 이민족을 고르세요. 이민족은 원작의 다섯 자리를 옮기고 이름을 바꿔 씁니다.",FSmall,tone::Muted);return;}
    const unsigned city=sedit::tribe_home_city(f),area=tribe_land(w,f);uint8_t *fo=sedit::force_at(w,f);const unsigned ruler=fo?sedit::field<uint16_t>(fo,sedit::off::ForceRuler):0u;
    fill(24,280,432,1,tone::GoldDim);text(24,288,432,26,L"세우기",FSmall,tone::Gold);
    text(24,318,72,30,L"세력 이름",FSmall,tone::Muted);
    if(uint8_t *p=ruler?sedit::person_num(w,ruler):nullptr) {
        const About about(AbPerson,ruler);
        text_box(100,318,116,30,TfText,sedit::TextSurname,sedit::person_text(p,sedit::TextSurname),L"성");
        text_box(222,318,116,30,TfText,sedit::TextSurname+1,sedit::person_text(p,sedit::TextSurname+1),L"이름");
    }
    text(346,318,110,30,L"군주 이름 = 세력",FTiny,tone::Muted);
    text(24,354,72,30,L"성 이름",FSmall,tone::Muted);
    if(area) {const About about(AbArea,area);text_box(100,354,238,30,TfPlace,0,place_shown_name(w,area),L"이름 ("+std::to_wstring(place_name_limit(area))+L"자)");}
    if(tribes::settled(f))text(346,354,110,30,L"옮겨 세움",FTiny,tone::Gold);
    const bool placing=m.tool==ToolTribe;
    {const Why why(L"이민족의 성을 찾지 못했습니다.");button(24,392,212,34,placing?L"지도에서 자리를 누르세요":L"지도에서 자리 고르기",HAct,ActTribePlace,area!=0,placing);}
    const About about(AbForce,f);
    num_stepper(248,395,L"땅 크기",m.place_radius,1,3,0x306);
    button(24,432,212,32,L"무장 고치기",HAct,ActTableForce,true,false,SPlain,FSmall);
    fill(24,476,432,1,tone::GoldDim);text(24,484,432,26,L"이 이민족만의 규칙",FSmall,tone::Gold);
    const sedit::TribeRule *r=tribes::rule(f);
    static const wchar_t *const units[sedit::TribeFields]={L"",L"명",L"%",L"명",L"명",L"%",L"칸"};
    for(unsigned k=sedit::TribeTroops;k<sedit::TribeFields;++k) {
        const bool own=r && r->on(k);const uint32_t v=own?r->value[k]:sedit::tribe_original(k);const sedit::TribeRange &g=sedit::tribe_range(k);
        const Why why(L"다른 모드가 이 규칙을 쓰고 있어 바꿀 수 없습니다.");
        value_stepper(24,516+(k-1)*34.0,92,150,g.label,own?grouped(v)+units[k]:std::wstring(L"원작 ")+sedit::tribe_original_text(k)+units[k],TribeArg+k,v,g.lo,g.hi,!tribes::asked || tribes::hooked(k));
    }
    button(24,726,138,32,L"산적 규칙으로",HAct,ActTribeBandits,true,false,SPlain,FSmall);
    {const Why why(L"이미 모든 세력과 우호도가 0입니다.");button(171,726,138,32,L"모두와 적대로",HAct,ActTribeHostile,!tribe_friends(w,f).empty(),false,SPlain,FSmall);}
    {const Why why(L"이미 원작 규칙입니다.");bool any=false;for(unsigned k=sedit::TribeTroops;k<sedit::TribeFields;++k)any=any || (r && r->on(k));button(318,726,138,32,L"규칙을 원작대로",HAct,ActTribeReset,any,false,SPlain,FSmall);}
    para(24,766,432,92,L"회복: 매달 초 (상한 − 병력)의 몇 %(원작 10~40%). 출진: 시작하고 18~72순(난이도별) 뒤부터 열흘마다의 확률이고, 우호도 50 미만인 이웃에게만 나갑니다. 반응: 적 부대가 이만큼 다가오면 막으러 나옵니다. 둘 다 병사 1만 명 이상일 때만입니다. "
        L"「"+base_name(w,city)+L"」은 원작처럼 플레이어만 차지할 수 있습니다.",FTiny,tone::Muted);
}
#include "scenario_editor_force_page.inl"   // map1224-20..23
#include "scenario_editor_ship_page.inl"   // ships1226
// v12 관직 효과 (user 2026-12-05 「개성은 시나리오 편집기에서 개성 리스트에서 부여할 수 있었으면해」): every post (관직) can give one trait
// to whoever holds it (PostTrait; the DLL answers the original trait reads, see posts in scenario_editor_dll.cpp).
static std::wstring post_trait_label(const sedit::World &w,unsigned post) {
    const unsigned t=posts::read(post);
    if(!t)return L"없음";
    const std::wstring n=table_name(w,sedit::off::TraitTable,t,sedit::MaxTrait);
    return n.empty()?L"#"+std::to_wstring(t):n;
}
static void body_post_fx(const sedit::World &w) {
    using namespace gfx;
    const About about(AbPost,m.post_fx_post);
    std::vector<Row> rows;
    if(!m.post_fx_post) {
        text(24,194,432,30,L"관직 (수치·봉록·개성)",FHead,tone::Title);
        para(24,230,432,46,L"관직을 누르면 지휘병사·봉록(월급)·능력 가산과 개성을 정합니다. 그 관직의 무장은 빈 개성 칸에 그 개성을 가진 것으로 칩니다.",FSmall,tone::Muted);
        for(unsigned k=1;k<=sedit::MaxPost;++k) {
            const std::wstring n=table_name(w,sedit::PostTable,k,sedit::MaxPost);if(n.empty())continue;
            uint8_t *e=sedit::entry(w,sedit::PostTable,k);
            Row r;r.text=n;r.right=L"병 "+std::to_wstring(postdefs::read(e,sedit::PostFieldTroops))+L"  "+post_trait_label(w,k);r.number=k;r.value=static_cast<int>(k);r.order=k;r.selected=posts::read(k)!=0;
            rows.push_back(r);
        }
        search_box(LPostFx,24,282,432);
        filter_rows(LPostFx,rows);
        list_box(LPostFx,24,316,432,536,rows,L"관직이 없습니다.");
        return;
    }
    const unsigned now=posts::read(m.post_fx_post);
    if(!m.post_fx_trait) {   // v12 관직 수치 + its trait
        uint8_t *e=sedit::entry(w,sedit::PostTable,m.post_fx_post);
        text(24,194,340,30,L"「"+table_name(w,sedit::PostTable,m.post_fx_post,sedit::MaxPost)+L"」",FHead,tone::Title);
        button(376,194,80,30,L"뒤로",HAct,ActPostFxBack);
        const Why why(L"게임의 관직 표를 읽지 못해 바꿀 수 없습니다.");
        num_stepper(24,236,L"지휘병사",postdefs::read(e,sedit::PostFieldTroops),sedit::post_field_min(sedit::PostFieldTroops),sedit::PostTroopsMax,0xC00,e!=nullptr,72);
        num_stepper(244,236,L"봉록",postdefs::read(e,sedit::PostFieldSalary),0,sedit::PostSalaryMax,0xC00+sedit::PostFieldSalary,e!=nullptr,64);   // local403
        static const wchar_t *const stats[4]={L"통솔 +",L"무력 +",L"지력 +",L"정치 +"};
        for(unsigned i=0;i<4;++i)num_stepper(i%2?244:24,272+36*(i/2),stats[i],postdefs::read(e,1+i),0,sedit::PostStatMax,0xC01+i,e!=nullptr,64);
        label(24,354,60,L"개성");
        button(84,350,372,30,post_trait_label(w,m.post_fx_post),HAct,ActPostFxTrait);
        para(24,392,432,96,L"지휘병사는 100 단위(Shift 1,000), 봉록·능력은 1 단위(Shift 10)로 바뀝니다. 봉록 × 10 = 그 관직 무장이 매달 받는 금(거점 금에서 나가고, 모자라면 못 받는 무장이 생깁니다). 매력 가산은 원작이 관직 표에서 읽지 않아 뺐습니다. "
            L"관직 수치와 개성은 이 시나리오와 그 세이브에만 쓰입니다.",FSmall,tone::Muted);
        return;
    }
    text(24,194,340,30,L"「"+table_name(w,sedit::PostTable,m.post_fx_post,sedit::MaxPost)+L"」에 줄 개성",FHead,tone::Title);
    button(376,194,80,30,L"뒤로",HAct,ActPostFxBack);
    {Row r;r.text=L"없음 (효과 지우기)";r.value=0;r.order=0;r.selected=now==0;rows.push_back(r);}
    for(unsigned t=1;t<=sedit::MaxTrait;++t) {
        const std::wstring n=table_name(w,sedit::off::TraitTable,t,sedit::MaxTrait);if(n.empty())continue;
        Row r;r.text=n;r.number=t;r.value=static_cast<int>(t);r.order=t;r.selected=t==now;r.right=L"#"+std::to_wstring(t);
        rows.push_back(r);
    }
    search_box(LPostFxPick,24,232,432);
    filter_rows(LPostFxPick,rows);
    list_box(LPostFxPick,24,266,432,586,rows,L"맞는 개성이 없습니다.");
}
static void post_fx_pick(unsigned trait,unsigned post) {
    const sedit::World w=game_world();
    if(!post)return;
    const std::wstring pn=table_name(w,sedit::PostTable,post,sedit::MaxPost);
    if(!live_keyed(std::vector<sedit::Op>{sedit::Op{sedit::OpKind::PostTrait,post,0,trait}},std::vector<Piece>{}))
        session::say(L"관직 효과를 쓰지 못했습니다 (원작 개성 함수에 연결되지 않음).");
    else if(trait)session::say(L"「"+pn+L"」을 가진 무장은 이제 「"+post_trait_label(w,post)+L"」 개성을 가집니다.");
    else session::say(L"「"+pn+L"」의 관직 효과를 지웠습니다.");
    m.post_fx_trait=false;
}
static void step_post_value(unsigned f,int dir,bool shift,unsigned post) {   // v12 관직 수치
    const sedit::World w=game_world();
    uint8_t *e=post?sedit::entry(w,sedit::PostTable,post):nullptr;if(!e || f>=sedit::PostFields)return;
    const long long unit=(f==sedit::PostFieldTroops?100:1)*(shift?10:1),now=postdefs::read(e,f);
    const long long v=std::max<long long>(sedit::post_field_min(f),std::min<long long>(sedit::post_field_max(f),pick(now+dir*unit)));
    if(v==now)return;
    std::vector<Piece> pieces{Piece{e+sedit::PostTroops,sedit::PostStats+4-sedit::PostTroops}};
    if(uint8_t *c=postdefs::codes(e))pieces.push_back(Piece{c,0x14});
    if(!live_keyed(std::vector<sedit::Op>{sedit::Op{sedit::OpKind::PostSet,post,f,static_cast<uint32_t>(v)}},pieces))
        session::say(L"이 값은 원작 관직 표가 되읽지 못해 쓸 수 없습니다.");
}
static void body_traits(const sedit::World &w) {
    using namespace gfx;
    const About about(AbTrait,m.trait);
    if(copy_page(w,AbTrait) || give_page(w,AbTrait,m.trait))return;   // te1223, map1225-4
    if(!m.trait) {
        if(m.table) {para(24,194,432,80,L"표에서 개성을 고르세요. 이름과 발동 조건·대상 조건·효과를 여기서 고칩니다. 고친 개성은 그 개성을 가진 무장 모두에게 듣습니다.",FSmall,tone::Muted);
            {const Why why(L"빈 개성 칸이 없습니다.");button(24,280,432,36,L"새 개성 만들기",HAct,ActNewTrait,free_trait_id(w)!=0);}return;}
        label(24,196,140,L"개성 정의");
        button(grid_x(3,1),192,grid_w(3),32,L"관직 효과 →",HAct,ActPostFx);   // v12; local403: opens the 관직 tab
        {const Why why(L"빈 개성 칸이 없습니다.");button(grid_x(3,2),192,grid_w(3),32,L"새 개성",HAct,ActNewTrait,free_trait_id(w)!=0);}
        std::vector<uint8_t> edited(sedit::LastTrait+1,0);
        for(const sedit::Op &o:edit::current.ops)if((o.kind==sedit::OpKind::TraitDef || o.kind==sedit::OpKind::TraitName || (o.kind==sedit::OpKind::Text && o.b==sedit::TextTraitDesc)) && o.a<=sedit::LastTrait)edited[o.a]=1;
        std::vector<Row> rows;
        for(unsigned t=1;t<=sedit::last_trait();++t) {
            const std::wstring n=table_name(w,sedit::off::TraitTable,t,sedit::last_trait());if(n.empty())continue;
            Row r;r.text=n;r.number=t;r.value=static_cast<int>(t);r.order=t;r.right=(edited[t]?L"고침  #":L"#")+std::to_wstring(t);
            rows.push_back(r);
        }
        search_box(LTraits,24,232,432);
        filter_rows(LTraits,rows);
        list_box(LTraits,24,266,432,586,rows,L"맞는 개성이 없습니다.");
        return;
    }
    uint8_t *t=sedit::trait_at(w,m.trait);
    if(!t) {m.trait=0;return;}
    if(m.trait_pick_field>=0) {   // a list is open: which trait it is for
        back_button(true);text(108,194,250,34,sedit::trait_name(w,m.trait),FHead,tone::Title);text(362,194,94,34,L"#"+std::to_wstring(m.trait),FSmall,tone::Muted,DT_RIGHT);
    }
    if(m.trait_pick_field==TraitShipPick) {trait_ship_page(w);return;}   // ships1226
    if(m.trait_pick_field>=TraitFormPick) {trait_form_page(w);return;}
    if(m.trait_pick_field==1 || m.trait_pick_field==3) {
        const int cur=sedit::read_trait_field(t,static_cast<unsigned>(m.trait_pick_field));
        text(24,238,340,30,L"출신 특정 무장 고르기",FHead,tone::Title);
        button(376,238,80,30,L"닫기",HAct,ActTraitPickClose);
        std::vector<Row> rows;
        sedit::each_person(w,[&](unsigned n,uint8_t *op) {
            const unsigned st=sedit::field<uint8_t>(op,sedit::off::PersonStatus),f=sedit::person_force_of(w,op);
            Row r=officer_row(op,n);r.order=n;r.selected=static_cast<int>(n)==cur;r.stats=false;
            r.right=std::wstring(status_word(st))+(f?L" · "+force_name(w,f):L"")+L"  #"+std::to_wstring(n);
            r.key=r.text+L" "+r.right;
            rows.push_back(r);
        });
        search_box(LTraitPersonPick,24,274,432);
        filter_rows(LTraitPersonPick,rows);
        list_box(LTraitPersonPick,24,308,432,544,rows,L"맞는 무장이 없습니다.");
        return;
    }
    if(m.trait_pick_field==0 || m.trait_pick_field==2 || m.trait_pick_field==5 || m.trait_pick_field==7) {
        const bool cond=m.trait_pick_field<4;
        const unsigned cur=static_cast<unsigned>(sedit::read_trait_field(t,static_cast<unsigned>(m.trait_pick_field)));
        const sedit::names::TraitView view=sedit::names::trait_view(t,m.trait);
        const bool range=sedit::names::range_condition(view.c1);
        const std::wstring title=m.trait_pick_field==0?L"언제, 누구에게 고르기":m.trait_pick_field==2?(range?L"받는 부대 고르기":L"함께 맞아야 할 조건 고르기"):m.trait_pick_field==5?L"효과 고르기":L"효과 하나 더 고르기";
        text(24,238,340,30,title,FHead,tone::Title);
        button(376,238,80,30,L"닫기",HAct,ActTraitPickClose);
        std::vector<Row> rows;
        const unsigned maxk=cond?42u:127u;
        for(unsigned k=0;k<maxk;++k) {
            const wchar_t *kn=cond?sedit::names::trait_condition(k):sedit::names::trait_effect(k);
            if(k && !sedit::names::listed_kind(cond,k))continue;
            Row r;
            // te1223-17/18: what cannot work with the other boxes says so here and can still be picked
            const bool fits=!k || sedit::names::kind_fits(view,static_cast<unsigned>(m.trait_pick_field),k);
            r.text=cond?sedit::names::condition_label(k,m.trait_pick_field==0?0u:1u,range):sedit::names::effect_label(k);
            r.number=k;r.value=static_cast<int>(k);r.order=k;r.right=fits?L"#"+std::to_wstring(k):std::wstring(L"조합 불가");r.selected=k==cur;r.dim=!fits;
            r.key=r.text+L" "+(kn?kn:L"")+L" #"+std::to_wstring(k)+(fits?L"":L" 조합 불가");
            rows.push_back(r);
        }
        search_box(LTraitCondPick,24,274,432);
        filter_rows(LTraitCondPick,rows);
        list_box(LTraitCondPick,24,308,432,544,rows,L"맞는 항목이 없습니다.");
        return;
    }
    trait_head(w,t);trait_words_box(t);   // te1223
    if(wall_open()) {const double keep=bottom;bottom=screen_height()-oy-8;sortie_wall(w,t,860);bottom=keep;}   // edui1227 8-4: the window is longer while a 개성 is open
    if(!m.full_page) {trait_easy(w,t);return;}
    const sedit::names::TraitView view=sedit::names::trait_view(t,m.trait);
    struct Pair {const wchar_t *title;unsigned kind,value;long long lo,hi;bool cond;};
    const bool range=sedit::names::range_condition(view.c1);
    const Pair pairs[4]={{L"언제",0,1,-99999999,99999999,true},{range?L"받는 부대":L"그리고",2,3,-99999999,99999999,true},
        {L"효과",5,6,-32768,32767,false},{L"하나 더",7,8,-32768,32767,false}};
    double y=456;
    for(unsigned k=0;k<4;++k) {
        const Pair &pr=pairs[k];
        const unsigned kind=static_cast<unsigned>(sedit::read_trait_field(t,pr.kind));
        const int value=sedit::read_trait_field(t,pr.value);
        const std::wstring kname=pr.cond?sedit::names::condition_label(kind,k,range):sedit::names::effect_label(kind);
        name_stepper(24,y,84,276,pr.title,kname,0x100+pr.kind,true,true,true,HPick,0x100+pr.kind);
        y+=34;
        // v8 (user 2026-12-03 「발동조건 대상조건은 뭔차이야? 설명좀 써주고」): one line under each condition says whose condition it is
        // (rules_combat_effects.md 27FCB0 / 282B60: condition 1 = the holder's unit, condition 2 = the receiving unit).
        if(pr.cond) {
            text(28,y-4,428,20,pr.kind==0?(range?L"└ 이 개성을 가진 무장의 둘레에 있는 부대가 효과를 받습니다.":L"└ 이 개성을 가진 무장의 부대가 이 상태일 때 효과가 납니다."):
                range?L"└ 둘레 부대 가운데 이 조건에 맞는 부대만 효과를 받습니다.":L"└ 위 조건과 함께 맞아야 합니다. 더 없으면 「일반 부대」로 둡니다.",FTiny,tone::Muted);
            y+=18;
        }
        const bool uses=pr.cond?sedit::names::condition_uses_value(m.trait,kind,k):(kind && (value<1 || !sedit::names::switch_effect(kind)));   // a switch at 0 is off: show its value
        if(uses) {
            if(pr.cond && kind==27) {
                uint8_t *op=value>0?sedit::person_num(w,static_cast<unsigned>(value)):nullptr;
                const std::wstring vt=op?(L"#"+std::to_wstring(value)+L" "+person_name_of(op)):sedit::names::condition_value_text(kind,value);
                name_stepper(24,y,84,172,L"  값",vt,0x100+pr.value,true,true,true,HPick,0x100+pr.value);
                text(360,y,96,28,L"눌러서 선택",FTiny,tone::Muted,DT_RIGHT);
            } else {
                const std::wstring vt=pr.cond?sedit::names::condition_value_text(kind,value):sedit::names::trait_value_text(kind,value);
                value_stepper(24,y,84,172,L"  값",vt,0x100+pr.value,value,pr.lo,pr.hi);
                text(360,y,96,28,L"Shift: 10씩",FTiny,tone::Muted,DT_RIGHT);
            }
            y+=34;
        }
    }
    const bool own_rule=sedit::names::new_trait(m.trait);   // 256..355: the original sets this one itself (names::settled); traits1227: one of ours made from nothing too
    const int self=own_rule?sedit::names::trait_view(t,m.trait).self:sedit::read_trait_field(t,sedit::TraitFieldSelf);
    // +0xB4 (San14Library structs.md runtime trait +0xB4, 2026-12-03 / 12-06 확정): -1 = own unit included (counted without condition check),
    // 0 = own unit excluded, 12 = 1-day duration timer (12 substeps in CPerson +0x186, flags & 4, original #25 일심).
    // v8: shown as 「자기 부대」 (the user did not understand 「발동 제한」).
    text(24,y+2,84,28,L"자기 부대",FSmall,tone::Muted);
    static const int selfs[3]={-1,0,12};
    const wchar_t *const self_names[3]={L"늘 받음",range?L"받지 않음":L"조건대로",L"1일 지속"};
    if(own_rule)text(112,y+2,344,28,std::wstring(self_names[self==-1?0:self==12?2:1])+L" (새 개성은 조건에 맞춰 저절로 정해집니다)",FTiny,tone::Muted);
    else for(unsigned k=0;k<3;++k)button(112+k*(328.0/3+8),y+2,328.0/3,28,self_names[k],HSelf,k,true,self==selfs[k],SPlain,FSmall);
    y+=36;
    // map1224-50 발동 방식 (fixdata +0x9F, San14Library data_formats_game.md 3.22)
    const unsigned flags=static_cast<unsigned>(sedit::read_trait_field(t,sedit::TraitFieldFlags));
    static const wchar_t *const flag_names[5]={L"붉은 글씨",L"전투 중",L"지속",L"곱하기",L"켜짐"};
    text(24,y+2,84,28,L"발동 방식",FSmall,tone::Muted);
    if(own_rule) {std::wstring list;for(unsigned k=0;k<5;++k)if((flags>>k)&1u)list+=(list.empty()?L"":L" · ")+std::wstring(flag_names[k]);text(112,y+2,344,28,(list.empty()?std::wstring(L"없음"):list)+L" (게임이 정합니다)",FTiny,tone::Muted);}
    else for(unsigned k=0;k<5;++k)button(112+k*69.6,y+2,65.6,28,flag_names[k],HAct,ActTraitFlag0+k,true,((flags>>k)&1u)!=0,SPlain,FTiny);
    y+=38;
    if(own_rule) {
        if(BodyBottom-y>=54)para(24,y,432,54,L"칸을 누르면 목록에서 고릅니다. 새 개성의 「자기 부대」는 게임이 조건을 보고 정합니다.",FTiny,tone::Muted);
        return;
    }
    static const wchar_t *const notes[3]={
        L"자기 부대: 「늘 받음」이면 자기 부대는 조건을 보지 않고 늘 효과를 받습니다. 「조건대로」이면 위 조건이 맞을 때만 받습니다. 둘레 부대에게 주는 개성에서는 「받지 않음」입니다. "
        L"「1일 지속」은 원작 「일심」처럼 하루 동안 이어집니다. 조건·효과 칸을 누르면 목록에서 고릅니다. "
        L"게임 안 설명과 자기 부대 값은 원작 공통 데이터라 불러올 때마다 다시 씁니다.",
        L"자기 부대: 「늘 받음」은 조건을 보지 않습니다. 「1일 지속」은 원작 「일심」처럼 하루 동안 이어집니다. 조건·효과 칸을 누르면 목록에서 고릅니다.",
        L"자기 부대: 「늘 받음」은 조건을 보지 않습니다."};
    unsigned pick=0;
    while(pick<2 && para_height(432,notes[pick],FTiny)>BodyBottom-y)++pick;   // the longest note that fits under the rows
    para(24,y,432,BodyBottom-y,notes[pick],FTiny,tone::Muted);
}
static bool cut_face_grid(const sedit::World &w);
static void body_tactics(const sedit::World &w) {
    using namespace gfx;
    const About about(AbTactic,m.tactic);
    if(copy_page(w,AbTactic) || give_page(w,AbTactic,m.tactic))return;   // te1223, map1225-4
    if(!m.tactic) {
        label(24,196,280,L"이 시나리오에만 (새 전법 자리 "+std::to_wstring(sedit::tactic_places_left(w))+L"곳 남음)");
        {const Why why(L"빈 전법 칸이 없습니다.");button(grid_x(3,2),192,grid_w(3),32,L"새 전법",HAct,ActNewTactic,sedit::free_tactic(w)!=0);}
        std::vector<uint8_t> edited(sedit::LastTactic+1,0);
        for(const sedit::Op &o:edit::current.ops)if((o.kind==sedit::OpKind::TacticDef || (o.kind==sedit::OpKind::Text && (o.b==sedit::TextTacticName || o.b==sedit::TextTacticDesc))) && o.a<=sedit::LastTactic)edited[o.a]=1;
        std::vector<Row> rows;
        for(unsigned id=1;id<=sedit::last_tactic();id=sedit::next_tactic(id)) {
            const std::wstring n=table_name(w,sedit::off::TacticTable,id,sedit::last_tactic());if(n.empty() || !tactic_passes(id))continue;
            Row r;r.text=n;r.number=id;r.value=static_cast<int>(id);r.order=id;r.right=sedit::our_tactic(id)?std::wstring(L"새 전법"):(edited[id]?L"고침  #":L"#")+std::to_wstring(id);
            rows.push_back(r);
        }
        const double top=tactic_filter(230);search_box(LTactics,24,top,432);
        filter_rows(LTactics,rows);
        list_box(LTactics,24,top+34,432,852-(top+34),rows,L"맞는 전법이 없습니다.");
        return;
    }
    uint8_t *t=sedit::tactic_at(w,m.tactic);
    if(!t) {m.tactic=0;return;}
    if(cut_face_grid(w))return;   // map1224-62
    if(m.tactic_pick_field>=0 || m.look_pick) {
        back_button(true);
        text(108,194,290,34,sedit::tactic_name(w,m.tactic),FHead,tone::Title);
        if(!sedit::our_tactic(m.tactic))text(396,194,60,34,L"#"+std::to_wstring(m.tactic),FSmall,tone::Muted,DT_RIGHT);
        if(look_page(w))return;   // te1223
    }
    if(m.tactic_pick_field==static_cast<int>(sedit::TacticFieldBase) && sedit::our_tactic(m.tactic)) {   // traits1227-9
        const unsigned cur=sedit::tactic_base(m.tactic);
        text(24,238,340,30,L"바탕 전법 고르기",FHead,tone::Title);button(376,238,80,30,L"닫기",HAct,ActTacticPickClose);
        para(24,270,432,34,L"모드를 끄거나 지우면 무장이 대신 쓰는 원작 전법입니다. 이 전법의 이름과 효과는 바뀌지 않습니다.",FTiny,tone::Muted);
        std::vector<Row> rows;for(unsigned k=1;k<=sedit::MaxTactic;++k) {
            const std::wstring n=sedit::tactic_name(w,k);if(n.empty() || sedit::spare_tactic(k))continue;
            Row r;r.text=n;r.number=k;r.value=static_cast<int>(k);r.order=k;r.selected=k==cur;r.right=family_word(sedit::read_tactic(w,k,sedit::TacticFieldFamily));r.key=n+L" "+r.right;rows.push_back(r);
        }
        search_box(LTacticKindPick,24,308,432);filter_rows(LTacticKindPick,rows);list_box(LTacticKindPick,24,342,432,510,rows,L"맞는 전법이 없습니다.");
        return;
    }
    if(m.tactic_pick_field==0 || m.tactic_pick_field==1) {
        const unsigned cur=sedit::read_tactic_field(t,static_cast<unsigned>(m.tactic_pick_field));
        text(24,238,340,30,m.tactic_pick_field?L"효과 2 고르기":L"효과 1 고르기",FHead,tone::Title);
        button(376,238,80,30,L"닫기",HAct,ActTacticPickClose);
        std::vector<Row> rows;
        for(unsigned k=0;k<sedit::names::TacticKinds;++k) {
            const wchar_t *kn=sedit::names::tactic_kind(k);if(!kn)continue;
            Row r;r.text=kn;r.number=k;r.value=static_cast<int>(k);r.order=k;r.right=L"#"+std::to_wstring(k);r.selected=k==cur;
            rows.push_back(r);
        }
        search_box(LTacticKindPick,24,274,432);
        filter_rows(LTacticKindPick,rows);
        list_box(LTacticKindPick,24,308,432,544,rows,L"맞는 효과가 없습니다.");
        return;
    }
    tactic_head(w);   // te1223
    if(!m.full_page) {tactic_easy(w,t);return;}
    // v6: kind names, range / power in game words (rules_combat_effects 2026-12-03), formation names instead of mask numbers.
    // v7: one block per effect (the two narrow columns cut the words, user 「한글이 너무 꽉끼어」).
    for(unsigned col=0;col<2;++col) {
        const double y=236+col*160.0;
        const unsigned kind=sedit::read_tactic_field(t,col);
        const wchar_t *kn=sedit::names::tactic_kind(kind);
        name_stepper(24,y,84,276,col?L"효과 2":L"효과 1",!kind?std::wstring(L"없음"):kn?std::wstring(kn):L"종류 "+std::to_wstring(kind),0x200+col,kind>0,
            kind<sedit::names::TacticKinds-1,true,HPick,0x200+col);
        const unsigned range=sedit::read_tactic_field(t,2+col);
        value_stepper(24,y+34,84,220,L"  범위",sedit::names::tactic_range_text(kind,range),0x200+2+col,range,0,255,kind!=0);
        for(unsigned row=0;row<2;++row) {   // 치1 (위력·기간·게이지, which 1) first, then 치2 (단계)
            const unsigned which=1-row,f=sedit::tactic_power_field(which,col),v=sedit::read_tactic_field(t,f);
            const wchar_t *pl=sedit::names::tactic_power_label(kind,which);
            value_stepper(24,y+68+row*34.0,84,220,std::wstring(L"  ")+(pl?pl:(which?L"치1":L"치2")),sedit::names::tactic_power_text(kind,which,v),0x200+f,v,0,255,kind!=0);
        }
        text(24,y+132,432,20,L"같은 종류: "+same_kind(w,true,col,kind,m.tactic),FTiny,tone::Muted);
    }
    tactic_rest(w,t);   // te1223
}
// ---- v6 명품 (「우리 명품편집도 넣어야한다. 무장에 명품 배치도 할 수 있어야하고 … 인게임 편집기능보다 더 많은걸」)
// ui1210-36 (user 2026-12-10 「시나리오편집기에서 명품에 개성도 넣을 수 있게 일단 바꿔주고」): a treasure can give one trait to whoever holds it
// (TreasureTrait; the DLL answers the original trait reads, see posts in scenario_editor_dll.cpp).
static std::wstring treasure_trait_label(const sedit::World &w,unsigned id) {
    const unsigned t=posts::read_item(id);
    if(!t)return L"없음";
    const std::wstring n=table_name(w,sedit::off::TraitTable,t,sedit::MaxTrait);
    return n.empty()?L"#"+std::to_wstring(t):n;
}
static void draw_item_now(uint8_t *t,double x,double y,double size);   // scenario_editor_table.inl
static void treasure_trait_pick(unsigned trait,unsigned id) {
    const sedit::World w=game_world();
    if(!id)return;
    const std::wstring tn=treasure_label(w,id);
    if(!live_keyed(std::vector<sedit::Op>{sedit::Op{sedit::OpKind::TreasureTrait,id,0,trait}},std::vector<Piece>{}))
        session::say(L"명품 개성을 쓰지 못했습니다 (원작 개성 함수에 연결되지 않음).");
    else if(trait)session::say(L"「"+tn+L"」을 가진 무장은 이제 「"+treasure_trait_label(w,id)+L"」 개성을 가집니다.");
    else session::say(L"「"+tn+L"」의 개성을 지웠습니다.");
    m.treasure_trait=false;
}
static bool land_page(const sedit::World &w,AboutKind about,unsigned id);   // scenario_editor_scenery.inl
static void body_treasure(const sedit::World &w) {
    using namespace gfx;
    if(land_page(w,AbTreasure,m.treasure))return;   // map1225-4
    const About about(AbTreasure,m.treasure);
    if(!m.treasure) {
        if(m.table) {para(24,194,432,80,L"표에서 명품을 고르세요. 이름·종류·능력·효과·가치·주인·개성을 여기서 고칩니다. 표의 능력값과 가치는 눌러서 바로 쓸 수 있습니다.",FSmall,tone::Muted);
            {const Why why(L"빈 명품 칸이 없습니다.");button(24,280,432,36,L"새 명품 만들기",HAct,ActTreasureNew,sedit::free_treasure_slot(w)!=0);}return;}
        label(24,196,290,L"명품 (이 시나리오에만)");
        {const Why why(L"빈 명품 칸이 없습니다.");button(grid_x(3,2),192,grid_w(3),32,L"새 명품",HAct,ActTreasureNew,sedit::free_treasure_slot(w)!=0);}
        std::vector<Row> rows;
        for(unsigned id=1;id<=sedit::MaxTreasure;++id) {
            uint8_t *t=sedit::treasure_at(w,id);if(!t || !sedit::treasure_kind(t))continue;
            Row r;r.text=treasure_label(w,id);r.number=id;r.value=static_cast<int>(id);r.order=id;
            r.right=treasure_kind_name(sedit::treasure_kind(t))+L"  "+treasure_where(w,t);r.key=r.text+L" "+r.right;
            r.dim=sedit::treasure_fixed(t) || !sedit::treasure_movable(w,id);
            rows.push_back(r);
        }
        search_box(LTreasures,24,232,432);
        sort_or_filter(LTreasures,rows);
        list_box(LTreasures,24,266,432,586,rows,L"맞는 명품이 없습니다.");
        return;
    }
    uint8_t *t=sedit::treasure_at(w,m.treasure);
    if(!t) {m.treasure=0;return;}
    if(m.treasure_give) {
        fit_text(24,194,240,30,L"「"+treasure_label(w,m.treasure)+L"」을 받을 무장",FHead,tone::Title,DT_LEFT);
        if(new_ui) {const Why why(L"이 명품은 옮길 수 없습니다.");button(264,194,104,30,L"땅에 숨기기",HAct,ActItemLand,sedit::treasure_movable(w,m.treasure),false,SPlain,FSmall);}
        button(376,194,80,30,L"닫기",HAct,ActTreasureOwnerClose);
        std::vector<Row> rows;
        sedit::each_person(w,[&](unsigned n,uint8_t *p) {
            const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);
            if(st<sedit::StRuler || st>sedit::StCaptive)return;
            Row r=officer_row(p,n);
            if(const unsigned f=sedit::person_force_of(w,p))r.right=force_name(w,f);
            rows.push_back(r);
        });
        search_box(LTreasureOwner,24,232,432);
        sort_or_filter(LTreasureOwner,rows);
        list_box(LTreasureOwner,24,266,432,586,rows,L"맞는 무장이 없습니다.");
        return;
    }
    if(m.treasure_trait) {   // ui1210-36 명품 개성: the trait list, as the 관직 trait picker
        const unsigned now=posts::read_item(m.treasure);
        text(24,194,340,30,L"「"+treasure_label(w,m.treasure)+L"」에 줄 개성",FHead,tone::Title);
        button(376,194,80,30,L"뒤로",HAct,ActTreasureOwnerClose);
        std::vector<Row> rows;
        {Row r;r.text=L"없음 (개성 지우기)";r.value=0;r.order=0;r.selected=now==0;rows.push_back(r);}
        for(unsigned k=1;k<=sedit::MaxTrait;++k) {
            const std::wstring n=table_name(w,sedit::off::TraitTable,k,sedit::MaxTrait);if(n.empty())continue;
            Row r;r.text=n;r.number=k;r.value=static_cast<int>(k);r.order=k;r.selected=k==now;r.right=L"#"+std::to_wstring(k);
            rows.push_back(r);
        }
        search_box(LTreasureTraitPick,24,232,432);
        filter_rows(LTreasureTraitPick,rows);
        list_box(LTreasureTraitPick,24,266,432,586,rows,L"맞는 개성이 없습니다.");
        return;
    }
    const bool fixed=sedit::treasure_fixed(t),movable=sedit::treasure_movable(w,m.treasure);
    const unsigned st=sedit::field<uint8_t>(t,sedit::off::TreasureState);
    button(24,194,72,34,L"목록",HAct,ActTreasureBack);
    text_box(104,194,250,34,TfTreasure,0,sedit::treasure_name(w,m.treasure),L"이름 (6자)");
    text(362,194,94,34,L"#"+std::to_wstring(m.treasure),FSmall,tone::Muted,DT_RIGHT);
    double d=0;
    if(new_ui) {   // baseid-85: the picture
        d=42;draw_item_now(t,24,236,104);
        text(140,236,196,24,L"지금: "+treasure_where(w,t),FSmall,tone::Text);button(342,234,114,28,L"지도에서 보기",HAct,ActTreasureMap,true,false,SPlain,FTiny);   // map1225-6
        {const Why why(L"옥새·동작, 나오지 않는 원작 명품, 아직 짓지 않은 시문은 옮기지 않습니다. 새 명품은 먼저 종류를 고르세요.");button(140,264,316,34,L"무장에게 주기",HAct,ActTreasureGive,movable);}{const Why why(L"지금 무장이 가진 명품만 빼앗을 수 있습니다.");button(140,304,316,34,L"빼앗아 숨기기",HAct,ActTreasureTake,movable && st==1);}
    } else
    {
    text(24,236,432,24,L"지금: "+treasure_where(w,t),FSmall,tone::Text);
    {const Why why(L"옥새·동작, 나오지 않는 원작 명품, 아직 짓지 않은 시문은 옮기지 않습니다. 새 명품은 먼저 종류를 고르세요.");button(24,264,212,34,L"무장에게 주기",HAct,ActTreasureGive,movable);}
    {const Why why(L"지금 무장이 가진 명품만 빼앗을 수 있습니다.");button(244,264,212,34,L"빼앗아 숨기기",HAct,ActTreasureTake,movable && st==1);}
    }
    const unsigned kind=sedit::treasure_kind(t);
    unsigned v[5];for(unsigned f=0;f<5;++f)v[f]=sedit::read_treasure_field(t,f);
    {const Why why(L"옥새·동작은 원작이 따로 다루므로 바꿀 수 없습니다.");name_stepper(24,310+d,60,240,L"종류",treasure_kind_name(kind),0x500,!fixed && kind>1,!fixed && kind<sedit::treasure_field_max(0),!fixed);}
    const wchar_t *an=sedit::names::ability(v[1]);
    {const Why why(L"옥새·동작은 원작이 따로 다루므로 바꿀 수 없습니다.");name_stepper(24,346+d,60,240,L"능력",an?std::wstring(an):std::to_wstring(v[1]),0x501,!fixed && v[1]>0,!fixed && v[1]<sedit::treasure_field_max(1),!fixed);}
    {const Why why(L"옥새·동작은 원작이 따로 다루므로 바꿀 수 없습니다.");num_stepper(24,382+d,L"능력값",v[2],0,sedit::treasure_field_max(2),0x502,!fixed,60,L"+"+std::to_wstring(v[2]));}
    const wchar_t *en=sedit::names::treasure_effect(v[3]);
    {const Why why(L"옥새·동작은 원작이 따로 다루므로 바꿀 수 없습니다.");name_stepper(24,418+d,60,240,L"효과",en?std::wstring(en):std::to_wstring(v[3]),0x503,!fixed && v[3]>0,!fixed && v[3]<sedit::treasure_field_max(3),!fixed);}
    {const Why why(L"옥새·동작은 원작이 따로 다루므로 바꿀 수 없습니다.");num_stepper(24,454+d,L"가치",v[4],0,sedit::treasure_field_max(4),0x504,!fixed,60);}
    const unsigned give=sedit::read_treasure_field(t,sedit::TreasureFieldGive);   // map1224-81
    {const Why why(L"먼저 종류를 고르세요. 옥새·동작은 바꿀 수 없습니다.");name_stepper(24,490+d,60,240,L"양도",give?L"가능":L"불가",0x500+sedit::TreasureFieldGive,!fixed && kind && give,!fixed && kind && !give,!fixed && kind!=0);}
    d+=36;
    {const Why why(L"먼저 종류를 고르세요. 옥새·동작은 바꿀 수 없습니다.");button(24,496+d,432,34,L"같은 종류 명품의 그림·숨은 값 쓰기",HAct,ActTreasureTemplate,!fixed && kind!=0);}
    label(24,542+d,60,L"개성");   // ui1210-36
    button(84,538+d,372,30,treasure_trait_label(w,m.treasure),HAct,ActTreasureTrait);
    std::wstring hint;
    if(fixed)hint=L"옥새·동작은 원작이 따로 다루므로 바꿀 수 없습니다.";
    else if(!kind)hint=L"새 명품: 먼저 종류를 고르세요. 처음 고를 때 같은 종류 원작 명품의 그림과 숨은 값을 함께 가져옵니다. 그다음 이름 칸을 눌러 이름을 쓰고, 「무장에게 주기」로 주인을 정합니다.";
    else hint=L"주기: 고른 무장이 가집니다. 새로 만든 명품은 주면 바로 나옵니다. 「나오지 않음」인 원작 명품과 「아직 짓지 않은 시문」은 옮기지 않습니다. 빼앗아 숨기기: 주인이 있던 거점 영역에 숨깁니다. 값은 Shift를 누른 채 누르면 10씩 바뀝니다. "
        L"명품 편집은 새 게임이 원작 재구성 전에 적용합니다. 개성: 이 명품을 가진 무장은 빈 개성 칸에 그 개성을 가진 것으로 칩니다(관직 개성 다음 칸). 양도 불가: 포상과 외교 교환 목록에 나오지 않습니다. 가진 세력이 멸망하면 이긴 군주가 가집니다.";
    para(24,580+d,432,272-d,hint,FSmall,tone::Muted);
}
// ---- v6 진형 능력 (「진형에 따른 공군 방어 이동 이런 스탯 값을 반에디터에서 수정할 수 있었거든」)
static void body_formation(const sedit::World &w) {
    if(m.match_open && form_here(w,m.formation)) {body_match(w);return;}
    formation_kinds();if(sedit::ship_number(m.formation))body_ships(w);else body_land(w);   // ships1226: scenario_editor_ship_page.inl
}
// ---- v8 교역 특전 (「그냥 특전 수치만 바꾸면돼」): the ten values of the seven PK foreign techs that have one (캐터펄트술 has none). Common
// data like 진형: written after every load of the edited scenario and its saves, the original put back for any other game.
static void body_trade(const sedit::World &w) {
    using namespace gfx;const About about(AbState,1);
    (void)w;
    label(24,196,432,L"교역 특전 수치 (편집한 시나리오와 그 세이브를 불러올 때마다 씁니다)");
    const bool on=perks::available();
    double y=222;const wchar_t *last=nullptr;bool changed=false;
    for(unsigned i=0;i<sedit::PerkTradeCells;++i) {   // v12: the repair cells are on the 정보 tab
        const sedit::PerkCell &c=sedit::perk_cell(i);
        if(!last || wcscmp(last,c.tech)!=0) {text(24,y,432,24,std::wstring(c.tech)+L" · "+c.country+L"국",FSmall,tone::Gold);y+=24;last=c.tech;}
        const uint32_t v=perks::read(i),o=perks::original(i);
        changed=changed || (on && v!=o);
        num_stepper(24,y,c.label,v,c.lo,c.hi,0x900+i,on,150);
        text(314,y,142,28,L"원래 "+std::to_wstring(o)+c.unit,FSmall,on && v!=o?tone::Gold:tone::Muted);
        y+=32;
    }
    text(24,y,432,24,L"캐터펄트술 · 대진국: 투석진 공격 반경 2 (바꿀 수치 없음)",FSmall,tone::Muted);
    y+=30;
    if(!on)text(24,y,300,32,L"이 실행 파일에서 특전 값을 찾지 못했습니다.",FSmall,tone::Danger);
    {const Why why(L"이미 원래 값이거나, 게임 자료에서 이 수치를 찾지 못했습니다.");button(332,y,124,32,L"원래대로",HAct,ActTradeReset,on && changed);}
    y+=40;
    para(24,y,432,BodyBottom-y,L"효과는 그 외국 기술을 얻은 세력에만 있습니다. 원작은 이 값을 모든 세력이 함께 쓰는 값 하나로 가지므로, 편집한 시나리오와 그 세이브를 "
        L"불러올 때만 바꾸고 다른 게임을 불러오면 원래 값으로 돌립니다. 배율 100은 기술이 없을 때와 같습니다. 값은 Shift를 누른 채 누르면 10씩 바뀝니다.",FTiny,tone::Muted);
}
// ---- v6 시나리오 정보 (「시나리오 설명도 바꿀 수 있어야하고 시나리오 년도랑 사실/가상이것도 수정가능해야해」) and controls (「wasd 로 화면 움직이는것도
// 어디 표시좀 해줘」)
static std::wstring shown_intro() {return session::intro_edited?session::edit_intro:session::base_intro;}
static void intro_box(double x,double y,double w,double h) {
    using namespace gfx;
    const unsigned arg=TfIntro<<8;
    const bool editing=editing_field(TfIntro,0);
    fill(x,y,w,h,tone::Field);
    frame(x,y,w,h,editing?tone::Accent:(hovering(HName,arg)?tone::Gold:tone::GoldDim));
    std::wstring t;
    if(editing) {const size_t c=std::min(m.caret,m.text.size());t=m.text.substr(0,c)+comp_now+L"│"+m.text.substr(c);}
    else t=shown_intro();
    if(t.empty())para(x+10,y+8,w-20,h-16,L"설명을 쓰려면 누르세요.",FSmall,tone::Off);
    else para(x+10,y+8,w-20,h-30,t,FSmall,tone::Text);
    if(editing)text(x+w-90,y+h-22,82,20,std::to_wstring(m.text.size())+L"/"+std::to_wstring(sedit::IntroChars),FTiny,tone::Muted,DT_RIGHT);
    if(!session::blocked)hot(x,y,w,h,HName,arg);
}
// local403 list portraits: a face number by the first officer who has it (+0xA6), else the number.
static std::wstring face_label(const sedit::World &w,unsigned face) {
    if(face==sedit::FaceNone)return L"없음";
    std::wstring out;
    sedit::each_person(w,[&](unsigned n,uint8_t *p) {if(out.empty() && sedit::field<uint16_t>(p,0xA6)==face)out=person_name(w,n);});
    return out.empty()?L"얼굴 #"+std::to_wstring(face):out;
}
constexpr int FaceOriginal=1<<16;   // the 「원래대로」 row of the portrait list
static unsigned face_now(unsigned i) {return session::faces[i]>=0?static_cast<unsigned>(session::faces[i]):session::base_faces[i];}
static void body_face_pick(const sedit::World &w) {
    using namespace gfx;
    text(24,194,340,30,L"목록 초상화 "+std::to_wstring(m.face_slot)+L" 고르기",FHead,tone::Title);
    button(376,194,80,30,L"뒤로",HAct,ActFaceBack);
    std::vector<Row> rows;
    const unsigned now=face_now(m.face_slot-1);
    {Row r;r.text=L"원래대로 ("+face_label(w,session::base_faces[m.face_slot-1])+L")";r.value=FaceOriginal;r.order=0;rows.push_back(r);}
    {Row r;r.text=L"없음";r.value=static_cast<int>(sedit::FaceNone);r.order=1;r.selected=now==sedit::FaceNone;rows.push_back(r);}
    sedit::each_person(w,[&](unsigned n,uint8_t *p) {
        const unsigned face=sedit::field<uint16_t>(p,0xA6);if(!face || face==sedit::FaceNone)return;
        Row r=officer_row(p,n);r.value=static_cast<int>(face);r.order=2+n;r.selected=face==now;r.right=L"얼굴 #"+std::to_wstring(face);
        rows.push_back(r);
    });
    search_box(LFacePick,24,232,432);
    filter_rows(LFacePick,rows);
    list_box(LFacePick,24,266,432,586,rows,L"맞는 무장이 없습니다.");
}
static void body_info(const sedit::World &w) {
    using namespace gfx;
    if(m.face_slot) {body_face_pick(w);return;}   // local403
    label(24,196,432,L"시나리오 설명 (새로시작 목록에 보이는 글, 200자까지. Enter로 마칩니다)");
    intro_box(24,220,432,170);
    const unsigned year=session::year?session::year:session::base_year;
    {const Why why(L"시나리오의 원래 시작 연도를 읽지 못해 바꿀 수 없습니다.");const unsigned add=sedit::shown_add_now();
     num_stepper(24,404,L"시작 연도",year+add,sedit::YearMin,year+sedit::ShownAddMax,0x303,session::base_year!=0,72,std::to_wstring(year+add)+L"년",true);
     num_stepper(244,404,L"표시 +",add,0,sedit::ShownAddMax,0x307,true,46,L"+"+std::to_wstring(add),true);}   // map1224-16 (was: 원래 N년)
    const int fact=session::fact>=0?session::fact:session::base_fact;
    text(24,442,44,28,L"구분",FSmall,tone::Muted);
    button(72,442,78,28,L"사실",HFact,1,true,fact==1);
    button(154,442,78,28,L"가상",HFact,0,true,fact==0);
    {const Why why(L"시나리오의 원래 시작 달을 읽지 못해 바꿀 수 없습니다.");const unsigned month=session::month?session::month:session::base_month;   // map1224-50
     num_stepper(244,442,L"시작 달",month,1,12,0x304,session::base_month!=0,46,std::to_wstring(month)+L"월",true);}
    // local403 목록 초상화 (시나리오 고르기 화면의 얼굴 셋)
    text(24,546,92,30,L"목록 초상화",FSmall,tone::Muted);
    for(unsigned i=0;i<sedit::HeaderFaces;++i)button(120+i*(328.0/3+4),546,328.0/3,30,face_label(w,face_now(i)),HAct,ActFace1+i,true,session::faces[i]>=0,SPlain,FSmall);
    para(24,482,432,62,L"시작 연도와 달은 시작 날짜만 바꿉니다"+(session::base_year?L"(원래 "+std::to_wstring(session::base_year+sedit::shown_add_now())+L"년 "+std::to_wstring(session::base_month)+L"월"+(session::base_fact>=0?session::base_fact?L", 사실)":L", 가상)":L")"):std::wstring())+L". 먼 해(예 1592)로 옮기면 무장의 생년·졸년도 옮길지 묻습니다. 「표시 +」는 함께 옮긴 햇수입니다. 「가상」이면 역사 이벤트가 일어나지 않습니다.",FSmall,tone::Muted);
    // v12 수리 (「수리비」): the repair cost per 순 and the repair amount factor, global .data values like the 교역 cells
    fill(24,582,432,1,tone::GoldDim);
    text(24,590,432,28,L"성·관문 수리 (원작 규칙, 이 시나리오와 그 세이브에만)",FSmall,tone::Gold);
    {const bool on=perks::available();const About about(AbState,1);const Why why(L"게임의 수리 규칙 값에 연결하지 못해 바꿀 수 없습니다.");
     for(unsigned k=0;k<2;++k) {
         const unsigned i=sedit::PerkRepairCost+k;const sedit::PerkCell &c=sedit::perk_cell(i);const uint32_t v=perks::read(i),o=perks::original(i);
         num_stepper(24,620+34*k,c.label,v,c.lo,c.hi,0x900+i,on,112);
         text(282,620+34*k,174,28,L"원래 "+std::to_wstring(o)+c.unit,FSmall,on && v!=o?tone::Gold:tone::Muted);
     }}
    fill(24,692,432,1,tone::GoldDim);
    text(24,698,432,30,L"조작",FHead,tone::Title);
    para(24,730,432,122,L"W·A·S·D: 지도 화면 이동 (이름·설명·찾기 칸에 글을 쓰는 동안에는 움직이지 않습니다)\n"
        L"마우스 휠: 지도 확대·축소 (패널 위에서는 목록 넘기기)\n"
        L"왼쪽 클릭: 붓·도구 쓰기 (지도 클릭은 모두 편집기가 받습니다)\n"
        L"Esc: 도구 멈춤, 도구가 없으면 끝내기\n"
        L"Shift + −/+: 값을 10배씩. 숫자를 누르면 직접 입력 (Enter로 확정)",FSmall,tone::Text);
}
// ---- v7 지역이점 (「지역이점은 … 편집할수 있었으면 좋겠어. 수치나 그런것은 물론 지역이점을 다른 지역이점으로 대체하는것도 가능했으면」)
static std::wstring wide_at(const uint8_t *at,unsigned chars) {
    std::wstring out;for(unsigned i=0;i<chars;++i) {uint16_t c=0;memcpy(&c,at+i*2,2);if(!c)break;out+=static_cast<wchar_t>(c);}
    return out;
}
static unsigned geo_need_first(const geo::Original &o,unsigned id) {   // what it asks for without an edit of it (baseid-105: in the share of the original map)
    if(fixdefs::geo_wanted[id])return fixdefs::geo_wanted[id];
    (void)id;return o.need;
}
static bool geo_edited(const sedit::World &w,unsigned id) {
    uint8_t *g=sedit::geo_at(w,id);const geo::Original *o=geo::original(w,id);if(!g || !o)return false;
    if(memcmp(g+sedit::GeoName,o->name,sizeof(o->name))!=0 || g[sedit::GeoIcon]!=o->icon || geo::read(g,0)!=geo_need_first(*o,id))return true;
    for(unsigned k=0;k<2;++k)if(geo::read(g,1+k)!=o->kind[k] || geo::read(g,3+k)!=o->value[k])return true;
    return false;
}
static std::wstring geo_value_face(unsigned k,unsigned v) {
    if(k==1) {const std::wstring n=sedit::names::tribe_shown(v);if(!n.empty())return n;}
    if(k==2)if(const wchar_t *n=sedit::names::trade_nation(v))return n;
    if(k==0 || k==13)return L"—";
    if(k==5 || k==9)return std::to_wstring(v);
    return std::to_wstring(v)+L"%";
}
static unsigned geo_need_cap(const sedit::World &w,unsigned id,unsigned now) {
    const unsigned cities=sedit::geo_city_count(w,id);
    return std::max(now,cities?std::min(cities,sedit::GeoNeedMax):sedit::GeoNeedMax);
}
static void fit_text(double x,double y,double w,double h,std::wstring t,unsigned face,uint32_t c,UINT align);
// baseid-121 (user 2026-12-19 「지역이점이 예주연주 에 뭐가 묶여있고 예주 점령시 지역이점을 뭘로 바꿀 수 있다 이게 되어야 하는데」): the page goes by the 주. One 주 holds one
// 지역이점 object, so m.geo stays what is edited; its 주, its cities and the number of them are what is shown.
static uint32_t province_colour(unsigned st) {   // map1224-31: eighteen colours that differ from their neighbours in the list
    static const uint8_t c[18][3]={{128,128,128},{232,72,58},{58,141,232},{67,182,73},{242,162,30},{162,91,224},{31,191,184},{232,95,168},{185,201,44},{122,120,240},{224,122,60},{79,201,138},{201,79,107},{47,163,199},{216,178,60},{154,92,184},{111,168,58},{217,140,140}};
    const uint8_t *v=c[st%18];return rgb24(v[0],v[1],v[2]);
}
static std::wstring province_line(const sedit::World &w,unsigned id) {
    uint8_t *g=sedit::geo_at(w,id);if(!g)return {};
    const std::wstring t=sedit::names::geo_description(geo::read(g,1),static_cast<int>(geo::read(g,3)),geo::read(g,2),static_cast<int>(geo::read(g,4)),200);return t.empty()?std::wstring(L"효과 없음"):t;
}
static std::wstring city_words(const sedit::World &w,const std::vector<unsigned> &cities) {std::wstring t;for(unsigned b:cities)t+=(t.empty()?L"":L"·")+base_name(w,b);return t.empty()?std::wstring(L"성 없음"):t;}
static void province_move(const sedit::World &w,unsigned b,unsigned st) {   // from the list or by a press on the map (map1224-31)
    m.province_city=0;
    if(!live_city_province(b,st)) {session::say(L"「"+base_name(w,b)+L"」은 다른 주로 옮길 수 없습니다.");return;}
    m.geo=sedit::state_geo(w,st);m.geo_pick=false;
    session::say(L"「"+base_name(w,b)+L"」을 「"+sedit::state_name(w,st)+L"」(으)로 옮겼습니다. 지역이점은 「"+sedit::geo_name(w,m.geo)+L"」입니다."+fixdefs::geo_news(w,edit::current));
}
static void body_provinces(const sedit::World &w) {
    using namespace gfx;
    if(m.province_city && !sedit::base_at(w,m.province_city))m.province_city=0;
    if(m.province_city) {   // which 주 the city is in
        const unsigned b=m.province_city,now=sedit::state_of(w,b);const About about(AbBase,b);
        text(24,194,340,30,L"「"+base_name(w,b)+L"」이 속할 주",FHead,tone::Title);button(376,194,80,30,L"닫기",HAct,ActProvinceClose);
        para(24,230,432,48,L"목록에서 고르거나 지도에서 옮길 주의 땅을 누르세요. 두 주의 필요한 성 수는 다시 맞춥니다.",FSmall,tone::Muted);
        std::vector<Row> rows;
        for(unsigned st=1;st<=sedit::MaxState;++st)if(const unsigned id=sedit::state_geo(w,st)) {
            Row r;r.text=sedit::state_name(w,st);r.right=L"성 "+std::to_wstring(sedit::state_cities(w,st).size())+L"곳 · "+sedit::geo_name(w,id);r.number=st;r.value=static_cast<int>(st);r.order=st;r.selected=st==now;rows.push_back(r);
        }
        list_box(LProvincePick,24,284,432,17*RowH+4,rows,L"주가 없습니다.");return;
    }
    if(!m.geo) {
        para(24,188,432,24,L"지도의 색과 이름표가 주입니다. 주나 이름표를 누르면 고칩니다.",FSmall,tone::Muted);
        static const struct {double x,w;const wchar_t *name;} cols[4]={{38,74,L"주"},{112,206,L"성"},{318,64,L"필요"},{382,66,L"지역이점"}};
        fill(24,214,432,26,tone::Strip);for(const auto &c:cols)text(c.x,214,c.w,26,c.name,FTiny,tone::Muted);
        std::vector<int> &values=row_values[LGeo];values.clear();double y=240;unsigned over=0,odd=0;
        for(unsigned st=1;st<=sedit::MaxState;++st)if(const unsigned id=sedit::state_geo(w,st)) {
            uint8_t *g=sedit::geo_at(w,id);if(!g)continue;
            const unsigned arg=(LGeo<<16)|static_cast<unsigned>(values.size());const bool hv=hovering(HRow,arg),changed=geo_edited(w,id);if(hv)over=id;
            const std::vector<unsigned> cities=sedit::state_cities(w,st);
            fill(24,y,432,RowH,hv?tone::RowSel:odd++&1u?tone::Field:tone::Paper);
            fill(26,y+3,6,RowH-6,province_colour(st));   // map1224-31: as on the map
            fit_text(cols[0].x,y,cols[0].w-4,RowH,sedit::state_name(w,st),FBody,hv?tone::AccentHi:tone::Text,DT_LEFT);
            fit_text(cols[1].x,y,cols[1].w-6,RowH,city_words(w,cities),FSmall,tone::Muted,DT_LEFT);
            text(cols[2].x,y,cols[2].w,RowH,std::to_wstring(geo::read(g,0))+L" / "+std::to_wstring(cities.size()),FSmall,tone::Text);
            fit_text(cols[3].x,y,cols[3].w,RowH,sedit::geo_name(w,id),FSmall,changed?tone::AccentHi:tone::Text,DT_LEFT);
            hot(24,y,432,RowH,HRow,arg);values.push_back(static_cast<int>(id));y+=RowH;
        }
        frame(24,214,432,y-214,tone::GoldDim);
        para(24,y+8,432,BodyBottom-y-8,over?sedit::state_name(w,sedit::state_with(w,over))+L" · 「"+sedit::geo_name(w,over)+L"」: "+province_line(w,over):
            std::wstring(L"「필요」는 「얻는 데 필요한 성 수 / 그 주의 성 수」입니다. 노란 이름은 고친 지역이점입니다."),FSmall,over?tone::Accent:tone::Muted);
        return;
    }
    uint8_t *g=sedit::geo_at(w,m.geo);const unsigned st=sedit::state_with(w,m.geo);const About about(AbGeo,m.geo);
    if(!g || !st) {m.geo=0;m.geo_pick=false;return;}
    const std::wstring name=sedit::geo_name(w,m.geo),place=sedit::state_name(w,st);
    if(m.geo_pick) {
        text(24,194,340,30,L"「"+place+L"」의 지역이점 고르기",FHead,tone::Title);
        button(376,194,80,30,L"닫기",HAct,ActGeoPickClose);
        std::vector<Row> rows;
        for(unsigned id=1;id<=sedit::MaxGeo;++id)if(const geo::Original *o=geo::original(w,id)) {
            Row r;r.text=wide_at(o->name,sedit::GeoNameChars);r.number=id;r.value=static_cast<int>(id);r.order=id;
            r.right=sedit::names::geo_short_pair(o->kind[0],o->value[0],o->kind[1],o->value[1]);r.key=r.text+L" "+r.right;r.selected=r.text==name;
            rows.push_back(r);
        }
        list_box(LGeoPick,24,232,432,552,rows,L"지역이점이 없습니다.");
        para(24,792,432,62,L"이 주를 얻은 세력은 고른 지역이점의 효과를 받습니다. 이름과 그림도 함께 바뀌고, 필요한 성 수는 그대로 둡니다.",FTiny,tone::Muted);
        return;
    }
    const unsigned need=geo::read(g,0);const std::vector<unsigned> cities=sedit::state_cities(w,st);const geo::Original *first=geo::original(w,m.geo);
    button(24,194,72,34,L"목록",HAct,ActGeoBack);
    {const About whose(AbProvince,st);text(108,194,76,34,L"주 이름",FSmall,tone::Muted);text_box(188,194,268,34,TfText,sedit::TextStateName,place,L"이름 (4자)");}   // map1224-30
    text(24,234,432,26,place+L"의 성 "+std::to_wstring(cities.size())+L"곳 가운데 "+std::to_wstring(need)+L"곳을 가지면 「"+name+L"」을 얻습니다.",FBody,tone::Accent);
    num_stepper(24,264,L"필요한 성 수",need,1,geo_need_cap(w,m.geo,need),0x800,true,108);
    if(first)text(290,264,166,28,need==first->need?std::wstring(L"원작 그대로"):L"원작은 "+std::to_wstring(first->need)+L"곳",FTiny,tone::Muted,DT_RIGHT);
    text(24,298,432,24,L"성 (누르면 다른 주로 옮깁니다)",FSmall,tone::Muted);
    std::vector<Row> rows;
    for(unsigned b:cities) {Row r;r.text=base_name(w,b);r.right=force_name(w,sedit::base_force(w,b))+L"  ▶";r.number=b;r.value=static_cast<int>(b);r.order=b;rows.push_back(r);}
    list_box(LProvinceCity,24,322,432,4*RowH+4,rows,L"이 주에는 성이 없습니다.");
    text(24,462,160,30,L"지역이점 이름",FSmall,tone::Muted);text_box(188,460,268,32,TfText,sedit::TextGeoName,name,L"이름 (4자)");
    fill(24,496,432,58,tone::Field);frame(24,496,432,58,tone::GoldDim);
    para(34,500,412,52,province_line(w,m.geo),FSmall,tone::Text);
    button(24,562,264,34,L"이 주의 지역이점 고르기",HAct,ActGeoPick);
    {const Why why(L"이미 원래 이름·효과·수치입니다.");button(296,562,160,34,L"원래대로",HAct,ActGeoReset,geo_edited(w,m.geo));}
    text(24,604,432,24,L"효과 직접 고치기",FSmall,tone::Muted);
    const unsigned ks[2]={geo::read(g,1),geo::read(g,2)},vs[2]={geo::read(g,3),geo::read(g,4)};
    double y=630;
    for(unsigned e=0;e<2;++e) {
        const wchar_t *kn=sedit::names::geo_kind(ks[e]);
        name_stepper(24,y,84,276,e?L"효과 2":L"효과 1",kn?std::wstring(kn):L"종류 "+std::to_wstring(ks[e]),0x801+e,ks[e]>0,ks[e]<sedit::names::GeoKinds);
        y+=34;
        int lo=0,hi=0;sedit::names::geo_value_range(ks[e],lo,hi);const bool on=ks[e]!=0 && lo<hi;
        {const Why why(ks[e]?L"이 효과에는 바꿀 값이 없습니다.":L"먼저 효과를 고르세요.");value_stepper(24,y,84,172,L"  값",geo_value_face(ks[e],vs[e]),0x803+e,vs[e],lo,hi,on);}
        if(on)text(360,y,96,28,L"Shift: 10씩",FTiny,tone::Muted,DT_RIGHT);
        y+=38;
    }
    text(24,y,100,20,L"게임 안 설명",FTiny,tone::Muted);
    para(24,y+20,432,BodyBottom-y-20,wide_at(g+sedit::GeoDesc,sedit::GeoDescChars),FTiny,tone::Text);
}
static void body_geo(const sedit::World &w) {
    using namespace gfx;
    if(new_ui) {body_provinces(w);return;}
    const About about(AbGeo,m.geo);
    if(!m.geo) {
        para(24,188,432,44,L"주마다 지역이점이 하나씩 있습니다. 편집한 시나리오와 그 세이브에서만 바뀝니다.",FSmall,tone::Muted);
        std::vector<Row> rows;
        for(unsigned id=1;id<=sedit::MaxGeo;++id) {
            uint8_t *g=sedit::geo_at(w,id);if(!g)continue;
            Row r;r.text=sedit::geo_name(w,id);if(r.text.empty())r.text=L"지역이점 "+std::to_wstring(id);
            r.number=id;r.value=static_cast<int>(id);r.order=id;
            r.right=std::wstring(geo_edited(w,id)?L"바뀜  ":L"")+L"도시 "+std::to_wstring(sedit::geo_city_count(w,id))+L"개 중 "+std::to_wstring(geo::read(g,0))+L"개";
            r.key=r.text;
            rows.push_back(r);
        }
        list_box(LGeo,24,234,432,550,rows,L"지역이점이 없습니다.");
        para(24,792,432,62,L"오른쪽 수: 그 지역이점을 가진 주의 도시 수, 그중 몇 개를 가져야 얻는지. 고르면 효과와 수치를 바꿀 수 있습니다.",FTiny,tone::Muted);
        return;
    }
    uint8_t *g=sedit::geo_at(w,m.geo);
    if(!g) {m.geo=0;m.geo_pick=false;return;}
    const std::wstring name=sedit::geo_name(w,m.geo);
    if(m.geo_pick) {
        text(24,194,340,30,L"「"+name+L"」을 바꿀 지역이점",FHead,tone::Title);
        button(376,194,80,30,L"닫기",HAct,ActGeoPickClose);
        std::vector<Row> rows;
        for(unsigned id=1;id<=sedit::MaxGeo;++id)if(const geo::Original *o=geo::original(w,id)) {
            Row r;r.text=wide_at(o->name,sedit::GeoNameChars);r.number=id;r.value=static_cast<int>(id);r.order=id;
            r.right=sedit::names::geo_short_pair(o->kind[0],o->value[0],o->kind[1],o->value[1]);r.key=r.text+L" "+r.right;
            r.selected=id==m.geo;
            rows.push_back(r);
        }
        list_box(LGeoPick,24,232,432,552,rows,L"지역이점이 없습니다.");
        para(24,792,432,62,L"고른 지역이점의 원래 이름·그림·효과·수치를 이 주의 지역이점에 씁니다. 필요한 도시 수는 그대로 둡니다.",FTiny,tone::Muted);
        return;
    }
    const unsigned need=geo::read(g,0),k1=geo::read(g,1),k2=geo::read(g,2),v1=geo::read(g,3),v2=geo::read(g,4);
    const unsigned cities=sedit::geo_city_count(w,m.geo);
    button(24,194,72,34,L"목록",HAct,ActGeoBack);
    text(104,194,250,34,L"「"+name+L"」",FHead,tone::Title);
    text(24,236,432,24,L"이 지역이점이 걸린 주의 도시: "+std::to_wstring(cities)+L"개",FSmall,tone::Text);
    const std::wstring sentence=sedit::names::geo_description(k1,static_cast<int>(v1),k2,static_cast<int>(v2),200);
    fill(24,264,432,64,tone::Field);frame(24,264,432,64,tone::GoldDim);
    para(34,270,412,54,sentence.empty()?std::wstring(L"효과 없음"):sentence,FSmall,tone::Text);
    text(24,334,432,22,L"게임 안 설명",FSmall,tone::Muted);
    para(24,356,432,44,wide_at(g+sedit::GeoDesc,sedit::GeoDescChars),FTiny,tone::Text);
    const unsigned ks[2]={k1,k2},vs[2]={v1,v2};
    double y=408;
    for(unsigned e=0;e<2;++e) {
        const wchar_t *kn=sedit::names::geo_kind(ks[e]);
        name_stepper(24,y,84,276,e?L"효과 2":L"효과 1",kn?std::wstring(kn):L"종류 "+std::to_wstring(ks[e]),0x801+e,ks[e]>0,ks[e]<sedit::names::GeoKinds);
        y+=36;
        int lo=0,hi=0;sedit::names::geo_value_range(ks[e],lo,hi);
        const bool on=ks[e]!=0 && lo<hi;
        value_stepper(24,y,84,172,L"  값",geo_value_face(ks[e],vs[e]),0x803+e,vs[e],lo,hi,on);
        if(on)text(360,y,96,28,L"Shift: 10씩",FTiny,tone::Muted,DT_RIGHT);
        y+=40;
    }
    num_stepper(24,y,L"필요 도시 수",need,1,geo_need_cap(w,m.geo,need),0x800,true,108);
    {std::wstring of=L"(주 도시 "+std::to_wstring(cities)+L"개 중)";
     const geo::Original *first=geo::original(w,m.geo);
     if(first && geo_need_first(*first,m.geo)!=first->need && need==geo_need_first(*first,m.geo))of=L"성 "+std::to_wstring(cities)+L"곳에 맞춤 (원작 "+std::to_wstring(first->need)+L")";
     text(280,y,176,28,of,FTiny,tone::Muted);}
    y+=44;
    button(24,y,264,34,L"다른 지역이점으로 바꾸기",HAct,ActGeoPick);
    {const Why why(L"이미 원래 이름·효과·수치입니다.");button(296,y,160,34,L"원래대로",HAct,ActGeoReset,geo_edited(w,m.geo));}
    y+=46;
    para(24,y,432,BodyBottom-y,L"필요 도시 수: 주 안에서 이만큼 도시를 가진 세력이 이 지역이점을 얻습니다. "
        L"성을 세우거나 지우면 원작 비율대로 저절로 맞추고, 직접 바꾸면 그 값을 씁니다. "
        L"효과를 바꾸면 게임 안 설명도 그 효과로 다시 씁니다 (51자까지). "
        L"교역국·이민족 값은 상대 나라·세력입니다. 편집한 시나리오와 그 세이브에서만 바뀝니다.",FTiny,tone::Muted);
}
// local408 (「원작에 숫자입력기도 같이 띄워주면 좋겠어」): a number pad beside the box being typed (digits, −, ←, 지움, 확인); its keys keep
// the text focus (window procedure) and go through the same text path as the keyboard.
static double pad_floor=DesignH;   // where the panel ends (the new screen's panel is only as high as its page)
static void number_pad() {
    using namespace gfx;
    if(!pad_at.on || m.text_field!=TfNum)return;
    const double keep_ox=ox,keep_oy=oy,keep_bottom=bottom;ox=pad_at.ox;oy=pad_at.oy;bottom=0;
    const double pw=172,ph=210;
    const double px=std::max(16.0,std::min(DesignW-16-pw,pad_at.x+pad_at.w/2-pw/2));
    double py=pad_at.y+32;if(py+oy+ph>pad_floor-12)py=pad_at.y-ph-4;
    fill(px,py,pw,ph,tone::Paper);frame(px,py,pw,ph,tone::Gold,2);
    static const wchar_t *const pad_faces[12]={L"7",L"8",L"9",L"4",L"5",L"6",L"1",L"2",L"3",L"−",L"0",L"←"};
    static const unsigned keys[12]={'7','8','9','4','5','6','1','2','3','-','0',8};
    for(unsigned i=0;i<12;++i)button(px+6+(i%3)*54.0,py+6+(i/3)*40.0,52,36,pad_faces[i],HKey,keys[i]);
    button(px+6,py+166,79,36,L"지움",HKey,1,true,false,SPlain,FSmall);
    button(px+87,py+166,79,36,L"확인",HKey,13,true,false,SPrimary,FSmall);
    ox=keep_ox;oy=keep_oy;bottom=keep_bottom;
}
static void cell_strip(const sedit::World &w,unsigned hex) {   // the hovered cell line above the message
    using namespace gfx;
    fill(24,864,432,28,tone::Strip);
    const std::wstring cell=hex<sedit::HexCount?hover_text(w,hex):std::wstring();
    text(34,864,412,28,cell.empty()?std::wstring(L"W·A·S·D: 화면 이동   휠: 확대·축소   Esc: 도구 멈춤"):cell,FSmall,cell.empty()?tone::Muted:tone::Text);
}
constexpr double PanelTop=86;static void compose_screen(ULONGLONG now);static double screen_height();   // scenario_editor_screen.inl
static void compose(unsigned hex,ULONGLONG now) {
    using namespace gfx;
    if(new_ui) {pad_floor=screen_height();compose_screen(now);return;}
    pad_floor=DesignH;
    const sedit::World w=game_world();
    compose_now=now;
    oy=0;
    for(Bar &x:bars)x.on=false;   // local407
    pad_at.on=false;   // local408
    if(m.tab==TabPerson)m.tab=m.prev_tab==TabPerson?TabBase:m.prev_tab;   // local406: 무장 is its own panel
    ox=m.dock && panel_right?DesignW:0;   // local405: docked, the 무장 panel stands on the map side of the main one
    background();
    frame(0,0,DesignW,DesignH,tone::Gold,2);
    frame(7,7,DesignW-14,DesignH-14,tone::GoldDim);
    // title, delete
    text(24,12,166,44,L"시나리오 편집",FTitle,tone::Title);
    if(!m.dock)button(194,18,80,32,panel_right?L"◀ 무장":L"무장 ▶",HAct,ActDock);   // local406: shows the folded 무장 panel again
    button(280,18,84,32,panel_right?L"◀ 왼쪽":L"오른쪽 ▶",HAct,ActSide);   // v8
    if(!session::file.empty()){const Why why(L"지금은 지울 수 없습니다. 화면 위의 안내를 먼저 보세요.");button(372,18,84,32,now<m.delete_armed?L"정말 삭제":L"삭제",HDelete,0,!session::blocked,false,SDanger);}
    // name field (typed name wins on save; the file name and its list number stay)
    label(24,67,44,L"이름");
    text_box(72,60,384,36,TfName,0,shown_name(),L"",56);
    if(editing_field(TfName,0))text(400,60,50,36,std::to_wstring(m.text.size())+L"/"+std::to_wstring(sedit::NameChars),FTiny,tone::Muted,DT_RIGHT);
    label(24,101,270,base_title.empty()?std::wstring():L"원본 「"+base_title+L"」");
    std::wstring state;uint32_t state_tone=tone::Muted;
    if(session::blocked) {state=L"편집할 수 없는 시나리오";state_tone=tone::Danger;}
    else if(edit::dirty) {state=std::to_wstring(edit::dirty)+L"건 저장 안 함";state_tone=tone::Accent;}
    else state=session::file.empty()?L"아직 저장 안 함":L"저장됨";
    text(296,101,160,22,state,FSmall,state_tone,DT_RIGHT);
    fill(24,132,432,1,tone::GoldDim);diamond(240,132,4,tone::Gold);
    // tabs
    // v7 (「하이라이트 되었을때 글자가 지.. 로 보이면 어떻게해」): two rows, the map and the people first (지형 … 정보, six), the data
    // definitions below (개성 … 지역이점, five, wider). The chosen tab keeps the same face size (parchment and bold only).
    struct TabPlace {int tab;const wchar_t *name;};
    // v8: 교역 joins the second row (six there too); 지역이점 keeps a wider cell so the bold face of the chosen tab never cuts it.
    // local403 (「관직탭을 따로 만들어줬으면해」): 관직 joins the first row (seven there, 60 wide).
    // local406: 무장 left the tab rows (its own panel); the first row has six again (68 wide).
    static const TabPlace places[]={{TabTerrain,L"지형"},{TabArea,L"영역"},{TabBase,L"거점"},{TabForce,L"세력"},{TabPost,L"관직"},{TabInfo,L"정보"},
        {TabTrait,L"개성"},{TabTactic,L"전법"},{TabTreasure,L"명품"},{TabFormation,L"진형"},{TabGeo,L"지역이점"},{TabTrade,L"교역"}};
    static const double low_w[6]={61,61,61,61,101,61};
    constexpr int TopTabs=6,AllTabs=static_cast<int>(sizeof(places)/sizeof(places[0]));
    for(int i=0;i<AllTabs;++i) {
        const bool top=i<TopTabs;const double y=top?142.0:182.0;
        double x=24,tw=68;
        if(top)x=24+i*72.8;
        else {for(int k=TopTabs;k<i;++k)x+=low_w[k-TopTabs]+5;tw=low_w[i-TopTabs];}
        const int t=places[i].tab;const bool sel=m.tab==t,hv=!sel && hovering(HTab,static_cast<unsigned>(t));
        fill(x,y,tw,36,sel?tone::On:(hv?tone::RowSel:tone::Row));
        frame(x,y,tw,36,sel?tone::Gold:tone::GoldDim);
        if(sel)fill(x+8,y+31,tw-16,2,tone::Gold);
        text(x+4,y,tw-8,36,places[i].name,sel?FNum:FBody,sel?tone::OnInk:(hv?tone::Text:tone::Muted),DT_CENTER);
        if(!session::blocked)hot(x,y,tw,36,HTab,static_cast<unsigned>(t));
    }
    oy=BodyShift;bottom=BodyBottom;
    if(session::blocked)para(24,200,432,120,L"이 시나리오는 편집할 수 없습니다. 끝내기를 누르세요.",FBody,tone::Text);
    else switch(m.tab) {
        case TabTerrain:body_terrain();break;
        case TabArea:refresh_counts(w);body_area(w);break;
        case TabBase:body_base(w);break;
        case TabPerson:if(m.person>=0)body_person_detail(w);else body_person_list(w);break;
        case TabForce:body_force(w);break;
        case TabPolicy:body_policy(w);break;
        case TabTrait:body_traits(w);break;
        case TabTactic:body_tactics(w);break;
        case TabTreasure:body_treasure(w);break;
        case TabFormation:body_formation(w);break;
        case TabGeo:body_geo(w);break;
        case TabTrade:body_trade(w);break;
        case TabPost:body_post_fx(w);break;   // local403
        default:body_info(w);break;
    }
    // cell strip, message, footer
    bottom=0;
    cell_strip(w,hex);
    para(24,898,432,62,session::message,FSmall,tone::Accent);   // v7: three lines
    fill(24,964,432,1,tone::GoldDim);
    if(session::file.empty()) {
        {const Why why(L"되돌릴 편집이 없습니다.");button(24,972,112,46,L"되돌리기",HUndo,0,!session::blocked && !edit::undo.empty());}
        {const Why why(L"지금은 저장할 수 없습니다. 화면 위의 안내를 먼저 보세요.");button(144,972,192,46,L"시나리오로 저장",HSave,0,!session::blocked,false,SPrimary);}
        button(344,972,112,46,now<m.exit_armed?L"정말 끝내기":L"끝내기",HExit,0);
    } else {   // v10 (「새로운 슬롯으로 저장 … fork」): an entry that has a file: 저장 = that file, 새로 저장 = a new file and list number
        {const Why why(L"되돌릴 편집이 없습니다.");button(24,972,100,46,L"되돌리기",HUndo,0,!session::blocked && !edit::undo.empty());}
        {const Why why(L"지금은 저장할 수 없습니다. 화면 위의 안내를 먼저 보세요.");button(130,972,104,46,L"저장",HSave,0,!session::blocked,false,SPrimary);}
        {const Why why(L"지금은 저장할 수 없습니다. 화면 위의 안내를 먼저 보세요.");button(240,972,110,46,L"새로 저장",HSave,1,!session::blocked);}
        button(356,972,100,46,now<m.exit_armed?L"정말 끝내기":L"끝내기",HExit,0);
    }
    oy=0;
    if(m.dock && !session::blocked) {   // local405: the docked 무장 panel
        ox=panel_right?0:DesignW;
        frame(0,0,DesignW,DesignH,tone::Gold,2);
        frame(7,7,DesignW-14,DesignH-14,tone::GoldDim);
        text(24,12,250,44,L"무장",FTitle,tone::Title);
        button(grid_x(3,2),18,grid_w(3),32,panel_right?L"접기 ▶":L"◀ 접기",HAct,ActUndock);
        para(24,64,432,100,L"지도에서 성·관문을 누르면 그 거점 무장이 보입니다. 「무장 넣기」를 누르고 무장을 여러 명 고른 뒤, 지도의 성·관문으로 끌어 놓으면 그 거점에 넣습니다 (주인 없는 거점이면 재야).",FSmall,tone::Muted);
        fill(24,140,432,1,tone::GoldDim);
        oy=-40;bottom=BodyBottom+BodyShift;   // 40 higher than the main body: the tab rows of the main panel are not drawn here
        if(m.person>=0)body_person_detail(w);else body_person_list(w);
        bottom=0;oy=0;
        ox=0;
    }
    number_pad();   // local408: last, over both panels
    ox=0;oy=0;
}
// local406: redraw only the cell line into the last whole-panel bitmap and copy those rows. False when the bitmap does not match the
// published raster (then the caller draws the whole panel).
static bool raster_strip(unsigned hex) {
    using namespace gfx;
    if(!have_raster || !bits || width<=0 || height<=0)return false;
    ox=m.dock && panel_right?DesignW:0;oy=0;bottom=0;
    cell_strip(game_world(),hex);
    GdiFlush();
    const int x0=std::max(0,XP(24)),x1=std::min(width,XP(456)),y0=std::max(0,Y(864)),y1=std::min(height,Y(892));
    ox=0;
    AcquireSRWLockExclusive(&lock);
    const bool same=pix_w==width && pix_h==height && pixels.size()==static_cast<size_t>(width)*static_cast<size_t>(height);
    if(same) {
        for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x) {const size_t i=static_cast<size_t>(y)*static_cast<size_t>(width)+static_cast<size_t>(x);pixels[i]=bits[i]|(255u<<24);}
        pix_rev=++raster_serial;if(!pix_rev)pix_rev=++raster_serial;
    }
    ReleaseSRWLockExclusive(&lock);
    return same;
}
static void raster(unsigned hex,ULONGLONG now) {
    int bw=0,bh=0;std::wstring comp;
    AcquireSRWLockShared(&lock);bw=buffer_w;bh=buffer_h;comp=ime_comp;ReleaseSRWLockShared(&lock);
    if(bw<640 || bh<360)return;   // Present has not reported the back buffer yet
    Sig sig{};
    sig.hover=InterlockedCompareExchange(&over_menu,0,0)?0:static_cast<uint64_t>(InterlockedCompareExchange64(&hover_key,0,0));sig.message=session::message.empty()?0:session::message_at;
    sig.rev=rev;sig.hex=hex;sig.dirty=edit::dirty;sig.undo=static_cast<unsigned>(edit::undo.size());sig.ops=static_cast<unsigned>(edit::current.ops.size());
    uint32_t hash=2166136261u;for(wchar_t c:comp)hash=(hash^static_cast<uint32_t>(c))*16777619u;
    sig.comp=hash;sig.flags=(now<m.delete_armed?1u:0u)|(now<m.exit_armed?2u:0u)|(now<m.extinct_armed?4u:0u)|(m.dock?8u:0u);
    if(now<m.tribes_armed)sig.flags|=16u;
    if(new_ui) {   // the cell under the cursor and the messages stand in the guide line
        if(InterlockedCompareExchange(&over_surface,0,0)>=0)sig.hover=0;
        sig.hex=0;sig.message=0;sig.flags=(now<m.tribe_armed?32u:0u)|(now<m.tribes_armed?16u:0u)|(now<m.extinct_armed?4u:0u)|(now<m.kill_armed?128u:0u)|64u;
    }
    sig.focus=static_cast<unsigned>(InterlockedCompareExchange(&text_focus,0,0));
    sig.bw=bw;sig.bh=bh;
    sig.map_rev=map_rev;
    if(have_raster && memcmp(&sig,&last_sig,sizeof(sig))==0)return;
    // local406 (user 2026-12-06 「지형 수정한곳들 렉이 엄청 걸리는데 왜 그러는거야?」): one whole panel costs 30~60 ms at 1920 x 1080 (GDI text
    // and fitting; panel harness), and every new cell under the cursor or every painted cell drew it again, so a moving cursor or a brush
    // stroke dropped the game to 20~40 frames a second (local405 run: the strategy frame 200~860 ms a second while the editor ran).
    // Map-only changes now draw the cell line alone (a strip of the same bitmap); the counts a stroke changes (편집 수, 되돌리기) wait
    // until the map work rests 400 ms. Panel events (rev) and hover still draw the whole panel at once.
    {
        Sig cmp=sig;cmp.hex=last_sig.hex;cmp.ops=last_sig.ops;cmp.dirty=last_sig.dirty;cmp.undo=last_sig.undo;cmp.map_rev=last_sig.map_rev;
        static unsigned seen_ops,seen_dirty,seen_undo,seen_map;static ULONGLONG map_moved_at;
        if(sig.ops!=seen_ops || sig.dirty!=seen_dirty || sig.undo!=seen_undo || sig.map_rev!=seen_map) {
            seen_ops=sig.ops;seen_dirty=sig.dirty;seen_undo=sig.undo;seen_map=sig.map_rev;map_moved_at=now;
        }
        if(have_raster && memcmp(&cmp,&last_sig,sizeof(sig))==0) {
            if(sig.hex!=last_sig.hex && raster_strip(hex))last_sig.hex=sig.hex;
            if(sig.ops==last_sig.ops && sig.dirty==last_sig.dirty && sig.undo==last_sig.undo && sig.map_rev==last_sig.map_rev)return;
            if(now-map_moved_at<400)return;
        }
    }
    const double s=std::min(bw/1920.0,bh/1080.0);double span=m.dock?2:1,tall=DesignH;
    if(new_ui && have_raster && gfx::s==s && last_sig.bw==sig.bw && last_sig.bh==sig.bh && fit_view_on())return;   // edui1227: the panel is not seen under 「얼굴 맞추기」, which changes with every step of a drag
    if(new_ui) {span=1;tall=screen_height();}
    const int w=static_cast<int>(DesignW*span*s+0.5),h=static_cast<int>(tall*s+0.5),margin=static_cast<int>(16*s+0.5),y=span==1 && tall<DesignH?static_cast<int>(PanelTop*s+0.5):(bh-h)/2;   // local405: docked = two panels
    const int x=panel_right?bw-w-margin:margin;   // v8 left / right
    gfx::s=s;
    if(!gfx::ensure(w,h)) {if(raster_logs<3) {++raster_logs;editor_log("scenario_editor_raster",0,static_cast<unsigned>(w)|(static_cast<unsigned>(h)<<16));}return;}
    gfx::make_faces();
    GdiFlush();
    hover_now=sig.hover;comp_now=comp;fresh.clear();
    LARGE_INTEGER q0{},q1{},qf{};QueryPerformanceCounter(&q0);
    compose(hex,now);
    GdiFlush();
    QueryPerformanceCounter(&q1);QueryPerformanceFrequency(&qf);
    {   // local406 diagnostic: whole-panel draws, every 10 s with draws (a = draws, b = total ms | max ms << 16)
        static unsigned draws,total_ms,max_ms;static ULONGLONG window_at;static unsigned windows;
        const unsigned ms=qf.QuadPart?static_cast<unsigned>((q1.QuadPart-q0.QuadPart)*1000/qf.QuadPart):0u;
        ++draws;total_ms+=ms;if(ms>max_ms)max_ms=ms;
        if(!window_at)window_at=now;
        if(now-window_at>=10000) {if(windows<60) {++windows;editor_log("scenario_editor_panel_draws",draws,(total_ms&65535u)|(std::min(max_ms,65535u)<<16));}draws=total_ms=max_ms=0;window_at=now;}
    }
    last_sig=sig;have_raster=true;
    AcquireSRWLockExclusive(&lock);
    const size_t n=static_cast<size_t>(w)*static_cast<size_t>(h);
    pixels.resize(n);
    for(size_t i=0;i<n;++i)pixels[i]=gfx::bits[i]|(255u<<24);   // GDI text leaves alpha 0
    pix_x=x;pix_y=y;pix_w=w;pix_h=h;
    pix_rev=++raster_serial;if(!pix_rev)pix_rev=++raster_serial;
    hots.swap(fresh);
    ReleaseSRWLockExclusive(&lock);
    if(raster_logs<3) {++raster_logs;editor_log("scenario_editor_raster",static_cast<unsigned>(w)|(static_cast<unsigned>(h)<<16),static_cast<unsigned>(bw)|(static_cast<unsigned>(bh)<<16));}
}
// v6 brush badge (「붓을 선택했을때 시각적 효과가 부족해서… 헥스 칠해도 선택한줄도 잘 모르겠어」): the chosen brush and, while the button is
// down, the cells this stroke changed, drawn next to the cursor on the map. Own DIB, so the panel raster stays as it is.
namespace badge {
static HDC dc;
static HBITMAP bitmap;
static HGDIOBJ first_bitmap;
static uint32_t *bits;
static int width,height;
static std::wstring last;
static double last_s;
static uint32_t last_swatch;
static bool ensure(int w,int h) {
    if(dc && bits && width==w && height==h)return true;
    if(!dc) {dc=CreateCompatibleDC(nullptr);if(!dc)return false;SetBkMode(dc,TRANSPARENT);}
    if(bitmap) {SelectObject(dc,first_bitmap);DeleteObject(bitmap);bitmap=nullptr;bits=nullptr;}
    BITMAPINFO bi{};bi.bmiHeader.biSize=sizeof(bi.bmiHeader);bi.bmiHeader.biWidth=w;bi.bmiHeader.biHeight=-h;
    bi.bmiHeader.biPlanes=1;bi.bmiHeader.biBitCount=32;bi.bmiHeader.biCompression=BI_RGB;
    void *p=nullptr;
    bitmap=CreateDIBSection(dc,&bi,DIB_RGB_COLORS,&p,nullptr,0);
    if(!bitmap || !p) {if(bitmap)DeleteObject(bitmap);bitmap=nullptr;return false;}
    HGDIOBJ prev=SelectObject(dc,bitmap);if(!first_bitmap)first_bitmap=prev;
    bits=static_cast<uint32_t *>(p);width=w;height=h;
    return true;
}
static void box(int x0,int y0,int x1,int y1,uint32_t c) {
    x0=std::max(x0,0);y0=std::max(y0,0);x1=std::min(x1,width);y1=std::min(y1,height);
    for(int y=y0;y<y1;++y)for(int x=x0;x<x1;++x)bits[static_cast<size_t>(y)*static_cast<size_t>(width)+static_cast<size_t>(x)]=c;
}
}
static std::wstring carry_words(const sedit::World &w);static void carry_release(unsigned id,unsigned arg,bool over);   // scenario_editor_scenery.inl
static std::wstring drag_words(const sedit::World &w);static unsigned drag_into(const sedit::World &w);static bool grab_press(const Event &e);static void grab_release(const Event &e);static bool grab_stop();static void drag_released(const Event &e);   // scenario_editor_drag.inl
static std::wstring badge_label(const sedit::World &w,uint32_t &swatch) {
    std::wstring s;swatch=0;
    switch(m.tool) {
    case ToolTerrain:
        s=std::wstring(L"지형 붓: ")+sedit::terrain_info(m.terrain).name+(m.radius==1?L" (7칸)":m.radius==2?L" (19칸)":L"");
        swatch=sedit::terrain_info(m.terrain).rgb|(1u<<24);break;
    case ToolNatural: {
        unsigned kinds=0;const sedit::NaturalKind *nk=sedit::natural_kinds(kinds);
        if(m.natural<kinds) {s=std::wstring(L"땅 붓: ")+nk[m.natural].name;swatch=sedit::terrain_info(nk[m.natural].ids[0]).rgb|(1u<<24);}
        break;
    }
    case ToolArea:if(m.area)s=L"영역 붓: "+area_label(w,m.area);break;
    case ToolBaseCells:if(m.area_base)s=L"거점 영역 붓: "+base_name(w,m.area_base);break;
    case ToolAreaTransfer:if(m.area)s=L"넘겨받기 "+std::to_wstring(m.transfer)+L"칸 → "+area_label(w,m.area);break;
    default:break;
    }
    if(new_ui)s.clear();   // baseid-71: the guide line and the marked cells say it
    if(new_ui && (m.drag_on || m.grab.kind))s=drag_words(w);
    else if(m.drag_on && !m.drag_shift && !InterlockedCompareExchange(&over_panel,0,0)) {   // local405: an officer row dragged onto the map
        size_t k=m.drag_sel.size();if(std::find(m.drag_sel.begin(),m.drag_sel.end(),m.drag_person)==m.drag_sel.end())++k;
        s=(k==1?L"「"+person_name(w,m.drag_person)+L"」":std::to_wstring(k)+L"명")+L" → 성·관문에 놓기";swatch=0;
    }
    if(m.carry.on) {const LONG over=InterlockedCompareExchange(&over_surface,0,0);if(!InterlockedCompareExchange(&over_panel,0,0) || over==OverChip) {s=carry_words(w);swatch=0;}}   // map1225-6
    if(!s.empty() && map_down && m.stroke_cells)s+=L"   "+std::to_wstring(m.stroke_cells)+L"칸 칠함";
    return s;
}
static void raster_badge(const sedit::World &w) {
    uint32_t swatch=0;InterlockedExchange(&badge_held,m.drag_on || m.grab.kind?1:0);
    const std::wstring label=josa(badge_label(w,swatch));
    if(label==badge::last && gfx::s==badge::last_s && swatch==badge::last_swatch && (label.empty() || badge_rev))return;   // reset() clears badge_rev
    if(!label.empty() && !gfx::faces[gfx::FSmall])return;   // the panel raster has not made the fonts yet
    badge::last=label;badge::last_s=gfx::s;badge::last_swatch=swatch;
    if(label.empty()) {AcquireSRWLockExclusive(&lock);badge_rev=0;ReleaseSRWLockExclusive(&lock);return;}
    if(!badge::dc && !badge::ensure(8,8))return;
    SelectObject(badge::dc,gfx::faces[gfx::FSmall]);
    SIZE z{};GetTextExtentPoint32W(badge::dc,label.c_str(),static_cast<int>(label.size()),&z);
    const int pad=gfx::X(8),sw=swatch?gfx::X(16):0,t=std::max(1,gfx::line()),bh=z.cy+gfx::X(10);
    const int bw=(z.cx+pad*2+(sw?sw+pad:0)+31)/32*32;   // 32 px steps: the count growing during a stroke keeps the same texture
    if(!badge::ensure(bw,bh))return;
    SelectObject(badge::dc,gfx::faces[gfx::FSmall]);
    badge::box(0,0,bw,bh,tone::Gold);
    badge::box(t,t,bw-t,bh-t,tone::Paper);
    if(sw) {badge::box(pad,(bh-sw)/2,pad+sw,(bh+sw)/2,tone::GoldDim);badge::box(pad+t,(bh-sw)/2+t,pad+sw-t,(bh+sw)/2-t,swatch&0xFFFFFFu);}
    RECT r{pad+(sw?sw+pad:0),0,bw-pad,bh};
    SetTextColor(badge::dc,gfx::cr(tone::Text));
    DrawTextW(badge::dc,label.c_str(),static_cast<int>(label.size()),&r,DT_LEFT|DT_VCENTER|DT_SINGLELINE|DT_NOPREFIX);
    GdiFlush();
    AcquireSRWLockExclusive(&lock);
    const size_t n=static_cast<size_t>(bw)*static_cast<size_t>(bh);
    badge_pixels.resize(n);
    for(size_t i=0;i<n;++i)badge_pixels[i]=badge::bits[i]|(255u<<24);
    badge_w=bw;badge_h=bh;
    badge_rev=++badge_serial;if(!badge_rev)badge_rev=++badge_serial;
    ReleaseSRWLockExclusive(&lock);
}
// ---- actions (edit frame)
static void menu_show_left();   // baseid-32, with the map menu further down
static bool places_owner(unsigned to);static void enter_tab(int tab);static void choose_base(unsigned b);static void choose_area(unsigned a);static int ui_mode();static void made_place(const sedit::World &w,unsigned made);   // scenario_editor_screen.inl
static void set_tab(int tab) {
    m.form_shape=0;
    if(new_ui) {enter_tab(tab);return;}
    if(tab==TabPerson) {m.dock=true;return;}   // local406: 무장 is its own panel
    if(tab!=TabPerson)m.prev_tab=tab;
    m.tab=tab;m.force_mode=0;m.force_open=false;m.force_pick=0;m.force_back=0;
    // local405: the 무장 panel keeps its own page
    m.area_base_pick=m.put_pick=m.treasure_give=m.policy_pick=false;m.put_sel.clear();m.owner_target=0;m.tool_once=false;
    m.match_open=false;m.trait_pick_field=m.tactic_pick_field=-1;m.copy_pick=0;m.look_pick=m.face_pick=false;m.voice_pick=0;
    m.tool=tab==TabPerson && m.person<0?ToolPersonBase:(tab==TabTerrain && m.natural_mode?ToolNatural:ToolNone);
    if(tab==TabBase && m.base_mode==1 && !m.base_detail)m.tool=ToolBaseDetail;
}
static void open_base_detail(unsigned b) {   // local388: 거점 탭 → 거점 상세 of base b
    set_tab(TabBase);m.base_mode=1;m.base_detail=b;m.put_pick=false;m.tool=ToolNone;scroll[LBaseOfficers]=0;m.base_area=0;scroll[LBaseAreas]=0;
}
// local405 「성을 클릭하면 이제 거점상세도 나오고 무장탭도 열리는거지」: a city / gate on the map opens 거점 상세 and the docked 무장 panel
// with that base's officers.
static void open_base_with_people(unsigned b) {
    if(new_ui) {set_tab(TabBase);choose_base(b);return;}
    open_base_detail(b);
    m.dock=true;m.person=-1;m.picker=0;m.dest=m.revive=m.home_pick=m.hold=m.policy_pick=m.post_pick=false;m.rel_slot=-1;
    (void)b;   // local407: the 무장 panel keeps its own filters (거점 상세 lists the base's officers)
}
static void open_person(unsigned number) {
    if(new_ui && ui_mode()!=0)set_tab(TabBase);   // baseid-71: officers live in the 무장 mode
    m.dock=true;   // local406: the 무장 panel shows the officer; the main panel keeps its tab
    m.person=static_cast<int>(number);m.page=new_ui?CardMain:0u;m.picker=0;m.item_pick=0;m.card_pick=0;m.copy_pick=0;m.dest=m.revive=m.home_pick=m.hold=m.policy_pick=m.post_pick=m.face_pick=false;m.voice_pick=0;m.rel_slot=-1;m.tool=ToolNone;
}
static void exit_or_arm(ULONGLONG now,bool esc) {
    if(edit::dirty && now>m.exit_armed) {
        m.exit_armed=now+4000;
        session::say(L"저장하지 않은 편집 "+std::to_wstring(edit::dirty)+(esc?L"건이 있습니다. Esc를 한 번 더 누르면 끝냅니다.":L"건이 있습니다. 끝내기를 한 번 더 누르면 끝냅니다."));
        return;
    }
    m.exit_armed=0;want_exit=true;
}
// 거점 주인 (v5 「빈 성으로」): a ruler's home base is handed over after the ruler moves to another base of his force (one undo step);
// emptying refuses the force's last base (멸망) and a tribe's city (이민족 없애기).
static void apply_base_owner(const sedit::World &w,unsigned b) {
    if(m.owner_force<0) {session::say(L"먼저 새 주인 세력을 고르세요.");return;}
    const unsigned to=static_cast<unsigned>(m.owner_force),from=sedit::base_force(w,b);
    const std::wstring bn=base_name(w,b);
    if(from==to) {session::say(to?L"「"+bn+L"」은 이미 그 세력의 거점입니다.":L"「"+bn+L"」은 이미 "+(sedit::city_number(b)?L"빈 성입니다.":L"주인 없는 관문입니다."));return;}
    unsigned ruler_to=0;const unsigned check=sedit::empty_base_check(w,b,ruler_to);
    if(!to && check==sedit::EmptyTribe) {session::say(L"「"+bn+L"」은 이민족의 도시라 비울 수 없습니다. 세력 탭의 「이민족 없애기」를 쓰세요.");return;}
    if(!to && check==sedit::EmptyLast) {session::say(L"「"+bn+L"」은 「"+force_name(w,from)+L"」의 마지막 거점이라 비울 수 없습니다. 세력 탭의 「멸망」을 쓰세요.");return;}
    std::vector<sedit::Op> ops;
    const bool moved=check==sedit::EmptyRulerHome && ruler_to;
    if(moved)ops.push_back(sedit::Op{sedit::OpKind::RulerMove,from,ruler_to,0});
    ops.push_back(sedit::Op{sedit::OpKind::BaseOwner,b,to,0});
    // local388/391: the model moves the city's gates of the same force with it (sedit::apply_base_owner); here only the message
    std::wstring gates;
    if(from && sedit::city_number(b))for(unsigned g:sedit::city_gates(w,b))if(sedit::base_force(w,g)==from && !sedit::base_holds_leader(w,g))
        gates+=(gates.empty()?L"":L"·")+(L"「"+base_name(w,g)+L"」");
    const std::wstring tail=(moved?L" 군주는 먼저 「"+base_name(w,ruler_to)+L"」로 옮겼습니다.":std::wstring())+(gates.empty()?std::wstring():L" 딸린 관문 "+gates+L"도 함께 "+(to?L"넘겼습니다.":L"비웠습니다."));
    if(live_structure_ops(ops))session::say((to?L"「"+bn+L"」을 「"+force_name(w,to)+L"」에게 넘겼습니다.":L"「"+bn+L"」을 "+(sedit::city_number(b)?L"빈 성으로":L"주인 없는 관문으로")+L" 만들었습니다. 그 거점에 살던 무장은 재야가 됩니다.")+tail);
    else session::say(L"「"+bn+L"」은 넘길 수 없습니다 (세력의 마지막 거점, 군단장이 사는 거점 등).");
}
static void to_prison(const sedit::World &w,unsigned from,unsigned n) {   // baseid-91: where he is, of the force chosen
    uint8_t *p=sedit::person_num(w,n);const unsigned at=p?held_base(w,p):0u;
    if(at && live_structure(sedit::Op{sedit::OpKind::PersonCapture,n,from,at}))session::say(L"「"+person_name(w,n)+L"」을 「"+base_name(w,at)+L"」의 포로로 두었습니다. 원소속은 「"+force_name(w,from)+L"」입니다.");
    else session::say(L"이 무장은 포로로 만들 수 없습니다 (군주·도독은 그대로).");
    m.hold=false;
}
static void move_person(const sedit::World &w,unsigned b,unsigned n) {
    const unsigned f=sedit::base_force(w,b);
    if(!b || !f || !n) {session::say(L"주인 없는 거점으로는 옮길 수 없습니다.");return;}
    const std::wstring name=person_name(w,n);
    if(live_structure(sedit::Op{sedit::OpKind::PersonMove,n,f,b}))
        session::say(L"「"+name+L"」을 「"+base_name(w,b)+L"」(「"+force_name(w,f)+L"」)으로 옮겼습니다.");
    else session::say(L"옮길 수 없습니다 (군주·도독은 그대로).");
    m.dest=false;m.tool=ToolNone;
}
// Years before a revive: 졸년 after the start year (+30) and 등장 not after it, so the officer is not removed again at once.
static void year_fixes(uint8_t *p,unsigned n,std::vector<sedit::Op> &ops) {
    sedit::year_fix_ops(p,n,session::year?session::year:start_year,ops);   // map1224-16: the year the scenario begins now
}
static void revive_to(const sedit::World &w,unsigned b,unsigned n) {
    if(!n || !sedit::base_at(w,b)) {session::say(L"거점을 고르세요.");return;}
    uint8_t *p=sedit::person_num(w,n);if(!p)return;
    const bool dead=sedit::revivable(p);
    std::vector<sedit::Op> ops;
    if(dead)year_fixes(p,n,ops);
    ops.push_back(sedit::Op{sedit::OpKind::PersonRevive,n,b,0});
    if(live_structure_ops(ops))session::say(L"「"+person_name_of(p)+(dead?L"」을 되살려 「":L"」을 「")+base_name(w,b)+L"」의 재야로 두었습니다.");
    else session::say(L"이 무장은 거점에 둘 수 없습니다.");
    m.revive=false;m.tool=ToolNone;
}
// ---- v6 actions
// 무장 넣기: a dead / not yet appeared officer is revived (years fixed) first; then he joins the base's force (PersonMove), or stays there
// as 재야 when the base has no owner. One undo step.
// v8: the ops of one officer (false = 군주·도독·포로 or no such officer); dead = he is revived first.
static bool put_ops(const sedit::World &w,unsigned n,unsigned b,std::vector<sedit::Op> &ops,bool &dead,[[maybe_unused]] unsigned as=0) {
    uint8_t *p=sedit::person_num(w,n);if(!p || !sedit::base_at(w,b) || put_refused(p))return false;
    // baseid-89, 126: as = what he becomes there: 0 the holder's officer, 1 a prisoner (of the force he serves now), 2 재야 - whoever he is
    if(as==1) {
        if(send_refused(w,p,b,as))return false;
        ops.push_back(sedit::Op{sedit::OpKind::PersonCapture,n,sedit::field<uint8_t>(p,sedit::off::PersonStatus)==sedit::StCaptive?shown_force(w,p):0u,jail_of(w,b)});return true;
    }
    const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus),f=sedit::base_force(w,b);
    dead=sedit::revivable(p);
    if(dead) {year_fixes(p,n,ops);ops.push_back(sedit::Op{sedit::OpKind::PersonRevive,n,b,0});}
    if(f && as!=2)ops.push_back(sedit::Op{sedit::OpKind::PersonMove,n,f,b});
    else if(!dead) {
        if(st==sedit::StGovernor || st==sedit::StPlain || st==sedit::StCaptive)ops.push_back(sedit::Op{sedit::OpKind::PersonFree,n,0,0});
        ops.push_back(sedit::Op{sedit::OpKind::PersonRevive,n,b,0});
    }
    return true;
}
// v8 「N명 넣기」: every chosen officer in one live_structure_ops (one 되돌리기 step). When the original refuses one of them the whole
// step is rolled back, then each officer is tried alone so the others still go in.
static std::wstring put_where(const sedit::World &w,unsigned b,unsigned as) {   // what the message says about where they went
    if(as==1)return L"「"+base_name(w,jail_of(w,b))+L"」에 있는 「"+force_name(w,sedit::base_force(w,jail_of(w,b)))+L"」의 포로로 보냈습니다. 섬기던 세력은 그대로 원소속으로 남습니다.";
    const unsigned f=sedit::base_force(w,b);
    return L"「"+base_name(w,b)+(f && as!=2?L"」(「"+force_name(w,f)+L"」)에 넣었습니다.":std::wstring(L"」의 재야로 두었습니다."));
}
static void put_chosen_officers(const sedit::World &w,unsigned b,unsigned as=0) {
    if(!sedit::base_at(w,b))return;
    unsigned posts=0;const wchar_t *refused=nullptr;
    for(unsigned n:m.put_sel)if(uint8_t *p=sedit::person_num(w,n))if(const wchar_t *no=send_refused(w,p,b,as))refused=no;
    std::vector<sedit::Op> all;std::vector<unsigned> picked;unsigned revived=0;
    for(unsigned n:m.put_sel) {
        std::vector<sedit::Op> ops;bool dead=false;
        if(!put_ops(w,n,b,ops,dead,as))continue;
        if(uint8_t *p=sedit::person_num(w,n)) {
            const unsigned from=sedit::person_force_of(w,p);const sedit::PersonField *post=sedit::person_field(sedit::FieldPost);
            if(from && (as || from!=sedit::base_force(w,b)) && post && sedit::person_field_allowed(w,n,sedit::FieldPost) && sedit::read_person_field(p,*post)!=sedit::FreePost)++posts;
        }
        all.insert(all.end(),ops.begin(),ops.end());picked.push_back(n);if(dead)++revived;
    }
    if(picked.empty() && new_ui && refused) {session::say(refused);return;}
    if(picked.empty()) {session::say(L"넣을 무장을 먼저 고르세요 (군주·도독·포로는 넣을 수 없습니다).");return;}
    const std::wstring first=person_name(w,picked[0]);
    unsigned put=0;
    if(live_structure_ops(all))put=static_cast<unsigned>(picked.size());
    else for(unsigned n:picked) {
        std::vector<sedit::Op> ops;bool dead=false;const sedit::World now=game_world();
        if(put_ops(now,n,b,ops,dead,as) && live_structure_ops(ops))++put;
    }
    const std::wstring where=put_where(w,b,as);
    const std::wstring back=revived?L" (되살림 "+std::to_wstring(revived)+L"명)":std::wstring();
    if(!put) {session::say(picked.size()==1?L"「"+first+L"」은 넣을 수 없습니다.":std::wstring(L"고른 무장을 넣을 수 없습니다."));return;}
    if(put==picked.size())session::say((put==1?L"「"+first+L"」을 ":std::to_wstring(put)+L"명을 ")+where+back);
    else session::say(std::to_wstring(picked.size())+L"명 중 "+std::to_wstring(put)+L"명을 "+where+L" 나머지는 넣을 수 없습니다.");
    if(refused)session::say(session::message+L" 빠진 무장: "+refused);
    if(posts)session::say(session::message+L" 관직은 해제했습니다.");
    m.put_sel.clear();m.put_pick=false;
}
static void set_home(const sedit::World &w,unsigned b,unsigned n) {
    if(!n || !sedit::base_at(w,b)) {session::say(L"거점을 고르세요.");return;}
    if(live_tail(sedit::Op{sedit::OpKind::PersonHomeSet,n,b,0}))session::say(L"「"+person_name(w,n)+L"」의 등장 도시를 「"+base_name(w,b)+L"」로 바꿨습니다.");
    else session::say(L"등장 도시는 미등장·등장 대기·재야 무장만 바꿀 수 있습니다.");
    m.home_pick=false;m.tool=ToolNone;
}
static void step_base_field(unsigned f,int dir,bool shift,unsigned b) {
    const sedit::World w=game_world();
    if(!sedit::base_at(w,b) || f>=sedit::BaseFieldTactic)return;
    const long long unit=f==sedit::BaseFieldMorale || f==sedit::BaseFieldSize?1:f==sedit::BaseFieldDurability || f==sedit::BaseFieldGateCap?100:1000;
    const long long hi=sedit::base_field_limit(w,b,f),lo=f==sedit::BaseFieldSize?1:f==sedit::BaseFieldGateCap?100:0;
    const long long v=std::max(lo,std::min(hi,pick(static_cast<long long>(sedit::read_base_field(w,b,f))+dir*unit*(shift?10:1))));
    if(!live_tail(sedit::Op{sedit::OpKind::BaseFieldSet,b,f,static_cast<uint32_t>(v)}))session::say(L"이 값은 바꿀 수 없습니다.");
}
static unsigned first_of_kind(const sedit::World &w,unsigned kind,unsigned self) {   // an original treasure of that kind (template source)
    for(unsigned id=1;id<sedit::FirstSpareTreasure;++id)if(id!=self)if(uint8_t *t=sedit::treasure_at(w,id))if(sedit::treasure_kind(t)==kind)return id;
    return 0;
}
static std::vector<Piece> treasure_pieces(uint8_t *t) {return std::vector<Piece>{Piece{t+sedit::off::TreasureName,0x1E},Piece{t+sedit::off::TreasureKind,0x10}};}
static void set_treasure_field(unsigned id,unsigned f,unsigned v) {
    const sedit::World w=game_world();uint8_t *t=sedit::treasure_at(w,id);if(!t || sedit::treasure_fixed(t))return;
    if(f!=sedit::TreasureFieldTemplate && sedit::read_treasure_field(t,f)==v)return;
    std::vector<sedit::Op> ops{sedit::Op{sedit::OpKind::TreasureSet,id,f,v}};
    if(f==sedit::TreasureFieldKind && !sedit::treasure_kind(t))   // a new treasure: the picture and hidden bytes of the same kind
        if(const unsigned src=first_of_kind(w,v,id))ops.push_back(sedit::Op{sedit::OpKind::TreasureSet,id,sedit::TreasureFieldTemplate,src});
    if(!live_keyed(ops,treasure_pieces(t)))session::say(L"이 값은 쓸 수 없습니다.");
}
static void step_treasure(unsigned f,int dir,bool shift,unsigned id) {
    const sedit::World w=game_world();uint8_t *t=sedit::treasure_at(w,id);if(!t || f>=sedit::TreasureFieldTemplate)return;
    int v=static_cast<int>(sedit::read_treasure_field(t,f));
    const int hi=static_cast<int>(sedit::treasure_field_max(f)),lo=f==sedit::TreasureFieldKind?1:0;
    v+=dir*((shift && f!=sedit::TreasureFieldKind)?10:1);
    if(f==sedit::TreasureFieldKind)while(v==static_cast<int>(sedit::SealTreasure) || v==static_cast<int>(sedit::BronzeTreasure))v+=dir;   // 옥새·동작 kinds stay theirs
    if(num_active && f!=sedit::TreasureFieldKind)v=static_cast<int>(num_target);   // v12 number box
    v=std::max(lo,std::min(hi,v));
    if(f==sedit::TreasureFieldKind && (v==static_cast<int>(sedit::SealTreasure) || v==static_cast<int>(sedit::BronzeTreasure)))return;
    set_treasure_field(id,f,static_cast<unsigned>(v));
}
static void rename_treasure(unsigned id,const std::wstring &name) {
    const sedit::World w=game_world();uint8_t *t=sedit::treasure_at(w,id);if(!t)return;
    if(live_keyed(sedit::treasure_name_ops(id,name),treasure_pieces(t)))session::say(L"명품 이름을 「"+name.substr(0,sedit::off::TreasureNameChars)+L"」로 바꿨습니다.");
    else session::say(L"이 명품의 이름은 바꿀 수 없습니다.");
}
// local378: the panel builds these ops through sedit::treasure_give_op / treasure_hide_op (owner in c; local377 put it in b, so op_valid
// refused every give and take). tests/scenario_editor_model_fixture.cpp checks the built shape.
static void give_treasure(const sedit::World &w,unsigned id,unsigned person) {
    if(live_tail(sedit::treasure_give_op(id,person)))
        session::say(L"「"+treasure_label(w,id)+L"」을 「"+person_name(w,person)+L"」에게 주었습니다.");
    else session::say(L"이 명품은 줄 수 없습니다.");
    m.treasure_give=false;
}
static void take_treasure(const sedit::World &w,unsigned id) {
    uint8_t *t=sedit::treasure_at(w,id);if(!t)return;
    const unsigned area=sedit::treasure_hide_area(w,sedit::field<uint16_t>(t,sedit::off::TreasureOwner));
    if(!area) {session::say(L"숨길 영역을 찾지 못했습니다.");return;}
    if(live_tail(sedit::treasure_hide_op(id,area)))
        session::say(L"「"+treasure_label(w,id)+L"」을 빼앗아 「"+area_label(w,area)+L"」 영역에 숨겼습니다.");
    else session::say(L"이 명품은 숨길 수 없습니다.");
}
static void step_formation(unsigned s,int d,unsigned id) {
    const sedit::World w=game_world();if(!form_here(w,id) || s>=sedit::FormationFields)return;
    const unsigned now=ship_value(w,id,s);
    const int v=std::max(1,std::min(static_cast<int>(caps::limit(s)),pick(static_cast<int>(now)+d)));
    if(static_cast<unsigned>(v)==now)return;
    const std::vector<Piece> pieces=form_pieces(w,id);
    if(!live_keyed(std::vector<sedit::Op>{sedit::Op{sedit::OpKind::FormationDef,id,s,static_cast<uint32_t>(v)}},pieces))
        session::say(L"원작 확인 함수가 이 값을 받아들이지 않아 쓰지 않았습니다.");
}
// v8 교역 특전 / 지역 인구·치안: one undo step per press (keyed ops).
static void step_perk(unsigned i,int d) {
    if(i>=sedit::PerkCells || !perks::available())return;
    const sedit::PerkCell &c=sedit::perk_cell(i);
    const long long now=perks::read(i),v=std::max<long long>(c.lo,std::min<long long>(c.hi,pick(now+d)));
    if(v==now)return;
    if(!live_keyed(std::vector<sedit::Op>{sedit::Op{sedit::OpKind::PerkDef,i,0,static_cast<uint32_t>(v)}},std::vector<Piece>{Piece{reinterpret_cast<uint8_t *>(perks::cell(i)),4}}))
        session::say(L"이 값은 쓸 수 없습니다.");
}
static bool set_area_field(unsigned a,unsigned f,uint32_t v) {   // one 되돌리기, the field's own bytes
    const sedit::World w=game_world();uint8_t *ar=a?sedit::area_at(w,a):nullptr;if(!ar || f>=sedit::AreaFields)return false;
    const sedit::AreaFieldInfo info=sedit::area_field_info(f);const Piece piece{ar+info.offset,info.width};   // v12
    return live_keyed(std::vector<sedit::Op>{sedit::Op{sedit::OpKind::AreaFieldSet,a,f,v}},std::vector<Piece>{piece});
}
static void step_area_sum(unsigned f,int dir,bool shift,unsigned b) {   // map1224-5: the total of all areas of city b, one 되돌리기
    const sedit::World w=game_world();const std::vector<unsigned> areas=sedit::areas_of(w,b);if(areas.empty() || f>=sedit::AreaFields)return;
    const long long now=sedit::area_sum(w,b,f),unit=f==sedit::AreaFieldPopulation?10000:100;
    const long long v=std::max(0ll,std::min<long long>(static_cast<long long>(sedit::area_field_max(f))*static_cast<long long>(areas.size()),pick(now+dir*unit*(shift?10:1))));
    const std::vector<sedit::Op> ops=sedit::area_sum_ops(w,b,f,static_cast<uint32_t>(v));if(ops.empty())return;
    const sedit::AreaFieldInfo info=sedit::area_field_info(f);std::vector<Piece> pieces;
    for(const sedit::Op &o:ops)pieces.push_back(Piece{sedit::area_at(w,o.a)+info.offset,info.width});
    if(!live_keyed(ops,pieces))session::say(L"이 값은 바꿀 수 없습니다.");
}
static void step_area_field(unsigned f,int dir,bool shift,unsigned a) {
    const sedit::World w=game_world();
    uint8_t *ar=a?sedit::area_at(w,a):nullptr;if(!ar || f>=sedit::AreaFields)return;
    const long long unit=f==sedit::AreaFieldPopulation?1000:sedit::area_field_info(f).max==sedit::AreaBaseMax?10:1,now=sedit::read_area_field(w,a,f);
    const long long v=std::max(0ll,std::min<long long>(sedit::area_field_max(f),pick(now+dir*unit*(shift?10:1))));
    if(v==now)return;
    if(!set_area_field(a,f,static_cast<uint32_t>(v)))session::say(L"이 값은 바꿀 수 없습니다.");
}
// ---- v9 세력 색·외교, 규모별 상한
static unsigned clamp_add(unsigned v,int d,unsigned lo,unsigned hi) {return static_cast<unsigned>(std::max(static_cast<int>(lo),std::min(static_cast<int>(hi),pick(static_cast<int>(v)+d))));}
static std::vector<Piece> palette_pieces(unsigned slot) {   // the slot in each usable colour table (undo bytes)
    std::vector<Piece> pieces;
    for(unsigned k=0;k<2;++k)if(palette::check(k!=0)>palette::Unusable)if(uint32_t *t=palette::table(k!=0))pieces.push_back(Piece{reinterpret_cast<uint8_t *>(t+slot),4});
    return pieces;
}
static bool set_palette(unsigned slot,uint32_t rgb) {
    if(slot>=sedit::ColorSlots || !palette::available())return false;
    if(palette::read(slot)==rgb)return true;
    return live_keyed(std::vector<sedit::Op>{sedit::Op{sedit::OpKind::PaletteDef,slot,0,rgb}},palette_pieces(slot));
}
static void step_rank(int d,unsigned f) {   // v11 작위 (force +0x47, 1..12)
    const sedit::World w=game_world();
    if(!f || !sedit::force_alive(w,f))return;
    const unsigned now=sedit::read_force_field(w,f,sedit::ForceFieldRank),v=clamp_add(std::max(1u,std::min(now,sedit::RankMax)),d,1,sedit::RankMax);
    if(v==now)return;
    if(!live_tail(sedit::Op{sedit::OpKind::ForceSet,f,sedit::ForceFieldRank,v}))session::say(L"작위를 바꿀 수 없습니다.");
}
static void step_color_slot(int d,unsigned f) {
    const sedit::World w=game_world();
    if(!f || !sedit::force_alive(w,f))return;
    const unsigned now=sedit::read_force_field(w,f,sedit::ForceFieldColor),v=clamp_add(std::min(now,sedit::ColorSlotMax),d,0,sedit::ColorSlotMax);
    if(v==now)return;
    if(!live_tail(sedit::Op{sedit::OpKind::ForceSet,f,sedit::ForceFieldColor,v}))session::say(L"색 번호를 바꿀 수 없습니다.");
}
static void apply_color(ULONGLONG now,unsigned f) {
    const sedit::World w=game_world();
    if(!f || !sedit::force_alive(w,f))return;
    if(!palette::available()) {session::say(L"색표를 찾지 못해 RGB를 쓸 수 없습니다. 색 번호만 바꿀 수 있습니다.");return;}
    uint32_t rgb=0;
    if(!sedit::parse_rgb(m.color_text,rgb)) {session::say(L"색을 읽지 못했습니다. 255,0,0 또는 #FF0000처럼 넣으세요.");return;}
    const unsigned cur=sedit::read_force_field(w,f,sedit::ForceFieldColor),slot=sedit::pick_color_slot(w,f);
    if(slot>=sedit::ColorSlots) {session::say(L"다른 세력이 쓰지 않는 색 번호가 없습니다.");return;}
    if(slot==cur && palette::read(slot)==rgb) {if(now-m.color_applied_at>1000)session::say(L"이미 이 색입니다.");return;}
    if(!set_palette(slot,rgb)) {session::say(L"색을 쓰지 못했습니다.");return;}
    if(slot!=cur) {if(!live_tail(sedit::Op{sedit::OpKind::ForceSet,f,sedit::ForceFieldColor,slot})) {session::say(L"색 번호를 바꾸지 못했습니다.");return;}}
    else refresh_colors();
    m.color_applied_at=now;
    session::say(L"「"+force_name(w,f)+L"」의 색을 RGB "+rgb_text(rgb)+L" (색 번호 "+std::to_wstring(slot)+L")로 바꿨습니다."+
        (slot!=cur?std::wstring(L" 다른 세력과 번호가 겹쳐 빈 번호로 옮겼습니다."):std::wstring()));
}
static void reset_color(unsigned f) {
    const sedit::World w=game_world();if(!f)return;
    const unsigned slot=sedit::read_force_field(w,f,sedit::ForceFieldColor);
    if(slot>=sedit::ColorSlots || !palette::available())return;
    const uint32_t orig=palette::original(slot);
    if(palette::read(slot)==orig)return;
    if(set_palette(slot,orig)) {refresh_colors();session::say(L"색 번호 "+std::to_wstring(slot)+L"을 원작 색으로 돌렸습니다.");}
    else session::say(L"원래 색으로 돌리지 못했습니다.");
}
static void step_diplo(unsigned field,int d,unsigned f,unsigned o) {
    const sedit::World w=game_world();
    if(!f || !o || field>=sedit::DiploFields)return;
    const unsigned now=sedit::read_diplo(w,f,o,field),v=clamp_add(now,d,0,sedit::diplo_max(field));
    if(v==now)return;
    if(!live_tail(sedit::Op{sedit::OpKind::ForceDiplo,f,sedit::diplo_b(o,field),v}))session::say(L"이 값은 바꿀 수 없습니다.");
}
static void trim_tribe_troops(unsigned force) {   // a lower cap than the troops that stand there: they come down with it, in the same 되돌리기
    const sedit::World w=game_world();const unsigned b=sedit::tribe_home_city(force);const sedit::TribeRule *r=tribes::rule(force);
    if(!r || !r->on(sedit::TribeTroops) || !sedit::base_at(w,b) || sedit::read_base_field(w,b,sedit::BaseFieldTroops)<=r->value[sedit::TribeTroops])return;
    if(live_tail(sedit::Op{sedit::OpKind::BaseFieldSet,b,sedit::BaseFieldTroops,r->value[sedit::TribeTroops]})) {edit::undo.back().joined=true;--edit::dirty;}
}
static void step_tribe(unsigned force,unsigned k,int dir,bool shift) {
    if(!sedit::tribe_force_id(force) || k<=sedit::TribeSettled || k>=sedit::TribeFields)return;
    const sedit::TribeRule *r=tribes::rule(force);const sedit::TribeRange &g=sedit::tribe_range(k);
    const long long unit=(k==sedit::TribeTroops?1000:k==sedit::TribeLeast || k==sedit::TribeMost?100:1)*(shift?10:1),now=r?r->get(k):sedit::tribe_original(k);
    const long long v=std::max<long long>(g.lo,std::min<long long>(g.hi,pick(now+dir*unit)));
    if(v==now && r && r->on(k))return;
    if(!live_keyed({sedit::Op{sedit::OpKind::TribeDef,force,k,static_cast<uint32_t>(v)}},{}))session::say(L"이 규칙은 쓸 수 없습니다. 다른 모드가 같은 규칙을 쓰고 있습니다.");
    else if(k==sedit::TribeTroops)trim_tribe_troops(force);
}
// ---- map1224-18 (user 2026-12-24 「연도를 원작 시나리오보다 크게 옮기면 무장들이 대부분 사망하기에 … 생년 졸년을 같이 옮기는 메세지를 화면 중앙에 띄우고」)
// 함께: the scenario's own year stays and the shown years go up (yearshift), so births, deaths and the start move by the same number.
// 시작 연도만: the scenario's own year moves; the officers whose 졸년 has passed die. The game's calendar ends in 350, so later years have only 함께.
constexpr unsigned YearAskGap=20;
static unsigned year_now() {return session::year?session::year:session::base_year;}
static bool year_together(unsigned want) {return want>=year_now() && want-year_now()<=sedit::ShownAddMax;}
struct YearAlone {unsigned year=0,add=0;};   // 시작 연도만: the scenario's own year for it, 0 = the calendar has none. The original's own years need nothing added.
static YearAlone year_alone(unsigned want) {
    const unsigned add=sedit::shown_add_now();
    if(want>=sedit::YearMin+add && want<=sedit::GameYearLast+add)return {want-add,add};
    if(want>=sedit::YearMin && want<=sedit::GameYearLast)return {want,0};
    return {};
}
static void set_start_year(unsigned year) {if(year!=year_now()) {session::year=year;++edit::dirty;++rev;}}
static bool set_shown_add(unsigned add) {
    if(add==sedit::shown_add_now())return true;
    if(live_keyed({sedit::Op{sedit::OpKind::YearShown,0,0,add}},{}))return true;
    session::say(L"표시 연도를 바꿀 수 없습니다. 다른 모드가 같은 자리를 쓰고 있습니다.");return false;
}
struct YearDead {unsigned living=0,dead=0;};
static YearDead year_dead(const sedit::World &w,unsigned year) {   // officers alive in the scenario whose 졸년 is before `year`
    YearDead n;
    sedit::each_person(w,[&](unsigned,uint8_t *p) {
        const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus),death=sedit::field<uint16_t>(p,sedit::off::PersonDeath);
        if(st==sedit::StDead || !death || death<year_now())return;
        ++n.living;n.dead+=death<year;
    });
    return n;
}
static void want_year(unsigned want) {   // the number the 시작 연도 box asks for
    if(!session::base_year)return;
    const unsigned add=sedit::shown_add_now(),was=year_now()+add;
    if(want==was)return;
    const bool far_off=(want>was?want-was:was-want)>=YearAskGap || (want>was && want>session::base_year+add+YearAskGap && was<=session::base_year+add+YearAskGap);
    const YearAlone alone=year_alone(want);
    if(!year_together(want) || (alone.year && !far_off)) {if(alone.year && set_shown_add(alone.add))set_start_year(alone.year);return;}
    if(new_ui)m.year_ask=want;else set_shown_add(want-year_now());
    ++rev;
}
static void year_answer(unsigned code) {
    const unsigned want=m.year_ask;m.year_ask=0;if(!want || code==ActYearKeep)return;
    if(code==ActYearAll) {
        if(!year_together(want) || !set_shown_add(want-year_now()))return;
        session::say(L"시작 연도와 무장의 생년·등장·졸년을 "+std::to_wstring(want)+L"년에 맞췄습니다.");
    } else {const YearAlone alone=year_alone(want);if(!alone.year || !set_shown_add(alone.add))return;set_start_year(alone.year);session::say(L"시작 연도만 "+std::to_wstring(want)+L"년으로 바꿨습니다.");}
    editor_log("scenario_editor_year_answer",code==ActYearAll?1u:0u,want|(year_now()<<16));
}
static void step_cap(unsigned cls,unsigned f,int dir,bool shift) {
    if(!sedit::cap_cell_on(cls,f) || !limits::cell_ok(cls,f))return;
    const long long unit=(f==sedit::CapDurability?100:1000)*(shift?10:1),now=limits::read(cls,f);
    const long long v=std::max<long long>(sedit::cap_min(f),std::min<long long>(sedit::cap_max(f),pick(now+dir*unit)));
    if(v==now)return;
    if(!live_keyed(std::vector<sedit::Op>{sedit::Op{sedit::OpKind::CapDef,cls,f,static_cast<uint32_t>(v)}},std::vector<Piece>{}))session::say(L"이 상한은 쓸 수 없습니다.");
}
// v7 지역이점: one undo step per press; the pieces cover the name .. values and the encoded vector. 모양 (look) also writes the four
// effect fields with the source's values, so a later keyed field op never replays over a newer look (the edit set keeps keyed ops in place).
static std::vector<Piece> geo_pieces(uint8_t *g) {
    std::vector<Piece> pieces{Piece{g+sedit::GeoName,0x9A-sedit::GeoName}};
    if(uint8_t *c=geo::codes(g))pieces.push_back(Piece{c,0x14});
    return pieces;
}
static bool geo_look(const sedit::World &w,unsigned id,unsigned src,bool with_need) {
    uint8_t *g=sedit::geo_at(w,id);const geo::Original *o=geo::original(w,src),*self=geo::original(w,id);if(!g || !o || !self)return false;
    std::vector<sedit::Op> ops{sedit::Op{sedit::OpKind::GeoDef,id,sedit::GeoFieldLook,src}};
    for(unsigned k=0;k<2;++k) {
        ops.push_back(sedit::Op{sedit::OpKind::GeoDef,id,1+k,o->kind[k]});
        ops.push_back(sedit::Op{sedit::OpKind::GeoDef,id,3+k,o->value[k]});
    }
    if(edit::current.find_keyed(sedit::OpKind::Text,id,sedit::TextGeoName))ops.push_back(sedit::Op{sedit::OpKind::Text,id,sedit::TextGeoName,sedit::intern_text(L"")});   // map1224-30: the look brings its own name
    if(with_need && sedit::geo_need_chosen(edit::current.ops,id))ops.push_back(sedit::Op{sedit::OpKind::GeoDef,id,sedit::GeoFieldNeed,geo_need_first(*self,id)});   // not chosen: it follows the cities
    return live_keyed(ops,geo_pieces(g));
}
static void step_geo(unsigned f,int d,unsigned id) {
    const sedit::World w=game_world();uint8_t *g=sedit::geo_at(w,id);if(!g || f>=sedit::GeoFieldLook)return;
    const unsigned now=geo::read(g,f);
    std::vector<sedit::Op> ops;
    if(f==sedit::GeoFieldNeed) {
        const unsigned v=static_cast<unsigned>(std::max(1,std::min(static_cast<int>(geo_need_cap(w,id,now)),pick(static_cast<int>(now)+d))));
        if(v==now)return;
        ops.push_back(sedit::Op{sedit::OpKind::GeoDef,id,f,v});
    } else if(f<=2) {   // kind: one step at a time; the value is put into the new kind's range
        const unsigned v=static_cast<unsigned>(std::max(0,std::min(static_cast<int>(sedit::names::GeoKinds),static_cast<int>(now)+(d>0?1:-1))));
        if(v==now)return;
        ops.push_back(sedit::Op{sedit::OpKind::GeoDef,id,f,v});
        int lo=0,hi=0;sedit::names::geo_value_range(v,lo,hi);
        const int cur=static_cast<int>(geo::read(g,f+2)),fixed=v==0?0:std::max(lo,std::min(hi,cur));
        if(fixed!=cur)ops.push_back(sedit::Op{sedit::OpKind::GeoDef,id,f+2,static_cast<uint32_t>(fixed)});
    } else {
        int lo=0,hi=0;sedit::names::geo_value_range(geo::read(g,f-2),lo,hi);
        const int v=std::max(lo,std::min(hi,pick(static_cast<int>(now)+d)));
        if(v==static_cast<int>(now))return;
        ops.push_back(sedit::Op{sedit::OpKind::GeoDef,id,f,static_cast<uint32_t>(v)});
    }
    if(!live_keyed(ops,geo_pieces(g)))session::say(L"원작 확인 함수가 이 값을 받아들이지 않아 쓰지 않았습니다.");
}
static void step_policy(int dir,unsigned n) {
    if(!n)return;
    const sedit::World w=game_world();uint8_t *p=sedit::person_num(w,n);
    const sedit::PersonField *f=sedit::person_field(sedit::FieldPolicy);if(!p || !f)return;
    for(int v=static_cast<int>(sedit::read_person_field(p,*f))+dir;v>=0 && v<=static_cast<int>(sedit::MaxPolicy);v+=dir)
        if(!v || policy_named(w,static_cast<unsigned>(v))) {
            if(!live_person_field(n,sedit::FieldPolicy,static_cast<unsigned>(v)))session::say(L"이 값은 바꿀 수 없습니다.");
            return;
        }
}
static void area_transfer_from(const sedit::World &w,unsigned from) {
    const unsigned to=m.area;
    if(!from || from==to) {session::say(L"넘겨 줄 이웃 영역의 칸을 누르세요.");return;}
    unsigned refused=0;
    const std::vector<sedit::Op> ops=sedit::plan_area_transfer(w,from,to,m.transfer);
    const unsigned done=ops.empty()?0:paint_ops(ops,refused);
    m.stroke_cells=done;
    editor_log("scenario_editor_area_transfer",from|(to<<16),static_cast<unsigned>(ops.size())|(done<<16));
    if(done)session::say(L"「"+area_label(w,from)+L"」의 칸 "+std::to_wstring(done)+L"개를 「"+area_label(w,to)+L"」로 넘겼습니다 (요청 "+std::to_wstring(m.transfer)+L"개).");
    else session::say(L"넘길 칸이 없습니다 (두 영역이 맞닿아 있지 않거나, 남은 칸이 끊기게 됩니다).");
}
// 친애 / 혐오 slot k (v5): one-way by default; 「서로」 also puts this officer into (or takes him out of) the other officer's same list.
// v11 (user 2026-12-04 「무장들 의형제나 배우자 관계, 부/모 관계도 수정할 수 있으면 좋겠네」): 부친·모친·배우자·의형제 (relation slots 16..19).
// A spouse is written on both sides (an old partner who still points here is cleared, and so is the new partner's old partner); 의형제 joins
// the chosen officer's group (the group of his own number when he has none, written on him too). One keyed batch = one undo step.
static void set_family(unsigned me,unsigned k,unsigned target) {
    const sedit::World w=game_world();
    uint8_t *p=sedit::person_num(w,me);
    if(!p || k<sedit::RelFather || k>=sedit::RelSlots || target==me)return;
    uint8_t *t=target?sedit::person_num(w,target):nullptr;if(target && !t)return;
    const unsigned at=sedit::relation_offset(k),old=sedit::field<uint16_t>(p,at);
    std::vector<sedit::Op> ops;std::vector<Piece> pieces;
    auto put=[&](unsigned who,uint8_t *q,unsigned v) {ops.push_back(sedit::Op{sedit::OpKind::PersonRelation,who,k,v});pieces.push_back(Piece{q+sedit::off::PersonFather,0x0A});};
    if(k==sedit::RelSworn) {
        const unsigned group=t?(sedit::field<uint16_t>(t,at)?sedit::field<uint16_t>(t,at):target):0u;
        if(group==old)return;
        put(me,p,group);
        if(t && !sedit::field<uint16_t>(t,at))put(target,t,group);
    } else if(k==sedit::RelSpouse) {
        if(target==old)return;
        if(uint8_t *o=old?sedit::person_num(w,old):nullptr)if(sedit::field<uint16_t>(o,at)==me)put(old,o,0);
        if(t) {
            const unsigned theirs=sedit::field<uint16_t>(t,at);
            if(uint8_t *x=theirs && theirs!=me?sedit::person_num(w,theirs):nullptr)if(sedit::field<uint16_t>(x,at)==target)put(theirs,x,0);
        }
        put(me,p,target);
        if(t)put(target,t,me);
    } else {
        if(target==old)return;
        put(me,p,target);
    }
    if(!live_keyed(ops,pieces)) {session::say(L"관계를 바꿀 수 없습니다.");return;}
    static const wchar_t *const word[4]={L"부친",L"모친",L"배우자",L"의형제"};
    const std::wstring what=word[(k-16)&3];
    if(target)session::say(what+L"을(를) 「"+person_name(w,target)+L"」(으)로 정했습니다"+(k==sedit::RelSpouse?L" (양쪽).":L"."));
    else session::say(what+L" 칸을 비웠습니다.");
}
static void set_relation(unsigned me,unsigned k,unsigned target) {
    if(k>=sedit::RelFather) {set_family(me,k,target);return;}
    const sedit::World w=game_world();
    uint8_t *p=sedit::person_num(w,me);if(!p || k>=16)return;
    const unsigned list_at=k<8?sedit::off::PersonLikes:sedit::off::PersonHates,first=k<8?0u:8u;
    const unsigned old=sedit::field<uint16_t>(p,sedit::relation_offset(k));
    if(old==target)return;
    for(unsigned j=0;j<8;++j)if(target && first+j!=k && sedit::field<uint16_t>(p,list_at+j*2)==target) {session::say(L"이미 목록에 있는 무장입니다.");return;}
    std::vector<sedit::Op> ops{sedit::Op{sedit::OpKind::PersonRelation,me,k,target}};
    std::vector<Piece> pieces{Piece{p+sedit::off::PersonLikes,0x20}};
    std::wstring note;
    if(m.mutual) {
        if(uint8_t *t=target?sedit::person_num(w,target):nullptr) {
            bool there=false;int empty=-1;
            for(unsigned j=0;j<8;++j) {const unsigned v=sedit::field<uint16_t>(t,list_at+j*2);if(v==me)there=true;if(!v && empty<0)empty=static_cast<int>(j);}
            if(!there && empty>=0) {ops.push_back(sedit::Op{sedit::OpKind::PersonRelation,target,first+static_cast<unsigned>(empty),me});pieces.push_back(Piece{t+sedit::off::PersonLikes,0x20});}
            else if(!there)note=L" 상대의 목록이 가득 차서 한쪽만 넣었습니다.";
        }
        if(uint8_t *o=old?sedit::person_num(w,old):nullptr)
            for(unsigned j=0;j<8;++j)if(sedit::field<uint16_t>(o,list_at+j*2)==me) {ops.push_back(sedit::Op{sedit::OpKind::PersonRelation,old,first+j,0});pieces.push_back(Piece{o+sedit::off::PersonLikes,0x20});break;}
    }
    const std::wstring what=k<8?L"친애":L"혐오";
    if(!live_keyed(ops,pieces)) {session::say(L"관계를 바꿀 수 없습니다.");return;}
    if(target)session::say(L"「"+person_name(w,target)+L"」을 "+what+L" 목록에 넣었습니다"+(m.mutual?L" (서로).":L".")+note);
    else session::say(what+L" 칸을 비웠습니다"+(m.mutual?L" (서로).":L"."));
}
static void set_trait_field(unsigned id,unsigned f,int32_t v) {
    const sedit::World w=game_world();uint8_t *t=sedit::trait_at(w,id);if(!t)return;
    if(sedit::read_trait_field(t,f)==v)return;
    const std::vector<sedit::Op> ops=trait_ops(w,id,f,v);   // te1223: what the change leaves without sense goes right with it
    for(const sedit::Op &op:ops)if(!sedit::op_valid(op)) {session::say(L"이 값은 쓸 수 없습니다.");return;}
    std::vector<Piece> pieces{Piece{t+sedit::off::TraitName,0xB0}};if(uint8_t *c=f==sedit::TraitFieldFlags?traitflags::codes(t):nullptr)pieces.push_back(Piece{c,4});
    if(!live_keyed(ops,pieces)) {session::say(L"바꿀 수 없습니다.");return;}
    if(f!=sedit::TraitFieldColor && f!=sedit::TraitFieldFlags)fixdefs::write_desc(w,id);   // v7: the in-game description follows (the undo snapshot above holds the old one)
}
static void step_trait(unsigned f,int d,unsigned id) {
    const sedit::World w=game_world();uint8_t *t=sedit::trait_at(w,id);if(!t || f==sedit::TraitFieldSelf || f>=sedit::TraitFieldColor)return;
    if(f==0 || f==2 || f==5 || f==7) {   // v7: kinds step through the named ones
        const unsigned cur=static_cast<unsigned>(sedit::read_trait_field(t,f));
        set_trait_field(id,f,static_cast<int32_t>(sedit::names::next_trait_kind(f<4,cur,d)));
        return;
    }
    long long lo=-99999999,hi=99999999;
    if(f==6 || f==8) {lo=-32768;hi=32767;}
    const long long v=std::max(lo,std::min(hi,pick(static_cast<long long>(sedit::read_trait_field(t,f))+d)));
    set_trait_field(id,f,static_cast<int32_t>(v));
}
static void rename_trait(unsigned id,const std::wstring &name) {
    const sedit::World w=game_world();uint8_t *t=sedit::trait_at(w,id);if(!t)return;
    if(live_keyed(sedit::trait_name_ops(id,name),std::vector<Piece>{Piece{t+sedit::off::TraitName,(sedit::off::TraitNameChars+1)*2}}))
        session::say(L"개성 이름을 「"+name.substr(0,sedit::off::TraitNameChars)+L"」로 바꿨습니다. 시나리오로 저장할 때 함께 저장됩니다.");
    else session::say(L"이름을 바꿀 수 없습니다.");
}
static void set_tactic_field(unsigned id,unsigned f,uint32_t v) {
    const sedit::World w=game_world();uint8_t *t=sedit::tactic_at(w,id);if(!t)return;
    if(sedit::read_tactic(w,id,f)==v)return;
    const std::vector<Piece> pieces=tactic_pieces(w,id);
    if(!live_keyed(std::vector<sedit::Op>{sedit::Op{sedit::OpKind::TacticDef,id,f,v}},pieces))
        session::say(L"원작 확인 함수가 이 값을 받아들이지 않아 쓰지 않았습니다.");
}
static void step_tactic(unsigned f,int d,unsigned id) {
    const sedit::World w=game_world();uint8_t *t=sedit::tactic_at(w,id);if(!t)return;
    if(f==sedit::TacticFieldWait) {   // te1223: in days, the game keeps quarters
        const int days=std::max(0,std::min(static_cast<int>(sedit::TacticWaitMax/4),pick(static_cast<int>(sedit::read_tactic_field(t,f)/4)+d)));set_tactic_field(id,f,static_cast<uint32_t>(days*4));return;
    }
    const int hi=f<2?static_cast<int>(sedit::names::TacticKinds)-1:255;   // v7: kinds stay inside the named ones
    const int v=std::max(0,std::min(hi,pick(static_cast<int>(sedit::read_tactic_field(t,f))+d)));
    set_tactic_field(id,f,static_cast<uint32_t>(v));
}
// 「새 세력 만들기」 (v5): the officer is brought into the 재야 shape (재야 standing in an empty base) when the original shape does not hold:
// 재야로 (태수·일반), 빈 성으로 (an owned base), 되살리기 / 옮기기 with the years fixed; then the original 2DA030 (live_new_force).
static void create_force() {
    const sedit::World w=game_world();
    const unsigned n=m.new_ruler,b=m.new_base;
    uint8_t *p=sedit::person_num(w,n);
    if(!p || !sedit::base_at(w,b)) {session::say(L"군주와 거점을 고르세요.");return;}
    const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);
    if(st==sedit::StRuler || st==sedit::StViceroy || st==sedit::StCaptive) {session::say(L"군주·도독·포로는 새 세력의 군주가 될 수 없습니다.");return;}
    const std::wstring name=person_name_of(p),bn=base_name(w,b);
    bool prepared=false;
    if(!sedit::new_force_allowed(w,n,b)) {
        std::vector<sedit::Op> ops;
        if(sedit::new_force_prep(w,n,b,session::year?session::year:start_year,ops)) {session::say(L"「"+bn+L"」은 비울 수 없습니다 (군주 거점·마지막 거점·이민족 도시).");return;}
        if(!live_structure_ops(ops)) {session::say(L"준비 단계(재야로·빈 성으로·되살리기)를 할 수 없습니다.");return;}
        prepared=true;
        if(!sedit::new_force_allowed(game_world(),n,b)) {session::say(L"준비는 했지만 새 세력 조건이 맞지 않습니다. 되돌리기로 준비를 되돌릴 수 있습니다.");return;}
    }
    if(live_new_force(n,b,m.new_color)) {
        session::say(L"「"+name+L"」이 「"+bn+L"」에서 새 세력을 세웠습니다. 되돌리기 기록은 지워졌습니다.");
        m.force_mode=0;m.new_ruler=m.new_base=0;m.tool=ToolNone;
    } else session::say(prepared?L"새 세력을 만들지 못했습니다. 준비 단계는 되돌리기로 되돌릴 수 있습니다.":L"새 세력을 만들지 못했습니다.");
}
// 어울림 붓 (v5): one stamp per click; 「다시 굴리기」 undoes the last stamp while it is still the last edit and stamps again with a new seed.
static sedit::PairTable pairs;
static bool pairs_ready;
static void natural_stamp(unsigned hex,bool reroll) {
    const sedit::World w=game_world();
    if(!pairs_ready) {sedit::learn_pairs(w,pairs);pairs_ready=true;}
    m.seed=reroll?m.seed*1103515245u+12345u:static_cast<uint32_t>(now_ms())*2654435761u+hex;
    unsigned refused=0;std::vector<unsigned> cells;std::vector<uint8_t> to;
    for(const sedit::Op &o:sedit::plan_natural(w,pairs,hex,m.natural_radius,m.natural,m.seed)) {cells.push_back(o.a);to.push_back(static_cast<uint8_t>(o.b));}
    end_stroke();const bool any=ground_edit::paint_cells(cells,to,0,refused);end_stroke();   // te1222: with the heights of the new ground
    const unsigned done=any && refused<cells.size()?static_cast<unsigned>(cells.size())-refused:0u;
    m.natural_hex=hex;m.natural_last=done>0;m.natural_undo=edit::undo.size();m.natural_dirty=edit::dirty;
    static unsigned logged;if(logged<12) {++logged;editor_log("scenario_editor_natural",hex,done|(refused<<12)|(m.natural<<24)|(reroll?1u<<28:0u));}
    if(done)session::say(L"칸 "+std::to_wstring(done)+L"개에 땅을 놓았습니다. 마음에 들지 않으면 「다시 굴리기」를 누르세요.");
    else session::say(L"이 자리에서는 바꿀 칸이 없습니다 (원래 지도에 없는 이웃 짝이 되거나 바꿀 수 없는 칸).");
}
static void reroll() {
    if(!m.natural_last || edit::undo.size()!=m.natural_undo || edit::dirty!=m.natural_dirty) {session::say(L"다시 굴릴 붓 자국이 없습니다 (마지막 편집이 어울림 붓일 때만 됩니다).");m.natural_last=false;return;}
    undo_last();
    natural_stamp(m.natural_hex,true);
}
static void base_cells_step(unsigned hex) {   // 거점 칸 붓: inside the open stroke of the drag
    const sedit::World w=game_world();
    std::vector<sedit::Op> ops;
    for(unsigned c:sedit::hex_disc(hex,m.radius)) {
        if(sedit::base_of_hex(w,c)==m.area_base || !sedit::hex_movable(w,c))continue;
        if(const unsigned a=sedit::area_for_base(w,c,m.area_base))ops.push_back(sedit::Op{sedit::OpKind::HexArea,c,a,0});
    }
    unsigned refused=0;
    if(!ops.empty() && !stroke_ops(ops,refused) && refused)session::say(L"이 칸은 바꿀 수 없습니다 (부대가 있는 칸 등).");
}
static void transfer_from(const sedit::World &w,unsigned from) {
    const unsigned to=m.area_base;
    if(!from || from==to) {session::say(L"넘겨 줄 이웃 거점의 영토를 누르세요.");return;}
    unsigned refused=0;
    const std::vector<sedit::Op> ops=sedit::plan_transfer(w,from,to,m.transfer);
    const unsigned done=ops.empty()?0:paint_ops(ops,refused);
    editor_log("scenario_editor_transfer",from|(to<<8)|(m.transfer<<16),static_cast<unsigned>(ops.size())|(done<<16));
    if(done)session::say(L"「"+base_name(w,from)+L"」의 칸 "+std::to_wstring(done)+L"개를 「"+base_name(w,to)+L"」로 넘겼습니다 (요청 "+std::to_wstring(m.transfer)+L"개).");
    else session::say(L"넘길 칸이 없습니다 (두 거점이 맞닿아 있지 않거나, 남은 칸이 끊기게 됩니다).");
}
// v11 군단 편제: a row of the picker (1 new corps leader, 2 new leader of the chosen corps, 3 a base to put into it).
static void corps_pick_done(unsigned value,unsigned force) {
    const sedit::World w=game_world();
    const unsigned pick=m.corps_pick;m.corps_pick=0;
    uint8_t *sc=sedit::corps_at(w,m.corps_sel);const unsigned order=sc?sedit::field<uint8_t>(sc,sedit::off::CorpsOrder):0u;
    if(pick==1) {   // local388: the base first, then its leader
        if(!sedit::corps_base_ok(w,force,value)) {session::say(L"이 거점에는 새 군단을 만들 수 없습니다 (군주·군단장이 사는 거점, 군단 8개).");return;}
        m.corps_new_base=value;m.corps_pick=4;scroll[LCorpsPick]=0;search[LCorpsPick].clear();
        session::say(L"「"+base_name(w,value)+L"」을 맡을 군단장을 고르세요. 다른 거점에 사는 무장은 이 거점으로 옮깁니다.");
    } else if(pick==4) {
        uint8_t *p=sedit::person_num(w,value);if(!p)return;
        const unsigned base=m.corps_new_base;
        if(!sedit::corps_new_check(w,force,value,base)) {session::say(L"이 무장으로는 새 군단을 만들 수 없습니다.");return;}
        if(live_structure(sedit::Op{sedit::OpKind::CorpsNew,force,value,base})) {
            m.corps_sel=sedit::field<uint8_t>(p,sedit::off::PersonCorps);
            session::say(L"「"+person_name(w,value)+L"」을(를) 군단장으로 "+corps_title(w,m.corps_sel)+L"을 만들었습니다.");
        } else session::say(L"새 군단을 만들 수 없습니다.");
    } else if(pick==2) {
        if(live_structure(sedit::Op{sedit::OpKind::CorpsLeader,force,order,value}))session::say(L"「"+person_name(w,value)+L"」을(를) 군단장으로 정했습니다.");
        else session::say(L"군단장을 바꿀 수 없습니다.");
    } else if(pick==3) {
        if(live_structure(sedit::Op{sedit::OpKind::CorpsBase,value,order,0}))session::say(L"「"+base_name(w,value)+L"」을(를) "+corps_title(w,m.corps_sel)+L"으로 옮겼습니다.");
        else session::say(L"이 거점은 옮길 수 없습니다 (군주·군단장이 사는 거점).");
    }
}
static void mark_put(unsigned n,uint8_t *p,unsigned b) {   // 무장 넣기: a row marked / not marked, or why it cannot be
    const auto it=std::find(m.put_sel.begin(),m.put_sel.end(),n);
    if(it!=m.put_sel.end())m.put_sel.erase(it);
    else if(const wchar_t *no=send_refused(game_world(),p,b,m.put_as))session::say(no);
    else m.put_sel.push_back(n);
}
static bool person_item_row(int value,unsigned about);static void land_row(int value,unsigned about);   // scenario_editor_scenery.inl
static void row_pressed(unsigned lid,unsigned index,unsigned about) {
    if(lid>=ListCount || index>=row_values[lid].size())return;
    const int value=row_values[lid][index];
    if(people_list_pressed(lid,value,about))return;   // te1223
    if(force_list_pressed(lid,value,about) || ship_list_pressed(lid,value,about))return;   // map1224-20, ships1226
    const sedit::World w=game_world();
    switch(lid) {
    case LForces:
        m.owner_force=value;m.tool=ToolBaseOwner;
        if(places_owner(static_cast<unsigned>(value)))break;   // edui1227: several chosen in the table
        if(m.owner_target) {const unsigned b=m.owner_target;m.owner_target=0;m.tool=ToolNone;apply_base_owner(w,b);}   // baseid-32: chosen in the map menu
        break;
    case LBases:apply_base_owner(w,static_cast<unsigned>(value));break;
    case LAreaBases:
        if(m.place_page && m.tab==TabArea && !m.area_mode) {m.place_home=static_cast<unsigned>(value);break;}   // baseid-29
        if(m.area_base_pick) {   // v6: the chosen area goes to this base as a whole
            const unsigned b=static_cast<unsigned>(value);
            const unsigned a=target(about,AbArea);
            if(a && live_area_base(a,b))session::say(L"「"+area_label(w,a)+L"」 영역을 「"+base_name(w,b)+L"」에 붙였습니다.");
            else session::say(L"이 영역은 바꿀 수 없습니다.");
            m.area_base_pick=false;break;
        }
        m.area_base=static_cast<unsigned>(value);
        if(m.tool!=ToolAreaBase && m.tool!=ToolBaseCells && m.tool!=ToolTransferFrom)m.tool=ToolAreaBase;
        break;
    case LAreas:m.area=static_cast<unsigned>(value);if(m.tool==ToolAreaPick)m.tool=ToolNone;break;
    case LBaseDetail:m.base_detail=static_cast<unsigned>(value);m.put_pick=false;m.tool=ToolNone;scroll[LBaseOfficers]=0;m.base_area=0;scroll[LBaseAreas]=0;break;
    case LBaseAreas:m.base_area=static_cast<unsigned>(value);break;   // v8
    case LDiplo:m.diplo_other=static_cast<unsigned>(value);break;   // v9
    case LBaseOfficers:open_person(static_cast<unsigned>(value));break;
    case LPostPick:   // v11
        if(const unsigned n=target(about,AbPerson)) {
            if(live_person_field(n,sedit::FieldPost,static_cast<unsigned>(value))) {m.post_pick=false;session::say(L"관직을 「"+table_name(w,sedit::PostTable,static_cast<unsigned>(value),sedit::MaxPost)+L"」(으)로 정했습니다.");}
            else session::say(L"이 관직은 줄 수 없습니다.");
        }
        break;
    case LPolicyPick:   // v8
        if(value==0 || policy_named(w,static_cast<unsigned>(value)))if(const unsigned n=target(about,AbPerson)) {
            if(live_person_field(n,sedit::FieldPolicy,static_cast<unsigned>(value)))m.policy_pick=false;
            else session::say(L"이 값은 바꿀 수 없습니다.");
        }
        break;
    case LPutPick: {   // v8: mark / unmark
        const unsigned n=static_cast<unsigned>(value);uint8_t *p=sedit::person_num(w,n);
        if(!p)break;
        if(new_ui) {mark_put(n,p,target(about,AbBase));break;}
        if(put_refused(p)) {session::say(L"군주·도독·포로는 넣을 수 없습니다.");break;}
        const auto it=std::find(m.put_sel.begin(),m.put_sel.end(),n);
        if(it!=m.put_sel.end())m.put_sel.erase(it);else m.put_sel.push_back(n);
        break;
    }
    case LScenic:case LHidden:case LHideAll:case LHiddenBook:case LFound:case LHeldItem:case LItemTo:search_row(lid,value);break;   // map1224-85
    case LLandPick:land_row(value,about);break;
    case LPersonItem:person_item_row(value,about);break;   // map1225-6
    case LTreasures:m.treasure=static_cast<unsigned>(value);m.treasure_give=false;m.treasure_trait=false;break;
    case LTreasureTraitPick:if(const unsigned n=target(about,AbTreasure))treasure_trait_pick(static_cast<unsigned>(value),n);break;   // ui1210-36
    case LTreasureOwner:if(const unsigned n=target(about,AbTreasure))give_treasure(w,n,static_cast<unsigned>(value));break;
    case LGeo:m.geo=static_cast<unsigned>(value);m.geo_pick=false;m.province_city=0;
        scroll[LProvinceCity]=0;
        break;
    case LProvinceCity:m.province_city=static_cast<unsigned>(value);break;
    case LProvincePick:if(const unsigned b=target(about,AbBase)) {
        const unsigned st=static_cast<unsigned>(value);m.province_city=0;
        if(sedit::state_of(w,b)!=st)province_move(w,b,st);
    }break;
    case LGeoPick: {
        const unsigned src=static_cast<unsigned>(value),g=target(about,AbGeo);if(!g)break;
        const std::wstring before=sedit::geo_name(w,g);
        if(new_ui) {
            const std::wstring place=sedit::state_name(w,sedit::state_with(w,g));const geo::Original *o=geo::original(w,src);
            if(o && before==wide_at(o->name,sedit::GeoNameChars) && (src!=g || !geo_edited(w,g)))session::say(place+L"의 지역이점은 이미 「"+before+L"」입니다.");
            else if(geo_look(w,g,src,false))session::say(place+L"의 지역이점을 「"+before+L"」에서 「"+sedit::geo_name(game_world(),g)+L"」(으)로 바꿨습니다.");
            else session::say(L"이 지역이점은 쓸 수 없습니다.");
            m.geo_pick=false;break;
        }
        if(src==g) {session::say(L"같은 지역이점입니다. 처음 값으로 돌리려면 「원래대로」를 누르세요.");m.geo_pick=false;break;}
        if(geo_look(w,g,src,false))session::say(L"「"+before+L"」 자리에 「"+sedit::geo_name(game_world(),g)+L"」의 이름·효과를 썼습니다.");
        else session::say(L"원작 확인 함수가 이 값을 받아들이지 않아 쓰지 않았습니다.");
        m.geo_pick=false;
        break;
    }
    case LPeople:
        if(m.plist_mode==2 && !m.bond_of) {m.bond_of=static_cast<unsigned>(value);scroll[LPeople]=0;search[LPeople].clear();}
        else open_person(static_cast<unsigned>(value));
        break;
    case LTraitPick:m.trait_find=static_cast<unsigned>(value);scroll[LPeople]=0;break;
    case LPicker: {
        const unsigned n=target(about,AbPerson);if(!n || !m.picker)break;
        uint8_t *p=sedit::person_num(w,n);if(!p)break;
        const bool tactic=m.picker>=sedit::FieldTactic;
        const unsigned first=tactic?sedit::FieldTactic:sedit::FieldTrait,slots=tactic?sedit::TacticSlots:sedit::TraitSlots;
        for(unsigned k=0;k<slots;++k)if(first+k!=m.picker)if(const sedit::PersonField *o=sedit::person_field(first+k))
            if(sedit::read_person_field(p,*o)==static_cast<unsigned>(value)) {session::say(L"이미 다른 칸에 있는 항목입니다.");return;}
        if(live_person_field(n,m.picker,static_cast<unsigned>(value)))session::say(L"「"+slot_name(w,m.picker,static_cast<unsigned>(value))+(tactic?L"」을 넣었습니다.":L"」을 넣었습니다. 개성은 황금, 청, 적 순서로 놓입니다.")+(!tactic && value && posts::slot_limit()<posts::kSlots && !sedit::readable_traits(p,posts::slot_limit())?L" 모드 파일 SAN14F_modpack.dll이 작동하지 않아 게임에는 앞의 다섯 개만 나옵니다.":L""));
        else session::say(L"이 칸은 바꿀 수 없습니다.");
        m.picker=0;
        break;
    }
    case LRelPick:if(m.rel_slot>=0)if(const unsigned n=target(about,AbPerson))set_relation(n,static_cast<unsigned>(m.rel_slot),static_cast<unsigned>(value));m.rel_slot=-1;break;
    case LDest: {
        const unsigned n=target(about,AbPerson);if(!n)break;
        if(m.hold) {to_prison(w,static_cast<unsigned>(value),n);break;}
        if(m.home_pick)set_home(w,static_cast<unsigned>(value),n);
        else if(m.revive)revive_to(w,static_cast<unsigned>(value),n);
        else move_person(w,static_cast<unsigned>(value),n);
        break;
    }
    case LNewRuler:m.new_ruler=static_cast<unsigned>(value);scroll[LNewBase]=0;break;
    case LNewBase:m.new_base=static_cast<unsigned>(value);break;
    case LTraits:m.trait=static_cast<unsigned>(value);m.trait_pick_field=-1;break;
    case LTraitCondPick:
        if(const unsigned n=target(about,AbTrait);n && (m.trait_pick_field==0 || m.trait_pick_field==2 || m.trait_pick_field==5 || m.trait_pick_field==7)) {
            set_trait_field(n,static_cast<unsigned>(m.trait_pick_field),static_cast<int32_t>(value));
            m.trait_pick_field=-1;
        }
        break;
    case LTraitPersonPick:
        if(const unsigned n=target(about,AbTrait);n && (m.trait_pick_field==1 || m.trait_pick_field==3)) {
            set_trait_field(n,static_cast<unsigned>(m.trait_pick_field),static_cast<int32_t>(value));
            m.trait_pick_field=-1;
        }
        break;
    case LBaseTactic:
        if(const unsigned b=target(about,AbBase)) {
            if(live_tail(sedit::Op{sedit::OpKind::BaseFieldSet,b,sedit::BaseFieldTactic,static_cast<uint32_t>(value)}))session::say(L"「"+base_name(w,b)+L"」의 전법을 바꿨습니다.");
            else session::say(L"이 값은 바꿀 수 없습니다.");
        }
        m.base_tactic=0;break;
    case LTacticKindPick:
        if(const unsigned n=target(about,AbTactic);n && (m.tactic_pick_field==0 || m.tactic_pick_field==1)) {
            pick_tactic_kind(n,static_cast<unsigned>(m.tactic_pick_field),static_cast<unsigned>(value));
            m.tactic_pick_field=-1;
        } else if(n && m.tactic_pick_field==static_cast<int>(sedit::TacticFieldBase) && sedit::our_tactic(n)) {
            set_tactic_field(n,sedit::TacticFieldBase,static_cast<uint32_t>(value));m.tactic_pick_field=-1;session::say(L"바탕 전법을 「"+sedit::tactic_name(w,static_cast<unsigned>(value))+L"」으로 정했습니다.");
        }
        break;
    case LPostFx:m.post_fx_post=static_cast<unsigned>(value);m.post_fx_trait=false;break;   // v12
    case LPostFxPick:if(const unsigned n=target(about,AbPost))post_fx_pick(static_cast<unsigned>(value),n);break;
    case LFacePick:if(m.face_slot>=1 && m.face_slot<=sedit::HeaderFaces) {   // local403
        session::faces[m.face_slot-1]=value==FaceOriginal?-1:value;++edit::dirty;
        session::say(L"목록 초상화 "+std::to_wstring(m.face_slot)+L"을 바꿨습니다. 「저장」하면 시나리오 목록에 보입니다.");m.face_slot=0;}
        break;
    case LTactics:m.tactic=static_cast<unsigned>(value);m.tactic_pick_field=-1;break;
    case LCorps:m.corps_sel=static_cast<unsigned>(value);break;   // v11
    case LCorpsPick:if(const unsigned n=target(about,AbForce))corps_pick_done(static_cast<unsigned>(value),n);break;
    case LForce2:
        if(m.force_mode==1) {
            const unsigned from=target(about,AbForce);if(!from)break;
            const std::wstring a=force_name(w,from),b=force_name(w,static_cast<unsigned>(value));
            if(live_structure(sedit::Op{sedit::OpKind::ForceAbsorb,from,static_cast<uint32_t>(value),0}))session::say(L"「"+a+L"」을 「"+b+L"」에 흡수시켰습니다.");
            else session::say(L"흡수시킬 수 없습니다.");
            m.force_a=0;
        } else {
            if(live_structure(sedit::Op{sedit::OpKind::CorpsMerge,static_cast<uint32_t>(value),0,0}))session::say(L"군단을 제1군단에 합쳤습니다.");
            else session::say(L"이 군단은 합칠 수 없습니다.");
        }
        m.force_mode=0;
        break;
    default:break;
    }
}
static bool stat_cap_said(long long wanted) {   // edui1227-33: abilities go up to 200; why not now, when that part of the mod is off
    if(sedit::live_stat_cap()>=sedit::StatCapWide || wanted<=static_cast<long long>(sedit::live_stat_cap()))return false;
    // the code is ours, SAN14_Convenience.dll runs it (edui1228-16): without its ground table that DLL is not there and, had we stood in for it, another mod has one of the places
    const std::wstring stop=std::to_wstring(sedit::live_stat_cap())+L"에서 멈춥니다. ";
    session::say(marks::terrain_table() || editor_rows_alone()?L"능력치는 200까지 쓸 수 있습니다. 지금은 다른 모드와 겹쳐 "+stop+L"능력치를 바꾸는 다른 모드를 빼고, 설치 관리자에서 이 모드를 다시 설치하세요.":
        L"능력치는 200까지 쓸 수 있습니다. 지금은 모드 파일 SAN14_Convenience.dll이 작동하지 않아 "+stop+L"설치 관리자에서 모드를 다시 설치하세요.");return true;
}
static void step_field(unsigned id,int dir,bool shift,unsigned n) {
    if(!n)return;
    const sedit::World w=game_world();
    uint8_t *p=sedit::person_num(w,n);const sedit::PersonField *f=sedit::person_field(id);
    if(!p || !f)return;
    const int bias=static_cast<int>(sedit::person_field_bias(*f));
    const int delta=f->size==5?(shift?1:10):f->size==6?(shift?1000:100):(shift?10:1);
    int v=static_cast<int>(sedit::read_person_field(p,*f))+dir*delta;
    if(num_active)v=static_cast<int>(num_target)+bias;   // local408 내면 (-20..20), local409 시작 공로 (-1000..12000)
    v=std::max(static_cast<int>(f->min),std::min(static_cast<int>(sedit::person_field_max(*f)),v));
    if(id==sedit::FieldOwnVoice && v>0 && v<static_cast<int>(sedit::OwnVoiceMin))v=dir>0?static_cast<int>(sedit::OwnVoiceMin):0;   // te1223: the first 26 are the ordinary voices
    if(id==sedit::FieldJoined && num_active && num_target>0 && v<static_cast<int>(sedit::YearMin)) {session::say(L"임관 연도는 "+std::to_wstring(static_cast<int>(sedit::YearMin)-bias)+L"년부터 쓸 수 있습니다. 0을 쓰면 「없음」이 됩니다.");return;}
    if(id==sedit::FieldJoined && v<static_cast<int>(sedit::YearMin))v=dir>0 && !num_active?static_cast<int>(std::max(sedit::YearMin,sedit::world_year(w))):0;   // map1224-50: from 없음 to the year of the scenario
    if(!live_person_field(n,id,static_cast<unsigned>(v)))session::say(L"이 값은 바꿀 수 없습니다.");
}
static unsigned clamp_step(unsigned v,int d,unsigned lo,unsigned hi) {return static_cast<unsigned>(std::max(static_cast<int>(lo),std::min(static_cast<int>(hi),pick(static_cast<int>(v)+d))));}
// baseid-125: about = the thing the pressed number showed. Only numbers of the editor's own (brush size, filters) have none.
static void ground_num(unsigned id,int dir,bool shift);static void ground_step(unsigned hex);static void ground_drag(unsigned hex);static void ground_hover(unsigned hex);   // te1222, scenario_editor_ground_page.inl
static void ground_release();static void slide_follow();static void wall_follow(double cx);static void wall_let_go();static void penta_follow(double cx,double cy);static void years_follow(double cx);static void card_let_go(unsigned slide);
static bool making() {return m.copy_pick==CopyNewPerson || m.copy_pick==CopyGuests;}static void guest_page(const sedit::World &w);static bool guest_close();static bool guest_act(unsigned code);static bool guest_row(int value);static void guest_press(unsigned n);static bool guest_city();   // edui1227-34
static bool person_card_act(const sedit::World &w,unsigned code,unsigned about);static bool person_card_row(const sedit::World &w,unsigned lid,int value,unsigned about);static bool card_slide(const Event &e);static bool make_place(const sedit::World &w,unsigned b);static void name_next(int dir);static bool ground_tool();
static void step(unsigned arg,int dir,bool shift,unsigned about) {
    const int d=dir*(shift?10:1);
    if(force_step(arg,dir,shift,about))return;   // map1224-20
    if(arg==0x200+sedit::TacticFieldWait) {if(const unsigned n=target(about,AbTactic))step_tactic(sedit::TacticFieldWait,d,n);}   // te1223
    else if(arg<0x100) {if(const unsigned n=target(about,AbPerson))step_field(arg,dir,shift,n);}
    else if(arg<0x100+sedit::TraitFields){if(const unsigned n=target(about,AbTrait))step_trait(arg-0x100,d,n);}
    else if(arg>=0x200 && arg<0x200+sedit::TacticFieldMask){if(const unsigned n=target(about,AbTactic))step_tactic(arg-0x200,d,n);}
    else if(arg==0x300)m.new_color=clamp_step(m.new_color,d,0,60);
    else if(arg==0x301)m.transfer=clamp_step(m.transfer,d,1,500);
    else if(arg==0x302)m.natural_radius=clamp_step(m.natural_radius,dir,1,6);
    else if(arg==0xE00)m.t_amount=static_cast<int>(clamp_step(static_cast<unsigned>(m.t_amount),d,0,999));   // baseid-79
    else if(arg==0xE01)m.t_put=std::max(0ll,std::min(999999ll,pick(m.t_put+dir*(shift?1000:100))));   // edui1227: for several places
    else if(arg==0x306)m.place_radius=clamp_step(m.place_radius,dir,1,3);   // baseid-29
    else if(arg>=SlideArg && arg<SlideArg+0x10)ground_num(arg-SlideArg,dir,shift);   // te1222: a number beside a slider
    else if(arg==0x307) {   // map1224-16 표시 연도 더하기
        const unsigned now=sedit::shown_add_now(),next=clamp_step(now,dir*(shift?100:10),0,sedit::ShownAddMax);
        if(next!=now && !live_keyed({sedit::Op{sedit::OpKind::YearShown,0,0,next}},{}))session::say(L"표시 연도를 바꿀 수 없습니다. 다른 모드가 같은 자리를 쓰고 있습니다.");
    }
    else if(arg>=TribeArg && arg<TribeArg+sedit::TribeFields) {if(const unsigned n=target(about,AbForce))step_tribe(n,arg-TribeArg,dir,shift);}
    else if(arg==0x305) {   // baseid-23 모델 각도 (the walls stay)
        const unsigned a=target(about,AbArea);if(!a)return;
        const int v=pick(static_cast<int>(sedit::gate_angle(game_world(),a))+d);
        live_gate_angle(a,static_cast<unsigned>((v%360+360)%360));
    }
    else if(arg==0x304) {   // map1224-50 the month it starts in
        if(!session::base_month)return;
        const unsigned now=session::month?session::month:session::base_month,next=clamp_step(now,dir,1,12);if(next!=now) {session::month=next;++edit::dirty;++rev;}
    }
    else if(arg==0x303) {   // v6 scenario start year (saved with the scenario, no op)
        if(!session::base_year)return;
        want_year(clamp_step(year_now()+sedit::shown_add_now(),d,sedit::YearMin,year_now()+sedit::ShownAddMax));   // map1224-18
    }
    else if(arg>=0x400 && arg<0x400+sedit::BaseFields){if(const unsigned n=target(about,AbBase))step_base_field(arg-0x400,dir,shift,n);}
    else if(arg>=0x500 && arg<0x500+sedit::TreasureFieldTemplate){if(const unsigned n=target(about,AbTreasure))step_treasure(arg-0x500,dir,shift,n);}
    else if(arg==0x500+sedit::TreasureFieldGive){if(const unsigned n=target(about,AbTreasure))set_treasure_field(n,sedit::TreasureFieldGive,d>0?1u:0u);}
    else if(arg>=0x600 && arg<0x600+sedit::FormationFields){if(const unsigned n=target(about,AbFormation))step_formation(arg-0x600,d,n);}
    else if(arg>=MatchArg && arg<MatchArg+0x400){if(const unsigned n=target(about,AbFormation))step_match(arg-MatchArg,d*10,n);}   // traits1227-2
    else if(arg>=FaceArg && arg<FaceArg+sedit::FrontCell){if(const unsigned n=target(about,AbFormation))step_face(arg-FaceArg,d*10,n);}   // facing1228
    else if(arg==0x700){if(const unsigned n=target(about,AbPerson))step_policy(dir,n);}
    else if(arg>=0x800 && arg<0x800+sedit::GeoFieldLook){if(const unsigned n=target(about,AbGeo))step_geo(arg-0x800,d,n);}
    else if(arg>=0x900 && arg<0x900+sedit::PerkCells)step_perk(arg-0x900,d);   // v8
    else if(arg>=0x420 && arg<0x420+sedit::AreaFields){if(const unsigned n=target(about,AbArea))step_area_field(arg-0x420,dir,shift,n);}   // v8 인구·치안, v9 건설 상한, v12 상업·농업·병영
    else if(arg>=0x430 && arg<0x430+sedit::AreaFields){if(const unsigned n=target(about,AbBase))step_area_sum(arg-0x430,dir,shift,n);}   // map1224-5
    else if(arg==0xB00){if(const unsigned n=target(about,AbForce))step_color_slot(d,n);}
    else if(arg==0xB20){if(const unsigned n=target(about,AbForce))step_rank(d,n);}   // v11
    else if(arg>=0xC00 && arg<0xC00+sedit::PostFields){if(const unsigned n=target(about,AbPost))step_post_value(arg-0xC00,dir,shift,n);}   // v12 관직 수치
    else if(arg>=0xD00 && arg<0xD0A) {   // local407 능력 범위 (하한 ≤ 상한 kept)
        const unsigned k=(arg-0xD00)/2;int &v=(arg&1)?m.stat_hi[k]:m.stat_lo[k];
        v=std::max(0,std::min(200,pick(v+d)));m.stat_on[k]=true;
        if(arg&1) {if(m.stat_lo[k]>v)m.stat_lo[k]=v;} else if(m.stat_hi[k]<v)m.stat_hi[k]=v;
        scroll[LPeople]=0;
    }
    else if(arg==0xD0A) {m.compat_base=std::max(-1,std::min(149,pick(m.compat_base+d)));scroll[LPeople]=0;}
    else if(arg==0xD0B) {m.compat_range=std::max(0,std::min(75,pick(m.compat_range+d)));scroll[LPeople]=0;}
    else if(arg==0xB10 || arg==0xB11){if(const unsigned n=target(about,AbDiplo))step_diplo(arg-0xB10,d,n&255u,n>>8);}
    else if(arg>=0xA04 && arg<0xA00+4*(sedit::CapClasses+1))step_cap((arg-0xA00)/4,(arg-0xA00)%4,dir,shift);
}
static void act(unsigned code,ULONGLONG now,unsigned about) {
    if(force_act(code,about) || search_act(code,about) || ship_act(code,about) || sortie_act(code,about))return;   // map1224-20, 85, ships1226
    const sedit::World w=game_world();
    // baseid-125: the thing the pressed button stood under (its page declares it with About); a button of the wrong page gives 0 and lost() says so
    const auto is=[&](AboutKind k) {return about>>24==static_cast<unsigned>(k)?about&0xFFFFFFu:0u;};
    const auto lost=[&](AboutKind k) {return !target(about,k);};
    const unsigned person=is(AbPerson),area=is(AbArea),base=is(AbBase),force=is(AbForce),treasure=is(AbTreasure),formation=is(AbFormation),geo_id=is(AbGeo);
    switch(code) {
    case ActMove:if(lost(AbPerson))break;m.dest=!m.dest;m.revive=m.home_pick=m.hold=false;m.picker=0;m.tool=m.dest?ToolPersonDest:ToolNone;scroll[LDest]=0;break;
    case ActRevive:if(lost(AbPerson))break;m.revive=!m.revive;m.dest=m.home_pick=m.hold=false;m.tool=m.revive?ToolReviveBase:ToolNone;scroll[LDest]=0;break;
    case ActFree:case ActKill: {
        if(lost(AbPerson))break;
        const std::wstring name=person_name(w,person);
        const sedit::Op op{code==ActFree?sedit::OpKind::PersonFree:sedit::OpKind::PersonKill,person,0,0};
        if(live_structure(op))session::say(L"「"+name+(code==ActFree?L"」을 재야로 돌렸습니다.":L"」을 사망 처리했습니다."));
        else session::say(L"군주·도독은 바꿀 수 없습니다.");
        break;
    }
    case ActNewForce: {
        if(lost(AbPerson))break;
        uint8_t *p=sedit::person_num(w,person);if(!p)break;
        const unsigned at=sedit::field<uint16_t>(p,sedit::off::PersonLocation);
        const std::wstring name=person_name_of(p),bn=base_name(w,at);
        if(live_new_force(person,at,0))session::say(L"「"+name+L"」이 「"+bn+L"」에서 독립해 새 세력을 세웠습니다. 되돌리기 기록은 지워졌습니다.");
        else session::say(L"신세력을 만들 수 없습니다.");
        break;
    }
    case ActPickClear:
        if(m.picker && !lost(AbPerson) && live_person_field(person,m.picker,0))session::say(L"칸을 비웠습니다.");
        m.picker=0;break;
    case ActPickClose:m.picker=0;break;
    case ActDestClose:m.dest=m.revive=m.home_pick=false;m.tool=ToolNone;
        m.hold=false;
        break;
    case ActCapture:if(lost(AbPerson))break;m.hold=!m.hold;m.dest=m.revive=m.home_pick=false;m.picker=0;m.tool=ToolNone;scroll[LDest]=0;search[LDest].clear();break;
    case ActAsMember:case ActAsCaptive:case ActAsFree:m.put_as=code-ActAsMember;break;   // baseid-126: the list of cities stays; no force is asked for
    case ActRelClear:if(m.rel_slot>=0 && !lost(AbPerson))set_relation(person,static_cast<unsigned>(m.rel_slot),0);m.rel_slot=-1;break;
    case ActRelClose:m.rel_slot=-1;break;
    case ActMutual:m.mutual=!m.mutual;break;
    case ActBonds:if(lost(AbPerson))break;m.plist_mode=2;m.bond_of=person;close_person();scroll[LPeople]=0;search[LPeople].clear();break;
    case ActBondsOther:m.bond_of=0;scroll[LPeople]=0;break;
    case ActBaseClear:m.pbase=0;scroll[LPeople]=0;break;
    case ActDisband: {
        if(lost(AbForce))break;
        const std::wstring a=force_name(w,force);
        if(live_structure(sedit::Op{sedit::OpKind::ForceDisband,force,0,0}))session::say(L"「"+a+L"」을 멸망시켰습니다. 무장은 재야가 됩니다.");
        else session::say(L"멸망시킬 수 없습니다.");
        m.force_a=0;break;
    }
    case ActExtinct: {
        if(lost(AbForce) || !tribe_force(static_cast<int>(force)))break;
        if(now>m.extinct_armed || m.extinct_for!=force) {m.extinct_armed=now+4000;m.extinct_for=force;session::say(L"한 번 더 누르면 이 이민족의 무장이 모두 사망하고 도시는 빈 성이 됩니다. 이민족이 아닌 무장은 재야가 됩니다.");break;}
        m.extinct_armed=0;
        const std::wstring a=force_name(w,force);
        if(live_structure(sedit::Op{sedit::OpKind::ForceExtinct,force,0,0}))session::say(L"「"+a+L"」을 없앴습니다. 도시는 빈 성이 됩니다.");
        else session::say(L"없앨 수 없습니다.");
        m.force_a=0;break;
    }
    case ActTribePage:m.force_mode=5;if(!tribe_force(m.force_a)) {m.force_a=0;for(unsigned f=sedit::TribeForceFirst;f<=sedit::TribeForceLast && !m.force_a;++f)if(sedit::force_alive(w,f))m.force_a=static_cast<int>(f);}break;   // map1224-16
    case ActTribe0:case ActTribe0+1:case ActTribe0+2:case ActTribe0+3:case ActTribe4:
        m.force_a=static_cast<int>(sedit::TribeForceFirst+(code-ActTribe0));m.tool=ToolNone;break;
    case ActTribePlace:
        m.tool=m.tool==ToolTribe?ToolNone:ToolTribe;if(m.tool==ToolTribe)session::say(L"「"+force_name(w,static_cast<unsigned>(m.force_a))+L"」의 성을 세울 땅을 누르세요. 다른 영역이어야 합니다. Esc로 끝냅니다.");break;
    case ActTribeBandits: {   // user 2026-12-24 「산적으로」: few, slow to grow back, near its hills
        if(lost(AbForce) || !sedit::tribe_force_id(force))break;
        const auto set=[&](unsigned k,uint32_t v){return sedit::Op{sedit::OpKind::TribeDef,force,k,v};};
        if(live_keyed({set(sedit::TribeTroops,30000),set(sedit::TribeRate,5),set(sedit::TribeLeast,200),set(sedit::TribeMost,1500),set(sedit::TribeChance,10),set(sedit::TribeReach,5)},{})) {
            trim_tribe_troops(force);session::say(L"산적 규칙을 넣었습니다: 상한 3만, 회복 5%, 출진 10%, 반응 5칸. 먼저 쳐들어오게 하려면 「모두와 적대로」도 누르세요.");
        } else session::say(L"이 규칙은 쓸 수 없습니다. 다른 모드가 같은 규칙을 쓰고 있습니다.");
        break;
    }
    case ActTribeHostile: {
        if(lost(AbForce) || !sedit::tribe_force_id(force))break;
        const std::vector<sedit::Op> ops=tribe_friends(w,force);unsigned refused=0;const unsigned done=ops.empty()?0u:live_bundle(ops,refused);
        session::say(done?L"세력 "+std::to_wstring(done)+L"곳과의 우호도를 0으로 했습니다. 이제 이웃 도시로 출진합니다.":std::wstring(L"바꿀 우호도가 없습니다."));break;
    }
    case ActTribeReset:if(!lost(AbForce) && live_tribe_reset(force))session::say(L"이 이민족의 규칙을 원작대로 돌렸습니다.");break;
    case ActTribesVoid: {
        if(now>m.tribes_armed) {m.tribes_armed=now+4000;session::say(L"한 번 더 누르면 이민족 성을 모두 지우고 이민족 무장을 모두 사망 처리합니다. 이민족이 아닌 무장은 재야가 됩니다.");break;}
        m.tribes_armed=0;
        if(const unsigned n=live_tribes_void()) {
            m.force_a=0;m.area=0;m.base_detail=0;m.owner_target=0;m.menu_on=false;
            session::say(L"이민족 성 "+std::to_wstring(n)+L"곳을 지웠습니다. 이민족 무장은 모두 사망했고, 땅은 이웃 영역에 붙었습니다. 되돌리기 한 번으로 모두 돌아옵니다.");
        }
        break;
    }
    case ActAbsorb:if(!lost(AbForce)) {m.force_mode=1;scroll[LForce2]=0;}break;
    case ActCorps:if(!lost(AbForce)) {m.force_mode=2;m.corps_sel=0;m.corps_pick=0;scroll[LCorps]=0;}break;
    case ActCorpsNew:case ActCorpsLeader:case ActCorpsAddBase:
        m.corps_pick=code==ActCorpsNew?1u:code==ActCorpsLeader?2u:3u;scroll[LCorpsPick]=0;search[LCorpsPick].clear();
        if(code==ActCorpsNew)editor_log("scenario_editor_corps_new_open",sedit::free_corps_slot(w)|(sedit::corps_count(w,force)<<8)|
            (sedit::next_corps_order(w,force)<<16),force);   // local388 diagnostic
        break;
    case ActCorpsPickClose:m.corps_pick=0;break;
    case ActCorpsMerge:
        if(live_structure(sedit::Op{sedit::OpKind::CorpsMerge,m.corps_sel,0,0})) {session::say(L"군단을 제1군단에 합쳤습니다.");m.corps_sel=0;}
        else session::say(L"이 군단은 합칠 수 없습니다.");
        break;
    case ActCreate:m.force_mode=3;m.new_ruler=m.new_base=m.new_color=0;m.tool=ToolCreateBase;scroll[LNewRuler]=0;break;
    case ActCreateGo:create_force();break;
    case ActSeat:seat_open();break;
    case ActSeatGo:seat_go();break;
    case ActRulerReset:m.new_ruler=0;m.new_base=0;break;
    case ActCreateBaseReset:m.new_base=0;break;
    case ActDefBack:if(is(AbTrait)) {m.trait=0;m.trait_pick_field=-1;}else if(is(AbTactic)) {m.tactic=0;m.tactic_pick_field=-1;m.look_pick=false;}break;   // by the page that drew it: 집중 편집 shows the 개성 page with another tab behind it, and 「목록」 did nothing there (found 2026-12-19)
    case ActReroll:reroll();break;
    case ActTraitPickClose:m.trait_pick_field=-1;break;
    case ActTacticPickClose:m.tactic_pick_field=-1;break;
    // v6
    case ActAreaBasePick:if(!lost(AbArea)) {m.area=area;m.area_base_pick=true;m.tool=ToolNone;scroll[LAreaBases]=0;reveal[LAreaBases]=static_cast<int>(area_home_base(w,area));}break;
    case ActAreaBaseClose:m.area_base_pick=false;break;
    case ActPlacePage:m.place_page=true;m.tool=ToolNone;scroll[LAreaBases]=0;search[LAreaBases].clear();break;   // baseid-29
    case ActPlaceClose:m.place_page=false;m.tool=ToolNone;break;
    case ActPadsTurn: {   // te1221: say what changed on the map, not only the switch
        pads_turn();const unsigned n=moved_places();const std::wstring count=std::to_wstring(n);
        if(pads_off())session::say(n?L"옮긴 거점 자리 자동 평탄화를 껐습니다. 새로 세우거나 옮긴 거점 "+count+L"곳의 자리가 원래 땅 모양으로 돌아갑니다.":
            std::wstring(L"옮긴 거점 자리 자동 평탄화를 껐습니다. 지금은 새로 세우거나 옮긴 거점이 없어서 지도에서 바뀐 곳은 없습니다."));
        else session::say(n?L"옮긴 거점 자리 자동 평탄화를 켰습니다. 새로 세우거나 옮긴 거점 "+count+L"곳의 자리를 평평하게 깎았습니다.":
            std::wstring(L"옮긴 거점 자리 자동 평탄화를 켰습니다. 지금은 새로 세우거나 옮긴 거점이 없어서 바뀐 곳은 없습니다. 거점을 세우거나 옮기면 그 자리를 바로 평평하게 깎습니다."));
        break;
    }
    case ActPadPick:m.tool=m.tool==ToolPadPick?ToolNone:ToolPadPick;break;
    case ActLookRules:m.look=m.look==1?0u:1u;
        session::say(m.look==1?L"판정만 바꾸기를 켰습니다. 이제 칠하면 이동·지형 판정만 바뀌고 지도 그림은 그대로 남습니다.":L"판정만 바꾸기를 껐습니다. 이제 칠하면 판정과 그림이 함께 바뀝니다.");break;
    case ActLookPicture:m.look=m.look==2?0u:2u;
        session::say(m.look==2?L"그림만 바꾸기를 켰습니다. 이제 칠하면 지도 그림만 바뀌고 이동·지형 판정은 그대로 남습니다.":L"그림만 바꾸기를 껐습니다. 이제 칠하면 판정과 그림이 함께 바뀝니다.");break;
    case ActCopyPickTool:m.tool=ToolCopyPick;break;
    case ActCopyPasteTool:
        if(copy_source>=sedit::HexCount) {m.tool=ToolCopyPick;session::say(L"먼저 「원작 지형 가져오기」로 가져올 곳을 누르세요.");}
        else m.tool=ToolCopyPaste;
        break;
    case ActPlaceNeutral:   // 2026-12-21 무소속
        m.place_neutral=!m.place_neutral;
        session::say(m.place_neutral?L"이제 새 마을·관문·항구는 무소속(주인 없음)으로 섭니다. 소속 성은 그대로 고릅니다.":L"이제 새 마을·관문·항구는 소속 성의 세력 땅으로 섭니다.");
        break;
    case ActPlaceTown:case ActPlaceGate:case ActPlacePort:case ActPlaceCity:
        m.place_kind=code==ActPlaceGate?sedit::TerrainGate:code==ActPlacePort?sedit::TerrainPort:code==ActPlaceCity?sedit::TerrainCity:sedit::TerrainTown;m.tool=ToolPlaceAdd;break;
    case ActKindTown:case ActKindGate:case ActKindPort:case ActKindCity: {
        const unsigned kind=code==ActKindGate?sedit::TerrainGate:code==ActKindPort?sedit::TerrainPort:code==ActKindCity?sedit::TerrainCity:sedit::TerrainTown;
        if(lost(AbArea))break;
        const unsigned was=area_place_base(w,area);const std::wstring old=sedit::land_base(was)?base_name(w,was):std::wstring();
        if(!tribe_sure(w,area,now))break;   // baseid-46
        const std::wstring named=sedit::shown_name(w,area);
        if(live_place_kind(area,kind)) {
            std::wstring t=L"「"+area_label(w,area)+L"」을 "+(kind==sedit::TerrainGate?L"관문으로 바꿨습니다.":kind==sedit::TerrainPort?L"항구로 바꿨습니다.":kind==sedit::TerrainCity?L"성으로 바꿨습니다. 이름·수치·무장은 우클릭 메뉴에서 바꿉니다.":L"마을로 바꿨습니다.");
            if(!old.empty())t+=L" 「"+old+L"」의 무장은 「"+base_name(w,area_home_base(w,area))+L"」(으)로, 딸린 지역은 가까운 성으로 옮겼습니다.";   // baseid-38·114
            if(named.size()>sedit::BaseNameMax && !sedit::made_up_name(named) && sedit::shown_name(w,area).size()<named.size())t+=L" 거점 이름은 여덟 글자까지라 「"+named+L"」을 줄여 썼습니다.";   // baseid-123
            if(new_ui)t+=homes_news(w);
            if(!old.empty()) {m.base_detail=0;m.owner_target=0;}
            session::say(t+fixdefs::geo_news(w,edit::current));
        }
        if(m.menu_on) {m.menu_page=0;menu_show_left();}
        break;
    }
    // baseid-32 map menu
    case ActMenuMove:if(lost(AbArea))break;m.area=area;m.tool=ToolAreaMove;m.tool_once=true;m.menu_on=false;session::say(L"「"+area_label(w,m.area)+L"」의 중심을 옮길 칸을 이 영역 안에서 누르세요. Esc로 그만둡니다.");break;
    case ActMenuKinds:m.menu_page=1;break;
    case ActMenuValues:m.menu_page=2;break;
    case ActMenuBack:m.menu_page=0;break;
    case ActMenuPlace:m.menu_ground=false;m.menu_page=0;menu_show_left();break;
    case ActMenuPick:if(lost(AbArea))break;set_tab(TabArea);m.area_mode=0;m.place_page=false;m.area=area;reveal[LAreas]=static_cast<int>(m.area);m.menu_on=false;
        session::say(L"「"+area_label(w,m.area)+L"」을 골랐습니다.");break;
    case ActMenuHome:
        if(lost(AbArea))break;
        set_tab(TabArea);m.area_mode=0;m.place_page=false;m.area=area;m.area_base_pick=true;scroll[LAreaBases]=0;reveal[LAreaBases]=static_cast<int>(area_home_base(w,m.area));
        m.tool=ToolAreaHome;m.menu_on=false;session::say(L"「"+area_label(w,m.area)+L"」이 속할 성의 영토를 지도에서 누르거나 목록에서 고르세요.");break;
    case ActMenuLink:if(lost(AbArea))break;m.area=area;m.tool=ToolAreaLink;m.menu_on=false;session::say(L"「"+area_label(w,m.area)+L"」과 이을 영역을 누르세요. 이미 이어진 영역을 누르면 끊깁니다. Esc로 끝냅니다.");break;
    case ActGateFree: {   // te1222
        const unsigned b=lost(AbArea)?0u:area_place_base(w,area);if(!b)break;
        const bool to=!sedit::gate_free(edit::current.ops,b);const std::wstring name=base_name(w,b);m.menu_on=false;
        if(live_gate_free(b,to))session::say(to?L"「"+name+L"」을 주인 없는 관문으로 두었습니다. 거기 있던 무장은 재야가 되고, 부대로 점령한 세력의 관문이 됩니다.":L"「"+name+L"」을 다시 「"+base_name(w,area_home_base(w,area))+L"」 소속으로 두었습니다. 거기 있던 재야는 그대로 재야입니다.");
        break;
    }
    case ActMenuOwner:
        if(const unsigned b=lost(AbArea)?0u:area_place_base(w,area)) {set_tab(TabBase);m.base_mode=0;m.owner_target=b;m.tool=ToolNone;scroll[LForces]=0;m.menu_on=false;session::say(L"목록에서 「"+base_name(w,b)+L"」의 새 주인 세력을 누르세요.");}
        break;
    case ActMenuPeople:
        if(const unsigned b=lost(AbArea)?0u:area_place_base(w,area)) {open_base_with_people(b);m.base_lower=0;m.menu_on=false;session::say(L"「"+base_name(w,b)+L"」의 무장입니다. 「무장 넣기」로 더 넣거나, 무장을 지도의 거점으로 끌어 놓으세요.");}
        break;
    case ActMenuRemove: {
        if(lost(AbArea))break;
        const std::wstring gone=place_shown_name(w,area),hidden=hidden_news(w,area);const unsigned kind=sedit::area_kind_now(w,area);
        if(const unsigned b=area_place_base(w,area))if(sedit::land_base(b)) {   // baseid-38
            unsigned heir=0;const bool tribe=sedit::tribe_city(b) && sedit::tribe_force_number(sedit::base_force(w,b));
            const bool fall=falls_with(w,b);const std::wstring whose=fall?force_name(w,sedit::base_force(w,b)):std::wstring();
            if(!tribe_sure(w,area,now) || !fall_sure(w,area,now))break;
            if(live_area_void(area,heir,fall)) {
                m.menu_on=false;m.area=0;m.base_detail=0;m.owner_target=0;
                if(tribe) {session::say(L"이민족 성 「"+gone+L"」을(를) 지웠습니다. 이 이민족의 무장은 모두 사망했고, 땅은 이웃 영역에 붙었습니다. 되돌리기로 다시 세울 수 있습니다.");break;}
                if(fall) {session::say(L"「"+gone+L"」 성을 지웠습니다. 「"+whose+L"」은(는) 멸망했고 무장은 재야가 되었습니다. 되돌리기 한 번으로 모두 돌아옵니다."+hidden+fixdefs::geo_news(w,edit::current));break;}
                session::say(L"「"+gone+L"」 "+place_kind_name(kind)+L"을(를) 지웠습니다. 무장은 「"+base_name(w,heir)+L"」(으)로, 딸린 지역은 가까운 성으로 옮겼습니다."+hidden+(new_ui?homes_news(w):std::wstring())+fixdefs::geo_news(w,edit::current));
            }
            break;
        }
        if(live_place_remove(area)) {m.menu_on=false;m.area=0;m.base_detail=0;session::say(L"「"+gone+L"」 "+place_kind_name(kind)+L"을(를) 지웠습니다. 되돌리기로 다시 세울 수 있습니다."+hidden);}
        break;
    }
    case ActMenuTown:case ActMenuGate:case ActMenuPort:case ActMenuCity: {
        const unsigned kind=code==ActMenuGate?sedit::TerrainGate:code==ActMenuPort?sedit::TerrainPort:code==ActMenuCity?sedit::TerrainCity:sedit::TerrainTown;
        m.menu_on=false;
        if(const unsigned made=live_place_add(m.menu_hex,kind,m.place_radius,0)) {
            set_tab(TabArea);m.area_mode=0;m.place_page=false;m.area=made;reveal[LAreas]=static_cast<int>(made);
            session::say(kind==sedit::TerrainCity?city_made_text(w,made):L"「"+area_label(w,made)+L"」 "+place_kind_name(kind)+L"을(를) 세웠습니다. 소속 성: "+base_name(w,area_home_base(w,made))+L". 우클릭하면 이름·중심·종류를 바꿀 수 있습니다.");
            if(new_ui)made_place(w,made);   // baseid-71
        }
        break;
    }
    case ActGateLeft:if(!lost(AbArea) && live_gate_turn(area,5))session::say(L"관문을 왼쪽으로 60° 돌렸습니다. 벽과 모델이 함께 돕니다.");break;   // baseid-23
    case ActGateRight:if(!lost(AbArea) && live_gate_turn(area,1))session::say(L"관문을 오른쪽으로 60° 돌렸습니다. 벽과 모델이 함께 돕니다.");break;
    case ActBaseBack:m.base_detail=0;m.put_pick=false;m.tool=ToolBaseDetail;break;
    case ActPut:if(!lost(AbBase)) {m.base_detail=base;m.put_pick=true;m.put_sel.clear();scroll[LPutPick]=0;}break;
    case ActPutClose:m.put_pick=false;m.put_sel.clear();break;
    case ActPutGo:if(!lost(AbBase))put_chosen_officers(w,base,put_as_now());break;   // v8
    case ActPutClear:m.put_sel.clear();break;
    case ActPolicyPick:if(!lost(AbPerson)) {m.policy_pick=true;scroll[LPolicyPick]=0;search[LPolicyPick].clear();
        if(uint8_t *p=sedit::person_num(w,person))reveal[LPolicyPick]=static_cast<int>(sedit::field<uint8_t>(p,0x14D));}break;
    case ActPolicyClose:m.policy_pick=false;break;
    case ActPostPick:m.post_pick=true;scroll[LPostPick]=0;search[LPostPick].clear();break;   // v11
    case ActPostClose:m.post_pick=false;break;
    case ActPostFx:set_tab(TabPost);m.post_fx=true;m.post_fx_post=0;m.post_fx_trait=false;scroll[LPostFx]=0;search[LPostFx].clear();break;   // v12
    case ActPostFxClose:m.post_fx=false;m.post_fx_post=0;break;
    case ActPostFxBack:if(m.post_fx_trait)m.post_fx_trait=false;else m.post_fx_post=0;break;
    case ActFace1:case ActFace2:case ActFace3:m.face_slot=code-ActFace1+1;scroll[LFacePick]=0;search[LFacePick].clear();break;   // local403
    case ActFaceBack:m.face_slot=0;break;
    case ActDock:m.dock=true;break;   // local405 / local406
    case ActUndock:m.dock=false;m.drag_on=false;session::say(L"무장 패널을 접었습니다. 위쪽 「무장」 단추로 다시 엽니다.");break;
    case ActDragClear:m.drag_sel.clear();break;
    case ActFilterReset:for(unsigned k=0;k<5;++k) {m.stat_lo[k]=0;m.stat_hi[k]=200;m.stat_on[k]=false;}m.filter_or=false;m.compat_base=-1;m.compat_range=10;scroll[LPeople]=0;break;   // local407
    case ActPutMode:m.put_mode=!m.put_mode;m.drag_sel.clear();m.drag_on=false;   // local406 「무장 넣기」
        if(m.put_mode) {m.person=-1;m.plist_mode=0;session::say(L"넣을 무장을 누르세요(여러 명). 고른 무장 하나를 지도의 성·관문으로 끌어 놓으면 모두 넣습니다.");}
        break;
    case ActPostFxTrait:m.post_fx_trait=true;scroll[LPostFxPick]=0;search[LPostFxPick].clear();break;
    case ActGovFirst:
        if(lost(AbPerson))break;
        if(uint8_t *p=sedit::person_num(w,person))if(const sedit::PersonField *gf=sedit::person_field(sedit::FieldGovernorFirst))
            if(!live_person_field(person,sedit::FieldGovernorFirst,sedit::read_person_field(p,*gf)?0u:1u))session::say(L"태수 우선을 바꿀 수 없습니다.");
        break;
    case ActGovernor:
        if(lost(AbPerson))break;
        if(uint8_t *p=sedit::person_num(w,person)) {
            const unsigned b=sedit::field<uint16_t>(p,sedit::off::PersonHome);
            if(live_structure(sedit::Op{sedit::OpKind::GovernorSet,b,person,0}))session::say(L"「"+person_name(w,person)+L"」을(를) 「"+base_name(w,b)+L"」 태수로 정했습니다 (태수 우선 켬).");
            else session::say(L"태수로 정할 수 없습니다 (군주·군단장이 사는 거점이거나 그 거점에 살지 않음).");
        }
        break;
    case ActTreasureNew: {
        const unsigned id=sedit::free_treasure_slot(w);
        if(!id) {session::say(L"빈 명품 칸이 없습니다.");break;}
        m.treasure=id;m.treasure_give=false;
        session::say(L"빈 명품 칸 #"+std::to_wstring(id)+L"을 열었습니다. 종류를 먼저 고른 뒤 이름을 쓰고 주인을 정하세요.");
        break;
    }
    case ActTreasureGive:if(!lost(AbTreasure)) {m.treasure_give=true;scroll[LTreasureOwner]=0;}break;
    case ActTreasureTake:if(!lost(AbTreasure))take_treasure(w,treasure);break;
    case ActTreasureBack:m.treasure=0;m.treasure_give=false;m.treasure_trait=false;break;
    case ActTreasureOwnerClose:m.treasure_give=false;m.treasure_trait=false;break;
    case ActTreasureTrait:if(!lost(AbTreasure)){m.treasure_trait=true;scroll[LTreasureTraitPick]=0;search[LTreasureTraitPick].clear();}break;   // ui1210-36
    case ActFormationReset:
        if(lost(AbFormation))break;
        reset_ship(formation);
        break;
    case ActTradeReset: {   // v8
        if(!perks::available())break;
        std::vector<sedit::Op> ops;std::vector<Piece> pieces;
        for(unsigned i=0;i<sedit::PerkTradeCells;++i)if(perks::read(i)!=perks::original(i)) {
            ops.push_back(sedit::Op{sedit::OpKind::PerkDef,i,0,perks::original(i)});pieces.push_back(Piece{reinterpret_cast<uint8_t *>(perks::cell(i)),4});
        }
        if(ops.empty())break;
        if(live_keyed(ops,pieces))session::say(L"교역 특전 수치를 원래 값으로 돌렸습니다.");else session::say(L"원래 값으로 돌리지 못했습니다.");
        break;
    }
    case ActSize1:case ActSize2:case ActSize3:case ActSize4: {
        if(lost(AbBase))break;
        const unsigned b=base,size=code-ActSize1+1;
        if(!sedit::city_number(b) || !sedit::base_at(w,b) || sedit::read_base_field(w,b,sedit::BaseFieldSize)==size)break;
        static const wchar_t *const sizes[sedit::CitySizeMax]={L"소규모",L"중규모",L"대규모",L"거대"};
        if(live_tail(sedit::Op{sedit::OpKind::BaseFieldSet,b,sedit::BaseFieldSize,size}))session::say(L"「"+base_name(w,b)+L"」을 "+sizes[size-1]+L" 성으로 바꿨습니다.");
        else session::say(L"규모를 바꿀 수 없습니다.");
        break;
    }
    case ActAreaCopy: {
        if(lost(AbArea))break;
        const unsigned src=area,b=area_home_base(w,area);
        if(!src || !b || !sedit::area_at(w,src))break;
        uint32_t want[sedit::AreaFieldEdge];for(unsigned f=0;f<sedit::AreaFieldEdge;++f)want[f]=sedit::read_area_field(w,src,f);   // v9 건설 상한, v12 기준값 too
        std::vector<sedit::Op> ops;std::vector<Piece> pieces;
        for(unsigned a=1;a<=sedit::MaxArea;++a)if(a!=src)if(uint8_t *ar=sedit::area_at(w,a))if(sedit::field<uint8_t>(ar,sedit::off::AreaHomeBase)==b)
            for(unsigned f=0;f<sedit::AreaFieldEdge;++f)if(sedit::read_area_field(w,a,f)!=want[f]) {
                const sedit::AreaFieldInfo info=sedit::area_field_info(f);
                ops.push_back(sedit::Op{sedit::OpKind::AreaFieldSet,a,f,want[f]});pieces.push_back(Piece{ar+info.offset,info.width});
            }
        if(ops.empty()) {session::say(L"이 거점의 지역은 이미 모두 같은 값입니다.");break;}
        if(live_keyed(ops,pieces))session::say(L"「"+base_name(w,b)+L"」의 모든 지역을 같은 인구·치안·건설 상한·상업·농업·병영 기준으로 맞췄습니다.");
        else session::say(L"값을 쓰지 못했습니다.");
        break;
    }
    case ActForceColor:if(!lost(AbForce)) {m.force_mode=4;m.diplo_other=0;scroll[LDiplo]=0;}break;   // v9
    case ActColorApply:if(!lost(AbForce))apply_color(now,force);break;   // a click while typing commits the text first (EvNameCommit before the press)
    case ActColorReset:if(!lost(AbForce))reset_color(force);break;
    case ActCapsReset: {
        std::vector<sedit::Op> ops;
        for(unsigned cls=1;cls<=sedit::CapClasses;++cls)for(unsigned f=0;f<sedit::CapFields;++f)
            if(sedit::cap_cell_on(cls,f) && limits::cell_ok(cls,f) && limits::read(cls,f)!=sedit::cap_original(cls,f))
                ops.push_back(sedit::Op{sedit::OpKind::CapDef,cls,f,sedit::cap_original(cls,f)});
        if(ops.empty())break;
        if(live_keyed(ops,std::vector<Piece>{}))session::say(L"규모별 상한을 원작 값으로 돌렸습니다.");else session::say(L"원래 값으로 돌리지 못했습니다.");
        break;
    }
    case ActSide:panel_right=!panel_right;++rev;session::say(panel_right?L"편집 패널을 오른쪽으로 옮겼습니다.":L"편집 패널을 왼쪽으로 옮겼습니다.");break;
    case ActGeoBack:m.geo=0;m.geo_pick=false;break;
    case ActProvince:if(!lost(AbBase)) {const unsigned b=base;m.menu_on=false;set_tab(TabGeo);m.geo=sedit::state_geo(w,sedit::state_of(w,b));m.geo_pick=false;m.province_city=b;scroll[LProvincePick]=0;}break;
    case ActProvinceClose:m.province_city=0;break;
    case ActGeoPick:if(!lost(AbGeo)) {m.geo_pick=true;scroll[LGeoPick]=0;}break;
    case ActGeoPickClose:m.geo_pick=false;break;
    case ActGeoReset:
        if(!lost(AbGeo) && geo_edited(w,geo_id)) {
            if(geo_look(w,geo_id,geo_id,true))session::say(L"「"+sedit::geo_name(game_world(),geo_id)+L"」을 원래 이름·효과·수치로 돌렸습니다.");
            else session::say(L"원래 값으로 돌리지 못했습니다.");
        }
        break;
    case ActTreasureTemplate:
        if(lost(AbTreasure))break;
        if(uint8_t *t=sedit::treasure_at(w,treasure)) {
            const unsigned src=first_of_kind(w,sedit::treasure_kind(t),treasure);
            if(!src) {session::say(L"같은 종류의 원작 명품이 없습니다.");break;}
            std::vector<sedit::Op> ops{sedit::Op{sedit::OpKind::TreasureSet,treasure,sedit::TreasureFieldTemplate,src}};
            if(!sedit::read_treasure_field(t,sedit::TreasureFieldGive))ops.push_back(sedit::Op{sedit::OpKind::TreasureSet,treasure,sedit::TreasureFieldGive,0});   // the choice made before stays
            if(live_keyed(ops,treasure_pieces(t)))
                session::say(L"「"+treasure_label(w,src)+L"」의 그림과 숨은 값을 썼습니다.");
            else session::say(L"쓸 수 없습니다.");
        }
        break;
    case ActHome:if(!lost(AbPerson)) {m.home_pick=!m.home_pick;m.dest=m.revive=m.hold=false;m.tool=m.home_pick?ToolHomeBase:ToolNone;scroll[LDest]=0;}break;
    default:break;
    }
}
static unsigned shown_officer() {return m.person>0?static_cast<unsigned>(m.person):0u;}   // a press on the map has no drawn spot: it is for the officer whose page is open
static void click_tool(unsigned hex) {
    const sedit::World w=game_world();uint8_t *h=sedit::hex_at(w,hex);if(!h)return;
    switch(m.tool) {
    case ToolTerrainPick: {
        const unsigned t=sedit::field<uint8_t>(h,sedit::off::HexTerrain);
        if(sedit::paintable_terrain(t)) {m.terrain=t;m.tool=ToolTerrain;}
        else session::say(std::wstring(L"「")+sedit::terrain_info(t).name+L"」 칸은 붓으로 쓸 수 없습니다.");
        break;
    }
    case ToolDetail:m.detail=hex;++map_rev;break;   // te1222 한 칸 자세히
    case ToolCopyPick:   // te1221 round 2 원작 지형 가져오기: the source, then the 붙이기 brush
        copy_source=hex;m.tool=ToolCopyPaste;
        session::say(L"이 자리의 원작 지형을 가져왔습니다. 이제 붙일 곳을 누르거나 끄세요. 처음 누른 칸에 가져온 칸이 오고, 둘레도 같은 모양으로 따라옵니다.");
        break;
    case ToolPadPick: {   // te1221 성 터 다시 맞추기: the place of the pressed cell's area
        const unsigned a=sedit::field<uint16_t>(h,sedit::off::HexArea);
        int spread=-1;const int done=a?place_pad(a,spread):-1;
        const std::wstring name=done>=0?L"「"+area_label(w,a)+L"」 ":std::wstring();
        if(done<0)session::say(L"이 칸에는 거점이 없습니다. 마을·성·관문·항구가 선 곳을 누르세요.");
        else if(!done)session::say(name+L"터는 이미 평평하게 맞춰져 있습니다.");
        else if(spread>=0 && spread<20)session::say(name+L"터는 원래 거의 평평했습니다(높낮이 차이 "+std::to_wstring(spread)+L"). 그래서 눈에 띄게 달라지지 않습니다. 되돌리기 한 번으로 돌아갑니다.");
        else if(spread>=0)session::say(name+L"터의 높낮이 차이 "+std::to_wstring(spread)+L"을(를) 없애고 평평하게 맞췄습니다. 되돌리기 한 번으로 돌아갑니다.");
        else session::say(name+L"터를 평평하게 맞췄습니다. 되돌리기 한 번으로 돌아갑니다.");
        break;
    }
    case ToolAreaPick: {
        const unsigned a=sedit::field<uint16_t>(h,sedit::off::HexArea);
        if(a) {m.area=a;m.tool=ToolArea;session::say(L"영역 "+std::to_wstring(a)+L"을 집었습니다. 지도를 누른 채 끌면 칠합니다.");}
        break;
    }
    case ToolTribe:   // map1224-16
        if(tribe_force(m.force_a) && live_tribe_settle(static_cast<unsigned>(m.force_a),hex,m.place_radius)) {
            m.tool=ToolNone;session::say(L"「"+force_name(w,static_cast<unsigned>(m.force_a))+L"」을(를) 여기에 세웠습니다. 원래 땅은 이웃 영역에 붙었습니다. 이름과 규칙은 왼쪽에서 바꾸세요.");
        }
        break;
    case ToolSearchPut:search_put(w,hex);break;   // map1224-85
    case ToolPlaceAdd:   // baseid-29
        if(const unsigned made=live_place_add(hex,m.place_kind,m.place_radius,m.place_home)) {
            m.area=made;const unsigned home=area_home_base(w,made);
            // 2026-12-21 무소속: the new town or port takes no owner; te1222: one 되돌리기 with the place
            const bool free_gate=m.place_neutral && m.place_kind==sedit::TerrainGate && live_gate_free(sedit::gate_number_of(edit::current.ops,made),true);   // te1222
            const bool neutral=m.place_neutral && (m.place_kind==sedit::TerrainTown || m.place_kind==sedit::TerrainPort) && sedit::area_can_be_neutral(w,made) &&
                live_keyed({sedit::Op{sedit::OpKind::AreaNeutral,made,0,1u}},{});
            if(free_gate)edit::undo.back().joined=true;   // its 되돌리기 counts the two edits itself
            if(neutral) {edit::undo.back().joined=true;--edit::dirty;refresh_owners();}
            session::say(m.place_kind==sedit::TerrainCity?city_made_text(w,made):L"「"+area_label(w,made)+L"」 "+place_kind_name(m.place_kind)+L"을(를) 만들었습니다. 소속 성: "+base_name(w,home)+
                (neutral || free_gate?L". 주인 없이(무소속) 시작합니다.":L"."));
            if(new_ui)made_place(w,made);   // baseid-71
        }
        break;
    case ToolAreaHome: {   // baseid-32
        const unsigned b=base_pick(hex);
        if(!m.area || !sedit::city_number(b)) {session::say(L"성의 영토를 누르세요.");break;}
        if(live_area_base(m.area,b)) {session::say(L"「"+area_label(w,m.area)+L"」의 소속 성을 「"+base_name(w,b)+L"」로 바꿨습니다.");m.tool=ToolNone;m.area_base_pick=false;}
        else session::say(L"이 영역은 바꿀 수 없습니다.");
        break;
    }
    case ToolAreaLink: {   // baseid-33
        const unsigned a=sedit::field<uint16_t>(h,sedit::off::HexArea);bool joined=false;
        if(!m.area || !a || !sedit::area_at(w,a)) {session::say(L"영역이 없는 칸입니다.");break;}
        if(a==m.area) {session::say(L"「"+area_label(w,a)+L"」과 이을 다른 영역을 누르세요. Esc로 끝냅니다.");break;}
        if(live_area_link(m.area,a,joined))session::say(L"「"+area_label(w,m.area)+L"」과 「"+area_label(w,a)+(joined?L"」을 이었습니다.":L"」 사이를 끊었습니다.")+L" 이어서 누르거나 Esc로 끝냅니다.");
        break;
    }
    case ToolAreaMove:   // baseid-17
        if(m.area && live_area_move(m.area,hex))session::say(L"「"+area_label(w,m.area)+L"」의 중심을 옮겼습니다.");
        else break;
        if(m.tool_once) {m.tool_once=false;m.tool=ToolNone;}
        break;
    case ToolAreaBase: {
        const unsigned a=sedit::field<uint16_t>(h,sedit::off::HexArea);
        if(a && live_area_base(a,m.area_base))session::say(L"영역 "+std::to_wstring(a)+L"을 「"+base_name(w,m.area_base)+L"」에 붙였습니다.");
        else session::say(L"이 영역은 바꿀 수 없습니다.");
        break;
    }
    case ToolTransferFrom:transfer_from(w,area_home(hex));break;
    case ToolAreaTransfer:area_transfer_from(w,sedit::field<uint16_t>(h,sedit::off::HexArea));break;   // v6
    case ToolBaseDetail:if(const unsigned b=base_pick(hex)) {m.base_detail=b;m.put_pick=false;m.tool=ToolNone;scroll[LBaseOfficers]=0;m.base_area=0;scroll[LBaseAreas]=0;}break;
    case ToolHomeBase:set_home(w,area_home(hex),shown_officer());break;
    case ToolNatural:natural_stamp(hex,false);break;
    case ToolBaseOwner:if(const unsigned b=base_pick(hex))apply_base_owner(w,b);break;
    case ToolPersonBase:
        if(const unsigned b=base_pick(hex)) {m.pbase=b;scroll[LPeople]=0;session::say(L"「"+base_name(w,b)+L"」에 있는 무장만 보여 줍니다.");}
        break;
    case ToolPersonDest:move_person(w,base_pick(hex),shown_officer());break;
    case ToolReviveBase:revive_to(w,base_pick(hex),shown_officer());break;
    case ToolNone: {   // local388 (user 2026-12-05 「지도에서 성 누르면 거점상세로 들어가면 안되나?」): a city's / gate's own cell opens 거점 상세
        const unsigned f=sedit::field<uint16_t>(h,sedit::off::HexFacility);
        if(f>=1 && f<=sedit::LastCity && sedit::base_at(w,f))open_base_detail(f);
        break;
    }
    case ToolCreateBase: {
        const unsigned b=area_home(hex);
        if(!m.new_ruler)session::say(L"먼저 군주가 될 무장을 고르세요.");
        else if(b && sedit::new_force_base_ok(w,b))m.new_base=b;
        else session::say(L"이 거점으로는 새 세력을 세울 수 없습니다 (군주 거점·마지막 거점·이민족 도시).");
        break;
    }
    default:break;
    }
}
static void grow_step(unsigned hex);static unsigned screen_map_press(unsigned hex);static bool screen_press(const Event &e);static bool escape_screen();static bool form_wheel(const Event &e);static void form_step(int d);static void find_first();static void find_go(unsigned index);static void find_open();static void recent_go(size_t i);static void overlays_press(const Event &e);   // scenario_editor_screen.inl
static void chip_apply(unsigned f,long long v);static void chip_wheel(unsigned arg,int dir,bool shift);static void screen_frame(const sedit::World &w,unsigned hex,ULONGLONG now);static bool chip_chosen(unsigned b);
static void stroke_step(unsigned hex) {
    if(hex>=sedit::HexCount || hex==last_hex)return;
    if(m.grow_stroke) {grow_step(hex);last_hex=hex;++map_rev;return;}   // baseid-71
    if(m.tool==ToolBaseCells)base_cells_step(hex);
    else if(ground_tool())ground_step(hex);   // te1222
    else paint_area(hex,m.area,m.radius);
    if(!ground_tool() && edit::stroke_open && !edit::undo.empty())m.stroke_cells=static_cast<unsigned>(edit::undo.back().cells.size());   // v6 badge count
    last_hex=hex;++map_rev;   // local406: a stroke cell redraws the panel only when the map work rests (raster)
}
static unsigned own_base_cell(unsigned hex) {   // a city's / gate's own cell (+0x1A) -> that base, else 0
    uint8_t *h=sedit::hex_at(game_world(),hex);if(!h)return 0;
    const unsigned f=sedit::field<uint16_t>(h,sedit::off::HexFacility);
    return f>=1 && f<=sedit::LastCity && sedit::base_at(game_world(),f)?f:0;
}
// local405 drag: a pressed officer row released over the panel = open him (Shift = choose / unchoose); released over a city's or a gate's
// own cell on the map = the chosen officers (and the pressed one) go into that base: an owned base = its force, an empty base = 재야.
// Same path as 거점 상세 「N명 넣기」 (put_chosen_officers, one 되돌리기 step).
static void drag_release(bool over,unsigned onto) {   // onto: the base whose numbers were under the cursor (baseid-71), 0 = the cell under it
    m.drag_on=false;const unsigned n=m.drag_person;
    const bool from_put=m.drag_put;m.drag_put=false;   // baseid-82 「무장 드래그해서 성넣는기능도 있었으면 좋겠어 하나씩 하나씩 연속해서」
    const unsigned from=m.drag_from;m.drag_from=0;   // edui1227: a tile of 최근 편집 (number + 1) or a row of what was found (0x10000 + number)
    if(from && over) {if(from>=1u<<16)find_go(from-(1u<<16));else recent_go(from-1);return;}
    if(from>=0x10000u)m.hits=false;
    if(from_put && over) {if(uint8_t *p=sedit::person_num(game_world(),n))mark_put(n,p,m.base_detail);return;}
    if(over) {
        if(m.drag_shift || m.put_mode) {   // local406: 「무장 넣기」 chooses without Shift
            auto it=std::find(m.drag_sel.begin(),m.drag_sel.end(),n);
            if(it!=m.drag_sel.end())m.drag_sel.erase(it);else m.drag_sel.push_back(n);
        } else open_person(n);
        return;
    }
    const sedit::World w=game_world();unsigned b=onto?onto:own_base_cell(hovered_hex());
    if(new_ui && !b)b=base_pick(hovered_hex());   // its land will do
    if(!b) {session::say(L"무장은 지도의 성·관문 칸에 놓으세요.");return;}
    if(from_put) {   // the list stays open for the next one; a marked officer takes the other marked ones along
        const std::vector<unsigned> marked=m.put_sel;const bool group=put_chosen(n);
        if(!group)m.put_sel.assign(1,n);
        put_chosen_officers(w,b,put_as_now());const bool done=m.put_sel.empty();m.put_pick=true;if(!group || !done)m.put_sel=marked;
        editor_log("scenario_editor_drag_put",b,static_cast<unsigned>(group?marked.size():1u)|(done?(1u<<16):0u)|(1u<<17));return;
    }
    std::vector<unsigned> chosen=m.drag_sel;
    if(std::find(chosen.begin(),chosen.end(),n)==chosen.end())chosen.push_back(n);
    const std::vector<unsigned> keep=m.put_sel;const bool pick=m.put_pick;
    m.put_sel=chosen;put_chosen_officers(w,b);
    const bool done=m.put_sel.empty();m.put_sel=keep;m.put_pick=pick;
    if(done)m.drag_sel.clear();
    editor_log("scenario_editor_drag_put",b,static_cast<unsigned>(chosen.size())|(done?(1u<<16):0u));
}
static void map_press(DWORD thread) {
    const unsigned hex=hovered_hex();unsigned result=0;
    if(session::blocked)result=9;
    else if(hex>=sedit::HexCount)result=8;
    else if(new_ui && (result=screen_map_press(hex))!=0) {}   // baseid-71
    else if(m.tool==ToolTerrain || (m.tool==ToolArea && m.area) || (m.tool==ToolBaseCells && m.area_base)) {
        map_down=true;last_hex=sedit::HexCount;m.stroke_cells=0;stroke_step(hex);result=1;
    }
    else if((m.tool==ToolNone || m.tool==ToolPersonBase) && own_base_cell(hex)) {open_base_with_people(own_base_cell(hex));result=4;}   // local390: default click on a city / gate
    else if(m.tool!=ToolNone) {click_tool(hex);result=2;}
    else {result=3;session::say(L"지도 클릭은 편집기가 받습니다. 왼쪽 패널에서 붓이나 도구를 고르세요.");}
    if(press_logs<16) {
        ++press_logs;
        const unsigned same=thread==GetCurrentThreadId()?1u:0u,packed=static_cast<unsigned>(m.tool)|(result<<8)|(same<<16);
        editor_log("scenario_editor_map_press",packed,hex);
    }
}
// ---- text editing (edit frame)
static size_t text_limit(unsigned field) {
    return field==TfName?sedit::NameChars:field==TfTrait?sedit::off::TraitNameChars:field==TfIntro?sedit::IntroChars:field==TfTreasure?sedit::off::TreasureNameChars:
        field==TfColor?16:field==TfNum?9:
        field==TfPlace?place_name_limit(m.text_about&0xFFFFFFu):field==TfText?sedit::text_limit(m.text_list):field==TfDraft?sedit::text_limit(sedit::TextSurname+m.text_list):field==TfFlag?1:
        24;
}
static std::wstring trimmed(std::wstring t) {
    while(!t.empty() && t.back()==L' ')t.pop_back();
    while(!t.empty() && t.front()==L' ')t.erase(t.begin());
    return t;
}
static void table_typed(unsigned cell,const std::wstring &t);static void table_move(int dx,int dy);static void area_drop(bool over);   // scenario_editor_table.inl, scenario_editor_screen.inl
static void end_text(bool commit) {
    if(!m.text_field)return;
    const unsigned field=m.text_field,list=m.text_list,chip=m.chip_edit;
    m.text_field=TfNone;m.chip_edit=0;(void)chip;
    const unsigned cell=m.t_cell;m.t_cell=0;(void)cell;
    const std::wstring t=trimmed(m.text);
    const unsigned about=m.text_about,thing=about&0xFFFFFFu;m.text_about=0;   // baseid-125: the one the box was opened for
    if(field==TfPreset) {if(commit)m.p_name=t;return;}
    if(field==TfDraft) {if(commit && list<3)m.mk_name[list]=t;return;}
    if(field==TfText && t.empty() && (list==sedit::TextShipName || list==sedit::TextShipShort) && sedit::own_form(thing))return;   // edui1228: Enter on an empty box keeps the name; an original formation gets its first one back
    if(field==TfText) {if(commit && text_starts(list,about) && t!=trimmed(shown_text(list,thing)))text_done(list,thing,t);return;}   // te1223
    if(field==TfFlag) {if(commit && target(about,AbForce))set_flag_text(thing,t);return;}   // map1224-20
    if(field==TfSearch) {if(list<ListCount) {search[list]=commit?t:std::wstring();scroll[list]=0;}return;}
    if(commit && t.empty() && (field==TfTrait || field==TfTreasure || field==TfPlace)) {session::say(L"이름은 비울 수 없습니다. 앞의 이름을 그대로 둡니다.");return;}   // edui1228-13
    if(field==TfTrait) {if(commit && !t.empty() && target(about,AbTrait) && t!=sedit::trait_name(game_world(),thing))rename_trait(thing,t);return;}
    if(field==TfTreasure) {if(commit && !t.empty() && target(about,AbTreasure) && t!=sedit::treasure_name(game_world(),thing))rename_treasure(thing,t);return;}
    if(field==TfPlace) {   // baseid-18
        if(commit && !t.empty() && target(about,AbArea) && t!=place_shown_name(game_world(),thing)) {
            const std::wstring cut=t.substr(0,place_name_limit(thing));
            if(rename_place(thing,cut))session::say(L"이름을 「"+cut+L"」로 바꿨습니다.");
            else session::say(L"이름을 바꿀 수 없습니다.");
        }
        return;
    }
    if(field==TfNum && cell) {if(commit)table_typed(cell,t);return;}   // baseid-79
    if(field==TfNum) {   // v12: digits (and a leading minus) only; the stepper's own range
        if(!commit || !num_meta.count(num_key(m.num_about,m.num_arg)))return;
        std::wstring digits;bool minus=false;
        for(wchar_t c:t) {if(c>=L'0' && c<=L'9')digits+=c;else if(c==L'-' && digits.empty())minus=true;}
        if(digits.empty())return;   // local408: nothing typed = the value stays
        if(digits.size()>9) {session::say(L"숫자를 쓰세요.");return;}
        const NumMeta meta=num_meta[num_key(m.num_about,m.num_arg)];
        long long v=std::stoll(digits);if(minus)v=-v;
        if(chip && m.chip_sel.size()>1 && chip_chosen((chip-1)>>8)) {chip_apply((chip-1)&255u,v);return;}   // baseid-71: several bases at once
        const long long clamped=std::max(meta.lo,std::min(meta.hi,v));
        if(clamped==meta.v)return;
        num_active=true;num_target=clamped;
        step(m.num_arg,clamped>meta.v?1:-1,false,m.num_about);
        num_active=false;
        if(clamped!=v && !(m.num_arg<sedit::FieldLoyalty && about>>24==AbPerson && stat_cap_said(v)))session::say(L"범위 "+std::to_wstring(meta.lo)+L"~"+std::to_wstring(meta.hi)+L" 안으로 맞췄습니다: "+std::to_wstring(clamped));
        return;
    }
    if(field==TfColor) {   // v9: Enter (or a click elsewhere) with a new text applies it; 「이 색으로」 right after finds nothing left to do
        if(commit && !t.empty() && t!=m.color_text) {m.color_text=t;if(target(about,AbForce))apply_color(now_ms(),thing);}
        else if(commit)m.color_text=t;
        return;
    }
    if(field==TfIntro) {   // v6: empty = the original intro again
        if(commit && t!=shown_intro()) {
            session::edit_intro=t;session::intro_edited=true;++edit::dirty;
            session::say(t.empty()?std::wstring(L"설명을 비웠습니다. 저장하면 원래 설명을 씁니다."):L"설명을 바꿨습니다. 시나리오로 저장할 때 적용됩니다.");
        }
        return;
    }
    const bool changed=commit && !t.empty() && t!=shown_name();
    if(changed) {
        session::edit_name=t;session::name_edited=true;++edit::dirty;
        session::say(L"이름을 「"+t+L"」로 바꿨습니다. 시나리오로 저장할 때 적용됩니다.");
    }
    const unsigned from_keys=static_cast<unsigned>(InterlockedCompareExchange(&key_chars,0,0))&255u,from_chars=static_cast<unsigned>(InterlockedCompareExchange(&wm_chars,0,0))&255u,
        from_ime=static_cast<unsigned>(InterlockedCompareExchange(&ime_results,0,0))&255u;
    const unsigned what=static_cast<unsigned>(t.size())|(changed?256u:0u)|(commit?512u:0u),how=from_keys|(from_chars<<8)|(from_ime<<16);
    editor_log("scenario_editor_name",what,how);   // how: characters made from keys | WM_CHAR | IME results
}
static void start_text(unsigned field,unsigned list,unsigned about) {
    if(session::blocked) {drop_focus();return;}
    if(field<TfName || field>TfDraft || (field==TfFlag && !target(about,AbForce)) || (field==TfText && !text_starts(list,about)) || (field==TfPlace && !target(about,AbArea)) || (field==TfDraft && list>2) || (field==TfNum && !num_meta.count(num_key(m.num_about,m.num_arg))) || (field==TfSearch && list>=ListCount) || (field==TfTrait && !target(about,AbTrait)) || (field==TfTreasure && !target(about,AbTreasure)) ||
       (field==TfColor && !target(about,AbForce)))return;
    if(editing_field(field,list,about))return;
    if(m.text_field)end_text(true);
    m.text_field=field;m.text_list=list;m.text_about=about;const unsigned thing=about&0xFFFFFFu;
    if(field==TfName) {
        m.text=shown_name().substr(0,sedit::NameChars);
        InterlockedExchange(&key_chars,0);InterlockedExchange(&wm_chars,0);InterlockedExchange(&ime_results,0);
    } else if(field==TfSearch)m.text=search[list];
    else if(field==TfIntro)m.text=shown_intro().substr(0,sedit::IntroChars);
    else if(field==TfTreasure)m.text=sedit::treasure_name(game_world(),thing);
    else if(field==TfPlace)m.text=place_shown_name(game_world(),thing);   // baseid-18
    else if(field==TfText)m.text=shown_text(list,thing);   // te1223
    else if(field==TfPreset)m.text=m.p_name;   // baseid-86
    else if(field==TfDraft)m.text=m.mk_name[list];   // edui1227: the name of an officer who is not made yet
    else if(field==TfColor)m.text=m.color_text;   // v9
    else if(field==TfNum || field==TfFlag)m.text.clear();   // local408 (「0뒤에 입력하면 010 되거나 … 기존값 초기화」): typing starts empty; Enter on empty keeps the value
    else m.text=sedit::trait_name(game_world(),thing);
    m.caret=m.text.size();
}
// ---- baseid-32 지도 우클릭 메뉴: what stands on the pressed place, with the actions the panel has. It draws with the panel's
// own widgets into its own bitmap; the presses go through press() like the panel's (event value 1 = from the menu).
namespace menu {
constexpr double W=264,Item=32,Room=560;
static HDC dc;static HBITMAP bitmap;static HGDIOBJ first_bitmap;static uint32_t *bits;static int width,height;
static void swap_canvas() {   // the panel's drawing functions work on this bitmap until the second call
    std::swap(gfx::dc,dc);std::swap(gfx::bitmap,bitmap);std::swap(gfx::first_bitmap,first_bitmap);std::swap(gfx::bits,bits);
    std::swap(gfx::width,width);std::swap(gfx::height,height);
}
static const wchar_t *kind_word(unsigned kind) {return kind==sedit::TerrainCity?L"성":kind==sedit::TerrainGate?L"관문":kind==sedit::TerrainPort?L"항구":kind==sedit::TerrainTown?L"마을":L"영역";}
static double draw(const sedit::World &w) {   // the height used
    using namespace gfx;
    const unsigned a=m.menu_area,kind=sedit::area_kind_now(w,a),b=area_place_base(w,a),home=area_home_base(w,a);const About place(AbArea,a);
    const bool city=kind==sedit::TerrainCity,gate=kind==sedit::TerrainGate,tribe=sedit::tribe_city(b) && sedit::tribe_force_number(sedit::base_force(w,b)),sure=tribe && compose_now<m.tribe_armed && m.tribe_armed_for==a;
    double y=10;
    const auto item=[&](const std::wstring &t,unsigned code,bool on=true,unsigned look=SPlain){const Why why(L"이미 이 종류입니다.");button(10,y,W-20,Item-4,t,HAct,code,on,false,look,FSmall);y+=Item;};
    text(12,y,W-24,26,place_shown_name(w,a).empty()?area_label(w,a):place_shown_name(w,a),FHead,tone::Title);y+=26;
    text(12,y,W-24,22,std::wstring(kind_word(kind))+(city || !home?L"":L"  ·  소속 "+base_name(w,home))+(b && sedit::base_force(w,b)?L"  ·  "+force_name(w,sedit::base_force(w,b)):L""),FTiny,tone::Muted);y+=26;
    fill(10,y,W-20,1,tone::GoldDim);y+=7;
    if(new_ui && m.menu_page==0 && kind)item(L"영역 넓히기",ActMenuGrow);   // baseid-71 「우클릭하면 영역 넓히기 메뉴같은거」
    if(m.menu_ground) {
        if(new_ui)item(L"이 지형으로 칠하기",ActMenuPaint);
        item(L"여기에 마을 추가",ActMenuTown);item(L"여기에 관문 추가",ActMenuGate);item(L"여기에 항구 추가 (가까운 물가)",ActMenuPort);item(L"여기에 성 추가",ActMenuCity);
        if(new_ui) {item(L"여기에 보물 숨기기",ActMenuHide);item(L"여기에 명승지 놓기",ActMenuScenic);item(L"여기에 전법서 숨기기",ActMenuBook);}   // map1225-6
        item(L"이 영역 고르기",ActMenuPick);
        if(kind)item(std::wstring(L"이 영역의 ")+kind_word(kind)+L" 메뉴 ▶",ActMenuPlace);
        else item(L"인접선 잇기·끊기",ActMenuLink);
        return y+6;
    }
    if(m.menu_page==3) {   // map1225-6
        item(L"여기에 보물 숨기기",ActMenuHide);item(L"여기에 명승지 놓기",ActMenuScenic);item(L"여기에 전법서 숨기기",ActMenuBook);
        item(L"◀ 뒤로",ActMenuBack);
        return y+6;
    }
    if(m.menu_page==1) {
        if(tribe) {text(12,y,W-24,22,sure?L"한 번 더 누르면 바꿉니다.":L"바꾸면 이민족 무장은 모두 사망합니다.",FTiny,tone::Muted);y+=24;}
        item(L"마을로",ActKindTown,kind!=sedit::TerrainTown);item(L"관문으로",ActKindGate,!gate);item(L"항구로",ActKindPort,kind!=sedit::TerrainPort);item(L"성으로",ActKindCity,!city);
        item(L"◀ 뒤로",ActMenuBack);
        return y+6;
    }
    if(m.menu_page==2 && b) {
        const About about(AbBase,b);   // baseid-119: the numbers of the pressed city, whatever the panel beside it shows
        for(unsigned f=0;f<sedit::BaseFields;++f) {
            if(!sedit::base_field_on(b,f) || f==sedit::BaseFieldSize || f==sedit::BaseFieldTactic)continue;
            const bool cap=f==sedit::BaseFieldGateCap;
            const uint32_t hi=cap?sedit::DurabilityCapMax:sedit::base_field_limit(w,b,f);
            num_stepper(12,y,sedit::base_field(f).label,sedit::read_base_field(w,b,f),cap?100:0,hi,0x400+f,hi>0,104);y+=Item;
        }
        item(L"◀ 뒤로",ActMenuBack);
        return y+6;
    }
    text(12,y,44,30,L"이름",FSmall,tone::Muted);text_box(58,y,W-68,30,TfPlace,0,place_shown_name(w,a),L"이름");y+=Item+2;
    item(L"중심 옮기기",ActMenuMove);
    if(gate) {button(10,y,(W-24)/2,Item-4,L"왼쪽 60°",HAct,ActGateLeft,true,false,SPlain,FSmall);button(14+(W-24)/2,y,(W-24)/2,Item-4,L"오른쪽 60°",HAct,ActGateRight,true,false,SPlain,FSmall);y+=Item;}
    if(b)item(city?L"병사·금·군량 등 수치 ▶":L"병사·내구 등 수치 ▶",ActMenuValues);
    item(L"종류 바꾸기 ▶",ActMenuKinds);
    if(city && b && !tribe && !sedit::tribe_city(b)) {const About about(AbBase,b);item(L"주: "+sedit::state_name(w,sedit::state_of(w,b))+L" (바꾸기)",ActProvince);}   // baseid-104
    if(!city)item(L"소속 성 바꾸기",ActMenuHome);
    if(sedit::land_base(b))item(L"주인 세력 바꾸기",ActMenuOwner);   // a new gate belongs to its home city's owner
    else if(gate && b)item(sedit::gate_free(edit::current.ops,b)?L"성 소속으로 되돌리기":L"주인 없이 두기",ActGateFree);   // te1222, or to nobody
    if(b)item(L"무장 보기·넣기",ActMenuPeople);
    if(new_ui)item(L"보물·명승지·전법서 ▶",ActMenuFound);
    item(L"인접선 잇기·끊기",ActMenuLink);
    if(new_ui)item(sedit::read_area_field(w,a,sedit::AreaFieldEdge)?L"포위점령 설정 (지금: 예외)":L"포위점령 설정 (지금: 일어남)",ActSiege);   // baseid-98
    item(tribe?sure?L"정말 지우기 (이민족 무장 사망)":L"이민족 성 지우기":falls_with(w,b) && compose_now<m.tribe_armed && m.tribe_armed_for==a?L"정말 지우기 (세력 멸망)":L"지우기",ActMenuRemove,true,SDanger);   // edui1228-30: every place
    return y+6;
}
struct Sig {uint64_t hover;unsigned rev,dirty,ops,comp,focus,hex,area,page;int bx,by,bw,bh;};   // no padding
static_assert(sizeof(Sig)==56,"Sig has no padding");
static Sig last;
}
static void hide_menu() {AcquireSRWLockExclusive(&lock);const bool was=menu_rev!=0;menu_rev=0;menu_hots.clear();ReleaseSRWLockExclusive(&lock);if(was)InterlockedExchange(&over_menu,0);menu::last=menu::Sig{};}
static void raster_menu() {
    const sedit::World w=game_world();
    if(m.menu_on && (session::blocked || !sedit::area_at(w,m.menu_area)))m.menu_on=false;   // 되돌리기 took the place away
    if(!m.menu_on) {if(menu_rev)hide_menu();return;}
    if(!gfx::faces[gfx::FSmall] || gfx::s<=0)return;   // the panel raster has not made the fonts yet
    menu::Sig sig{};std::wstring comp;
    AcquireSRWLockShared(&lock);sig.bw=buffer_w;sig.bh=buffer_h;comp=ime_comp;ReleaseSRWLockShared(&lock);
    sig.hover=InterlockedCompareExchange(&over_menu,0,0)?static_cast<uint64_t>(InterlockedCompareExchange64(&hover_key,0,0)):0;
    sig.rev=rev;sig.dirty=edit::dirty;sig.ops=static_cast<unsigned>(edit::current.ops.size()*131u+edit::undo.size());
    sig.comp=2166136261u;for(wchar_t c:comp)sig.comp=(sig.comp^static_cast<uint32_t>(c))*16777619u;
    sig.focus=static_cast<unsigned>(InterlockedCompareExchange(&text_focus,0,0));
    sig.hex=m.menu_hex;sig.area=m.menu_area|(m.menu_ground?1u<<16:0u);sig.page=m.menu_page|(compose_now<m.tribe_armed?1u<<8:0u);sig.bx=m.menu_bx;sig.by=m.menu_by;
    if(menu_rev && !memcmp(&sig,&menu::last,sizeof(sig)))return;
    std::vector<HotRect> keep;keep.swap(fresh);const uint64_t hover_was=hover_now;const std::wstring comp_was=comp_now;const PadAt pad_was=pad_at;
    menu::swap_canvas();
    double used=0;
    if(gfx::ensure(gfx::X(menu::W),gfx::X(menu::Room))) {
        gfx::ox=gfx::oy=gfx::bottom=0;hover_now=sig.hover;comp_now=comp;
        gfx::fill(0,0,menu::W,menu::Room,tone::Paper);
        used=menu::draw(w);
        gfx::frame(0,0,menu::W,used,tone::Gold,2);
        GdiFlush();SelectObject(gfx::dc,GetStockObject(SYSTEM_FONT));   // the faces can go when the size changes
        const int mw=gfx::width,mh=std::min(gfx::height,gfx::Y(used)),gap=gfx::X(10);
        AcquireSRWLockExclusive(&lock);
        const size_t n=static_cast<size_t>(mw)*static_cast<size_t>(mh);
        menu_pixels.resize(n);for(size_t i=0;i<n;++i)menu_pixels[i]=gfx::bits[i]|(255u<<24);
        menu_w=mw;menu_h=mh;
        menu_x=sig.bx+gap+mw<=sig.bw?sig.bx+gap:std::max(0,sig.bx-gap-mw);   // beside the press, inside the screen
        menu_y=std::max(0,std::min(sig.by,sig.bh-mh));
        menu_hots.swap(fresh);
        menu_rev=++menu_serial;if(!menu_rev)menu_rev=++menu_serial;
        ReleaseSRWLockExclusive(&lock);
        menu::last=sig;
    }
    menu::swap_canvas();
    fresh.swap(keep);hover_now=hover_was;comp_now=comp_was;pad_at=pad_was;
}
static void menu_show_left() {   // the panel shows the place of the menu too (「왼쪽 메뉴는 그대로 두고」)
    const sedit::World w=game_world();
    if(new_ui) {   // baseid-71: the mode stays
        const unsigned b=area_place_base(w,m.menu_area);const int mode=ui_mode();
        if(mode==1)choose_area(m.menu_area);else if(mode==0 && b)choose_base(b);else if(b)m.base_detail=b;
        m.area=m.menu_area;return;
    }
    if(const unsigned b=area_place_base(w,m.menu_area))open_base_detail(b);
    else {set_tab(TabArea);m.area_mode=0;m.place_page=false;reveal[LAreas]=static_cast<int>(m.menu_area);}
    m.area=m.menu_area;
}
static void open_map_menu(unsigned hex,int bx,int by) {
    if(session::blocked)return;
    if(m.text_field)end_text(true);
    if(map_down) {end_stroke();map_down=false;last_hex=sedit::HexCount;}
    m.drag_on=m.carry.on=false;m.grab=Model::Grab{};m.menu_on=false;
    if(m.tool==ToolAreaLink || m.tool==ToolAreaMove || m.tool==ToolAreaHome)m.tool=ToolNone;
    const sedit::World w=game_world();uint8_t *h=sedit::hex_at(w,hex);
    const unsigned a=h?sedit::field<uint16_t>(h,sedit::off::HexArea):0u;uint8_t *area=sedit::area_at(w,a);
    if(!area) {session::say(L"영역이 없는 칸입니다.");return;}
    const unsigned centre=sedit::field<uint16_t>(area,sedit::off::AreaCenter);
    bool near_centre=hex==centre;for(unsigned k=0;k<6;++k)near_centre=near_centre || sedit::hex_step(centre,k)==hex;
    m.menu_on=true;m.menu_hex=hex;m.menu_area=a;m.menu_page=0;m.menu_bx=bx;m.menu_by=by;
    m.menu_ground=!near_centre || !sedit::area_kind_now(w,a);
    if(!m.menu_ground)menu_show_left();
    static unsigned logged;if(logged<24) {++logged;editor_log("scenario_editor_map_menu",hex,a|(m.menu_ground?1u<<16:0u)|(sedit::area_kind_now(w,a)<<24));}
}
#include "scenario_editor_screen.inl"
static void text_changed() {if(m.text_field==TfSearch && m.text_list<ListCount) {search[m.text_list]=m.text;scroll[m.text_list]=0;}}
static void text_key(unsigned vk) {
    if(!m.text_field)return;
    std::wstring &t=m.text;
    if(m.caret>t.size())m.caret=t.size();
    if(vk==VK_BACK) {if(m.caret) {t.erase(m.caret-1,1);--m.caret;}}
    else if(vk==VK_DELETE) {if(m.caret<t.size())t.erase(m.caret,1);}
    else if(vk==VK_LEFT) {if(m.caret)--m.caret;}
    else if(vk==VK_RIGHT) {if(m.caret<t.size())++m.caret;}
    else if(vk==VK_HOME)m.caret=0;
    else if(vk==VK_END)m.caret=t.size();
    text_changed();
}
static void text_char(wchar_t ch) {
    if(!m.text_field || m.text.size()>=text_limit(m.text_field) || ch<32)return;
    if(m.text_field==TfName && (ch==L'\\' || ch==L'/' || ch==L':' || ch==L'*' || ch==L'?' || ch==L'"' || ch==L'<' || ch==L'>' || ch==L'|'))return;
    if(m.caret>m.text.size())m.caret=m.text.size();
    m.text.insert(m.caret,1,ch);++m.caret;
    text_changed();
}
static void escape(ULONGLONG now) {
    if(new_ui && grab_stop())return;   // edui1227: what is held is let go of, nothing changes
    if(m.menu_on) {if(m.menu_page)m.menu_page=0;else m.menu_on=false;}   // baseid-32
    else if(m.tab==TabFormation && m.form_shape && m.form_shape==m.formation)m.form_shape=0;   // troops1227
    else if(people_escape()) {}   // te1223
    else if(new_ui && escape_screen()) {}   // baseid-71
    else if(m.put_mode) {m.put_mode=false;m.drag_sel.clear();m.drag_on=false;}   // local406
    else if(m.picker)m.picker=0;
    else if(m.rel_slot>=0)m.rel_slot=-1;
    else if(m.dest || m.revive || m.home_pick || m.hold) {m.dest=m.revive=m.home_pick=m.hold=false;m.tool=ToolNone;}
    else if((m.tab==TabForce || m.tab==TabPolicy) && force_close())m.tool=ToolNone;   // map1224-20
    else if(m.area_base_pick)m.area_base_pick=false;   // v6
    else if(m.place_page && m.tab==TabArea) {if(m.tool!=ToolNone)m.tool=ToolNone;else m.place_page=false;}   // baseid-29
    else if(m.base_tactic && m.base_tactic==m.base_detail) m.base_tactic=0;
    else if(m.put_pick) {m.put_pick=false;m.put_sel.clear();}
    else if(m.policy_pick)m.policy_pick=false;   // v8
    else if(m.treasure_give)m.treasure_give=false;
    else if(m.treasure_trait)m.treasure_trait=false;   // ui1210-36
    else if(m.tab==TabTrait && m.trait_pick_field>=0)m.trait_pick_field=-1;
    else if(m.tab==TabTrait && m.trait)m.trait=0;
    else if(m.tab==TabPost && (m.post_fx_trait || m.post_fx_post)) {if(m.post_fx_trait)m.post_fx_trait=false;else m.post_fx_post=0;}   // v12; local403 관직 tab
    else if(m.tab==TabTactic && m.tactic_pick_field>=0)m.tactic_pick_field=-1;
    else if(m.tab==TabTactic && m.tactic)m.tactic=0;
    else if(m.tab==TabTreasure && m.treasure)m.treasure=0;
    else if(m.tab==TabFormation && m.match_open)m.match_open=false;   // traits1227-2
    else if(m.tab==TabGeo && m.province_city)m.province_city=0;
    else if(m.tab==TabGeo && m.geo_pick)m.geo_pick=false;   // Esc on an open 지역이점 asked to end the editing (found 2026-12-19)
    else if(m.tab==TabGeo && m.geo)m.geo=0;
    else if(m.tab==TabInfo && m.face_slot)m.face_slot=0;
    else if(m.tab==TabBase && m.base_detail) {m.base_detail=0;m.tool=m.base_mode==1?ToolBaseDetail:ToolNone;}
    else if(m.tool!=ToolNone && m.tool!=ToolPersonBase && !(m.tool==ToolBaseDetail && m.tab==TabBase && m.base_mode==1))   // 거점 상세 keeps its map pick
        m.tool=m.tab==TabPerson && m.person<0?ToolPersonBase:ToolNone;
    else exit_or_arm(now,true);
}
// local407: the scroll thumb of list bar_drag - 1 follows the cursor (press on the track, then while the button is down)
static void bar_follow() {
    if(!m.bar_drag || m.bar_drag>ListCount)return;
    const unsigned lid=m.bar_drag-1;const Bar &k=bars[lid];
    if(!k.on || k.count<=k.visible || gfx::s<=0)return;
    AcquireSRWLockShared(&lock);
    const int py=lid==LTable?surfaces[SurfTable].y:k.surf>=0?surfaces[k.surf].y:pix_y;   // baseid-79
    ReleaseSRWLockShared(&lock);
    const double dy=(InterlockedCompareExchange(&cursor_by,0,0)-py)/gfx::s;
    const double f=std::max(0.0,std::min(1.0,(dy-k.ty-k.thumb/2)/std::max(1.0,k.th-k.thumb)));
    const int top=static_cast<int>(f*(k.count-k.visible)+0.5);
    if(top!=scroll[lid]) {scroll[lid]=top;++rev;}
}
// local407 신분 단추 (local408: 사망 뺌): 일반·태수 → 재야 (PersonFree), 재야·사망·미등장 → 그 무장의 거점(없으면 등장 도시)에 넣기
// (주인 있는 거점 = 그 세력 일반, 빈 거점 = 재야; 무장 넣기와 같은 put_ops). One 되돌리기 step each.
static void cycle_status(unsigned lid,unsigned index) {
    if(lid>=ListCount || index>=row_values[lid].size())return;
    const unsigned n=static_cast<unsigned>(row_values[lid][index]);
    const sedit::World w=game_world();uint8_t *p=sedit::person_num(w,n);
    if(!p || !cycle_allowed(p))return;
    const unsigned st=sedit::field<uint8_t>(p,sedit::off::PersonStatus);
    const std::wstring name=person_name_of(p);
    std::vector<sedit::Op> ops;std::wstring after;
    if(st==sedit::StGovernor || st==sedit::StPlain) {ops.push_back(sedit::Op{sedit::OpKind::PersonFree,n,0,0});after=L"재야";}
    else {   // local408 (「신분 로테이션에서 사망은 빼줘」): 재야 / 사망 / 미등장 -> 그 거점에 넣기 (주인 있는 거점 = 일반)
        unsigned base=sedit::field<uint16_t>(p,sedit::off::PersonLocation);
        if(!sedit::base_at(w,base))base=sedit::field<uint16_t>(p,sedit::off::PersonHome);
        bool dead=false;
        if(!sedit::base_at(w,base) || !put_ops(w,n,base,ops,dead)) {session::say(L"「"+name+L"」은 둘 거점을 몰라 바꿀 수 없습니다. 무장 넣기로 거점에 넣으세요.");return;}
        if(st==sedit::StFree && !sedit::base_force(w,base)) {session::say(L"「"+name+L"」이 있는 「"+base_name(w,base)+L"」은 주인이 없어 일반으로 바꿀 수 없습니다. 무장 넣기로 다른 거점에 넣으세요.");return;}
        after=sedit::base_force(w,base)?L"「"+base_name(w,base)+L"」 일반":L"「"+base_name(w,base)+L"」 재야";
    }
    if(live_structure_ops(ops))session::say(L"「"+name+L"」의 신분을 "+after+L"(으)로 바꿨습니다.");
    else session::say(L"「"+name+L"」의 신분은 바꿀 수 없습니다.");
    editor_log("scenario_editor_status_cycle",n,st);
}
static void press(const Event &e,ULONGLONG now) {
    if(session::blocked && new_ui && e.id==HAct && e.arg==ActSide) {act(ActSide,now,0);return;}
    if(session::blocked && e.id!=HExit)return;
    if(m.year_ask) {if(e.id==HAct && e.arg>=ActYearAll && e.arg<=ActYearKeep) {year_answer(e.arg);++rev;}return;}   // map1224-18: the question first
    if(e.id==HName && (e.arg>>24)==TfNum) {m.num_open=(e.arg&0xFFFFFFu)+1;m.num_open_about=e.about;}
    else if(e.id!=HMinus && e.id!=HPlus && e.id!=HKey)m.num_open=0;   // edui1227
    if(new_ui && screen_press(e))return;   // baseid-71
    if(people_press(e,now))return;   // te1223
    switch(e.id) {
    case HName:
        if((e.arg>>24)==TfNum) {   // baseid-71: what was typed in another number box first (it went to the new box before)
            if(m.text_field==TfNum && (m.num_arg!=(e.arg&0xFFFFFFu) || m.num_about!=e.about))end_text(true);
            m.chip_edit=0;m.num_arg=e.arg&0xFFFFFFu;m.num_about=e.about;start_text(TfNum,0,e.about);
        } else start_text(e.arg>>8,e.arg&255u,e.about);break;   // v12 number box
    case HClear:
        if(e.arg<ListCount) {search[e.arg].clear();scroll[e.arg]=0;if(editing_field(TfSearch,e.arg)) {m.text.clear();m.caret=0;}}
        break;
    case HDelete:
        if(session::file.empty())break;
        if(now>m.delete_armed) {m.delete_armed=now+4000;session::say(L"한 번 더 누르면 이 시나리오를 목록에서 지웁니다.");break;}
        m.delete_armed=0;delete_scenario();break;
    case HTab:set_tab(static_cast<int>(e.arg%TabCount));break;
    case HSwatch:if(sedit::paintable_terrain(e.arg)) {m.terrain=e.arg;m.tool=ToolTerrain;}break;
    case HRadius:m.radius=e.arg%3;break;
    case HTool:
        m.tool=static_cast<Tool>(e.arg);m.tool_once=false;
        if(((m.tool==ToolArea || m.tool==ToolAreaTransfer) && !m.area) || ((m.tool==ToolAreaBase || m.tool==ToolBaseCells || m.tool==ToolTransferFrom) && !m.area_base))m.tool=ToolNone;
        m.area_base_pick=false;
        break;
    case HMode:
        if(e.arg>=40 && e.arg<45) {const unsigned k=e.arg-40;m.stat_on[k]=!m.stat_on[k];scroll[LPeople]=0;break;}   // local407 × / +
        if(e.arg==45) {m.compat_base=m.compat_base>=0?-1:0;scroll[LPeople]=0;break;}
        if(e.arg==46 || e.arg==47) {m.filter_or=e.arg==47;scroll[LPeople]=0;break;}
        if(e.arg<2) {m.natural_mode=e.arg==1;m.tool=m.natural_mode?ToolNatural:ToolNone;}
        else if(e.arg>=10 && e.arg<13) {
            const unsigned mode=e.arg-10;
            if(m.plist_mode==mode) {if(mode==1)m.trait_find=0;else if(mode==2)m.bond_of=0;}
            m.plist_mode=mode;scroll[LPeople]=0;
        } else if(e.arg==20 || e.arg==21) {m.area_mode=e.arg-20;m.tool=ToolNone;m.area_base_pick=false;}   // v6 영역 단위 / 거점 단위
        else if(e.arg==22 || e.arg==23 || e.arg==26) {   // v6 주인 바꾸기 / 거점 상세, v9 규모별 상한
            m.owner_target=0;m.base_mode=e.arg==26?2u:e.arg-22;m.put_pick=false;m.force_mode=0;m.force_open=false;
            m.tool=m.base_mode==1 && !m.base_detail?ToolBaseDetail:ToolNone;
        }
        else if(e.arg==50 || e.arg==51)m.yield_all=e.arg-50;   // map1224-5
        else if(e.arg==52 || e.arg==53)m.area_tab=e.arg-52;
        else if(e.arg==24 || e.arg==25)m.base_lower=e.arg-24;   // v8 거점 상세: 무장 / 지역
        break;
    case HFact: {
        const int v=e.arg?1:0,now_fact=session::fact>=0?session::fact:session::base_fact;
        if(v==now_fact)break;   // the chosen one again: nothing changes
        session::fact=v;++edit::dirty;session::say(v?L"사실 시나리오로 저장합니다.":L"가상 시나리오로 저장합니다.");
        break;
    }
    case HFormBit:
        if(const unsigned n=sedit::formation_officer(e.arg)?target(e.about,AbPerson):0u)if(uint8_t *p=sedit::person_num(game_world(),n))
            if(const sedit::PersonField *f=sedit::person_field(sedit::FieldFormation))
            {
                const uint32_t next=sedit::read_person_field(p,*f)^(1u<<e.arg);
                if(next!=sedit::formation_mask_fit(game_world(),next))   // local402: the sortie screen holds five land formations
                    session::say(L"땅 진형은 5개까지입니다 (출진 화면 진형 칸이 5개). 다른 진형을 먼저 끄세요.");
                else if(!live_person_field(n,sedit::FieldFormation,next))session::say(L"이 값은 바꿀 수 없습니다.");
            }
        break;
    case HPrinciple:
        if(const unsigned n=target(e.about,AbPerson);n && e.arg<7 && !live_person_field(n,sedit::FieldPrinciple,e.arg))session::say(L"이 값은 바꿀 수 없습니다.");
        break;
    case HForm:if(e.arg>=1 && (e.arg<=sedit::FormationLearnMax || sedit::ship_number(e.arg) || sedit::own_form(e.arg)))m.formation=e.arg;break;
    case HKind:m.natural=e.arg;m.tool=ToolNatural;break;
    case HStatus:m.pfilter=e.arg%6;scroll[LPeople]=0;break;
    case HForceStep:m.pforce=step_force_filter(game_world(),m.pforce,e.arg?1:-1);scroll[LPeople]=0;break;
    case HPage:m.page=new_ui && m.page==e.arg%6?CardMain:e.arg%6;m.card_pick=0;   // edui1227: the open row again = back to the first one
        m.face_pick=false;m.voice_pick=0;m.picker=0;m.item_pick=0;m.dest=m.revive=m.home_pick=m.hold=m.policy_pick=m.post_pick=false;m.rel_slot=-1;m.tool=ToolNone;break;
    case HRel:m.rel_slot=m.rel_slot==static_cast<int>(e.arg)?-1:static_cast<int>(e.arg);scroll[LRelPick]=0;
        if(m.rel_slot>=0 && m.person>=0)if(uint8_t *p=sedit::person_num(game_world(),static_cast<unsigned>(m.person)))
            reveal[LRelPick]=static_cast<int>(sedit::field<uint16_t>(p,sedit::relation_offset(e.arg)));
        break;
    case HMask:
        if(e.arg>=1 && e.arg<=sedit::FormationLearnMax)if(const unsigned n=target(e.about,AbTactic))if(uint8_t *t=sedit::tactic_at(game_world(),n))
            set_tactic_field(n,sedit::TacticFieldMask,sedit::read_tactic_field(t,sedit::TacticFieldMask)^(1u<<e.arg));
        break;
    case HPick:
        if(e.arg>=0x100 && e.arg<0x100+sedit::TraitFields) {
            const unsigned f=e.arg-0x100;
            m.trait_pick_field=m.trait_pick_field==static_cast<int>(f)?-1:static_cast<int>(f);
            if(m.trait_pick_field>=0) {
                const unsigned lid=(f==1 || f==3)?LTraitPersonPick:LTraitCondPick;
                scroll[lid]=0;search[lid].clear();
                if(uint8_t *t=sedit::trait_at(game_world(),m.trait))reveal[lid]=sedit::read_trait_field(t,f);
            }
        } else if((e.arg>=0x200 && e.arg<0x202) || e.arg==0x200+sedit::TacticFieldBase) {
            const unsigned f=e.arg-0x200;
            m.tactic_pick_field=m.tactic_pick_field==static_cast<int>(f)?-1:static_cast<int>(f);
            if(m.tactic_pick_field>=0) {
                scroll[LTacticKindPick]=0;search[LTacticKindPick].clear();
                if(uint8_t *t=sedit::tactic_at(game_world(),m.tactic))reveal[LTacticKindPick]=static_cast<int>(f==sedit::TacticFieldBase?sedit::tactic_base(m.tactic):sedit::read_tactic_field(t,f));
            }
        }
        break;
    case HMeritRank:
        if(const unsigned n=target(e.about,AbPerson);n && e.arg<=sedit::MeritRankMax && !live_person_field(n,sedit::FieldMeritRank,e.arg))session::say(L"이 값은 바꿀 수 없습니다.");
        break;
    case HMeritTroops:
        if(const unsigned n=target(e.about,AbPerson);n && e.arg<=sedit::MeritBonusMax && !live_person_field(n,sedit::FieldMeritTroops,e.arg))session::say(L"이 값은 바꿀 수 없습니다.");
        break;
    case HMeritArea:
        if(const unsigned n=target(e.about,AbPerson);n && e.arg<=sedit::MeritBonusMax && !live_person_field(n,sedit::FieldMeritArea,e.arg))session::say(L"이 값은 바꿀 수 없습니다.");
        break;
    case HSelf: {static const int selfs[3]={-1,0,12};if(const unsigned n=target(e.about,AbTrait);n && e.arg<3)set_trait_field(n,sedit::TraitFieldSelf,selfs[e.arg]);break;}
    case HRow:
        if((e.arg>>16)==LPeople && m.plist_mode==0 && (e.arg&65535u)<row_values[LPeople].size()) {   // local405: open / choose on release, drop on the map
            m.drag_on=true;m.drag_shift=e.shift;m.drag_person=static_cast<unsigned>(row_values[LPeople][e.arg&65535u]);break;
        }
        row_pressed(e.arg>>16,e.arg&65535u,e.about);break;
    case HScroll:if((e.arg>>16)<ListCount)scroll[e.arg>>16]+=(e.arg&1)?8:-8;break;
    case HBar:if(e.arg<ListCount) {m.bar_drag=e.arg+1;bar_follow();}break;   // local407
    case HCycle:cycle_status(e.arg>>16,e.arg&65535u);break;   // local407
    case HSort:if(e.arg<7) {if(m.psort==e.arg)m.pdesc=!m.pdesc;else {m.psort=e.arg;m.pdesc=e.arg>=2;}}break;   // local408 (stats start high first)
    case HKey:   // local408 number pad
        if(m.text_field!=TfNum)break;
        if((e.arg>='0' && e.arg<='9') || e.arg=='-')text_char(static_cast<wchar_t>(e.arg));
        else if(e.arg==8)text_key(VK_BACK);
        else if(e.arg==1) {m.text.clear();m.caret=0;}
        else if(e.arg==13) {end_text(true);if(InterlockedExchange(&text_focus,0))InterlockedExchange(&ime_detach_pending,1);}
        break;
    case HBack:close_person();break;
    case HMinus:case HPlus:step(e.arg,e.id==HPlus?1:-1,e.shift,e.about);break;
    case HSlot:m.picker=m.picker==e.arg?0:e.arg;m.dest=false;scroll[LPicker]=0;
        if(m.picker && m.person>=0)if(uint8_t *p=sedit::person_num(game_world(),static_cast<unsigned>(m.person)))if(const sedit::PersonField *f=sedit::person_field(m.picker))
            reveal[LPicker]=static_cast<int>(sedit::read_person_field(p,*f));
        break;
    case HAct:act(e.arg,now,e.about);break;
    case HLocked:if(e.arg<why_texts.size())session::say(why_texts[e.arg]);break;
    case HUndo:undo_last();break;
    case HSave:save_scenario(e.arg==1);break;   // v10: arg 1 = 새로 저장
    case HExit:exit_or_arm(now,false);break;
    default:break;
    }
}
static void num_nudge(int dir,bool shift) {   // edui1227: up and down in a number box: what was typed goes in, one step more, and typing goes on
    const unsigned arg=m.num_arg,about=m.num_about,chip=m.chip_edit;const uint64_t key=num_key(about,arg);
    end_text(true);
    if(chip)chip_wheel(chip-1,dir,shift);else step(arg,dir,shift,about);
    m.num_arg=arg;m.num_about=about;if(!num_meta.count(key)) {drop_focus();return;}
    start_text(TfNum,0,about);m.chip_edit=chip;
}
// edui1227-35: the button went up and no window told us (another program took the mouse in the middle): what is in the hand is let go of where it was. The message is waited for first. Either
// button counts: Windows can swap them.
static void release_lost(ULONGLONG now) {
    static ULONGLONG up_since;
    const bool hand=m.drag_on || m.grab.kind || m.carry.on || m.link_drag || m.t_drag || m.grow_stroke;
    if(!hand || key_down(VK_LBUTTON) || key_down(VK_RBUTTON)) {up_since=0;return;}
    if(!up_since) {up_since=now;return;}
    if(now-up_since<400)return;
    up_since=0;grab_stop();m.carry.on=m.link_drag=m.grow_stroke=false;m.t_drag=0;++rev;
}
static void tell_learned() {   // edui1228-7: a trait with a formation was given: what was switched on with it, behind the sentence of the press
    const sedit::FormsLearned l=forms_learned;forms_learned={};if(!l.officers && !l.full)return;
    const sedit::World w=game_world();std::wstring t;const auto name=[&](unsigned p) {return L"「"+sedit::ship_text_now(w,p,sedit::TextShipName)+L"」";};
    if(l.officers)t+=L" "+(l.officers>1?L"무장 "+std::to_wstring(l.officers)+L"명의 ":std::wstring())+(l.places==1?name(l.place):std::wstring(L"필요한"))+L" 진형도 켰습니다.";
    if(l.full) {uint8_t *p=sedit::person_num(w,l.person);t+=L" "+(l.full>1 || !p?L"무장 "+std::to_wstring(l.full)+L"명은":L"「"+person_name_of(p)+L"」은(는)")+L" 땅 진형 5칸이 모두 차서 "+name(l.full_place)+L"을(를) 켜지 못했습니다. 무장의 「진형」에서 하나를 끄면 켤 수 있습니다.";}
    session::say(session::message+t);
}
static void drain(ULONGLONG now) {
    std::vector<Event> batch;
    AcquireSRWLockExclusive(&lock);batch.swap(events);ReleaseSRWLockExclusive(&lock);
    const Patient patient;   // what a press asks for may wait a moment for a file
    for(const Event &e:batch) {
        switch(e.kind) {
        case EvPress:
            if(m.menu_on && e.value!=1 && e.id!=HKey)m.menu_on=false;
            if(new_ui)overlays_press(e);
            if(new_ui && grab_press(e))break;
            press(e,now);break;   // baseid-75: 자료 ▼ stays open until it is pressed again (「토글식으로 가자 선택하면 사라지는게 아니라」)
        case EvRelease:
            ground_release();
            if(map_down) {end_stroke();map_down=false;last_hex=sedit::HexCount;}
            m.grow_stroke=false;m.t_drag=0;
            if(m.link_drag)area_drop(e.value!=0);   // baseid-77
            if(m.carry.on)carry_release(e.id,e.arg,e.value!=0);   // map1225-6
            if(new_ui && m.grab.kind)grab_release(e);
            else if(new_ui && m.drag_on)drag_released(e);
            else if(m.drag_on)drag_release(e.value!=0,place_of_about(game_world(),e.about));   // local405 (value = released over the panel)
            break;
        case EvWheel: {
            const unsigned lid=e.id==HRow||e.id==HScroll?(e.arg>>16):e.id==HList || e.id==HBar?e.arg:new_ui && ((e.id==HName && (e.arg>>8)==TfPlace && m.base_lower) || (e.id==HAct && e.arg==ActPlateOpen))?static_cast<unsigned>(LBaseAreas):ListCount;   // the boxes in the list of a city's places scroll it too
            if(new_ui && form_wheel(e)) {}   // edui1228
            else if(e.id==HGuest || lid==LGuests)scroll[LGuests]-=e.value/120;   // edui1227-34
            else if(e.id==HFaceCell || lid==LFaceGrid)scroll[LFaceGrid]-=e.value/120;   // te1223: a row of faces
            else if(lid==LShapeGrid || (e.id==HAct && e.arg>=ActShape0 && e.arg<=ActShapeLast))scroll[LShapeGrid]-=e.value/120;   // troops1227
            else if((lid==LLookPick && m.look_part!=LookIcon) || lid==LHeldItem || lid==LItemTo || lid==LHideAll || lid==LPersonItem || lid==LPicFiles || lid==LPicMany || lid==LFaces)scroll[lid]-=e.value/120;   // map1225-8: a row of pictures
            else if(e.id==HPhoto)photo::wheel(e.arg,e.value);   // audit1226-31
            else if(lid<ListCount)scroll[lid]-=e.value/40;   // 120 per notch = 3 rows
            else if(e.id==HCell || e.id==HNumCell || e.id==HTSort || (e.id==HBar && e.arg==LTable))scroll[LTable]-=e.value/40;   // baseid-79
            else if(e.id==HFace || (e.id==HBar && e.arg==LFaces))scroll[LFaces]-=e.value/120;   // the portraits, row by row (the drawing keeps it in range)
            else if(e.id==HChip)chip_wheel(e.arg,e.value>0?1:-1,e.shift);   // baseid-71: the wheel steps a number
            else if(new_ui && !m.text_field && e.id==HName && (e.arg>>24)==TfNum)step(e.arg&0xFFFFFFu,e.value>0?1:-1,e.shift,e.about);
            break;
        }
        case EvKey:if(e.id==VK_ESCAPE)escape(now);
            else if(e.id=='Z') {if(fit_view_on())photo::undo();else if(!session::blocked && !m.text_field)undo_last();}   // baseid-78
            else if(e.id=='F') {if(!session::blocked && new_ui && !fit_view_on())find_open();}   // baseid-87, edui1227: the box at the top
            else if((e.id==VK_UP || e.id==VK_DOWN) && m.text_field==TfNum && !m.t_cell)num_nudge(e.id==VK_UP?1:-1,e.shift);   // edui1227
            else if(e.id==VK_TAB && new_ui && (m.text_field==TfDraft || (m.text_field==TfText && sedit::officer_name_text(m.text_list)))) {   // edui1227: 성, 이름, 자
                const unsigned first=m.text_field==TfDraft?0u:static_cast<unsigned>(sedit::TextSurname),field=m.text_field,about=m.text_about;start_text(field,first+(m.text_list-first+(e.shift?2u:1u))%3,about);
            }
            else if(e.id==VK_TAB && m.text_field==TfPlace && new_ui)name_next(e.shift?-1:1);   // edui1227-7: the name of the next place
            else if(e.id==VK_TAB || e.id==VK_UP || e.id==VK_DOWN)table_move(e.id==VK_TAB?(e.shift?-1:1):0,e.id==VK_UP?-1:e.id==VK_DOWN?1:0);   // baseid-79
            else text_key(e.id);
            break;
        case EvChar:text_char(static_cast<wchar_t>(e.id));break;
        case EvMapPress:if(m.menu_on) {m.menu_on=false;if(m.text_field)end_text(true);break;}   // baseid-32: a click beside the menu closes it
            m.home=m.hits=false;   // edui1227
            m.drag_on=m.carry.on=false;m.grab=Model::Grab{};if(!session::blocked && m.text_field)end_text(true);map_press(e.thread);break;
        case EvMapMenu:open_map_menu(hovered_hex(),static_cast<int>(e.id),static_cast<int>(e.arg));break;
        case EvNameCommit:
            if(e.id==VK_RETURN && m.t_cell) {table_move(0,1);break;}   // baseid-79: Enter goes on in the next row
            if(e.id==VK_RETURN && m.text_field==TfSearch && m.text_list==LFind) {end_text(true);find_first();break;}   // baseid-87
            end_text(true);break;
        case EvNameCancel:end_text(false);break;
        case EvLeave:grab_stop();m.carry.on=false;ground_release();if(map_down) {end_stroke();map_down=false;last_hex=sedit::HexCount;}break;
        default:break;
        }
        tell_learned();   // edui1228-7
    }
    if(!batch.empty())++rev;
    // edui1227-35: the keyboard is where the box is. A press that was refused left the keys here with no box, and a number of a place that opened with the press had no keys.
    AcquireSRWLockExclusive(&lock);const bool quiet=events.empty();ReleaseSRWLockExclusive(&lock);
    if(quiet && (m.text_field!=TfNone)!=(InterlockedCompareExchange(&text_focus,0,0)!=0)) {if(m.text_field)InterlockedExchange(&text_focus,1);else drop_focus();}
}
// ---- original parts, hover check
static void hide_originals(Obj state) {
    Obj objs[PartCount]={pointer(state,0x478)};
    static const unsigned members[PartCount-1]={0x178,0x180,0x188,0x190,0x1D0,0x1D8,0x1E0,0x1F0,0x198};
    Obj game=game_state(),game_layout=game?pointer(game,0x480):nullptr;
    for(unsigned k=0;k<PartCount-1;++k)objs[k+1]=game_layout?pointer(game_layout,members[k]):nullptr;
    for(unsigned k=0;k<PartCount;++k) {
        Obj o=objs[k];if(!o)continue;
        if(parts[k].obj!=o)parts[k]=Part{o,false};
        if(k==TerrainBox) {   // 923C60(obj, 1) as the toggle calls it when the game UI goes away
            if(dword(o,0x184))continue;
            fn<void(__fastcall *)(Obj,int)>(GA_923C60)(o,1);
        } else {
            if(!fn<int(__fastcall *)(Obj)>(GA_871600)(o))continue;
            reinterpret_cast<void(__fastcall *)(Obj,int)>(vslot(o,0xC8))(o,0);   // the original toggle's call shape (453370)
        }
        parts[k].hidden=true;
        if(hide_logs<24) {
            ++hide_logs;
            const unsigned vtable=static_cast<unsigned>(*reinterpret_cast<uintptr_t *>(o)-reinterpret_cast<uintptr_t>(image));
            editor_log("scenario_editor_hide",k,vtable);
        }
    }
}
static void log_hover() {   // first-run check that the map frame keeps the cursor cell up to date while the buttons are blocked
    Obj s=scene();if(!s || hover_logs>=10)return;
    const uint32_t raw=dword(s,0x2F4B4),filtered=dword(s,0x2F4B0);
    if(raw==last_raw && filtered==last_filtered)return;
    last_raw=raw;last_filtered=filtered;++hover_logs;
    editor_log("scenario_editor_hover",raw,filtered);
}
static unsigned fault_code;   // a non-exception failure found by the frame (5 = no raster within 3 s)
// Layout calls overlay subscribers in subscription order and Convenience subscribes its unified overlay lazily (advisor, CCZ, or the
// terrain renderer's first mark, which can come from this editor's own paint). Its Present draws the terrain renderer onto the back buffer,
// so a later subscription would paint ground over the panel. Ask Convenience to subscribe first (overlay.first on SAN14_Host.dll;
// a no-op when it is already installed); without Convenience nothing else draws on
// the strategy map. Refactor stage 4.7 (2026-12-14): was the last editor -> Convenience lookup by DLL name (review M-7).
static unsigned overlay_first() {return host_links::overlay_first();}
static bool services() {
    if(services_tried)return services_ok;
    services_tried=true;
    const unsigned first=overlay_first();
    const int a=layout->overlay_subscribe(&present,nullptr),b=layout->wndproc_subscribe(&window_proc,nullptr);
    services_ok=a>=0 && b>=0;
    editor_log("scenario_editor_services",static_cast<unsigned>(a+1)|(first<<16),static_cast<unsigned>(b+1));   // first: 0 no Convenience, 1 no install(), 2 called
    return services_ok;
}
static void frame(Obj state) {
    if(!services()) {broken=true;return;}
#ifndef SEDIT_HARNESS
    base_ext_hooks::kept_blocks::sweep();const base_ext_hooks::kept_blocks::Edit own;   // baseid-48
#endif
    const bool top=fn<bool(__fastcall *)(Obj)>(GA_572670)(state);   // 572670: the state is the top of the state stack (no dialog over it)
    if(!top) {
        ground_release();
        if(map_down) {end_stroke();map_down=false;}
        return;   // the heartbeat lapses: the dialog gets the game's input
    }
    const ULONGLONG now=now_ms();
    if(!started) {
        started=true;
        std::string bytes;
        if(session::base>0 && read_original(session::base,bytes))base_title=sedit::header_name(bytes);
        start_year=0;pairs_ready=false;
        if(sedit::scenario_header_ok(bytes)) {
            const unsigned y=static_cast<unsigned char>(bytes[sedit::HeaderYearAt])|(static_cast<unsigned>(static_cast<unsigned char>(bytes[sedit::HeaderYearAt+1]))<<8);
            if(y>=sedit::YearMin && y<=sedit::YearMax)start_year=y;
        }
        editor_log("scenario_editor_v5_start",start_year,0);
        mouse_filter::install();
        if(session::blocked)session::say(L"이 시나리오는 편집할 수 없습니다. 끝내기를 누르세요.");
        else if(new_ui)session::say(L"위쪽에서 무장·영역·지형을 고르세요. 편집하는 동안 게임 시간은 흐르지 않습니다.");
        else session::say(L"게임 지도 위에서 바로 편집합니다. 시간은 흐르지 않고, 지도 클릭은 모두 편집기가 받습니다.");
        if(new_ui)set_tab(TabBase);else
        set_tab(TabTerrain);
        started_at=now;
    }
    if(!have_raster && now-started_at>3000) {fault_code=5;return;}   // Present never drew the panel: give the input back
    InterlockedExchange(&shown,1);
    InterlockedExchange64(&alive_until,static_cast<LONG64>(now+300));
    InterlockedExchange64(&mouse_filter::block_until,static_cast<LONG64>(now+200));
    const bool over=InterlockedCompareExchange(&over_panel,0,0)!=0;
    InterlockedExchange(&mouse_filter::wheel_block,over?1:0);
    InterlockedExchange(&mouse_filter::key_block,InterlockedCompareExchange(&text_focus,0,0)?1:2);
    sync_key_block(InterlockedCompareExchange(&text_focus,0,0)!=0);
    hide_originals(state);
    log_hover();
    drain(now);photo::tick(now);
    release_lost(now);
    if(m.bar_drag) {if(key_down(VK_LBUTTON))bar_follow();else m.bar_drag=0;}   // local407
    if(m.slide) {if(key_down(VK_LBUTTON))slide_follow();else ground_release();}   // te1222
    if(map_down) {
        if(!key_down(VK_LBUTTON)) {ground_release();end_stroke();map_down=false;last_hex=sedit::HexCount;}
        else if(!over) {stroke_step(hovered_hex());ground_drag(hovered_hex());}
    } else if(!over)ground_hover(hovered_hex());
    if(recolor_pending && !map_down)recolor_areas();   // v8: one rebuild of the area colours per finished action
    if(!session::message.empty() && now-session::message_at>9000) {session::message.clear();++rev;}
    raster(over?sedit::HexCount:hovered_hex(),now);
    raster_badge(game_world());
    if(new_ui)screen_frame(game_world(),over?sedit::HexCount:hovered_hex(),now);   // baseid-71
    raster_menu();
    const bool linking=m.tool==ToolAreaLink;   // baseid-33: the lines of key 4 while 인접선 runs, then as they were
    if(linking && !lines_ours && !link_lines())lines_ours=link_lines(1);
    else if(!linking && lines_ours) {lines_ours=false;link_lines(0);}
    if(want_exit) {want_exit=false;request_exit(state);}
}
static unsigned frame_seh(Obj state) {
    __try {frame(state);return 0;}
    __except(fail_note::fault("editor.frame",GetExceptionInformation())) {return GetExceptionCode();}
}
// After a fault the panel goes away and the original strategy screen comes back as an ordinary game (no turn hold; the original system
// menu returns to the title).
static unsigned restore_seh() {
    __try {
        for(unsigned k=0;k<PartCount;++k) {
            Part &p=parts[k];if(!p.obj || !p.hidden)continue;
            if(k==TerrainBox)fn<void(__fastcall *)(Obj,int)>(GA_923C60)(p.obj,0);
            else reinterpret_cast<void(__fastcall *)(Obj,int)>(vslot(p.obj,0xC8))(p.obj,1);
            p.hidden=false;
        }
        return 0;
    }
    __except(EXCEPTION_EXECUTE_HANDLER) {return GetExceptionCode();}
}
static void frame_guarded(Obj state) {
    if(broken)return;
    unsigned code=frame_seh(state);
    if(!code && fault_code) {code=fault_code;fault_code=0;}
    if(!code)if(const LONG f=InterlockedExchange(&present_fault,0))code=static_cast<unsigned>(f);   // 1 Present, 2 window procedure, 3 format, 4 bind
    if(!code)return;
    fail_note::add("editor.off","code=%08X",code);
    broken=true;
    InterlockedExchange(&shown,0);InterlockedExchange64(&alive_until,0);
    InterlockedExchange64(&mouse_filter::block_until,0);InterlockedExchange(&mouse_filter::wheel_block,0);InterlockedExchange(&mouse_filter::key_block,0);
    if(InterlockedExchange(&text_focus,0))InterlockedExchange(&ime_detach_pending,1);
    sync_key_block(false);
    map_down=false;
    const unsigned second=restore_seh();
    editor_log("scenario_editor_fault",code,second);
}
}
