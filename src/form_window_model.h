#pragma once
// The 「진형 규칙」 window of the start menu (formrules1228) without the game: what is chosen, what every row says, what a press and a key do. The window itself is native_form_window.inl, the
// places are form_window_layout.h, the values scenario_common_forms.h (namespace sedit). One thread.
#include <string>
#include "scenario_editor_model.h"
#include "form_window_layout.h"
namespace form_window_model {
using namespace form_window_layout;
constexpr int Places=static_cast<int>(sedit::CommonPlaces);
enum Act {Nothing,Save,Close,SaveClose};
struct Field {int kind=0,part=0,low=0,high=0;};   // kind: 0 none, 1 옆·뒤, 2 a value of the formation, 3 상성
struct State {
    sedit::CommonForms value,saved;
    int form=0,foe=0,tool=0,side=0,edit=-1;   // form, foe: places of the list; edit: the button whose number is being typed
    bool both=true,table=false,asking=false;
    unsigned cap[sedit::CommonStats]={sedit::CommonStatCap,sedit::CommonStatCap,sedit::CommonStatCap,sedit::CommonStatCap,sedit::CommonStatCap};
    bool front_blocked=false,match_blocked=false;
    std::wstring typed,note;
};
inline bool changed(const State &s) {return s.value!=s.saved;}
inline unsigned chosen(const State &s) {return sedit::common_form(static_cast<unsigned>(s.form));}
inline unsigned other(const State &s) {return sedit::common_form(static_cast<unsigned>(s.foe));}
inline unsigned attacker(const State &s) {return s.side && !s.table?other(s):chosen(s);}
inline unsigned defender(const State &s) {return s.side && !s.table?chosen(s):other(s);}
inline std::wstring number(int v) {return std::to_wstring(v);}
inline std::wstring with(const wchar_t *word,const wchar_t *closed,const wchar_t *open) {   // 이 / 가, 을 / 를
    const std::wstring w=word;return w+(!w.empty() && (w.back()-0xAC00)%28?closed:open);
}
inline Field field_of(const State &s,int b) {
    if(b==BShare0 || b==BShare1)return {1,b-BShare0,1,static_cast<int>(facing::ShareMost)};
    if(b>=BStat0 && b<=BStat4)return {2,b-BStat0,1,static_cast<int>(s.cap[b-BStat0])};
    const int k=b>=BPair0 && b<=BPair2?b-BPair0:b>=BTable0 && b<=BTable2?b-BTable0:-1;
    if(k>=0)return {3,k,0,static_cast<int>(sedit::match_most(static_cast<uint32_t>(k)))};
    return {};
}
inline int value_of(const State &s,int b) {
    const Field f=field_of(s,b);const unsigned n=chosen(s),part=static_cast<unsigned>(f.part);
    if(f.kind==1) {const int v=s.value.face[n][part];return v?v:100;}
    if(f.kind==2)return static_cast<int>(sedit::common_stat(s.value,n,part));
    return f.kind==3?s.value.match[attacker(s)][defender(s)][part]:0;
}
inline bool put_value(State &s,int b,int v) {
    const Field f=field_of(s,b);const unsigned n=chosen(s),part=static_cast<unsigned>(f.part);
    if(f.kind==1)return sedit::put_common_share(s.value,n,part,v);
    if(f.kind==2)return sedit::put_common_stat(s.value,n,part,v);
    return f.kind==3 && sedit::put_common_match(s.value,attacker(s),defender(s),part,v);
}
// A typed number is taken when the player goes on to something else; one outside the range becomes the nearest one inside, and the window says so.
inline void finish(State &s,bool take) {
    const int b=s.edit;s.edit=-1;
    if(b<0 || !take || s.typed.empty()) {s.typed.clear();return;}
    const Field f=field_of(s,b);const int typed=std::stoi(s.typed),v=typed<f.low?f.low:typed>f.high?f.high:typed;s.typed.clear();
    put_value(s,b,v);
    if(v!=typed)s.note=number(f.low)+L"부터 "+number(f.high)+L"까지 넣을 수 있어 "+number(v)+L"로 넣었습니다.";
}
inline void begin(State &s,int b) {s.edit=b;s.typed.clear();const Field f=field_of(s,b);s.note=L"숫자를 넣고 Enter를 누르세요. "+number(f.low)+L"부터 "+number(f.high)+L"까지 넣을 수 있습니다.";}
inline int next_field(int b) {
    if(b==BShare0)return BShare1;
    if(b==BShare1)return BStat0;
    if(b>=BStat0 && b<BStat4)return b+1;
    if(b==BStat4)return BShare0;
    if(b>=BPair0 && b<=BPair2)return BPair0+(b-BPair0+1)%3;
    return b>=BTable0 && b<=BTable2?BTable0+(b-BTable0+1)%3:-1;
}
enum Key {KeyBack=0x08,KeyTab=0x09,KeyEnter=0x0D,KeyEscape=0x1B,KeyDelete=0x2E};
inline Act leave(State &s) {   // 닫기, Esc, a right click
    if(s.asking) {s.asking=false;return Nothing;}
    if(s.edit>=0) {s.note.clear();finish(s,true);if(!s.note.empty())return Nothing;}
    if(!changed(s))return Close;
    s.asking=true;return Nothing;
}
inline Act key(State &s,int k) {   // a key of the numbers comes as '0'..'9'
    if(s.asking || s.edit<0) {if(k!=KeyEscape)return Nothing;return leave(s);}
    if(k>='0' && k<='9') {if(s.typed==L"0")s.typed.clear();if(s.typed.size()<3)s.typed+=static_cast<wchar_t>(k);}
    else if(k==KeyBack) {if(s.typed.empty())s.typed=number(value_of(s,s.edit));s.typed.pop_back();if(s.typed.empty())s.typed=L"0";}
    else if(k==KeyDelete)s.typed=L"0";
    else if(k==KeyEnter) {s.note.clear();finish(s,true);}
    else if(k==KeyEscape) {s.note.clear();finish(s,false);}
    else if(k==KeyTab) {const int to=next_field(s.edit);s.note.clear();finish(s,true);const std::wstring said=s.note;begin(s,to);if(!said.empty())s.note=said;}
    return Nothing;
}
inline void pick_cell(State &s,int cell) {   // a hex of the picture
    if(s.asking || s.table)return;
    s.note.clear();finish(s,true);
    if(!sedit::press_common_cell(s.value,chosen(s),cell,static_cast<unsigned>(s.tool),s.both))s.note=L"바로 앞 칸은 끌 수 없습니다. 붙은 적은 늘 공격합니다.";
}
inline void pick_pair(State &s,int a,int d) {   // a cell of the table; -1 = its head
    if(s.asking || !s.table)return;
    s.note.clear();finish(s,true);if(a>=0 && a<Places)s.form=a;if(d>=0 && d<Places)s.foe=d;s.side=0;
}
inline Act press(State &s,int b) {
    if(s.asking || b<0 || b>=ButtonCount || !(kButtons[b].page&(s.table?PTable:PMain)))return Nothing;
    s.note.clear();const int was=s.edit;const bool typed=!s.typed.empty();finish(s,true);const std::wstring said=s.note;
    if(field_of(s,b).kind) {if(b!=was || !typed) {begin(s,b);if(!said.empty())s.note=said;}return Nothing;}
    const unsigned n=chosen(s);
    if(b>=BForm0 && b<=BForm13)s.form=b-BForm0;
    else if(b>=BFoe0 && b<=BFoe13)s.foe=b-BFoe0;
    else if(b>=BTool0 && b<=BTool3)s.tool=b-BTool0;
    else if(b==BSide0 || b==BSide1)s.side=b-BSide0;
    else switch(b) {
        case BBoth:s.both=!s.both;break;
        case BFrontTable:sedit::recommend_common(s.value,n);break;
        case BFrontPlain:sedit::clear_common_front(s.value,n);break;
        case BStatsPlain:for(uint8_t &v:s.value.stat[n])v=0;break;
        case BPairPlain:case BTablePlain:sedit::clear_common_match(s.value,attacker(s),defender(s));break;
        case BTableOpen:if(s.side) {const int t=s.form;s.form=s.foe;s.foe=t;s.side=0;}s.table=true;break;
        case BTableClose:s.table=false;break;
        case BUndo:s.value=s.saved;break;
        case BAllPlain:s.value=sedit::CommonForms();s.note=L"모두 원작으로 돌렸습니다. 「저장」을 누르면 정해집니다.";break;
        case BSave:return changed(s)?Save:Nothing;
        case BClose:return said.empty()?leave(s):Nothing;
        default:break;
    }
    return Nothing;
}
inline Act answer(State &s,int b) {   // the question at the end
    if(!s.asking)return Nothing;
    s.asking=false;return b==BAskSave?SaveClose:b==BAskDrop?Close:Nothing;
}
// ---- the words
inline std::wstring short_match(const State &s,unsigned a,unsigned d) {
    const uint16_t *m=s.value.match[a][d];std::wstring t;const auto add=[&](const std::wstring &v){if(!t.empty())t+=L" ";t+=v;};
    if(m[0]!=sedit::MatchPlain)add(number(m[0])+L"%");
    if(m[1])add(L"+"+number(m[1]));
    if(m[2])add(L"-"+number(m[2]));
    return t.empty()?L"원작":t;
}
inline std::wstring text_of(const State &s,int t) {
    const unsigned n=chosen(s),a=attacker(s),d=defender(s);const std::wstring name=std::wstring(L"「")+sedit::common_name(n)+L"」 ";
    switch(t) {
        case TTitle:return L"진형 규칙";
        case TNote:return L"원작 시나리오에만 적용합니다. 편집한 시나리오는 그 시나리오의 값을 씁니다.";
        case TGroup0:return L"육지";case TGroup1:return L"병기";case TGroup2:return L"배";
        case TFront:return name+L"방향";case TStats:return name+L"능력치";case TMatch:return name+L"상성";
        case TUp:return L"위쪽이 앞입니다.";
        case TStatsFirst:{std::wstring v=L"원작 ";for(unsigned k=0;k<sedit::CommonStats;++k)v+=(k?L" · ":L"")+number(static_cast<int>(sedit::common_first_stat(n,k)));return v;}
        case TPair:return with(sedit::common_name(a),L"이",L"가")+L" "+with(sedit::common_name(d),L"을",L"를")+L" 공격할 때";
        case TExample:{
            const auto blow=[&](unsigned part) {const int v=s.value.face[d][part]?s.value.face[d][part]:100;return number(sedit::common_blow(s.value,a,d,300*v/100>1?300*v/100:1))+L"명";};
            return L"예: 원작 피해 300명 → 앞 "+number(sedit::common_blow(s.value,a,d,300))+L"명, 옆 "+blow(sedit::FrontSide)+L", 뒤 "+blow(sedit::FrontRear);
        }
        case TTableNote:return L"왼쪽 진형이 위쪽 진형을 공격할 때의 피해입니다. 점은 원작, 초록은 늘어남, 빨강은 줄어듦입니다.";
        case TTablePair:return std::wstring(sedit::common_name(a))+L" → "+sedit::common_name(d);
        case TFoot:
            if(!s.note.empty())return s.note;
            if(s.front_blocked)return L"다른 모드가 전투 자리를 쓰고 있어 방향이 지금은 게임에 적용되지 않습니다.";
            if(s.match_blocked)return L"다른 모드가 피해 계산 자리를 쓰고 있어 상성이 지금은 게임에 적용되지 않습니다.";
            return changed(s)?L"저장하지 않은 값이 있습니다. 「저장」을 누르세요.":L"저장하면 다음에 시작하거나 불러오는 게임부터 적용합니다.";
        default:return L"";
    }
}
struct Words {std::wstring left,right;bool on=false;};   // a plain button has the left one alone
inline Words words_of(const State &s,int b) {
    if(const Field f=field_of(s,b);f.kind) {
        static const wchar_t *const share[]={L"옆에서 맞으면",L"뒤에서 맞으면"},*const stat[]={L"기동",L"공군",L"공성",L"파성",L"방어"},*const match[]={L"피해 비율",L"피해 더하기",L"피해 빼기"};
        Words w;w.on=s.edit==b;w.left=f.kind==1?share[f.part]:f.kind==2?stat[f.part]:match[f.part];
        const wchar_t *const unit=f.kind==1 || (f.kind==3 && !f.part)?L"%":f.kind==3?L"명":L"";
        w.right=(w.on && !s.typed.empty()?s.typed:number(value_of(s,b)))+unit;return w;
    }
    if(b>=BForm0 && b<=BForm13) {
        const unsigned f=sedit::common_form(static_cast<unsigned>(b-BForm0));std::wstring t;const auto add=[&](const std::wstring &v){if(!t.empty())t+=L"·";t+=v;};
        if(!sedit::common_stats_plain(s.value,f))add(L"능력");
        if(!sedit::common_front_plain(s.value,f))add(L"방향");
        if(const unsigned c=sedit::common_matches(s.value,f))add(L"상성 "+number(static_cast<int>(c)));
        return {sedit::common_name(f),t.empty()?L"원작":t,s.form==b-BForm0};
    }
    if(b>=BFoe0 && b<=BFoe13) {
        const unsigned f=sedit::common_form(static_cast<unsigned>(b-BFoe0)),n=chosen(s);
        return {sedit::common_name(f),s.side?short_match(s,f,n):short_match(s,n,f),s.foe==b-BFoe0};
    }
    static const wchar_t *const tool[]={L"공격 칸",L"앞",L"옆",L"뒤"};
    if(b>=BTool0 && b<=BTool3)return {tool[b-BTool0],L"",s.tool==b-BTool0};
    switch(b) {
        case BSide0:return {L"공격할 때",L"",!s.side};case BSide1:return {L"공격받을 때",L"",s.side!=0};
        case BFrontTable:return {L"추천값"};case BFrontPlain:case BStatsPlain:case BTablePlain:return {L"원작으로"};
        case BBoth:return {s.both?L"좌우 같이 켬":L"좌우 같이 끔"};case BPairPlain:return {L"이 상성 원작으로"};
        case BTableOpen:return {L"표로 보기"};case BTableClose:return {L"표 닫기"};
        case BUndo:return {L"되돌리기"};case BAllPlain:return {L"모두 원작으로"};case BSave:return {L"저장"};case BClose:return {L"닫기"};
        default:return {};
    }
}
inline bool enabled(const State &s,int b) {
    const unsigned n=chosen(s);
    switch(b) {
        case BFrontPlain:return !sedit::common_front_plain(s.value,n);case BStatsPlain:return !sedit::common_stats_plain(s.value,n);
        case BPairPlain:case BTablePlain:return !sedit::common_match_plain(s.value,attacker(s),defender(s));
        case BUndo:case BSave:return changed(s) || s.edit>=0;case BAllPlain:return !sedit::common_plain(s.value);
        default:return true;
    }
}
// ---- the two pictures: the hexes from the middle of the picture (as facing_rules.h numbers them) and the table
struct Spot {double x,y;};
constexpr double kHigh=1.7320508075688772;   // of a hex, for a radius of 1
inline Spot spot_of(int cell) {   // the middle of a cell, in design pixels of the picture
    static const int dq[6]={0,1,1,0,-1,-1},dr[6]={-1,0,1,1,0,-1};
    int i=0;for(int k=1;k<=facing::Rings;++k) {int q=0,r=-k;for(int j=0;j<6*k;++j) {if(i++==cell)return {kHexW/2.0+q*1.5*kHexR,kHexH/2.0+kHigh*kHexR*(r-q/2.0)};const int d=(j/k+2)%6;q+=dq[d];r+=dr[d];}}
    return {kHexW/2.0,kHexH/2.0};
}
inline int cell_at(double x,double y) {   // of the picture; -1 = none (the middle is the troop itself)
    int best=-1;double least=kHexR*0.94*0.866*kHexR*0.94*0.866;
    for(int i=0;i<facing::CellsAround;++i) {const Spot p=spot_of(i);const double d=(p.x-x)*(p.x-x)+(p.y-y)*(p.y-y);if(d<least) {least=d;best=i;}}
    return best;
}
inline bool pair_at(int x,int y,int *a,int *d) {   // of the table; -1 = a head
    if(x<0 || y<0 || x>=kTableW || y>=kTableH)return false;
    *d=x<kLeftW?-1:(x-kLeftW)/kCellW;*a=y/kCellH-1;return *a>=0 || *d>=0;
}
}
