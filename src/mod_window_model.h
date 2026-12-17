// compat1210 (user 2026-12-10 「우리 모드 설정을 게임 안으로」 「시작화면에 모드 버튼」 「호환성 체크는 게임 안에서」): what the in-game mod
// window shows and saves, without game calls (src/native_mod_window.inl draws it; tests/mod_window_fixture.cpp checks it).
// Rows come from src/mod_settings_catalog.h (generated from development/installer_map.json). A row counts the installer's way: its own
// value, its requires parent and its [groups] master all on. The window writes only the keys the player changed, into 기능설정.ini
// (UTF-16, WritePrivateProfileStringW keeps the BOM); the DLLs read them at the next start.
#pragma once
#include <windows.h>
#include <string>
#include <vector>
#include "mod_settings_catalog.h"
namespace mod_window_model {
namespace cat=mod_settings_catalog;
// One list line: a catalog row (row >= 0) or a read-only 호환 line (row -1: label, tag, the full text for the effect chip).
struct Line {int row;std::wstring label,tag,full;int pick=-1;};   // pick (compat1211-21 value list): -1 no, -2 「돌아가기」, >= 0 the value
inline bool valid_row(int i) {return i>=0 && i<cat::kRowCount;}
// Every requirement above row i is on (parent chain and group masters); the row itself may be off.
inline bool ready(const std::vector<int> &v,int i,int depth=0) {
    if(!valid_row(i) || depth>8)return false;
    const cat::Row &r=cat::kRows[i];
    for(int up:{static_cast<int>(r.parent),static_cast<int>(r.group)})
        if(valid_row(up) && (v[up]==0 || !ready(v,up,depth+1)))return false;
    return true;
}
// compat1212-02 (user 2026-12-12 「종속기능이 지금 위에께 꺼져도 켜진것처럼 보이는데」): a row shows what it does - on only with every
// requirement above it on. Its own value stays (saved, and back when the parent is turned on again); it is drawn off meanwhile.
// compat1212-05 (user 「호환코드는 감지 안하면 끄게해줘 … 설치기에서 호환코드 빼주고 메인화면 모드탭에서만보여야돼」): the [compat] rows
// (all 통합패치 choices) live in this window only; while the window finds no 통합패치 module loaded they are drawn off, read 「감지 안 됨」
// and cannot be switched (their saved value stays). compat_peer is set by the window (GetModuleHandleW); null = not detected.
inline bool (*compat_peer)()=nullptr;
inline bool compat_off(int i) {return valid_row(i) && (cat::kRows[i].flags&cat::RowCompat) && !(compat_peer && compat_peer());}
inline bool shown_on(const std::vector<int> &v,int i) {return valid_row(i) && v[i]!=0 && ready(v,i) && !compat_off(i);}
inline int shown_value(const std::vector<int> &v,int i) {return !valid_row(i) || compat_off(i)?0:ready(v,i)?v[i]:0;}
// The first missing requirement (for the 「필요」 tag): the parent first, then the group master.
inline int missing(const std::vector<int> &v,int i,int depth=0) {
    if(!valid_row(i) || depth>8)return -1;
    const cat::Row &r=cat::kRows[i];
    for(int up:{static_cast<int>(r.parent),static_cast<int>(r.group)}) {
        if(!valid_row(up))continue;
        if(v[up]==0)return up;
        const int above=missing(v,up,depth+1);
        if(above>=0)return above;
    }
    return -1;
}
// Indent depth inside its own tab (children under their parent; the group master is not drawn as a parent).
inline int depth(int i) {
    int d=0;
    for(int up=valid_row(i)?cat::kRows[i].parent:-1;valid_row(up) && d<4;up=cat::kRows[up].parent) {
        if(cat::kRows[up].tab!=cat::kRows[i].tab)break;
        ++d;
    }
    return d;
}
inline std::vector<int> tab_rows(int tab) {
    std::vector<int> out;
    for(int i=0;i<cat::kRowCount;++i)if(cat::kRows[i].tab==tab)out.push_back(i);
    return out;
}
inline std::wstring row_label(int i) {
    if(!valid_row(i))return std::wstring();
    const int d=depth(i);
    std::wstring s;
    for(int k=1;k<d;++k)s+=L"    ";
    if(d)s+=L"└ ";
    return s+cat::kRows[i].label;
}
// Text clipped to n characters with "…" (the cells and the chip are one line).
inline std::wstring clip(const std::wstring &s,size_t n) {return s.size()<=n?s:s.substr(0,n>1?n-1:0)+L"…";}
// compat1211-21: a number row changes with its value (2500 -> 2000), the other rows with on / off.
inline bool changed(const std::vector<int> &v,const std::vector<int> &saved,int i) {
    if(!valid_row(i) || static_cast<size_t>(i)>=v.size() || static_cast<size_t>(i)>=saved.size())return false;
    return (cat::kRows[i].flags&cat::RowChoice)?v[i]!=saved[i]:(v[i]!=0)!=(saved[i]!=0);
}
inline int changed_count(const std::vector<int> &v,const std::vector<int> &saved) {
    int n=0;
    for(int i=0;i<cat::kRowCount;++i)if(changed(v,saved,i))++n;
    return n;
}
// ---- compat1211-21 value picker (user 「설치기에서 조정하던 숫자도 여기서 조정할 수 있게 버튼이든지 목록창이든지」) ----
inline const cat::Choice *choice_of(int i) {
    for(int c=0;c<cat::kChoiceCount;++c)if(cat::kChoices[c].row==i)return &cat::kChoices[c];
    return nullptr;
}
struct Option {int value;std::wstring label;};
// The list a click on a number row opens: 끔 first when the row has it, then the installer's labels (value = base + index).
inline std::vector<Option> options(int i) {
    std::vector<Option> out;
    const cat::Choice *c=choice_of(i);
    if(!c)return out;
    if(c->off)out.push_back(Option{0,L"끔"});
    for(int k=0;k<c->count;++k)out.push_back(Option{c->base+k,c->labels[k]});
    return out;
}
// The value column: 끔 / 켬, a list row's short label, or 「값 N」 for a number without a list.
inline std::wstring value_text(int i,int value) {
    if(const cat::Choice *c=choice_of(i)) {
        if(value==0 && c->off)return L"끔";
        const int k=value-c->base;
        if(k>=0 && k<c->count)return c->shorts[k];
        return L"값 "+std::to_wstring(value);
    }
    return value==0?L"끔":value==1?L"켬":L"값 "+std::to_wstring(value);
}
inline bool layout_changed(const std::vector<int> &v,const std::vector<int> &saved) {
    for(int i=0;i<cat::kRowCount;++i)if((cat::kRows[i].flags&cat::RowLayout) && changed(v,saved,i))return true;
    return false;
}
// The window changes a row only when it is not RowFixed / RowLayout: screen-layout keys need the installer's 「적용」 (their records and
// the key must change together). compat1211-21: number rows with a list (ccz.band_setting 7/8/9 too) open it (options()).
// compat1211-20: live_now(i) (the game: settings_live::now) - a RowLive row whose change applies in this run. A RowLive screen-layout
// row is editable while it applies now (the switch moves its records too).
// refactor1214-18 (user 2026-12-15 「속도버튼은 모드탭에서 꺼져있는데 게임에선 보여」): live_later(i) - its records are installed but cannot
// move now: the row stays editable and waits for the next launch, like every other restart row. Without its records it stays with the
// installer, the only one that can put them in.
inline bool (*live_now)(int)=nullptr;
inline bool (*live_later)(int)=nullptr;
inline bool applies_now(int i) {return valid_row(i) && (cat::kRows[i].flags&cat::RowLive) && live_now && live_now(i);}
inline bool applies_later(int i) {return valid_row(i) && (cat::kRows[i].flags&cat::RowLive) && live_later && live_later(i);}
inline bool editable(int i) {
    if(!valid_row(i))return false;
    if(!(cat::kRows[i].flags&(cat::RowLayout|cat::RowFixed)))return true;
    return (cat::kRows[i].flags&cat::RowLive) && !(cat::kRows[i].flags&cat::RowChoice) && (applies_now(i) || applies_later(i));
}
// compat1212-07 (user 2026-12-12 「설치기에서만 바꾸는키는 모드탭에서 다르게 표시 … 선택 못하는? 상태로 다시시작하면 적용되는키도 좀 다르게
// 표시하고 바로 바꿀 수 있는키만 현행처럼」, 「진행」): every row stays listed (the title-screen compat check needs them all); its kind picks the look.
enum RowKind : int {KindNow=0,KindRestart=1,KindLocked=2};
inline int row_kind(int i) {
    if(!valid_row(i) || compat_off(i) || !editable(i))return KindLocked;   // shown, never changed here
    return applies_now(i)?KindNow:KindRestart;
}
// refactor1214-18: a locked row has grey text and no orange bar (compat1212-07), so its value alone says that it is on: this ink.
inline bool locked_on(const std::vector<int> &v,int i) {return row_kind(i)==KindLocked && shown_on(v,i);}
// A click: 0/1 rows flip; RowChoice rows (0 = off, N = the installer's value) go off and back to the saved number (1 if it was off).
// The value of a list row switched on for the first time: the entry marked 「(기본)」, else the first value (InstallerGui.cs SwitchDefault;
// 2026-12-17 user 「난입 확률 기본값 100%로 배포해」: duel_relay = 11).
inline int on_value(int i) {
    for(const Option &o:options(i))if(o.value>0 && o.label.find(L"(기본)")!=std::wstring::npos)return o.value;
    return 1;
}
inline bool toggle(std::vector<int> &v,const std::vector<int> &saved,int i) {
    if(!editable(i))return false;
    if(v[i])v[i]=0;
    else v[i]=(cat::kRows[i].flags&cat::RowChoice) && saved[i]>0?saved[i]:on_value(i);
    return true;
}
inline int find(const wchar_t *section,const wchar_t *key) {
    for(int i=0;i<cat::kRowCount;++i)if(!wcscmp(cat::kRows[i].section,section) && !wcscmp(cat::kRows[i].key,key))return i;
    return -1;
}
inline bool on(const std::vector<int> &v,const wchar_t *section,const wchar_t *key) {const int i=find(section,key);return i>=0 && v[i]!=0;}
// The loader (module_loader.cpp) loads nothing with the combat, convenience and performance groups and the editor off: no 「모드」 row then.
inline bool title_row_next_start(const std::vector<int> &v) {
    return on(v,L"groups",L"combat") || on(v,L"groups",L"convenience") || on(v,L"groups",L"performance") || on(v,L"scenario_editor",L"enabled");
}
// [diagnostics] ai_trace + ai_trace_original with the diagnostics group: Convenience publishes no hook (trace_only), no 「모드」 row.
inline bool trace_only(const std::vector<int> &v) {
    return on(v,L"groups",L"diagnostics") && on(v,L"diagnostics",L"ai_trace") && on(v,L"diagnostics",L"ai_trace_original");
}
// Values from 기능설정.ini (a missing key reads 0, the DLLs' safe default). compat1210h: a missing [compat] choice reads its installer
// default (every row 1 = ours), as Layout reads it - an ini the installer's Apply has not normalized yet (hand-edited, older copy).
inline std::vector<int> load(const wchar_t *path) {
    std::vector<int> v(cat::kRowCount,0);
    for(int i=0;i<cat::kRowCount;++i)
        v[i]=static_cast<int>(GetPrivateProfileIntW(cat::kRows[i].section,cat::kRows[i].key,(cat::kRows[i].flags&2)?cat::kRows[i].def:0,path));
    return v;
}
// Writes the changed keys only; returns how many were written (-1 on a failed write).
inline int save(const wchar_t *path,const std::vector<int> &v,std::vector<int> &saved) {
    int n=0;
    for(int i=0;i<cat::kRowCount;++i) {
        if(!changed(v,saved,i))continue;
        if(!WritePrivateProfileStringW(cat::kRows[i].section,cat::kRows[i].key,std::to_wstring(v[i]).c_str(),path))return -1;
        saved[i]=v[i];++n;
    }
    return n;
}
// ---- 호환 tab: this run's lines of ai행동교정모드호환성.log (src/compat_report.h) ----
// Header "<time> [게임] === 게임 실행 (EXE 0x…) ===" once per process with its first line; a header older than this process belongs
// to an earlier run (this run then wrote nothing). started = this process's start, same "YYYY-MM-DD HH:MM:SS" local format.
inline std::vector<std::wstring> session_lines(const std::wstring &text,const std::wstring &started) {
    std::vector<std::wstring> lines;size_t at=0;
    while(at<text.size()) {
        size_t end=text.find(L'\n',at);if(end==std::wstring::npos)end=text.size();
        std::wstring l=text.substr(at,end-at);
        while(!l.empty() && (l.back()==L'\r' || l.back()==L' '))l.pop_back();
        if(!l.empty())lines.push_back(l);
        at=end+1;
    }
    size_t head=lines.size();
    for(size_t i=lines.size();i-->0;)if(lines[i].find(L"=== 게임 실행")!=std::wstring::npos){head=i;break;}
    std::vector<std::wstring> out;
    if(head==lines.size() || lines[head].size()<19 || lines[head].compare(0,19,started)<0)return out;
    for(size_t i=head+1;i<lines.size();++i)out.push_back(lines[i]);
    return out;
}
// "<time> [게임] <DLL> <verb> <what…> 0x<rva> <how> <other>" -> tag = verb, label = the rest without the time, DLL and address.
inline Line short_line(const std::wstring &l) {
    Line out{-1,std::wstring(),std::wstring(),l};
    size_t at=l.find(L"[게임] ");
    std::wstring rest=at==std::wstring::npos?l:l.substr(at+5);
    std::vector<std::wstring> words;size_t p=0;
    while(p<rest.size()){size_t q=rest.find(L' ',p);if(q==std::wstring::npos)q=rest.size();if(q>p)words.push_back(rest.substr(p,q-p));p=q+1;}
    size_t w=0;
    if(w<words.size() && words[w].size()>4 && !_wcsicmp(words[w].c_str()+words[w].size()-4,L".dll"))++w;   // the writing DLL
    if(w<words.size())out.tag=words[w++];
    for(;w<words.size();++w) {
        if(words[w].size()==10 && words[w][0]==L'0' && words[w][1]==L'x')continue;   // 0x%08X
        if(!out.label.empty())out.label+=L' ';
        out.label+=words[w];
    }
    out.full=rest;
    return out;
}
// Running gallery mods (module names from docs/references/gallery_compat_20261210.md section 3).
struct Mod {const wchar_t *name;const wchar_t *modules[8];};
inline const Mod *gallery_mods(int &count) {
    static const Mod mods[]={
        {L"sam14 모드 모음",{L"SAN14_Loader.dll",L"SAN14_Batteki.dll",L"SAN14_Yuga.dll",L"SAN14_FogEngine121.dll",L"SAN14_Chat.dll",L"SAN14_Portrait.dll",L"SAN14_Ijok.dll",nullptr}},
        {L"통합패치",{L"SAN14_ModCore.dll",nullptr}},
        {L"통합편의",{L"SAN14_IntegratedConvenience.dll",nullptr}},
        {L"기색",{L"SAN14_Condition.dll",nullptr}},
        {L"계절 맵",{L"SAN14_SeasonRules.dll",nullptr}},
    };
    count=static_cast<int>(sizeof(mods)/sizeof(mods[0]));
    return mods;
}
}
