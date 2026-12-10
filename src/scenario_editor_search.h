#pragma once
// Korean search for the scenario editor lists (v5, user 2026-12-02 「한글검색은 초성검색이랑 그 비슷한 검색하는 알고리즘」). Own code, no
// copied source: the match kinds follow the public Korean search libraries es-hangul (Toss), korean-regexp, hangul-util and kled
// (credited in docs/SCENARIO_EDITOR.md). Pure functions on UTF-16; tests/scenario_editor_fixture.cpp checks them.
//   exact > prefix (the last typed syllable may be unfinished: 제갈랴, 제갈ㄹ) > 초성 / mixed (ㅈㄱㄹ, ㅈ갈ㄹ) > middle (갈량)
//   > in order with gaps (ㅈㄹ) > one jamo typo (제갈향). English keyboard input is read as 2-beolsik (wprkffid = 제갈량); #n = number n.
#include <stdint.h>
#include <stdlib.h>
#include <string>
namespace ksearch {
constexpr unsigned SBase=L'가',SLast=L'힣',VCount=21,TCount=28;
inline bool syllable(wchar_t c) {return c>=SBase && c<=SLast;}
inline unsigned lead(wchar_t c) {return (c-SBase)/(VCount*TCount);}
inline unsigned vowel(wchar_t c) {return ((c-SBase)%(VCount*TCount))/TCount;}
inline unsigned tail(wchar_t c) {return (c-SBase)%TCount;}
inline wchar_t compose(unsigned l,unsigned v,unsigned t) {return static_cast<wchar_t>(SBase+(l*VCount+v)*TCount+t);}
// Compatibility jamo: 19 leads ㄱㄲㄴㄷㄸㄹㅁㅂㅃㅅㅆㅇㅈㅉㅊㅋㅌㅍㅎ, vowels ㅏ(U+314F)..ㅣ(U+3163) in medial order, 27 tails.
inline int lead_of_jamo(wchar_t c) {
    static const wchar_t leads[19]={L'ㄱ',L'ㄲ',L'ㄴ',L'ㄷ',L'ㄸ',L'ㄹ',L'ㅁ',L'ㅂ',L'ㅃ',L'ㅅ',L'ㅆ',L'ㅇ',L'ㅈ',L'ㅉ',L'ㅊ',L'ㅋ',L'ㅌ',L'ㅍ',L'ㅎ'};
    for(int i=0;i<19;++i)if(leads[i]==c)return i;
    return -1;
}
inline wchar_t lead_jamo(unsigned l) {
    static const wchar_t leads[19]={L'ㄱ',L'ㄲ',L'ㄴ',L'ㄷ',L'ㄸ',L'ㄹ',L'ㅁ',L'ㅂ',L'ㅃ',L'ㅅ',L'ㅆ',L'ㅇ',L'ㅈ',L'ㅉ',L'ㅊ',L'ㅋ',L'ㅌ',L'ㅍ',L'ㅎ'};
    return l<19?leads[l]:0;
}
inline int vowel_of_jamo(wchar_t c) {return c>=L'ㅏ' && c<=L'ㅣ'?static_cast<int>(c-L'ㅏ'):-1;}
inline int tail_of_jamo(wchar_t c) {
    static const wchar_t tails[28]={0,L'ㄱ',L'ㄲ',L'ㄳ',L'ㄴ',L'ㄵ',L'ㄶ',L'ㄷ',L'ㄹ',L'ㄺ',L'ㄻ',L'ㄼ',L'ㄽ',L'ㄾ',L'ㄿ',L'ㅀ',
        L'ㅁ',L'ㅂ',L'ㅄ',L'ㅅ',L'ㅆ',L'ㅇ',L'ㅈ',L'ㅊ',L'ㅋ',L'ㅌ',L'ㅍ',L'ㅎ'};
    for(int i=1;i<28;++i)if(tails[i]==c)return i;
    return -1;
}
// Single tail -> lead (ㄸ ㅃ ㅉ are never tails); compound tails / vowels as (whole, first, second).
inline int tail_to_lead(int t) {
    static const int map[28]={-1,0,1,-1,2,-1,-1,3,5,-1,-1,-1,-1,-1,-1,-1,6,7,-1,9,10,11,12,14,15,16,17,18};
    return t>=0 && t<28?map[t]:-1;
}
struct Pair3 {int whole,first,second;};
inline const Pair3 *compound_tails(unsigned &n) {
    static const Pair3 t[]={{3,1,19},{5,4,22},{6,4,27},{9,8,1},{10,8,16},{11,8,17},{12,8,19},{13,8,25},{14,8,26},{15,8,27},{18,17,19}};
    n=static_cast<unsigned>(sizeof(t)/sizeof(t[0]));return t;
}
inline const Pair3 *compound_vowels(unsigned &n) {
    static const Pair3 v[]={{9,8,0},{10,8,1},{11,8,20},{14,13,4},{15,13,5},{16,13,20},{19,18,20}};
    n=static_cast<unsigned>(sizeof(v)/sizeof(v[0]));return v;
}
inline int join_tail(int a,int b) {unsigned n;const Pair3 *t=compound_tails(n);for(unsigned i=0;i<n;++i)if(t[i].first==a && t[i].second==b)return t[i].whole;return -1;}
inline int join_vowel(int a,int b) {unsigned n;const Pair3 *v=compound_vowels(n);for(unsigned i=0;i<n;++i)if(v[i].first==a && v[i].second==b)return v[i].whole;return -1;}
inline int first_of_tail(int t) {unsigned n;const Pair3 *c=compound_tails(n);for(unsigned i=0;i<n;++i)if(c[i].whole==t)return c[i].first;return t;}
inline int first_of_vowel(int v) {unsigned n;const Pair3 *c=compound_vowels(n);for(unsigned i=0;i<n;++i)if(c[i].whole==v)return c[i].first;return v;}
// Compound tail -> (kept first tail, moved second consonant as a lead); a single tail moves whole (kept = 0).
inline int split_tail(int t,int &kept) {
    unsigned n;const Pair3 *c=compound_tails(n);
    for(unsigned i=0;i<n;++i)if(c[i].whole==t) {kept=c[i].first;return tail_to_lead(c[i].second);}
    kept=0;return tail_to_lead(t);
}
// 2-beolsik key -> jamo (shifted Q W E R T O P give the doubles / ㅒ ㅖ, other capitals the plain key).
inline wchar_t key_jamo(wchar_t c) {
    static const wchar_t lower[26]={L'ㅁ',L'ㅠ',L'ㅊ',L'ㅇ',L'ㄷ',L'ㄹ',L'ㅎ',L'ㅗ',L'ㅑ',L'ㅓ',L'ㅏ',L'ㅣ',L'ㅡ',L'ㅜ',L'ㅐ',L'ㅔ',
        L'ㅂ',L'ㄱ',L'ㄴ',L'ㅅ',L'ㅕ',L'ㅍ',L'ㅈ',L'ㅌ',L'ㅛ',L'ㅋ'};
    if(c>=L'a' && c<=L'z')return lower[c-L'a'];
    switch(c) {case L'Q':return L'ㅃ';case L'W':return L'ㅉ';case L'E':return L'ㄸ';case L'R':return L'ㄲ';case L'T':return L'ㅆ';case L'O':return L'ㅒ';case L'P':return L'ㅖ';default:break;}
    if(c>=L'A' && c<=L'Z')return lower[c-L'A'];
    return 0;
}
// Jamo sequence -> syllables (the usual IME automaton: a tail moves to the next syllable when a vowel follows).
inline std::wstring compose_jamo(const std::wstring &in) {
    std::wstring out;int L=-1,V=-1,T=0;
    auto flush=[&] {
        if(L>=0 && V>=0)out+=compose(static_cast<unsigned>(L),static_cast<unsigned>(V),static_cast<unsigned>(T));
        else if(L>=0)out+=lead_jamo(static_cast<unsigned>(L));
        L=-1;V=-1;T=0;
    };
    for(wchar_t c:in) {
        const int lc=lead_of_jamo(c),vc=vowel_of_jamo(c);
        if(lc<0 && vc<0) {flush();out+=c;continue;}
        if(lc>=0) {
            if(L>=0 && V>=0) {
                const int t=tail_of_jamo(c);
                if(!T && t>0) {T=t;continue;}
                if(T && t>0) {const int j=join_tail(T,t);if(j>0){T=j;continue;}}
            }
            flush();L=lc;continue;
        }
        if(L>=0 && V<0) {V=vc;continue;}
        if(L>=0 && V>=0 && !T) {const int j=join_vowel(V,vc);if(j>=0){V=j;continue;}flush();out+=c;continue;}
        if(L>=0 && V>=0 && T) {int kept=0;const int moved=split_tail(T,kept);T=kept;flush();L=moved;V=vc;continue;}
        flush();out+=c;
    }
    flush();
    return out;
}
inline std::wstring keys_to_hangul(const std::wstring &keys) {
    std::wstring jamo;
    for(wchar_t c:keys) {wchar_t j=key_jamo(c);if(!j)return std::wstring();jamo+=j;}
    return compose_jamo(jamo);
}
// One query character against one target character: 0 no, 1 same, 2 unfinished last syllable (same as 1 for ranking), 3 초성.
inline int char_match(wchar_t q,wchar_t t,bool last) {
    if(q==t)return 1;
    const int lq=lead_of_jamo(q);
    if(lq>=0)return (syllable(t) && static_cast<int>(lead(t))==lq)?3:0;
    if(!last || !syllable(q) || !syllable(t) || lead(q)!=lead(t))return 0;
    const int vq=static_cast<int>(vowel(q)),vt=static_cast<int>(vowel(t)),tq=static_cast<int>(tail(q)),tt=static_cast<int>(tail(t));
    if(!tq && (vq==vt || first_of_vowel(vt)==vq))return 2;            // 랴 -> 량, 고 -> 곽
    if(vq==vt && tq && first_of_tail(tt)==tq && tt!=tq)return 2;       // 갈 -> 갉
    return 0;
}
// The last typed syllable took the next syllable's lead as its tail (제갈 typed for 제가령): q = 갈, t = 가, next = 령.
inline bool split_match(wchar_t q,wchar_t t,wchar_t next) {
    if(!syllable(q) || !syllable(t) || !syllable(next) || lead(q)!=lead(t) || vowel(q)!=vowel(t) || tail(t))return false;
    int kept=0;const int moved=split_tail(static_cast<int>(tail(q)),kept);
    return !kept && moved>=0 && static_cast<int>(lead(next))==moved;
}
// q against t at position p: 0 no, 1 match, 3 match that used a 초성.
inline int run_match(const std::wstring &q,const std::wstring &t,size_t p) {
    if(p+q.size()>t.size())return 0;
    int kind=1;
    for(size_t j=0;j<q.size();++j) {
        const bool last=j+1==q.size();
        int r=char_match(q[j],t[p+j],last);
        if(!r && last && p+j+1<t.size() && split_match(q[j],t[p+j],t[p+j+1]))r=2;
        if(!r)return 0;
        if(r==3 && !last)kind=3;   // a 초성 only in the last place is a syllable being typed (제갈ㄹ)
    }
    return kind;
}
inline bool gap_match(const std::wstring &q,const std::wstring &t) {
    size_t i=0;
    for(size_t j=0;j<t.size() && i<q.size();++j)if(char_match(q[i],t[j],i+1==q.size()))++i;
    return i==q.size();
}
inline bool one_jamo_apart(wchar_t a,wchar_t b) {
    if(!syllable(a) || !syllable(b))return false;
    return (lead(a)!=lead(b))+(vowel(a)!=vowel(b))+(tail(a)!=tail(b))==1;
}
inline bool typo_match(const std::wstring &q,const std::wstring &t,size_t &at) {
    if(q.size()<2 || q.size()>t.size())return false;
    for(size_t p=0;p+q.size()<=t.size();++p) {
        unsigned off=0;bool ok=true;
        for(size_t j=0;j<q.size() && ok;++j) {
            if(q[j]==t[p+j])continue;
            if(off==0 && one_jamo_apart(q[j],t[p+j]))++off;else ok=false;
        }
        if(ok && off==1) {at=p;return true;}
    }
    return false;
}
struct Query {std::wstring text,keys;int number=-1;bool empty=true;};
// Spaces are dropped, ASCII is lower-cased; "#12" or "12" = number 12; letters also try the 2-beolsik reading.
inline Query prepare(const std::wstring &raw) {
    Query q;std::wstring s,keys;
    for(wchar_t c:raw) {if(c==L' ' || c==L'\t')continue;keys+=c;s+=(c>=L'A' && c<=L'Z')?static_cast<wchar_t>(c+32):c;}
    q.empty=s.empty();
    if(q.empty)return q;
    size_t from=s[0]==L'#'?1:0;bool digits=from<s.size();
    for(size_t i=from;i<s.size();++i)if(s[i]<L'0' || s[i]>L'9')digits=false;
    if(digits) {q.number=_wtoi(s.c_str()+from);return q;}
    q.text=s;
    bool letters=true;for(wchar_t c:keys)if(!((c>=L'a' && c<=L'z') || (c>=L'A' && c<=L'Z')))letters=false;
    if(letters)q.keys=keys_to_hangul(keys);
    return q;
}
// Score of `target` (name, spaces dropped by the caller or not) with officer / item `number`: -1 = no match, lower = better.
inline int score_text(const std::wstring &q,const std::wstring &t) {
    if(q.empty())return -1;
    const int len=static_cast<int>(t.size()<99?t.size():99);
    if(q==t)return len;
    if(int k=run_match(q,t,0))return (k==3?20000:10000)+len;
    for(size_t p=1;p<t.size();++p)if(run_match(q,t,p))return 30000+static_cast<int>(p)*100+len;
    if(gap_match(q,t))return 40000+len;
    size_t at=0;
    if(typo_match(q,t,at))return 50000+static_cast<int>(at)*100+len;
    return -1;
}
inline int score(const Query &q,const std::wstring &target,unsigned number) {
    if(q.empty)return 0;
    if(q.number>=0)return static_cast<unsigned>(q.number)==number?0:-1;
    std::wstring t;for(wchar_t c:target)if(c!=L' ')t+=(c>=L'A' && c<=L'Z')?static_cast<wchar_t>(c+32):c;
    const int a=score_text(q.text,t),b=q.keys.empty()?-1:score_text(q.keys,t);
    if(a<0)return b;
    if(b<0)return a;
    return a<b?a:b;
}
// local475 (user 「신야 검색했는데 신위천관 전법갖고있는 마초가 검색된다거나 … 무장일람 출진등에 뜨는 검색기는 그러면 안되거든」): the
// officer list search matches only when the word stands in the text as typed (spaces dropped, ASCII lower-cased; letters also as
// their 2-beolsik Hangul). No initial-consonant or scattered-syllable matching; the editor keeps score / score_text above.
inline std::wstring plain_fold(const std::wstring &t) {
    std::wstring s;for(wchar_t c:t){if(c==L' ' || c==L'\t')continue;s+=(c>=L'A' && c<=L'Z')?static_cast<wchar_t>(c+32):c;}
    return s;
}
inline size_t plain_find(const Query &q,const std::wstring &text,size_t *len=nullptr) {   // position in plain_fold(text) or npos
    const std::wstring t=plain_fold(text);
    for(const std::wstring *w:{&q.text,&q.keys})if(!w->empty()){const size_t at=t.find(*w);if(at!=std::wstring::npos){if(len)*len=w->size();return at;}}
    return std::wstring::npos;
}
inline bool plain_hit(const Query &q,const std::wstring &text){return !text.empty() && plain_find(q,text)!=std::wstring::npos;}
}
