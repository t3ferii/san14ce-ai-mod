#pragma once
// 고용무장 편집기 (hire1217, user 2026-12-17 「메인화면에 고용무장 편집기」): the rules and the settings text, no game memory here
// (tests/hire_model_fixture.cpp). Original rules: San14Library docs/orig/rules_people.md 9.8 (335C20 candidate, 2801C0 capture).
// The default Config is the original; the settings text keeps only what differs from it, so an empty text = the original.
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <string>
#include <vector>
namespace hire_model {
constexpr int kTraits=356,kTypes=4,kStats=5,kMaxTraits=3,kStep=5;
// class: 1..4 = that type (both sexes), 5 = women of types 2..4, 6 = women, 9 = everybody (trait record +0xE0)
struct Original {short id;unsigned char cls;const wchar_t *name;};
inline constexpr Original kOriginal[]={
    {1,1,L"저돌"},{20,1,L"장구"},{26,1,L"앙양"},{28,1,L"노발"},{31,1,L"낭비"},{35,1,L"주란"},{39,1,L"과감"},{41,1,L"단려"},{42,1,L"경솔"},
    {57,1,L"직정"},{92,1,L"담력"},{98,1,L"후위"},{118,1,L"교련"},{142,1,L"강건"},{188,1,L"경망"},{191,1,L"강탈"},{194,1,L"난폭"},{195,1,L"금강"},
    {30,2,L"절약"},{33,2,L"불굴"},{38,2,L"규율"},{40,2,L"침착"},{43,2,L"우유"},{56,2,L"신중"},{117,2,L"모집"},{154,2,L"조타"},{187,2,L"간파"},{189,2,L"감지"},
    {3,3,L"공명"},{32,3,L"둔전"},{45,3,L"명경"},{47,3,L"동지"},{49,3,L"선동"},{50,3,L"봉살"},{99,3,L"나약"},{181,3,L"여망"},{190,3,L"교사"},{193,3,L"자비"},
    {2,4,L"소심"},{29,4,L"소침"},{34,4,L"동요"},{51,4,L"언독"},{93,4,L"오만"},{110,4,L"진흥"},{111,4,L"법률"},{112,4,L"문화"},{113,4,L"징세"},{114,4,L"농정"},{115,4,L"교화"},{116,4,L"능리"},
    {23,5,L"악주"},{95,5,L"재원"},{96,6,L"응원"},
    {25,9,L"일심"},{46,9,L"독려"},{54,9,L"화공"},{58,9,L"축성"},{63,9,L"조달"},{64,9,L"운반"},{65,9,L"사역"},{91,9,L"지리"},{123,9,L"위무"},{130,9,L"견뢰"},{132,9,L"개수"},{183,9,L"진화"},{184,9,L"분쇄"}};
constexpr int kOriginalCount=static_cast<int>(sizeof(kOriginal)/sizeof(kOriginal[0]));
static_assert(kOriginalCount==66,"the original pool");
inline int original_class(int id) {for(const Original &o:kOriginal)if(o.id==id)return o.cls;return 0;}
inline const wchar_t *original_name(int id) {for(const Original &o:kOriginal)if(o.id==id)return o.name;return nullptr;}
inline int original_prob(int id) {return id==23 || id==91 || id==96 || id==181?51:id==64 || id==117 || id==118?66:100;}
inline constexpr unsigned char kCount[4]={21,60,19,0};   // one, two, three traits, none (hire1217-22: the original never gives none)
inline constexpr unsigned char kLo[kTypes][kStats]={{55,55,15,15,25},{55,40,40,15,15},{55,15,40,55,15},{15,15,55,55,25}};   // 통솔 무력 지력 정치 매력
inline constexpr unsigned char kHi[kTypes][kStats]={{64,64,24,24,39},{64,53,53,24,24},{64,24,53,64,24},{24,24,64,64,39}};
// The types (0..3) whose candidates the original may give a trait; women only for 5 and 6 (woman_only), whatever the type.
inline bool original_for(int id,int type) {const int c=original_class(id);return c==6 || c==9 || (c==5 && type>=1) || (c>=1 && c<=kTypes && c==type+1);}
inline bool woman_only(int id) {const int c=original_class(id);return c==5 || c==6;}
struct Config {   // each type has its own traits and dice (hire1217-23); the number of traits is shared, as in the original
    unsigned char on[kTypes][kTraits],prob[kTypes][kTraits],count[4],lo[kTypes][kStats],hi[kTypes][kStats];
    bool resign;   // a beaten hired officer leaves the force (original)
    Config() {
        memset(on,0,sizeof(on));
        for(int y=0;y<kTypes;++y)for(int i=0;i<kTraits;++i) {prob[y][i]=static_cast<unsigned char>(original_prob(i));on[y][i]=original_for(i,y)?1:0;}
        memcpy(count,kCount,sizeof(count));memcpy(lo,kLo,sizeof(lo));memcpy(hi,kHi,sizeof(hi));
        resign=true;
    }
};
inline bool usable(int id) {return id>0 && id<kTraits;}
// The trait part of one type / the ability part as in the original: the game's own roll stays untouched.
inline bool traits_original(const Config &c,int type) {
    static const Config d;
    if(memcmp(c.on[type],d.on[type],sizeof(c.on[type])) || memcmp(c.count,d.count,sizeof(c.count)))return false;
    for(int i=1;i<kTraits;++i)if(c.on[type][i] && c.prob[type][i]!=d.prob[type][i])return false;
    return true;
}
inline bool stats_original(const Config &c) {static const Config d;return !memcmp(c.lo,d.lo,sizeof(c.lo)) && !memcmp(c.hi,d.hi,sizeof(c.hi));}
inline int enabled(const Config &c,int type) {int n=0;for(int i=1;i<kTraits;++i)n+=c.on[type][i]?1:0;return n;}
// [computer] front_hire looks for these four; with none of them in the pool its selection would never hire anybody.
inline bool front_traits_gone(const Config &c) {for(int y=0;y<kTypes;++y)for(int id:{96,23,154,117})if(c.on[y][id] && c.prob[y][id])return false;return true;}
// ---- rolls ----
struct Roll {   // splitmix32, stateless per seed
    uint32_t s;
    uint32_t next() {s+=0x9E3779B9u;uint32_t z=s;z=(z^(z>>16))*0x85EBCA6Bu;z=(z^(z>>13))*0xC2B2AE35u;return z^(z>>16);}
    int below(int n) {return n<2?0:static_cast<int>(next()%static_cast<uint32_t>(n));}
};
// The trait groups of which the game lets one officer hold one (2182D0).
inline bool conflict(int a,int b) {
    static constexpr short g[6][6]={{71,72,73,74,75,76},{69,71,72,73,74,0},{70,75,76,0,0,0},{187,188,0,0,0,0},{193,194,0,0,0,0},{219,138,0,0,0,0}};
    for(const auto &row:g) {
        bool x=false,y=false;
        for(short v:row)if(v){x=x||v==a;y=y||v==b;}
        if(x && y)return true;
    }
    return false;
}
// As 335C20: how many, the shuffled pool, each one's own die, until enough (the pool may end first).
inline int roll_traits(const Config &c,int kind,bool woman,uint32_t seed,int out[kMaxTraits]) {
    Roll r{seed};
    const int d=r.below(100),want=d<c.count[3]?0:d<c.count[3]+c.count[0]?1:d<c.count[3]+c.count[0]+c.count[1]?2:3;
    const int type=kind-1;   // kind 1..4 = +0x1C5
    short pool[kTraits];int n=0;
    for(int i=1;i<kTraits;++i)if(c.on[type][i] && (woman || !woman_only(i)))pool[n++]=static_cast<short>(i);
    for(int i=n-1;i>0;--i){const int k=r.below(i+1);const short t=pool[i];pool[i]=pool[k];pool[k]=t;}
    int got=0;
    for(int i=0;i<n && got<want;++i) {
        if(r.below(100)>=c.prob[type][pool[i]])continue;
        bool bad=false;for(int k=0;k<got;++k)bad=bad||conflict(out[k],pool[i]);
        if(!bad)out[got++]=pool[i];
    }
    return got;
}
inline void roll_stats(const Config &c,int type,uint32_t seed,int out[kStats]) {
    Roll r{seed^0x5A17C9E3u};
    for(int s=0;s<kStats;++s)out[s]=c.lo[type-1][s]+r.below(c.hi[type-1][s]-c.lo[type-1][s]+1);
}
// Places left for one force: never more than the cap minus the officers it really has (the original counts a list that can miss some).
inline int room(int original,int cap,int held) {return original<1?original:original<cap-held?original:cap-held;}
// The four kinds of hired officers (original +0x1C5) have no name in the game. Not men / women: 335C20 rolls the sex first (woman when the
// roll of 0..99 is above 60 = 39%) and the kind on its own; each kind has faces, tactics and a trait pool for both. Abilities can be changed
// here, so the names follow the kind's original traits (hire1217-19).
inline constexpr const wchar_t *kTypeNames[kTypes]={L"맹장형",L"지휘관형",L"책사형",L"문관형"};
// ---- edits ----
// One bar of 100 with three marks (hire1217-14/22): up to mark 0 = no trait, up to mark 1 = one, up to mark 2 = two, the rest = three.
constexpr int kMarks=3;
inline int mark(const Config &c,int i) {int v=c.count[3];for(int k=0;k<i;++k)v+=c.count[k];return v;}
inline int mark_low(const Config &c,int i) {return i?mark(c,i-1):0;}
inline int mark_high(const Config &c,int i) {return i<kMarks-1?mark(c,i+1):100;}
inline void set_mark(Config &c,int i,int v) {   // a mark stops at its neighbours
    const int low=mark_low(c,i),high=mark_high(c,i);v=v<low?low:v>high?high:v;
    int m[kMarks];for(int k=0;k<kMarks;++k)m[k]=k==i?v:mark(c,k);
    c.count[3]=static_cast<unsigned char>(m[0]);c.count[0]=static_cast<unsigned char>(m[1]-m[0]);
    c.count[1]=static_cast<unsigned char>(m[2]-m[1]);c.count[2]=static_cast<unsigned char>(100-m[2]);
}
// The mark a drag takes: the nearest to place v; of marks on one place the one that can go that way (dir), -1 while the mouse has not moved.
inline int pick_mark(const Config &c,int v,int dir) {
    int best=0;const auto far_from=[&](int i) {const int d=mark(c,i)-v;return d<0?-d:d;};
    for(int i=1;i<kMarks;++i)if(far_from(i)<far_from(best))best=i;
    int last=best;while(last+1<kMarks && mark(c,last+1)==mark(c,best))++last;
    return last==best?best:dir>0?last:dir<0?best:-1;
}
// Places of the numbers over the marks: in order, `gap` apart, inside lo..hi.
inline void spread(int (&x)[kMarks],int gap,int lo,int hi) {
    for(int i=0;i<kMarks;++i) {const int from=i?x[i-1]+gap:lo;if(x[i]<from)x[i]=from;}
    for(int i=kMarks-1;i>=0;--i) {const int to=i<kMarks-1?x[i+1]-gap:hi;if(x[i]>to)x[i]=to;}
}
inline void set_stat(Config &c,int type,int stat,bool high,int v) {   // type 0..3; the other end follows so that 최소 <= 최대
    v=v<1?1:v>100?100:v;
    unsigned char &lo=c.lo[type][stat],&hi=c.hi[type][stat];
    (high?hi:lo)=static_cast<unsigned char>(v);
    if(lo>hi)(high?lo:hi)=static_cast<unsigned char>(v);
}
inline void copy_traits(Config &c,int from) {   // one type's traits and dice for all four
    for(int y=0;y<kTypes;++y)if(y!=from) {memcpy(c.on[y],c.on[from],sizeof(c.on[y]));memcpy(c.prob[y],c.prob[from],sizeof(c.prob[y]));}
}
// ---- settings text ([hire_editor]) ----
// on / off: "trait" = in every type, "type:trait" = in that type only. prob: "trait:percent" or "type:trait:percent". A text of before
// hire1217-23 has only the short forms and reads as it did: its added traits in every type, its other ones where the original has them.
struct Text {std::wstring count,on,off,prob,stats;};
inline Text write(const Config &c) {
    static const Config d;
    Text t;
    const auto add=[](std::wstring &to,const std::wstring &v) {if(!to.empty())to+=L",";to+=v;};
    if(memcmp(c.count,d.count,sizeof(c.count)))for(int i=0;i<(c.count[3]?4:3);++i)add(t.count,std::to_wstring(c.count[i]));   // the fourth only when some get none
    for(int i=1;i<kTraits;++i) {
        const std::wstring id=std::to_wstring(i);int on=0,was=0;bool one=true;
        for(int y=0;y<kTypes;++y) {on+=c.on[y][i]?1:0;was+=d.on[y][i]?1:0;one=one && c.prob[y][i]==c.prob[0][i];}
        if(on==kTypes && was<kTypes)add(t.on,id);
        else if(!on && was)add(t.off,id);
        else for(int y=0;y<kTypes;++y)if(!c.on[y][i]!=!d.on[y][i])add(c.on[y][i]?t.on:t.off,std::to_wstring(y+1)+L":"+id);
        if(one) {if(c.prob[0][i]!=d.prob[0][i])add(t.prob,id+L":"+std::to_wstring(c.prob[0][i]));}
        else for(int y=0;y<kTypes;++y)if(c.prob[y][i]!=d.prob[y][i])add(t.prob,std::to_wstring(y+1)+L":"+id+L":"+std::to_wstring(c.prob[y][i]));
    }
    for(int y=0;y<kTypes;++y)for(int s=0;s<kStats;++s)if(c.lo[y][s]!=d.lo[y][s] || c.hi[y][s]!=d.hi[y][s])
        add(t.stats,std::to_wstring(y+1)+L":"+std::to_wstring(s+1)+L":"+std::to_wstring(c.lo[y][s])+L":"+std::to_wstring(c.hi[y][s]));
    return t;
}
// Groups of numbers: ',' between groups, ':' inside one. Anything else ends the reading; what stood before it counts.
inline std::vector<std::vector<int>> groups(const std::wstring &s) {
    std::vector<std::vector<int>> out;std::vector<int> g;int v=-1;
    for(size_t i=0;i<=s.size();++i) {
        const wchar_t ch=i<s.size()?s[i]:L',';
        if(ch>=L'0' && ch<=L'9'){v=(v<0?0:v)*10+(ch-L'0');if(v>99999)v=99999;continue;}
        if(ch==L' ')continue;
        if(ch!=L',' && ch!=L':')break;
        if(v>=0)g.push_back(v);
        v=-1;
        if(ch==L',') {if(!g.empty())out.push_back(g);g.clear();}
    }
    return out;
}
inline Config read(const Text &t,bool resign) {
    Config c;c.resign=resign;
    const auto count=groups(t.count);
    if(count.size()==3 || count.size()==4) {
        int sum=0;bool fit=true;for(const auto &g:count) {fit=fit && g[0]>=0 && g[0]<=100;sum+=g[0];}
        if(fit && sum==100)for(size_t i=0;i<4;++i)c.count[i]=static_cast<unsigned char>(i<count.size()?count[i][0]:0);
    }
    const auto put=[](unsigned char (&to)[kTypes][kTraits],int type,int id,int v) {   // type 0 = all four
        if(usable(id) && type>=0 && type<=kTypes)for(int y=0;y<kTypes;++y)if(!type || y==type-1)to[y][id]=static_cast<unsigned char>(v);
    };
    for(const int v:{1,0})for(const auto &g:groups(v?t.on:t.off)) {if(g.size()==1)put(c.on,0,g[0],v);else if(g.size()==2 && g[0]>0)put(c.on,g[0],g[1],v);}
    for(const auto &g:groups(t.prob)) {if(g.size()==2 && g[1]<=100)put(c.prob,0,g[0],g[1]);else if(g.size()==3 && g[0]>0 && g[2]<=100)put(c.prob,g[0],g[1],g[2]);}
    for(const auto &g:groups(t.stats))
        if(g.size()==4 && g[0]>=1 && g[0]<=kTypes && g[1]>=1 && g[1]<=kStats && g[2]>=1 && g[2]<=g[3] && g[3]<=100) {
            c.lo[g[0]-1][g[1]-1]=static_cast<unsigned char>(g[2]);c.hi[g[0]-1][g[1]-1]=static_cast<unsigned char>(g[3]);
        }
    return c;
}
inline bool same(const Config &a,const Config &b) {
    const Text x=write(a),y=write(b);
    return a.resign==b.resign && x.count==y.count && x.on==y.on && x.off==y.off && x.prob==y.prob && x.stats==y.stats;
}
// ---- the picker: what is on while the list shows only a part of the traits ----
// seen = the rows on screen, picked = the ticked ones among them; a trait not on screen keeps its state.
inline void merge(unsigned char (&on)[kTraits],const std::vector<int> &seen,const std::vector<int> &picked) {
    for(int i:seen)if(usable(i))on[i]=0;
    for(int i:picked)if(usable(i))on[i]=1;
}
}
