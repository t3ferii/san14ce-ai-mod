// 진형 규칙 (formrules1228, user 2026-12-28 「진형별 상성표와 앞옆뒤. 원작 시나리오에 적용할 모드 만들거야」, 「원작의 진형 수치도 편집할 수 있게」): what the player says once, on the start menu, about the
// fourteen formations of the original. It holds in the scenarios of the original alone: a scenario that was edited says its own (scenario_form_rules.h). The numbers and the text only.
// Included by scenario_editor_model.h inside namespace sedit, after scenario_form_rules.h. In 기능설정.ini, section [form_rules], what differs from the original alone:
//   stats  <formation>.<0 기동 1 공군 2 공성 3 파성 4 방어>=<1..FormationCap>;..
//   front  <formation>.<0 at the side, 1 behind, 2 + the cell>=<as FormFacing>;..
//   match  <attacker>.<defender>.<0 피해 비율, 1 더하기, 2 빼기>=<value>;..
// A piece that cannot be read is left out, the others count; a formation whose text leaves it no cell to attack keeps the original's cells.
constexpr unsigned CommonPlaces=14,CommonStats=5,CommonStatCap=200;
inline unsigned common_form(unsigned i) {static const uint8_t n[CommonPlaces]={1,2,3,4,5,6,7,14,8,9,10,11,12,13};return i<CommonPlaces?n[i]:0u;}   // in the order of the window: 육지, 병기, 배
inline int common_index(unsigned form) {for(unsigned i=0;i<CommonPlaces;++i)if(common_form(i)==form)return static_cast<int>(i);return -1;}
inline const wchar_t *common_name(unsigned form) {
    static const wchar_t *const n[15]={L"",L"어린",L"봉시",L"안행",L"방원",L"학익",L"장사",L"추행",L"정란",L"충차",L"투석",L"주가",L"몽충",L"누선",L"사이"};return form<15?n[form]:L"";
}
// fixdata table 11 (San14Library origlib). The start menu has no world to read them from; a game has, and there they are read (formations::original).
inline unsigned common_first_stat(unsigned form,unsigned k) {
    static const uint8_t v[15][CommonStats]={{0,0,0,0,0},{14,30,13,6,30},{20,45,13,8,18},{12,30,25,5,12},{13,10,5,5,40},{16,18,12,13,30},{18,21,10,10,21},{26,5,5,5,5},{9,10,70,20,20},{10,10,15,60,18},{12,14,45,45,16},{10,16,2,2,14},{20,20,2,2,18},{30,28,2,2,24},{26,45,13,5,21}};
    return form<15 && k<CommonStats?v[form][k]:0u;
}
inline int common_reach(unsigned form) {return form==3 || form==13?2:1;}   // cells, before what a force and 숙련 설정 add
struct CommonForms {   // 0 = as the original; a match holds the value itself (100 / 0 / 0)
    uint8_t stat[15][CommonStats]={};uint16_t face[15][FrontParts]={};uint16_t match[15][15][MatchKinds];
    CommonForms() {for(auto &a:match)for(auto &d:a)for(uint32_t k=0;k<MatchKinds;++k)d[k]=static_cast<uint16_t>(match_first(k));}
    bool operator==(const CommonForms &o) const {return !memcmp(stat,o.stat,sizeof stat) && !memcmp(face,o.face,sizeof face) && !memcmp(match,o.match,sizeof match);}
    bool operator!=(const CommonForms &o) const {return !(*this==o);}
};
struct CommonText {std::wstring stats,front,match;};
inline unsigned common_stat(const CommonForms &c,unsigned form,unsigned k) {return form<15 && k<CommonStats?(c.stat[form][k]?c.stat[form][k]:common_first_stat(form,k)):0u;}
inline bool put_common_stat(CommonForms &c,unsigned form,unsigned k,int v) {
    if(common_index(form)<0 || k>=CommonStats || v<1 || v>static_cast<int>(CommonStatCap))return false;
    c.stat[form][k]=static_cast<uint8_t>(static_cast<unsigned>(v)==common_first_stat(form,k)?0:v);return true;
}
inline bool put_common_match(CommonForms &c,unsigned a,unsigned d,unsigned kind,int v) {
    if(common_index(a)<0 || common_index(d)<0 || kind>=MatchKinds || v<0 || v>static_cast<int>(match_most(kind)))return false;
    c.match[a][d][kind]=static_cast<uint16_t>(v);return true;
}
inline bool common_match_plain(const CommonForms &c,unsigned a,unsigned d) {for(uint32_t k=0;k<MatchKinds;++k)if(c.match[a][d][k]!=match_first(k))return false;return true;}
inline void clear_common_match(CommonForms &c,unsigned a,unsigned d) {if(a<15 && d<15)for(uint32_t k=0;k<MatchKinds;++k)c.match[a][d][k]=static_cast<uint16_t>(match_first(k));}
inline bool common_stats_plain(const CommonForms &c,unsigned form) {for(const uint8_t v:c.stat[form])if(v)return false;return true;}
inline bool common_front_plain(const CommonForms &c,unsigned form) {for(const uint16_t v:c.face[form])if(v)return false;return true;}
inline unsigned common_matches(const CommonForms &c,unsigned form) {unsigned n=0;for(unsigned i=0;i<CommonPlaces;++i)n+=!common_match_plain(c,form,common_form(i));return n;}   // as the attacker
inline bool common_plain(const CommonForms &c) {static const CommonForms none;return c==none;}
inline int common_blow(const CommonForms &c,unsigned a,unsigned d,int damage) {   // as sedit::matched, for the example in the window
    const int v=static_cast<int>(static_cast<long long>(damage)*c.match[a][d][MatchShare]/100)+c.match[a][d][MatchMore]-c.match[a][d][MatchLess];
    return damage<=0?damage:v<1?1:v>static_cast<int>(DamageMost)?static_cast<int>(DamageMost):v;
}
// ---- 앞·옆·뒤
inline const facing::Rule *common_front(const CommonForms &c,unsigned form,facing::Own &o) {
    return common_index(form)<0?nullptr:facing::own_rule(o,form,common_reach(form),[&](int i){return c.face[form][FrontCell+static_cast<unsigned>(i)];},c.face[form][FrontSide],c.face[form][FrontRear]);
}
inline int common_mirror(int cell) {const int ring=facing::ring_of(cell),first=facing::slot(ring,0),i=cell-first;return first+(6*ring-i)%(6*ring);}
inline bool common_attacks(const CommonForms &c,unsigned form) {facing::Own o;const facing::Rule *r=common_front(c,form,o);return r && facing::reach(*r)>0;}
inline bool put_common_share(CommonForms &c,unsigned form,unsigned part,int v) {
    if(common_index(form)<0 || part>FrontRear || v<1 || v>static_cast<int>(facing::ShareMost))return false;
    c.face[form][part]=static_cast<uint16_t>(v==100?0:v);return true;
}
// tool 0 = attacked or not, 1 the front, 2 the side, 3 behind. False = the cell straight ahead cannot be switched off: nothing changes.
inline bool press_common_cell(CommonForms &c,unsigned form,int cell,unsigned tool,bool both) {
    facing::Own o;const facing::Rule *r=common_front(c,form,o),*first=facing::rule_of(form);if(!r || cell<0 || cell>=facing::CellsAround || tool>3 || (!tool && cell==facing::AheadCell))return false;
    const bool hit=r->attack[cell]=='1';const int cells[2]={cell,common_mirror(cell)};
    for(int k=0;k<(both && cells[1]!=cell?2:1);++k) {
        const int i=cells[k];const bool attack=tool?r->attack[i]=='1':!hit;const char z=tool==1?'f':tool==2?'s':tool==3?'r':r->zone[i];
        c.face[form][FrontCell+static_cast<unsigned>(i)]=static_cast<uint16_t>(attack==(facing::ring_of(i)<=common_reach(form)) && z==first->zone[i]?0u:facing::cell_code(attack,z));
    }
    return true;
}
inline void recommend_common(CommonForms &c,unsigned form) {if(common_index(form)>=0)facing::recommend(form,common_reach(form),[&](unsigned part,unsigned v){c.face[form][part]=static_cast<uint16_t>(v);});}
inline void clear_common_front(CommonForms &c,unsigned form) {if(form<15)for(uint16_t &v:c.face[form])v=0;}
// ---- the text
inline CommonText write_common(const CommonForms &c) {
    CommonText t;const auto n=[](unsigned v){return std::to_wstring(v);};
    for(unsigned i=0;i<CommonPlaces;++i) {
        const unsigned f=common_form(i);
        for(unsigned k=0;k<CommonStats;++k)if(c.stat[f][k])t.stats+=n(f)+L"."+n(k)+L"="+n(c.stat[f][k])+L";";
        for(unsigned k=0;k<FrontParts;++k)if(c.face[f][k])t.front+=n(f)+L"."+n(k)+L"="+n(c.face[f][k])+L";";
        for(unsigned j=0;j<CommonPlaces;++j)for(uint32_t k=0;k<MatchKinds;++k)if(const unsigned d=common_form(j);c.match[f][d][k]!=match_first(k))t.match+=n(f)+L"."+n(d)+L"."+n(k)+L"="+n(c.match[f][d][k])+L";";
    }
    return t;
}
template<class Put> inline unsigned read_common_text(const std::wstring &s,unsigned keys,Put put) {   // how many pieces were left out
    unsigned bad=0;
    for(size_t at=0;at<s.size();) {
        size_t end=s.find(L';',at);if(end==std::wstring::npos)end=s.size();
        unsigned v[4]={},k=0,digits=0;bool good=true;
        for(size_t i=at;i<end && good;++i) {
            const wchar_t ch=s[i];
            if(ch>=L'0' && ch<=L'9' && digits<5) {v[k]=v[k]*10+static_cast<unsigned>(ch-L'0');++digits;}
            else if(digits && k<keys && ch==(k+1<keys?L'.':L'=')) {++k;digits=0;}
            else good=false;
        }
        if(end>at && !(good && k==keys && digits && put(v)))++bad;
        at=end+1;
    }
    return bad;
}
inline CommonForms read_common(const CommonText &t,unsigned *left_out=nullptr) {
    CommonForms c;
    unsigned bad=read_common_text(t.stats,2,[&](const unsigned *v){return put_common_stat(c,v[0],v[1],static_cast<int>(v[2]));});
    bad+=read_common_text(t.front,2,[&](const unsigned *v){if(common_index(v[0])<0 || v[1]>=FrontParts || !v[2] || v[2]>front_most(v[1]))return false;if(v[1]<FrontCell)return put_common_share(c,v[0],v[1],static_cast<int>(v[2]));unsigned to=v[2];if(v[1]==FrontCell+static_cast<unsigned>(facing::AheadCell)) {if(to<=3)to+=3;if(to==facing::cell_code(true,facing::rule_of(v[0])->zone[facing::AheadCell]))to=0;}c.face[v[0]][v[1]]=static_cast<uint16_t>(to);return true;});
    bad+=read_common_text(t.match,3,[&](const unsigned *v){return put_common_match(c,v[0],v[1],v[2],static_cast<int>(v[3]));});
    if(left_out)*left_out=bad;
    return c;
}
// ---- into a game of the original. The tables first, then the word that they count: the fight reads them from its own threads. The five values are the game's own rows (fixdefs::common_forms).
inline bool put_common(FormRules &r,const CommonForms &c) {   // false = nothing about the fight
    bool any=false;
    for(unsigned i=0;i<CommonPlaces;++i) {
        const unsigned f=common_form(i);
        for(unsigned k=0;k<FrontParts;++k)if(c.face[f][k]) {r.face[f][k]=c.face[f][k];any=true;}
        for(unsigned j=0;j<CommonPlaces;++j)for(uint32_t k=0;k<MatchKinds;++k)put_match(r,f,common_form(j),k,c.match[f][common_form(j)][k]);
    }
    any=any || r.matches;if(any)r.common=1;
    return any;
}
