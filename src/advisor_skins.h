#pragma once
// The report window's painted backgrounds (skins; user 2026-12-18 「부동산개발 옆에다가 스킨설정으로 몇가지 스타일 더 넣어봤으면」, docs/ADVISOR_BRIEFING.md
// 「스킨」). Pictures: assets/advisor/skins.bin (tools/advisor_skins_build.py). Owned by shared-overlay: native_advisor_overlay.inl draws them,
// (advisor_skin_loader.h reads them), native_advisor_briefing.inl (SAN14F_advisor.dll) keeps the choice ([advisor_briefing] skin). 0 = 기본, the look without a picture.
#include "advisor_briefing.h"
namespace advisor_skins {
namespace look=advisor_briefing_core::look;
// light = ink text on a bright picture, else cream text on a dark one. The veils (0..255) lie between the picture and the text: the whole
// window, the rows/body area and the detail panel. The number in the list is the saved value: add at the end, never reorder.
struct Skin {const wchar_t *name;bool light;unsigned char panel,body,detail;};
inline constexpr Skin kSkins[]={
    {L"기본",false,0,0,0},
    {L"밝은 비단",true,0,40,70},{L"작전 지도",true,0,60,130},{L"죽간",true,95,90,130},{L"산해관",true,0,30,150},{L"검각",true,40,120,165},
    {L"어두운 비단",false,0,40,70},{L"칠기",false,0,30,50},{L"화상석",false,20,60,150},{L"밤의 장강",false,0,40,70},{L"적벽",false,10,70,90},{L"황궁",false,10,50,140}};
inline constexpr unsigned kCount=static_cast<unsigned>(sizeof(kSkins)/sizeof(kSkins[0]));
inline constexpr int kThumbW=242,kThumbH=158;
inline unsigned checked(unsigned skin){return skin<kCount?skin:0;}
// A colour's top byte is its transparency (0 = opaque, as every colour of look:: is).
inline constexpr unsigned veil(unsigned rgb,unsigned alpha){return (rgb&0xffffffu)|((255u-alpha)<<24);}
// The window's colours. The defaults are look:: itself, so 기본 is drawn with exactly the colours it had.
struct Palette {
    unsigned panel_fill=look::kPanelFill,frame_line=look::kFrameLine,seal=look::kSeal,seal_ink=look::kSealInk,inset=look::kInset,row_tint=look::kRowTint,header_fill=look::kHeaderFill,
        gold_border=look::kGoldBorder,gold_dim=look::kGoldDim,gold=look::kGold,title=look::kTitle,text=look::kText,dim=look::kDim,dimmer=look::kDimmer,
        button_fill=look::kButtonFill,button_hover=look::kButtonHover,button_down=look::kButtonDown,button_hover_text=look::kButtonHoverText,positive=look::kPositive,negative=look::kNegative,
        tab_fill=look::kTabFill,tab_edge=look::kTabEdge,tab_text=look::kTabText,tab_picked=look::kTabPicked,tab_picked_edge=look::kTabPickedEdge,tab_picked_text=look::kTabPickedText,
        picked=look::kPicked,picked_tint=look::kPickedTint,info_fill=look::kInfoFill,header_text=look::kHeaderText,rule=look::kRule;
    unsigned foot=0xff000000u;   // the strip under the notes at the window's foot: none, or a little paper on a bright picture
    // Where two parts shared a colour that a bright skin has to tell apart: a table header's words, the card's shade, the face square's base.
    unsigned table_head=look::kGold,card_top=look::kHeaderFill,card_bottom=look::kButtonFill,face_base=look::kInset;
    unsigned names[6]={look::kNames[0],look::kNames[1],look::kNames[2],look::kNames[3],look::kNames[4],look::kNames[5]};
};
inline Palette palette(unsigned skin) {
    using look::rgb;
    Palette p;skin=checked(skin);if(!skin)return p;
    const Skin &s=kSkins[skin];
    if(s.light) {
        const unsigned paper=rgb(247,238,216);
        p.panel_fill=veil(paper,s.panel);p.inset=veil(paper,s.body);p.info_fill=veil(paper,s.detail);
        p.frame_line=rgb(122,84,38);p.gold_border=rgb(130,94,48);p.gold_dim=veil(rgb(130,94,48),150);p.gold=rgb(128,66,16);
        p.title=rgb(62,32,14);p.text=rgb(36,24,14);p.dim=rgb(56,36,20);p.dimmer=rgb(64,44,26);p.foot=veil(paper,110);
        p.row_tint=veil(rgb(122,84,38),26);p.header_fill=veil(rgb(84,54,28),232);p.header_text=p.table_head=rgb(252,238,206);p.rule=veil(rgb(122,84,38),80);
        p.button_fill=rgb(240,226,192);p.button_hover=rgb(252,243,218);p.button_down=rgb(216,196,154);p.button_hover_text=rgb(140,44,20);
        p.positive=rgb(14,92,36);p.negative=rgb(166,30,20);
        p.tab_fill=veil(rgb(240,226,192),170);p.tab_edge=veil(rgb(130,94,48),190);p.tab_text=rgb(66,44,24);
        p.tab_picked=rgb(112,36,24);p.tab_picked_edge=rgb(84,26,18);p.tab_picked_text=rgb(255,240,208);
        p.picked=rgb(150,66,22);p.picked_tint=veil(rgb(214,150,70),110);
        p.card_top=veil(rgb(252,244,222),190);p.card_bottom=veil(rgb(234,216,176),190);p.face_base=rgb(236,220,186);
        const unsigned names[6]={rgb(8,88,108),rgb(160,28,36),rgb(30,56,150),rgb(20,98,40),rgb(102,40,140),rgb(140,74,6)};
        for(int i=0;i<6;++i)p.names[i]=names[i];
    } else {
        const unsigned dark=rgb(16,12,9);
        p.panel_fill=veil(dark,s.panel);p.inset=veil(dark,s.body);p.info_fill=veil(dark,s.detail);
        p.gold_dim=veil(look::kGoldBorder,150);p.row_tint=veil(rgb(255,226,170),14);p.header_fill=veil(rgb(66,52,34),215);p.rule=veil(look::kGoldBorder,70);
        p.dim=rgb(204,192,170);p.dimmer=rgb(170,158,136);
        p.tab_fill=veil(rgb(28,21,14),170);p.tab_text=rgb(206,184,144);
        p.picked_tint=veil(rgb(150,106,54),110);p.card_top=veil(rgb(60,49,33),180);p.card_bottom=veil(rgb(38,30,20),180);p.face_base=rgb(34,28,20);
    }
    return p;
}
}
