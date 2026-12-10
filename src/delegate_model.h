// The delegation window's model (local472, user 2026-12-09 「안쓰는 코드 확실하게 분리해서 지우고 제대로 겹치는 코드 없이 그려」): what the
// original-layout windows show (src/native_auto_commands.inl delegate_native / pick_native), the click codes and the pick list filter.
// No drawing and no game access in here (the GDI regions of local466..471 are in legacy/delegate_region_removed_20261209).
#pragma once
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <algorithm>
#include <string>
#include <vector>
#include "auto_commands_policy.h"
#include "scenario_editor_search.h"
namespace delegate_panel {
using namespace auto_commands_policy;
struct Row {unsigned id=0;std::vector<std::wstring> cells;std::vector<std::wstring> traits;};
struct Model {
    bool menu=false,settings=false;int menu_x=40,menu_y=900;int tab=0;
    bool native=false;        // the settings window (delegate_native) is up
    bool native_pick=false;   // the open list is the pick window (pick_native)
    SearchWidgets w{};std::vector<unsigned short> officers;std::vector<unsigned char> bases,governors;RewardRule rule;
    bool search_on=false,reward_on=false,search_ok=false,reward_ok=false;
    int list=0,scroll=0;std::vector<Row> rows;std::wstring query;bool typing=false;   // list: 1 officers, 2 제외 거점, 3 태수 거점
    bool pad_busy=false;          // the original number pad is up (its clicks are its own)
    int pad_x=1470,pad_y=366;     // local470 (user 「숫자입력기는 숫자 누른칸에서 보여야지」): the pad's top-left (design px), under the pressed field
    std::wstring scope[4],basis[3],region[2];
    std::wstring officer_label,base_label,governor_label;   // summaries of the chosen ids
};
enum Code:int {CNone=0,CTab0,CTab1,CSave,CClose,CScope0,CBasis0=CScope0+4,CRegion0=CBasis0+3,
    COfficers=CRegion0+2,CBases,CCommon,CStar0,CGovernor=CStar0+5,CGovBases,CListDone,CQuery,CQueryClear,CRow0};
// 「하후돈 외 2명」 from the chosen ids and a name lookup
template<class T,class Name>static std::wstring summary(const std::vector<T> &ids,Name name,const wchar_t *unit) {
    if(ids.empty())return L"없음";
    const std::wstring first=name(static_cast<unsigned>(ids[0]));
    return ids.size()==1?first:first+L" 외 "+std::to_wstring(ids.size()-1)+unit;
}
static std::wstring row_name(const Model &m,unsigned id) {
    for(const Row &r:m.rows)if(r.id==id && !r.cells.empty())return r.cells[0];
    return L"#"+std::to_wstring(id);
}
// rows of the open list after the 검색 filter (이름, 개성, 소속)
static std::vector<const Row *> filtered(const Model &m) {
    std::vector<const Row *> out;
    const ksearch::Query q=ksearch::prepare(m.query);
    for(const Row &r:m.rows) {
        bool ok=q.empty || (!r.cells.empty() && ksearch::score(q,r.cells[0],r.id)>=0);
        for(size_t i=0;!ok && i<r.traits.size();++i) {   // 개성: exact or prefix, typed Hangul or English keys read as Hangul
            const int a=ksearch::score_text(q.text,r.traits[i]),b=q.keys.empty()?-1:ksearch::score_text(q.keys,r.traits[i]);
            ok=(a>=0 && a<30000) || (b>=0 && b<30000);
        }
        const size_t col=m.list==1?1:2;   // 소속 (officers), 태수 (cities; local480)
        if(!ok && !q.empty && r.cells.size()>col) {
            const int a=ksearch::score_text(q.text,r.cells[col]),b=q.keys.empty()?-1:ksearch::score_text(q.keys,r.cells[col]);
            ok=(a>=0 && a<30000) || (b>=0 && b<30000);
        }
        if(ok)out.push_back(&r);
    }
    return out;
}
static bool chosen(const Model &m,unsigned id) {
    if(m.list==1)return std::find(m.officers.begin(),m.officers.end(),static_cast<unsigned short>(id))!=m.officers.end();
    const auto &v=m.list==2?m.bases:m.governors;return std::find(v.begin(),v.end(),static_cast<unsigned char>(id))!=v.end();
}
static std::wstring limit_text(int v){return L"충성 "+std::to_wstring(clamp_threshold(v))+L" 이하";}
}  // namespace delegate_panel
