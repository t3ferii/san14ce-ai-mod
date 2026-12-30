#pragma once
// Written by tools/form_window_layout.py (--apply): the places of the 「진형 규칙」 window. Not edited by hand; build_native_panels.py puts the same list into the screen data.
#include <stdint.h>
namespace form_window_layout {
constexpr char kName[]="11_01_07_00_sekisho0_en",kAskName[]="11_01_03_00_info_city0_en";
constexpr int kX=40,kY=24,kW=1840,kH=1032,kAskX=480,kAskY=400,kAskW=960,kAskH=250;
constexpr int kHexX=491,kHexY=196,kHexW=536,kHexH=583,kHexR=47,kTableX=123,kTableY=136,kTableW=1594,kTableH=690,kLeftW=110,kCellW=106,kCellH=46;
constexpr uint8_t PMain=1,PTable=2;
struct Text {const char *name;int node;uint8_t page;};
struct Button {const char *name;int node;uint8_t page,style,kind,cells;int cell[12];};
enum Texts:int {TTitle,TNote,TGroup0,TGroup1,TGroup2,TFront,TUp,TStats,TStatsFirst,TMatch,TPair,TExample,TTableNote,TTablePair,TFoot,TextCount};
enum Buttons:int {BForm0,BForm1,BForm2,BForm3,BForm4,BForm5,BForm6,BForm7,BForm8,BForm9,BForm10,BForm11,BForm12,BForm13,BFrontTable,BFrontPlain,BTool0,BTool1,BTool2,BTool3,BBoth,BShare0,BShare1,BStatsPlain,BStat0,BStat1,BStat2,BStat3,BStat4,BTableOpen,BSide0,BSide1,BFoe0,BFoe1,BFoe2,BFoe3,BFoe4,BFoe5,BFoe6,BFoe7,BFoe8,BFoe9,BFoe10,BFoe11,BFoe12,BFoe13,BPair0,BPair1,BPair2,BPairPlain,BTableClose,BTable0,BTable1,BTable2,BTablePlain,BUndo,BAllPlain,BSave,BClose,ButtonCount};
constexpr int kNodes=113;
constexpr Text kTexts[]={{"title",39,3},{"note",40,3},{"group0",41,1},{"group1",42,1},{"group2",43,1},{"front",44,1},{"up",45,1},{"stats",46,1},{"stats_first",47,1},{"match",48,1},{"pair",49,1},{"example",50,1},{"table_note",51,2},{"table_pair",52,2},{"foot",53,3}};
constexpr Button kButtons[]={
    {"form0",54,1,0x13,1,2,{18,13,77,26,24,3,95,14,203,24,22,5}},
    {"form1",55,1,0x13,1,2,{18,13,77,26,24,3,95,14,203,24,22,5}},
    {"form2",56,1,0x13,1,2,{18,13,77,26,24,3,95,14,203,24,22,5}},
    {"form3",57,1,0x13,1,2,{18,13,77,26,24,3,95,14,203,24,22,5}},
    {"form4",58,1,0x13,1,2,{18,13,77,26,24,3,95,14,203,24,22,5}},
    {"form5",59,1,0x13,1,2,{18,13,77,26,24,3,95,14,203,24,22,5}},
    {"form6",60,1,0x13,1,2,{18,13,77,26,24,3,95,14,203,24,22,5}},
    {"form7",61,1,0x13,1,2,{18,13,77,26,24,3,95,14,203,24,22,5}},
    {"form8",62,1,0x13,1,2,{18,13,77,26,24,3,95,14,203,24,22,5}},
    {"form9",63,1,0x13,1,2,{18,13,77,26,24,3,95,14,203,24,22,5}},
    {"form10",64,1,0x13,1,2,{18,13,77,26,24,3,95,14,203,24,22,5}},
    {"form11",65,1,0x13,1,2,{18,13,77,26,24,3,95,14,203,24,22,5}},
    {"form12",66,1,0x13,1,2,{18,13,77,26,24,3,95,14,203,24,22,5}},
    {"form13",67,1,0x13,1,2,{18,13,77,26,24,3,95,14,203,24,22,5}},
    {"front_table",68,1,0x3,0,0,{0}},
    {"front_plain",69,1,0x3,0,0,{0}},
    {"tool0",70,1,0x12,1,0,{0}},
    {"tool1",71,1,0x13,1,0,{0}},
    {"tool2",72,1,0x13,1,0,{0}},
    {"tool3",73,1,0x14,1,0,{0}},
    {"both",74,1,0x3,0,0,{0}},
    {"share0",75,1,0x13,1,2,{18,11,176,26,24,3,194,12,175,24,22,5}},
    {"share1",76,1,0x13,1,2,{18,11,176,26,24,3,194,12,175,24,22,5}},
    {"stats_plain",77,1,0x3,0,0,{0}},
    {"stat0",78,1,0x13,1,2,{18,11,74,26,24,3,92,12,44,24,22,5}},
    {"stat1",79,1,0x13,1,2,{18,11,74,26,24,3,92,12,44,24,22,5}},
    {"stat2",80,1,0x13,1,2,{18,11,74,26,24,3,92,12,44,24,22,5}},
    {"stat3",81,1,0x13,1,2,{18,11,74,26,24,3,92,12,44,24,22,5}},
    {"stat4",82,1,0x13,1,2,{18,11,74,26,24,3,92,12,44,24,22,5}},
    {"table_open",83,1,0x3,0,0,{0}},
    {"side0",84,1,0x12,1,0,{0}},
    {"side1",85,1,0x14,1,0,{0}},
    {"foe0",86,1,0x13,1,2,{18,11,74,26,24,3,92,12,198,24,22,5}},
    {"foe1",87,1,0x13,1,2,{18,11,74,26,24,3,92,12,198,24,22,5}},
    {"foe2",88,1,0x13,1,2,{18,11,74,26,24,3,92,12,198,24,22,5}},
    {"foe3",89,1,0x13,1,2,{18,11,74,26,24,3,92,12,198,24,22,5}},
    {"foe4",90,1,0x13,1,2,{18,11,74,26,24,3,92,12,198,24,22,5}},
    {"foe5",91,1,0x13,1,2,{18,11,74,26,24,3,92,12,198,24,22,5}},
    {"foe6",92,1,0x13,1,2,{18,11,74,26,24,3,92,12,198,24,22,5}},
    {"foe7",93,1,0x13,1,2,{18,11,74,26,24,3,92,12,198,24,22,5}},
    {"foe8",94,1,0x13,1,2,{18,11,74,26,24,3,92,12,198,24,22,5}},
    {"foe9",95,1,0x13,1,2,{18,11,74,26,24,3,92,12,198,24,22,5}},
    {"foe10",96,1,0x13,1,2,{18,11,74,26,24,3,92,12,198,24,22,5}},
    {"foe11",97,1,0x13,1,2,{18,11,74,26,24,3,92,12,198,24,22,5}},
    {"foe12",98,1,0x13,1,2,{18,11,74,26,24,3,92,12,198,24,22,5}},
    {"foe13",99,1,0x13,1,2,{18,11,74,26,24,3,92,12,198,24,22,5}},
    {"pair0",100,1,0x13,1,2,{18,11,293,26,24,3,311,12,293,24,22,5}},
    {"pair1",101,1,0x13,1,2,{18,11,293,26,24,3,311,12,293,24,22,5}},
    {"pair2",102,1,0x13,1,2,{18,11,293,26,24,3,311,12,293,24,22,5}},
    {"pair_plain",103,1,0x3,0,0,{0}},
    {"table_close",104,2,0x3,0,0,{0}},
    {"table0",105,2,0x13,1,2,{18,11,197,26,24,3,215,12,197,24,22,5}},
    {"table1",106,2,0x13,1,2,{18,11,197,26,24,3,215,12,197,24,22,5}},
    {"table2",107,2,0x13,1,2,{18,11,197,26,24,3,215,12,197,24,22,5}},
    {"table_plain",108,2,0x3,0,0,{0}},
    {"undo",109,3,0x3,0,0,{0}},
    {"all_plain",110,3,0x3,0,0,{0}},
    {"save",111,3,0x3,0,0,{0}},
    {"close",112,3,0x3,0,0,{0}},
};
enum AskTexts:int {TAskText,AskTextCount};
enum AskButtons:int {BAskSave,BAskDrop,BAskStay,AskButtonCount};
constexpr int kAskNodes=43;
constexpr Text kAskTexts[]={{"ask_text",39,1}};
constexpr Button kAskButtons[]={
    {"ask_save",40,1,0x3,0,0,{0}},
    {"ask_drop",41,1,0x3,0,0,{0}},
    {"ask_stay",42,1,0x3,0,0,{0}},
};
}
