#pragma once
// What the advisor overlay shows (native_advisor_overlay.inl draws it, native_advisor_briefing.inl fills it). One definition for both
// DLLs since refactor s63c (2026-12-16): the overlay stays in SAN14_Convenience.dll, the report runs in SAN14F_advisor.dll and hands its
// model over as plain C (advisor_overlay_bridge.h). Owned by shared-overlay.
#include <string>
#include <tuple>
#include <vector>
#include "advisor_briefing.h"
#include "advisor_skins.h"
namespace briefing_overlay {
using advisor_briefing_core::ReportChip;
using advisor_briefing_core::ReportRow;
struct Model {std::wstring adviser=L"군사",title=L"열흘 보고",body,note;unsigned unread=0,page=0,pages=0,generation=0,tickets=0,offers=0,offer_kind=0;bool collecting=false,open=false,city_list=false,offer=false,advice=false,settings=false;std::vector<std::wstring> names,cities;
    // local222 report view: tabs (one per kind, 전체 last; page = the open tab), one row per message, the selected row, the info bar
    // ("label\tvalue") and the detail panel (title, whole text, the same name's other messages "day\ttopic\tsummary").
    // local228: kinds = the 구분 column is shown (report_kinds); detail_caption = "topic, day" after the detail title.
    bool report=false,kinds=false;unsigned selected=0;std::vector<std::wstring> tabs,facts,records;std::vector<ReportRow> rows;std::wstring detail_title,detail_caption,detail_body;
    int every_tab=-1;   // local232: the 전체 tab's index (-2 none); -1 = the last of several tabs, as before the 로그 tab came after it
    unsigned skin=0;bool skins=false;   // 2026-12-18: the chosen background (advisor_skins.h) and its page, whose names are in cities (skins implies city_list)
    bool estate=true;   // report1220-4: [부동산 개발] is offered (its switch is on); off = no button, its left neighbours close the gap
    bool log_view=false;};   // local235: the 로그 tab is open: no detail panel, the rows run to its bottom edge (rows_rect tall)
// Every field, so that a field added to one of the structs does not compile until it is named here and in advisor_overlay_bridge.h.
inline auto fields(const ReportChip &c) {const auto &[text,tone]=c;return std::tie(text,tone);}
inline auto fields(const ReportRow &r) {
    const auto &[name,summary,day,detail,topic,chips,person,unread,named,place,header]=r;
    return std::tie(name,summary,day,detail,topic,chips,person,unread,named,place,header);
}
inline auto fields(const Model &m) {
    const auto &[adviser,title,body,note,unread,page,pages,generation,tickets,offers,offer_kind,collecting,open,city_list,offer,advice,settings,names,cities,
        report,kinds,selected,tabs,facts,records,rows,detail_title,detail_caption,detail_body,every_tab,skin,skins,estate,log_view]=m;
    return std::tie(adviser,title,body,note,unread,page,pages,generation,tickets,offers,offer_kind,collecting,open,city_list,offer,advice,settings,names,cities,
        report,kinds,selected,tabs,facts,records,rows,detail_title,detail_caption,detail_body,every_tab,skin,skins,estate,log_view);
}
}
