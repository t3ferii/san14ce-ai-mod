// compat1210 mod window model (src/mod_window_model.h): rows per tab, the installer's AND rule, saving only changed keys into a UTF-16
// 기능설정.ini, this run's lines of ai행동교정모드호환성.log. Mock checks only (not an in-game check).
#include <windows.h>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include "../src/mod_window_model.h"
namespace cat=mod_settings_catalog;
namespace model=mod_window_model;
static int checks,failed;
static void check(bool ok,const char *what) {++checks;if(!ok){++failed;std::printf("FAIL %s\n",what);}}
int main(int argc,char **argv) {
    // catalog shape
    check(cat::kRowCount>=80,"catalog rows (installer live items)");
    for(int t=0;t<cat::TabCount;++t)check(!model::tab_rows(t).empty(),"every window tab has rows");
    bool links=true,groups_first=true;
    for(int i=0;i<cat::kRowCount;++i) {
        const cat::Row &r=cat::kRows[i];
        if(r.parent>=cat::kRowCount || r.group>=cat::kRowCount || r.parent==i || r.group==i)links=false;
        if(r.tab>=cat::TabCount)links=false;
    }
    for(int t=0;t<cat::TabCount;++t) {
        const std::vector<int> rows=model::tab_rows(t);bool seen_other=false;
        for(int i:rows){if(!wcscmp(cat::kRows[i].section,L"groups")){if(seen_other)groups_first=false;}else seen_other=true;}
    }
    check(links,"parent/group indices valid");
    check(groups_first,"[groups] master first in its tab");
    // compat1212-22 retired every [compat] row but merit_gacha (parent personnel.merit, group convenience); the checks below use it.
    const int compat=model::find(L"compat",L"merit_gacha"),parent=model::find(L"personnel",L"merit"),speed=model::find(L"game_flow",L"speed_buttons"),conv=model::find(L"groups",L"convenience");
    check(compat>=0 && cat::kRows[compat].tab==cat::kCompatTab && (cat::kRows[compat].flags&cat::RowCompat),"[compat] rows in the 호환 tab");
    check(parent>=0 && speed>=0 && (cat::kRows[speed].flags&cat::RowLayout) && cat::kRows[compat].parent==parent && cat::kRows[compat].group==conv,"merit_gacha: personnel.merit parent, convenience group");
    // AND rule and the 「필요」 row
    std::vector<int> v(cat::kRowCount,1);
    model::compat_peer=nullptr;
    check(model::compat_off(compat) && !model::shown_on(v,compat) && model::shown_value(v,compat)==0,"compat1212-05: 통합패치 not detected: compat row drawn off");
    check(!model::compat_off(parent),"compat1212-05: a non-compat row is not touched by the detection");
    model::compat_peer=[]()->bool {return true;};
    check(model::ready(v,compat) && model::missing(v,compat)<0,"all on: ready");
    v[parent]=0;
    check(!model::ready(v,compat) && model::missing(v,compat)==parent,"parent off: not ready, parent named");
    check(!model::shown_on(v,compat) && model::shown_value(v,compat)==0 && v[compat]==1,"parent off: child drawn off, its own value kept");
    v[parent]=1;v[conv]=0;
    check(!model::ready(v,compat) && model::missing(v,compat)==conv,"group master off: not ready, master named");
    check(!model::shown_on(v,compat) && model::shown_value(v,compat)==0,"group master off: child drawn off");
    v[conv]=1;
    check(model::shown_on(v,compat) && model::shown_value(v,compat)==1,"requirements back on: child drawn on again");
    // child indent: a same-tab child gets the corner mark, a cross-tab parent does not
    int child=-1;
    for(int i=0;i<cat::kRowCount;++i)if(cat::kRows[i].parent>=0 && cat::kRows[cat::kRows[i].parent].tab==cat::kRows[i].tab){child=i;break;}
    check(child>=0 && model::row_label(child).find(L"└ ")!=std::wstring::npos,"same-tab child drawn under its parent");
    check(model::row_label(compat).find(L"└")==std::wstring::npos,"cross-tab parent: no corner mark");
    check(model::clip(L"가나다라마바",4)==L"가나다…" && model::clip(L"가나",4)==L"가나","clip");
    // title row next start (module_loader.cpp) and trace_only (native_split_install.inl)
    std::vector<int> off(cat::kRowCount,0);
    check(!model::title_row_next_start(off),"everything off: no title row next start");
    off[model::find(L"groups",L"combat")]=1;
    check(model::title_row_next_start(off),"combat group alone keeps the row");
    off[model::find(L"groups",L"diagnostics")]=1;off[model::find(L"diagnostics",L"ai_trace")]=1;off[model::find(L"diagnostics",L"ai_trace_original")]=1;
    check(model::trace_only(off),"trace_only detected");
    // save: changed keys only, UTF-16 BOM kept, other keys untouched
    wchar_t dir[MAX_PATH];GetTempPathW(MAX_PATH,dir);
    std::wstring path=std::wstring(dir)+L"mod_window_fixture.ini";
    if(argc>1){int n=MultiByteToWideChar(CP_UTF8,0,argv[1],-1,dir,MAX_PATH);if(n>0)path=dir;}
    {
        HANDLE f=CreateFileW(path.c_str(),GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,0,nullptr);
        const wchar_t body[]=L"\xFEFF[groups]\r\nconvenience=1\r\n[game_flow]\r\nspeed_buttons=1\r\nauto_search=7\r\n[unknown]\r\nkeep=5\r\n";
        DWORD wrote=0;WriteFile(f,body,static_cast<DWORD>(sizeof(body)-sizeof(wchar_t)),&wrote,nullptr);CloseHandle(f);
    }
    std::vector<int> value=model::load(path.c_str()),saved=value;
    const int search=model::find(L"game_flow",L"auto_search");
    check(value[conv]==1 && value[speed]==1 && value[search]==7,"load reads the ini values");
    check(model::changed_count(value,saved)==0 && !model::layout_changed(value,saved),"nothing changed after load");
    value[speed]=0;
    check(model::changed_count(value,saved)==1 && model::layout_changed(value,saved),"one layout key changed");
    check(model::save(path.c_str(),value,saved)==1 && saved[speed]==0,"save writes the one changed key");
    check(model::save(path.c_str(),value,saved)==0,"second save writes nothing");
    check(GetPrivateProfileIntW(L"game_flow",L"speed_buttons",-1,path.c_str())==0,"saved value read back");
    check(GetPrivateProfileIntW(L"game_flow",L"auto_search",-1,path.c_str())==7,"unchanged key keeps its non-binary value");
    check(GetPrivateProfileIntW(L"unknown",L"keep",-1,path.c_str())==5,"unknown section kept");
    // clicks: screen-layout keys and value lists without off are shown only; number keys go off and back to the saved value
    const int band=model::find(L"ccz",L"band_setting"),merit=model::find(L"personnel",L"merit");
    int plain=-1;for(int i=0;i<cat::kRowCount && plain<0;++i)if(!cat::kRows[i].flags)plain=i;
    check(!model::editable(speed) && !model::editable(conv) && !model::toggle(value,saved,speed) && value[speed]==0,"layout keys: installer only");
    // compat1211-21: number rows with an installer list open it in the window (value = base + index, 끔 first when the row has off)
    check(band>=0 && (cat::kRows[band].flags&cat::RowChoice) && model::editable(band) && model::options(band).size()==3 &&
          model::options(band)[0].value==7 && model::value_text(band,8)==L"보통","band_setting: list 7/8/9 in the window");
    {
        const std::vector<model::Option> m=model::options(merit);
        check(m.size()==5 && m[0].value==0 && m[0].label==L"끔" && m[2].value==2 && model::value_text(merit,2)==L"2500" &&
              model::value_text(merit,0)==L"끔","merit: 끔 + 3000/2500/2000/1500");
        const int duel=model::find(L"extensions",L"duel_relay"),pop=model::find(L"domestic",L"population");
        check(duel>=0 && model::options(duel).size()==12 && model::value_text(duel,7)==L"60%" && pop>=0 && model::options(pop).size()==4,
              "duel_relay 끔 + 11 (7 = 60 %), population 끔 + 3");
        std::vector<int> fresh(cat::kRowCount,0),none(cat::kRowCount,0);   // 2026-12-17: first switch-on takes the entry marked 「(기본)」
        check(model::toggle(fresh,none,duel) && fresh[duel]==11 && model::value_text(duel,11)==L"100%" && model::toggle(fresh,none,pop) && fresh[pop]==1,
              "duel_relay first on = 11 (100 %), population first on = 1");
        none[duel]=1;fresh[duel]=0;
        check(model::toggle(fresh,none,duel) && fresh[duel]==1,"duel_relay: a saved 50 % comes back as 50 %");
        std::vector<int> a(cat::kRowCount,0),b(cat::kRowCount,0);a[merit]=2;b[merit]=3;
        check(model::changed(a,b,merit) && model::changed_count(a,b)==1,"a number row changes with its value");
    }
    check(merit>=0 && (cat::kRows[merit].flags&cat::RowChoice) && model::editable(merit),"merit: number row the window may switch");
    value[merit]=saved[merit]=3;
    check(model::toggle(value,saved,merit) && value[merit]==0 && model::toggle(value,saved,merit) && value[merit]==3,"number row goes off and back to 3");
    value[merit]=saved[merit]=0;
    check(model::toggle(value,saved,merit) && value[merit]==1,"number row switched on from off = 1 (the installer default value)");
    value[merit]=3;
    check(model::save(path.c_str(),value,saved)==1 && GetPrivateProfileIntW(L"personnel",L"merit",-1,path.c_str())==3,"save writes the number, not 1");
    check(plain>=0 && model::editable(plain) && model::toggle(value,saved,plain) && model::toggle(value,saved,plain) && value[plain]==saved[plain],"0/1 row flips");
    {   // compat1212-07: row kinds (look): 바로 / 다시 시작 후 / 고를 수 없음 (grey)
        const int morale=model::find(L"combat",L"morale");
        check(model::row_kind(speed)==model::KindLocked && model::row_kind(conv)==model::KindLocked,"kind: installer-only rows locked");
        check(model::row_kind(model::find(L"groups",L"combat"))==model::KindLocked,"compat1212-10: 모드 전투 지휘 = installer only");
        check(model::row_kind(plain)==model::KindRestart && model::row_kind(morale)==model::KindRestart,"kind: no live module = restart");
        model::live_now=[](int)->bool {return true;};
        check(model::row_kind(morale)==model::KindNow && model::row_kind(plain)==model::KindRestart,"kind: live row now, plain row restart");
        check(model::row_kind(speed)==model::KindNow && model::row_kind(conv)==model::KindLocked,"kind: live layout row editable now, group master never");
        // refactor1214-18: installed records that cannot move now = a restart row (editable), without records = the installer's
        model::live_now=nullptr;model::live_later=[](int)->bool {return true;};
        check(model::row_kind(speed)==model::KindRestart && model::editable(speed) && model::row_kind(conv)==model::KindLocked,"kind: blocked layout row waits for the next launch");
        {
            std::vector<int> next(value),kept(value);next[conv]=kept[conv]=1;next[speed]=kept[speed]=1;
            check(model::toggle(next,kept,speed) && next[speed]==0,"blocked layout row can be switched for the next launch");
            check(model::locked_on(kept,conv) && !model::locked_on(kept,speed),"a locked row that is on says so, an editable row has its bar");
            model::live_later=nullptr;
            check(model::locked_on(kept,speed) && !model::locked_on(next,speed),"locked speed row: on / off told by its value");
            model::compat_peer=nullptr;kept[compat]=1;
            check(!model::locked_on(kept,compat),"a compat row without 통합패치 is not shown as on");
        }
        model::live_now=[](int)->bool {return true;};
        model::compat_peer=nullptr;
        check(model::row_kind(compat)==model::KindLocked,"kind: compat row without 통합패치 locked");
        model::compat_peer=[]()->bool {return true;};
        model::live_now=nullptr;
    }
    {
        HANDLE f=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,0,nullptr);
        unsigned char head[2]={};DWORD got=0;ReadFile(f,head,2,&got,nullptr);CloseHandle(f);
        check(got==2 && head[0]==0xFF && head[1]==0xFE,"UTF-16LE BOM kept");
    }
    DeleteFileW(path.c_str());
    // compat log: this run's block only
    const std::wstring log=
        L"2026-12-10 08:00:00 [게임] === 게임 실행 (EXE 0x12345678) ===\r\n"
        L"2026-12-10 08:00:01 [게임] SAN14_Layout.dll 양보 옛날 0x00000000 old SAN14_X.dll\r\n"
        L"2026-12-10 09:30:05 [게임] === 게임 실행 (EXE 0x12345678) ===\r\n"
        L"2026-12-10 09:30:06 [게임] SAN14_Layout.dll 선택 진행 속도 버튼 0x00000000 우리 것 SAN14_IntegratedConvenience.dll\r\n"
        L"2026-12-10 09:30:07 [게임] SAN14_Convenience.dll 이어붙임 군사 장면 0x013D9458 사슬 SAN14_SceneSkip.dll\r\n";
    std::vector<std::wstring> now=model::session_lines(log,L"2026-12-10 09:30:00");
    check(now.size()==2,"only the block of this run");
    check(model::session_lines(log,L"2026-12-10 09:40:00").empty(),"a header older than this process = nothing this run");
    const model::Line l=model::short_line(now[0]);
    check(l.tag==L"선택" && l.label==L"진행 속도 버튼 우리 것 SAN14_IntegratedConvenience.dll" && l.row<0,"line: verb tag, no time / DLL / address");
    check(model::short_line(now[1]).tag==L"이어붙임","chain line tag");
    int count=0;const model::Mod *mods=model::gallery_mods(count);
    check(count==5 && !wcscmp(mods[1].modules[0],L"SAN14_ModCore.dll") && !wcscmp(mods[4].modules[0],L"SAN14_SeasonRules.dll"),"gallery mod list");
    std::printf("{\"status\":\"%s\",\"checks\":%d,\"failed\":%d,\"rows\":%d}\n",failed?"failed":"mod_window_model_passed",checks,failed,cat::kRowCount);
    return failed?1:0;
}
