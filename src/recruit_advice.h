// 등용 조언 (hireadv1218, user 2026-12-18): the rules without any game call. Free advice tells only what can never change by luck; the
// paid hints cross out envoys who fail today, step by step. No Windows calls and no drawing (tests/recruitment_ui_fixture.cpp).
#pragma once
#include <stdint.h>
#include <algorithm>
#include <string>
#include <vector>
namespace recruit_advice {
// ---- words ----
inline bool has_final(const std::wstring &w) {   // 받침; a name that does not end in Hangul counts as without
    return !w.empty() && w.back()>=0xAC00 && w.back()<=0xD7A3 && (w.back()-0xAC00)%28!=0;
}
inline std::wstring with(const std::wstring &w,const wchar_t *closed,const wchar_t *open) {return w+(has_final(w)?closed:open);}
inline std::wstring subject(const std::wstring &w) {return with(w,L"이",L"가");}
inline std::wstring object(const std::wstring &w) {return with(w,L"을",L"를");}
// At most `most` names, then 「외 N명」.
inline std::wstring names(const std::vector<std::wstring> &list,size_t most) {
    std::wstring out;
    for(size_t i=0;i<list.size() && i<most;++i) {if(i)out+=L", ";out+=list[i];}
    if(list.size()>most)out+=L" 외 "+std::to_wstring(list.size()-most)+L"명";
    return out;
}
// ---- paid hints ----
inline constexpr int kCost[3]={200,400,800};      // each step is paid on its own
inline constexpr unsigned kTop=10,kTopLeft=3;     // the ten most charming: the ones the player would try first
struct Envoy {unsigned id;int charm;bool accepts;};
// The same target on the same day crosses out the same officers whenever the window opens again.
inline uint32_t mix(uint32_t day,uint32_t target,uint32_t envoy) {
    uint32_t h=2166136261u;
    for(uint32_t v:{day,target,envoy})for(int i=0;i<4;++i){h^=(v>>(i*8))&255u;h*=16777619u;}
    h^=h>>15;h*=0x2C1B3C6Du;h^=h>>12;h*=0x297A2D39u;return h^(h>>15);
}
struct Result {std::vector<unsigned> removed;std::vector<unsigned> winners;bool finished=false;};   // finished: nothing is left to tell
// step 1..3. Step 1 and 2 keep most of the charming failures, so the first names on the list are no answer; step 3 leaves only the winners.
// Every step adds at least one name and keeps those of the step before.
inline Result eliminate(std::vector<Envoy> envoys,uint32_t day,uint32_t target,int step) {
    Result out;
    std::sort(envoys.begin(),envoys.end(),[](const Envoy &a,const Envoy &b){return a.charm!=b.charm?a.charm>b.charm:a.id<b.id;});
    std::vector<unsigned> top,rest;
    for(size_t i=0;i<envoys.size();++i) {
        if(envoys[i].accepts)out.winners.push_back(envoys[i].id);
        else (i<kTop?top:rest).push_back(envoys[i].id);
    }
    const size_t all=top.size()+rest.size();
    if(step<=0)return out;
    if(out.winners.empty()) {out.finished=true;return out;}   // told at the first step; nobody is crossed out
    const auto order=[&](unsigned a,unsigned b){const uint32_t x=mix(day,target,a),y=mix(day,target,b);return x!=y?x<y:a<b;};
    std::sort(top.begin(),top.end(),order);std::sort(rest.begin(),rest.end(),order);
    size_t from_top=0,from_rest=0;
    const auto count=[&]{return from_top+from_rest;};
    const auto at_least=[&](size_t n){while(count()<n && count()<all){if(from_rest<rest.size())++from_rest;else ++from_top;}};
    const size_t spare=top.size()>kTopLeft?top.size()-kTopLeft:0;
    from_top=(std::min)(spare,static_cast<size_t>(2));from_rest=(rest.size()+1)/2;at_least(1);
    if(step>=2) {
        const size_t before=count();
        from_top=(std::max)(from_top,(std::min)(spare,top.size()/2));from_rest=(std::max)(from_rest,(rest.size()*3+3)/4);at_least(before+1);
    }
    if(step>=3){from_top=top.size();from_rest=rest.size();}
    out.removed.assign(top.begin(),top.begin()+from_top);out.removed.insert(out.removed.end(),rest.begin(),rest.begin()+from_rest);
    out.finished=count()==all;
    return out;
}
// The adviser offers his spies only while they can tell something: one target, not decided already, and an adviser who can be wrong
// (accuracy 100 = 지력 100: the original 군사추천 column is always right, user 2026-12-18 hireadv1218-12). Accuracy 0 = no 군사 is
// appointed (26D150): the original's stand-in speaks (2B6490) and 군사추천 stays empty, so the spies are offered too (hireadv1218-13).
inline bool offers(unsigned targets,int accuracy,bool decided,bool declined,bool finished) {
    return targets==1 && accuracy<100 && !decided && !declined && !finished;
}
// ---- the clicked officer ----
// The officer of the last click, from the marks of two frames: the one mark that is new; several at once (일괄선택) = the list's own last row.
inline uintptr_t clicked(const std::vector<uintptr_t> &before,const std::vector<uintptr_t> &now,uintptr_t last_row) {
    uintptr_t found=0;size_t fresh=0;
    for(uintptr_t p:now)if(std::find(before.begin(),before.end(),p)==before.end()){++fresh;found=p;if(p==last_row)return p;}
    return fresh?found:0;
}
// 279DE0 rule 13: (의리 value)/5 + loyalty > 95 refuses. The highest loyalty that still listens.
inline int loyalty_limit(int honour) {return 95-honour/5;}
}
