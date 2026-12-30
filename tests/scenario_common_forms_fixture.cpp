// formrules1228: src/scenario_common_forms.h, the numbers and the text alone. Mock data, not the game.
#define NOMINMAX
#include <windows.h>
#include "../src/scenario_editor_model.h"
#include <cstdio>
#include <random>
static int checks,failures;
static void ok(bool v,const char *what,long long a=0,long long b=0) {++checks;if(!v) {++failures;if(failures<30)std::printf("FAIL %s (%lld, %lld)\n",what,a,b);}}
using namespace sedit;
static unsigned bad(const CommonText &t) {unsigned n=99;(void)read_common(t,&n);return n;}
int main() {
    CommonForms c;ok(common_plain(c) && write_common(c).stats.empty() && write_common(c).front.empty() && write_common(c).match.empty(),"nothing said is no text");
    {FormRules r{};reset_forms(r);ok(!put_common(r,c) && !r.common && !r.on,"nothing said does not count");}
    for(unsigned i=0;i<CommonPlaces;++i) {
        const unsigned f=common_form(i);ok(common_index(f)==static_cast<int>(i) && match_form(f) && common_name(f)[0] && facing::rule_of(f),"the fourteen",f);
        for(unsigned k=0;k<CommonStats;++k) {
            CommonForms x;const unsigned first=common_first_stat(f,k);ok(first>0 && common_stat(x,f,k)==first,"the first value",f,k);
            ok(put_common_stat(x,f,k,static_cast<int>(first)) && common_plain(x),"its own value is none",f,k);
            ok(!put_common_stat(x,f,k,0) && !put_common_stat(x,f,k,-1) && !put_common_stat(x,f,k,201) && common_plain(x),"out of the range",f,k);
            for(const int v:{1,200})if(static_cast<unsigned>(v)!=first)ok(put_common_stat(x,f,k,v) && common_stat(x,f,k)==static_cast<unsigned>(v) && read_common(write_common(x))==x,"the ends of a value",f,v);
        }
        {   // 앞·옆·뒤
            CommonForms x;facing::Own o;ok(common_front(x,f,o) && o.plain && common_attacks(x,f),"begins as the original",f);
            recommend_common(x,f);common_front(x,f,o);const facing::Rule *t=facing::rule_of(f);bool same=o.rule.side==t->side && o.rule.rear==t->rear;for(int j=0;j<facing::CellsAround;++j)same=same && o.rule.attack[j]==t->attack[j] && o.rule.zone[j]==t->zone[j];
            ok(same && read_common(write_common(x))==x,"추천값 is the table",f);clear_common_front(x,f);ok(common_plain(x),"원작으로",f);
            for(int cell=0;cell<facing::CellsAround;++cell) {
                const int m=common_mirror(cell);ok(facing::ring_of(m)==facing::ring_of(cell) && common_mirror(m)==cell,"left and right",cell,m);
                {const auto z=facing::rule_of(f)->zone;if(cell<6)ok(z[cell]==z[m],"the table is the same on both sides",f,cell);}
                for(unsigned tool=0;tool<4;++tool) {CommonForms y;const bool did=press_common_cell(y,f,cell,tool,false);ok(did==(tool || cell),"one cell; the one ahead stays",f,cell);if(tool==0 && cell) {ok(!common_front_plain(y,f),"it is told",f,cell);ok(press_common_cell(y,f,cell,0,false) && common_plain(y),"twice is nothing",f,cell);}
                    if(tool) {common_front(y,f,o);ok(o.rule.zone[cell]=="fsr"[tool-1],"its side",cell,tool);}}
            }
            CommonForms y;int refused=0;for(int cell=0;cell<facing::CellsAround;++cell) {common_front(y,f,o);if(o.rule.attack[cell]=='1' && !press_common_cell(y,f,cell,0,false))++refused;}
            common_front(y,f,o);ok(refused==1 && o.rule.attack[0]=='1' && facing::reach(o.rule)==1,"the cell straight ahead stays",f,refused);
            for(const unsigned part:{FrontSide,FrontRear}) {CommonForms z;ok(!put_common_share(z,f,part,0) && !put_common_share(z,f,part,401) && put_common_share(z,f,part,1) && z.face[f][part]==1 && put_common_share(z,f,part,400) && read_common(write_common(z))==z && put_common_share(z,f,part,100) && common_plain(z),"the share",f,part);}
        }
        for(unsigned j=0;j<CommonPlaces;++j) {
            const unsigned d=common_form(j);CommonForms x;ok(put_common_match(x,f,d,0,0) && put_common_match(x,f,d,1,999) && put_common_match(x,f,d,2,999) && !put_common_match(x,f,d,0,401) && !put_common_match(x,f,d,1,1000) && !put_common_match(x,f,d,2,-1),"the ends of a pair",f,d);
            ok(read_common(write_common(x))==x && common_matches(x,f)==1,"written and read",f,d);FormRules r{};reset_forms(r);ok(put_common(r,x) && r.common && !r.on && r.matches,"it counts",f,d);
            for(const int n:{1,2,300,65535})for(const unsigned share:{0u,1u,100u,400u}) {put_common_match(x,f,d,0,static_cast<int>(share));FormRules q{};reset_forms(q);put_common(q,x);ok(common_blow(x,f,d,n)==matched(q,f,d,n,0),"the example is the fight",n,share);}
            clear_common_match(x,f,d);ok(common_plain(x),"원작으로",f,d);
        }
    }
    for(const unsigned f:{0u,15u,16u,18u,99u})ok(common_index(f)<0 && !put_common_stat(c,f,0,5) && !put_common_match(c,f,1,0,5) && !put_common_match(c,1,f,0,5) && !put_common_share(c,f,0,50) && !press_common_cell(c,f,0,0,false),"no other formation",f);
    ok(!press_common_cell(c,1,-1,0,true) && !press_common_cell(c,1,36,0,true) && !press_common_cell(c,1,0,4,true) && common_plain(c),"no other cell");
    // broken text: what can be read counts
    {
        unsigned n=9;const CommonForms r=read_common({L"1.0=50;x;1.1=;2.0=0;3.0=201;15.0=5;1.9=5;1.0.0=5;4.4=77",L"1.0=150;1.1=401;1.2=7;1.38=1;2.1=200;",L"1.2.0=50;1.2=50;1.2.3=5;1.2.1=1000;1.15.0=3;8.9.2=7;;"},&n);
        ok(n==7+3+4 && r.stat[1][0]==50 && r.stat[4][4]==77 && r.face[1][0]==150 && r.face[2][1]==200 && r.match[1][2][0]==50 && r.match[8][9][2]==7,"the good pieces count",n);
        std::wstring none;for(int i=0;i<facing::CellsAround;++i)none+=L"5."+std::to_wstring(i+2)+L"=1;";const CommonForms q=read_common({L"",none+L"5.0=150;",L""},&n);{facing::Own o;const facing::Rule *w=common_front(q,5,o);ok(!n && w->attack[0]=='1' && w->attack[1]=='0' && !q.face[5][FrontCell] && q.face[5][0]==150,"everything off: the cell straight ahead is on all the same",n);}
        for(unsigned v=1;v<=6;++v) {const CommonForms w=read_common({L"",L"1.2="+std::to_wstring(v)+L";",L""},&n);ok(!n && w.face[1][FrontCell]==((v-1)%3?4+(v-1)%3:0) && read_common(write_common(w))==w,"the cell straight ahead, told before it could not be switched off",v);}
        ok(bad({L"99999999999999999999.0=5",L"",L""})==1 && bad({L"-1.0=5",L"",L""})==1 && bad({L"1.0=5 ",L"",L""})==1 && bad({std::wstring(40000,L'9'),L"",L""})==1,"numbers past every end");
        ok(read_common({L"1.0=14",L"1.0=100",L"1.1.0=100"})==CommonForms(),"the original's own value in the text is none");
    }
    std::mt19937 rng(1228);
    for(int turn=0;turn<20000;++turn) {   // any text at all: read without harm, and what comes out of it is written and read the same
        static const wchar_t letters[]=L"0123456789..==;; \n가";const auto any=[&]{std::wstring s;for(unsigned k=rng()%60;k--;)s+=letters[rng()%(sizeof letters/sizeof *letters-1)];return s;};
        const CommonForms r=read_common({any(),any(),any()});ok(read_common(write_common(r))==r,"any text",turn);
    }
    {   // everything told
        CommonForms x;for(unsigned i=0;i<CommonPlaces;++i) {const unsigned f=common_form(i);for(unsigned k=0;k<CommonStats;++k)put_common_stat(x,f,k,200);recommend_common(x,f);put_common_share(x,f,0,399);put_common_share(x,f,1,400);for(unsigned j=0;j<CommonPlaces;++j) {put_common_match(x,f,common_form(j),0,400);put_common_match(x,f,common_form(j),1,999);put_common_match(x,f,common_form(j),2,999);}}
        const CommonText t=write_common(x);ok(read_common(t)==x && t.stats.size()<32000 && t.front.size()<32000 && t.match.size()<32000,"everything told fits a line of the file",static_cast<long long>(t.match.size()));
    }
    std::printf("{\"feature\":\"scenario-common-forms\",\"checks\":%d,\"failures\":%d}\n",checks,failures);return failures?1:0;
}
